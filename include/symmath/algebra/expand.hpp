// Expansao algebrica real (Expand / ExpandAll) sobre internal/poly_canon.
// Contratos gerais da familia (ver tambem docs/API.md §2):
//   * puramente funcional (C1): argumentos intactos, mesmo input => mesma saida;
//   * ausència: formas fora do dominio polinomial sao ATOMOS HONESTOS (permanecem
//     intactos — nao e ausencia); aEXPANSAO em si nunca devolve Expression nulo por
//     "nao sei", apenas identidade ou forma expandida real;
//   * entrada invalida segue a politica de trap (core/trap.hpp).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/// Distribuição em nível SUPERIOR apenas: o topo é normalizado e reconstruído expandido;
/// subárvores não-canonicalizáveis permanecem átomos intactos.
/// Ex.: `expand((x + 1) * (x - 1))` == forma de `x^2 - 1` (igualdade via equivalent()).
SYMMATH_API Expression expand(const Expression& expression);
/// Variante sob hipóteses (ex.: positive(b) habilita `(b^m)^q -> b^(m*q)` dentro da expansão).
SYMMATH_API Expression expand(const Expression& expression, const Assumptions& assumptions);

/// Expande RECURSIVAMENTE todas as subestruturas (mesma política de átomos honestos nas folhas).
/// Ex.: `expand_all((x + 1)^2 * y)` distribui também dentro da potência.
SYMMATH_API Expression expand_all(const Expression& expression);
/// Variante recursiva sob hipóteses.
SYMMATH_API Expression expand_all(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
