// factor_detail.hpp — faces internas de factor (factor_terms, factor_list,
// factor_list_report, factor_complete): só consumidas por src/ e tests/ (pins).
// A API pública de usuário é factor.hpp (factor, factor_content_and_primitive).
#pragma once

#include "symmath/algebra/factor.hpp"

namespace symmath {

struct FactorEntry {
  Expression base;
  long long exponent = 1;
};

struct FactorListReport {
  std::vector<FactorEntry> entries;                       // idêntico a factor_list() em sucesso
  FailureKind failure = FailureKind::None;                // None em sucesso; recusa: ver reason
  FailureDetail reason = FailureDetail::None;                           // literal da failure_matrix quando falha

  /** @details Relatório de sucesso completo com as entradas fatoradas. */
  static FactorListReport ok(std::vector<FactorEntry> entries) {
    FactorListReport report;
    report.entries = std::move(entries);
    report.failure = FailureKind::None;
    report.reason = FailureDetail::None;
    return report;
  }
  /** @details Relatório de recusa total (sem entradas) com kind e motivo nomeado. */
  static FactorListReport refused(FailureKind failure, FailureDetail reason) {
    FactorListReport report;
    report.failure = failure;
    report.reason = reason;
    return report;
  }
  /** @details Relatório de parcial de domínio: entradas preservadas, failure Incomplete. */
  static FactorListReport incomplete(std::vector<FactorEntry> entries, FailureDetail reason) {
    FactorListReport report;
    report.entries = std::move(entries);
    report.failure = FailureKind::Incomplete;
    report.reason = reason;
    return report;
  }
};

/**
 * @details Extrai os fatores que não dependem da variável indicada.
 * @param expression Expressão fatorada por termos.
 * @param variable Variável cuja dependência é separada.
 * @return Forma com fatores livres da variável separados; fora do domínio polinomial devolve a entrada intacta.
 */
SYMMATH_API Expression factor_terms(const Expression& expression, const Expression& variable);

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade.
 * @param expression Expressão fatorada.
 * @return Vetor de FactorEntry; entrada zero ou não-polinomial devolve vetor vazio.
 * @note Canal puro: delega a factor_list_report() e devolve apenas as entradas, bit-a-bit
 * idêntico ao comportamento pré-D-06 (vazio em recusa, sem distinguir o motivo).
 */
SYMMATH_API std::vector<FactorEntry> factor_list(const Expression& expression);

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade, nomeando a recusa.
 * @param expression Expressão fatorada.
 * @return FactorListReport com as entradas em sucesso (failure None); sob recusa total,
 * entradas vazias com InvalidArgument "outside_polynomial_domain" (normalização falhou),
 * InvalidArgument "zero_polynomial_has_no_factors" (entrada zero — a lista vazia não
 * representa 0, pois o produto vazio vale 1) ou BudgetExhausted com o motivo nomeado de
 * corte de orçamento; em parcial de domínio (grau/coeficiente fora dos tetos), entradas
 * preservadas com failure Incomplete e o motivo nomeado (ex. "degree_ceiling_exceeded").
 */
SYMMATH_API FactorListReport factor_list_report(const Expression& expression);

/**
 * @details Fatora completamente um polinômio sobre Q.
 * @param expression Expressão fatorada.
 * @return Forma fatorada sobre Q; não-polinomial ou irredutível devolve a entrada intacta.
 * @note Extensões algébricas radicais, como x²−2 em (x−√2)(x+√2), são gap documentado e não alargam o domínio.
 */
SYMMATH_API Expression factor_complete(const Expression& expression);

/**
 * @details Fatora completamente um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses que podem ampliar o domínio.
 * @return Forma fatorada sobre Q; não-polinomial ou irredutível devolve a entrada intacta.
 */
SYMMATH_API Expression factor_complete(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
