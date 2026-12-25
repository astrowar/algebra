// Autovalores de matriz: pares com multiplicidade e BASE DO AUTOESPAÇO.
//
// Contra a Wolfram: Eigenvectors preenche com vetores NULOS quando faltam autovetores — zero plausível
// onde deveria haver ausencia. Aqui cada par traz algebraic_multiplicity e a base geométrica real; nada
// de preenchimento. Para n >= 5 as raízes só existem como objetos RootOf, o que reaproveita o núcleo,
// mas exige ordem determinística de índice (structural_order resolve o desempate imediato).
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (erro previsível: matriz não-quadrada)
#include "symmath/core/failure.hpp"
#include "symmath/core/proof_origin.hpp"   // [SPRINT-2/F1] ProofOrigin append-only
#include "symmath/linalg/matrix.hpp"
#include "symmath/solver/solve.hpp"   // ClosedFormPolicy; acoplamento registrado em API.md

namespace symmath {

/// Par autovalor + dados de multiplicidade: nada de preenchimento com vetores nulos
/// (a divergência deliberada face ao Eigenvectors da Wolfram, documentada no topo).
struct Eigenpair {
  Expression value;
  long long algebraic_multiplicity = 1;
  std::vector<Vector> eigenspace_basis;   // pode ser vazia: ausência geométrica, não zero plausível
};

struct EigenResult {
  std::vector<Eigenpair> pairs;
  FailureKind failure = FailureKind::NotSupported;
  ProofOrigin origin = ProofOrigin::Unverified;   // [SPRINT-2/F1] append-only; autovalores exatos charpoly+Cardano/Ruffini fecham ExactComputation
  /**
   * @details Indica se o resultado carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Computa autovalores e bases de autovetores exatos de uma matriz.
 * @param closed_form Política de forma fechada para as raízes.
 * @return Pares com multiplicidade e base, ou failure nomeada quando fora do alcance.
 * @note Grau <= 2 via charpoly/Cardano e grau >= 3 via deflação/Ruffini ou RootOf conforme a política; matriz não quadrada ou 0x0 é recusa nomeada.
 */
SYMMATH_API EigenResult eigensystem(const Matrix& matrix,
                                    ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects);

/**
 * @details Calcula o polinômio característico det(x·I − A).
 * @param variable Símbolo da variável do polinômio.
 * @return Polinômio como árvore, ou erro quando não quadrada, variável não símbolo, colisão de binder ou fora do domínio.
 * @note Entradas racionais dão coeficientes exatos; entradas simbólicas permanecem como árvore composicional.
 */
SYMMATH_API Result<Expression> characteristic_polynomial(const Matrix& matrix, const Expression& variable);

}  // namespace symmath
