// SymMath — Algebraic Calculations
//
// Ponto unico de entrada. A construcao de expressoes, as hipoteses e o formatador
// funcionam desde o estagio de esqueleto; as operacoes matematicas VAO EVOLUINDO de
// stub fiel (identidade/ausencia declarada) para implementacao real por lotes.
// O estado TRUE de cada operacao no build atual e observavel em runtime via
// declared_operations()/operation_is_stub() (diagnostico), nunca presumido aqui.
// [META-LEGACY] comentario corrigido: a frase anterior ('todas as operacoes retornam
// a propria entrada') tornou-se falsa apos os lotes de algebra/calculus/solver.
#pragma once

#include "symmath/core/attributes.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/complexity.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/identifier_generator.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/head.hpp"
#include "symmath/core/index.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/machine_precision.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node/node_properties.hpp"
#include "symmath/core/node/node_descriptor.hpp"
#include "symmath/core/free_symbols.hpp"
#include "symmath/core/logic.hpp"   // [L-VALIDATE] validate_formula sobre nós lógicos existentes
#include "symmath/core/serialization.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/core/symbol.hpp"

#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/calculus/sum_product.hpp"   // [SUM-PROD] Sum/Product, evaluate_sum/product, convergência

#include "symmath/algebra/complex.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/polynomial.hpp"
#include "symmath/algebra/groebner.hpp"
#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/algebra/trigonometric.hpp"

#include "symmath/engine/composition.hpp"
#include "symmath/engine/definitions.hpp"
#include "symmath/engine/limits.hpp"
#include "symmath/engine/traversal.hpp"
#include "symmath/engine/patterns.hpp"
#include "symmath/engine/rules.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/linalg/solve.hpp"
#include "symmath/linalg/eigen.hpp"
#include "symmath/linalg/linear_programming.hpp"

#include "symmath/numeric/value.hpp"
#include "symmath/numeric/transcendent.hpp"   /* [TRANSCENDENTES] passo 3: digitização pi/e rotulada */
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/integrate.hpp"
#include "symmath/numeric/sum.hpp"
#include "symmath/numeric/ode.hpp"
#include "symmath/numeric/optimize.hpp"
#include "symmath/solver/numeric.hpp"
#include "symmath/solver/solve.hpp"
#include "symmath/engine/status.hpp"

// APPEND-ONLY (DEC-35): a face AVANCADA de EDO entra DEPOIS de tudo que ja existe — nenhum
// include acima muda de lugar, logo nada existente repina por causa disto. Contrato: superficie
// DECLARADA das lacunas numericas de EDO + recusa NAMENADA ate haver corpo medido
// (cards EDO-002b eventos / SOLV-F4b contorno / EDO-005 rigidez / ROAD-012 jacobiana).
#include "symmath/numeric/ode_advanced.hpp"

// APPEND-ONLY (mesma regra DEC-35 acima): familias SIMBOLICAS de EDO do roadmap §3 que ainda nao
// existiam como face — exata M dx+N dy, homogenea y'=F(y/x), Bernoulli, series de potencias locais
// e a rota de Laplace (face DECLARADA com recusa nomeada: a casa nao tem transformada). Ver
// docs/tests/ode_familias_simbolicas.md. Nenhum include acima muda de lugar.
#include "symmath/solver/ode_families.hpp"
