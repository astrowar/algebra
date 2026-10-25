// ── Definitions for <algebra/rewrite_common.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/rewrite/rewrite_common.hpp>

namespace algebra::detail::simplify {

auto is_double_neg(const Expr& operand) -> bool {
    return operand.op == Expr::Op::Neg;
}

auto identity_value(bool is_add) -> NumValue {
    return is_add ? NumValue{std::int64_t{0}} : NumValue{std::int64_t{1}};
}

auto is_identity(bool is_add, const Expr& t) -> bool {
    return t.op == Expr::Op::Number && t.num() == identity_value(is_add);
}
}  // namespace algebra::detail::simplify
