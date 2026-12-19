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

// Casa a diferença normalizada de uma dobra trig sob domain Real (gate feito no chamador) e
// publica a família determinística com condition integer(k). Ordem canônica de despacho:
// dobras MONO-TERMO (argumento = incógnita NUA) primeiro, depois ARGUMENTO AFIM:
//   * sin(x)−c: geradores {arcsin(c)+2πk, π−arcsin(c)+2πk} — sub-lote B;
//   * cos(x)−c: geradores {arccos(c)+2πk, −arccos(c)+2πk} — sub-lote C (prep §3 linha 5);
//   * tan(x)−c: gerador ÚNICO {arctan(c)+πk}, período π (pegadinha pinada: NUNCA 2π) —
//     sub-lote C (prep §3 linha 6); sem caso |c|>1: tan é sobrejetiva em ℝ;
//   * sin/cos(a·x+b)−c com a∈Q\{0} e b concreto livre de x: escala de período via
//     canon_rat_div (denominador publicado em Q exato) — sub-lote C (prep §3 linha 7);
//   * sin/cos(a·u+b)=0 com a,b SÍMBOLOS livres (u uma única vez linearmente): gerador único
//     da rede de zeros u=(base+π·param−b)/a; conditions integer(param) ∧ nonzero dos divisores
//     simbólicos que surgirem — sub-lote D (prep §3 linha 'casos-gatilho', DEC-09=A: nonzero
//     EXPLÍCITO publicado, nunca inferido em silêncio (4cc3b5c); pegadinha pinada: sin(x)=sin(kx) k livre
//     é racional-dependente e JAMAIS entra — ausência honesta do fluxo DEC-04=B/NotSupported).
// Porteiro DEC-S1=A em todas as dobras: c RACIONAL concreto (com bound de range provado onde
// aplica) ⇒ Complete; |c|>1 em dobras acotadas ⇒ Complete+vazio (proven_empty legítimo);
// c símbolo/numeric-opaco ⇒ BranchLimited POPULADO + integer(k). Afil-símbólico (a ou b
// símbolo) NÃO entra: DEC-09=A exige hipótese EXPLÍCITA (nonzero(a)) — fica pro sub-lote D.
// Fora de todas as dobras devolve nullopt e o chamador preserva INTACTO o fluxo DEC-04=B
// atual (BranchLimited VAZIO / NotSupported honesto).
std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown);

}  // namespace solver_detail
}  // namespace symmath