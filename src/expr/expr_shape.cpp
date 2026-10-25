// ── Definitions for <algebra/expr_shape.hpp> (compiled once, not per TU) ──────
// The header keeps the contract (what each reader accepts, and the promise that
// the exponent comes back as the int64 the tree stores); the bodies are here.
#include <algebra/expr/expr_shape.hpp>

#include <algebra/expr/expr.hpp>

#include <cstdint>
#include <optional>
#include <string_view>

namespace algebra::detail::expr {

auto as_int_power(const Expr& e) -> std::optional<std::int64_t> {
    using E = Expr;
    if (e.op != E::Op::Pow || !e.rhs || e.rhs->op != E::Op::Number)
        return std::nullopt;
    return e.rhs->num().as_int();   // nullopt for a non-integral exponent
}

auto as_var_power(const Expr& e) -> std::optional<VarPower> {
    using E = Expr;
    if (e.op != E::Op::Pow || !e.lhs || !e.rhs || e.lhs->op != E::Op::Variable)
        return std::nullopt;
    auto k = as_int_power(e);
    if (!k) return std::nullopt;
    return VarPower{std::string_view{e.lhs->name()}, *k};
}

auto as_var_power(const Expr& e, std::string_view var) -> std::optional<std::int64_t> {
    auto vp = as_var_power(e);
    if (!vp || vp->var != var) return std::nullopt;
    return vp->exponent;
}

auto as_apply(const Expr& e, std::string_view name) -> const Expr* {
    if (e.op != Expr::Op::Apply || e.name() != name || e.args().size() != 1)
        return nullptr;
    return e.args()[0].get();
}

}  // namespace algebra::detail::expr
