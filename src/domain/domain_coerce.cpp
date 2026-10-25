// ── Definitions for <algebra/domain_coerce.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/domain/domain_coerce.hpp>

#include <memory>
#include <optional>

namespace algebra::detail::domain {

auto has_real_leaf(const Expr& e) -> bool {
    switch (e.op) {
        case Expr::Op::Number:   return e.num().is_real();
        case Expr::Op::Variable: return false;
        case Expr::Op::Neg:      return has_real_leaf(*e.lhs);
        case Expr::Op::Add:
        case Expr::Op::Sub:
        case Expr::Op::Mul:
        case Expr::Op::Div:
        case Expr::Op::Pow:      return has_real_leaf(*e.lhs) || has_real_leaf(*e.rhs);
        case Expr::Op::Apply:
            for (const auto& a : e.args())
                if (has_real_leaf(*a)) return true;
            return false;
    }
    return false;
}

auto to_exact(const Expr& e) -> std::optional<UExpr> {
    if (has_real_leaf(e)) return std::nullopt;
    return e.clone();
}
}  // namespace algebra::detail::domain
