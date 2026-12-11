// ── Symbolic integration: substitution rules ─────────────────────────────────
// Quotient and product substitution (g'/g, g'*H(g) patterns).
// Part of the integration_*.cpp split (see integration_detail.hpp).
#include "integration/integration_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;
auto try_product_sub(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    if (e.op != E::Op::Mul || !e.lhs || !e.rhs) return o;

    auto try_pair = [&](const E& deriv_side, const E& h_side)
        -> TermOutcome {
        TermOutcome r;
        std::vector<const E*> candidates;
        collect_inner_candidates(h_side, var, candidates);

        for (const E* g : candidates) {
            auto dg = algebra::derivative(UExpr(g->clone()), var);
            // derivative() reports unknown kernels (sec/csc/…) as nullptr;
            // an unevaluable inner derivative simply skips this candidate
            // (IN-46: never dereference the null).
            if (!dg) continue;
            auto c = exact_proportional(deriv_side, *dg, PolyLimits::defaults());
            if (!c || *c == Rational{0}) continue;
            auto gc = UExpr(g->clone());

            if (h_side.op == E::Op::Apply && name_eq(h_side.name(), "exp")
                && h_side.args().size() == 1
                && algebra::structurally_equal(*h_side.args()[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("exp", std::move(gc))
                    : mul2(number_rat(*c), apply1("exp", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Apply && name_eq(h_side.name(), "sin")
                && h_side.args().size() == 1
                && algebra::structurally_equal(*h_side.args()[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? E::neg(apply1("cos", std::move(gc)))
                    : E::neg(mul2(number_rat(*c),
                                   apply1("cos", std::move(gc))));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Apply && name_eq(h_side.name(), "cos")
                && h_side.args().size() == 1
                && algebra::structurally_equal(*h_side.args()[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("sin", std::move(gc))
                    : mul2(number_rat(*c),
                           apply1("sin", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Div && h_side.lhs
                && h_side.lhs->is_one()
                && algebra::structurally_equal(*h_side.rhs, *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("log", apply1("abs", std::move(gc)))
                    : mul2(number_rat(*c),
                           apply1("log", apply1("abs", std::move(gc))));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::ConditionalRegion;
                r.conditions = {g->print() + " != 0"};
                return r;
            }
            if (h_side.op == E::Op::Apply && name_eq(h_side.name(), "atan")
                && h_side.args().size() == 1
                && algebra::structurally_equal(*h_side.args()[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("atan", std::move(gc))
                    : mul2(number_rat(*c),
                           apply1("atan", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Apply && name_eq(h_side.name(), "asin")
                && h_side.args().size() == 1
                && algebra::structurally_equal(*h_side.args()[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("asin", std::move(gc))
                    : mul2(number_rat(*c),
                           apply1("asin", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::ConditionalRegion;
                r.conditions = {"-1 < " + g->print() + " < 1"};
                return r;
            }
            if (h_side.op == E::Op::Pow && h_side.lhs && h_side.rhs
                && algebra::structurally_equal(*h_side.lhs, *g)) {
                auto k = is_int_number(*h_side.rhs);
                if (k) {
                    if (*k == 0) {
                        r.primitive = (*c == Rational{1})
                            ? std::move(gc)
                            : mul2(number_rat(*c), std::move(gc));
                        r.completion = C::Complete; r.fired = true;
                        r.coverage =
                            IntegrationCoverage::OriginalDomainCovered;
                        return r;
                    } else if (*k != -1) {
                        auto top = pow2(UExpr(g->clone()),
                                        number_int(*k + 1));
                        if (*c != Rational{1})
                            top = mul2(number_rat(*c), std::move(top));
                        r.primitive =
                            E::div(std::move(top), number_int(*k + 1));
                        r.completion = C::Complete; r.fired = true;
                        r.coverage =
                            IntegrationCoverage::OriginalDomainCovered;
                        return r;
                    }
                }
            }
        }
        return r;
    };

    auto r1 = try_pair(*e.lhs, *e.rhs);
    if (r1.fired) return r1;
    auto r2 = try_pair(*e.rhs, *e.lhs);
    if (r2.fired) return r2;
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
