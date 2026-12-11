// Expression tests — the structural key contract (KEY series): `skey()` is an
// equality proof, not a label. Three decisions read it as such — `a/a → 1`,
// fraction merging by denominator, and "are these two elementary arguments the same
// subtree?" — so a non-injective encoding turns into a WRONG ANSWER, not a slow one.
//
// History (ISSUES.md 2026-12-10): the encoding emitted bare variable names next to
// "n"+num_key numbers and concatenated Apply children without separators or arity,
// so `n5` shared the key of `5` and `fsinx` the key of `sin(x)`. Measured damage:
// `5/n5` → 1, `fsinx/sin(x)` → 1, `1/fsinx + 5/sin(x)` → `6/fsinx`,
// `sin(fsinx) - sin(sin(x))` → 0, `2^fsinx / 2^sin(x)` → 1. Every row below is one
// of those, pinned so the class cannot come back.
#include "expression_framework.hpp"

#include <algebra/simplify/simplify_term.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace expr_tests {

auto run_keys() -> void {
    using namespace algebra;
    using namespace algebra;
    using test::check;
    using test::expect_simplify;
    using test::fail;
    std::cout << "\n== Structural keys are injective (KEY) ==\n";

    // KEY-01..06: the collision families. None of these may collapse; each is a
    // value-changing simplification the old key allowed.
    expect_simplify("fsinx/sin(x)", "fsinx/sin(x)");
    expect_simplify("5/n5", "5/n5");
    expect_simplify("1/fsinx + 5/sin(x)", "1/fsinx + 5/sin(x)");
    expect_simplify("sin(fsinx) - sin(sin(x))", "sin(fsinx) - sin(sin(x))");
    expect_simplify("cos(fsinx) + cos(sin(x))", "cos(fsinx) + cos(sin(x))");
    expect_simplify("2^fsinx / 2^sin(x)", "2^fsinx / 2^sin(x)");

    // KEY-07..10: the key stays an equality proof — real identities still cancel.
    // Disabling the rule instead of fixing the key would pass KEY-01..06 and lose
    // these four, which is why both halves live in one section.
    expect_simplify("n5/n5", "1");
    expect_simplify("sin(x)/sin(x)", "1");
    expect_simplify("sqrt(2)/sqrt(2)", "1");
    expect_simplify("(x+y)/(x+y)", "1");

    // KEY-11..: injectivity checked directly, on the pairs that used to collide plus
    // a few neighbouring shapes. Equal key ⇔ equal tree, in both directions.
    const std::vector<std::pair<const char*, const char*>> pairs = {
        {"n5", "5"}, {"n1", "1"}, {"2", "n2"},       // number vs look-alike variable
        {"fsinx", "sin(x)"}, {"fx", "f(x)"},         // apply vs look-alike variable
        {"fxy", "y(x)"}, {"xy", "x*y"}, {"x1", "x^1"},
        {"sin(x)", "sin(y)"}, {"sqrt(x)", "sqrt(y)"},
        {"x+y", "y+x"},                             // different trees, different keys
    };
    for (const auto& [a, b] : pairs) {
        auto ea = parse(a);
        auto eb = parse(b);
        if (!ea || !eb) {
            fail(std::string("KEY parse ") + a + " / " + b, "parser refused");
            continue;
        }
        const bool same_tree = structurally_equal(*ea, *eb);
        const bool same_key = detail::simplify::skey(*ea) == detail::simplify::skey(*eb);
        check(std::string("KEY ") + a + " vs " + b, same_key == same_tree,
              same_key ? "keys agree but the trees differ"
                       : "keys differ but the trees are equal");
    }

    // KEY-23: the shape the arity field exists to keep unique — nested applies of
    // the same function must still cancel when their arguments really are equal.
    expect_simplify("sqrt(x*y)/sqrt(x*y)", "1");
    expect_simplify("sin(x+y)/sin(x+y)", "1");
}

}  // namespace expr_tests