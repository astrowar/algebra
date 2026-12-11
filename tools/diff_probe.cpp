// Differential probe for the duplication/internal-helper refactor (TODO_DUPRICAO):
// one corpus of expressions through every API the touched paths lead to, printed
// verbatim. Build against the pre-refactor and post-refactor libraries, run both,
// diff. Behavior that changes by design is listed in the refactor's issue entry
// (ISSUES.md R24/R25); everything else in the diff is an unintended change.
//
//   g++ -std=c++20 -I<inc> tools/diff_probe.cpp -o probe -L<build> -lalgebra
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/algebra.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace {

const std::vector<std::string> corpus = {
    "x^2 + 2x + 1",
    "(x+1)^2 - (x-1)^2",
    "1/x + 1/y",
    "(x^2 - 1)/(x^2 - 3x + 2)",
    "1/(x^2-1)",
    "1/((x+1)^3*(x-1))",
    "(3*x+5)/(x^2+4*x+3)",
    "x/(x+1)^2",
    "1/(x+1)^40",
    "(2x)/(2y)",
    "6*x^2 + 9*x",
    "3*x^2 + 5*x + 7",
    "6*x^2 + 10*x + 15",
    "-4*x - 6",
    "9*x^2 + 15*x",
    "x^3 + x^2 + x",
    "sin(x)^2 + cos(x)^2",
    "2*tan(x)/(1+tan(x)^2)",
    "1/(1+tan(x)^2)",
    "tan(x)*cos(x)",
    "2*sin(x)*cos(x)",
    "sin(3x)/sin(x) - 4cos(x)^2 + 1",
    "sin(x)/cos(x)",
    "tan(x)/sin(x)",
    "sqrt(x^2)",
    "abs(-3)",
    "x^2 * x^3",
    "(x^2)^3",
    "x^0 + x^1",
    "(a+b)*(a-b)/(a^2-b^2)",
    // These two crash the pre-refactor library (a wrapped degree indexes solve's
    // coefficient vector out of range — ISSUES.md R25), so the pre-refactor run
    // skips them and the comparison stays complete; the post-refactor run covers
    // them.
#ifndef PROBE_LEGACY
    "1073741824 * x^2147483648",
    "x^2147483647 * x",
#endif
    "1/2 + 1/3",
    "0.1 + 0.2",
    "(1/2)x^2 + (3/4)x",
    "(x^2+1)/(x^2+1)",
    "log(exp(x))",
    "exp(log(x))",
    "2^10",
    "(-8)^(1/3)",
    "x + y + z",
    "x*y*z/(x*z)",
    "(x^2+2x+1)/(x+1)",
    "1/(x*(x+1)*(x+2))",
    "x^4 - 1",
    "(x^2+x+1)/(x^2-1)",
    "(x+y)^3",
    "1/(x^3+1)",
    "(x^5 - 1)/(x - 1)",
    "x^2*y + x*y^2 + x*y",
    "(x^2 y + x y^2)/(x y)",
    // R27 (2026-10-23): products whose distributed terms carry a nested Neg. The
    // like-term pass counted the sign into the coefficient and left it inside the
    // term as well, so these inputs printed terms no polynomial denotes. They are
    // in the corpus because expand() reaches them without any exotic input.
    "(x+1)^2*(x-1)^2",
    "(x+1)^2*(x-1)^3",
    "(x+1)^3*(x-1)^2",
    "(x+2)^2*(x-2)^2",
    "(2*x+1)^2*(x-1)^2",
    "x^2 * -(2x)",
    "x^2 * -(2x) + x * -(2x)",
    "x*-(2y) + y*-(2x)",
    "-x * -x",
    "sin(x)*cos(x)",
    // R29 (2026-10-23): a minus over a sum nested deeper than the top one. The
    // distribution reached only the two children of the top Add/Sub, so the inner
    // chunk survived as one term and its own sign was applied twice — every one of
    // these changed value through simplify/expand/collect/factor_terms.
    "a - (b - (c - d))",
    "a - ((b - c) - d)",
    "-(a - (b - c))",
    "1 - (x + (y + z))",
    "x - (y - (z - w))",
    "2 - (1 - (1 - (1 - x)))",
    // R30 (2026-10-23): collect() stripped the powers of `var` out of a term and
    // dropped the term's sign with them.
    "-(x^2+1)",
    "-(x^3+x)",
    "-(x+1)*(x-1)",
    "x + -(b + c)",           // R28: printed as `x - b + c`, which re-parses elsewhere
    "-(x^2) + -(2*x^3 + 4*x^2)",
};

auto line(const char* tag, const algebra::UExpr& e) -> void {
    std::cout << tag << " = " << (e ? e->print() : std::string("<null>")) << "\n";
}

auto parse_map(const char* s) -> std::optional<algebra::detail::polynomial::CoefficientMap> {
    algebra::detail::polynomial::CoefficientMap m;
    auto e = algebra::parse(s);
    if (!e || !algebra::detail::polynomial::try_to_polynomial(*e, m)) return std::nullopt;
    return m;
}

}  // namespace

int main() {
    using namespace algebra;

    for (const auto& s : corpus) {
        std::cout << "\n### " << s << "\n";
        UExpr p = parse(s);
        if (!p) { std::cout << "  parse failed\n"; continue; }
        std::cout << "  print: " << p->print() << "\n";
        line("  simplify", simplify(p->clone()));
        line("  full_simplify", full_simplify(p->clone()).value);
        line("  expand", expand(p->clone()));
#ifndef PROBE_LEGACY
        // The pass expand() runs before simplify(); cheap enough to diff directly.
        line("  simplify_low", simplify_low(p->clone()));
#endif
        line("  canonicalize", canonicalize(p->clone()));
        line("  together", together(p->clone()));
        line("  apart", apart(p->clone()));
        line("  trig_reduce", trig_reduce(p->clone()));
        line("  trig_expand", trig_expand(p->clone()));
        line("  derivative", derivative(p->clone(), "x"));
        line("  numerator", numerator(*p));
        line("  denominator", denominator(*p));
        line("  part(0)", part(*p, 0));
        line("  horner_form", horner_form(p->clone(), "x"));
        line("  collect x", collect(p->clone(), "x"));
        line("  collect y", collect(p->clone(), "y"));
        line("  factor_terms x", factor_terms(p->clone(), "x"));
        auto fr = factor(p->clone());
        std::cout << "  factor[" << fr.method << "] = " << fr.factored->print()
                  << " changed=" << fr.changed << "\n";
        auto cr = cancel_checked(p->clone());
        std::cout << "  cancel[" << cr.method << "] = "
                  << (cr.value ? cr.value->print() : std::string("<null>"))
                  << " changed=" << cr.changed;
        for (const auto& g : cr.guards) std::cout << " guard=" << static_cast<int>(g.kind);
        std::cout << "\n";
        auto rf = refine(p->clone(), "x > 0 && y > 0");
        std::cout << "  refine = " << rf.value->print() << " changed=" << rf.changed << "\n";
        if (auto c = coefficient(*p, "x", 2)) { char b[96]; (void)algebra::to_string(*c, b, sizeof b); std::cout << "  coefficient(x,2) = " << b; }
        else std::cout << "  coefficient(x,2) = <absent>";
        std::cout << "  exponent(x) = " << exponent(*p, "x") << "\n";
        detail::polynomial::CoefficientMap m;
        if (detail::polynomial::try_to_polynomial(*p, m)) {
            std::cout << "  poly map: ";
            for (const auto& [mon, c] : m) {
                std::cout << "{";
                for (const auto& [n, e] : mon) std::cout << n << "^" << e << " ";
                std::cout << "}*(" << c.numerator() << "/" << c.denominator() << ") ";
            }
            line("  from_polynomial", detail::polynomial::from_polynomial(m));
            // Helpers the refactor introduced; skipped when probing the
            // pre-refactor library (compile with -DPROBE_LEGACY there).
#ifndef PROBE_LEGACY
            for (const auto v : {"x", "y"})
                std::cout << "  degree_in_var(" << v << ") = "
                          << detail::polynomial::degree_in_var(m, find_symbol(v))
                          << " max_total_degree = "
                          << detail::polynomial::max_total_degree(m) << "\n";
#endif
            auto sq = detail::polynomial::mul_map(m, m);
            std::cout << "  mul_map: "
                      << (sq ? detail::polynomial::from_polynomial(*sq)->print()
                             : std::string("<refused>")) << "\n";
#ifndef PROBE_LEGACY
            auto p3 = detail::polynomial::pow_map(m, 3);
            std::cout << "  pow_map(3): "
                      << (p3 ? detail::polynomial::from_polynomial(*p3)->print()
                             : std::string("<refused>")) << "\n";
#endif
        } else {
            std::cout << "  poly map: <not a polynomial>\n";
        }
        auto sl = solve(p->clone(), "x");
        std::cout << "  solve x: status=" << static_cast<int>(sl.status)
                  << " method=" << algebra::to_string(sl.method) << " :";
        for (std::size_t ri = 0; ri < solve_root_count(sl); ++ri) std::cout << " " << solve_root_at(sl, ri)->print();
        std::cout << "\n  equals(0): status="
                  << static_cast<int>(equals(*p, *parse("0")).status) << "\n";
    }

    // ── the polynomial layer's own operations ────────────────────────────────
    // A pair list, because divide/gcd/remainder take two polynomials. The
    // multivariate pairs below all have a nontrivial common factor, so a broken
    // monomial order shows up here as "no common factor found" (gcd = 1) rather
    // than as a wrong value — the failure mode ISSUES.md R31 documents.
    const std::vector<std::pair<std::string, std::string>> poly_pairs = {
        {"x^2+2*x*y+y^2", "x+y"},
        {"x^2-y^2", "x-y"},
        {"(x+y)^3", "x+y"},
        {"x^4-1", "x^2-1"},
        {"x^2*y+x*y^2", "x*y"},
        {"2*x^2+2*x*y", "x+y"},
        {"x^2-y^2+x-y", "x-y"},
        {"x^2*y+x^2-y-1", "x^2-1"},
        {"x^3+x+1", "x+1"},      // genuinely coprime: gcd = 1 is the answer
        {"x^2+1", "x+1"},        // coprime over Q
    };
    for (const auto& [a, b] : poly_pairs) {
        std::cout << "\n### " << a << "  div/gcd  " << b << "\n";
        auto qr = polynomial_divide(parse(a), parse(b), "x");
        line("  divide q", qr.first);
        line("  divide r", qr.second);
        line("  gcd", polynomial_gcd(parse(a), parse(b), "x"));
        line("  remainder", polynomial_remainder(parse(a), parse(b), "x"));
    }

    for (const char* sys : {"x+y-2 == 0 && x-y == 0", "x^2+y^2-1 == 0 && x+y == 0",
                            "x+y-1 == 0 && x+y-2 == 0", "x^2+y-1 == 0 && y^2+x-1 == 0"}) {
        auto r = eliminate(parse_condition(sys), {"x"});
        std::cout << "\n### eliminate(" << sys << ") complete=" << r.complete
                  << " : " << (r.condition ? r.condition->print() : std::string("<none>"))
                  << "\n";
    }
    line("add_map/sub_map",
         detail::polynomial::from_polynomial(
             *detail::polynomial::sub_map(
                 *detail::polynomial::mul_map(
                     *parse_map("x^2-1"), *parse_map("x+1")),
                 *parse_map("x"))));
    // The free constructors: an int64 exponent enters the tree at its own width
    // (2^31 is past the int ceiling the old readers used).
    line("x^2147483648 (built, not parsed)",
         Expr::pow(Expr::variable("x"),
                   Expr::number(NumValue{std::int64_t{2147483648}})));
    line("Expr::number(3/4)", Expr::number(Rational{3, 4}));
    line("Expr::neg/div/mul", Expr::mul(Expr::neg(Expr::variable("a")),
                                        Expr::div(Expr::variable("b"),
                                                  Expr::number(NumValue{2}))));
    return 0;
}
