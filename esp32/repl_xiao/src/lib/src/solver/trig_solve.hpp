// trig_solve.hpp — UNIDADE PRIVADA das famílias trig n∈ℤ (F2 sub-lotes B, C e D).
// NAO e API publica: consumida apenas por src/solver/solve.cpp (gate aditivo dentro de
// refusal_solution). Contrato canônico: docs/solver_engine_prep_f2.md §3 linhas 1–7 e
// DEC-S1=A COM condição dura do usuário — a família NUNCA sai Complete sem prova de
// completude publicada; o status carrega a informação (sem enum novo 'Partial').
#pragma once
#include <optional>

#include "symmath/core/expression.hpp"
#include "symmath/solver/solve.hpp"   // SolutionSet/SolveStatus/Replacement existentes (zero superfície nova)

namespace symmath {
namespace solver_detail {

/**
 * @details Reconhece dobras trigonométricas de um monômio ou de argumento afim sob domínio real e publica a família de soluções periódicas correspondente, com condições de completude ou de ramo conforme a natureza do deslocamento.
 * @param difference diferença normalizada da equação trigonométrica
 * @param unknown incógnita da dobra
 * @return família de soluções com condição de integralidade quando a dobra é reconhecida; nullopt quando nenhuma dobra se aplica.
 */
std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown,
                                               SolveDomain domain = SolveDomain::Complex);

}  // namespace solver_detail
}  // namespace symmath