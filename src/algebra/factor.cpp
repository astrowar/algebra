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

/**
 * @details Monta o produto final de fatores fatorados.
 * @param factors Fatores do produto.
 * @return Número 1 para lista vazia, fator único para um fator, ou produto make_mul caso contrário.
 */
Expression assemble(const std::vector<Expression>& factors) {   // [CONSTREF] só lê os fatores
  if (factors.empty()) return number(1);
  if (factors.size() == 1) return factors[0];
  return make_mul(factors);
}

/**
 * @details Constrói a expressão racional de um conteúdo de Gauss.
 * @param content Racional de conteúdo.
 * @return Expressão racional com numerador e denominador do conteúdo.
 */
Expression content_expression(const Rational& content) {
  return rational(content.numerator(), content.denominator());
}

/**
 * @details Monta o produto final de um resultado de fatoração com conteúdo e peças.
 * @param factored Resultado de fatoração.
 * @param atoms Registro de átomos para reconstrução.
 * @return Produto com conteúdo não unitário e peças reconstruídas com multiplicidades.
 */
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

// Motivo de ausência de factor_polynomial: distingue domínio (entrada é a resposta) de
// interrupção por orçamento — o canal report precisa nomear os dois de forma diferente.
enum class FactorFail { None, OutsideDomain, Interrupted };

/**
 * @details Fatora um polinômio sobre Q nomeando ausência por domínio ou por interrupção.
 * @param expression Expressão a fatorar.
 * @param assumptions Hipóteses usadas na normalização.
 * @param fail Destino opcional do motivo de ausência.
 * @param abort_reason Destino opcional do motivo nomeado de interrupção.
 * @return Forma fatorada quando a normalização e a fatoração concluem; nullopt fora do domínio ou sob interrupção, com zero devolvido como número 0.
 */
std::optional<Expression> factor_polynomial(const Expression& expression,
                                            const Assumptions& assumptions,
                                            FactorFail* fail = nullptr,
                                            const char** abort_reason = nullptr) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized) {                                    // fora do domínio: entrada é a resposta
    if (fail) *fail = FactorFail::OutsideDomain;
    return std::nullopt;
  }
  if (canon_is_zero(normalized->poly)) return number(0);
  CanonBudget budget{ef::kDefaultBudget};
  const auto factored = ef::factorize(normalized->poly, budget, abort_reason);
  if (!factored) {
    if (fail) *fail = FactorFail::Interrupted;
    return std::nullopt;
  }
  return assemble_pieces(*factored, normalized->atoms);
}

/**
 * @details Relata a fatoração delegando a factor_polynomial e traduzindo a ausência nomeada.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return FrontierReport com a forma fatorada em sucesso; InvalidArgument fora do domínio e ResourceLimit com motivo nomeado em interrupção.
 */
FrontierReport factor_report_impl(const Expression& expression, const Assumptions& assumptions) {
  FactorFail fail = FactorFail::None;
  const char* abort_reason = nullptr;
  const auto result = factor_polynomial(expression, assumptions, &fail, &abort_reason);
  if (!result) {
    if (fail == FactorFail::OutsideDomain)
      // Precedent DES12-F/collect_report: normalização ausente (domínio não-polinomial ou
      // limite de recurso próprio) => InvalidArgument "outside_polynomial_domain".
      return FrontierReport{expression, FailureKind::InvalidArgument, "outside_polynomial_domain"};
    return FrontierReport{expression, FailureKind::ResourceLimit,
                          abort_reason != nullptr ? abort_reason : "scan_interrupted_by_budget"};
  }
  if (abort_reason != nullptr)
    return FrontierReport{expression, FailureKind::ResourceLimit, abort_reason};
  // Completed scan: the assembled form (possibly an honest identity — class-L, failure None).
  return FrontierReport{*result, FailureKind::None, nullptr};
}

/**
 * @details Obtém o átomo puro de uma variável para factor_terms.
 * @param variable Variável consultada.
 * @param assumptions Hipóteses da normalização.
 * @return AtomId quando a variável normaliza a um átomo puro de expoente 1 e coeficiente 1; nullopt caso contrário.
 */
std::optional<AtomId> variable_atom(const Expression& variable,
                                    const Assumptions& assumptions) {
  CanonAtoms registry;
  CanonBudget budget{ef::kDefaultBudget};
  const auto poly = canon_polynomial(variable, assumptions, budget, &registry);
  if (!poly || poly->size() != 1) return std::nullopt;
  const auto& entry = *poly->begin();
  if (entry.first.size() != 1 || entry.second != Rational(static_cast<long long>(1)))
    return std::nullopt;
  // [POLÍTICA-STRINGS docs/politica_strings.md] o AtomId VIVE na chave canônica: devolvido direto,
  // sem round-trip texto→texto (a tabela inversa deixa este caminho quente).
  return entry.first.front().first;
}

/**
 * @details Obtém o menor expoente de um átomo nos monômios de um polinômio canônico.
 * @param poly Polinômio canônico consultado.
 * @param atom Átomo cuja ocorrência é medida.
 * @return Menor expoente presente; 0 quando o átomo é ausente ou o polinômio está vazio.
 */
long long min_exponent_of(const CanonPoly& poly, AtomId atom) {
  long long minimum = -1;
  for (const auto& entry : poly) {
    long long exponent = 0;
    for (const auto& pair : entry.first)
      // [POLÍTICA-STRINGS] comparação por ID internado (igualdade unívoca na tabela).
      if (pair.first == atom) exponent = pair.second;
    if (minimum < 0 || exponent < minimum) minimum = exponent;
  }
  return minimum < 0 ? 0 : minimum;
}

/**
 * @details Remove conteúdo e potência mínima de uma variável de um polinômio canônico.
 * @param poly Polinômio ajustado.
 * @param atom Átomo da variável.
 * @param power Potência mínima removida.
 * @param content Conteúdo removido.
 * @return Polinômio com coeficientes divididos pelo conteúdo e expoentes da variável reduzidos.
 */
CanonPoly strip_var_power(const CanonPoly& poly, AtomId atom, long long power,
                          const Rational& content) {
  const Rational inverse = ef::reciprocal(content);
  CanonPoly rest;
  for (const auto& entry : poly) {
    MonoKey mono;
    for (const auto& pair : entry.first) {
      // [POLÍTICA-STRINGS] decisão por ID; expoente vira u32 na chave (forma canônica R1).
      const long long exponent = pair.first == atom ? static_cast<long long>(pair.second) - power
                                                    : pair.second;
      if (exponent != 0)
        mono.emplace_back(pair.first, static_cast<std::uint32_t>(exponent));
    }
    rest.emplace(mono, ef::scale_coefficient(entry.second, inverse));
  }
  return rest;
}

/**
 * @details Extrai conteúdo e potência mínima de uma variável da forma fatorada de um polinômio.
 * @param expression Expressão a fatorar por termos.
 * @param variable Variável cuja potência mínima é extraída.
 * @param assumptions Hipóteses usadas na normalização.
 * @return Entrada intacta fora do domínio ou sem variável atômica; caso contrário, conteúdo, potência da variável e resto fatorados.
 */
Expression factor_terms_impl(const Expression& expression, const Expression& variable,
                             const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized || canon_is_zero(normalized->poly)) return expression;
  const auto atom = variable_atom(variable, assumptions);
  if (!atom) return expression;
  const long long power = min_exponent_of(normalized->poly, *atom);
  const Rational content = ef::content_of(normalized->poly);
  std::vector<Expression> factors;
  if (!(content == Rational(static_cast<long long>(1)))) factors.push_back(content_expression(content));
  if (power > 0) {
    CanonPoly var_mono;
    var_mono.emplace(MonoKey{{*atom, static_cast<std::uint32_t>(power)}},
                     Rational(static_cast<long long>(1)));   // [POLÍTICA-STRINGS] id direto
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

/**
 * @details Fatora um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return Forma fatorada; entrada intacta quando a fatoração falha ou é interrompida.
 */
Expression factor(const Expression& expression, const Assumptions& assumptions) {
  const auto result = factor_polynomial(expression, assumptions);
  return result ? *result : expression;
}

/**
 * @details Fatora um polinômio sobre Q com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor(expression, Assumptions{}).
 */
Expression factor(const Expression& expression) { return factor(expression, Assumptions{}); }

/**
 * @details Relata a fatoração sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return FrontierReport com a forma fatorada em sucesso ou motivo nomeado de recusa.
 */
FrontierReport factor_report(const Expression& expression, const Assumptions& assumptions) {
  return factor_report_impl(expression, assumptions);
}

/**
 * @details Relata a fatoração sobre Q com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor_report(expression, Assumptions{}).
 */
FrontierReport factor_report(const Expression& expression) {
  return factor_report(expression, Assumptions{});
}

/**
 * @details Fatora completamente um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return Forma completa sobre Q; delega a factor() sem alargar o domínio para extensões radicais.
 */
Expression factor_complete(const Expression& expression, const Assumptions& assumptions) {
  // Fatoração completa SOBRE Q. GAP documentado: extensões algébricas radicais (ex. x²−2 como
  // (x−√2)(x+√2)) exigiriam construir radicais nos fatores — fora do escopo 3a; devolve-se a
  // forma completa-over-Q, honesta sob as hipóteses dadas à normalização.
  return factor(expression, assumptions);
}

/**
 * @details Fatora completamente um polinômio sobre Q com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor_complete(expression, Assumptions{}).
 */
Expression factor_complete(const Expression& expression) {
  return factor_complete(expression, Assumptions{});
}

/**
 * @details Extrai os fatores que não dependem da variável indicada.
 * @param expression Expressão fatorada por termos.
 * @param variable Variável cuja dependência é separada.
 * @return Forma com conteúdo, potência da variável e resto; entrada intacta fora do domínio.
 */
Expression factor_terms(const Expression& expression, const Expression& variable) {
  return factor_terms_impl(expression, variable, Assumptions{});
}

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade, nomeando a recusa.
 * @param expression Expressão fatorada.
 * @return FactorListReport com as entradas em sucesso (failure None, reason nullptr); sob
 * recusa, entradas vazias com motivo nomeado — normalização falhou, entrada zero ou
 * fatoração interrompida. Único caminho de implementação: factor_list() delega aqui.
 */
FactorListReport factor_list_report(const Expression& expression) {
  FactorListReport report;
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized) {   // fora do domínio polinomial (nulo, x^x, 1/x, ...)
    report.failure = FailureKind::InvalidArgument;
    report.reason = "outside_polynomial_domain";   // literal canônico de factor_report
    return report;
  }
  if (canon_is_zero(normalized->poly)) {
    // [D-06] Decisão explícita: zero é RECUSA nomeada, não sucesso-vazio. A lista vazia não
    // representa 0 (o produto vazio vale 1); factor_list() preserva o vetor vazio via
    // delegação, mas o report distingue zero de polinômio não nulo fatorado.
    report.failure = FailureKind::InvalidArgument;
    report.reason = "zero_polynomial_has_no_factors";
    return report;
  }
  CanonBudget budget{ef::kDefaultBudget};
  const char* abort_reason = nullptr;
  const auto factored = ef::factorize(normalized->poly, budget, &abort_reason);
  if (!factored) {   // busca interrompida por orçamento (COR-02): nunca publicar parcial
    report.failure = FailureKind::ResourceLimit;
    report.reason = abort_reason != nullptr ? abort_reason : "scan_interrupted_by_budget";
    return report;
  }
  // abort_reason != nullptr com factored presente: factorize publicou a forma remanescente
  // como irredutível (contrato de ef::factorize) — as entradas são exatamente as do
  // factor_list() legado, logo sucesso aqui preserva o comportamento bit-a-bit.
  report.failure = FailureKind::None;
  report.reason = nullptr;
  if (!(factored->content == Rational(static_cast<long long>(1))))
    report.entries.push_back({content_expression(factored->content), 1});
  for (const auto& piece : factored->pieces) {
    const Expression base = ef::rebuild(piece.poly, normalized->atoms);
    if (base.is_null() || base == number(1)) continue;
    report.entries.push_back({base, piece.exponent});
  }
  return report;
}

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade.
 * @param expression Expressão fatorada.
 * @return FactorEntry por fator com multiplicidade; vetor vazio para entrada zero ou não polinomial.
 * @note Delegação pura a factor_list_report(): comportamento bit-idêntico ao pré-D-06.
 */
std::vector<FactorEntry> factor_list(const Expression& expression) {
  return factor_list_report(expression).entries;
}

/**
 * @details Separa o conteúdo de Gauss de um polinômio e sua parte primitiva.
 * @param expression Expressão separada.
 * @return FactorTermsResult com conteúdo positivo e parte primitiva; campos nulos fora do domínio.
 */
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