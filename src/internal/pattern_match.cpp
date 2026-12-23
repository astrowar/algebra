// pattern_match.cpp — ver pattern_match.hpp.
#include "internal/pattern_match.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/core/constants.hpp"

#include <algorithm>

namespace symmath {
namespace {

constexpr std::size_t kMaxPatternChildren = 4;
constexpr std::size_t kMaxExprChildren = 12;

bool occurs(const std::string& name, const Term& term, const Unifier& unifier) {
  const Term& deref = unifier.deref(term);
  if (deref.kind == Term::Kind::Var) return deref.var_name == name;
  for (const Term& child : deref.children)
    if (occurs(name, child, unifier)) return true;
  return false;
}

// Achata recursivamente os filhos do mesmo construtor (associatividade).
std::vector<Term> flatten(const Term& term) {
  std::vector<Term> out;
  if ((term.kind == Term::Kind::Add || term.kind == Term::Kind::Mul) &&
      !term.children.empty()) {
    for (const Term& child : term.children) {
      if (child.kind == term.kind) {
        const std::vector<Term> sub = flatten(child);
        out.insert(out.end(), sub.begin(), sub.end());
      } else {
        out.push_back(child);
      }
    }
  } else {
    out.push_back(term);
  }
  return out;
}

// Igualdade ESTRUTURAL de termos (sem deref): usada pelo fast-path de unify.
bool terms_structurally_equal(const Term& a, const Term& b) {
  if (a.kind != b.kind || a.children.size() != b.children.size()) return false;
  switch (a.kind) {
    case Term::Kind::Var: return a.var_name == b.var_name;
    case Term::Kind::Lit: return expr_equal(a.lit, b.lit);
    case Term::Kind::Fn: if (a.fn_kind != b.fn_kind) return false; break;
    case Term::Kind::Custom: if (a.custom_name != b.custom_name) return false; break;
    default: break;
  }
  for (std::size_t i = 0; i < a.children.size(); ++i)
    if (!terms_structurally_equal(a.children[i], b.children[i])) return false;
  return true;
}

// Unifica os filhos em ORDEM exata (Pow/Fn e filhos de construtores).
bool unify_ordered(const std::vector<Term>& a_children, const std::vector<Term>& b_children,
                   Unifier& unifier) {
  if (a_children.size() != b_children.size()) return false;
  for (std::size_t i = 0; i < a_children.size(); ++i)
    if (!unify(a_children[i], b_children[i], unifier)) return false;
  return true;
}

// Unificação AC (multiconjunto) com backtracking: embute o primeiro filho não
// emparelhado de `a_flat` em cada filho não usado de `b_flat`, com rollback.
// O índice ALINHADO (ai ↔ ai) é tentado primeiro: casos quase-idênticos
// resolvem em O(n) sem explosão combinatória.
bool unify_ac(const std::vector<Term>& a_flat, const std::vector<Term>& b_flat,
              Unifier& unifier, std::vector<bool>& used, std::size_t ai) {
  if (ai == a_flat.size()) return true;
  for (std::size_t pass = 0; pass < 2; ++pass) {
    for (std::size_t bi = 0; bi < b_flat.size(); ++bi) {
      if (used[bi] || (pass == 0) != (bi == ai)) continue;
      const Unifier::Snapshot snapshot = unifier.snapshot();
      used[bi] = true;
      if (unify(a_flat[ai], b_flat[bi], unifier) &&
          unify_ac(a_flat, b_flat, unifier, used, ai + 1))
        return true;
      unifier.rollback(snapshot);
      used[bi] = false;
    }
  }
  return false;
}

}  // namespace

bool Unifier::bind(const std::string& name, const Term& term) {
  const Term& target = deref(term);
  if (target.kind == Term::Kind::Var && target.var_name == name) return true;
  // Consistência: nome já ligado só aceita o MESMO termo (g(u)+f(u) contra
  // g(4)+f(b): u->4 na primeira ocorrência; a segunda recusa b != 4).
  if (const Term* prior = lookup(name)) return terms_structurally_equal(*prior, target);
  if (occurs(name, term, *this)) return false;   // occurs-check: u -> f(u) é proibido
  entries.emplace_back(name, target);
  return true;
}

const Term* Unifier::lookup(const std::string& name) const {
  for (const auto& entry : entries)
    if (entry.first == name) return &entry.second;
  return nullptr;
}

bool Unifier::bind_fn(const std::string& name, const FnIdentity& identity) {
  if (const FnIdentity* prior = lookup_fn(name))
    return prior->is_custom == identity.is_custom && prior->custom_name == identity.custom_name &&
           prior->fn_kind == identity.fn_kind;
  fn_entries.emplace_back(name, identity);
  return true;
}

const FnIdentity* Unifier::lookup_fn(const std::string& name) const {
  for (const auto& entry : fn_entries)
    if (entry.first == name) return &entry.second;
  return nullptr;
}

const Term& Unifier::deref(const Term& term) const {
  if (term.kind != Term::Kind::Var) return term;
  if (const Term* bound = lookup(term.var_name)) return deref(*bound);
  return term;
}

void Unifier::rollback(Snapshot snapshot) {
  entries.resize(snapshot.first);
  fn_entries.resize(snapshot.second);
}

Term lift(const Expression& expr) {
  Term term;
  switch (expr.type()) {
    case NodeType::Add:
      term.kind = Term::Kind::Add;
      break;
    case NodeType::Mul:
      term.kind = Term::Kind::Mul;
      break;
    case NodeType::Pow:
      term.kind = Term::Kind::Pow;
      break;
    case NodeType::Fn:
      if (is_custom_function(expr)) {
        term.kind = Term::Kind::Custom;
        term.custom_name = custom_function_name(expr).text();
      } else {
        term.kind = Term::Kind::Fn;
        term.fn_kind = expr.fn_kind();
      }
      break;
    default:
      term.kind = Term::Kind::Lit;
      term.lit = expr;
      return term;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    term.children.push_back(lift(ast_arg_at(expr, i)));
  return term;
}

Term pattern_to_term(const TermPattern& pattern) {
  Term term;
  switch (pattern.kind) {
    case TermPattern::Kind::Var:
      term.kind = Term::Kind::Var;
      term.var_name = pattern.name;
      break;
    case TermPattern::Kind::Rational:
      term.kind = Term::Kind::Lit;
      term.lit = canon_rat_expr(pattern.literal);
      break;
    case TermPattern::Kind::Symbol:
      term.kind = Term::Kind::Lit;
      term.lit = symbol(pattern.name);
      break;
    case TermPattern::Kind::Constant:
      term.kind = Term::Kind::Lit;
      term.lit = constant(pattern.name);
      break;
    case TermPattern::Kind::Add:
      term.kind = Term::Kind::Add;
      break;
    case TermPattern::Kind::Mul:
      term.kind = Term::Kind::Mul;
      break;
    case TermPattern::Kind::Pow:
      term.kind = Term::Kind::Pow;
      break;
    case TermPattern::Kind::Fn:
      term.kind = Term::Kind::Fn;
      term.fn_kind = pattern.fn_kind;
      break;
    case TermPattern::Kind::Custom:
      term.kind = Term::Kind::Custom;
      term.custom_name = pattern.name;
      break;
    case TermPattern::Kind::FnVar:
      term.kind = Term::Kind::FnVar;
      term.var_name = pattern.name;
      break;
  }
  for (const TermPattern& child : pattern.children)
    term.children.push_back(pattern_to_term(child));
  return term;
}

std::optional<Expression> instantiate_term(const Term& term, const Unifier& unifier) {
  const Term& deref = unifier.deref(term);
  switch (deref.kind) {
    case Term::Kind::Var: return std::nullopt;   // variável livre: não instanciável
    case Term::Kind::Lit: return deref.lit;
    case Term::Kind::Add:
    case Term::Kind::Mul: {
      std::vector<Expression> parts;
      for (const Term& child : deref.children) {
        auto part = instantiate_term(child, unifier);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return deref.kind == Term::Kind::Add ? make_add(parts) : make_mul(parts);
    }
    case Term::Kind::Pow: {
      if (deref.children.size() != 2) return std::nullopt;
      auto base = instantiate_term(deref.children[0], unifier);
      auto exponent = instantiate_term(deref.children[1], unifier);
      if (!base || !exponent) return std::nullopt;
      return make_pow(*base, *exponent);
    }
    case Term::Kind::Fn: {
      std::vector<Expression> parts;
      for (const Term& child : deref.children) {
        auto part = instantiate_term(child, unifier);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return make_fn(deref.fn_kind, parts);
    }
    case Term::Kind::Custom: {
      std::vector<Expression> parts;
      for (const Term& child : deref.children) {
        auto part = instantiate_term(child, unifier);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return custom_function(Identifier(deref.custom_name), parts);
    }
    case Term::Kind::FnVar: {
      const FnIdentity* identity = unifier.lookup_fn(deref.var_name);
      if (identity == nullptr) return std::nullopt;   // função livre: não instanciável
      std::vector<Expression> parts;
      for (const Term& child : deref.children) {
        auto part = instantiate_term(child, unifier);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return identity->is_custom ? custom_function(Identifier(identity->custom_name), parts)
                                 : make_fn(identity->fn_kind, parts);
    }
  }
  return std::nullopt;
}

bool unify(const Term& a, const Term& b, Unifier& unifier, bool subset_root,
           std::vector<bool>* consumed) {
  const Term& da = unifier.deref(a);
  const Term& db = unifier.deref(b);
  if (da.kind == Term::Kind::Var) return unifier.bind(da.var_name, db);
  if (db.kind == Term::Kind::Var) return unifier.bind(db.var_name, da);
  // Metavariáveis de função dos dois lados: FnVar contra Fn/Custom liga a
  // identidade; FnVar contra FnVar só unifica os argumentos (cadeias de
  // função não são registradas — instanciá-las livre falha, honestamente).
  if (da.kind == Term::Kind::FnVar || db.kind == Term::Kind::FnVar) {
    const Term& fn_var = da.kind == Term::Kind::FnVar ? da : db;
    const Term& concrete = da.kind == Term::Kind::FnVar ? db : da;
    if (concrete.kind != Term::Kind::Fn && concrete.kind != Term::Kind::Custom)
      return false;
    if (concrete.kind == Term::Kind::FnVar) return unify_ordered(da.children, db.children, unifier);
    const FnIdentity identity{concrete.kind == Term::Kind::Custom, concrete.fn_kind,
                              concrete.custom_name};
    if (!unifier.bind_fn(fn_var.var_name, identity)) return false;
    return unify_ordered(da.children, db.children, unifier);
  }
  if (da.kind != db.kind) return false;
  switch (da.kind) {
    case Term::Kind::Var: return true;   // inalcançável (deref acima)
    case Term::Kind::Lit: return expr_equal(da.lit, db.lit);
    case Term::Kind::Add:
    case Term::Kind::Mul: {
      const std::vector<Term> a_flat = flatten(da);
      const std::vector<Term> b_flat = flatten(db);
      // Fast-path estrutural: listas achatadas idênticas em ordem ⇒ unificação
      // trivial (cobre unify(e, e) mesmo acima dos tetos de busca AC).
      if (a_flat.size() == b_flat.size()) {
        bool aligned = true;
        for (std::size_t i = 0; i < a_flat.size(); ++i)
          if (!terms_structurally_equal(a_flat[i], b_flat[i])) aligned = false;
        if (aligned) return true;
      }
      // Tetos: em modo subconjunto (match), o lado do PADRÃO tem teto menor;
      // em unificação exata, ambos os lados usam o teto de expressão (senão
      // unify(e, e) falharia para e com >4 filhos achatados).
      const std::size_t a_cap = subset_root ? kMaxPatternChildren : kMaxExprChildren;
      if (a_flat.size() > a_cap || b_flat.size() > kMaxExprChildren) return false;
      if (subset_root) {
        if (a_flat.size() > b_flat.size()) return false;
      } else if (a_flat.size() != b_flat.size()) {
        return false;
      }
      std::vector<bool> used(b_flat.size(), false);
      if (!unify_ac(a_flat, b_flat, unifier, used, 0)) return false;
      if (consumed != nullptr && subset_root) *consumed = std::move(used);
      return true;
    }
    case Term::Kind::Pow: return unify_ordered(da.children, db.children, unifier);
    case Term::Kind::Fn:
      if (da.fn_kind != db.fn_kind) return false;
      return unify_ordered(da.children, db.children, unifier);
    case Term::Kind::Custom:
      if (da.custom_name != db.custom_name) return false;
      return unify_ordered(da.children, db.children, unifier);
  }
  return false;
}

bool unify_expressions(const Expression& a, const Expression& b, Unifier& unifier) {
  return unify(lift(a), lift(b), unifier);
}

bool unify_canonical(const Expression& a, const Expression& b, Unifier& unifier) {
  // Forma canônica: simplify dobra constantes (cos(0)->1) e coleta (x+3x->4x);
  // expand depois distribui/normaliza — g(4x)+f(x) unifica com
  // g(x+3x)+f(cos(0)*x) só assim. unify puro (sintático) recusa os dois.
  return unify(lift(expand(simplify(a))), lift(expand(simplify(b))), unifier);
}

bool PatternBindings::bind(const std::string& name, const Expression& value) {
  if (const Expression* prior = find(name)) return expr_equal(*prior, value);
  entries.emplace_back(name, value);
  return true;
}

const Expression* PatternBindings::find(const std::string& name) const {
  for (const auto& entry : entries)
    if (entry.first == name) return &entry.second;
  return nullptr;
}

const FnIdentity* PatternBindings::find_fn(const std::string& name) const {
  for (const auto& entry : fn_entries)
    if (entry.first == name) return &entry.second;
  return nullptr;
}

bool match_pattern(const TermPattern& pattern, const Expression& expr,
                   PatternBindings& bindings, std::vector<bool>* consumed) {
  Unifier unifier;
  if (!unify(pattern_to_term(pattern), lift(expr), unifier,
             pattern.kind == TermPattern::Kind::Add || pattern.kind == TermPattern::Kind::Mul,
             consumed))
    return false;
  for (const auto& entry : unifier.entries) {
    auto value = instantiate_term(entry.second, unifier);
    if (!value || !bindings.bind(entry.first, *value)) return false;
  }
  for (const auto& entry : unifier.fn_entries) bindings.fn_entries.push_back(entry);
  return true;
}

namespace {

// Enumera TODAS as atribuições AC bem-sucedidas (sem parar no primeiro).
void collect_ac(const std::vector<Term>& a_flat, const std::vector<Term>& b_flat,
                Unifier& unifier, std::vector<bool>& used, std::size_t ai,
                std::vector<std::pair<std::vector<std::pair<std::string, Term>>, std::vector<bool>>>&
                    found,
                std::size_t cap) {
  if (found.size() >= cap) return;
  if (ai == a_flat.size()) {
    found.emplace_back(unifier.entries, used);
    return;
  }
  for (std::size_t pass = 0; pass < 2 && found.size() < cap; ++pass) {
    for (std::size_t bi = 0; bi < b_flat.size() && found.size() < cap; ++bi) {
      if (used[bi] || (pass == 0) != (bi == ai)) continue;
      const Unifier::Snapshot snapshot = unifier.snapshot();
      used[bi] = true;
      if (unify(a_flat[ai], b_flat[bi], unifier))
        collect_ac(a_flat, b_flat, unifier, used, ai + 1, found, cap);
      unifier.rollback(snapshot);
      used[bi] = false;
    }
  }
}

}  // namespace

std::vector<PatternMatch> match_all(const TermPattern& pattern, const Expression& expr,
                                    bool canonical) {
  const Expression target = canonical ? expand(simplify(expr)) : expr;
  const Term pattern_term = pattern_to_term(pattern);
  const Term target_term = lift(target);
  std::vector<PatternMatch> out;
  if (pattern_term.kind != Term::Kind::Add && pattern_term.kind != Term::Kind::Mul) {
    Unifier unifier;
    if (unify(pattern_term, target_term, unifier)) {
      PatternMatch match;
      for (const auto& entry : unifier.entries) {
        auto value = instantiate_term(entry.second, unifier);
        if (!value || !match.bindings.bind(entry.first, *value)) return {};
      }
      out.push_back(std::move(match));
    }
    return out;
  }
  const std::vector<Term> a_flat = flatten(pattern_term);
  const std::vector<Term> b_flat = flatten(target_term);
  if (a_flat.size() > kMaxPatternChildren || b_flat.size() > kMaxExprChildren ||
      a_flat.size() > b_flat.size())
    return out;
  std::vector<bool> used(b_flat.size(), false);
  std::vector<std::pair<std::vector<std::pair<std::string, Term>>, std::vector<bool>>> raw;
  Unifier unifier;
  collect_ac(a_flat, b_flat, unifier, used, 0, raw, 16);
  for (auto& [entries, mask] : raw) {
    // Dedup por conjunto consumido: F(a)*g(b) contra Sin(x)*Cos(8)*Sqrt(x)
    // tem 6 atribuições ordenadas mas só 3 pares de filhos distintos.
    bool duplicate = false;
    for (const PatternMatch& prior : out)
      if (prior.consumed == mask) duplicate = true;
    if (duplicate) continue;
    // Reconstrói o Unifier a partir do snapshot para instanciar as ligações.
    Unifier snap;
    snap.entries = entries;
    PatternMatch match;
    match.consumed = mask;
    for (const auto& entry : snap.entries) {
      auto value = instantiate_term(entry.second, snap);
      if (!value || !match.bindings.bind(entry.first, *value)) { match = PatternMatch{}; break; }
    }
    for (const auto& entry : snap.fn_entries) match.bindings.fn_entries.push_back(entry);
    if (!match.bindings.entries.empty() || entries.empty()) out.push_back(std::move(match));
  }
  return out;
}

std::optional<Expression> instantiate(const TermPattern& templ,
                                      const PatternBindings& bindings) {
  switch (templ.kind) {
    case TermPattern::Kind::Var: {
      const Expression* bound = bindings.find(templ.name);
      return bound ? std::optional<Expression>(*bound) : std::nullopt;
    }
    case TermPattern::Kind::Rational: return canon_rat_expr(templ.literal);
    case TermPattern::Kind::Symbol: return symbol(templ.name);
    case TermPattern::Kind::Constant: return constant(templ.name);
    case TermPattern::Kind::Add:
    case TermPattern::Kind::Mul: {
      std::vector<Expression> parts;
      for (const TermPattern& child : templ.children) {
        auto part = instantiate(child, bindings);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return templ.kind == TermPattern::Kind::Add ? make_add(parts) : make_mul(parts);
    }
    case TermPattern::Kind::Pow: {
      if (templ.children.size() != 2) return std::nullopt;
      auto base = instantiate(templ.children[0], bindings);
      auto exponent = instantiate(templ.children[1], bindings);
      if (!base || !exponent) return std::nullopt;
      return make_pow(*base, *exponent);
    }
    case TermPattern::Kind::Fn: {
      std::vector<Expression> parts;
      for (const TermPattern& child : templ.children) {
        auto part = instantiate(child, bindings);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return make_fn(templ.fn_kind, parts);
    }
    case TermPattern::Kind::Custom: {
      std::vector<Expression> parts;
      for (const TermPattern& child : templ.children) {
        auto part = instantiate(child, bindings);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return custom_function(Identifier(templ.name), parts);
    }
    case TermPattern::Kind::FnVar: {
      const FnIdentity* identity = bindings.find_fn(templ.name);
      if (identity == nullptr) return std::nullopt;
      std::vector<Expression> parts;
      for (const TermPattern& child : templ.children) {
        auto part = instantiate(child, bindings);
        if (!part) return std::nullopt;
        parts.push_back(*part);
      }
      return identity->is_custom ? custom_function(Identifier(identity->custom_name), parts)
                                 : make_fn(identity->fn_kind, parts);
    }
  }
  return std::nullopt;
}

std::optional<Expression> rewrite_first(const TermPattern& pattern,
                                        const TermPattern& replacement,
                                        const Expression& expr) {
  if (expr.is_null()) return std::nullopt;
  // Bottom-up: filhos primeiro; o padrão também é tentado no nó já reescrito.
  Expression base = expr;
  bool changed = false;
  if (ast_arg_count(expr) > 0) {
    std::vector<Expression> children;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression child = ast_arg_at(expr, i);
      if (auto rewritten = rewrite_first(pattern, replacement, child)) {
        changed = true;
        children.push_back(*rewritten);
      } else {
        children.push_back(child);
      }
    }
    if (changed) base = Expression(rebuild_node(expr, children, "pattern_rewrite"));
  }
  PatternBindings bindings;
  std::vector<bool> consumed;
  if (!match_pattern(pattern, base, bindings, &consumed))
    return changed ? std::optional<Expression>(base) : std::nullopt;
  auto replacement_value = instantiate(replacement, bindings);
  if (!replacement_value) return std::nullopt;
  // Raiz Add/Mul: os filhos não consumidos são preservados (sobre a lista ACHATADA
  // — associatividade), com o substituto no lugar do primeiro consumido.
  if ((pattern.kind == TermPattern::Kind::Add || pattern.kind == TermPattern::Kind::Mul) &&
      consumed.size() > 1) {
    std::vector<Expression> flat;
    std::vector<Expression> worklist{base};
    while (!worklist.empty()) {
      const Expression cur = worklist.back();
      worklist.pop_back();
      if (cur.type() == base.type() && ast_arg_count(cur) > 0) {
        for (std::size_t i = 0; i < ast_arg_count(cur); ++i) worklist.push_back(ast_arg_at(cur, i));
      } else {
        flat.push_back(cur);
      }
    }
    std::reverse(flat.begin(), flat.end());
    if (consumed.size() != flat.size()) return replacement_value;  // defensivo: nunca inventar
    std::vector<Expression> rebuilt;
    bool placed = false;
    for (std::size_t i = 0; i < flat.size(); ++i) {
      if (consumed[i]) {
        if (!placed) {
          rebuilt.push_back(*replacement_value);
          placed = true;
        }
      } else {
        rebuilt.push_back(flat[i]);
      }
    }
    if (rebuilt.size() == 1) return rebuilt.front();
    return Expression(rebuild_node(base, rebuilt, "pattern_rewrite"));
  }
  return replacement_value;
}


// --- métodos extraídos do header (declarações ficam no .hpp) ---

TermPattern TermPattern::var(const std::string& name) {
    TermPattern p; p.kind = Kind::Var; p.name = name; return p;
  }

TermPattern TermPattern::rational(const Rational& value) {
    TermPattern p; p.kind = Kind::Rational; p.literal = value; return p;
  }

TermPattern TermPattern::symbol(const std::string& name) {
    TermPattern p; p.kind = Kind::Symbol; p.name = name; return p;
  }

TermPattern TermPattern::constant(const std::string& name) {
    TermPattern p; p.kind = Kind::Constant; p.name = name; return p;
  }

TermPattern TermPattern::add(std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Add; p.children = std::move(children); return p;
  }

TermPattern TermPattern::mul(std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Mul; p.children = std::move(children); return p;
  }

TermPattern TermPattern::pow(TermPattern base, TermPattern exponent) {
    TermPattern p; p.kind = Kind::Pow; p.children = {std::move(base), std::move(exponent)};
    return p;
  }

TermPattern TermPattern::fn(FnKind kind, std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Fn; p.fn_kind = kind; p.children = std::move(children);
    return p;
  }

TermPattern TermPattern::custom(const std::string& name, std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Custom; p.name = name; p.children = std::move(children);
    return p;
  }

TermPattern TermPattern::fn_var(const std::string& name, std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::FnVar; p.name = name; p.children = std::move(children);
    return p;
  }

Unifier::Snapshot Unifier::snapshot() const { return {entries.size(), fn_entries.size()}; }

}  // namespace symmath
