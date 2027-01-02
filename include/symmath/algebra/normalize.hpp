#ifndef SYMMATH_ALGEBRA_NORMALIZE_HPP
#define SYMMATH_ALGEBRA_NORMALIZE_HPP
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
namespace symmath {
/* Canonizacao de entrada e dobramento numerico de subarvores: movido do
 * adaptador do REPL (ui/adapter) em 2027-01-02. Sao decisoes de forma
 * matematica (fundir racionais, dobrar subarvores fechadas), nao de
 * apresentacao — por isso vivem na biblioteca. */
SYMMATH_API Expression normalize_basic(const Expression& expression);
SYMMATH_API bool subtree_is_closed_numeric(const Expression& expression);
SYMMATH_API Expression fold_if_pure_numeric(const Expression& expression);
SYMMATH_API Expression fold_numeric_subtrees(const Expression& expression, bool in_add = false,
                                             double* propagated_error = nullptr);
SYMMATH_API bool is_gaussian_rational_expr(const Expression& expression);
SYMMATH_API bool mentions_imaginary_unit(const Expression& expression);
SYMMATH_API Expression drop_zero_terms(const Expression& expression);
SYMMATH_API Expression fold_coeffs(const Expression& expression, double* propagated_error = nullptr);
}  // namespace symmath
#endif
