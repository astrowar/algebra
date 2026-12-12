// Normalizador polinomial privado do core-integrity: forma canônica exata para provas de
// equivalência (equivalent(l,r) ⟺ canônico(l - r) == 0). Autocontido em core: nenhuma
// dependência de src/algebra (regra de direção de dependência).
//
// Honestidade estrutural: tudo que NÃO é polynomializável devolve std::nullopt
// (Numeric aproximado, expoente fraco/negativo, Lambda/Apply/Hold/List/Derivative/
// Extended/Piecewise/Inactive/RootOf/Complex). Ausência ≠ palpite: quem chama decide o fallback.
#include "core/equivalence_canon.hpp"

#include <cstdint>
#include <cstring>
#include <iterator>

#include "symmath/core/identifier.hpp"

namespace symmath {

bool canon_budget_spend(CanonBudget& budget, std::size_t units) {
  if (units > budget.limit - std::min(budget.used, budget.limit)) return false;
  budget.used += units;
  return budget.used <= budget.limit;
}

namespace {

constexpr int kMaxDepth = 64;            // profundidade máxima da chave estrutural
constexpr long long kMaxMonomialExponent = 1000000;   // trava anti-soufflement

// --- Aritmética rational privada (Rational não expõe operadores aritméticos) ---

Rational rat_one() { return Rational(static_cast<long long>(1)); }

Rational rat_neg(const Rational& a) { return Rational(-a.numerator(), a.denominator()); }

// A normalização vive UMA vez no construtor de Rational: pré-reduzir com igcd seria dupla redução.
Rational rat_add(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

Rational rat_mul(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
}

bool rat_is_nonneg_integer(const Rational& r, long long* out) {
  if (r.denominator() != rat_one()) return false;
  const Integer& n = r.numerator();
  if (n.sign() < 0 || !n.fits_long_long()) return false;
  *out = n.to_long_long();
  return true;
}

// --- Chaves determinísticas de átomos -----------------------------------------
//
// expressao_key produz um texto INJETIVO sobre os campos semânticos do nó (não depende de
// hash nem de float): mesma árvore => mesma chave; árvores distintas => chaves distintas.
// Retorna "" quando o orçamento/profundidade esgota (falha explícita, nunca truncamento).

std::string numeric_bits_key(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  static const char* hex = "0123456789abcdef";
  std::string out(16, '0');
  for (int i = 15; i >= 0; --i) {
    out[static_cast<std::size_t>(i)] = hex[bits & 0xF];
    bits >>= 4;
  }
  return out;
}

std::string args_key(const Expression& expr, CanonBudget& budget, int depth);

std::string node_key(const Expression& expr, CanonBudget& budget, int depth) {
  if (!canon_budget_spend(budget, 1) || depth > kMaxDepth) return "";
  std::string head = std::to_string(static_cast<int>(expr.type()));
  if (expr.type() == NodeType::Fn) {
    // Fn carrega DOIS discriminantes além do tipo: catálogo (enum) e identidade de usuário.
    head += "#" + std::to_string(static_cast<int>(expr.fn_kind())) + "#" +
            std::string(expr.node()->fn_identity.text());
  }
  std::string key = head + "(";
  for (const Expression& arg : expr.args()) {
    const std::string child = args_key(arg, budget, depth + 1);
    if (child.empty()) return "";
    key += child + ",";
  }
  key += ")";
  return key;
}

std::string leaf_key(const Expression& expr) {
  switch (expr.type()) {
    case NodeType::Rational: {
      const Rational r = expr.rational_value();
      return "R" + r.numerator().to_decimal() + "/" + r.denominator().to_decimal();
    }
    case NodeType::Symbol:
    case NodeType::Constant: {
      const Identifier id = expr.symbol_identity();
      return std::string(expr.type() == NodeType::Symbol ? "S" : "C") + "#" +
             std::string(id.text()) + "@" + std::to_string(static_cast<int>(id.origin()));
    }
    case NodeType::Numeric:
      return "N#" + numeric_bits_key(expr.numeric_payload());
    case NodeType::Extended:
      return "X#" + std::to_string(static_cast<int>(extended_kind_of(expr)));
    default:
      return "";
  }
}

std::string args_key(const Expression& expr, CanonBudget& budget, int depth) {
  const std::string leaf = leaf_key(expr);
  if (!leaf.empty()) return leaf;
  return node_key(expr, budget, depth);
}

std::optional<std::string> atom_key(const Expression& expr, CanonBudget& budget) {
  const auto type = expr.type();
  if (type != NodeType::Symbol && type != NodeType::Constant && type != NodeType::Fn)
    return std::nullopt;
  const std::string key = args_key(expr, budget, 0);
  if (key.empty()) return std::nullopt;
  return key;
}

// --- Operações sobre monômios -------------------------------------------------

MonoKey mono_single(const std::string& atom) { return MonoKey{{atom, 1}}; }

CanonPoly poly_one() { return CanonPoly{{MonoKey{}, rat_one()}}; }

bool exponent_overflow(int current, int added) {
  const long long total = static_cast<long long>(current) + added;
  return total > kMaxMonomialExponent;
}

// Produto de dois monômios ordenados (fusão de duas sequências ordenadas por chave).
std::optional<MonoKey> mono_mul(const MonoKey& left, const MonoKey& right) {
  MonoKey merged;
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < left.size() || j < right.size()) {
    const bool left_only =
        j >= right.size() || (i < left.size() && left[i].first < right[j].first);
    const bool right_only =
        i >= left.size() || (j < right.size() && right[j].first < left[i].first);
    if (left_only) {
      merged.emplace_back(left[i].first, left[i].second);
      ++i;
    } else if (right_only) {
      merged.emplace_back(right[j].first, right[j].second);
      ++j;
    } else {
      if (exponent_overflow(left[i].second, right[j].second)) return std::nullopt;
      merged.emplace_back(left[i].first, left[i].second + right[j].second);
      ++i;
      ++j;
    }
  }
  return merged;
}

CanonPoly prune_zero(CanonPoly poly) {
  for (auto it = poly.begin(); it != poly.end();)
    it = it->second.is_zero() ? poly.erase(it) : std::next(it);
  return poly;
}

// --- Recursão principal --------------------------------------------------------

std::optional<CanonPoly> atom_poly(const Expression& expr, CanonBudget& budget) {
  const auto atom = atom_key(expr, budget);
  if (!atom) return std::nullopt;
  CanonPoly poly;
  poly.emplace(mono_single(*atom), rat_one());
  return poly;
}

void collect_add_terms(const Expression& expr, std::vector<Expression>& terms) {
  if (expr.type() == NodeType::Add) {
    for (const Expression& term : expr.args()) collect_add_terms(term, terms);
    return;
  }
  terms.push_back(expr);
}

std::optional<CanonPoly> sum_poly(const std::vector<Expression>& terms,
                                  const Assumptions& assumptions, CanonBudget& budget) {
  CanonPoly acc;
  for (const Expression& term : terms) {
    const auto part = canon_polynomial(term, assumptions, budget);
    if (!part) return std::nullopt;
    acc = canon_poly_add(acc, *part);
  }
  return acc;
}

std::optional<CanonPoly> product_poly(const std::vector<Expression>& factors,
                                      const Assumptions& assumptions, CanonBudget& budget) {
  CanonPoly acc = poly_one();
  for (const Expression& factor : factors) {
    const auto part = canon_polynomial(factor, assumptions, budget);
    if (!part) return std::nullopt;
    // SOMENTE com todos os fatores validados o zero pode absorver: pular a checagem dos
    // demais proveria 0*(1/x) == 0 — mentira de domínio (a forma fora do polinômio deixa
    // de ser vista). Validação primeiro, absorção depois.
    if (acc.empty()) continue;
    const auto next = canon_poly_mul(acc, *part, budget);
    if (!next) return std::nullopt;
    acc = *next;
  }
  return acc;
}

// (b^m)^q -> b^(m*q) apenas com positive(b) declarado: sob hipótese falsa ((-2)^2)^(1/2)=2≠-2.
std::optional<Expression> fold_power_of_power(const Expression& base, const Rational& outer,
                                             const Assumptions& assumptions) {
  if (base.type() != NodeType::Pow) return std::nullopt;
  const auto inner = base.args();
  if (inner.size() != 2 || inner[1].type() != NodeType::Rational) return std::nullopt;
  if (!assumptions.has_positive(inner[0])) return std::nullopt;
  const Rational combined = rat_mul(inner[1].rational_value(), outer);
  long long exponent = 0;
  if (!rat_is_nonneg_integer(combined, &exponent)) return std::nullopt;
  return make_pow(inner[0], number(exponent));
}

std::optional<std::pair<Expression, long long>> pow_normalized(const Expression& expr,
                                                              const Assumptions& assumptions) {
  const auto args = expr.args();
  if (args.size() != 2) return std::nullopt;
  long long direct = 0;
  if (args[1].type() == NodeType::Rational && rat_is_nonneg_integer(args[1].rational_value(), &direct)) {
    if (direct > kMaxMonomialExponent) return std::nullopt;   // trava anti-soufflement
    return std::make_pair(args[0], direct);
  }
  if (args[1].type() != NodeType::Rational) return std::nullopt;
  const auto folded = fold_power_of_power(args[0], args[1].rational_value(), assumptions);
  if (!folded) return std::nullopt;
  const auto inner_args = folded->args();
  long long merged = 0;
  if (!rat_is_nonneg_integer(inner_args[1].rational_value(), &merged)) return std::nullopt;
  if (merged > kMaxMonomialExponent) return std::nullopt;
  return std::make_pair(inner_args[0], merged);
}

std::optional<CanonPoly> int_pow(const CanonPoly& base, long long exponent, CanonBudget& budget) {
  if (exponent == 0) return base.empty() ? std::optional<CanonPoly>{} : poly_one();   // 0^0 é indeterminado
  CanonPoly result = poly_one();
  CanonPoly factor = base;
  unsigned long long rem = static_cast<unsigned long long>(exponent);
  while (rem > 0) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    if ((rem & 1ULL) != 0) {
      const auto next = canon_poly_mul(result, factor, budget);
      if (!next) return std::nullopt;
      result = *next;
    }
    rem >>= 1;
    if (rem == 0) break;
    const auto squared = canon_poly_mul(factor, factor, budget);
    if (!squared) return std::nullopt;
    factor = *squared;
  }
  return result;
}

std::optional<CanonPoly> poly_pow(const Expression& expr, const Assumptions& assumptions,
                                  CanonBudget& budget) {
  const auto normalized = pow_normalized(expr, assumptions);
  if (!normalized) return std::nullopt;
  const auto base = canon_polynomial(normalized->first, assumptions, budget);
  if (!base) return std::nullopt;
  return int_pow(*base, normalized->second, budget);
}

}  // namespace

bool canon_is_zero(const CanonPoly& poly) {
  for (const auto& entry : poly)
    if (!entry.second.is_zero()) return false;
  return true;
}

std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  switch (expr.type()) {
    case NodeType::Rational: {
      const Rational value = expr.rational_value();
      CanonPoly poly;
      if (!value.is_zero()) poly.emplace(MonoKey{}, value);
      return poly;
    }
    case NodeType::Symbol:
    case NodeType::Constant:
    case NodeType::Fn:
      return atom_poly(expr, budget);
    case NodeType::Add: {
      std::vector<Expression> terms;
      collect_add_terms(expr, terms);
      return sum_poly(terms, assumptions, budget);
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      for (const Expression& factor : expr.args()) {
        if (factor.type() == NodeType::Mul)
          for (const Expression& nested : factor.args()) factors.push_back(nested);
        else
          factors.push_back(factor);
      }
      return product_poly(factors, assumptions, budget);
    }
    case NodeType::Pow:
      return poly_pow(expr, assumptions, budget);
    default:
      return std::nullopt;   // forma fora do domínio polinomial: ausência honesta
  }
}

CanonPoly canon_poly_add(const CanonPoly& left, const CanonPoly& right) {
  CanonPoly merged = left;
  for (const auto& [mono, coeff] : right) {
    auto slot = merged.find(mono);
    if (slot == merged.end()) merged.emplace(mono, coeff);
    else slot->second = rat_add(slot->second, coeff);
  }
  return prune_zero(merged);
}

CanonPoly canon_poly_sub(const CanonPoly& left, const CanonPoly& right) {
  CanonPoly negated;
  for (const auto& [mono, coeff] : right) negated.emplace(mono, rat_neg(coeff));
  return canon_poly_add(left, negated);
}

std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        CanonBudget& budget) {
  if (left.empty() || right.empty()) return CanonPoly{};   // zero absorve
  CanonPoly acc;
  for (const auto& [mono_l, coeff_l] : left) {
    for (const auto& [mono_r, coeff_r] : right) {
      if (!canon_budget_spend(budget, 1)) return std::nullopt;
      const auto merged = mono_mul(mono_l, mono_r);
      if (!merged) return std::nullopt;
      const Rational coefficient = rat_mul(coeff_l, coeff_r);
      auto slot = acc.find(*merged);
      if (slot == acc.end()) acc.emplace(*merged, coefficient);
      else slot->second = rat_add(slot->second, coefficient);
    }
  }
  return prune_zero(acc);
}

}  // namespace symmath