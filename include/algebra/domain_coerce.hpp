#pragma once
// ── Exactness: to_exact (gate for the equality engine's exact tiers) ─────────
// The exact tiers (canonical / polynomial / rational / elementary) and the
// exact evaluation (try_eval) reason over ℚ. A tree whose Number leaves are
// all Int or Rational is already exact; a tree containing any Real leaf is
// not (Real constants are IEEE-754 values, so "exact" would be a lie).
// to_exact is the CT-03 gate: such a query reports Unknown with a
// diagnostic instead of guessing.

#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <memory>
#include <optional>

namespace algebra::detail::domain {

// Does the subtree contain a Number leaf of Real kind?
[[nodiscard]] inline auto has_real_leaf(const Expr& e) -> bool {
    switch (e.op) {
        case Expr::Op::Number:   return e.num.is_real();
        case Expr::Op::Variable: return false;
        case Expr::Op::Neg:      return has_real_leaf(*e.lhs);
        case Expr::Op::Add:
        case Expr::Op::Sub:
        case Expr::Op::Mul:
        case Expr::Op::Div:
        case Expr::Op::Pow:      return has_real_leaf(*e.lhs) || has_real_leaf(*e.rhs);
        case Expr::Op::Apply:
            for (const auto& a : e.args)
                if (has_real_leaf(*a)) return true;
            return false;
    }
    return false;
}

// The exact (Int/Rational-leaf) view of e, or nullopt when e contains a
// Real leaf. When e is exact, the result is structurally identical to e.
[[nodiscard]] inline auto to_exact(const Expr& e) -> std::optional<std::unique_ptr<Expr>> {
    if (has_real_leaf(e)) return std::nullopt;
    return e.clone();
}

}  // namespace algebra::detail::domain
