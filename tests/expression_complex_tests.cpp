// Expression tests — Complex numbers, level A (CX): NumValue with two scalar
// parts (Re, Im), each Int/Rational/Real — the algebra's own complex, with
// NOTHING to do with std::complex. Plan: COMPLEX_NUMBERS_TEST_PLAN.md §2/§3/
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

    // CX-02: powers of the imaginary unit — exact (i^2=-1, i^3=-i, i^4=1,
    // i^10=-1), built from exact Int parts.
    {
        const NumValue i = cx(0, 1);
        const auto i2 = Expr::mul(num(i), num(i))->evaluate();
        const auto i3 = (Expr::pow(num(i), Expr::number_int(3)))->evaluate();
        const auto i4 = (Expr::pow(num(i), Expr::number_int(4)))->evaluate();
        const auto i10 = (Expr::pow(num(i), Expr::number_int(10)))->evaluate();
        bool ok = is_z(i2, -1, 0) && is_z(i3, 0, -1) && is_z(i4, 1, 0) &&
                  is_z(i10, -1, 0);
        // and == against the scalar equivalents (component-wise, kind-agnostic)
        ok = ok && i2 == NumValue{std::int64_t{-1}} && i4 == NumValue{std::int64_t{1}};
        test::check("CX-02 powers of i are exact", ok,
                    "i^2=-1, i^3=-i, i^4=1, i^10=-1");
    }

    // CX-03: N() produces complex from negative square roots (plan §7).
    {
        bool ok = is_z(N(*parse("sqrt(-1)")), 0, 1) &&
                  is_z(N(*parse("sqrt(-4)")), 0, 2) &&
                  is_z(N(*parse("sqrt(-9)")), 0, 3);
        test::check("CX-03 N(sqrt(-1))=i, N(sqrt(-4))=2i, N(sqrt(-9))=3i", ok,
                    "pure imaginary promotion");
    }

    // CX-04/CX-05: reciprocals (plan §10 edge cases): 1/i = -i and
    // 1/(1+i) = (1-i)/2.
    {
        const auto inv_i = N(*parse("1/sqrt(-1)"));
        const auto inv_1pi = N(*parse("1/(1+sqrt(-1))"));
        bool ok = is_z(inv_i, 0, -1) &&
                  inv_1pi.ok() && inv_1pi.is_complex() &&
                  inv_1pi.re_value() == NumValue{0.5} &&
                  inv_1pi.im_value() == NumValue{-0.5};
        test::check("CX-04/05 1/i = -i and 1/(1+i) = 0.5 - 0.5i", ok,
                    "reciprocal arithmetic");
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
                    to_string(sum) == "3/4 + 1/2i",
                    "to_string(sum) = \"" + to_string(sum) + "\"");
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
        bool ok = to_string(cx(3, 2)) == "3 + 2i" &&
                  to_string(cx(3, -2)) == "3 - 2i" &&
                  to_string(cx(2, 0)) == "2" &&
                  to_string(cx(0, 1)) == "i" &&
                  to_string(cx(0, -1)) == "-i" &&
                  to_string(cx(1, 2) / cx(1, 2)) == "1";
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
    // only. Remaining level-B refusals are honest poisons, never fabrications.
    // (sqrt of complex became a feature: principal root, see CB-04..06.)
    {
        const auto ev = parse("sqrt(-1)")->evaluate();
        const auto n = N(*parse("sin(sqrt(-1))"));     // transcendental of complex
        const auto fl = N(*parse("floor(sqrt(-4))"));  // floor of complex
        test::check("CX-13 evaluate unchanged; level-B refusals honest",
                    !ev.ok() && !n.ok() && !fl.ok(),
                    "poison, none fabricates");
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
    {
        const NumValue i = N(*parse("i"));
        const auto i2 = N(*parse("i^2"));
        const auto i10 = N(*parse("i^10"));
        bool ok = is_z(i, 0, 1) && is_z(i2, -1, 0) && is_z(i10, -1, 0);
        test::check("CB-01 i is the exact imaginary unit; i^2=-1, i^10=-1", ok,
                    "parse(i), i^2, i^10");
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

    // CB-07..10: structural simplification — i-powers fold inside an
    // unevaluated tree (no evaluate() involved).
    {
        auto simp = [](const char* src) {
            return simplify(parse(src))->print();
        };
        bool ok = simp("i^2") == "-1" &&
                  simp("i^3") == "-i" &&
                  simp("i^4") == "1" &&
                  simp("i^10") == "-1" &&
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

} // namespace expr_tests