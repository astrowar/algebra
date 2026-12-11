// ── Definitions for <algebra/expr_shape.hpp> (compiled once, not per TU) ──────
// The header keeps the contract (what each reader accepts, and the promise that
// the exponent comes back as the int64 the tree stores); the bodies are here.
#include "core/expr/expr_shape.hpp"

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
    if (e.op != Expr::Op::Apply || !name_eq(e.name(), name) || e.args().size() != 1)
        return nullptr;
    return e.args()[0].get();
}

// U6 core: the shared scalar×powers descent. Semantics merged from the two
// hand-rolled walkers it replaces (verified line-by-line against both contracts,
// including the R24 narrowing history and the R30 sign-survival case — neither
// walker owned those here; they live in their callers' adapters):
//   Number    → coeff (any kind; exactness is the CALLER's decision)
//   Variable  → powers[name] = 1
//   Pow       → integral base-var exponent stored as-is (sign kept); negative
//               exponents mark BadExponent; non-integral/non-var bases are
//               NotMonomial (Reject) or ignored (Ignore)
//   Neg/Mul   → coeff product / power-sum, statuses merge worst-first
//   anything else → Reject marks NotMonomial; Ignore contributes nothing.
auto scalar_powers(const Expr& e, UnknownPolicy policy) -> ScalarPowers {
    using E = Expr;
    auto merge_status = [](ScalarPowers::Status a, ScalarPowers::Status b) {
        if (a == ScalarPowers::Status::NotMonomial ||
            b == ScalarPowers::Status::NotMonomial)
            return ScalarPowers::Status::NotMonomial;
        return (a == ScalarPowers::Status::BadExponent ||
                b == ScalarPowers::Status::BadExponent)
                   ? ScalarPowers::Status::BadExponent
                   : ScalarPowers::Status::Monomial;
    };
    ScalarPowers sp;
    switch (e.op) {
        case E::Op::Number:
            sp.coeff  = e.num();
            sp.status = ScalarPowers::Status::Monomial;
            return sp;
        case E::Op::Variable:
            sp.coeff             = NumValue{std::int64_t{1}};
            sp.powers[std::string(e.name())] = 1;
            sp.status            = ScalarPowers::Status::Monomial;
            return sp;
        case E::Op::Pow: {
            auto vp = as_var_power(e);
            if (!vp) {
                // Non-integral exponent / non-var base: unknown shape — Reject
                // marks it, Ignore contributes nothing (matches the historical
                // degree readers, which returned 0 here).
                sp.status = policy == UnknownPolicy::Ignore
                                ? ScalarPowers::Status::Monomial
                                : ScalarPowers::Status::NotMonomial;
                if (policy == UnknownPolicy::Ignore)
                    sp.coeff = NumValue{std::int64_t{1}};
                return sp;
            }
            sp.coeff              = NumValue{std::int64_t{1}};
            sp.powers[std::string(vp->var)] = vp->exponent;
            sp.status = vp->exponent < 0
                            ? ScalarPowers::Status::BadExponent
                            : ScalarPowers::Status::Monomial;
            return sp;
        }
        case E::Op::Neg: {
            if (!e.lhs) { sp.status = ScalarPowers::Status::NotMonomial; return sp; }
            auto inner = scalar_powers(*e.lhs, policy);
            if (inner.status == ScalarPowers::Status::Monomial ||
                inner.status == ScalarPowers::Status::BadExponent) {
                sp.coeff  = -inner.coeff;
                sp.powers = std::move(inner.powers);
                sp.status = inner.status;
            } else {
                sp.status = policy == UnknownPolicy::Ignore
                                ? ScalarPowers::Status::Monomial
                                : ScalarPowers::Status::NotMonomial;
                if (policy == UnknownPolicy::Ignore)
                    sp.coeff = NumValue{std::int64_t{1}};
            }
            return sp;
        }
        case E::Op::Mul: {
            if (!e.lhs || !e.rhs) { sp.status = ScalarPowers::Status::NotMonomial; return sp; }
            auto l = scalar_powers(*e.lhs, policy);
            auto r = scalar_powers(*e.rhs, policy);
            const bool l_ok = l.status != ScalarPowers::Status::NotMonomial;
            const bool r_ok = r.status != ScalarPowers::Status::NotMonomial;
            if (!l_ok && !r_ok) {
                sp.status = policy == UnknownPolicy::Ignore
                                ? ScalarPowers::Status::Monomial
                                : ScalarPowers::Status::NotMonomial;
                if (policy == UnknownPolicy::Ignore)
                    sp.coeff = NumValue{std::int64_t{1}};
                return sp;
            }
            sp.status = merge_status(l.status, r.status);
            sp.coeff  = (l_ok ? l.coeff : NumValue{std::int64_t{1}})
                      * (r_ok ? r.coeff : NumValue{std::int64_t{1}});
            if (l_ok) for (auto&& [k, v] : l.powers) sp.powers[k] += v;
            if (r_ok) for (auto&& [k, v] : r.powers) sp.powers[k] += v;
            return sp;
        }
        default:
            sp.status = policy == UnknownPolicy::Ignore
                            ? ScalarPowers::Status::Monomial
                            : ScalarPowers::Status::NotMonomial;
            if (policy == UnknownPolicy::Ignore)
                sp.coeff = NumValue{std::int64_t{1}};
            return sp;
    }
}

}  // namespace algebra::detail::expr
