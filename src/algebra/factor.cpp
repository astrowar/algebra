// Factor / FactorTerms / FactorList / FactorComplete / FactorContentAndPrimitive — fatoração sobre Q.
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

// Shared product assembly for factor() and factor_report(): content (when != 1) times the
// primitive factors, rebuilt through the atom registry. Single source of the rendering order.
Expression assemble_pieces(const ef::FactorResult& factored, const CanonAtoms& atoms) {
  std::vector<Expression> factors;
  if (!(factored.content == Rational(static_cast<long long>(1))))
    factors.push_back(content_expression(factored.content));
  for (const auto& piece : factored.pieces) {
    const Expression base = ef::rebuild(piece.poly, atoms);
    if (base.is_null() || base == number(1)) continue;   // unit: never appears in the product
    factors.push_back(piece.exponent > 1 ? make_pow(base, number(piece.exponent)) : base);
  }
  return assemble(factors);
}

std::optional<Expression> factor_polynomial(const Expression& expression,
                                            const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized) return std::nullopt;                 // fora do domínio: entrada é a resposta
  if (canon_is_zero(normalized->poly)) return number(0);
  CanonBudget budget{ef::kDefaultBudget};
  const auto factored = ef::factorize(normalized->poly, budget);
  if (!factored) return std::nullopt;
  return assemble_pieces(*factored, normalized->atoms);
}

// [SHC-195] Report-channel implementation: identical mathematics to factor(), but every scan
// interruption is NAMED instead of being published as a completed search over Q.
FrontierReport factor_report_impl(const Expression& expression, const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  // Precedent DES12-F/collect_report: normalization absence (non-polynomial domain or its own
  // resource limit) maps to InvalidArgument "outside_polynomial_domain".
  if (!normalized)
    return FrontierReport{expression, FailureKind::InvalidArgument, "outside_polynomial_domain"};
  if (canon_is_zero(normalized->poly)) return FrontierReport{number(0), FailureKind::None, nullptr};
  CanonBudget budget{ef::kDefaultBudget};
  const char* abort_reason = nullptr;
  const auto factored = ef::factorize(normalized->poly, budget, &abort_reason);
  if (!factored)
    return FrontierReport{expression, FailureKind::ResourceLimit,
                          abort_reason != nullptr ? abort_reason : "scan_interrupted_by_budget"};
  if (abort_reason != nullptr)
    return FrontierReport{expression, FailureKind::ResourceLimit, abort_reason};
  // Completed scan: the assembled form (possibly an honest identity — class-L, failure None).
  return FrontierReport{assemble_pieces(*factored, normalized->atoms), FailureKind::None, nullptr};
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
  // [ALLOC-R1] a chave guarda AtomId; o CONTRATO deste helper continua string-chave (borda com
  // canon_atom_key): resolve o texto pela tabela inversa do interner.
  return atom_key_text(entry.first.front().first);
}

long long min_exponent_of(const CanonPoly& poly, const std::string& atom) {
  long long minimum = -1;
  for (const auto& entry : poly) {
    long long exponent = 0;
    for (const auto& pair : entry.first)
      // [ALLOC-R1] comparação com a string-chave da borda via texto inverso (mesma semântica).
      if (atom_key_text(pair.first) == atom) exponent = pair.second;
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
      // [ALLOC-R1] átomo agora é id; a decisão usa o texto inverso e o expoente vira u32 na chave.
      const long long exponent =
          atom_key_text(pair.first) == atom ? static_cast<long long>(pair.second) - power
                                            : pair.second;
      if (exponent != 0)
        mono.emplace_back(pair.first, static_cast<std::uint32_t>(exponent));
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
    var_mono.emplace(MonoKey{{atom_intern(*atom), static_cast<std::uint32_t>(power)}},
                     Rational(static_cast<long long>(1)));   // [ALLOC-R1] chave internada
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

FrontierReport factor_report(const Expression& expression, const Assumptions& assumptions) {
  return factor_report_impl(expression, assumptions);
}

FrontierReport factor_report(const Expression& expression) {
  return factor_report(expression, Assumptions{});
}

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

FactorTermsResult factor_content_and_primitive(const Expression& expression) {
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