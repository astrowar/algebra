// Expression tests — Formula manipulation (FORMULA_MANIPULATION_TEST_MATRIX.csv).
// All 27 matrix cases: A01-A08 (Algebra), S01-S05 (Simplify), T01-T05 (Trig),
// P01-P05 (Polynomial), D01-D04 (Domain) — one check per CSV row.
#include "expression_framework.hpp"

#include <algebra/manipulation/formula.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/equality/equality.hpp>
#include <algebra/replace.hpp>

#include <cmath>
#include <iostream>
#include <map>
#include <string>

namespace expr_tests {

auto run_formula() -> void {
    using namespace algebra;

    // ═══════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Formula: Algebra (A01-A08) ==\n";
    // ═══════════════════════════════════════════════════════════════════════════

    // A01: (x+1)*(x+2) expand → x^2+3x+2
    {
        auto e = parse("(x+1)*(x+2)");
        auto r = expand(std::move(e));
        auto s = r->print();
        bool ok = (s == "x^2 + 3x + 2");
        test::check("A01 expand((x+1)*(x+2))", ok, s);
    }
    // A02: (x+y)^3 expand → x^3+3x^2y+3xy^2+y^3
    {
        auto e = parse("(x+y)^3");
        auto r = expand(std::move(e));
        auto s = r->print();
        bool ok = s.find("x^3") != std::string::npos
                && s.find("y^3") != std::string::npos
                && s.find("3") != std::string::npos;
        test::check("A02 expand((x+y)^3)", ok, s);
    }
    // A03: x^2-1 factor → (x-1)*(x+1) [equivalent]
    {
        auto e = parse("x^2 - 1");
        auto r = factor(std::move(e));
        bool ok = r.changed && r.method == "difference_of_squares";
        auto s = r.factored->print();
        bool has_x = s.find("x - 1") != std::string::npos
                  && s.find("x + 1") != std::string::npos;
        test::check("A03 factor(x^2-1)", ok && has_x, s);
    }
    // A04: 6*x^2+9*x factor_terms → 3*x*(2x+3) [equivalent]
    {
        auto e = parse("6*x^2 + 9*x");
        auto r = factor_terms(std::move(e), "x");
        auto s = r->print();
        // After simplify: 3 * x * (2x + 3)
        bool ok = s.find("3") != std::string::npos
                && s.find("x") != std::string::npos
                && s.find("2x + 3") != std::string::npos;
        test::check("A04 factor_terms(6x^2+9x)", ok, s);
    }
    // A04b: a primitive polynomial keeps no numeric factor. The coefficient GCD
    // used to restart from the next coefficient whenever the running GCD reached
    // 1, so gcd(3,5,7) came back as whichever coefficient the map order put last
    // and factor_terms pulled that number out of a polynomial with nothing
    // common: 3x² + 5x + 7 → 3 * (x² + 5/3 x + 7/3). A GCD is a lower bound over
    // all the coefficients, never a re-read.
    for (const char* prim : {"3*x^2 + 5*x + 7", "6*x^2 + 10*x + 15"}) {
        auto r = factor_terms(parse(prim), "x");
        auto s = r->print();
        const std::string label =
            std::string("A04b factor_terms leaves a primitive polynomial alone: ") + prim;
        test::check(label.c_str(), s.find('/') == std::string::npos, s);
    }
    // A03b: the recursive square-free engine reaches the cases the old
    // single-level difference-of-squares could not (ISSUES R32 / TODO §1b).
    // Each is gated by an exact re-expansion: the factored product must multiply
    // back to the input, so an over-claim is impossible.
    struct FactorCase { const char* in; const char* want; };
    for (const auto& fc : {
        FactorCase{"x^4 - 1", "(x - 1) * (x + 1) * (x^2 + 1)"},      // recursive DoS
        FactorCase{"x^2 + 2*x*y + y^2", "(x + y)^2"},               // perfect square
        FactorCase{"2*x^2 + 7*x + 3", "2 * (x + 1 / 2) * (x + 3)"}, // content + roots
        FactorCase{"(x+1)^3", "(x + 1)^3"},                         // folded cube
        FactorCase{"x^3 + 3*x^2 + 3*x + 1", "(x + 1)^3"},            // expanded cube
    }) {
        auto orig = parse(fc.in);
        auto r = factor(parse(fc.in));
        bool ok = r.changed;
        auto eq = check_equality(*r.factored, *orig, EqualityContext{}, EqualityOptions{});
        ok = ok && eq.status == EqualityStatus::Equal;
        test::check((std::string("A03b factor(") + fc.in + ")").c_str(), ok, fc.want);
    }
    // A03c: genuinely irreducible over the rationals stays untouched.
    for (const char* irr : {"x^2 + 1", "x^3 + x + 1", "x^2 - 2"}) {
        auto r = factor(parse(irr));
        test::check((std::string("A03c factor leaves ") + irr + " alone").c_str(),
                    !r.changed, irr);
    }
    // A05: 1/x+1/y together → (x+y)/(x*y) [equivalent-on-original-domain]
    {
        auto e = parse("1/x + 1/y");
        auto r = together(std::move(e));
        auto s = r->print();
        // Should be (x+y) / (x*y)
        bool ok = s.find("x + y") != std::string::npos
                && s.find("/") != std::string::npos
                && s.find("x * y") != std::string::npos;
        test::check("A05 together(1/x+1/y)", ok, s);
    }
    // A06: 1/(x*(x+1)) apart → 1/x - 1/(x+1) [equivalent-on-original-domain]
    {
        auto e = parse("1/(x*(x+1))");
        auto r = apart(std::move(e));
        auto s = r->print();
        // Should contain 1/x and 1/(x+1)
        bool ok = s.find("1 / x") != std::string::npos
                && s.find("x + 1") != std::string::npos;
        test::check("A06 apart(1/(x*(x+1)))", ok, s);
    }
    // A07: (x^2-1)/(x-1) cancel_checked → x+1; guard x!=1
    {
        auto e = parse("(x^2 - 1)/(x - 1)");
        auto r = cancel_checked(std::move(e));
        auto s = r.value->print();
        bool ok = r.changed && s.find("x + 1") != std::string::npos;
        bool has_guard = false;
        for (auto& g : r.guards) {
            auto gp = g.print();
            if (gp.find("x") != std::string::npos && gp.find("1") != std::string::npos)
                has_guard = true;
        }
        test::check("A07 cancel_checked((x^2-1)/(x-1))", ok && has_guard, s);
    }
    // A08: x^3+2x^2+3x+4 horner_form → ((x+2)*x+3)*x+4
    {
        auto e = parse("x^3 + 2*x^2 + 3*x + 4");
        auto r = horner_form(std::move(e), "x");
        auto s = r->print();
        // Should have nested structure with * x
        bool ok = s.find("* x") != std::string::npos
                && s.find("+ 4") != std::string::npos
                && s.find("+ 3") != std::string::npos;
        test::check("A08 horner_form(x^3+2x^2+3x+4)", ok, s);
    }

    // ═══════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Formula: Simplify (S01-S05) ==\n";
    // ═══════════════════════════════════════════════════════════════════════════

    // S01: x+x+2*x simplify → 4x
    {
        auto e = parse("x + x + 2*x");
        auto r = simplify(std::move(e));
        auto s = r->print();
        bool ok = (s == "4x");
        test::check("S01 simplify(x+x+2x)", ok, s);
    }
    // S02: sin(x)^2+cos(x)^2 simplify → 1
    {
        auto e = parse("sin(x)^2 + cos(x)^2");
        auto r = simplify(std::move(e));
        auto s = r->print();
        bool ok = (s == "1");
        test::check("S02 simplify(sin^2+cos^2)", ok, s);
    }
    // S03: abs(x) with x>0 refine → x
    {
        auto e = parse("abs(x)");
        auto r = refine(std::move(e), "x > 0");
        auto s = r.value->print();
        bool ok = (s == "x");
        test::check("S03 refine(abs(x), x>0)", ok, s);
    }
    // S04: sqrt(x^2) with x>=0 refine → x
    {
        auto e = parse("sqrt(x^2)");
        auto r = refine(std::move(e), "x >= 0");
        auto s = r.value->print();
        bool ok = (s == "x");
        test::check("S04 refine(sqrt(x^2), x>=0)", ok, s);
    }
    // S05: x/x simplify → 1 (guard x!=0)
    {
        auto e = parse("x/x");
        auto r = simplify(std::move(e));
        auto s = r->print();
        bool ok = (s == "1");
        test::check("S05 simplify(x/x)", ok, s);
    }

    // ═══════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Formula: Trig (T01-T05) ==\n";
    // ═══════════════════════════════════════════════════════════════════════════

    // T01: sin(x+y) trig_expand → sin(x)*cos(y)+cos(x)*sin(y)
    {
        auto e = parse("sin(x + y)");
        auto r = trig_expand(std::move(e));
        auto s = r->print();
        bool ok = s.find("sin(x)") != std::string::npos
                && s.find("cos(y)") != std::string::npos
                && s.find("cos(x)") != std::string::npos
                && s.find("sin(y)") != std::string::npos;
        test::check("T01 trig_expand(sin(x+y))", ok, s);
    }
    // T02: 2*sin(x)*cos(x) trig_reduce → sin(2x)
    {
        auto e = parse("2*sin(x)*cos(x)");
        auto r = trig_reduce(std::move(e));
        auto s = r->print();
        bool ok = s.find("sin(2x)") != std::string::npos;
        test::check("T02 trig_reduce(2sin(x)cos(x))", ok, s);
    }
    // T03: 2*tan(x)/(1+tan(x)^2) full_simplify → sin(2x); cos(x)!=0
    {
        auto e = parse("2*tan(x)/(1 + tan(x)^2)");
        auto r = full_simplify(std::move(e));
        auto s = r.value->print();
        bool ok = s.find("sin(2x)") != std::string::npos;
        bool has_guard = false;
        for (auto& g : r.domain_obligations) {
            auto gp = g.print();
            if (gp.find("cos(x)") != std::string::npos)
                has_guard = true;
        }
        test::check("T03 full_simplify(2tan/(1+tan^2))", ok && has_guard, s);
    }
    // T04: 2*tan(3x)/(1+tan(3x)^2) full_simplify → sin(6x); cos(3x)!=0
    {
        auto e = parse("2*tan(3*x)/(1 + tan(3*x)^2)");
        auto r = full_simplify(std::move(e));
        auto s = r.value->print();
        bool ok = s.find("sin(6x)") != std::string::npos
                || s.find("sin(6 * x)") != std::string::npos;
        test::check("T04 full_simplify(2tan(3x)/(1+tan(3x)^2))", ok, s);
    }
    // T05: 2*tan(x)/(1+tan(y)^2) full_simplify → NOT sin(2x)
    {
        auto e = parse("2*tan(x)/(1 + tan(y)^2)");
        auto r = full_simplify(std::move(e));
        auto s = r.value->print();
        bool not_sin2x = s.find("sin(2x)") == std::string::npos
                     && s.find("sin(2 * x)") == std::string::npos;
        test::check("T05 full_simplify(neg: different args)", not_sin2x, s);
    }

    // ═══════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Formula: Polynomial (P01-P05) ==\n";
    // ═══════════════════════════════════════════════════════════════════════════

    // P01: 3*x^2+2*x+1 coefficient(x,2) → 3
    {
        auto e = parse("3*x^2 + 2*x + 1");
        auto c = coefficient(*e, "x", 2);
        bool ok = c.has_value() && *c == NumValue{std::int64_t{3}};
        test::check("P01 coefficient(3x^2+2x+1, x, 2) = 3", ok);
    }
    // P02: 3*x^2+2*x+1 coefficient_list(x) → [1, 2, 3]
    {
        auto e = parse("3*x^2 + 2*x + 1");
        auto list = coefficient_list(*e, "x");
        bool ok = list.size() == 3
               && list[0] == NumValue{std::int64_t{1}}
               && list[1] == NumValue{std::int64_t{2}}
               && list[2] == NumValue{std::int64_t{3}};
        test::check("P02 coefficient_list(3x^2+2x+1, x) = [1,2,3]", ok);
    }
    // P03: x^2-1 and x^2-2x+1 polynomial_gcd → x-1
    {
        auto ea = parse("x^2 - 1");
        auto eb = parse("x^2 - 2*x + 1");
        auto g = polynomial_gcd(std::move(ea), std::move(eb), "x");
        auto s = g->print();
        // Presentation is deterministic: highest monomial first (ISSUES.md R31),
        // so the pin is the exact string, not a substring search.
        test::check("P03 polynomial_gcd(x^2-1, x^2-2x+1) = x-1", s == "x - 1", s);
    }
    // P04: (x^2+1) divided by (x+1) polynomial_remainder → 2
    {
        auto ea = parse("x^2 + 1");
        auto eb = parse("x + 1");
        auto r = polynomial_remainder(std::move(ea), std::move(eb), "x");
        auto s = r->print();
        bool ok = (s == "2");
        test::check("P04 polynomial_remainder(x^2+1, x+1) = 2", ok, s);
    }
    // P05: sin(x)+x is_polynomial → false
    {
        auto e = parse("sin(x) + x");
        bool ok = !is_polynomial(*e);
        test::check("P05 is_polynomial(sin(x)+x) = false", ok);
    }

    // ═══════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Formula: Domain (D01-D04) ==\n";
    // ═══════════════════════════════════════════════════════════════════════════

    // D01: x/x vs 1 check_equality SameDomain → NotEqual
    {
        auto a = parse("x/x");
        auto b = parse("1");
        auto r = check_equality(*a, *b, {}, {});
        bool ok = (r.status == EqualityStatus::NotEqual);
        test::check("D01 check_equality(x/x, 1, SameDomain) = NotEqual", ok,
                   std::string(to_string(r.status)));
    }
    // D02: x/x vs 1 check_equality CommonDomain → Equal
    {
        auto a = parse("x/x");
        auto b = parse("1");
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        auto r = check_equality(*a, *b, {}, cd);
        bool ok = (r.status == EqualityStatus::Equal);
        test::check("D02 check_equality(x/x, 1, CommonDomain) = Equal", ok,
                   std::string(to_string(r.status)));
    }
    // D03: log(x*y) vs log(x)+log(y) unrestricted → not unconditionally equal
    {
        auto a = parse("log(x*y)");
        auto b = parse("log(x) + log(y)");
        auto r = check_equality(*a, *b, {}, {});
        bool ok = (r.status != EqualityStatus::Equal);
        test::check("D03 check_equality(log(xy), log(x)+log(y)) != Equal", ok,
                   std::string(to_string(r.status)));
    }
    // D04: 0*(1/x) vs 0 check_equality SameDomain → NotEqual
    {
        auto a = parse("0*(1/x)");
        auto b = parse("0");
        auto r = check_equality(*a, *b, {}, {});
        bool ok = (r.status == EqualityStatus::NotEqual);
        test::check("D04 check_equality(0*(1/x), 0, SameDomain) = NotEqual", ok,
                   std::string(to_string(r.status)));
    }

    // ═══════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Polynomial layer: multivariate division (PV, R31) ==\n";
    // ═══════════════════════════════════════════════════════════════════════════
    // The coefficient map used to be ordered by std::less on the exponent map,
    // which is not a monomial order: it flips under multiplication
    // ({y:2} > {x:2} but {x:1,y:2} < {x:3}), and long division is defined by
    // "divide the leading term by the leading term". Each pair below divides
    // exactly, yet the old order stopped at a nonzero remainder and gcd answered
    // 1 — "no common factor" — for a factor both sides carry (ISSUES.md R31).
    {
        struct Case { const char* a; const char* b; const char* q; const char* r;
                      const char* g; };
        const Case cases[] = {
            {"x^2+2*x*y+y^2", "x+y",   "x + y",                   "0",  "x + y"},
            {"x^2-y^2",       "x-y",   "x + y",                   "0",  "x - y"},
            {"(x+y)^3",       "x+y",   "x^2 + 2 * (x * y) + y^2", "0",  "x + y"},
            {"x^4-1",         "x^2-1", "x^2 + 1",                 "0",  "x^2 - 1"},
            {"x^2*y+x*y^2",   "x*y",   "x + y",                   "0",  "x * y"},
            {"2*x^2+2*x*y",   "x+y",   "2x",                      "0",  "x + y"},
            {"x^2-y^2+x-y",   "x-y",   "x + y + 1",               "0",  "x - y"},
            {"x^2*y+x^2-y-1", "x^2-1", "y + 1",                   "0",  "x^2 - 1"},
            {"x^3+y^3",       "x+y",   "x^2 - x * y + y^2",       "0",  "x + y"},
            {"x+y",           "y+x",   "1",                       "0",  "x + y"},
            // Genuinely coprime: 1 stays the answer, and r != 0 is a real
            // remainder here, not the division giving up.
            {"x^3+x+1",       "x+1",   "x^2 - x + 2",             "-1", "1"},
            {"x^2+1",         "x+1",   "x - 1",                   "2",  "1"},
        };

        // Value by structural substitution (one variable at a time in the tree),
        // so the table is checked as an identity, not only as four strings.
        auto value_at = [](const UExpr& e, const std::map<std::string, int>& env)
            -> double {
            auto t = e->clone();
            for (const auto& [n, v] : env)
                t = replace(std::move(t), n, parse(std::to_string(v)));
            return t->evaluate().to_real();
        };
        const std::map<std::string, int> pts[] = {
            {{"x", 2}, {"y", 3}}, {{"x", -3}, {"y", 5}}, {{"x", 7}, {"y", -2}}};

        int compared = 0;
        for (const auto& c : cases) {
            auto q = polynomial_divide(parse(c.a), parse(c.b), "x");
            const std::string qs = q.first->print();
            const std::string rs = q.second->print();
            test::check((std::string("PV divide ") + c.a + " / " + c.b).c_str(),
                        qs == c.q && rs == c.r, qs + " | " + rs);
            auto g = polynomial_gcd(parse(c.a), parse(c.b), "x");
            test::check((std::string("PV gcd ") + c.a + ", " + c.b).c_str(),
                        g->print() == c.g, g->print());
            int point = 0;
            for (const auto& env : pts) {
                const double lhs = value_at(parse(c.a), env);
                const double rhs = value_at(q.first, env) * value_at(parse(c.b), env)
                                 + value_at(q.second, env);
                ++compared;
                test::check((std::string("PV a = q*b + r for ") + c.a + " / " + c.b
                             + " (point " + std::to_string(++point) + ")").c_str(),
                            std::abs(lhs - rhs) <= 1e-9 * (1.0 + std::abs(lhs)),
                            std::to_string(lhs) + " vs " + std::to_string(rhs));
            }
        }
        test::check("PV the identity actually compared the whole table",
                    compared == 12 * 3, std::to_string(compared));

        // A gcd that is not a common divisor would be worse than none.
        {
            auto g = polynomial_gcd(parse("x^2-y^2+x-y"), parse("x-y"), "x");
            auto da = polynomial_remainder(parse("x^2-y^2+x-y"), g->clone(), "x");
            auto db = polynomial_remainder(parse("x-y"), g->clone(), "x");
            test::check("PV the gcd divides both sides",
                        da->print() == "0" && db->print() == "0",
                        da->print() + " | " + db->print());
        }

        // cancel reads that gcd, so a multivariate fraction now cancels — and
        // names the factor it cancelled as a NonZero guard.
        struct CancelCase { const char* in; const char* out; const char* guard; };
        const CancelCase cs[] = {
            {"(x^2-y^2)/(x-y)",        "x + y",        "x - y"},
            {"(x^2+2*x*y+y^2)/(x+y)",  "x + y",        "x + y"},
            {"(x^4-1)/(x^2-1)",        "x^2 + 1",      "x^2 - 1"},
            {"(x^2*y+x*y^2)/(x*y)",    "x + y",        "x * y"},
            {"(x^2+1)/(x+1)",          "(x^2 + 1) / (x + 1)", ""},  // coprime: untouched
        };
        for (const auto& c : cs) {
            auto cr = cancel_checked(parse(c.in));
            test::check((std::string("PV cancel ") + c.in).c_str(),
                        cr.value->print() == c.out &&
                            cr.changed == (c.guard[0] != '\0'),
                        cr.value->print() + " changed=" + std::to_string(cr.changed));
            if (c.guard[0] == '\0') continue;
            bool guarded = false;
            for (const auto& gd : cr.guards)
                if (gd.kind == GuardKind::NonZero && gd.arg &&
                    gd.arg->print() == c.guard)
                    guarded = true;
            test::check((std::string("PV cancel ") + c.in + " guards the cancelled factor").c_str(),
                        guarded);
        }
    }

    std::cout << "\n  all formula manipulation tests complete\n";
}

}  // namespace expr_tests
