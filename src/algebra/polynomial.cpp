// Inspecao de polinomios sobre a camada canonica compartilhada (internal/poly_canon):
// Collect, Coefficient*, MonomialList/TermsList, Exponent/Degree e divisao/gcd
// polinomiais. Toda verdade de forma-canônica vem do normalizador unico; fora do dominio
// polinomial as consultas devolvem AUSENCIA explicita (null/vazio/flag honesto).
#include "symmath/algebra/polynomial.hpp"

#include <algorithm>

#include "algebra/simplify_detail.hpp"

namespace symmath {

namespace {

using algebra_detail::AtomMap;
using algebra_detail::collect_atoms;
using algebra_detail::poly_degree_in;
using algebra_detail::poly_gcd;
using algebra_detail::poly_univariate_in;
using algebra_detail::rat_to_expr;
using algebra_detail::render_poly;

constexpr std::size_t kWorkBudget = 4096;

// Contexto pronto para consulta/renderização: canon + mapa chave->subarvore original.
struct PolyContext {
  CanonPoly poly;
  AtomMap atoms;
};

std::optional<PolyContext> canonicalize(const Expression& expr) {
  if (expr.is_null()) return std::nullopt;
  CanonBudget canon_budget{kWorkBudget};
  const auto poly = canon_polynomial(expr, Assumptions(), canon_budget);
  if (!poly) return std::nullopt;
  CanonBudget atom_budget{kWorkBudget};
  auto atoms = collect_atoms(expr, atom_budget);
  // Polinômio sem átomos (zero/constante) é legítimo: mapa vazio basta para renderizar.
  if (!atoms && !canon_is_zero(*poly)) return std::nullopt;
  return PolyContext{*poly, atoms ? *atoms : AtomMap{}};
}

// Funções elementares na árvore: para Degree/Exponent a resposta honesta é
// "não é polinômio" (P05: sin(x)+x), mesmo que o canon as trate como átomos.
bool has_elementary_fn(const Expression& expr) {
  if (expr.type() == NodeType::Fn) return true;
  for (const Expression& arg : expr.args())
    if (has_elementary_fn(arg)) return true;
  return false;
}

std::optional<std::string> atom_of(const Expression& variable) {
  if (variable.is_null()) return std::nullopt;
  CanonBudget budget{kWorkBudget};
  return canon_atom_key(variable, budget);
}

// Posição do monômio "esta variável com expoente n": exige exatamente uma ocorrência da
// chave; os demais átomos seguem como coeficientes (semântica de Coefficient do Wolfram).
// n == 0 aceita também monômios SEM a chave (é o termo constante).
std::optional<MonoKey> mono_rest_for(const MonoKey& mono, const std::string& key, long long n) {
  long long seen = 0;
  long long exponent = -1;
  for (const auto& [atom, exp] : mono)
    if (atom == key) {
      ++seen;
      exponent = exp;
    }
  if (seen == 1 && exponent == n) {
    MonoKey rest;
    for (const auto& [atom, exp] : mono)
      if (atom != key) rest.emplace_back(atom, exp);
    return rest;
  }
  if (seen == 0 && n == 0) return mono;
  return std::nullopt;
}

std::optional<CanonPoly> accumulate_coefficient(const CanonPoly& poly, const std::string& key,
                                                long long n) {
  CanonPoly acc;
  bool found = false;
  for (const auto& [mono, coeff] : poly) {
    const auto rest = mono_rest_for(mono, key, n);
    if (!rest) continue;
    acc = canon_poly_add(acc, CanonPoly{{*rest, coeff}});
    found = true;
  }
  if (!found) return std::nullopt;      // ausência explícita, nunca zero mágico
  return acc;
}

// Variáveis ordenadas por chave-átomo: alinhamento determinístico das coordenadas em
// coefficient_rules (expoentes alinhados a esta lista ordenada).
std::vector<std::string> sorted_variables(const CanonPoly& poly) {
  std::vector<std::string> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

long long exponent_of_variable(const MonoKey& mono, const std::string& key) {
  for (const auto& [atom, exp] : mono)
    if (atom == key) return exp;
  return 0;
}

void flatten_add_terms(const Expression& expr, std::vector<Expression>& out) {
  if (expr.type() == NodeType::Add)
    for (const Expression& term : expr.args()) flatten_add_terms(term, out);
  else
    out.push_back(expr);
}

// Um átomo compartilhado entre os dois operandos, caso exista exatamente um.
std::optional<std::string> shared_atom_key(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<std::string> left = sorted_variables(lhs);
  const std::vector<std::string> right = sorted_variables(rhs);
  std::optional<std::string> shared;
  for (const std::string& key : left)
    if (std::find(right.begin(), right.end(), key) != right.end()) {
      if (shared) return std::nullopt;   // mais de um candidato: sem escolha determinística
      shared = key;
    }
  return shared;
}

std::pair<std::optional<Expression>, std::optional<Expression>> divide_full(
    const Expression& numerator, const Expression& denominator, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto lhs = canonicalize(numerator);
  const auto rhs = canonicalize(denominator);
  if (!key || !lhs || !rhs || canon_is_zero(rhs->poly)) return {};
  // Divisão suportada no domínio univariado da variável declarada (gap documentado no relatório).
  if (!poly_univariate_in(lhs->poly, *key) || !poly_univariate_in(rhs->poly, *key)) return {};
  CanonBudget budget{kWorkBudget};
  const auto result = canon_poly_div(lhs->poly, rhs->poly, budget);
  if (!result) return {};
  return {render_poly(result->first, lhs->atoms), render_poly(result->second, lhs->atoms)};
}

}  // namespace

Expression collect(const Expression& expression, const Expression& variable) {
  return collect(expression, std::vector<Expression>{variable});
}

Expression collect(const Expression& expression, const std::vector<Expression>& variables) {
  const auto context = canonicalize(expression);
  if (!context) return expression;                 // fora do domínio: identidade honesta
  for (const Expression& variable : variables)
    if (!atom_of(variable)) return expression;     // variável não atomicizável: nada fabricado
  const auto rendered = render_poly(context->poly, context->atoms);
  return rendered ? *rendered : expression;
}

Expression coefficient(const Expression& expression, const Expression& variable) {
  return coefficient(expression, variable, 1);
}

Expression coefficient(const Expression& expression, const Expression& variable, long long n) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || n < 0) return Expression();
  const auto acc = accumulate_coefficient(context->poly, *key, n);
  if (!acc) return Expression();                   // coeficiente ausente é NULL, não zero mágico
  const auto rendered = render_poly(*acc, context->atoms);
  return rendered ? *rendered : Expression();
}

std::vector<Expression> coefficient_list(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || !poly_univariate_in(context->poly, *key)) return {};
  const long long top = std::max(poly_degree_in(context->poly, *key), 0LL);
  std::vector<Expression> coefficients;
  for (long long power = 0; power <= top; ++power) {
    const auto picked = coefficient(expression, variable, power);
    coefficients.push_back(picked.is_null() ? number(0) : picked);
  }
  return coefficients;
}

std::vector<CoefficientRule> coefficient_rules(const Expression& expression) {
  const auto context = canonicalize(expression);
  if (!context) return {};
  const std::vector<std::string> variables = sorted_variables(context->poly);
  std::vector<CoefficientRule> rules;
  for (const auto& [mono, coeff] : context->poly) {
    CoefficientRule rule;
    for (const std::string& variable : variables)
      rule.exponents.push_back(exponent_of_variable(mono, variable));
    rule.coefficient = rat_to_expr(coeff);
    rules.push_back(rule);
  }
  return rules;
}

std::vector<Expression> monomial_list(const Expression& expression) {
  const auto context = canonicalize(expression);
  if (!context) return {};
  std::vector<Expression> monomials;
  for (const auto& [mono, coeff] : context->poly) {
    if (mono.empty()) continue;                    // o termo constante não é monômio de variável
    const auto bare = render_poly(CanonPoly{{mono, Rational(1)}}, context->atoms);
    if (bare) monomials.push_back(*bare);
  }
  return monomials;
}

std::vector<Expression> terms_list(const Expression& expression) {
  std::vector<Expression> terms;
  flatten_add_terms(expression, terms);
  return terms;
}

Expression exponent(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context) return Expression();
  const long long found = poly_degree_in(context->poly, *key);
  return found < 0 ? Expression() : number(found);
}

DegreeResult degree(const Expression& expression, const Expression& variable) {
  DegreeResult result;
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || has_elementary_fn(expression)) return result;   // nao-polynomial honesto
  result.is_polynomial = true;
  if (canon_is_zero(context->poly)) {
    result.is_zero = true;
    return result;
  }
  result.degree = std::max(poly_degree_in(context->poly, *key), 0LL);
  return result;
}

Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable) {
  return divide_full(numerator, denominator, variable).first.value_or(Expression());
}

Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable) {
  return divide_full(numerator, denominator, variable).second.value_or(Expression());
}

Expression polynomial_gcd(const Expression& a, const Expression& b) {
  const auto lhs = canonicalize(a);
  const auto rhs = canonicalize(b);
  if (!lhs || !rhs) return Expression();
  const auto shared = shared_atom_key(lhs->poly, rhs->poly);
  if (!shared) return Expression();              // sem átomo comum único: gcd indeterminado
  CanonBudget budget{kWorkBudget};
  const auto gcd = poly_gcd(lhs->poly, rhs->poly, budget);
  if (!gcd) return Expression();
  AtomMap atoms = lhs->atoms;
  for (const auto& [key, expr] : rhs->atoms) atoms.emplace(key, expr);
  const auto rendered = render_poly(*gcd, atoms);
  return rendered ? *rendered : Expression();
}

}  // namespace symmath