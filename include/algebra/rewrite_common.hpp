#pragma once
// ── Shared universal rewrite primitives ────────────────────────────────────────
// The "universal" rules — those that hold over any domain and need no algebraic
// combination — are defined once here and shared by both `simplify`
// (<algebra/manipulation.hpp>) and `canonicalize` (<algebra/canonicalize.hpp>)
// so the two stay in sync. These are pure predicates/constants; the
// ownership-specific tree surgery (who moves what) stays in each caller.

#include <algebra/expr.hpp>

namespace algebra {
namespace detail {

// True if `operand` (the argument of a Neg) is itself a Neg — i.e. the
// enclosing Neg is a double negation that collapses to `operand`'s operand.
// `operand` must already be reduced (simplified or canonicalized).
template <Numeric N>
[[nodiscard]] auto is_double_neg(const Expr<N>& operand) -> bool {
    return operand.op == Expr<N>::Op::Neg;
}

// The identity (neutral) value of an associative operator: 0 for Add, 1 for Mul.
template <Numeric N>
[[nodiscard]] auto identity_value(bool is_add) -> N {
    return is_add ? N{0} : N{1};
}

// True if `t` is a Number equal to the identity value for the operator
// (0 for Add, 1 for Mul) — the operand that contributes nothing and may be dropped.
template <Numeric N>
[[nodiscard]] auto is_identity(bool is_add, const Expr<N>& t) -> bool {
    return t.op == Expr<N>::Op::Number && t.value == identity_value<N>(is_add);
}

} // namespace detail
} // namespace algebra
