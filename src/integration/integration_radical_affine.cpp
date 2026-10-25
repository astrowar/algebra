// ── Symbolic integration: affine radicals P(x)*(ax+b)^r (Gate 5, Part 1) ───────
// TBL-017: sqrt(x-a)
// TBL-020: x*sqrt(x-a)
// TBL-023: x/sqrt(x+a)
// TBL-026: x*sqrt(ax+b)
#include <algebra/integration/integration_detail.hpp>
#include <vector>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
// Checks if e is (ax+b)^r where r is rational (e.g. 1/2 or -1/2)
auto match_affine_power(const E& e, std::string_view var, Rational& a, Rational& b, Rational& r) -> bool {
    // 1. sqrt(ax+b)
    if (e.op == E::Op::Apply && e.name() == "sqrt" && e.args().size() == 1) {
        if (as_affine(*e.args()[0], var, a, b)) {
            r = Rational{1, 2};
            return true;
        }
    }
    // 2. 1/sqrt(ax+b)
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one() && e.rhs) {
        if (e.rhs->op == E::Op::Apply && e.rhs->name() == "sqrt" && e.rhs->args().size() == 1) {
            if (as_affine(*e.rhs->args()[0], var, a, b)) {
                r = Rational{-1, 2};
                return true;
            }
        }
    }
    // 3. (ax+b)^r
    if (e.op == E::Op::Pow && e.lhs && e.rhs && e.rhs->op == E::Op::Number) {
        if (as_affine(*e.lhs, var, a, b)) {
            r = e.rhs->num().to_rational();
            return true;
        }
    }
    return false;
}
} // namespace

auto try_radical_affine(const E& f, std::string_view var) -> TermOutcome {
    Rational a = 0, b = 0, r = 0;

    // 1. Pure radical: (ax+b)^r with P(x) = 1
    if (match_affine_power(f, var, a, b, r)) {
        if (a != Rational{0} && r != Rational{-1}) {
            auto rp1 = r + Rational{1};
            auto axb = add2(mul2(number_rat(a), var_node(var)), number_rat(b));
            UExpr core;
            if (rp1 == Rational{3, 2}) {
                // (ax+b)^(3/2) = (ax+b)*sqrt(ax+b)
                auto sq = apply1("sqrt", UExpr(axb->clone()));
                core = mul2(std::move(axb), std::move(sq));
            } else {
                core = pow2(std::move(axb), number_rat(rp1));
            }
            auto coeff = Rational{1} / (a * rp1);
            auto prim = mul2(number_rat(coeff), std::move(core));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {std::string(var) + " > " + number_rat(-b / a)->print()});
        }
    }

    // 2. x * (ax+b)^r  or  x / sqrt(ax+b)
    auto match_x_times_rad = [&](const E& node, Rational& a_out, Rational& b_out, Rational& r_out) -> bool {
        if (node.op == E::Op::Mul && node.lhs && node.rhs) {
            if (node.lhs->is_var(var) && match_affine_power(*node.rhs, var, a_out, b_out, r_out)) return true;
            if (node.rhs->is_var(var) && match_affine_power(*node.lhs, var, a_out, b_out, r_out)) return true;
        }
        if (node.op == E::Op::Div && node.lhs && node.rhs && node.lhs->is_var(var)) {
            if (node.rhs->op == E::Op::Apply && node.rhs->name() == "sqrt" && node.rhs->args().size() == 1) {
                if (as_affine(*node.rhs->args()[0], var, a_out, b_out)) {
                    r_out = Rational{-1, 2};
                    return true;
                }
            }
        }
        return false;
    };

    if (match_x_times_rad(f, a, b, r) && a != Rational{0}) {
        // Substitution u = ax+b => x = (u-b)/a, dx = du/a
        // integral x*(ax+b)^r dx = 1/a^2 * integral (u-b)*u^r du
        // = 1/a^2 * [ u^(r+2)/(r+2) - b*u^(r+1)/(r+1) ]
        auto r1 = r + Rational{1};
        auto r2 = r + Rational{2};
        if (r1 != Rational{0} && r2 != Rational{0}) {
            auto axb = add2(mul2(number_rat(a), var_node(var)), number_rat(b));
            if (r == Rational{1, 2}) {
                // (ax+b)^(3/2) * [ (ax+b)/(5/2) - b/(3/2) ] / a^2
                // = (ax+b)^(3/2) * 2 * [ 3(ax+b) - 5b ] / (15*a^2)
                // = 2*(3ax - 2b) * (ax+b)^(3/2) / (15*a^2)
                auto poly = add2(mul2(number_rat(Rational{3} * a), var_node(var)),
                                 number_rat(Rational{-2} * b));
                auto sq = apply1("sqrt", UExpr(axb->clone()));
                auto rad = mul2(std::move(axb), std::move(sq));
                auto num = mul2(number_rat(Rational{2} / (Rational{15} * a * a)),
                                mul2(std::move(poly), std::move(rad)));
                return make_outcome(std::move(num), IntegrationCoverage::ConditionalRegion,
                                    {std::string(var) + " > " + number_rat(-b / a)->print()});
            } else if (r == Rational{-1, 2}) {
                // x / sqrt(ax+b)
                // = sqrt(ax+b) * [ 2(ax+b)/3 - 2b ] / a^2
                // = 2*(ax - 2b) * sqrt(ax+b) / (3*a^2)
                auto poly = add2(mul2(number_rat(a), var_node(var)),
                                 number_rat(Rational{-2} * b));
                auto rad = apply1("sqrt", std::move(axb));
                auto num = mul2(number_rat(Rational{2} / (Rational{3} * a * a)),
                                mul2(std::move(poly), std::move(rad)));
                return make_outcome(std::move(num), IntegrationCoverage::ConditionalRegion,
                                    {std::string(var) + " > " + number_rat(-b / a)->print()});
            }
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
