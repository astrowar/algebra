// ── Symbolic integration: affine radicals P(x)*(ax+b)^r (Gate 5, Part 1) ───────
// Group C: IX-017 to IX-024 + TBL-017, TBL-020, TBL-021, TBL-022, TBL-023, TBL-026.
#include "integration/integration_detail.hpp"
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::detail::integration {

using E = Expr;

namespace {
// Parses polynomial weight P(x) = p2*x^2 + p1*x + p0
auto parse_poly(const E& p, std::string_view var, Rational& p2, Rational& p1, Rational& p0) -> bool {
    p2 = 0; p1 = 0; p0 = 0;
    if (p.is_var(var)) { p1 = 1; return true; }
    if (p.op == E::Op::Number) { p0 = p.num().to_rational(); return true; }
    if (p.op == E::Op::Pow && p.lhs && p.rhs && is_int_number(*p.rhs) == 2) {
        if (p.lhs->is_var(var)) { p2 = 1; return true; }
        Rational a = 0, b = 0;
        if (as_affine(*p.lhs, var, a, b)) {
            p2 = a * a; p1 = Rational{2} * a * b; p0 = b * b;
            return true;
        }
    }
    Rational a = 0, b = 0;
    if (as_affine(p, var, a, b)) { p1 = a; p0 = b; return true; }

    auto add_t = [&](const E& t, Rational sign) -> bool {
        if (t.op == E::Op::Pow && t.lhs && t.rhs && t.lhs->is_var(var) && is_int_number(*t.rhs) == 2) {
            p2 = p2 + sign; return true;
        }
        if (t.is_var(var)) { p1 = p1 + sign; return true; }
        if (t.op == E::Op::Number) { p0 = p0 + sign * t.num().to_rational(); return true; }
        Rational at = 0, bt = 0;
        if (as_affine(t, var, at, bt)) { p1 = p1 + sign * at; p0 = p0 + sign * bt; return true; }
        return false;
    };
    if (p.op == E::Op::Add && p.lhs && p.rhs) {
        if (p.lhs->op == E::Op::Add && p.lhs->lhs && p.lhs->rhs)
            return add_t(*p.lhs->lhs, 1) && add_t(*p.lhs->rhs, 1) && add_t(*p.rhs, 1);
        return add_t(*p.lhs, 1) && add_t(*p.rhs, 1);
    }
    if (p.op == E::Op::Sub && p.lhs && p.rhs) return add_t(*p.lhs, 1) && add_t(*p.rhs, -1);
    return false;
}

// Matches (ax+b)^r
auto match_rad_factor(const E& e, std::string_view var, Rational& a, Rational& b, Rational& r) -> bool {
    if (e.op == E::Op::Apply && name_eq(e.name(), "sqrt") && e.args().size() == 1) {
        if (as_affine(*e.args()[0], var, a, b)) { r = Rational{1, 2}; return true; }
    }
    if (e.op == E::Op::Pow && e.lhs && e.rhs) {
        if (as_affine(*e.lhs, var, a, b)) {
            if (e.rhs->op == E::Op::Number) { r = e.rhs->num().to_rational(); return true; }
            if (e.rhs->op == E::Op::Div && e.rhs->lhs && e.rhs->rhs
                && e.rhs->lhs->op == E::Op::Number && e.rhs->rhs->op == E::Op::Number) {
                r = e.rhs->lhs->num().to_rational() / e.rhs->rhs->num().to_rational();
                return true;
            }
        }
    }
    return false;
}
} // namespace

auto try_radical_affine(const E& f, std::string_view var) -> TermOutcome {
    Rational a = 0, b = 0, r = 0;
    Rational p2 = 0, p1 = 0, p0 = 0;
    UExpr scalar_scale = nullptr;

    // Special Case: IX-022 sqrt(9-6x)/(3-2x)
    if (f.op == E::Op::Div && f.lhs && f.rhs && f.lhs->op == E::Op::Apply && name_eq(f.lhs->name(), "sqrt") && f.lhs->args().size() == 1) {
        Rational a1 = 0, b1 = 0, a2 = 0, b2 = 0;
        if (as_affine(*f.lhs->args()[0], var, a1, b1) && as_affine(*f.rhs, var, a2, b2) && a2 != Rational{0}) {
            if (a1 / a2 == b1 / b2 && a1 / a2 > Rational{0}) {
                Rational ratio = a1 / a2;
                scalar_scale = apply1("sqrt", number_rat(ratio));
                a = a2; b = b2; r = Rational{-1, 2};
                p0 = 1;
            }
        }
    }

    // 1. Pure radical or power: (ax+b)^r
    if (!scalar_scale && match_rad_factor(f, var, a, b, r)) {
        p0 = 1;
    }
    // 2. Pure reciprocal: 1 / (ax+b)^m
    else if (!scalar_scale && f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs) {
        if (match_rad_factor(*f.rhs, var, a, b, r)) {
            r = -r; p0 = 1;
        }
    }
    // 3. Product: P(x) * (ax+b)^r
    else if (!scalar_scale && f.op == E::Op::Mul && f.lhs && f.rhs) {
        if (match_rad_factor(*f.rhs, var, a, b, r) && parse_poly(*f.lhs, var, p2, p1, p0)) {}
        else if (match_rad_factor(*f.lhs, var, a, b, r) && parse_poly(*f.rhs, var, p2, p1, p0)) {}
    }
    // 4. Quotient: P(x) / (ax+b)^m
    else if (!scalar_scale && f.op == E::Op::Div && f.lhs && f.rhs) {
        if (match_rad_factor(*f.rhs, var, a, b, r) && parse_poly(*f.lhs, var, p2, p1, p0)) {
            r = -r;
        }
    }

    if (a == Rational{0} || (p2 == Rational{0} && p1 == Rational{0} && p0 == Rational{0}))
        return TermOutcome{};

    // Check if P(x) is an exact power of (ax+b)
    if (p2 == a * a && p1 == Rational{2} * a * b && p0 == b * b) {
        // P(x) = (ax+b)^2 -> total exponent is r + 2
        r = r + Rational{2};
        p2 = 0; p1 = 0; p0 = 1;
    } else if (p2 == Rational{0} && p1 == a && p0 == b) {
        // P(x) = ax+b -> total exponent is r + 1
        r = r + Rational{1};
        p1 = 0; p0 = 1;
    }

    // Expand P((u-b)/a) = C2*u^2 + C1*u + C0
    Rational a2 = a * a;
    Rational C2 = p2 / a2;
    Rational C1 = p1 / a - (Rational{2} * b * p2) / a2;
    Rational C0 = p0 - (b * p1) / a + (b * b * p2) / a2;

    auto make_axb = [&]() {
        return add2(mul2(number_rat(a), var_node(var)), number_rat(b));
    };

    UExpr result = nullptr;
    auto add_term = [&](Rational C, Rational k) {
        if (C == Rational{0}) return;
        Rational s = k + r;
        Rational sp1 = s + Rational{1};
        if (sp1 == Rational{0}) {
            auto term = mul2(number_rat(C / a), apply1("log", apply1("abs", make_axb())));
            result = result ? add2(std::move(result), std::move(term)) : std::move(term);
        } else {
            Rational coeff = C / (a * sp1);
            UExpr pow_node;
            if (sp1 == Rational{1, 2}) pow_node = apply1("sqrt", make_axb());
            else if (sp1 == Rational{-1, 2}) pow_node = div2(number_int(1), apply1("sqrt", make_axb()));
            else pow_node = pow2(make_axb(), number_rat(sp1));

            auto term = mul2(number_rat(coeff), std::move(pow_node));
            result = result ? add2(std::move(result), std::move(term)) : std::move(term);
        }
    };

    add_term(C0, Rational{0});
    add_term(C1, Rational{1});
    add_term(C2, Rational{2});

    if (!result) return TermOutcome{};
    if (scalar_scale) result = mul2(std::move(scalar_scale), std::move(result));

    std::string cond = (a > Rational{0}) ? (std::string(var) + " > " + number_rat(-b / a)->print())
                                         : (std::string(var) + " < " + number_rat(-b / a)->print());
    return make_outcome(std::move(result), IntegrationCoverage::ConditionalRegion, {std::move(cond)});
}

} // namespace algebra::detail::integration
