// Expression tests — simplify_low: the cheap structural pass that `expand` runs
// before `simplify` (signs out, factors merged, like terms joined).
//
// The pass is pinned by printed shape, the way `expand` is — the complaint that
// made it necessary is a printed one: a sum whose like powers sit in separate
// signed chunks. Shape alone is not enough, so every pinned form is also
// compared numerically against its input: this pass moves signs around, and
// signs are exactly where R27 and R29 broke the value.
#include "expression_framework.hpp"

#include <algebra/core/limits.hpp>
#include <algebra/simplify/simplify_low.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace expr_tests {

namespace {

// Shape assertion: prints exactly `expected`, ignoring the spaces the printer
// inserts (same leniency as expect_simplify/expect_expand).
auto expect_low(const char* input, const char* expected) -> void {
    using namespace algebra;
    auto squash = [](std::string s) {
        s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
        return s;
    };
    const std::string out = simplify_low(parse(input))->print();
    if (squash(out) != squash(expected)) {
        std::cerr << "FAIL: low(" << input << ") = " << out
                  << " (expected: " << expected << ")\n";
        ++test::g_failures;
    }
}

// Oracle: substitute the variables structurally (a Variable node, never a text
// edit — printing renders `2 * x` as `2x`, and an edit that misses one `x`
// quietly evaluates a different expression) and evaluate the constant.
auto value_at(const algebra::UExpr& e, const std::map<std::string, int>& env,
              double& out) -> bool {
    using namespace algebra;
    auto tree = e->clone();
    for (const auto& [name, v] : env)
        tree = replace(std::move(tree), name, parse(std::to_string(v)));
    try {
        const auto n = tree->evaluate();
        out = n.to_real();
        return std::isfinite(out);
    } catch (const std::exception&) {
        return false;   // pole, or a function outside its domain: skip the point
    }
}

}  // namespace

auto run_simplify_low() -> void {
    using namespace algebra;
    std::cout << "\n== simplify_low (a minus moves out of a product) ==\n";
    expect_low("x * -(2x)", "-2 * x^2");
    expect_low("-(2x) * x^2", "-2 * x^3");
    expect_low("x*-(2y) + y*-(2x)", "-4 * (x * y)");
    expect_low("-x * -x", "x^2");
    expect_low("-(-x)", "x");
    expect_low("-(-x + y)", "x - y");
    expect_low("-(x^2)", "-x^2");
    // A sign cannot be folded into a quotient or buried in a factor: it sits on
    // the outside of whatever the combiner refused to merge.
    expect_low("2 * -(x/3)", "-(2 * (x / 3))");
    expect_low("x * -(a+b)", "-(x * (a + b))");
    expect_low("-(a+b)*(c+d)", "-((a + b) * (c + d))");
    expect_low("x*(-(y)) * (-z)", "x * y * z");

    std::cout << "\n== simplify_low (a minus over a nested sum, R29) ==\n";
    // Each of these used to leave a chunk of the sum intact (or hand it to the
    // like-term pass with two signs on one term), which changed the value.
    expect_low("-(a - (b - c))", "-a + b - c");
    expect_low("a - (b - (c - d))", "a - b + c - d");
    expect_low("a - ((b - c) - d)", "a - b + c + d");
    expect_low("-(x + (y + z))", "-x - y - z");
    expect_low("-(2 + (3 - x))", "x - 5");
    expect_low("3 - (x - 1) - (x - 1)", "-2x + 5");
    expect_low("1 - (x + (y + z))", "-x - y - z + 1");

    std::cout << "\n== simplify_low (factors and like terms merge) ==\n";
    expect_low("x * x^2", "x^3");
    expect_low("x * x * x^2", "x^4");
    expect_low("2 * x * 3 * x^2", "6 * x^3");
    expect_low("x^2 * x^3 * y * y", "x^5 * y^2");
    expect_low("x^2 * x^-2", "1");
    expect_low("x^2 + x^2 + x^2", "3 * x^2");
    expect_low("3x - x", "2x");
    expect_low("a + b - a", "b");
    expect_low("sin(x) + sin(x)", "2 * sin(x)");
    // The complaint `expand` produced: like powers in separate signed chunks.
    expect_low("x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2", "x^4 + 3 * x^2 + 4");
    // A product is not distributed here — that stays `expand`'s job.
    expect_low("(x+1)*(x-1)*(x+2)*(x-2)", "(x + 1) * (x - 1) * (x + 2) * (x - 2)");
    // What the pass is for, end to end, is pinned in the expand section
    // (expression_expand_tests.cpp, "signs moved out, like terms merged").

    std::cout << "\n== simplify_low (it stops where a simplifier would start) ==\n";
    // Not a simplifier: no cancellation across a Div, no rewrite of a function,
    // no identity/constant folding outside a sum, no assumption used. These
    // are the shapes `simplify` (or `full_simplify`) owns; here they must come
    // back untouched.
    expect_low("(x+1)/(x+1)", "(x + 1) / (x + 1)");
    expect_low("x^3 / x", "x^3 / x");
    expect_low("1/(x+1) + 1/(x-1)", "1 / (x + 1) + 1 / (x - 1)");
    expect_low("x/2 + x/3", "x / 2 + x / 3");
    expect_low("exp(x)*exp(-x)", "exp(x) * exp(-x)");
    expect_low("sin(x)/cos(x)", "sin(x) / cos(x)");
    expect_low("sin(2x)", "sin(2x)");
    expect_low("sqrt(8)", "sqrt(8)");
    expect_low("log(x^2)", "log(x^2)");
    expect_low("fact(5)", "5!");
    expect_low("x^0", "x^0");
    expect_low("0 * (1/x)", "0 * (1 / x)");
    expect_low("(x+1)^2 - (x-1)^2", "(x + 1)^2 - (x - 1)^2");

    std::cout << "\n== simplify_low (value preservation and idempotence) ==\n";
    // Generic points, one per variable, plus a negative point: the corpus above
    // plus a few shapes that only differ in where a sign sits.
    const char* corpus[] = {
        "x * -(2x)", "-(2x) * x^2", "x*-(2y) + y*-(2x)", "-(a - (b - c))",
        "a - (b - (c - d))", "a - ((b - c) - d)", "-(x + (y + z))", "-(2 + (3 - x))",
        "3 - (x - 1) - (x - 1)", "x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2", "(x+1)*(x-1)",
        "-(x+1)*(x-1)", "x * -(a+b)", "2 * -(x/3)", "x/2 + x/3", "(x+1)/(x+1)",
        "sin(x) + sin(x)", "x^2 * x^3 * y * y", "1 - (x + (y + z))", "(x+y)^2*(x-y)^2",
    };
    const std::vector<std::map<std::string, int>> points = {
        {{"x", 2}, {"y", 3}, {"a", 5}, {"b", 7}, {"c", 11}, {"d", 13}, {"z", 17}},
        {{"x", -3}, {"y", 4}, {"a", -6}, {"b", 2}, {"c", -1}, {"d", 9}, {"z", -5}},
        {{"x", 7}, {"y", -2}, {"a", 1}, {"b", -8}, {"c", 3}, {"d", -4}, {"z", 6}},
    };
    int compared = 0, mismatches = 0;
    for (const char* text : corpus) {
        for (const auto& point : points) {
            const auto in = parse(text);
            const auto out = simplify_low(parse(text));
            double lhs = 0.0, rhs = 0.0;
            if (!value_at(in, point, lhs) || !value_at(out, point, rhs)) continue;
            ++compared;
            if (std::abs(lhs - rhs) > 1e-9 * (1.0 + std::abs(lhs))) {
                ++mismatches;
                std::cerr << "FAIL: low changes the value of " << text << ": " << lhs
                          << " -> " << rhs << '\n';
            }
        }
    }
    test::check("SL low keeps the value at every usable point", mismatches == 0,
                std::to_string(compared) + " point comparisons");
    // A gate that compared nothing would pass the line above; the count is the
    // proof that the oracle ran on the corpus.
    test::check("SL the oracle actually compared the corpus", compared >= 55,
                "compared=" + std::to_string(compared) + " mismatches=" + std::to_string(mismatches));

    // One pass is enough: the pass leaves no work of its own behind.
    int unstable = 0;
    for (const char* text : corpus) {
        const auto once = simplify_low(parse(text))->print();
        const auto twice = simplify_low(parse(once))->print();
        if (once != twice) {
            ++unstable;
            std::cerr << "FAIL: low is not idempotent on " << text << ": " << once
                      << " -> " << twice << '\n';
        }
    }
    test::check("SL low is idempotent on the corpus", unstable == 0,
                std::to_string(unstable) + " unstable of " + std::to_string(std::size(corpus)));

    // Over-deep input is refused (returned untouched), not walked into.
    {
        const int over = kMaxTransformDepth + 200;
        UExpr deep = parse("x");
        for (int i = 0; i < over; ++i)
            deep = Expr::add(parse("1"), std::move(deep));
        const int depth0 = deep->depth();
        test::check("SL low leaves an over-ceiling tree alone",
                    simplify_low(std::move(deep))->depth() == depth0,
                    "depth=" + std::to_string(depth0));
    }
}

}  // namespace expr_tests
