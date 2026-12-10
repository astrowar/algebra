// Expression tests — radical forms: denest_sqrt (sqrtdenest) +
// rationalize_denominator (radsimp). Values are checked numerically through
// N() so the pins survive printer/ordering changes; structure is pinned only
// where the contract itself is structural (empty stream, unchanged input).
#include "expression_framework.hpp"

#include <algebra/manipulation/radical_forms.hpp>

#include <cmath>
#include <iostream>
#include <optional>
#include <string>

namespace expr_tests {

namespace {

using algebra::NumValue;

auto as_double(const NumValue& v) -> std::optional<double> {
    if (v.bad) return std::nullopt;
    using K = NumValue::Kind;
    if (v.kind == K::Int) return static_cast<double>(v.i);
    if (v.kind == K::Rational) {
        auto r = v.to_rational();
        if (!r.ok()) return std::nullopt;
        return static_cast<double>(r.numerator()) / static_cast<double>(r.denominator());
    }
    if (v.kind == K::RealValue) return v.d;
    return std::nullopt; // complex leaves: out of scope for these identities
}

auto near(const algebra::UExpr& a, const algebra::UExpr& b, double tol = 1e-12) -> bool {
    if (!a || !b) return false;
    auto x = as_double(algebra::N(*a));
    auto y = as_double(algebra::N(*b));
    if (!x || !y) return false;
    return std::fabs(*x - *y) <= tol * (1.0 + std::fabs(*y));
}

} // namespace

auto run_radical_forms() -> void {
    using namespace algebra;
    std::cout << "\n== Radical forms (denest / rationalize) ==\n";

    // ── denest_sqrt ───────────────────────────────────────────────────────────

    // RF-01: sqrt(5 + 2*sqrt(6)) = sqrt(3) + sqrt(2)   (p+q=5, 4pq=24)
    {
        auto src = parse("sqrt(5 + 2*sqrt(6))");
        auto got = denest_sqrt_first(*src);
        bool ok = got && near(*got, parse("sqrt(3) + sqrt(2)"));
        test::check("RF-01 denest sqrt(5+2*sqrt(6)) = sqrt(3)+sqrt(2)", ok,
                    got ? (*got)->print() : std::string{"<none>"});
    }

    // RF-02: sqrt(7 - 4*sqrt(3)) = 2 - sqrt(3)  (perfect-square pieces fold)
    {
        auto src = parse("sqrt(7 - 4*sqrt(3))");
        auto got = denest_sqrt_first(*src);
        bool ok = got && near(*got, parse("2 - sqrt(3)"));
        test::check("RF-02 denest sqrt(7-4*sqrt(3)) = 2-sqrt(3)", ok,
                    got ? (*got)->print() : std::string{"<none>"});
    }

    // RF-03: negative discriminant declines honestly: a^2 - B = 1 - 2 < 0.
    {
        int count = 0;
        auto src = parse("sqrt(1 + sqrt(2))");
        for (auto&& c : denest_sqrt(*src)) {
            (void)c;
            ++count;
        }
        test::check("RF-03 denest sqrt(1+sqrt(2)) yields nothing", count == 0);
    }

    // RF-04: symbolic content is outside the exact-rational class: empty stream.
    {
        int count = 0;
        auto src = parse("sqrt(x + sqrt(2))");
        for (auto&& c : denest_sqrt(*src)) {
            (void)c;
            ++count;
        }
        test::check("RF-04 denest sqrt(x+sqrt(2)) yields nothing", count == 0);
    }

    // RF-05: no surd content, nothing to denest; non-sqrt inputs decline too.
    {
        int c1 = 0, c2 = 0;
        auto s1 = parse("sqrt(2)");
        for (auto&& v : denest_sqrt(*s1)) { (void)v; ++c1; }
        auto s2 = parse("5 + 2*sqrt(6)");
        for (auto&& v : denest_sqrt(*s2)) { (void)v; ++c2; }
        test::check("RF-05 denest declines bare sqrt and non-sqrt inputs", c1 == 0 && c2 == 0);
    }

    // RF-06: generator hands over owned candidates — take one by move.
    {
        auto src = parse("sqrt(5 + 2*sqrt(6))");
        auto gen = denest_sqrt(*src);
        bool first_taken = false;
        for (auto it = gen.begin(); it != gen.end(); ++it) {
            UExpr taken = std::move(*it);   // ownership moves out of the promise slot
            first_taken = static_cast<bool>(taken);
            break;
        }
        test::check("RF-06 generator candidate is movable", first_taken);
    }

    // ── rationalize_denominator ───────────────────────────────────────────────

    // RF-07: 1/(1+sqrt(2)) = sqrt(2) - 1; denominator lands rational.
    {
        auto src = parse("1/(1 + sqrt(2))");
        auto r = rationalize_denominator(*src);
        bool ok = r && r->op == Expr::Op::Div && r->rhs && r->rhs->op == Expr::Op::Number
                && near(r, parse("sqrt(2) - 1"));
        test::check("RF-07 rationalize 1/(1+sqrt(2))", ok, r ? r->print() : std::string{"<none>"});
    }

    // RF-08: pure surd denominator 3/(2*sqrt(5)) = 3*sqrt(5)/10.
    {
        auto src = parse("3/(2*sqrt(5))");
        auto r = rationalize_denominator(*src);
        bool ok = r && near(r, parse("3*sqrt(5)/10"));
        test::check("RF-08 rationalize 3/(2*sqrt(5))", ok, r ? r->print() : std::string{"<none>"});
    }

    // RF-09: symbolic numerator keeps its surd after rationalization; the
    // structural contract is what matters here (values are covered by RF-07/08).
    {
        auto src = parse("(3*x)/(1 + sqrt(2))");
        auto r = rationalize_denominator(*src);
        bool den_rational = r && r->op == Expr::Op::Div && r->rhs && r->rhs->op == Expr::Op::Number;
        bool keeps_x      = r && r->print().find('x') != std::string::npos;
        bool keeps_surd   = r && r->print().find("sqrt") != std::string::npos;
        test::check("RF-09 rationalize (3*x)/(1+sqrt(2)) keeps x and the surd",
                    den_rational && keeps_x && keeps_surd, r ? r->print() : std::string{"<none>"});
    }

    // RF-10: refusal path — no surd in the denominator, input returned unchanged + err.
    {
        std::string err;
        auto src = parse("1/(x + 1)");
        auto r = rationalize_denominator(*src, &err);
        bool ok = r && r->print() == parse("1/(x + 1)")->print() && !err.empty();
        test::check("RF-10 rationalize declines non-surd denominator with reason", ok, err);
    }

    // RF-11: non-perfect discriminant declines honestly: 9 - 2 = 7 has no
    // rational square root, so there is no denest in this class.
    {
        int count = 0;
        auto src = parse("sqrt(3 + sqrt(2))");
        for (auto&& c : denest_sqrt(*src)) {
            (void)c;
            ++count;
        }
        test::check("RF-11 denest sqrt(3+sqrt(2)) declines (disc 7 not a square)", count == 0);
    }
}

} // namespace expr_tests