// integrate_term, validate, and the top-level integrate() driver.
// Part of the integration_*.cpp split (see integration_detail.hpp).
#include <algebra/integration/integration.hpp>
#include <algebra/integration/integration_detail.hpp>

#include <algebra/equality/equality_check.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::detail::integration {

using E = Expr;

auto integrate_term_ext(const E& e, std::string_view var)
    -> TermOutcome {
    using C = IntegrationCompletion;
    using S = IntegrationStopReason;
    TermOutcome o;
    Rational a = 0, b = 0;

    {
        auto qs = try_quotient_sub(e, var);
        if (qs.fired) { o = std::move(qs); return o; }
    }
    {
        auto ps = try_product_sub(e, var);
        if (ps.fired) { o = std::move(ps); return o; }
    }
    {
        auto ts = try_trig(e, var);
        if (ts.fired) { o = std::move(ts); return o; }
    }
    {
        auto hs = try_hyperbolic(e, var);
        if (hs.fired) { o = std::move(hs); return o; }
    }
    {
        auto rd = try_reduction(e, var);
        if (rd.fired) { o = std::move(rd); return o; }
    }
    {
        auto tp = try_trig_product(e, var);
        if (tp.fired) { o = std::move(tp); return o; }
    }
    {
        // Generalized derivative substitution: catches the complete expected
        // differential c * g' * K(g) for the reusable kernel table (composed
        // kernels included), which the single-shape quotient/product paths miss.
        auto gs = try_generalized_sub(e, var);
        if (gs.fired) { o = std::move(gs); return o; }
    }
    {
        // Rational functions over Q(x): polynomial division + factorization +
        // partial fractions + linear/quadratic primitive rules (Gate 3).
        auto rs = integrate_rational(e, var);
        if (rs.fired) { o = std::move(rs); return o; }
    }
    {
        auto ls = try_poly_log(e, var);
        if (ls.fired) { o = std::move(ls); return o; }
    }
    {
        // Finite parts families (Gate 4): polynomial * exp/sin/cos, polynomial
        // * log/atan (parts -> rational remainder), powers of log, cyclic exp*trig.
        auto ps = try_parts(e, var);
        if (ps.fired) { o = std::move(ps); return o; }
    }
    {
        auto pet = try_poly_exp_trig(e, var);
        if (pet.fired) { o = std::move(pet); return o; }
    }
    {
        // Real radical kernels (Gate 5): the narrow 8.1 lookup.
        auto rads = try_radical(e, var);
        if (rads.fired) { o = std::move(rads); return o; }
    }
    {
        // The sqrt(x) variable change (section 8.2), exact on x>0.
        auto ss = try_sqrt_sub(e, var);
        if (ss.fired) { o = std::move(ss); return o; }
    }
    {
        auto ds = try_domain(e, var);
        if (ds.fired) { o = std::move(ds); return o; }
    }
    {
        auto pa = try_param_affine(e, var);
        if (pa.fired) { o = std::move(pa); return o; }
    }
    {
        auto pq = try_param_quad(e, var);
        if (pq.fired) { o = std::move(pq); return o; }
    }

    if (e.op == E::Op::Apply && e.args().size() == 1
        && e.args()[0]->op == E::Op::Pow && e.args()[0]->lhs
        && e.args()[0]->lhs->is_var(var)) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "non-affine argument of " + e.name();
        return o;
    }

    {
        Rational aa = 0, ab = 0;
        const E* base = nullptr;
        if (e.op == E::Op::Pow && e.lhs)
            base = e.lhs.get();
        else if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
                 && e.rhs)
            base = e.rhs.get();
        else if (e.op == E::Op::Apply && e.args().size() == 1)
            base = e.args()[0].get();
        if (base && as_affine(*base, var, aa, ab)
            && aa != Rational{0}) {
            a = aa;
            if (e.op == E::Op::Pow && e.rhs) {
                if (auto n = is_int_number(*e.rhs)) {
                    if (*n != -1) {
                        o.primitive = div2(
                            pow2(UExpr(base->clone()),
                                 number_int(*n + 1)),
                            number_rat(a * Rational(*n + 1)));
                        o.conditions =
                            {std::string(var) + " != 0"};
                        o.coverage =
                            IntegrationCoverage::ConditionalRegion;
                        o.completion = C::Complete; o.fired = true;
                        return o;
                    }
                }
            } else if (e.op == E::Op::Div) {
                o.primitive = div2(
                    apply1("log",
                          apply1("abs", UExpr(base->clone()))),
                    number_rat(a));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage =
                    IntegrationCoverage::ConditionalRegion;
                o.completion = C::Complete; o.fired = true;
                return o;
            } else if (e.op == E::Op::Apply) {
                if (e.name() == "exp") {
                    o.primitive = div2(
                        apply1("exp", UExpr(base->clone())),
                        number_rat(a));
                    o.coverage =
                        IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true;
                    return o;
                }
                if (e.name() == "sin") {
                    o.primitive = div2(
                        apply1("cos", UExpr(base->clone())),
                        number_rat(-a));
                    o.coverage =
                        IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true;
                    return o;
                }
                if (e.name() == "cos") {
                    o.primitive = div2(
                        apply1("sin", UExpr(base->clone())),
                        number_rat(a));
                    o.coverage =
                        IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true;
                    return o;
                }
            }
        }
    }

    if (as_affine(e, var, a, b) && a != Rational{0}) {
        o.primitive = add2(
            div2(mul2(number_rat(a),
                      pow2(var_node(var), number_int(2))),
                 number_int(2)),
            mul2(number_rat(b), var_node(var)));
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    o.completion = C::Unevaluated;
    o.stop_reason = S::UnsupportedExpression;
    o.diagnostic = "integrand outside the supported fragment";
    return o;
}

} // namespace algebra::detail::integration
