// Expression tests — value preservation of the unconditional transforms.
//
// The engine's contract is that a transform may stop, refuse, or report — it may
// never change a value. That property is cheaper to test than to enforce by
// reading code: run each transform, then compare input and output numerically at
// generic points, using an oracle that touches no engine pass at all (re-print,
// replace the variable by a literal, re-parse, evaluate the constant).
//
// This gate found `together(-3) -> 1` and `cancel_checked(-x) -> 1 - x` (a
// RationalForm default of num = 1 that negation accumulated into), and it is the
// regression guard for ISSUES.md 2026-10-22 R10/R12.
#include "expression_framework.hpp"

#include <algebra/algebra.hpp>

#include <cmath>
#include <cstdlib>
#include <memory>
#include <regex>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {

// Oracle: the value of a tree at x = value, computed without simplify/canonicalize/
// polynomial code — the substitution happens in the printed text and the result is a
// constant. Returns false when the point is not usable (pole, non-finite, unbound).
auto value_of(const algebra::Expr& e, const std::string& var, double value, double& out) -> bool {
    const std::string text = std::regex_replace(
        e.print(), std::regex("\\b" + var + "\\b"), "(" + std::to_string(value) + ")");
    try {
        const double v = algebra::parse(text)->evaluate().to_real();
        if (!std::isfinite(v)) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace

auto run_value_preservation() -> void {
    using namespace algebra;
    std::cout << "\n== Value preservation: transforms must not change values ==\n";

    // Degenerate and typical inputs. Zero denominators stay out of the numeric
    // comparison (they have no value) but in for the printed-form checks below.
    const std::vector<std::string> corpus = {
        "0", "1", "-1", "2*0", "0*x", "x+0", "x-x", "x*1", "x/2", "-x", "-3", "-(x+y)",
        "-x/y", "-(x^2+1)", "(-x)^2", "(-2)^2", "(x^2-1)/(x-1)", "(x+1)^2", "x^2-1",
        "1/x+1/y", "2/x+3/x^2", "(x^2-1)/(x^2-1)", "sqrt(x^2)", "(x*y)^2", "-(-x)",
        "(x+1)/(x+1)", "x^2/x", "(2*x)/4", "x-(x-y)", "1/(1/x)", "(x+2)/(x+2)^2",
    };
    struct Transform { const char* name; UExpr (*fn)(UExpr); };
    const std::vector<Transform> transforms = {
        {"simplify", simplify},      {"expand", expand},
        {"together", together},      {"canonicalize", canonicalize},
        {"apart", apart},
    };
    // Generic points only: 0 would sit on the poles of 1/x, and x = 0 is where the
    // standard conditional rules (0/x -> 0) are allowed to differ.
    const std::vector<double> points = {0.5, 1.37, 2.11, -1.7};

    int compared = 0, mismatches = 0;
    for (const auto& src : corpus) {
        for (const auto& t : transforms) {
            UExpr in, out;
            try {
                in = parse(src);
                out = t.fn(in->clone());
            } catch (...) {
                continue;  // a refused transform never reaches the comparison
            }
            for (double x : points) {
                double a = 0.0, b = 0.0;
                if (!value_of(*in, "x", x, a) || !value_of(*out, "x", x, b)) continue;
                ++compared;
                if (std::fabs(a - b) <= 1e-9 * std::max(1.0, std::fabs(a))) continue;
                ++mismatches;
                const std::string label = std::string("VP ") + t.name + " preserves value of " + src;
                test::check(label.c_str(), false,
                            src + " -> " + out->print() + " at x=" + std::to_string(x)
                                + ": " + std::to_string(a) + " vs " + std::to_string(b));
            }
        }
    }
    // The gate must not be vacuous: if the oracle stops comparing, that is a failure.
    test::check("VP the oracle actually compared the corpus", compared >= 400,   // 31 inputs x 5 transforms x 4 points, minus poles
                "compared=" + std::to_string(compared) + " mismatches=" + std::to_string(mismatches));
    if (mismatches == 0)
        test::check("VP no transform changed a value", true,
                    std::to_string(compared) + " point comparisons");

    // ── apart: decomposition must preserve the value (ISSUES.md R14, fixed) ──────
    // R14 was found by the numeric loop above and pinned here as exact output, so
    // the shapes stay reviewable: a scalar denominator, a whole part and a
    // multivariate numerator may no longer disappear. `x / 2 / y` is a refusal
    // (coefficients in other variables would have to be guessed), and a refusal is
    // allowed to be no decomposition at all — but never a different value.
    struct ApartCase { const char* in; const char* out; };
    const ApartCase ap_cases[] = {
        {"x/2",                 "x / 2"},                      // the 1/2 used to vanish
        {"(x^2+1)/3",           "(x^2 + 1) / 3"},
        {"x^2/x",               "x"},                          // whole part, no remainder
        {"(x^2-1)/(x-1)",       "x + 1"},
        {"(x^3+1)/(x+1)",       "x^2 - x + 1"},
        {"1/(x*(x+1))",         "1 / x + -1 / (x + 1)"},
        {"(3*x^2+2*x+1)/(x^2-1)", "3 + -1 / (x + 1) + 3 / (x - 1)"},
        {"(2*x+2)/(x+1)",       "2"},
        {"x/2/y",               "x / 2 / y"},                  // refused, value kept
        {"1/(x-y)",             "1 / (x - y)"},                // multivariate: refused
        {"1/0",                 "1 / 0"},                      // undefined: refused
    };
    for (const auto& c : ap_cases) {
        const std::string out = apart(parse(c.in))->print();
        const std::string label = std::string("AP apart(") + c.in + ") keeps its value";
        test::check(label.c_str(), out == c.out, "got: " + out + "  want: " + c.out);
    }

    // Printed forms must survive a round trip — the printer is the surface the
    // whole suite asserts against.
    struct RoundTrip { const char* src; const char* printed; };
    const RoundTrip forms[] = {
        {"(-2)^2", "(-2)^2"},   // was "-2^2", which re-parses to -4
        {"(-x)^2", "(-x)^2"},
        {"-(x+1)", "-(x + 1)"},
        {"-x^2",   "-x^2"},     // unary minus still binds looser than ^
    };
    for (const auto& f : forms) {
        const auto got = parse(f.src)->print();
        const std::string label_rt = std::string("VP round trip ") + f.src;
        test::check(label_rt.c_str(), got == f.printed, got);
        // Numeric agreement where the form is a constant; the symbolic forms are
        // covered by the printed string above.
        try {
            const double original = parse(f.src)->evaluate().to_real();
            const double reparsed = parse(got)->evaluate().to_real();
            const std::string label = std::string("VP print preserves the value of ") + f.src;
            test::check(label.c_str(), std::fabs(original - reparsed) <= 1e-12,
                        got + ": " + std::to_string(original) + " vs " + std::to_string(reparsed));
        } catch (const std::exception&) {
            continue;
        }
    }
}

}  // namespace expr_tests
