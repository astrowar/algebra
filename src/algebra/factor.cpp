// Factor / FactorTerms / FactorList / FactorComplete / FactorContentAndPrimitive — fatoração sobre Q.
//
// Pipeline (tudo via internal/poly_canon + helpers privados de expand_factor_detail):
//   normaliza -> conteúdo de Gauss -> try-division por raízes racionais exatas (univariado,
//   teorema da raiz racional) -> diferença de quadrados a²−b² (multivariado) -> irreducível.
// Honestidade: o que não fatora sobre Q devolve a forma irredutível remanescente; formas fora do
// domínio polinomial voltam intactas. Ausência ≠ palpite.
#include "symmath/algebra/factor.hpp"
#include "algebra/factor_detail.hpp"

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
    const auto base = ef::rebuild(piece.poly, atoms);
    // REVIEW(defect)[LIKELY]: assemble_pieces: an ef::rebuild failure silently drops a FactorPiece from the product; expected fall back to identity/refusal instead of publishing an incomplete product.
    if (!base || *base == number(1)) continue;   // unit: never appears in the product
    factors.push_back(piece.exponent > 1 ? make_pow(*base, number(piece.exponent)) : *base);
  }
  return assemble(factors);
}

// Resolução tipada de uma fatoração: `value` presente somente em busca COMPLETA
// (zero vira número 0); em recusa, `failure`+`reason` significam e o chamador
// ecoa a entrada (D14). Substitui o antigo FactorFail + `const char**` — a
// distinção domínio/orçamento/parcial agora viaja como valor em ef::FactorOutcome.
struct FactorCall {
  std::optional<Expression> value;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Fatora um polinômio sobre Q via o canal tipado ef::factorize_outcome.
 * @param expression Expressão a fatorar.
 * @param assumptions Hipóteses usadas na normalização.
 * @return FactorCall com value somente em busca completa (ou zero); recusa com
 * failure/reason nomeados — BudgetExhausted em corte de orçamento, Incomplete em
 * parcial de domínio, InvalidArgument "outside_polynomial_domain" fora do domínio.
 * @note Partial (complete == false) NÃO é publicado como fatoração: a face pura
 * cai na identidade fiel e o report ecoa a entrada, como no corte por orçamento.
 */
FactorCall factor_polynomial(const Expression& expression, const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized) {  // fora do domínio: entrada é a resposta (precedente DES12-F/collect_report)
    return FactorCall{std::nullopt, FailureKind::InvalidArgument, FailureDetail::OutsidePolynomialDomain};
  }
  if (canon_is_zero(normalized->poly)) return FactorCall{number(0), FailureKind::None, FailureDetail::None};
  CanonBudget budget{ef::kDefaultBudget};
  const ef::FactorOutcome outcome = ef::factorize_outcome(normalized->poly, budget);
  if (!outcome.complete) {
    // BudgetExhausted sem motivo nomeado (corte puro por canon_budget_spend) sintetiza
    // o literal canônico; parcial de domínio carrega seu motivo real (outcome.reason).
    return FactorCall{std::nullopt, outcome.failure,
                      outcome.reason != FailureDetail::None ? outcome.reason : FailureDetail::ScanInterruptedByBudget};
  }
  return FactorCall{assemble_pieces(*outcome.result, normalized->atoms), FailureKind::None, FailureDetail::None};
}

/**
 * @details Relata a fatoração delegando a factor_polynomial (uma única execução).
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return FrontierReport com a forma fatorada em sucesso (failure None); sob recusa,
 * .expression ecoa a entrada recebida com failure/reason nomeados.
 */
FrontierReport factor_report_impl(const Expression& expression, const Assumptions& assumptions) {
  const FactorCall call = factor_polynomial(expression, assumptions);
  if (is_failure(call.failure)) return FrontierReport{expression, call.failure, call.reason};
  // Completed scan: the assembled form (possibly an honest identity — class-L, failure None).
  return FrontierReport{*call.value, FailureKind::None, FailureDetail::None};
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
  // REVIEW(defect)[CONFIRMED]: factor_terms(2x^2+2x, x^2) -> mul(2,x,x+1) as if the variable were x; expected identity for non-atomic x^2 (the exponent of the single monomial is not checked, only its size and coefficient).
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
    const auto var_factor = ef::rebuild(var_mono, normalized->atoms);
    if (!var_factor) return expression;   // sem reconstrução: entrada intacta, como nas demais recusas
    factors.push_back(*var_factor);
  }
  const CanonPoly rest = strip_var_power(normalized->poly, *atom, power, content);
  if (!rest.empty()) {
    const auto rest_expr = ef::rebuild(rest, normalized->atoms);
    if (!rest_expr || *rest_expr == number(1)) return assemble(factors);
    factors.push_back(*rest_expr);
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
  const FactorCall call = factor_polynomial(expression, assumptions);
  // Identidade fiel em qualquer recusa (domínio, orçamento ou parcial): nunca
  // publica fatoração incompleta como completa.
  return call.value ? *call.value : expression;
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
 * @return FactorListReport via as fábricas ok/refused/incomplete: sucesso com entradas
 * (failure None, reason nullptr); recusa total com entradas vazias — InvalidArgument
 * "outside_polynomial_domain", InvalidArgument "zero_polynomial_has_no_factors" ou
 * BudgetExhausted com o motivo nomeado de corte de orçamento; parcial de domínio com
 * entradas preservadas e failure Incomplete + motivo real. Único caminho de
 * implementação: factor_list() delega aqui.
 */
FactorListReport factor_list_report(const Expression& expression) {
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized) {   // fora do domínio polinomial (nulo, x^x, 1/x, ...)
    return FactorListReport::refused(FailureKind::InvalidArgument, FailureDetail::OutsidePolynomialDomain);
  }
  if (canon_is_zero(normalized->poly)) {
    // [D-06] Decisão explícita: zero é RECUSA nomeada, não sucesso-vazio. A lista vazia não
    // representa 0 (o produto vazio vale 1); factor_list() preserva o vetor vazio via
    // delegação, mas o report distingue zero de polinômio não nulo fatorado.
    return FactorListReport::refused(FailureKind::InvalidArgument, FailureDetail::ZeroPolynomialHasNoFactors);
  }
  CanonBudget budget{ef::kDefaultBudget};
  const ef::FactorOutcome outcome = ef::factorize_outcome(normalized->poly, budget);
  if (!outcome.result) {   // corte de orçamento (COR-02): nunca publicar parcial
    return FactorListReport::refused(
        FailureKind::BudgetExhausted,
        outcome.reason != FailureDetail::None ? outcome.reason : FailureDetail::ScanInterruptedByBudget);
  }
  std::vector<FactorEntry> entries;
  if (!(outcome.result->content == Rational(static_cast<long long>(1))))
    entries.push_back({content_expression(outcome.result->content), 1});
  for (const auto& piece : outcome.result->pieces) {
    const auto base = ef::rebuild(piece.poly, normalized->atoms);
    if (!base || *base == number(1)) continue;
    entries.push_back({*base, piece.exponent});
  }
  if (!outcome.complete)
    // Parcial de domínio: factorize_outcome publicou a forma remanescente como
    // irredutível — as entradas são exatamente as do factor_list() legado (bit-a-bit),
    // mas a completude não estabelecida agora viaja como Incomplete + motivo real,
    // em vez de ser mascarada como sucesso.
    return FactorListReport::incomplete(std::move(entries), outcome.reason);
  return FactorListReport::ok(std::move(entries));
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
  const auto primitive = ef::rebuild(ef::scale_poly(normalized->poly, ef::reciprocal(content)),
                                     normalized->atoms);
  result.primitive_part = primitive.value_or(Expression());
  if (!primitive) result = FactorTermsResult{};
  return result;
}

}  // namespace symmath