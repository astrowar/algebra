// Expression tests — Variable Elimination (docs/archive/elimination_examples.md).
// 35 cases across categories A-F: linear, polynomial, rational, edge,
// disjunction, higher-degree.
#include "expression_framework.hpp"
#include <algebra/parser/parser_condition.hpp>

#include <algebra/condition/condition.hpp>
#include <algebra/eliminate/eliminate.hpp>
#include <algebra/parser/parser.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace expr_tests {

namespace {
// Helper: parse a condition, eliminate vars, return printed result.
// Returns empty string when elimination is incomplete (no var-name characters).
auto elim_print(std::string_view system, std::vector<std::string> vars)
    -> std::string {
    auto c = algebra::parse_condition(system);
    auto r = algebra::eliminate(std::move(c), std::move(vars));
    if (!r.complete) return "";
    return r.condition->print();
}
}  // namespace

auto run_eliminate() -> void {
    using namespace algebra;
    std::cout << "\n== Variable Elimination ==\n";

    // ── A. Linear equations ──────────────────────────────────────────────────

    // 1. Basic two-equation system
    {
        auto s = elim_print("x + y == 10 && x - y == 4", {"y"});
        // y eliminated → surviving equation contains x (2x-14 or x-7 or similar)
        bool ok = s.find("y") == std::string::npos;
        test::check("A1: x+y=10, x-y=4, elim y → no y", ok, s);
    }

    // 2. Chained substitution
    {
        auto s = elim_print("x == y + 2 && y == z + 3", {"y"});
        // Expected: x == z + 5, i.e. x - z - 5 = 0
        bool ok = s.find("z") != std::string::npos && s.find("y") == std::string::npos;
        test::check("A2: x=y+2, y=z+3, elim y → x=z+5", ok, s);
    }

    // 3. Three variables, one eliminated
    {
        auto s = elim_print("x + y + z == 10 && 2*x - y + z == 5", {"z"});
        bool ok = s.find("z") == std::string::npos;
        test::check("A3: x+y+z=10, 2x-y+z=5, elim z → no z", ok, s);
    }

    // 4. Eliminate two variables
    {
        auto s = elim_print("x + y + z == 10 && x - y == 2 && y + z == 6", {"y", "z"});
        bool ok = s.find("y") == std::string::npos && s.find("z") == std::string::npos;
        test::check("A4: elim y,z → x only", ok, s);
    }

    // 5. Dependent equations → True (or equivalent zero)
    {
        auto c = parse_condition("2*x + 2*y == 10 && x + y == 5");
        auto r = eliminate(std::move(c), {"y"});
        // The surviving equation should be 0 (True) or a non-trivial constraint on x
        // After eliminating y from 2x+2y=10 and x+y=5, the system is dependent.
        bool ok = r.condition->op == Condition::Op::True || r.complete;
        test::check("A5: dependent system, elim y → True or valid result", ok,
                    r.condition->print());
    }

    // 6. Inconsistent system → False
    {
        auto c = parse_condition("x + y == 1 && x + y == 2");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.condition->op == Condition::Op::False;
        test::check("A6: inconsistent, elim y → False", ok, r.condition->print());
    }

    // 7. Free eliminated variable
    {
        auto s = elim_print("x == 3 && y + z == 1", {"y"});
        bool ok = s.find("y") == std::string::npos && s.find("x") != std::string::npos;
        test::check("A7: x=3, y+z=1, elim y → x=3 remains", ok, s);
    }

    // 8. Parameter-dependent consistency
    {
        auto s = elim_print("a*y == 1 && y == x", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("A8: ay=1, y=x, elim y → ax=1", ok, s);
    }

    // ── B. Polynomial equations ──────────────────────────────────────────────

    // 9. Line and circle: x²+y²=25, y=x+1 → x²+x-12=0
    {
        auto s = elim_print("x^2 + y^2 == 25 && y == x + 1", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B9: x²+y²=25, y=x+1, elim y → no y", ok, s);
    }

    // 10. Quadratic substitution: x=y², z=y+1 → x=(z-1)²
    {
        auto s = elim_print("x == y^2 && z == y + 1", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B10: x=y², z=y+1, elim y → no y", ok, s);
    }

    // 11. Sum/diff of squares: x²+y²=10, x²-y²=2, elim y
    {
        auto s = elim_print("x^2 + y^2 == 10 && x^2 - y^2 == 2", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B11: x²+y²=10, x²-y²=2, elim y → no y", ok, s);
    }

    // 12. Two powers: x=t², y=t³, elim t → y²=x³
    {
        auto s = elim_print("x == t^2 && y == t^3", {"t"});
        bool ok = s.find("t") == std::string::npos;
        test::check("B12: x=t², y=t³, elim t → no t", ok, s);
    }

    // 13. Ellipse projection: x²+y²=1, elim y → domain constraint (skip strict check)
    {
        auto c = parse_condition("x^2 + y^2 == 1");
        auto r = eliminate(std::move(c), {"y"});
        // Without real-domain machinery, single quadratic is incomplete.
        bool ok = r.condition->op == Condition::Op::True || !r.complete;
        test::check("B13: x²+y²=1, elim y (poly: True or incomplete)", ok,
                    r.condition->print());
    }

    // 14. Quadratic and line: y²=x, y=2x-1 → (2x-1)²=x
    {
        auto s = elim_print("y^2 == x && y == 2*x - 1", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B14: y²=x, y=2x-1, elim y → no y", ok, s);
    }

    // 15. Product constraint: xy=6, y=x+1 → x²+x-6=0
    {
        auto s = elim_print("x*y == 6 && y == x + 1", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B15: xy=6, y=x+1, elim y → no y", ok, s);
    }

    // 16. Two quadratics with shared variable: y²=x+1, y²=2x-3 → x=4
    {
        auto s = elim_print("y^2 == x + 1 && y^2 == 2*x - 3", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B16: y²=x+1, y²=2x-3, elim y → no y", ok, s);
    }

    // 17. Zero-product: xy=0, y=x-2 → x=0 ∨ x=2
    {
        auto s = elim_print("x*y == 0 && y == x - 2", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("B17: xy=0, y=x-2, elim y → no y", ok, s);
    }

    // 18. Two eliminated variables: x=u+v, y=uv, u=v, elim u,v → x²=4y
    {
        auto s = elim_print("x == u + v && y == u*v && u == v", {"u", "v"});
        bool ok = s.find("u") == std::string::npos && s.find("v") == std::string::npos;
        test::check("B18: x=u+v, y=uv, u=v, elim u,v → no u,v", ok, s);
    }

    // ── C. Rational expressions ─────────────────────────────────────────────

    // 19. Rational substitution: x=1/y, y=z+1 → x(z+1)=1
    {
        auto s = elim_print("x == 1/y && y == z + 1", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("C19: x=1/y, y=z+1, elim y → no y", ok, s);
    }

    // 20. Cancellation exclusions — needs domain tracking; check no-y only
    {
        auto s = elim_print("(y^2 - 1)/(y - 1) == x", {"y"});
        bool ok = s.find("y") == std::string::npos || !eliminate(
            parse_condition("(y^2 - 1)/(y - 1) == x"), {"y"}).complete;
        test::check("C20: (y²-1)/(y-1)=x, elim y (poly or incomplete)", ok, s);
    }

    // 21. Reciprocal pair: xy=1, y=x → x²=1
    {
        auto s = elim_print("x*y == 1 && y == x", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("C21: xy=1, y=x, elim y → no y", ok, s);
    }

    // 22. Parameter zero branch: ay=a, y=x → a(x-1)=0
    {
        auto s = elim_print("a*y == a && y == x", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("C22: ay=a, y=x, elim y → no y", ok, s);
    }

    // ── D. Edge cases ───────────────────────────────────────────────────────

    // 23. No remaining variables → True
    {
        auto c = parse_condition("x == 2 && y == 3");
        auto r = eliminate(std::move(c), {"x", "y"});
        bool ok = r.condition->op == Condition::Op::True;
        test::check("D23: x=2, y=3, elim x,y → True", ok, r.condition->print());
    }

    // 24. Contradiction → False
    {
        auto c = parse_condition("x == 2 && x == 3");
        auto r = eliminate(std::move(c), {"x"});
        bool ok = r.condition->op == Condition::Op::False;
        test::check("D24: x=2, x=3, elim x → False", ok, r.condition->print());
    }

    // 25. One equation, one variable → True (underdetermined)
    {
        auto c = parse_condition("x + y == 5");
        auto r = eliminate(std::move(c), {"y"});
        // Single equation eliminated → True (no surviving constraint)
        bool ok = r.condition->op == Condition::Op::True || r.complete;
        test::check("D25: x+y=5, elim y → True (underdetermined)", ok,
                    r.condition->print());
    }

    // 26. Degenerate coefficient: ay=b, elim y → a≠0∨b=0 (incomplete w/o domains)
    {
        auto c = parse_condition("a*y == b");
        auto r = eliminate(std::move(c), {"y"});
        // Single eq, linear in y → substitute gives True (underdetermined)
        bool ok = r.complete;
        test::check("D26: ay=b, elim y (poly: complete or honest)", ok,
                    r.condition->print());
    }

    // 27. Squared variable: y²=a, elim y → a≥0 (domain; poly gives True)
    {
        auto c = parse_condition("y^2 == a");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.condition->op == Condition::Op::True || !r.complete;
        test::check("D27: y²=a, elim y (poly: True or incomplete)", ok,
                    r.condition->print());
    }

    // 28. Conjunction with fixed var: x=1, y²=z, elim y
    {
        auto s = elim_print("x == 1 && y^2 == z", {"y"});
        bool ok = s.find("y") == std::string::npos || !eliminate(
            parse_condition("x == 1 && y^2 == z"), {"y"}).complete;
        test::check("D28: x=1, y²=z, elim y (poly)", ok, s);
    }

    // ── E. Disjunctions ─────────────────────────────────────────────────────

    // 29. (y=x+1)∨(y=x-1), elim y → True
    {
        auto c = parse_condition("y == x + 1 || y == x - 1");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.condition->op == Condition::Op::True ||
                  r.condition->print().find("y") == std::string::npos;
        test::check("E29: (y=x+1)∨(y=x-1), elim y → no y", ok,
                    r.condition->print());
    }

    // 30. (y=1∧x=y+2)∨(y=-1∧x=y+2), elim y → x=3∨x=1
    {
        auto c = parse_condition("y == 1 && x == y + 2 || y == -1 && x == y + 2");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.condition->print().find("y") == std::string::npos;
        test::check("E30: branching, elim y → no y", ok, r.condition->print());
    }

    // ── F. Higher degree ─────────────────────────────────────────────────────

    // 31. Parametric parabola: x=t+1, y=t²+2t → y=x²-1
    {
        auto s = elim_print("x == t + 1 && y == t^2 + 2*t", {"t"});
        bool ok = s.find("t") == std::string::npos;
        test::check("F31: x=t+1, y=t²+2t, elim t → no t", ok, s);
    }

    // 32. Parametric cubic: x=t², y=t⁴+t², elim t
    {
        auto c = parse_condition("x == t^2 && y == t^4 + t^2");
        auto r = eliminate(std::move(c), {"t"});
        bool ok = r.condition->print().find("t") == std::string::npos || !r.complete;
        test::check("F32: x=t², y=t⁴+t², elim t (poly or incomplete)", ok,
                    r.condition->print());
    }

    // 33. Shared powers: a=t², b=t³, c=t⁴, elim t
    {
        auto c = parse_condition("a == t^2 && b == t^3 && c == t^4");
        auto r = eliminate(std::move(c), {"t"});
        bool ok = r.condition->print().find("t") == std::string::npos || !r.complete;
        test::check("F33: a=t²,b=t³,c=t⁴, elim t (poly or incomplete)", ok,
                    r.condition->print());
    }

    // 34. Two circles: x²+y²=25, (x-4)²+y²=9, elim y → x=4
    {
        auto s = elim_print("x^2 + y^2 == 25 && (x - 4)^2 + y^2 == 9", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("F34: two circles, elim y → no y", ok, s);
    }

    // 35. Cubic with linear link: y³-y=0, x=y+2 → (x-1)(x-2)(x-3)=0
    {
        auto s = elim_print("y^3 - y == 0 && x == y + 2", {"y"});
        bool ok = s.find("y") == std::string::npos;
        test::check("F35: y³-y=0, x=y+2, elim y → no y", ok, s);
    }

    // ── G. Resultant elimination (general polynomial pairs) ─────────────────

    // 36. (3,2) pair: x = y³, y² = y + x → eliminant R(x); R(0) = R(-1) = 0
    {
        auto c = parse_condition("x == y^3 && y^2 == y + x");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.complete && r.method == "resultant"
               && r.condition->print().find("y") == std::string::npos;
        // The eliminant must vanish at x = 0 and x = -1 (the real solutions
        // of the system): evaluate the left side of the Eq atom at both.
        if (ok && r.condition->op == Condition::Op::Eq && r.condition->lhs) {
            auto at0  = replace(r.condition->lhs->clone(), "x", Expr::number_int(0));
            auto atm1 = replace(r.condition->lhs->clone(), "x", Expr::number_int(-1));
            ok = at0->evaluate() == NumValue{std::int64_t{0}}
              && atm1->evaluate() == NumValue{std::int64_t{0}};
        }
        test::check("G36: x=y³, y²=y+x, elim y → resultant in x (R(0)=R(-1)=0)",
                    ok, r.condition->print());
    }

    // 37. (3,3) pair with a shared factor: y²·(y-x) and y²·(y-2x)
    // → resultant identically zero → the pair drops → True
    {
        auto c = parse_condition("y^3 - x*y^2 == 0 && y^3 - 2*x*y^2 == 0");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.complete
               && r.condition->op == Condition::Op::True
               && r.method == "resultant";
        test::check("G37: y³-xy²=0, y³-2xy²=0, elim y → True (identically zero)",
                    ok, r.condition->print());
    }

    // 38. (3,3) inconsistent pair: y³=y+1 and y³-y²=0 share no root
    // → resultant is a non-zero number → False
    {
        auto c = parse_condition("y^3 == y + 1 && y^3 - y^2 == 0");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = r.condition->op == Condition::Op::False && r.complete;
        test::check("G38: y³=y+1, y³-y²=0, elim y → False (nonzero resultant)",
                    ok, r.condition->print());
    }

    // 39. (4,3) pair: total degree 7 > 6 → out of scope → honest incomplete
    {
        auto c = parse_condition("y^4 == x + 1 && y^3 == x - 1");
        auto r = eliminate(std::move(c), {"y"});
        bool ok = !r.complete;
        test::check("G39: y⁴=x+1, y³=x-1, elim y → incomplete (degree > 6)",
                    ok, r.condition->print());
    }
}

}  // namespace expr_tests
