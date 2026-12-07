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

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {

// Oracle: the value of a tree at x = value, computed without simplify/canonicalize/
// polynomial code — the substitution happens in the printed text and the result is a
// constant. Returns false when the point is not usable (pole, non-finite, unbound).
//
// The substitution walks the text instead of regexing `\bvar\b`: printing renders an
// implicit product as `2x`, and between `2` and `x` there is no word boundary, so a
// `\b` pattern leaves that `x` in the text and the case is then silently skipped (the
// evaluation throws). R27's `(x+1)^2*(x-1)^2` escaped the numeric gate exactly that
// way, so the walk treats a variable occurrence as a token: it may follow a digit
// (implicit multiplication) but never a letter, and never continues into one.
auto substitute_in_text(const std::string& text, const std::string& var,
                        const std::string& value) -> std::string {
    const auto is_id_char = [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
    };
    const auto is_id_start = [](char c) {
        return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
    };
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const bool token_here =
            text.compare(i, var.size(), var) == 0
            && (i == 0 || !is_id_start(text[i - 1]))
            && !(i + var.size() < text.size() && is_id_char(text[i + var.size()]));
        if (token_here) {
            out += "(" + value + ")";
            i += var.size() - 1;
            continue;
        }
        out += text[i];
    }
    return out;
}

auto value_of(const algebra::Expr& e, const std::string& var, double value, double& out) -> bool {
    const std::string text = substitute_in_text(e.print(), var, std::to_string(value));
    auto t = algebra::parse(text);
    if (!t) return false;
    auto n = t->evaluate();
    if (!n.ok()) return false;   // pole, or a function outside its domain
    const double v = n.to_real();
    if (!std::isfinite(v)) return false;
    out = v;
    return true;
}

// Second oracle, for inputs in more than one variable: substitute in the TREE
// (a Variable node) and evaluate the constant. The text oracle above cannot do
// this job — it replaces one variable at a time in the printed form, and the
// printer glues `2 * x` into `2x`, so an occurrence that slips through leaves an
// unbound variable and the case is silently dropped. R29 (a minus over a nested
// sum) survived exactly that way: `a - (b - (c - d))` in four variables never
// reached a numeric comparison, while its simplified form had a different value.
auto value_at(const algebra::UExpr& e, const std::map<std::string, int>& env, double& out)
    -> bool {
    auto tree = e->clone();
    for (const auto& [name, v] : env)
        tree = algebra::replace(std::move(tree), name, algebra::parse(std::to_string(v)));
    auto n = tree->evaluate();
    if (!n.ok()) return false;
    const double v = n.to_real();
    if (!std::isfinite(v)) return false;
    out = v;
    return true;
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
        // R27 (ISSUES.md 2026-10-23): a Neg factor nested inside a Mul. The
        // combining pass put the sign into the coefficient and left it in the
        // term as well, so the value came back with the sign squared. These
        // shapes are what the corpus was missing — (x+1)^2*(x-1)^2 reached expand
        // as a polynomial no printed term denotes.
        "x^2 * -(2x)", "-(2x) * x^2", "x^2 * -(2x) + x * -(2x)",
        "x^2 * -(2x) * -(3x)", "x*-(x+1) + 2*x*-(x+1)",
        "(x+1)^2*(x-1)^2", "(x+1)^2*(x-1)^3", "(x+2)^2*(x-2)^2",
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
            in = parse(src);
            if (!in) continue;   // a non-parsing source is not compared
            out = t.fn(in->clone());
            if (!out) continue;  // a refused transform never reaches the comparison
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
    test::check("VP the oracle actually compared the corpus", compared >= 400,   // 39 inputs x 5 transforms x 4 points, minus poles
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
        // Repeated *irreducible* factors (TODO_CAPACIDAD §10): (x^2+1)^2 has no
        // rational roots, so it used to stay as one degree-4 block. The powers
        // must now be peeled apart via gcd(f, f'):
        // x^2+x+2 = 1·(x^2+1) + (x+1)  →  1/(x^2+1) + (x+1)/(x^2+1)^2.
        {"(x^2+x+2)/(x^2+1)^2", "1 / (x^2 + 1) + (x + 1) / (x^4 + 2 * x^2 + 1)"},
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
        auto po = parse(f.src);
        auto pr = parse(got);
        if (po && pr) {
            auto no = po->evaluate();
            auto nr = pr->evaluate();
            if (no.ok() && nr.ok()) {
                const double original = no.to_real();
                const double reparsed = nr.to_real();
                const std::string label = std::string("VP print preserves the value of ") + f.src;
                test::check(label.c_str(), std::fabs(original - reparsed) <= 1e-12,
                            got + ": " + std::to_string(original) + " vs " + std::to_string(reparsed));
            }
        }
    }

    // ── VP-2: signs and nested sums, several variables, structural oracle ─────
    // The shapes below are where a minus is moved around: a minus over a nested
    // sum (R29 — the pass flipped the signs of the outer chunk and left the inner
    // one alone), a minus in front of a factor whose powers were consumed by
    // collect (R30), and a minus nested inside a product (R27). All three changed
    // the value and none was visible in the single-variable corpus above.
    const std::vector<std::string> sign_corpus = {
        "a - (b - (c - d))", "a - ((b - c) - d)", "a - (b - c - d)", "-(a - (b - c))",
        "-(x + (y + z))", "1 - (x + (y + z))", "x - (y - (z - w))",
        "2 - (1 - (1 - (1 - x)))", "x + -(b + c)", "x + -(b - (c - d))",
        "x*-(x+1) + 2*x*-(x+1)", "-(x^2+1)", "-(x^2+1)*2", "-(x^3+x)", "-(x+y)",
        "-(x+1)*(x-1)", "-(x+1)^2", "x*-(2y) + y*-(2x)", "x^2 * -(2x)",
        "(x+1)*(x-1)*(x+2)*(x-2)", "x - (b + c + d)",
    };
    const std::vector<Transform> sign_transforms = {
        {"simplify", simplify},        {"canonicalize", canonicalize},
        {"expand", expand},            {"together", together},
        {"collect", [](UExpr e) { return collect(std::move(e), "x"); }},
        {"factor_terms", [](UExpr e) { return factor_terms(std::move(e), "x"); }},
        {"horner_form", [](UExpr e) { return horner_form(std::move(e), "x"); }},
    };
    const std::vector<std::map<std::string, int>> sign_points = {
        {{"x", 2}, {"y", 3}, {"z", 5}, {"w", 7}, {"a", 11}, {"b", 13}, {"c", 17}, {"d", 19}},
        {{"x", -3}, {"y", 4}, {"z", -1}, {"w", 6}, {"a", -5}, {"b", 2}, {"c", -8}, {"d", 3}},
        {{"x", 7}, {"y", -2}, {"z", 6}, {"w", -4}, {"a", 1}, {"b", -9}, {"c", 4}, {"d", -6}},
    };
    int struct_compared = 0, struct_bad = 0;
    for (const auto& src : sign_corpus) {
        for (const auto& t : sign_transforms) {
            UExpr in, out;
            in = parse(src);
            if (!in) continue;   // a non-parsing source is not compared
            out = t.fn(in->clone());
            if (!out) continue;  // a refused transform never reaches the comparison
            for (const auto& point : sign_points) {
                double a = 0.0, b = 0.0;
                if (!value_at(in, point, a) || !value_at(out, point, b)) continue;
                ++struct_compared;
                if (std::fabs(a - b) <= 1e-9 * std::max(1.0, std::fabs(a))) continue;
                ++struct_bad;
                const std::string label = std::string("VP-2 ") + t.name + " preserves value of " + src;
                test::check(label.c_str(), false,
                            src + " -> " + out->print() + ": " + std::to_string(a) + " vs " + std::to_string(b));
            }
        }
    }
    test::check("VP-2 the structural oracle actually compared the corpus", struct_compared >= 400,
                "compared=" + std::to_string(struct_compared) + " mismatches=" + std::to_string(struct_bad));
    if (struct_bad == 0)
        test::check("VP-2 no transform changed a value", true,
                    std::to_string(struct_compared) + " structural point comparisons");
}

}  // namespace expr_tests
