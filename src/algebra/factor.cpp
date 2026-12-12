// Factor / FactorTerms / FactorList / FactorComplete / FactorTermsList — fatoração sobre Q.
//
// Pipeline (tudo via internal/poly_canon + helpers privados de expand_factor_detail):
//   normaliza -> conteúdo de Gauss -> try-division por raízes racionais exatas (univariado,
//   teorema da raiz racional) -> diferença de quadrados a²−b² (multivariado) -> irreducível.
// Honestidade: o que não fatora sobre Q devolve a forma irredutível remanescente; formas fora do
// domínio polinomial voltam intactas. Ausência ≠ palpite.
#include "symmath/algebra/factor.hpp"

#include <optional>
#include <string>
#include <vector>

#include "algebra/expand_factor_detail.hpp"

namespace symmath {

namespace {

// Monta o produto final: conteúdo (quando != 1) vezes os fatores primitivos.
Expression assemble(std::vector<Expression> factors) {
  if (factors.empty()) return number(1);
  if (factors.size() == 1) return factors[0];
  return make_mul(factors);
}

Expression content_expression(const Rational& content) {
  return rational(content.numerator(), content.denominator());
}

std::optional<Expression> factor_polynomial(const Expression& expression,
                                            const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized) return std::nullopt;                 // fora do domínio: entrada é a resposta
  if (canon_is_zero(normalized->poly)) return number(0);
  CanonBudget budget{ef::kDefaultBudget};
  const auto factored = ef::factorize(normalized->poly, budget);
  if (!factored) return std::nullopt;
  std::vector<Expression> factors;
  if (!(factored->content == Rational(static_cast<long long>(1))))
    factors.push_back(content_expression(factored->content));
  for (const auto& piece : factored->pieces) {
    const Expression base = ef::rebuild(piece.poly, normalized->atoms);
    if (base.is_null() || base == number(1)) continue;   // unidade: não aparece no produto
    factors.push_back(piece.exponent > 1 ? make_pow(base, number(piece.exponent)) : base);
  }
  return assemble(factors);
}

// Chave-átomo da variável em factor_terms: exige que `variable` normalize a um átomo puro
// (expoente 1, coeficiente 1). Qualquer outra forma => ausência honesta (entrada devolvida).
std::optional<std::string> variable_atom_key(const Expression& variable,
                                             const Assumptions& assumptions) {
  CanonAtoms registry;
  CanonBudget budget{ef::kDefaultBudget};
  const auto poly = canon_polynomial(variable, assumptions, budget, &registry);
  if (!poly || poly->size() != 1) return std::nullopt;
  const auto& entry = *poly->begin();
  if (entry.first.size() != 1 || entry.second != Rational(static_cast<long long>(1)))
    return std::nullopt;
  return entry.first.front().first;
}

long long min_exponent_of(const CanonPoly& poly, const std::string& atom) {
  long long minimum = -1;
  for (const auto& entry : poly) {
    long long exponent = 0;
    for (const auto& pair : entry.first)
      if (pair.first == atom) exponent = pair.second;
    if (minimum < 0 || exponent < minimum) minimum = exponent;
  }
  return minimum < 0 ? 0 : minimum;
}

// Resto após retirar (conteúdo, potência mínima da variável): coeficientes escalados por 1/c e
// expoentes da variável reduzidos em m; monômios sem a variável ficam com expoente zero.
CanonPoly strip_var_power(const CanonPoly& poly, const std::string& atom, long long power,
                          const Rational& content) {
  const Rational inverse = ef::reciprocal(content);
  CanonPoly rest;
  for (const auto& entry : poly) {
    MonoKey mono;
    for (const auto& pair : entry.first) {
      const long long exponent = pair.first == atom ? pair.second - power : pair.second;
      if (exponent != 0) mono.emplace_back(pair.first, static_cast<int>(exponent));
    }
    rest.emplace(mono, ef::scale_coefficient(entry.second, inverse));
  }
  return rest;
}

Expression factor_terms_impl(const Expression& expression, const Expression& variable,
                             const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized || canon_is_zero(normalized->poly)) return expression;
  const auto atom = variable_atom_key(variable, assumptions);
  if (!atom) return expression;
  const long long power = min_exponent_of(normalized->poly, *atom);
  const Rational content = ef::content_of(normalized->poly);
  std::vector<Expression> factors;
  if (!(content == Rational(static_cast<long long>(1)))) factors.push_back(content_expression(content));
  if (power > 0) {
    CanonPoly var_mono;
    var_mono.emplace(MonoKey{{*atom, static_cast<int>(power)}}, Rational(static_cast<long long>(1)));
    factors.push_back(ef::rebuild(var_mono, normalized->atoms));
  }
  const CanonPoly rest = strip_var_power(normalized->poly, *atom, power, content);
  if (!rest.empty()) {
    const Expression rest_expr = ef::rebuild(rest, normalized->atoms);
    if (rest_expr.is_null() || rest_expr == number(1)) return assemble(factors);
    factors.push_back(rest_expr);
  }
  return assemble(factors);
}

}  // namespace

Expression factor(const Expression& expression, const Assumptions& assumptions) {
  const auto result = factor_polynomial(expression, assumptions);
  return result ? *result : expression;
}

Expression factor(const Expression& expression) { return factor(expression, Assumptions{}); }

Expression factor_complete(const Expression& expression, const Assumptions& assumptions) {
  // Fatoração completa SOBRE Q. GAP documentado: extensões algébricas radicais (ex. x²−2 como
  // (x−√2)(x+√2)) exigiriam construir radicais nos fatores — fora do escopo 3a; devolve-se a
  // forma completa-over-Q, honesta sob as hipóteses dadas à normalização.
  return factor(expression, assumptions);
}

Expression factor_complete(const Expression& expression) {
  return factor_complete(expression, Assumptions{});
}

Expression factor_terms(const Expression& expression, const Expression& variable) {
  return factor_terms_impl(expression, variable, Assumptions{});
}

std::vector<FactorEntry> factor_list(const Expression& expression) {
  std::vector<FactorEntry> entries;
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized || canon_is_zero(normalized->poly)) return entries;   // ausência explícita
  CanonBudget budget{ef::kDefaultBudget};
  const auto factored = ef::factorize(normalized->poly, budget);
  if (!factored) return entries;
  if (!(factored->content == Rational(static_cast<long long>(1))))
    entries.push_back({content_expression(factored->content), 1});
  for (const auto& piece : factored->pieces) {
    const Expression base = ef::rebuild(piece.poly, normalized->atoms);
    if (base.is_null() || base == number(1)) continue;
    entries.push_back({base, piece.exponent});
  }
  return entries;
}

FactorTermsResult factor_terms_list(const Expression& expression) {
  FactorTermsResult result;   // ausências explícitas por padrão
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized || canon_is_zero(normalized->poly)) return result;
  // Divisão sem convenção de sinal: conteúdo positivo de Gauss; o sinal vive na parte primitiva.
  const Rational content = ef::content_of(normalized->poly);
  result.content = content_expression(content);
  result.primitive_part =
      ef::rebuild(ef::scale_poly(normalized->poly, ef::reciprocal(content)), normalized->atoms);
  if (result.primitive_part.is_null()) result = FactorTermsResult{};
  return result;
}

}  // namespace symmath