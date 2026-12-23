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

#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Resultado de `reduce_inequality`: união disjuntiva de peças (átomo ou
/// conjunção por trecho, nos nós canônicos cond_*), ou prova de vazio, ou
/// recusa nomeada.
struct InequalityReductionResult {
  std::vector<Expression> pieces;  // união disjuntiva: átomo/conjunção por trecho
  bool empty_proven = false;       // relação FALSA em toda a reta: conjunto vazio PROVADO
  FailureKind failure = FailureKind::None;  // None ⇒ sucesso (pieces/empty_proven valem)
  const char* reason = nullptr;             // literal de recusa quando failure != None

  /// true ⇔ a chamada concluiu sem recusa (pieces/empty_proven são o resultado).
  SYMMATH_API bool resolved() const { return failure == FailureKind::None; }
};

/// Resolve uma desigualdade atômica `relation` (nó cond_* binário: <, <=, >, >=)
/// na variável `variable`, devolvendo a forma lógica completa em ℝ como peças
/// disjuntivas. Equações e `!=` recusam (use `solve`/`reduce_equations` para
/// `==`); fora da família racional polinomial, variável ausente na relação ou
/// fronteiras não certificáveis também recusam com `reason` nomeado — ver os
/// literais preservados do motor original no cabeçalho deste arquivo.
/// Ex.: `reduce_inequality(cond_greater(pow(x, 2), number(1)), x)` devolve as
/// peças `x < -1` e `x > 1`.
SYMMATH_API InequalityReductionResult reduce_inequality(const Expression& relation,
                                                        const Expression& variable);

/// Conjunção de desigualdades atômicas univariadas: resolve CADA relação com
/// `reduce_inequality` e INTERSECTA as soluções (uniões de intervalos em
/// peças atômicas/conjunções). É o roteador da API para `reduce([x<0, x>-1], x)`:
/// Wolfram publica a desigualdade encadeada `-1 < x < 0`; aqui a interseção
/// devolve a conjunção de peças (ex.: `cond_and({x > -1, x < 0})`). Qualquer
/// relação que recuse propaga a recusa; interseção vazia é `empty_proven`.
SYMMATH_API InequalityReductionResult reduce_inequality_system(
    const std::vector<Expression>& relations, const Expression& variable);

}  // namespace symmath
