// ── Accessors + structural predicates for <algebra/expr/expr.hpp> ──────────────
// Companion TU to expr_ops.cpp: the small member bodies (Extra materialization,
// id decode, one-line predicates) live HERE so TUs including expr.hpp compile
// declarations only. Moved out of the header per TODO_PRIORITARIO.md hygiene.
#include <algebra/core/text_sink.hpp>
#include <algebra/expr/expr.hpp>

#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {

// ── Structural predicates ─────────────────────────────────────────────────────

auto Expr::is_number(const NumValue& v) const -> bool {
    return op == Op::Number && num() == v;
}

auto Expr::is_zero() const -> bool {
    return op == Op::Number && num() == NumValue{std::int64_t{0}};
}

auto Expr::is_one() const -> bool {
    return op == Op::Number && num() == NumValue{std::int64_t{1}};
}

auto Expr::is_neg_one() const -> bool {
    return op == Op::Number && num() == NumValue{std::int64_t{-1}};
}

auto Expr::is_var(std::string_view n) const -> bool {
    return op == Op::Variable && name() == n;
}

auto Expr::as_var() const -> Var {
    return op == Op::Variable ? Var(sym_id()) : Var();
}

auto SameVar(const Expr& a, const Expr& b) -> bool {
    return a.op == Expr::Op::Variable && b.op == Expr::Op::Variable
        && a.sym_id() != kNoSymbol && a.sym_id() == b.sym_id();
}

}  // namespace algebra
