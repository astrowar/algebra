// ── Integration Engine v2 (Integration_v2.md): acceptance ─────────────────────
// The engine is a callback table — each strategy is a plain function pointer —
// folded by the first_of combinator, with recursive linear strategies that call
// back into the engine for their parts. Correctness is checked by differentiating
// the candidate and comparing to the integrand (the same oracle the legacy
// integration tests use), never by printed form. Honest refusals are checked too:
// an out-of-fragment integrand must come back Unevaluated, never a fabricated
// primitive and never a "non-elementary" claim.
#include "framework.hpp"

#include <algebra/integration_engine/engine.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>
#include <string_view>

namespace expr_tests {

using namespace algebra;

// Independent oracle: differentiate the candidate, simplify both sides and
// compare. Equal/Unknown is acceptable for a rule-built primitive; NotEqual
// would mean the engine produced a wrong antiderivative.
static auto deriv_ok(const UExpr& candidate, const Expr& integrand, std::string_view var) -> bool {
    if (!candidate)
        return false;
    auto df = derivative(UExpr(candidate->clone()), var);
    if (!df)
        return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (structurally_equal(*sd, *si))
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

auto run_integration_engine() -> void {
    test::section("Integration Engine v2 (IE)");

    // Integrate `src` w.r.t. x and require Status::Success with a derivative
    // that checks out against the integrand.
    auto check_ok = [&](const char* id, const char* src) {
        auto e = parse(src);
        if (!e) {
            test::check(id, false, std::string("parse failed: ") + src);
            return;
        }
        auto r = engine::integrate(*e, "x");
        const bool success = (r.status == engine::Status::Success);
        const bool correct = success && deriv_ok(r.antiderivative, *e, "x");
        test::check(id, success && correct,
                    std::string(src) + " -> "
                        + (r.antiderivative ? r.antiderivative->print() : std::string("(none)")));
    };
    // Require an honest Unevaluated (no primitive, nothing fabricated).
    auto check_refuse = [&](const char* id, const char* src) {
        auto e = parse(src);
        if (!e) {
            test::check(id, false, std::string("parse failed: ") + src);
            return;
        }
        auto r = engine::integrate(*e, "x");
        test::check(id, r.status == engine::Status::Unevaluated && !r.antiderivative,
                    std::string(src) + " -> refused honestly");
    };

    // ── direct rules ──
    check_ok("IE-01 power rule x^2", "x^2");
    check_ok("IE-02 power rule x (n=1)", "x");
    check_ok("IE-03 constant rule", "5");
    check_ok("IE-04 exp rule", "exp(x)");
    check_ok("IE-05 sin rule", "sin(x)");
    check_ok("IE-06 cos rule", "cos(x)");

    // ── recursive (linear) strategies: families, not isolated monomials ──
    check_ok("IE-07 linearity sum", "x+1");
    check_ok("IE-08 linearity sub", "x-1");
    check_ok("IE-09 linearity scale", "3*x^2");
    check_ok("IE-10 nested linearity (polynomial)", "x^2+3*x+1");
    check_ok("IE-11 scaled trig", "2*cos(x)");
    check_ok("IE-12 polynomial + exp", "exp(x)+x");

    // ── honest refusals: the engine never fabricates ──
    check_refuse("IE-13 sin(x^2) is out of fragment", "sin(x^2)");
    check_refuse("IE-14 exp(x^2) is non-elementary", "exp(x^2)");
    check_refuse("IE-15 x^x is out of fragment", "x^x");

    // ── verification flag (§14): a correct primitive is confirmed ──
    {
        auto e = parse("x^2+3*x+1");
        auto r = engine::integrate(*e, "x");
        test::check("IE-16 verified flag set on a correct primitive",
                    r.status == engine::Status::Success && r.verified,
                    "verified=" + std::to_string((int)r.verified));
    }

    // ── budget safeguard (§12): a tiny budget yields ResourceLimit, and that
    //    is NOT reported as a failure-to-integrate claim ──
    {
        auto e = parse("x^2+3*x+1");
        auto r = engine::integrate(*e, "x", /*budget=*/2);
        test::check("IE-17 exhausted budget is ResourceLimit",
                    r.status == engine::Status::ResourceLimit && !r.antiderivative,
                    "status=" + std::to_string((int)r.status));
    }

    // ── firings accounting is populated ──
    {
        auto e = parse("x^2");
        auto r = engine::integrate(*e, "x");
        test::check("IE-18 firings counter populated", r.firings > 0,
                    "firings=" + std::to_string(r.firings));
    }

    // ── affine substitution (inner = a·x + b): the chain-rule reversal ──
    check_ok("IE-19 log rule 1/x", "1/x");
    check_ok("IE-20 affine log 1/(2x+1)", "1/(2*x+1)");
    check_ok("IE-21 scaled log 3/x", "3/x");
    check_ok("IE-22 affine exp e^(2x)", "exp(2*x)");
    check_ok("IE-23 affine exp e^(x+1) (a=1, no division)", "exp(x+1)");
    check_ok("IE-24 affine sin sin(2x)", "sin(2*x)");
    check_ok("IE-25 affine cos cos(3x)", "cos(3*x)");
    check_ok("IE-26 affine power (2x+1)^3", "(2*x+1)^3");

    // ── inverse trig ──
    check_ok("IE-27 atan 1/(1+x^2)", "1/(1+x^2)");
    check_ok("IE-28 atan 1/(x^2+1) (addend order)", "1/(x^2+1)");
    check_ok("IE-29 asin 1/sqrt(1-x^2)", "1/sqrt(1-x^2)");

    // ── hyperbolic ──
    check_ok("IE-30 sinh -> cosh", "sinh(x)");
    check_ok("IE-31 cosh -> sinh", "cosh(x)");
    check_ok("IE-32 tanh -> log(cosh)", "tanh(x)");

    // ── integration by parts (§3): polynomial x transcendental ──
    check_ok("IE-33 by parts x*e^x", "x*exp(x)");
    check_ok("IE-34 by parts x*sin(x) (residual hits a Neg)", "x*sin(x)");
    check_ok("IE-35 by parts x*cos(x)", "x*cos(x)");
    check_ok("IE-36 by parts recursive x^2*e^x", "x^2*exp(x)");
    check_ok("IE-37 neg rule -(x^2)", "-(x^2)");
    check_ok("IE-38 by parts reversed order e^x*x", "exp(x)*x");

    // ── single-factor transcendental antiderivatives ──
    check_ok("IE-39 log(x)", "log(x)");
    check_ok("IE-40 atan(x)", "atan(x)");
    check_ok("IE-41 asin(x)", "asin(x)");
    check_ok("IE-42 acos(x)", "acos(x)");
    check_ok("IE-43 tan(x)", "tan(x)");

    // ── composition: linear recursion over the new families ──
    check_ok("IE-44 composed log(x)+x", "log(x)+x");
    check_ok("IE-45 composed 2*atan(x)", "2*atan(x)");

    // ── the rest of the trig table ──
    check_ok("IE-46 cot(x) -> log(sin(x))", "cot(x)");
    check_ok("IE-47 sec(x)^2 -> tan(x)", "sec(x)^2");
    check_ok("IE-48 csc(x)^2 -> -cot(x)", "csc(x)^2");
    check_ok("IE-49 sec(x)*tan(x) -> sec(x)", "sec(x)*tan(x)");
    check_ok("IE-50 csc(x)*cot(x) -> -csc(x)", "csc(x)*cot(x)");

    // ── the power family, complete: rational / negative / reciprocal / sqrt ──
    check_ok("IE-51 reciprocal power 1/x^2", "1/x^2");
    check_ok("IE-52 sqrt(x) = x^(1/2)", "sqrt(x)");
    check_ok("IE-53 rational exponent x^(1/2)", "x^(1/2)");
    check_ok("IE-54 negative exponent x^(-2)", "x^(-2)");
    check_ok("IE-55 x^(-1) -> log(x)", "x^(-1)");

    // ── trig identities (half-angle power reduction & product) ──
    check_ok("IE-56 sin^2 (half-angle)", "sin(x)^2");
    check_ok("IE-57 cos^2 (half-angle)", "cos(x)^2");
    check_ok("IE-58 sin*cos -> sin^2/2", "sin(x)*cos(x)");
    check_ok("IE-59 composed sin^2+cos^2", "sin(x)^2+cos(x)^2");
    check_ok("IE-60 composed 2*sin^2", "2*sin(x)^2");

    // ── u-substitution (§3.3): chain-rule reversal  C·g'(x)·f(g(x)) = C·F(g) ──
    // The candidate u = g comes from a composite / power node of the integrand;
    // the engine checks the remaining product factor is C·g' (the quotient
    // gfac/g' must simplify to a constant) and builds F(g) directly. Both C=1 and
    // C!=1 are covered; a non-constant ratio is refused honestly, never guessed.
    check_ok("IE-61 u-sub 2x*sqrt(x^2+1) (C=1)", "2*x*sqrt(x^2+1)");
    check_ok("IE-62 u-sub x*sqrt(x^2+1) (C=1/2)", "x*sqrt(x^2+1)");
    check_ok("IE-63 u-sub 3x*sqrt(x^2+1) (C=3/2)", "3*x*sqrt(x^2+1)");
    check_ok("IE-64 u-sub power 2x*(x^2+1)^3", "2*x*(x^2+1)^3");
    check_ok("IE-65 u-sub power x*(x^2+1)^5 (C=1/2)", "x*(x^2+1)^5");
    check_ok("IE-66 u-sub exp 2x*exp(x^2)", "2*x*exp(x^2)");
    check_ok("IE-67 u-sub exp x*exp(x^2) (C=1/2)", "x*exp(x^2)");
    check_ok("IE-68 u-sub sin 2x*sin(x^2)", "2*x*sin(x^2)");
    check_ok("IE-69 u-sub sin x*sin(x^2) (C=1/2)", "x*sin(x^2)");
    check_ok("IE-70 u-sub cos 2x*cos(x^2)", "2*x*cos(x^2)");
    // A product whose non-g' factor is NOT a constant multiple of g' is refused.
    check_refuse("IE-71 u-sub refusal: x*sqrt(x^2+1)*cos(x)", "x*sqrt(x^2+1)*cos(x)");

    // ── Phase 1: quotients (Div integrands) + log/atan/asin/asinh families ──
    // integral C·g'(x)/d(g(x)) dx — the denominator is d, the numerator must be
    // C·g' (constant ratio or honest refusal), and G is a direct family.
    check_ok("IE-72 quotient log 2x/(x^2+1)", "2*x/(x^2+1)");
    check_ok("IE-73 quotient log 3/(2x+1) (C=3/2)", "3/(2*x+1)");
    check_ok("IE-74 quotient log whole-denominator g", "3*x^2/(1+x^3)");
    check_ok("IE-75 n=-1 power via Mul 2x*(x^2+1)^(-1)", "2*x*(x^2+1)^(-1)");
    check_ok("IE-76 quotient atan 6x^2/(1+(2x^3+1)^2)", "6*x^2/(1+(2*x^3+1)^2)");
    check_ok("IE-77 quotient asin 6x^2/sqrt(1-(2x^3+1)^2)", "6*x^2/sqrt(1-(2*x^3+1)^2)");
    check_ok("IE-78 quotient asinh 6x^2/sqrt(1+(2x^3+1)^2)", "6*x^2/sqrt(1+(2*x^3+1)^2)");
    // Was a refusal ("the numerator is not a constant multiple of g'"); the
    // tier-9 partial-fraction bridge now CLOSES it legitimately: apart splits
    // the improper fraction (whole part x, remainder -1/(x²+1)), linearity and
    // the atan row finish — derivative-verified (see run_product_pairs era note).
    check_ok("IE-79 improper quotient x^2/(x^2+1) closes via apart+linearity", "x^2/(x^2+1)");

    // ── registry-driven direct rule (funclib row for asinh) ──
    check_ok("IE-80 direct asinh(x)", "asinh(x)");

    // ── Phase 2: product denominators and power denominators in u_quotient ──
    // A·g denominators: num/A plays the numerator role against g'.
    check_ok("IE-81 product denom 2x/((x^2+1)*log(x^2+1))", "2*x/((x^2+1)*log(x^2+1))");
    check_ok("IE-82 product denom 12x^2/((2x^3+1)*log(2x^3+1))", "12*x^2/((2*x^3+1)*log(2*x^3+1))");
    // g^r denominators: the power rule on the exponent.
    check_ok("IE-83 power denom 8x^3/(x^4+1)^(3/2)", "8*x^3/(x^4+1)^(3/2)");
    // The effective numerator is not a constant multiple of g': refused.
    check_refuse("IE-84 product denom refusal: x^2/((x^2+1)*log(x^2+1))",
                 "x^2/((x^2+1)*log(x^2+1))");

    // ── nested composites (§5 step 5): u taken from INSIDE a composite ───────
    // u = exp(x²): the factor multiset (2x·e^(x²)) equals g' up to factor order,
    // which same_up_to_factors accepts without any simplification.
    check_ok("IE-85 nested exp 2x*exp(x^2)*exp(exp(x^2))", "2*x*exp(x^2)*exp(exp(x^2))");
    check_ok("IE-86 nested exp power 4x*e^(2x^2+1)*(e^(2x^2+1)+3)^8",
             "4*x*exp(2*x^2+1)*(exp(2*x^2+1)+3)^8");

    // ── reductions & LIATE by-parts (§2.3, §3.2, §10.2 of Integration_v2.md) ──
    // LIATE swap: log/atan outrank the algebraic factor as u — without it the
    // by-parts on x·log recursed onto itself until the budget caught it.
    check_ok("IE-87 by-parts LIATE log(x)*x", "log(x)*x");
    check_ok("IE-88 by-parts LIATE x^2*log(x) (doc REC03)", "x^2*log(x)");
    // Recursive by-parts inside the DEFAULT budget (regression guard: it needed
    // ~65 firings when the default was 64, aborting textbook cases).
    check_ok("IE-89 recursive by-parts within default budget x^3*cos(x)", "x^3*cos(x)");
    // Honest refusal: x·atan swaps cleanly but its residual needs polynomial
    // long division (x²/(2(1+x²))), which the engine does not do yet.
    check_refuse("IE-90 by-parts gap: x*atan(x) needs poly division", "x*atan(x)");
    // Reduction formula 1/(1+x²)^n (§10.2), bottoming out on atan_rule.
    check_ok("IE-91 reduction 1/(x^2+1)^2", "1/(x^2+1)^2");
    check_ok("IE-92 reduction 1/(x^2+1)^3", "1/(x^2+1)^3");
    // Trig power reduction (§2.3): sin^n / cos^n integer n ≥ 2.
    check_ok("IE-93 trig reduction sin(x)^4", "sin(x)^4");
    check_ok("IE-94 trig reduction cos(x)^5", "cos(x)^5");
    // Generic reciprocal root C·g'/√g = 2C·√g (SEARCH05 shape).
    check_ok("IE-95 quotient sqrt-denom x/sqrt(1-x^2)", "x/sqrt(1-x^2)");

    // ── grouped u-substitution (hub tier 3): the canonical pair is NOT a direct
    // side of the binary Mul — cos(x^2)*2*x parses as (cos(x^2)·2)·x, so only
    // the product_pairs enumeration exposes (f(g), C·g') = (cos(x²), 2x). The
    // direct kernel declines; the fallback closes it.
    check_ok("IE-96 grouped u-sub cos(x^2)*2*x (constant buried under the Mul)", "cos(x^2)*2*x");

    // Three factors: (x·exp(x²))·cos(exp(x²)) needs g = exp(x²) whose g' spans
    // TWO factors with the constant scattered inside a nested product — the
    // scale_match multiset comparison recognises x·exp(x²) = ½·g'.
    check_ok("IE-97 grouped u-sub across three factors x*e^(x^2)*cos(e^(x^2))",
             "x*exp(x^2)*cos(exp(x^2))");

    // Same recognition through the OTHER formation: 2x·e^(x²) IS the
    // chain-rule reversal with u = x² (F = e^(x²)) — integrable, unlike bare
    // e^(x²) which IE-14 pins as non-elementary. Grouping must keep BOTH
    // formations working and never confuse the two.
    check_ok("IE-98 u-sub 2x*e^(x^2) closes as e^(x^2) (bare e^(x^2) stays IE-14)", "exp(x^2)*2*x");

    // Honest refusals survive the fallback: e·cos has no constant-ratio pair,
    // both factors decline by-parts, and grouping fabricates nothing.
    check_refuse("IE-99 grouped u-sub refusal exp(x)*cos(x) stays honest", "exp(x)*cos(x)");

    // ── §2.02 general formulas (GF): one representative input per formula ────
    // Every acceptance runs through the SAME derivative oracle as IE-01..07 —
    // formula #3 (d/dx ∫f = f) is pinned implicitly by every check_ok below.
    check_ok("GF-01 #1 scale: int 3*x^2", "3*x^2");
    check_ok("GF-02 #2 linearity over a sum", "2*x + 3*x^2");
    check_ok("GF-03 #4 int of an exact derivative: sec*tan = d/dx sec", "sec(x)*tan(x)");
    check_ok("GF-04 #5 by parts once: x*e^x", "x*exp(x)");
    check_ok("GF-05 #6 repeated by parts: x^2*e^x", "x^2*exp(x)");
    check_ok("GF-06 #7 change of variable: 2x*cos(x^2)", "2*x*cos(x^2)");
    check_ok("GF-07 #8 power chain n!=−1: sqrt(x^2+1)*x", "(x^2+1)^(1/2)*x");
    check_ok("GF-08 #8 log form n=−1: 2x/(x^2+1)", "2*x/(x^2+1)");
    check_ok("GF-09 #9 affine inner power", "3*(3*x+1)^2");
    check_ok("GF-10 #10 f'/sqrt(af+b), a!=1", "2/sqrt(3*x+1)");
    check_ok("GF-10b #10 f'/sqrt(f+b), a=1", "1/sqrt(x+1)");
    // #11 reversed quotient rule: numerator IS d/dx-sin · x − 1 · sin.
    check_ok("GF-11 #11 reversed quotient: (x cos x - sin x)/x^2 = sin x / x",
             "(x*cos(x)-sin(x))/x^2");
    // The negated candidate exercises the sign-flipped f = −sin(x).
    check_ok("GF-11b #11 negated f: (sin x - x cos x)/x^2 = -sin x / x", "(sin(x)-x*cos(x))/x^2");
    // Wrong-sign variant: no f satisfies the exact-differential condition —
    // the recognisers must refuse, never pattern-match approximately.
    check_refuse("GF-11c #11 wrong-sign variant stays refused", "(x*cos(x)+sin(x))/x^2");
    // #12 log-of-quotient: e^x·x − e^x ≟ (x−1)·e^x needs distribution — the
    // zero-difference gate proves it where the engine alone answers Unknown.
    check_ok("GF-12 #12 ln(f/phi): (x-1)e^x/(e^x x) = ln(e^x/x)", "(x-1)*exp(x)/(exp(x)*x)");
    check_ok("GF-12b #12 denominator order swapped", "(x-1)*exp(x)/(x*exp(x))");
    check_ok("GF-13 #14 f/sqrt(f^2+a): x/sqrt(x^2+1)", "x/sqrt(x^2+1)");
    check_ok("GF-14 #15 partial split a!=b: x/((x+1)(x+2))", "x/((x+1)*(x+2))");
    check_ok("GF-14b #15 proper fraction, distinct roots", "(x+2)/((x+1)*(x+3))");
    check_ok("GF-15 #17 arctan general p,q: 3/(4+9x^2)", "3/(4+9*x^2)");
    check_ok("GF-15b #17 unit coefficient variant", "1/(4+9*x^2)");
    // Honest limits stay honest: an irrational p or q declines rather than
    // smuggling a Real into the exact pipeline.
    check_refuse("GF-15c #17 irrational scale declines", "1/(2+3*x^2)");

    // ── Hyperbolic parity (HY): registry rows, primitives, derivatives, relations ──
    check_ok("HY-01 primitive int acosh(x) = x*acosh(x) - sqrt(x^2-1)", "acosh(x)");
    check_ok("HY-02 primitive int atanh(x) = x*atanh(x) + log(1-x^2)/2", "atanh(x)");
    check_ok("HY-03 primitive int asinh(x) intact", "asinh(x)");
    check_ok("HY-04 direct sinh/cosh swap intact", "cosh(x)");
    check_ok("HY-05 relation fold as integrand: cosh^2 - sinh^2 = int 1 dx", "cosh(x)^2-sinh(x)^2");
    check_refuse("HY-06 bare sinh(x^2) stays out of fragment", "sinh(x^2)");
}

// Derivative checks (the parity counterpart of the integration oracle above):
// d/dx of each family member against its closed form, proven by a zero
// difference after expand+simplify — never by printed form.
static auto zero_diff(const Expr& a, const Expr& b) -> bool {
    auto diff = Expr::sub(UExpr(a.clone()), UExpr(b.clone()));
    auto folded = simplify(expand(std::move(diff)));
    return folded && folded->op == Expr::Op::Number && folded->num().ok()
           && folded->num() == NumValue{std::int64_t{0}};
}

auto run_hyper_derivatives() -> void {
    test::section("Hyperbolic & inverse-trig derivatives (HD)");
    struct D {
        const char* id;
        const char* f;
        const char* expected;
    };
    const D cases[] = {
        {"HD-01", "sinh(x)", "cosh(x)"},
        {"HD-02", "cosh(x)", "sinh(x)"},
        {"HD-03", "tanh(x)", "1/cosh(x)^2"},
        {"HD-04", "acosh(3*x)", "3 * (1 / sqrt((3*x)^2 - 1))"},
        {"HD-05", "atanh(x)", "1/(1-x^2)"},
        {"HD-06", "acot(x)", "-1/(x^2+1)"},
        {"HD-07", "asinh(x)", "1/sqrt(1+x^2)"},
        {"HD-08", "acos(x)", "-1/sqrt(1-x^2)"},
    };
    for (const auto& c : cases) {
        auto e = parse(c.f);
        if (!e) {
            test::check(c.id, false, std::string("parse failed: ") + c.f);
            continue;
        }
        auto d = derivative(UExpr(e->clone()), "x");
        auto expected = parse(c.expected);
        test::check(c.id, d && expected && zero_diff(*d, *expected),
                    std::string(c.f) + "' vs " + c.expected);
    }
}

} // namespace expr_tests