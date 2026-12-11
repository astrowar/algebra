// Expression tests — robustness and hygiene (resource ceilings, stack safety,
// reported refusals).
//
// Policy under test: the engine must never crash, hang, or draw a conclusion
// from an aborted computation.
//   • work ceilings (polynomial extraction, expand) → the input degrades to
//     "left unchanged" / "not a polynomial", never to a wrong value;
//   • recursion ceilings (parser nesting) → an input error, like any other;
//   • refusals of mathematical operations (division by the zero polynomial) →
//     reported through the return value, not thrown.
#include "expression_framework.hpp"

#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/simplify/simplify.hpp>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {

// "((((x+1)+1)+1)…)" n levels deep, built iteratively (the tree is the input,
// not a parse).
auto nest_adds(int n) -> algebra::UExpr {
    using namespace algebra;
    auto e = Expr::variable("x");
    for (int i = 0; i < n; ++i)
        e = Expr::add(std::move(e), Expr::number_int(1));
    return e;
}

auto paren_wrapped(int n) -> std::string {
    return std::string(static_cast<std::size_t>(n), '(') + "x"
         + std::string(static_cast<std::size_t>(n), ')');
}

auto nested_squares(int n) -> std::string {
    std::string s = "(x+1)";
    for (int i = 1; i < n; ++i) s = "(" + s + ")^2";
    return s;
}

// True when the tree still has a Pow node standing (an expansion that stopped
// leaves one behind; a completed expansion does not).
auto contains_power(const algebra::Expr& e) -> bool {
    using Op = algebra::Expr::Op;
    std::vector<const algebra::Expr*> stack{&e};
    while (!stack.empty()) {
        const auto* n = stack.back();
        stack.pop_back();
        if (n->op == Op::Pow) return true;
        if (n->lhs) stack.push_back(n->lhs.get());
        if (n->rhs) stack.push_back(n->rhs.get());
        for (const auto& a : n->args()) stack.push_back(a.get());
    }
    return false;
}

auto head(const std::string& s, std::size_t n = 48) -> std::string {
    return s.size() <= n ? s : s.substr(0, n) + "...";
}

}  // namespace

auto run_robustness() -> void {
    using namespace algebra;
    std::cout << "\n== Robustness: ceilings, stack safety, reported refusals ==\n";

    // ── ROB-01: polynomial extraction has a default ceiling ───────────────────
    {
        // (x+y)^20 has 21 monomials — inside the default ceiling.
        auto small = parse("(x+y)^20");
        detail::polynomial::CoefficientMap m;
        test::check("ROB-01 ordinary extraction still works",
                    detail::polynomial::try_to_polynomial(*small, m) && m.size() == 21);

        // (x+y+z+w)^30 has 5456 monomials: past kDefaultMaxMonomials the
        // extraction reports "not a polynomial" instead of expanding.
        auto big = parse("(x+y+z+w)^30");
        detail::polynomial::CoefficientMap m2;
        test::check("ROB-01 oversized extraction is refused by default",
                    !detail::polynomial::try_to_polynomial(*big, m2));

        // …and an explicit, deliberate ceiling opts back in.
        detail::polynomial::CoefficientMap m3;
        test::check("ROB-01 explicit ceiling still extracts",
                    detail::polynomial::try_to_polynomial(*big, m3, PolyLimits{1 << 20, 0})
                        && m3.size() == 5456);

        // A total degree past the default ceiling is refused too: the caller
        // degrades to "unknown" instead of paying for the expansion.
        auto high = parse("x^5000 + y");
        detail::polynomial::CoefficientMap m4;
        test::check("ROB-01 degree past the default ceiling is refused",
                    !detail::polynomial::try_to_polynomial(*high, m4));
    }

    // ── ROB-02: expand() is bounded — oversized powers stay un-expanded ───────
    {
        const char* inputs[] = {"(w+x+y+z)^20", "(x+y+z+w)^50", "(x+1)^5000",
                                "((x+y)*(x-y))^100"};
        // No wall-clock assertions here: the point is the *shape* the engine
        // returns when it stops, which is machine-independent.
        for (const char* in : inputs) {
            auto out = expand(parse(in));
            const std::string s = out->print();
            test::check("ROB-02 expand stays inside its ceiling",
                        s.size() < 40000 && contains_power(*out),
                        std::string(in) + " -> " + head(s));
        }

        // Small powers still expand: a ceiling is a ceiling, not a switch.
        auto ok = expand(parse("(x+y)^8"));
        const std::string s = ok->print();
        test::check("ROB-02 small powers still expand",
                    ok->op == Expr::Op::Add && s.find("(x + y)^") == std::string::npos,
                    head(s));
    }

    // ── ROB-03: expand() distribution budget ──────────────────────────────────
    {
        // prod (x+i) for i = 1..25 would produce 2^25 terms. The step budget
        // stops the distribution where it is: a partial expansion is still an
        // equivalent expression, and the request stays cheap.
        auto p = parse("(x+1)");
        for (int i = 2; i <= 25; ++i)
            p = Expr::mul(std::move(p),
                          Expr::add(Expr::variable("x"), Expr::number_int(i)));
        const int before = expr_depth(p);
        auto out = expand(std::move(p));
        const std::string s = out->print();
        // Stopped early = the tree still holds an undistributed product, and it
        // never approaches the 2^25 terms the full expansion would need.
        test::check("ROB-03 distribution budget bounds the product",
                    s.size() < 200000 && expr_depth(out) >= before && s.find("(x + ") != std::string::npos,
                    "len=" + std::to_string(s.size()) + " depth="
                        + std::to_string(expr_depth(out)) + " (input depth "
                        + std::to_string(before) + ")");

        // Nested squares: each Pow expansion is bounded on its own.
        auto nested = parse(nested_squares(14).c_str());
        auto out2 = expand(std::move(nested));
        test::check("ROB-03 nested squares terminate inside the ceiling",
                    out2->print().size() < 100000);
    }

    // ── ROB-04: the parser refuses pathological nesting instead of crashing ───
    {
        auto shallow = parse(paren_wrapped(500));
        test::check("ROB-04 ordinary nesting parses", shallow->print() == "x");

        std::string perr;
        auto deepres = parse(paren_wrapped(kMaxParseDepth + 500),
                             default_variable_names(), kMaxParseDepth, &perr);
        test::check("ROB-04 the refusal names the depth limit",
                    deepres == nullptr && perr.find("depth") != std::string::npos, perr);
        test::check("ROB-04 over-nested input is a parse error", deepres == nullptr);

        // The refusal must BAIL at the limit, not keep descending until the
        // input runs out: 2× the limit used to recurse ~5000 levels deep
        // before unwinding (stack-overflow under ASan, ROB-04/sanitize).
        std::string perr2;
        auto vdeep = parse(paren_wrapped(kMaxParseDepth * 2),
                           default_variable_names(), kMaxParseDepth, &perr2);
        test::check("ROB-04 over-deep parse bails at the depth limit",
                    vdeep == nullptr && perr2.find("depth") != std::string::npos, perr2);

        // The 20 000-term chain that used to die in the parser: the tree is
        // wide, not deep in the parser, so it parses.
        std::string many = "x";
        for (int i = 0; i < 20000; ++i) many += "+x";
        auto wide = parse(many);
        test::check("ROB-04 20 000-term sum parses",
                    wide->op == Expr::Op::Add && expr_depth(wide) == 20001,
                    "depth=" + std::to_string(expr_depth(wide)));

        // Conditions share the same guard.
        std::string cerr;
        auto cres = parse_condition(paren_wrapped(kMaxParseDepth + 500) + " == 1",
                                   default_variable_names(), kMaxParseDepth, &cerr);
        test::check("ROB-04 the condition parser honours the same ceiling", cres == nullptr);
    }

    // ── ROB-05: deep trees are cloned, walked and freed without crashing ──────
    {
        constexpr int N = 100000;
        auto deep = nest_adds(N);
        test::check("ROB-05 depth() is iterative", expr_depth(deep) == N + 1,
                    std::to_string(expr_depth(deep)));
        const auto vars = expr_free_variable_names(deep);
        test::check("ROB-05 free_variables() is iterative",
                    vars.size() == 1 && vars[0] == "x");
        auto copy = deep->clone();
        test::check("ROB-05 clone() is iterative", expr_depth(copy) == N + 1);
        // Destroying `copy` must not recurse: with the implicit member-wise
        // destructor, this is where the process died.
        copy.reset();
        test::check("ROB-05 deep tree destroyed without stack overflow", true);
    }

    // ── ROB-06: refused operations are reported, not thrown ──────────────────
    {
        UExpr rem;
        std::pair<UExpr, UExpr> qr{nullptr, nullptr};
        qr = polynomial_divide(parse("x"), parse("x-x"), "x");
        rem = polynomial_remainder(parse("x^2"), parse("x-x"), "x");
        test::check("ROB-06 zero divisor is reported, not thrown", true);
        test::check("ROB-06 remainder returns the dividend unchanged",
                    rem && rem->print() == "x^2", rem ? rem->print() : "<null>");
        test::check("ROB-06 divide returns the untouched pair",
                    qr.first && qr.first->print() == "x",
                    qr.first ? qr.first->print() : "<null>");

        // Real division still works next to the refusal path.
        auto q = polynomial_divide(parse("x^2-1"), parse("x-1"), "x");
        test::check("ROB-06 ordinary division still divides",
                    q.first->print() == "x + 1" && q.second->print() == "0",
                    q.first->print() + " | " + q.second->print());
        auto r = polynomial_remainder(parse("x^2+1"), parse("x+1"), "x");
        test::check("ROB-06 remainder of x^2+1 by x+1 is 2", r->print() == "2", r->print());
    }

    // ── ROB-08: zero and undefined shapes keep their value ───────────────────
    // Auditing the refusal contracts turned up the opposite failure: a *value*
    // appearing where the engine should have refused. try_to_rational_form left
    // the number 0 as the default RationalForm{num=1, den=1}, so together /
    // cancel_checked / apart rewrote every literal 0 into a 1 (together(0) -> 1,
    // cancel_checked(2*0) -> 2, apart(0*x) -> x), and a zero denominator was
    // rebuilt as the numerator (together(1/0) -> 1). No test touched those paths.
    {
        struct Case { const char* in; const char* want; };
        const Case cases[] = {
            {"0",       "0"},
            {"2*0",     "0"},
            {"0*x",     "0"},
            {"x+0",     "x"},
            {"1/0",     "1 / 0"},     // undefined: stays undefined
            {"0/0",     "0 / 0"},
            // These three do not expand their argument, so the denominator stays
            // as written — what matters is that no value is invented for it.
            {"x/(x-x)", "x / (x - x)"},
        };
        for (const auto& c : cases) {
            const std::string what = c.in;
            const auto t_out = together(parse(c.in))->print();
            const std::string lt = "ROB-08 together preserves the value of " + what;
            test::check(lt.c_str(), t_out == c.want, what + " -> " + t_out);
            const auto ca = cancel_checked(parse(c.in));
            const std::string lc = "ROB-08 cancel_checked preserves the value of " + what;
            test::check(lc.c_str(), ca.value->print() == c.want, what + " -> " + ca.value->print());
            const auto ap = apart(parse(c.in))->print();
            const std::string la = "ROB-08 apart preserves the value of " + what;
            test::check(la.c_str(), ap == c.want, what + " -> " + ap);
        }
        // simplify must not fold 0/0; 0/y -> 0 is the standard rule and stays.
        test::check("ROB-08 simplify leaves 0/0 standing",
                    simplify(parse("0/0"))->print() == "0 / 0",
                    simplify(parse("0/0"))->print());
        test::check("ROB-08 simplify still folds 0/y",
                    simplify(parse("0/y"))->print() == "0",
                    simplify(parse("0/y"))->print());
        // A refusal must not be reported as a cancellation.
        const auto refused = cancel_checked(parse("1/0"));
        test::check("ROB-08 a zero denominator is reported, not hidden",
                    !refused.changed, refused.method);
    }

    // ── ROB-07: one source of truth for the ceilings ─────────────────────────
    {
        test::check("ROB-07 ceilings are positive and consistently ordered",
                    kDefaultMaxMonomials > 0 && kMaxExpandMonomials > 0
                        && kMaxExpandMonomials <= kDefaultMaxMonomials
                        && kMaxParseDepth > 0 && kMaxExpandSteps > 0);
    }
}

}  // namespace expr_tests
