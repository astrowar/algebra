// ── Symbolic integration: integrate_term (early rules) ───────────────────────
// Handles zero, constants, polynomials, 1/(1+x^2), log(x).
// Falls through to integrate_term_ext for substitution/trig/affine rules.
#include <algebra/integration/integration_detail.hpp>

#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

// A (flattened) product containing a literal-0 factor is identically zero.
// Cheap structural check: walk Mul nodes, flag if any direct factor is 0.
auto mul_has_zero_factor(const E& e) -> bool {
    std::function<bool(const E&)> rec = [&](const E& n) -> bool {
        if (n.op == E::Op::Number) return n.num() == NumValue{std::int64_t{0}};
        if (n.op == E::Op::Mul && n.lhs && n.rhs)
            return rec(*n.lhs) || rec(*n.rhs);
        return false;
    };
    return rec(e);
}

auto integrate_term(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;

    if (e.is_zero() || mul_has_zero_factor(e)) {
        o.primitive = number_zero();
        o.completion = C::Complete;
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.fired = true;
        return o;
    }
    if (!has_free_var(e, var)) {
        o.primitive = mul2(e.clone(), var_node(var));
        o.completion = C::Complete; o.fired = true;
        bool has_param = false;
        std::function<void(const E&)> scan = [&](const E& n) {
            if (n.op == E::Op::Variable
                && !is_math_constant(n.name()))
                { has_param = true; return; }
            if (n.lhs) scan(*n.lhs);
            if (n.rhs) scan(*n.rhs);
            for (const auto& a : n.args()) scan(*a);
        };
        scan(e);
        if (has_param) {
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions =
                {"(parameters of the integrand kept constant)"};
        } else {
            o.coverage = IntegrationCoverage::OriginalDomainCovered;
        }
        return o;
    }

    {
        Rational c = 1; std::int64_t n = 0;
        if (as_cvar_pow(e, var, c, n)) {
            if (n == -1) {
                UExpr core = apply1("log",
                    apply1("abs", var_node(var)));
                o.primitive = (c == Rational{1})
                    ? std::move(core)
                    : mul2(number_rat(c), std::move(core));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage =
                    IntegrationCoverage::ConditionalRegion;
            } else if (n >= 0) {
                UExpr top = pow2(var_node(var), number_int(n + 1));
                if (c != Rational{1})
                    top = mul2(number_rat(c), std::move(top));
                o.primitive =
                    div2(std::move(top), number_int(n + 1));
                o.coverage =
                    IntegrationCoverage::OriginalDomainCovered;
            } else {
                UExpr top = pow2(var_node(var), number_int(n + 1));
                if (c != Rational{1})
                    top = mul2(number_rat(c), std::move(top));
                o.primitive =
                    div2(std::move(top), number_int(n + 1));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage =
                    IntegrationCoverage::ConditionalRegion;
            }
            o.completion = C::Complete; o.fired = true;
            return o;
        }
    }

    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
        && is_one_plus_var_sq(*e.rhs, var)) {
        o.primitive = apply1("atan", var_node(var));
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    if (e.op == E::Op::Apply && e.name() == "log"
        && e.args().size() == 1 && e.args()[0]->is_var(var)) {
        o.primitive = sub2(
            mul2(e.args()[0]->clone(),
                 apply1("log", e.args()[0]->clone())),
            e.args()[0]->clone());
        o.conditions = {std::string(var) + " > 0"};
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    return integrate_term_ext(e, var);
}

} // namespace integration
} // namespace detail
} // namespace algebra
