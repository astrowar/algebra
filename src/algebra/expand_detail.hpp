// expand_detail.hpp — faces internas de expand (expand_report, expand_log):
// só consumidas por src/ e tests/ (pins). A API pública de usuário é expand.hpp
// (expand, expand_all, expand_all_report — a UI/adapter consome as duas últimas).
#pragma once

#include "symmath/algebra/expand.hpp"

namespace symmath {

/**
 * @details Relata a expansão módulo primo com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @param modulus Módulo primo.
 * @return FrontierReport com a forma reduzida em sucesso (failure None); recusas
 * nomeadas InvalidArgument: "modulus_le_one" (p <= 1), "modulus_not_prime" (p
 * composto), "modulus_denominator_not_invertible" (denominador divisível por p),
 * "null_expression" (entrada nula); ResourceLimit "modulus_primality_budget_exceeded"
 * ao estourar o orçamento de trial division. Sob recusa, `.expression` ecoa a entrada.
 */
SYMMATH_API FrontierReport expand_report(const Expression& expression, Modulus modulus);

/**
 * @details Relata a expansão de nível superior com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @return FrontierReport cuja expressão coincide com expand() em sucesso; entrada nula é a única recusa, InvalidArgument "null_expression".
 */
SYMMATH_API FrontierReport expand_report(const Expression& expression);

/**
 * @details Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com expand() sob hipóteses em sucesso.
 */
SYMMATH_API FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions);

/**
 * @details Decompõe logaritmos sob hipóteses de positividade: log(u·v) = log u + log v
 * e log(u^n) = n·log u, usando apenas fatores/bases declaradas positivas (literais
 * racionais positivos são decididos por aritmética). Sem positividade declarada, o
 * logaritmo permanece intacto (ausência honesta — disciplina de `log_decomposition`).
 * @param expression Expressão com logaritmos a decompor.
 * @param assumptions Hipóteses de positividade.
 * @return Forma com os logaritmos decompostos onde as hipóteses autorizam.
 */
SYMMATH_API Expression expand_log(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
