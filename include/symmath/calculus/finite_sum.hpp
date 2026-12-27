// finite_sum — somas finitas exatas com certificado (N3, api_propostas_calculo).
//
// Fatia DECLARADA (fora da fatia => RefusedOutOfFamily, nunca palpite):
//   (a) termo afim a*k + b; (b) geométrica a*r^k (r literal != 1; r = 1 separado);
//   (c) polinomial de grau <= 3 em k (tabela de somas F_d(hi) - F_d(lo-1));
//   (d) telescópio 1/(k(k+1)) com certificado g(k) = -1/k verificado por expand.
// Valor publicado em `upper` (símbolo livre ou literal inteiro); `lower` deve ser
// literal inteiro. Distinto de n_sum (numérico) e infinite_sum (infinito).
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

enum class FiniteSumStatus { ClosedExact, RefusedOutOfFamily };

/**
 * @details Devolve o literal diagnóstico estável do status de soma finita.
 * @param status status a nomear
 * @return Literal em snake_case; valor fora do enum cai em "?".
 */
SYMMATH_API const char* finite_sum_status_name(FiniteSumStatus status);   // diagnostico

struct FiniteSumCertificate {
  Expression g;        // term(k) == g(k+1) - g(k)
  bool verified = false;   // true somente se expand(g(k+1)-g(k)-term) == 0 provado
};

struct FiniteSumOutcome {
  Expression value;            // fórmula em `upper`; nulo = ausência nomeada
  FiniteSumStatus status = FiniteSumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;
  std::optional<FiniteSumCertificate> certificate;   // só quando telescópico
  Assumptions conditions;
  /**
   * @details Indica se o resultado de soma finita carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Soma finita exata Σ_{k=lower}^{upper} term(k) para a fatia declarada.
 * @param term Termo em `index`.
 * @param index Índice (símbolo).
 * @param lower Limite inferior, literal inteiro.
 * @param upper Limite superior, símbolo livre ou literal inteiro.
 * @return Valor fechado com status, certificado (telescópio) e condições, ou
 * recusa nomeada `refused_out_of_family` quando fora da fatia.
 */
SYMMATH_API FiniteSumOutcome finite_sum(const Expression& term, const Expression& index,
                                        const Expression& lower, const Expression& upper);

}  // namespace symmath
