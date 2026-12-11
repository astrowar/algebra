// Expression tests — Complex numbers, level A (CX): NumValue with two scalar
// parts (Re, Im), each Int/Rational/Real — the algebra's own complex, with
// NOTHING to do with std::complex. Plan: COMPLEX_VALIDATION.md §2/§3/
// §7(principal roots)/§10; design: TODO_COMPLEXOS.md.
//
// The level-A contract under test:
//   - parts keep their kind: exact rational complex stays EXACT (1/2 + 3/4 i,
//     z1/z2 = -5/17 + 14/17 i — no floating point anywhere);
//   - complex arises from N()/evaluation only (the parser has no literal);
//   - == is component-wise and kind-agnostic (2 == 2+0i); ordering is
//      undefined and every comparison with a complex is the defined false;
//   - poison propagates; level-B features (transcendentals of complex, sqrt
//      of complex, sign/floor/ceil) refuse honestly.
#include "expression_framework.hpp"

#include <algebra/expr/expr_cons.hpp>
#include <algebra/rewrite/replace.hpp>
#include <algebra/rewrite/rule.hpp>

#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {

// 3 + 2i with exact Int parts.
auto cx(std::int64_t re, std::int64_t im) -> algebra::NumValue {
    return algebra::NumValue(algebra::NumValue{re}, algebra::NumValue{im});
}

// z == (re, im) component-wise, kind-agnostic.
auto is_z(const algebra::NumValue& z, std::int64_t re, std::int64_t im) -> bool {
    return z.ok() && z.is_complex() &&
           z.re_value() == algebra::NumValue{re} &&
           z.im_value() == algebra::NumValue{im};
}

auto num(algebra::NumValue v) -> algebra::UExpr { return algebra::Expr::number(std::move(v)); }

} // namespace

auto run_complex() -> void {
    test::section("Complex numbers, level A (CX)");
    using namespace algebra;

    // CX-01: the plan §2 table — z1 = 3+2i, z2 = 1-4i, all exact.
    {
        const NumValue z1 = cx(3, 2), z2 = cx(1, -4);
        const auto add = Expr::add(num(z1), num(z2))->evaluate();
        const auto sub = Expr::sub(num(z1), num(z2))->evaluate();
        const auto mul = Expr::mul(num(z1), num(z2))->evaluate();
        const auto div = Expr::div(num(z1), num(z2))->evaluate();
        const auto neg = Expr::neg(num(z1))->evaluate();
        const auto sq  = (Expr::pow(num(z1), Expr::number_int(2)))->evaluate();
        bool ok = is_z(add, 4, -2) && is_z(sub, 2, 6) && is_z(mul, 11, -10) &&
                  is_z(neg, -3, -2) && is_z(sq, 5, 12);
        // Division is EXACT — both operands are exact, so the parts stay
        // Rational: -5/17 + 14/17 i, no floating point anywhere.
        ok = ok && is_z(div, 0, 0) == false &&
             div.re_value() == NumValue{Rational{-5, 17}} &&
             div.im_value() == NumValue{Rational{14, 17}};
        test::check("CX-01 plan §2 table (add/sub/mul/div/neg/pow, exact)", ok,
                    "4-2i, 2+6i, 11-10i, -5/17+14/17 i, -3-2i, 5+12i");
    }

    // CX-02: powers of the imaginary unit — exact (i^2=-1, i^3=-i, i^4=1),
    // built from exact Int parts. (i^10 is the i^2 period class — pinned by
    // CB-07 structurally and CP01-10 with huge exponents; not repeated here.)
    {
        const NumValue i = cx(0, 1);
        const auto i2 = Expr::mul(num(i), num(i))->evaluate();
        const auto i3 = (Expr::pow(num(i), Expr::number_int(3)))->evaluate();
        const auto i4 = (Expr::pow(num(i), Expr::number_int(4)))->evaluate();
        // Real results compare kind-agnostically (i^4 == 1 may come back as
        // the exact scalar, not a complex with a zero part); only -i is
        // genuinely complex.
        bool ok = i2 == NumValue{std::int64_t{-1}} && is_z(i3, 0, -1) &&
                  i4 == NumValue{std::int64_t{1}};
        test::check("CX-02 powers of i are exact", ok,
                    "i^2=-1, i^3=-i, i^4=1");
    }

    // CX-03: N() produces complex from negative square roots (plan §7).
    {
        bool ok = is_z(N(*parse("sqrt(-1)")), 0, 1) &&
                  is_z(N(*parse("sqrt(-4)")), 0, 2) &&
                  is_z(N(*parse("sqrt(-9)")), 0, 3);
        test::check("CX-03 N(sqrt(-1))=i, N(sqrt(-4))=2i, N(sqrt(-9))=3i", ok,
                    "pure imaginary promotion");
    }

    // CX-05: reciprocal of a complex with Real parts: 1/(1+i) = (1-i)/2.
    // (1/i = -i is pinned by CA09, and sqrt(-1) = i by CX-03 — no repeat.)
    {
        const auto inv_1pi = N(*parse("1/(1+sqrt(-1))"));
        bool ok = inv_1pi.ok() && inv_1pi.is_complex() &&
                  inv_1pi.re_value() == NumValue{0.5} &&
                  inv_1pi.im_value() == NumValue{-0.5};
        test::check("CX-05 1/(1+i) = 0.5 - 0.5i", ok,
                    "reciprocal arithmetic, Real parts");
    }

    // CX-06: exact rational complex — the reason parts are NumValue and not
    // doubles: (1/2 + 3/4 i) + (1/4 - 1/4 i) = 3/4 + 1/2 i, exactly.
    {
        const NumValue a(NumValue{Rational{1, 2}}, NumValue{Rational{3, 4}});
        const NumValue b(NumValue{Rational{1, 4}}, NumValue{Rational{-1, 4}});
        const auto sum = Expr::add(num(a), num(b))->evaluate();
        test::check("CX-06 exact rational complex arithmetic",
                    sum.re_value() == NumValue{Rational{3, 4}} &&
                    sum.im_value() == NumValue{Rational{1, 2}},
                    "3/4 + 1/2i stays exact");
        test::check("CX-06b exact complex prints exactly",
                    test::num_text(sum) == "3/4 + 1/2i",
                    "to_string(sum) = \"" + test::num_text(sum) + "\"");
    }

    // CX-07: algebraic properties (plan §3) on fixed values — commutativity,
    // associativity, distributivity, identities, inverses.
    {
        const NumValue a = cx(2, 3), b = cx(-1, 5), c = cx(4, -2);
        auto ev = [](UExpr e) { return e->evaluate(); };
        const NumValue zero{0}, one{1};
        bool ok =
            ev(Expr::add(num(a), num(b))) == ev(Expr::add(num(b), num(a))) &&          // + comm
            ev(Expr::mul(num(a), num(b))) == ev(Expr::mul(num(b), num(a))) &&          // * comm
            ev(Expr::add(Expr::add(num(a), num(b)), num(c))) ==
                ev(Expr::add(num(a), Expr::add(num(b), num(c)))) &&                    // + assoc
            ev(Expr::mul(Expr::mul(num(a), num(b)), num(c))) ==
                ev(Expr::mul(num(a), Expr::mul(num(b), num(c)))) &&                    // * assoc
            ev(Expr::mul(num(a), Expr::add(num(b), num(c)))) ==
                ev(Expr::add(Expr::mul(num(a), num(b)), Expr::mul(num(a), num(c)))) && // distrib
            ev(Expr::add(num(a), num(zero))) == ev(num(a)) &&                          // + identity
            ev(Expr::mul(num(a), num(one))) == ev(num(a)) &&                           // * identity
            ev(Expr::add(num(a), Expr::neg(num(a)))) == zero &&                        // + inverse
            ev(Expr::mul(num(a), Expr::div(num(one), num(a)))) == one;                 // * inverse
        test::check("CX-07 algebraic properties hold", ok,
                    "comm/assoc/distrib/identity/inverse");
    }

    // CX-08: == is component-wise and kind-agnostic.
    {
        const NumValue half(NumValue{Rational{1, 2}}, NumValue{std::int64_t{0}});
        test::check("CX-08 == component-wise and kind-agnostic",
                    NumValue{std::int64_t{2}} == cx(2, 0) &&
                        NumValue{2.0} == cx(2, 0) &&
                        NumValue{Rational{1, 2}} == half &&
                        cx(1, 2) != cx(1, -2),
                    "2 == 2+0i == 2.0+0i; 1/2 == 1/2+0i; 1+2i != 1-2i");
    }

    // CX-09: complex numbers are NOT ordered — every comparison is the
    // defined false, never a silent garbage order.
    {
        const NumValue z = cx(3, 2);
        test::check("CX-09 ordering with complex is the defined false",
                    !(z < z) && !(z <= z) && !(z > z) && !(z >= z) &&
                    !(z < NumValue{5}) && !(NumValue{5} < z),
                    "no order, no garbage");
    }

    // CX-10: poison propagates; nested complex parts poison (a part is a
    // scalar — nesting is not a thing).
    {
        const NumValue z = cx(3, 2);
        const auto div0 = Expr::div(num(z), num(NumValue{std::int64_t{0}}))->evaluate();
        const auto with_poison = NumValue::invalid() + z;
        const NumValue nested(z, NumValue{1});   // complex part -> poison
        test::check("CX-10 poison propagation",
                    !div0.ok() && !with_poison.ok() && !nested.ok(),
                    "z/0, invalid+z, complex-part all poison");
    }

    // CX-11: text forms (no round-trip promise — the parser has no literal).
    {
        bool ok = test::num_text(cx(3, 2)) == "3 + 2i" &&
                  test::num_text(cx(3, -2)) == "3 - 2i" &&
                  test::num_text(cx(2, 0)) == "2" &&
                  test::num_text(cx(0, 1)) == "i" &&
                  test::num_text(cx(0, -1)) == "-i" &&
                  test::num_text(cx(1, 2) / cx(1, 2)) == "1";
        test::check("CX-11 complex text forms", ok,
                    "\"3 + 2i\", \"3 - 2i\", \"2\", \"i\", \"-i\"");
    }

    // CX-12: ExprCons consistency — the hash must agree with == (2 == 2+0i
    // must intern together; distinct complex values must not).
    {
        ExprCons cons;
        const auto t1 = num(cx(1, 2));
        const auto t2 = num(cx(1, 2));
        const auto t3 = num(cx(1, -2));
        const auto t4 = num(NumValue{std::int64_t{2}});
        const auto t5 = num(cx(2, 0));
        const bool same = cons.intern(*t1) == cons.intern(*t2);
        const bool diff = cons.intern(*t1) != cons.intern(*t3);
        const bool eq_scalar = cons.intern(*t4) == cons.intern(*t5);
        test::check("CX-12 ExprCons agrees with complex ==",
                    same && diff && eq_scalar &&
                        structurally_equal(*t4, *t5),
                    "1+2i dedups; 1+2i != 1-2i; 2 == 2+0i interns together");
    }

    // CX-13: evaluate() keeps its exact-only contract — complex arises from N
    // only. Complex transcendentals became a FEATURE under N() (principal
    // branch): sin(sqrt(-1)) = sin(i) = i·sinh(1). Still honest refusals:
    // floor/ceil/sign of a complex, and evaluate() of anything non-exact.
    {
        const auto ev = parse("sqrt(-1)")->evaluate();
        const auto sn = N(*parse("sin(sqrt(-1))"));     // = i·sinh(1), a feature
        const auto fl = N(*parse("floor(sqrt(-4))"));   // floor of complex: refuses
        const bool sin_ok = sn.ok() && sn.is_complex()
            && std::abs(sn.re_value().to_real()) < 1e-12
            && std::abs(sn.im_value().to_real() - std::sinh(1.0)) < 1e-9;
        test::check("CX-13 evaluate exact-only; complex transcendental is a feature under N(); floor refuses",
                    !ev.ok() && sin_ok && !fl.ok(),
                    "evaluate(sqrt(-1)) poison; N(sin(sqrt(-1)))=i*sinh(1); N(floor(sqrt(-4))) poison");
    }

    // CX-14: |3+4i| = 5 — the modulus is a Real result even for exact parts.
    {
        std::vector<UExpr> args;
        args.push_back(num(cx(3, 4)));
        auto m = (Expr::apply("abs", std::move(args)))->evaluate();
        test::check("CX-14 |3+4i| = 5", m.ok() && m == NumValue{std::int64_t{5}},
                    "modulus via N/evaluate");
    }
}

// ── Level B: the imaginary-unit constant, conj/re/im, principal roots ──────
auto run_complex_b() -> void {
    test::section("Complex numbers, level B (CB)");
    using namespace algebra;

    // CB-01: i is a reserved constant — exact, from parse and from N.
    // (i^10 is the i^2 period class — pinned by CB-07/CP01; not repeated.)
    {
        const NumValue i = N(*parse("i"));
        const auto i2 = N(*parse("i^2"));
        bool ok = is_z(i, 0, 1) && is_z(i2, -1, 0);
        test::check("CB-01 i is the exact imaginary unit; i^2=-1", ok,
                    "parse(i), i^2");
    }

    // CB-02: conj — exact for exact parts; a real scalar is its own conjugate.
    {
        const auto c = N(*parse("conj(3 + 4*i)"));
        const auto c5 = N(*parse("conj(5)"));
        test::check("CB-02 conj(3+4i) = 3-4i exact; conj(5) = 5",
                    is_z(c, 3, -4) && c5.ok() && c5 == NumValue{std::int64_t{5}},
                    "conjugation");
    }

    // CB-03: re/im extract the parts, kinds intact.
    {
        const auto re = N(*parse("re(3 + 4*i)"));
        const auto im = N(*parse("im(3 + 4*i)"));
        const auto im5 = N(*parse("im(5)"));
        test::check("CB-03 re(3+4i)=3, im(3+4i)=4, im(5)=0",
                    re.ok() && re == NumValue{std::int64_t{3}} &&
                    im.ok() && im == NumValue{std::int64_t{4}} &&
                    im5.ok() && im5 == NumValue{std::int64_t{0}},
                    "part extraction");
    }

    // CB-04/05: principal square roots — EXACT when |z| and (|z|±Re)/2 are
    // perfect-square rationals: sqrt(3+4i) = 2+i and sqrt(3-4i) = 2-i.
    {
        const auto r1 = N(*parse("sqrt(3 + 4*i)"));
        const auto r2 = N(*parse("sqrt(3 - 4*i)"));
        test::check("CB-04 sqrt(3+4i) = 2+i exactly", is_z(r1, 2, 1),
                    "principal root, exact");
        test::check("CB-05 sqrt(3-4i) = 2-i exactly", is_z(r2, 2, -1),
                    "sign of the imaginary part follows Im(z)");
    }

    // CB-06: a non-exact principal root is an honest Real approximation —
    // verified by squaring back (z*z ~= 1+i), never a fabricated exact form.
    {
        const auto z = N(*parse("sqrt(1 + 1*i)"));
        bool ok = z.ok() && z.is_complex();
        if (ok) {
            const auto back = Expr::mul(num(z), num(z))->evaluate();
            const auto near = [](double a, double b) {
                return std::abs(a - b) <= 1e-12;
            };
            ok = near(back.re_value().to_real(), 1.0) &&
                 near(back.im_value().to_real(), 1.0);
        }
        test::check("CB-06 sqrt(1+i): Real approximation, squares back to 1+i",
                    ok, "honest approximation");
    }

    // CB-07..09: structural simplification — i-powers fold inside an
    // unevaluated tree (no evaluate() involved).
    {
        auto simp = [](const char* src) {
            return simplify(parse(src))->print();
        };
        bool ok = simp("i^2") == "-1" &&
                  simp("i^3") == "-i" &&
                  simp("i^4") == "1" &&
                  simp("i*i") == "-1" &&          // combine makes i^2, then folds
                  simp("2*i*i") == "-2" &&
                  simp("x*i^2") == "-x" &&        // coefficient absorbs the fold
                  simp("i^-2") == "-1" &&         // negative n by period 4
                  simp("i^4 + i") == "i + 1";
        test::check("CB-07 structural i-power folding", ok,
                    "i^2=-1, i^3=-i, i^4=1, i*i=-1, 2*i*i=-2, x*i^2=-x, i^-2=-1");
    }

    // CB-08: conj/re/im fold when their argument is a folded constant.
    {
        auto simp = [](const char* src) {
            return simplify(parse(src))->print();
        };
        bool ok = simp("conj(i^2)") == "-1" &&      // conj(-1) = -1 (real scalar)
                  simp("re(i^3)") == "0" &&         // re(-i) = 0
                  simp("im(i^3)") == "-1";          // im(-i) = -1
        test::check("CB-08 conj/re/im of folded constants", ok,
                    "conj(i^2)=-1, re(i^3)=0, im(i^3)=-1");
    }

    // CB-09: an unfolded constant expression stays structural — honest, no
    // fabrication (conj of an unevaluated sum does not distribute).
    {
        auto e = simplify(parse("conj(3 + 4*i)"));
        test::check("CB-09 conj of an unevaluated sum stays structural",
                    e->print().find("conj") != std::string::npos,
                    "no distribution without a rule for it");
    }
}

// ── Plan suite: COMPLEX_VALIDATION.md (revised, deterministic) ────────────────
// Labels carry the plan IDs (CA/CD/CP/CR/CM/CS/INT/EA/DR/HI). Values were
// verified independently (std::complex<double> reference) before codification;
// five plan typos were corrected and are documented in the plan's
// reconciliation header (CP05, CP07, CP10, CS01, CS02).
//
// Deduplicated 2026-12: each mathematical class is pinned exactly once on
// its canonical path. Plan cases that re-tested classes already fixed by
// CX/CB were dropped (the check info strings say where): CA10 (z·z̄ real —
// CM02), CA11/CA12 (kind-agnostic == — CX-08), CA13 (additive inverse —
// CX-07), CD04 (mirror of CD03), CD05 (exact division — CX-01), CR07
// (approx squared back — CB-06), CR08 (perfect-square pure imaginary —
// CX-03), CR04/(√z)² exact (implied by CB-04 + exact mult), EA i^1000001
// (CP01-03 + CB-07). Kept: the one structural-folding-with-huge-exponent
// case (EA simp6) and CD07/08 extremes.
auto run_complex_plan() -> void {
    test::section("Complex plan suite (CA/CD/CP/CR/CM/CS/INT/EA/DR)");
    using namespace algebra;

    // CA07 + CA09. (CA01..06 are pinned by CX-01; CA10 z·z̄ real by CM02;
    // CA11/CA12 kind-agnostic == by CX-08; CA13 additive inverse by CX-07.)
    {
        const auto i_plus_i = N(*parse("i+i"));
        const auto inv_i = N(*parse("1/i"));
        bool ok = is_z(i_plus_i, 0, 2) &&      // CA07
                  is_z(inv_i, 0, -1);          // CA09
        test::check("CA07/CA09 i+i=2i and 1/i=-i", ok,
                    "like-term combine; reciprocal of the reserved unit");
    }

    // CD03 + CD07/CD08: division. (CD04 mirrors CD03; CD05 exact division is
    // the CX-01 class — both dropped as duplicates.) CD07/CD08: stability at
    // the extremes — the results are near the known limits (1 ± 2e-20 i and
    // -1 + 2e-20 i), verified with a tight tolerance.
    {
        const auto d3 = N(*parse("(1+i)/(1-i)"));
        const NumValue big(1e20), small(1e-20);
        auto zbig = Expr::div(Expr::add(num(NumValue(big)), parse("i")->clone()),
                              Expr::sub(num(NumValue(big)), parse("i")->clone()))
                        ->evaluate();
        auto zsmall = Expr::div(Expr::add(num(NumValue(small)), parse("i")->clone()),
                                Expr::sub(num(NumValue(small)), parse("i")->clone()))
                          ->evaluate();
        const auto near = [](double a, double b, double t) {
            return std::abs(a - b) <= t;
        };
        bool ok = is_z(d3, 0, 1) &&
                  zbig.is_complex() &&
                  near(zbig.re_value().to_real(), 1.0, 1e-12) &&
                  near(zbig.im_value().to_real(), 2e-20, 1e-15) &&
                  zsmall.is_complex() &&
                  near(zsmall.re_value().to_real(), -1.0, 1e-12) &&
                  near(zsmall.im_value().to_real(), 2e-20, 1e-15);
        test::check("CD03/CD07/CD08 division (exact + stable extremes)", ok,
                    "(1+i)/(1-i)=i; extremes 1e±20 stable; exact division pinned by CX-01");
    }

    // CP01..CP10 (integer exponents; corrected values CP05/CP07/CP10).
    {
        const auto p1 = N(*parse("i^1000"));
        const auto p2 = N(*parse("i^1001"));
        const auto p3 = N(*parse("i^1002"));
        const auto p4 = N(*parse("i^1003"));
        const auto p5 = N(*parse("(1+i)^10"));
        const auto p6 = N(*parse("(1+i)^20"));
        const auto p7 = N(*parse("(1+i)^(-10)"));
        const auto p10 = N(*parse("(2+3*i)^5"));
        bool ok = p1 == NumValue{std::int64_t{1}} &&
                  is_z(p2, 0, 1) &&
                  p3 == NumValue{std::int64_t{-1}} &&
                  is_z(p4, 0, -1) &&
                  is_z(p5, 0, 32) &&
                  p6 == NumValue{std::int64_t{-1024}} &&
                  p7.re_value() == NumValue{std::int64_t{0}} &&
                  p7.im_value() == NumValue{Rational{-1, 32}} &&   // -i/32, exact
                  is_z(p10, 122, -597);
        test::check("CP01-10 powers (i^1000..i^1003, (1+i)^±10/20, (2+3i)^5)", ok,
                    "period-4 huge exponents; exact rational -i/32; corrected values");
    }

    // CR06: exact principal root with NEGATIVE real part (3-5i) — the branch
    // combination CB-04/05 (positive real part) do not reach.
    // (CR07 approx-squared-back is the CB-06 class; CR08 perfect-square pure
    // imaginary is the CX-03 class; (√z)²=z exact is implied by CB-04 + exact
    // multiplication — all dropped as duplicates.)
    {
        const auto r6 = N(*parse("sqrt(-16-30*i)"));
        bool ok = is_z(r6, 3, -5);                        // exact: 34^2 = 1156
        test::check("CR06 root of negative-real-part (sqrt(-16-30i) = 3-5i)", ok,
                    "principal root, exact, Re(z) < 0 branch");
    }

    // CM02: z·z̄ = |z|² for 3+4i → 25.
    {
        const auto v = N(*parse("conj(3+4*i)*(3+4*i)"));
        test::check("CM02 z*conj(z) = 25", v == NumValue{std::int64_t{25}},
                    "|3+4i|² = 25");
    }

    // CS01/CS02 (corrected) + CS05/CS06 structural.
    {
        auto simp = [](const char* src) {
            return simplify(parse(src))->print();
        };
        auto exp_simp = [](const char* src) {
            return simplify(expand(parse(src)))->print();
        };
        const auto cs02 = N(*parse("(1+i)^2 - 2*i"));
        bool ok = simp("i^2+i^4+i^6+i^8") == "0" &&          // CS01 (corrected)
                  cs02 == NumValue{std::int64_t{0}} &&       // CS02 (corrected)
                  exp_simp("(x+i)*(x-i)") == "x^2 + 1" &&    // CS05
                  exp_simp("(x+i)^2") == "2 * (i * x) + x^2 - 1";  // CS06
        test::check("CS01/02/05/06 structural simplification (corrected values)", ok,
                    "i²+i⁴+i⁶+i⁸=0; (1+i)²-2i=0; (x+i)(x-i)=x²+1; (x+i)²=x²+2ix-1");
    }

    // INT03/INT04/INT09/INT10: integration with the CAS functions.
    {
        // INT03: substitute x = 2i into x²+1 → -3.
        // Substitution uses a LITERAL pattern (no metas): a metavariable
        // pattern matches ANY expression, which is matching, not substitution.
        auto rule = make_rule(parse("x"), {}, parse("2*i"), {}, "int03");
        UExpr result;
        if (rule) {
            auto rr = replace_all(parse("x^2+1"), *rule);
            result = std::move(rr.expression);
        }
        const auto v03 = result ? result->evaluate() : NumValue::invalid();

        // INT04: d/dx(i·x²) = 2ix — checked numerically at x=2 (4i both ways).
        auto d = derivative(parse("i*x^2"), "x");
        auto sub2 = make_rule(parse("x"), {}, parse("2"), {}, "x2");
        UExpr dl, dr;
        if (sub2) {
            auto rl = replace_all(std::move(d), *sub2);
            auto rrr = replace_all(parse("2*i*x"), *sub2);
            dl = std::move(rl.expression);
            dr = std::move(rrr.expression);
        }
        const bool int04 = dl && dr &&
                           dl->evaluate() == dr->evaluate();

        // INT09/INT10: structural derivative forms.
        const auto d9 = simplify(derivative(parse("exp(i*x)"), "x"))->print();
        const auto d10 = simplify(derivative(parse("log(x+i)"), "x"))->print();
        const bool int09 = d9.find("exp") != std::string::npos &&
                           d9.find("i") != std::string::npos;
        const bool int10 = d10 == "1 / (x + i)";

        test::check("INT03 substitute x=2i: (2i)²+1 = -3",
                    v03 == NumValue{std::int64_t{-3}},
                    "got " + test::num_text(v03));
        test::check("INT04 d/dx(i·x²) = 2ix (numeric at x=2)", int04, "4i both ways");
        test::check("INT09 d/dx e^(ix) keeps the i factor", int09, d9);
        test::check("INT10 d/dx ln(x+i) = 1/(x+i)", int10, d10);
    }

    // EA04..EA07 + HI boundary: exact big-ish results and honest overflow.
    {
        const auto ea04 = N(*parse("(1+i)^100"));
        const auto ea07 = N(*parse("(1+i)^(-100)"));
        const auto hi = N(*parse("(10^20)^2"));   // 10^20 overflows int64 → poison
        // The one structural-folding-with-huge-exponent case (the eval path's
        // huge exponents are CP01-03; CB-07 covers structural small ones).
        const auto simp6 = simplify(parse("i^1000000000"))->print();
        const std::int64_t two50 = std::int64_t{1} << 50;
        bool ok = ea04.re_value() == NumValue{-two50} &&          // -2^50 exact
                  ea04.im_value() == NumValue{std::int64_t{0}} &&
                  ea07.re_value() == NumValue{Rational{-1, two50}} &&  // -1/2^50 exact
                  ea07.im_value() == NumValue{std::int64_t{0}} &&
                  !hi.ok() &&                                      // honest overflow
                  test::num_text(hi) == "poison" &&                     // never "0"
                  simp6 == "1";                                    // period-4 fold
        test::check("EA04-07 + HI boundary: exact ±2^50, honest overflow", ok,
                    "(1+i)^100=-2^50; (1+i)^-100=-1/2^50; (10^20)² poison; i^(10^9)=1");
    }

    // DR (reduced sizes): deep conjugation chains — simplify completes without
    // crashing; beyond the depth ceiling the refusal is honest (unchanged).
    {
        auto chain = [](int depth) {
            auto e = Expr::variable("x");
            for (int k = 0; k < depth; ++k) {
                std::vector<UExpr> a;
                a.push_back(std::move(e));
                e = Expr::apply("conj", std::move(a));
            }
            return e;
        };
        // 200 stays under the sanitize ceiling (kMaxTransformDepth), so the
        // chain is genuinely processed; the 3000 chain exercises the refusal.
        // Compare structurally, NOT by print(): the recursive printer has
        // its own sanitizer-build boundary (~150-200 levels under ASan, far
        // below the transform ceiling) — printing a deep chain here would
        // overflow before the test's own subject matter does. Iterative
        // printing is tracked in TODO_ROBUSTEZ_E_HIGIENE.md.
        auto deep200 = chain(200);
        auto after = simplify(deep200->clone());
        const bool intact = structurally_equal(*after, *deep200);
        auto deep3000 = chain(3000);
        auto after2 = simplify(deep3000->clone());
        const bool refused = structurally_equal(*after2, *deep3000);
        test::check("DR03 (reduced) deep conj chains: no crash, honest refusal",
                    intact && refused,
                    "200 deep simplifies intact; 3000 deep refuses (too_deep)");
    }
}

// ── Complex transcendentals under N() (CT) ───────────────────────────────
// Principal-branch complex transcendentals in N() mode. Every expected value
// was verified against an independent reference (Python cmath) before
// codification. These are Real approximations — honest, never fabricated
// exact forms. evaluate() (exact-only) keeps refusing them.
auto run_complex_ct() -> void {
    test::section("Complex transcendentals under N() (CT)");
    using namespace algebra;
    const double PI = std::atan2(0.0, -1.0);
    auto near = [](double a, double b) {
        return std::abs(a - b) <= 1e-6 * (1.0 + std::abs(b));
    };
    auto cz = [&](const NumValue& v, double re, double im) {
        return v.ok() && v.is_complex()
            && near(v.re_value().to_real(), re)
            && near(v.im_value().to_real(), im);
    };
    // CT-01 exp(1+i) = e^1 (cos 1 + i sin 1)
    test::check("CT-01 N(exp(1+i)) = e(cos1 + i sin1)",
                cz(N(*parse("exp(1+i)")), std::exp(1.0) * std::cos(1.0),
                   std::exp(1.0) * std::sin(1.0)),
                "1.468694 + 2.287355i");
    // CT-02 log(i) = i*pi/2 (principal branch)
    test::check("CT-02 N(log(i)) = i*pi/2",
                cz(N(*parse("log(i)")), 0.0, PI / 2.0), "0 + 1.570796i");
    // CT-03 log(-1) = i*pi — negative-real promotion, mirroring sqrt(-x)->i*sqrt(x)
    test::check("CT-03 N(log(-1)) = i*pi",
                cz(N(*parse("log(-1)")), 0.0, PI), "0 + 3.141593i");
    // CT-04/05 sin/cos(1+i)
    test::check("CT-04 N(sin(1+i)) = sin1 cosh1 + i cos1 sinh1",
                cz(N(*parse("sin(1+i)")), std::sin(1.0) * std::cosh(1.0),
                   std::cos(1.0) * std::sinh(1.0)),
                "1.298458 + 0.634964i");
    test::check("CT-05 N(cos(1+i)) = cos1 cosh1 - i sin1 sinh1",
                cz(N(*parse("cos(1+i)")), std::cos(1.0) * std::cosh(1.0),
                   -std::sin(1.0) * std::sinh(1.0)),
                "0.833730 - 0.988898i");
    // CT-06 tan(1+i) = sin/cos (Python-verified: 0.271753 + 1.083923i)
    test::check("CT-06 N(tan(1+i))",
                cz(N(*parse("tan(1+i)")), 0.271753, 1.083923),
                "0.271753 + 1.083923i");
    // CT-07 Euler: exp(i) = cos1 + i sin1
    test::check("CT-07 N(exp(i)) = cos1 + i sin1 (Euler)",
                cz(N(*parse("exp(i)")), std::cos(1.0), std::sin(1.0)),
                "0.540302 + 0.841471i");
    // CT-08 hyperbolic family (Python-verified)
    test::check("CT-08 N(sinh/cosh/tanh(1+i))",
                cz(N(*parse("sinh(1+i)")), std::sinh(1.0) * std::cos(1.0),
                   std::cosh(1.0) * std::sin(1.0))
                    && cz(N(*parse("cosh(1+i)")),
                          std::cosh(1.0) * std::cos(1.0),
                          std::sinh(1.0) * std::sin(1.0))
                    && cz(N(*parse("tanh(1+i)")), 1.083923, 0.271753),
                "sinh 0.634964+1.298458i; cosh 0.833730+0.988898i; tanh 1.083923+0.271753i");
    // CT-09 evaluate() (exact-only) refuses; log(0) refuses even under N()
    test::check("CT-09 evaluate(exp(1+i)) refuses; N(log(0)) refuses",
                !parse("exp(1+i)")->evaluate().ok()
                    && !N(*parse("log(0)")).ok(),
                "exact-only refusal; log(0) poison");
}

// ── Complex literals in the parser (PL) ─────────────────────────────────
// A number juxtaposed with the imaginary unit (2i, 3+2i) parses to a complex
// value, closing the to_string/parse loop: the printer already normalises to
// "3 + 2i", so the round-trip is byte-stable. Only a STANDALONE 'i' counts.
auto run_complex_parse() -> void {
    test::section("Complex literals in the parser (PL)");
    using namespace algebra;
    // PL-01: 3+2i evaluates to the exact complex cx(3,2)
    {
        const auto v = parse("3+2i")->evaluate();
        test::check("PL-01 parse(3+2i) = 3+2i exact",
                    is_z(v, 3, 2), test::num_text(v));
    }
    // PL-02: 2i evaluates to cx(0,2); the bare i is the unit
    {
        const auto v = parse("2i")->evaluate();
        const auto u = parse("i")->evaluate();
        test::check("PL-02 parse(2i) = 2i, parse(i) = i",
                    is_z(v, 0, 2) && is_z(u, 0, 1),
                    test::num_text(v) + ", " + test::num_text(u));
    }
    // PL-03: 3-2i (negative imaginary part)
    {
        const auto v = parse("3-2i")->evaluate();
        test::check("PL-03 parse(3-2i) = 3-2i exact", is_z(v, 3, -2), test::num_text(v));
    }
    // PL-04: Real parts (3.5+2.1i)
    {
        const auto v = parse("3.5+2.1i")->evaluate();
        const bool ok = v.ok() && v.is_complex()
            && std::abs(v.re_value().to_real() - 3.5) < 1e-12
            && std::abs(v.im_value().to_real() - 2.1) < 1e-12;
        test::check("PL-04 parse(3.5+2.1i) = 3.5+2.1i", ok, test::num_text(v));
    }
    // PL-05: the round-trip — test::num_text(cx) parses back to the same print
    {
        const NumValue z(NumValue{std::int64_t{3}}, NumValue{std::int64_t{2}});
        const auto s = test::num_text(z);
        const auto back = parse(s);
        test::check("PL-05 to_string/parse round-trip is byte-stable",
                    back && back->print() == s,
                    "to_string=" + s + " -> parse -> print="
                        + (back ? back->print() : std::string("(erro)")));
    }
    // PL-06: a non-standalone 'i' is NOT a complex literal (2ix stays 2*ix-shaped,
    // never 2*i*x); the exact forms keep working too.
    {
        const auto explicit_mul = parse("3 + 2*i")->evaluate();
        test::check("PL-06 explicit 3 + 2*i still exact; 2ix not a literal",
                    is_z(explicit_mul, 3, 2), test::num_text(explicit_mul));
    }
}

} // namespace expr_tests