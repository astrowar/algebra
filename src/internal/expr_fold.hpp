// internal/expr_fold.hpp — folds Q-exatos de linalg: dona única das duas famílias.
// LEAF: só nó Rational (identidade/zero e racionais puros combinam EXATOS; nada de
// redistribuição nem reescrita de formas). DEEP: leitura racional recursiva
// (rational_tree_value) + colapso POW-POW, para onde a forma publicada precisa dobrar.
// As políticas diferem de propósito — unificar o mecanismo, não a política.
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath::internal {

// --- Família LEAF (antes: matrix.cpp) -------------------------------------------
std::optional<Rational> leaf_rational(const Expression& expr);
Expression fold_product_leaf(const Expression& left_factor, const Expression& right_factor);
Expression accumulate_folded_leaf(const Expression& accumulator, const Expression& term);
Expression fold_sum_leaf(const Expression& left_term, const Expression& right_term);
Expression negate_entry_leaf(const Expression& entry);

// --- Família DEEP (antes: vector_geometry.cpp) ----------------------------------
std::optional<Integer> integer_nth_root(const Integer& n, unsigned b);
std::optional<Rational> rational_tree_value(const Expression& expr);
Rational rat_neg(const Rational& a);
Expression fold_product_deep(const Expression& left_factor, const Expression& right_factor);
Expression accumulate_folded_deep(Expression accumulator, const Expression& term);
Expression combine_sub(Expression left_term, const Expression& right_term);
Expression fold_quotient(const Expression& numerator, const Expression& denominator);
Expression folded_dot(const std::vector<Expression>& a, const std::vector<Expression>& b);

}  // namespace symmath::internal
