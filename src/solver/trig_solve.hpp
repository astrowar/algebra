// trig_solve.hpp — UNIDADE PRIVADA da família mono-termo sin(x)=c (F2 sub-lote B).
// NAO e API publica: consumida apenas por src/solver/solve.cpp (gate aditivo dentro de
// refusal_solution). Contrato canônico: docs/solver_engine_prep_f2.md §3 linhas 1–4 e
// DEC-S1=A COM condição dura do usuário — a família NUNCA sai Complete sem prova de
// completude publicada; o status carrega a informação (sem enum novo 'Partial').
#pragma once
#include <optional>

#include "symmath/core/expression.hpp"
#include "symmath/solver/solve.hpp"   // SolutionSet/SolveStatus/Replacement existentes (zero superfície nova)

namespace symmath {
namespace solver_detail {

// Casa a diferença normalizada sin(x) − c com x = INCÓGNITA NUA e publica os geradores
// determinísticos {arcsin(c)+2πk, π−arcsin(c)+2πk} com condition integer(k):
//   * c RACIONAL concreto com |c| ≤ 1 (decidido em Q exato) ⇒ Complete (prova de completude);
//   * c RACIONAL com |c| > 1 ⇒ Complete + solutions vazio (o bound é PROVA: proven_empty legítimo);
//   * c simbólico/numeric-opaco ⇒ BranchLimited com família POPULADA (decisão dura: sem prova
//     de |c|≤1 nunca Complete; failure None — status carrega a informação).
// Fora da forma (cos/tan, argumento afim, termo extra com a incógnita) devolve nullopt e o
// chamador preserva INTACTO o fluxo DEC-04=B atual (BranchLimited VAZIO).
std::optional<SolutionSet> sin_family_solution(const Expression& difference,
                                               const Expression& unknown);

}  // namespace solver_detail
}  // namespace symmath