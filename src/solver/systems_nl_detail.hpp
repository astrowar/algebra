// systems_nl_detail.hpp — MECANISMOS gerais de sistemas NÃO-LINEARES de 2 incógnitas
// (fatia feat-sistemas-nl; tabela do dono organizada por característica, casos A..H).
//
// Filosofia da casa (diretriz permanente do dono): conhecimento em MECANISMOS GENERAIS, não regras
// casuísticas. Dois mecanismos compostos REUSANDO o machinery landed (solve_one/Bhaskara/Ruffini/
// Cardano/filtro-de-domínio; Gauss racional de linalg; verify_relation como WITNESS) — nenhum
// algoritmo novo pesado:
//
//   M1 [substituição-linear]: uma equação afim numa das incógnitas com líder RACIONAL não-nulo e
//     termo PURO na incógnita (c·v, c∈Q*) ⇒ v = P(outra)/c é BIJEÇÃO exata entre os valores de v
//     e os valores de P/c — a substituição preserva o conjunto-solução (equivalência, não filtro).
//     Substitui-se nas demais equações (substitute público landed) e o polinômio univariado
//     resultante fecha pelo machinery solve_one existente. Cobre a tabela A,B,C,D,E,F,G (C chega
//     por esta via geral — a rota Viéta s,p é UM CASO PARTICULAR da mesma equivalência).
//
//   M2 [lift-paridade]: sistema PAR em todas as incógnitas (todo monômio usa x,y apenas com
//     expoente PAR e sem átomos livres) ⇒ u=x², v=y² transformam o sistema num sistema LINEAR em
//     (u,v) com coeficientes racionais ⇒ Gauss racional landed (dono único rat_gauss_solve) ⇒
//     x²=u*, y²=v* fecham pelo machinery univariado ⇒ produto cartesiano dos sinais com WITNESS
//     residual. Cobre H (eliminação por diferença de quadrados: os sinais ficam independentes).
//     Sem novos átomos nem símbolos frescos: a aritmética vive direto em Rational sobre o
//     CanonPoly — immune a colisão de nomes com parâmetros do usuário.
//
// Contratos compartilhados (ambos):
//   * nullopt <=> FORA do slice nomeado — quem chama mantém a recusa LEGADA EXATA
//     (<nonlinear_system_out_of_slice>) como fallback RESIDUAL (append-only);
//   * toda solução publicada passa por WITNESS/residual: verify_relation na equação ORIGINAL
//     ==True_ (sem segunda verdade aritmética); False_ descarta COM PROVA; Indecidível impede
//     fechar (espelho da disciplina de filtros da fase 1 — ausência != palpite);
//   * completude só quando o machinery univariado fecha Complete; parcial herda Unknown;
//   * determinismo: ordem de varredura equation-major/unknown-minor; dedupe estrutural estável;
//   * limites de memória NOMEADOS: orçamento canônico local kSystemsCanonLimit (mesmo teto do
//     despacho SLD-05); esgotou => nullopt => recusa legada (nunca travamento/truncamento).
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/solver/solve.hpp"

namespace symmath {
namespace solver_detail {

// M1 — substituição-linear (slice: exatamente 2 incógnitas; líder racional puro não-nulo).
std::optional<SolutionSet> nonlinear_system_by_substitution(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options);

// M2 — lift-paridade (slice: exatamente 2 incógnitas; expoentes pares; lift afim em u,v com
// coeficientes racionais puros e solução única (posto pleno)).
std::optional<SolutionSet> nonlinear_system_by_parity_lift(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options);

}  // namespace solver_detail
}  // namespace symmath