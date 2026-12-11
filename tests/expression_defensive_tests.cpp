// Expression tests — defensive gates.
//
// Each block below guards a *class* of defect the audit actually found
// (ISSUES.md 2026-10-22 R4–R15), so that new code cannot repeat it unnoticed:
//
//   DEF-01  every public entry point refuses an over-deep tree instead of running
//           the stack out (the recursive passes are still recursive);
//   DEF-02  no public transform throws on degenerate input — a refusal is a value
//           or a report, never an exception escaping the library;
//   DEF-03  rational-form extraction is structurally honest (the default
//           `num = 1` that produced `together(0) -> 1` and `-e -> 1 - e`);
//   DEF-04  print/parse is a round trip ((-2)^2 printed as -2^2 re-parses to -4;
//           `x + -(b + c)` printed as `x - b + c` re-parses with flipped signs, R28);
//   DEF-05  allocation churn for LeakSanitizer in the sanitizer preset;
//   DEF-06  the depth ceiling itself has no off-by-one drift;
//   DEF-07  the polynomial ceilings are named, and a tight one refuses;
//   DEF-08  exponent arithmetic never wraps: an exponent that does not fit its
//           index is refused, not narrowed;
//   DEF-09  a degree that indexes an allocation is read at int64 width and
//           refused past the ceiling (solve segfaulted on x^2147483648).
//
// The companion compile-time gates (a TU of every public header, plus one TU per
// documented header) live in CMakeLists.txt; together they are what a new commit
// has to pass.
#include "expression_framework.hpp"

#include <algebra/algebra.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/manipulation/coefficient.hpp>
#include <algebra/polynomial/polynomial.hpp>

#include <iterator>
#include <limits>
#include <map>
#include <type_traits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {

using algebra::UExpr;

// A left-nested chain of additions, built iteratively (the parser caps nesting).
auto add_chain(int n) -> UExpr {
    UExpr acc = algebra::parse("x");
    for (int i = 0; i < n; ++i) acc = algebra::Expr::add(std::move(acc), algebra::parse("1"));
    return acc;
}

// A deeply *nested* tree: ((((x+1)+1)+1)…), n levels of Pow-free nesting.
auto nest_chain(int n) -> UExpr {
    UExpr inner = algebra::parse("x");
    for (int i = 0; i < n; ++i) inner = algebra::Expr::add(algebra::parse("1"), std::move(inner));
    return inner;
}

}  // namespace

auto run_defensive() -> void {
    using namespace algebra;
    std::cout << "\n== Defensive gates: refusals, degenerate input, round trips ==\n";

    // ── DEF-01: over-deep input is refused at every entry point ──────────────
    {
        const int over = kMaxTransformDepth + 200;
        UExpr deep = nest_chain(over);
        // Compared by shape, not printed: print() is recursive, so asking it to walk a
        // tree this deep would be testing the printer's stack instead of the refusal.
        const int depth0 = expr_depth(deep);
        test::check("DEF-01 the fixture really is over the ceiling", expr_too_deep(deep),
                    "depth=" + std::to_string(expr_depth(deep)));

        const UExpr unchanged[] = {
            simplify(deep->clone()), expand(deep->clone()), canonicalize(deep->clone()),
            together(deep->clone()), collect(deep->clone(), "x"), horner_form(deep->clone(), "x"),
            replace(deep->clone(), "x", parse("2")),
        };
        const char* names[] = {"simplify", "expand", "canonicalize", "together",
                               "collect", "horner_form", "replace"};
        for (std::size_t i = 0; i < std::size(unchanged); ++i) {
            const std::string label = std::string("DEF-01 ") + names[i] + " returns the input unchanged";
            test::check(label.c_str(), expr_depth(unchanged[i]) == depth0,
                        "in=" + std::to_string(depth0) + " out=" + std::to_string(expr_depth(unchanged[i])));
        }

        const auto f = factor(deep->clone());
        test::check("DEF-01 factor reports no factorization", !f.changed && f.method == "depth limit",
                    f.method);
        const auto c = cancel_checked(deep->clone());
        test::check("DEF-01 cancel_checked reports no cancellation",
                    !c.changed && c.method == "depth limit", c.method);
        const auto fs = full_simplify(deep->clone());
        test::check("DEF-01 full_simplify reports no change", !fs.changed,
                    "obligations=" + std::to_string(fs.domain_obligations.size()));
        test::check("DEF-01 coefficient reports not-found",
                    !coefficient(*deep, "x", 1).has_value(), "depth " + std::to_string(over));

        std::string what;
        auto d = derivative(deep->clone(), "x", &what);
        // derivative has no "not computed" channel other than a null result
        // plus the error string, and the message must name the ceiling (not a
        // stack overflow).
        test::check("DEF-01 derivative reports the depth ceiling",
                    d == nullptr && what.find("depth limit") != std::string::npos,
                    d ? "returned a value" : what);
    }

    // ── DEF-02: degenerate input is never an exception ───────────────────────
    {
        const char* inputs[] = {"0", "1", "-1", "x-x", "1/0", "0/0", "-x", "x^0", "0^0",
                                "(x+1)/(x+1)", "x/2", "-x/y", "x^2/x"};
        struct Fn { const char* name; UExpr (*fn)(UExpr); };
        const Fn transforms[] = {
            {"simplify", simplify},        {"expand", expand},
            {"canonicalize", canonicalize}, {"together", together},
            {"apart", apart},              {"factor-value", [](UExpr e) { return factor(std::move(e)).factored; }},
            {"cancel-value", [](UExpr e) { return cancel_checked(std::move(e)).value; }},
            {"full-simplify-value", [](UExpr e) { return full_simplify(std::move(e)).value; }},
        };
        int calls = 0;
        for (const char* in : inputs) {
            for (const auto& t : transforms) {
                ++calls;
                const std::string label = std::string("DEF-02 ") + t.name + " is total on " + in;
                auto pin = parse(in);
                if (!pin) { test::check(label.c_str(), false, std::string(in) + " would not parse"); continue; }
                const auto out = t.fn(std::move(pin));
                test::check(label.c_str(), out != nullptr, out ? out->print() : "<null>");
            }
            ++calls;
            const std::string ld = "DEF-02 derivative is total on " + std::string(in);
            auto pin2 = parse(in);
            if (!pin2) { test::check(ld.c_str(), false, std::string(in) + " would not parse"); continue; }
            const auto out2 = derivative(std::move(pin2), "x");
            test::check(ld.c_str(), out2 != nullptr, out2 ? out2->print() : "<null>");
        }
        test::check("DEF-02 the degenerate matrix was exercised", calls >= 100,
                    "calls=" + std::to_string(calls));
    }

    // ── DEF-03: rational-form extraction is structurally honest ──────────────
    // The representation is: empty map = zero polynomial; `den` empty = undefined.
    // R10/R12 were both "the default num = 1 survived into the result".
    {
        using algebra::detail::polynomial::CoefficientMap;
        using algebra::detail::polynomial::Monomial;
        using algebra::detail::rational::RationalForm;
        using algebra::detail::rational::try_to_rational_form;
        using algebra::detail::polynomial::from_polynomial;

        // Compile-time half of DEF-03: the default form was the defect. If someone
        // reintroduces it (a `RationalForm() = default`, or a member initializer
        // list), this translation unit stops compiling.
        static_assert(!std::is_default_constructible<RationalForm>::value,
                      "RationalForm must not be default-constructible: a default of 1/1 "
                      "silently turned 0 into 1 and -e into 1-e (ISSUES R10/R12)");

        // The factories are the only way in; keep them honest.
        test::check("DEF-03 RationalForm::zero is the zero polynomial",
                    from_polynomial(RationalForm::zero().num)->print() == "0"
                        && from_polynomial(RationalForm::zero().den)->print() == "1");
        test::check("DEF-03 RationalForm::one is 1/1",
                    from_polynomial(RationalForm::one().num)->print() == "1"
                        && from_polynomial(RationalForm::one().den)->print() == "1");
        test::check("DEF-03 RationalForm::constant(0) is not 1/1",
                    from_polynomial(RationalForm::constant(Rational{0}).num)->print() == "0");
        test::check("DEF-03 RationalForm::from(num, {}) is an undefined form",
                    RationalForm::from({}, {}).zero_denominator()
                        && !RationalForm::one().zero_denominator());

        struct Case { const char* in; const char* num; const char* den; bool undefined; };
        const Case cases[] = {
            {"0",      "0",  "1", false},   // R10: used to extract as 1/1
            {"-3",     "-3", "1", false},   // R12: used to extract as (1-3)/1
            {"-x",     "-x", "1", false},
            {"-(-x)",  "x",  "1", false},
            {"x-1",    "x - 1", "1", false},   // highest monomial first (R31 order)
            {"1/0",    "1",  "0", true},    // undefined: reported, never rebuilt
            {"0/0",    "0",  "0", true},
            {"x/2",    "x", "2", false},      // the 1/2 lives in the denominator
        };
        for (const auto& c : cases) {
            RationalForm rf = RationalForm::zero();
            const bool ok = try_to_rational_form(*parse(c.in), rf);
            if (ok)
                test::check((std::string("DEF-03 extraction of ") + c.in
                             + " satisfies the representation invariant").c_str(),
                            rf.invariant());
            const std::string label = std::string("DEF-03 extraction of ") + c.in + " is honest";
            if (!ok) {
                test::check(label.c_str(), false, "extraction refused");
                continue;
            }
            const std::string num = from_polynomial(rf.num)->print();
            const std::string den = from_polynomial(rf.den)->print();
            test::check(label.c_str(),
                        num == c.num && den == c.den && rf.zero_denominator() == c.undefined,
                        "num=" + num + " den=" + den +
                            (rf.zero_denominator() ? " (undefined)" : ""));
            // No phantom constant term may ride along in a negation.
            if (std::string(c.in) == "-x")
                test::check("DEF-03 -x carries no constant monomial",
                            rf.num.size() == 1 && rf.num.count(Monomial{{make_var("x").id(), 1}}) == 1
                                && rf.num.at(Monomial{{make_var("x").id(), 1}}) == Rational{-1},
                            "entries=" + std::to_string(rf.num.size()));
        }
    }

    // ── DEF-04: printing is a round trip ────────────────────────────────────
    {
        const char* forms[] = {"(-2)^2", "(-x)^2", "(-2)^-2", "-2^2", "-(x+1)", "-x^2", "-x*y",
                               "x-(y-z)", "(x+y)/(x-y)", "1/(1/x)", "2*x+3*x", "-(x-y)",
                               "sin(x)*cos(x)", "exp(-x)", "(x+1)^2/(x-1)^2", "-x/y"};
        for (const char* f : forms) {
            const auto once = parse(f)->print();
            const auto twice = parse(once)->print();
            const std::string label = std::string("DEF-04 print/parse is stable for ") + f;
            test::check(label.c_str(), once == twice, once + "  vs  " + twice);
        }
        // A printed form must not change value when re-parsed (the display surface is
        // what the whole suite asserts against).
        const char* values[] = {"(-2)^2", "-2^2", "(-2)^3", "(1+2)*3", "-(2+3)", "2/4"};
        for (const char* v : values) {
            const std::string printed = parse(v)->print();
            const double a = parse(v)->evaluate().to_real();
            const double b = parse(printed)->evaluate().to_real();
            const std::string label = std::string("DEF-04 print preserves the value of ") + v;
            test::check(label.c_str(), a == b, printed + ": " + std::to_string(a) + " vs " + std::to_string(b));
        }
        // Forms whose tree the *engine* builds — Rational-valued Number nodes the parser
        // never produces. Printing them glued together was not round-trip safe: `x^1/2`
        // came back as x/2 and `1/2^x` as 1/(2^x) (R21).
        const char* built[] = {"x^(1/2)", "(2/3)^x", "sqrt(1/4)", "1/2*x+1/3*x", "-x/3",
                               "x^(2/3)", "(1/2)^(-x)", "2*x/3 + 1/7", "x/2/y", "1/(x^3-1)"};
        auto value_at = [](const std::string& text) {
            // Structural substitution (not textual): the printer writes `2x / 3`, and
            // `2(3/4)` is not what the parser expects. Substitution keeps the oracle
            // independent of the display surface it is testing.
            auto e = replace(parse(text), "x", parse("3/4"));
            e = replace(std::move(e), "y", parse("5/6"));
            auto ee = simplify(std::move(e));
            if (!ee) return std::numeric_limits<double>::quiet_NaN();
            auto n = ee->evaluate();
            if (!n.ok()) return std::numeric_limits<double>::quiet_NaN();
            return n.to_real();
        };
        for (const char* f : built) {
            const auto once = simplify(parse(f))->print();
            const auto twice = parse(once)->print();
            const std::string label = std::string("DEF-04 engine-built rationals print stably for ") + f;
            test::check(label.c_str(), once == twice, once + "  vs  " + twice);
            // x = 3/4 is off every pole of the corpus above. A form the evaluator
            // cannot close over (a rational power of a rational) is skipped on both
            // sides — but a form that becomes evaluable only after a re-parse is a
            // changed tree, and fails the check.
            const double a = value_at(once), b = value_at(twice);
            const bool both_unevaluated = std::isnan(a) && std::isnan(b);
            const std::string vlabel = std::string("DEF-04 engine-built rationals keep their value for ") + f;
            test::check(vlabel.c_str(), both_unevaluated || a == b,
                        once + ": " + std::to_string(a) + " vs " + std::to_string(b));
        }
        // A sum whose right operand is a minus over a sum — `Add(x, Neg(Add(b, c)))`.
        // The parser writes that shape for `x + -(b + c)` and flatten_add /
        // combine_add_terms build it while normalizing `x - (b + c)`. Folding the Neg
        // into " - " and then printing its operand flat wrote `x - b + c`, which
        // re-parses with the inner signs flipped: printing was not a round trip, and
        // every assertion the suite makes on a printed form was reading a different
        // expression (ISSUES.md R28).
        const char* signed_sums[] = {"x + -(b+c)", "x + -(b - c)", "a + -(b - (c - d))",
                                     "-(x^2) + -(2*x^3 + 4*x^2)", "x + -(y + z) + -(w + v)",
                                     "x - (b + c + d)"};
        auto tree_value = [](const UExpr& t, const std::map<std::string, int>& env) {
            auto e = t->clone();
            for (const auto& [name, v] : env)
                e = replace(std::move(e), name, parse(std::to_string(v)));
            auto n = e->evaluate();
            if (!n.ok()) return std::numeric_limits<double>::quiet_NaN();
            return n.to_real();
        };
        const std::map<std::string, int> point = {
            {"x", 2}, {"y", 3}, {"z", 5}, {"w", 7}, {"v", 11}, {"a", 13}, {"b", 17}, {"c", 19}, {"d", 23}};
        for (const char* f : signed_sums) {
            const auto tree = parse(f);
            const std::string printed = tree->print();
            const auto back = parse(printed);
            const std::string label = std::string("DEF-04 a signed sum prints back to itself: ") + f;
            // Compared by value, not by string: what matters is that the text denotes
            // the tree, not that it looks like the source.
            const double a = tree_value(tree, point), b = back ? tree_value(back, point) : 0.0;
            test::check(label.c_str(), back != nullptr && a == b,
                        printed + ": " + std::to_string(a) + " vs " + std::to_string(b));
        }
    }

    // ── DEF-05: churn for LeakSanitizer (sanitizer preset) ───────────────────
    // Every one of these allocates engine-owned trees; a leak introduced by new code
    // in the rewrite/transform paths shows up here as a failing sanitizer run.
    {
        std::size_t live = 0;
        for (int i = 0; i < 400; ++i) {
            UExpr e = parse("(x^2-1)/(x-1) + sin(x)*cos(x) - (-x)^2");
            UExpr s = simplify(std::move(e));
            UExpr d = derivative(s->clone(), "x");
            const bool simplified = s != nullptr;
            auto c = cancel_checked(std::move(s));
            auto f = factor(parse("x^2-1"));
            const auto eq = check_equality(*d, *f.factored, EqualityContext{}, EqualityOptions{});
            UExpr deep = add_chain(120);
            UExpr copy = deep->clone();
            live += simplified + (c.value != nullptr) + (copy != nullptr) + (expr_depth(deep) > 100)
                  + f.changed + (eq.status != EqualityStatus::Unknown);
        }
        test::check("DEF-05 churn exercised the owning paths", live >= std::size_t{4} * 400,
                    "live=" + std::to_string(live));
    }

    // ── DEF-06: the ceiling has no off-by-one drift ──────────────────────────
    {
        const auto at = nest_chain(kMaxTransformDepth - 2);
        const auto past = nest_chain(kMaxTransformDepth + 200);
        test::check("DEF-06 input at the ceiling is still processed", !expr_too_deep(at),
                    "depth=" + std::to_string(expr_depth(at)));
        test::check("DEF-06 input past the ceiling is refused", expr_too_deep(past),
                    "depth=" + std::to_string(expr_depth(past)));
        test::check("DEF-06 reported depth is capped, not overflowing",
                    expr_depth(past) <= kMaxReportedDepth, "depth=" + std::to_string(expr_depth(past)));
        const int wide_n = kMaxTransformDepth / 4;   // wide but shallow: must NOT be refused
        const auto wide = add_chain(wide_n);
        test::check("DEF-06 a wide but shallow tree is not refused", !expr_too_deep(wide),
                    "nodes=3001 depth=" + std::to_string(expr_depth(wide)));
        // The simplified chain folds its constants into one term: the count must show up.
        const std::string wide_out = simplify(wide->clone())->print();
        test::check("DEF-06 simplify still works on the wide tree",
                    wide_out.find(std::to_string(wide_n)) != std::string::npos, wide_out.substr(0, 40));
    }

    // ── DEF-07: polynomial ceilings are a named type, not two positional ints ─
    // R5 was `max_monomials = 0` meaning "no bound". PolyLimits keeps that policy
    // and makes `(512, 4096)` vs `(4096, 512)` a type error instead of a plausible
    // typo. The defaults must be the library ceilings, and zero must never mean
    // unbounded.
    {
        using algebra::detail::polynomial::try_to_polynomial;
        test::check("DEF-07 default limits are the library ceilings",
                    PolyLimits{}.monomials == kDefaultMaxMonomials
                        && PolyLimits{}.degree == kDefaultMaxPolyDegree,
                    "");
        test::check("DEF-07 a zero field normalizes to the ceiling, never to unbounded",
                    PolyLimits{0, 0}.normalized().monomials == kDefaultMaxMonomials
                        && PolyLimits{0, 0}.normalized().degree == kDefaultMaxPolyDegree,
                    "");
        test::check("DEF-07 the rational tier names its own pair",
                    PolyLimits::rational_tier().monomials == kDefaultMaxMonomials
                        && PolyLimits::rational_tier().degree == 512,
                    "");

        const auto big = parse("(x+y+z+w)^30");
        algebra::detail::polynomial::CoefficientMap m;
        test::check("DEF-07 an explicit tight ceiling refuses instead of expanding",
                    !try_to_polynomial(*big, m, PolyLimits{64, kDefaultMaxPolyDegree}),
                    "extracted " + std::to_string(m.size()));
        test::check("DEF-07 the same input fits a deliberate ceiling",
                    try_to_polynomial(*big, m, PolyLimits{1 << 20, kDefaultMaxPolyDegree}),
                    "");
    }

    // ── DEF-08: exponent arithmetic never wraps ──────────────────────────────
    // Exponents in the tree are int64. simplify's power combiner kept them in an
    // int, so `x^2147483647 * x` overflowed (signed — UB) into `x^-2147483648`:
    // a negative exponent built out of positive ones. An exponent that cannot fit
    // is now refused (the product is left alone) rather than wrapped.
    {
        auto s = simplify(parse("x^2147483647 * x"));
        test::check("DEF-08 simplify keeps an exponent past INT32_MAX exact",
                    s->print() == "x^2147483648", s->print());

        auto ex = expand(parse("x^2147483647 * x"));
        test::check("DEF-08 expand keeps an exponent past INT32_MAX exact",
                    ex->print() == "x^2147483648", ex->print());

        auto big = simplify(parse("x^9223372036854775807 * x"));
        test::check("DEF-08 an exponent that cannot fit is refused, not wrapped",
                    big->print() == "x^9223372036854775807 * x", big->print());

        auto col = collect(parse("x^2147483648*x + x^2"), "x");
        test::check("DEF-08 collect refuses to index an out-of-range exponent",
                    col->print() == "x^2147483649 + x^2", col->print());
        test::check("DEF-08 collect still collects within range",
                    collect(parse("x^3*x + x^2"), "x")->print() == "x^4 + x^2", "");

        // The same exponent feeds the readers that return a degree as an `int`.
        // `exponent()` (public, API.md) reports a value past its index ceiling
        // as -1 — the sentinel detail::collect::degree_in uses — instead of
        // narrowing it. `degree_of`, which only orders terms, keeps the int64:
        // the x^2147483649 above sorts first because its degree stopped wrapping.
        test::check("DEF-08 exponent() reports an exponent past its int ceiling as -1",
                    algebra::exponent(*parse("x^2147483648*x"), "x") == -1,
                    std::to_string(algebra::exponent(*parse("x^2147483648*x"), "x")));
        test::check("DEF-08 exponent() still reads an in-range exponent",
                    algebra::exponent(*parse("x^5 + x"), "x") == 5,
                    std::to_string(algebra::exponent(*parse("x^5 + x"), "x")));

        auto rt = parse("x^2147483648");
        test::check("DEF-08 a large exponent round-trips through print",
                    parse(rt->print())->print() == "x^2147483648", rt->print());
    }

    // ── DEF-09: a degree that indexes something is read at full width ────────
    // solve() turns a univariate polynomial into a dense [c_0 .. c_n] vector and
    // used to read each term's exponent as an `int` on the way. x^2147483648 came
    // back as a negative degree: max_deg ignored it, the vector stayed one entry
    // long, and the write to coeffs[INT_MIN] killed the process — reachable from
    // solve(parse("1073741824 * x^2147483648"), "x"), with no input that was
    // malformed in any way. solve() now states its degree ceiling once and
    // refuses above it.
    {
        auto r = solve(parse("1073741824 * x^2147483648"), "x");
        test::check("DEF-09 solve refuses an exponent past its degree ceiling",
                    r.status == SolveStatus::Unknown,
                    std::string(algebra::to_string(r.method)));
        // The refusal is a ceiling, not a blanket failure: the same shape inside
        // the ceiling is still solved.
        auto q = solve(parse("x^2 - 1"), "x");
        test::check("DEF-09 solve still solves inside its ceiling",
                    q.status == SolveStatus::Finite && solve_root_count(q) == 2,
                    std::string(algebra::to_string(q.method)) + " / "
                        + std::to_string(solve_root_count(q)));
        auto hi = solve(parse("x^4096 - 1"), "x");
        test::check("DEF-09 solve's ceiling is stated and reachable from a real input",
                    hi.status != SolveStatus::Unknown
                        || hi.method == SolveMethod::NotPolynomial,
                    std::string(algebra::to_string(hi.method)));
    }

    // ── DEF-10: structured error contract (TODO_PRIORITARIO.md P4/P5) ────────
    // The core reports refusals as stable enum codes, never as text; Result<T>
    // carries a value-or-reason without exceptions and supports move-only
    // payloads (Expr). Each module's reason enums map down to ErrorCode total.
    {
        using algebra::ErrorCode;
        using algebra::Result;

        // Value-less refusal and success carry the right codes.
        auto bad = Result<UExpr>::failure(ErrorCode::ResourceLimit);
        test::check("DEF-10 failure() reports its code and holds no value",
                    !bad.has_value() && bad.code() == ErrorCode::ResourceLimit
                        && !algebra::ok(bad.code()));

        // Move-only payload: Expr lives in the Result and moves out intact;
        // an empty Result hands nothing over.
        auto good = Result<UExpr>::emplace_success(parse("x + 1"));
        test::check("DEF-10 success() engages the value",
                    good.has_value() && good.ok()
                        && algebra::structurally_equal(**good, *parse("x + 1")),
                    "code=" + std::to_string(static_cast<int>(good.code())));
        Result<UExpr> moved_out = std::move(good);
        UExpr carried = std::move(moved_out.value());
        test::check("DEF-10 move transfers engagement without touching the tree",
                    !moved_out.has_value() && carried != nullptr
                        && carried->print() == "x + 1",
                    carried ? carried->print() : std::string("null"));

        // Total mappings: every existing reason code lands on an interchange code.
        test::check("DEF-10 UnknownReason maps onto ErrorCode",
                    algebra::to_error_code(UnknownReason::ResourceLimit)
                            == ErrorCode::ResourceLimit
                        && algebra::to_error_code(UnknownReason::None) == ErrorCode::Ok
                        && algebra::to_error_code(UnknownReason::EmptyDomain)
                                == ErrorCode::EmptyDomain);
        test::check("DEF-10 SystemReason maps onto ErrorCode",
                    algebra::to_error_code(SystemReason::UnboundedVariable)
                            == ErrorCode::Unbounded
                        && algebra::to_error_code(SystemReason::ResourceLimit)
                                == ErrorCode::ResourceLimit
                        && algebra::to_error_code(SystemReason::None) == ErrorCode::Ok);

        // DEF-11: opaque symbol identities (symbol_store.hpp). Leaves carry a
        // 32-bit id into the registry — no names, no pointers, no dangling;
        // identity compares are integer compares. Over-long names are refused,
        // never truncated; decode round-trips through the registry.
        {
            const auto xa = parse("x");
            const auto xb = parse("x");
            const auto ya = parse("y");
            test::check("DEF-11 SameVar is id equality, not name decoding",
                    SameVar(*xa, *xb) && !SameVar(*xa, *ya)
                        && expr_as_var(xa) == expr_as_var(xb) && expr_as_var(xa) != expr_as_var(ya));

            // Interning dedups by content and decodes back to the same text.
            const algebra::SymbolId id = algebra::intern_name("zz_round_trip");
            test::check("DEF-11 intern/decode round trip",
                    id != algebra::kNoSymbol
                        && algebra::name_of(id) == "zz_round_trip"
                        && algebra::intern_name("zz_round_trip") == id);

            // Refusal, not truncation: an over-long identifier fails at parse…
            std::string err;
            const auto long_name = std::string(40, 'q');
            const auto bad_parse = parse(long_name, {}, 2000, &err);
            test::check("DEF-11 parser refuses identifiers past kMaxSymbolLen",
                    bad_parse == nullptr && !err.empty(), err);
            // …and the factories refuse too (null UExpr, never a mangled name).
            test::check("DEF-11 variable() refuses over-long names as null",
                    Expr::variable(long_name) == nullptr
                        && make_var(long_name).valid() == false);
        }

        // DEF-12: identity resolution at the boundary (CORE_TEXT_INVENTORY.md §4).
        // Comparison code resolves a NAME once with find_var() and then compares
        // SymbolIds; find_symbol/find_var MIRROR intern_name (same hash, same content
        // rule), so a lookup can never disagree with what the tree carries.
        {
            const auto xp = parse("x_def12");
            test::check("DEF-12 find_var resolves an interned name to its id",
                    xp != nullptr
                        && find_var("x_def12").matches(xp->sym_id())
                        && !find_var("other_def12").matches(xp->sym_id()));

            // A name that was never interned yields an INVALID Var that matches NOTHING:
            // no id means no identity, and claiming equality would fabricate a relation.
            const Var never = find_var("nunca_internado_def12");
            const auto other = parse("q_def12");
            test::check("DEF-12 an unresolved name matches nothing",
                    never.valid() == false
                        && !never.matches(other ? other->sym_id() : algebra::kNoSymbol)
                        && !Var(algebra::kNoSymbol).matches(algebra::kNoSymbol));

            // Lookup mirrors interning exactly — including the empty name, which the
            // internal passes DO build through the factories. A lookup that refused it
            // would turn "this is the placeholder leaf" into "no match".
            const auto empty_leaf = Expr::variable("");
            test::check("DEF-12 lookup mirrors intern for every name, empty included",
                    empty_leaf != nullptr
                        && find_symbol("") == empty_leaf->sym_id()
                        && find_var(name_of(empty_leaf->sym_id())).matches(empty_leaf->sym_id()));

            // Identity survives the whole pipeline: a system solved through resolved
            // identities still answers in the text shape the public API promises.
            std::string serr;
            std::vector<UExpr> equations;
            equations.push_back(parse("2*x_def12 + 3*y_def12 - 7"));
            equations.push_back(parse("x_def12 - y_def12 - 1"));
            auto solved = algebra::solve_system(std::move(equations),
                                               {"x_def12", "y_def12"}, &serr);
            const bool ok = solved.size() == 2
                    && solved.count("x_def12") == 1
                    && N(*solved["x_def12"]) == NumValue{std::int64_t{2}}   // 2x+3y=7, x=y+1
                    && N(*solved["y_def12"]) == NumValue{std::int64_t{1}};
            test::check("DEF-12 solving by resolved identity still answers by name",
                    ok, serr);
        }
    }
}

}  // namespace expr_tests
