// Desigualdades — resolução exata de desigualdades polinomiais/racionais univariadas
// (Reduce sobre funções racionais em ℝ). Motor movido do adaptador do REPL
// (ui/adapter/adapter_ineq.cpp, `solve_inequality_core`) para a API pública da lib:
// a lib `solve()` recusa desigualdades puras por contrato (SolveRefusal::
// RelationNotAnEquation), então este motor vive aqui, sobre a mesma matemática pura
// sobre `Expression`.
//
// MÉTODO (inalterado na migração): f = together(lhs - rhs) SEM simplify (cancelar
// apagaria descontinuidades); fronteiras críticas EXATAS do numerador E do
// denominador via solve() da casa + prova de rootness por substituição, com
// re-rodada incremental em ClosedFormPolicy::Radicals e isolamento Sturm
// certificado (isolate_real_roots) para irracionais; amostragem EXATA por
// segmento aberto usando apenas racionais derivados dos CERTIFICADOS
// (raio = lo₀-1 / ponto médio (hiᵢ+loᵢ₊₁)/2 ∈ ℚ / raio = hiₖ₋₁+1), nunca
// das raízes — logo f(t) dobra exato em ℚ. Descontinuidades (zeros do
// denominador) dividem o eixo: nunca ponto de solução, nunca fusão de runs.
//
// DOMÍNIO: desigualdade atômica univariada em função racional (numerador e
// denominador polinomiais na variável). Equações (==) e != ficam FORA por
// contrato nomeado: `==` segue a rota `solve`/`reduce_equations` e `!=` é
// complemento ainda não coberto — ambos recusam com `reason` nomeado, nunca
// palpite. Relações constantes são decididas por avaliação exata.
//
// CANAL DE AUSÊNCIA: `failure != FailureKind::None` ⇒ recusa; `reason` carrega
// o literal canônico ASCII (mesmos literais que o adaptador publicava como
// qualifier, preservados byte-a-byte para o corpus do REPL). Sob recusa,
// `pieces` fica vazio e `empty_proven` é falso. `empty_proven == true` (com
// `failure == None`) é PROVA de conjunto vazio pela partição completa —
// distinto de "não decidiu": isso é recusa nomeada.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"

#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure_enums.hpp"

namespace symmath {

/// Resultado de `reduce_inequality`: união disjuntiva de peças (átomo ou
/// conjunção por trecho, nos nós canônicos cond_*), ou prova de vazio, ou
/// recusa nomeada.
struct InequalityReductionResult {
  std::vector<Expression> pieces;  // união disjuntiva: átomo/conjunção por trecho
  bool empty_proven = false;       // relação FALSA em toda a reta: conjunto vazio PROVADO
  FailureKind failure = FailureKind::None;  // None ⇒ sucesso (pieces/empty_proven valem)
  FailureDetail reason = FailureDetail::None;             // literal de recusa quando failure != None

  /**
   * @details Indica se a redução concluiu sem recusa.
   * @return true quando `failure` é FailureKind::None.
   */
  SYMMATH_API bool resolved() const { return failure == FailureKind::None; }
};

/**
 * @details Resolve uma desigualdade atômica univariada em ℝ.
 * @param relation Nó relacional binário (<, <=, >, >=) a resolver.
 * @param variable Variável da desigualdade.
 * @return Peças disjuntivas da solução, prova de conjunto vazio ou recusa nomeada.
 * @note Equações (==) e != recusam; fora da família racional polinomial ou com fronteiras não certificáveis também recusam com `reason` nomeado.
 */
SYMMATH_API InequalityReductionResult reduce_inequality(const Expression& relation,
                                                        const Expression& variable);

/**
 * @details Resolve uma conjunção de desigualdades atômicas intersectando as soluções.
 * @param relations Relações atômicas a resolver.
 * @param variable Variável comum das relações.
 * @return Interseção das soluções, prova de conjunto vazio ou recusa nomeada.
 * @note Qualquer relação que recuse propaga a recusa; interseção vazia é empty_proven.
 */
SYMMATH_API InequalityReductionResult reduce_inequality_system(
    const std::vector<Expression>& relations, const Expression& variable);

}  // namespace symmath
