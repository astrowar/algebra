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
#include "symmath/core/failure.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/solver/solve.hpp"   // ClosedFormPolicy; acoplamento registrado em API.md

namespace symmath {

struct Eigenpair {
  Expression value;
  long long algebraic_multiplicity = 1;
  std::vector<Vector> eigenspace_basis;   // pode ser vazia: ausência geométrica, não zero plausível
};

struct EigenResult {
  std::vector<Eigenpair> pairs;
  FailureKind failure = FailureKind::NotSupported;
};

SYMMATH_API EigenResult eigensystem(const Matrix& matrix,
                                    ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects);

// Polinômio característico em forma de árvore: coeficientes racionais quando a matriz é racional.
SYMMATH_API Expression characteristic_polynomial(const Matrix& matrix, const Expression& variable);

}  // namespace symmath
