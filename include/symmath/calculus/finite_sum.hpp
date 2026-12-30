// finite_sum — somas finitas exatas com certificado (N3, api_propostas_calculo).
//
// Fatia DECLARADA (fora da fatia => RefusedOutOfFamily, nunca palpite):
//   (a) termo afim a*k + b; (b) geométrica a*r^k (r literal != 1; r = 1 separado),
//   com expoente afim r^(c*k+d) reduzido a (r^d)*(r^c)^k; (c) polinomial de
//   grau <= 3 em k, expandido antes da leitura (tabela de somas F_d(hi) - F_d(lo-1));
//   (d) telescópio 1/(k(k+1)) com certificado g(k) = -1/k verificado por expand,
//   também na forma 1/k * 1/(k+1).
// Limites passam por uma camada de normalização (dobra exata): inteiro concreto
// após dobra (incl. complex(3,0), cujo Im é provado zero) ou parâmetro inteiro
// simbólico polinomial (n, n+1, 2n, n²) — as fórmulas publicam em função dele.
// Nulo, estendido, fração, raiz Fn (sin(n)) e simbólico não polinomial inteiro
// (sqrt(2), pi, 2^n, n/2) recusam InvalidArgument. Telescópio exige `lower`
// concreto fora de {0,-1} na faixa; faixa vazia concreta (hi < lo) vale 0;
// k^0 exige lower concreto >= 1 (0^0 é indeterminado). Distinto de n_sum
// (numérico) e infinite_sum (infinito).
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure_enums.hpp"

namespace symmath {

enum class FiniteSumStatus { ClosedExact, RefusedOutOfFamily };

   // diagnostico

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
 * @param lower Limite inferior: inteiro concreto após dobra ou parâmetro simbólico.
 * @param upper Limite superior: inteiro concreto após dobra ou parâmetro simbólico.
 * @return Valor fechado com status, certificado (telescópio) e condições, ou
 * recusa nomeada `refused_out_of_family` quando fora da fatia.
 */
SYMMATH_API FiniteSumOutcome finite_sum(const Expression& term, const Expression& index,
                                        const Expression& lower, const Expression& upper);

}  // namespace symmath
