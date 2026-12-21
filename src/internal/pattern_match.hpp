#pragma once
// pattern_match.hpp — UNIFICAÇÃO de termos com metavariáveis sobre a AST.
//
// Conceito: unify(a, b) acha uma substituição σ tal que σ(a) ≡ σ(b)
// sintaticamente — simétrica (variáveis dos dois lados), com occurs-check
// (variável nunca liga a termo que a contém). Add/Mul unificam MODULO AC
// (associatividade + comutatividade): achata-se e casa-se por multiconjunto
// com backtracking (teto: ≤4 filhos no padrão, ≤8 na expressão).
//
// match_pattern usa unificação com SUBCONJUNTO na raiz Add/Mul: os filhos do
// padrão casam uma seleção injetiva dos filhos (achatados) da expressão — é o
// que permite achar `cos²(u)+sin²(u)` dentro de `1+cos²(2k)+sin²(2k)`.
// canonical_unify unifica expand(a) com expand(b): igualdades com F implícito
// (x+y vs -(-x-y)) casam porque a canonicalização distribui o sinal.
//
// Ausência honesta: sem unificação devolve false/nullopt; nunca palpite.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

// Termo de unificação: árvore sobre Add/Mul/Pow/Fn/Custom/FnVar com folhas
// Lit (qualquer outro nó Expression, ex.: Lambda) e variáveis Var. É a forma
// comum de padrões e de expressões levantadas (lift).
struct Term {
  enum class Kind { Var, Lit, Add, Mul, Pow, Fn, Custom, FnVar };
  // Ordem por alinhamento descendente (112 -> 104 B): strings/vetor primeiro,
  // enums de 4 B por último — sem padding interno.
  std::string var_name;               // Kind::Var / Kind::FnVar
  Expression lit{};                   // Kind::Lit
  std::string custom_name;            // Kind::Custom (identidade da função definida)
  std::vector<Term> children;
  Kind kind = Kind::Lit;
  FnKind fn_kind = FnKind::None;      // Kind::Fn
};

// Identidade de função ligada por FnVar: FnKind do catálogo ou nome customizado.
struct FnIdentity {
  bool is_custom = false;
  FnKind fn_kind = FnKind::None;
  std::string custom_name;
};

// Padrão declarativo (construtores legíveis); converte-se para Term via
// pattern_to_term. (Nome TermPattern: `Pattern` já é o motor de padrões da
// face DEC-FUT-03 em engine/patterns.hpp.)
struct TermPattern {
  enum class Kind { Var, Rational, Symbol, Constant, Add, Mul, Pow, Fn, Custom, FnVar };
  // Ordem por alinhamento descendente (120 -> 112 B): string/Rational/vetor primeiro,
  // enums de 4 B por último — sem padding interno.
  std::string name;                   // Var / Symbol / Constant
  Rational literal{};                 // Rational
  std::vector<TermPattern> children;
  Kind kind = Kind::Var;
  FnKind fn_kind = FnKind::None;      // Fn

  static TermPattern var(const std::string& name) {
    TermPattern p; p.kind = Kind::Var; p.name = name; return p;
  }
  static TermPattern rational(const Rational& value) {
    TermPattern p; p.kind = Kind::Rational; p.literal = value; return p;
  }
  static TermPattern symbol(const std::string& name) {
    TermPattern p; p.kind = Kind::Symbol; p.name = name; return p;
  }
  static TermPattern constant(const std::string& name) {
    TermPattern p; p.kind = Kind::Constant; p.name = name; return p;
  }
  static TermPattern add(std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Add; p.children = std::move(children); return p;
  }
  static TermPattern mul(std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Mul; p.children = std::move(children); return p;
  }
  static TermPattern pow(TermPattern base, TermPattern exponent) {
    TermPattern p; p.kind = Kind::Pow; p.children = {std::move(base), std::move(exponent)};
    return p;
  }
  static TermPattern fn(FnKind kind, std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Fn; p.fn_kind = kind; p.children = std::move(children);
    return p;
  }
  // Função definida pelo usuário (custom_function): casa por IDENTIDADE de
  // nome — f(x) não casa g(x), mesmo com fn_kind None nos dois.
  static TermPattern custom(const std::string& name, std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::Custom; p.name = name; p.children = std::move(children);
    return p;
  }
  // Metavariável de FUNÇÃO: casa qualquer Fn/Custom, ligando sua identidade.
  // F(x)*g(x) contra Sin(x)*Cos(8)*Sqrt(x): com x compartilhado, só
  // [Sin(x), Sqrt(x)] casa (Cos(8) quebra a consistência de x).
  static TermPattern fn_var(const std::string& name, std::vector<TermPattern> children) {
    TermPattern p; p.kind = Kind::FnVar; p.name = name; p.children = std::move(children);
    return p;
  }
};

// Substituição de unificação: nome -> Term (variáveis de termo) e nome ->
// FnIdentity (metavariáveis de função), com occurs-check e encadeamento.
struct Unifier {
  std::vector<std::pair<std::string, Term>> entries;
  std::vector<std::pair<std::string, FnIdentity>> fn_entries;
  bool bind(const std::string& name, const Term& term);   // false se occurs-check falha
  const Term* lookup(const std::string& name) const;
  bool bind_fn(const std::string& name, const FnIdentity& identity);
  const FnIdentity* lookup_fn(const std::string& name) const;
  const Term& deref(const Term& term) const;             // segue cadeias de variáveis
  using Snapshot = std::pair<std::size_t, std::size_t>;   // (termos, funções)
  void rollback(Snapshot snapshot);
  Snapshot snapshot() const { return {entries.size(), fn_entries.size()}; }
};

// Levanta uma Expression para Term (Add/Mul/Pow/Fn estruturais; resto = Lit).
Term lift(const Expression& expr);
Term pattern_to_term(const TermPattern& pattern);
// Instancia um Term com a substituição (Var -> ligado). nullopt se Var livre.
std::optional<Expression> instantiate_term(const Term& term, const Unifier& unifier);

// Unifica dois termos. Em modo `subset_root` (só válido quando a raiz de `a` é
// Add/Mul), os filhos de `a` casam uma seleção injetiva dos de `b` e `consumed`
// (quando não-nulo) marca quais filhos de `b` foram consumidos.
bool unify(const Term& a, const Term& b, Unifier& unifier, bool subset_root = false,
           std::vector<bool>* consumed = nullptr);

// Unificação de expressões (exacta, sem subconjunto). `unify_canonical`
// canoniza os dois lados com expand(simplify(·)) antes — x+y unifica com
// -(-x-y), e g(4x)+f(x) unifica com g(x+3x)+f(cos(0)*x).
bool unify_expressions(const Expression& a, const Expression& b, Unifier& unifier);
bool unify_canonical(const Expression& a, const Expression& b, Unifier& unifier);

// Ligações nome -> Expression (ponte para templates de substituição), mais
// ligações de FnVar (nome -> FnIdentity).
struct PatternBindings {
  std::vector<std::pair<std::string, Expression>> entries;
  std::vector<std::pair<std::string, FnIdentity>> fn_entries;
  bool bind(const std::string& name, const Expression& value);
  const Expression* find(const std::string& name) const;
  const FnIdentity* find_fn(const std::string& name) const;
};

// Casa `pattern` contra `expr` via unificação (subconjunto na raiz Add/Mul).
// `consumed` marca os filhos ACHATADOS de `expr` consumidos (só Add/Mul raiz).
bool match_pattern(const TermPattern& pattern, const Expression& expr,
                   PatternBindings& bindings, std::vector<bool>* consumed = nullptr);

// Um match: ligações + filhos ACHATADOS consumidos (Add/Mul raiz; vazio demais).
struct PatternMatch {
  PatternBindings bindings;
  std::vector<bool> consumed;
};

// Enumera TODOS os matches distintos de `pattern` em `expr` (não só o primeiro):
// sin²(2)+cos²(2)+cos²(2) tem DOIS matches (o par com o primeiro ou o segundo
// cos²). Com `canonical`, `expr` é canonizada (expand(simplify(·))) antes:
// sin²(2) casa cos²(1+1) só assim. Teto de 16 resultados.
std::vector<PatternMatch> match_all(const TermPattern& pattern, const Expression& expr,
                                    bool canonical = false);

// Instancia um template de substituição com as ligações. Var sem ligação ⇒
// std::nullopt (template não instanciável, nunca palpite).
std::optional<Expression> instantiate(const TermPattern& templ,
                                      const PatternBindings& bindings);

// Reescreve a PRIMEIRA ocorrência (bottom-up) de `pattern` em `expr` pelo
// template `replacement`. Sem ocorrência devolve std::nullopt. Raiz Add/Mul:
// reconstruída ACHATADA (associatividade), preservando os não consumidos.
std::optional<Expression> rewrite_first(const TermPattern& pattern,
                                        const TermPattern& replacement,
                                        const Expression& expr);

}  // namespace symmath
