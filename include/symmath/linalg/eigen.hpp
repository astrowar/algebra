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
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/// Autovalores/autovetores EXATOS: raízes do polinômio característico via charpoly + Cardano
/// (grau <= 2) ou RootOf tipado k=0..deg-1 (grau >= 3), com desempate determinístico por
/// structural_order. Ausência nomeada: fora do alcance o canal carrega FailureKind.
/// Ex.: eigensystem(diagonal({2, 3})) publica dois pares com base unitária cada.
SYMMATH_API EigenResult eigensystem(const Matrix& matrix,
                                    ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects);

/// Polinômio característico det(x·I − A) como ÁRVORE: coeficientes racionais exatos
/// quando a matriz é racional (Bareiss/canon_rat — sem segunda verdade aritmética).
/// Para A = diag(2, 3) os coeficientes saem RACIONAIS exatos; para entradas simbólicas,
/// a forma permanece como árvore composicional (equivalência a jusante via equivalent()).
SYMMATH_API Result<Expression> characteristic_polynomial(const Matrix& matrix, const Expression& variable);

}  // namespace symmath
