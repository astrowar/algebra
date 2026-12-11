// Expression tests — square-root extraction of exact numbers (SX series): the
// rational path factorises `n·d` (because sqrt(n/d) = sqrt(n·d)/d), and that product
// is the one place this routine can overflow. Signed wrap is UB *and* it used to be
// silent: `sqrt(7000000000000000000/3)` answered `512·sqrt(9739898400461)/3`, which
// is ~3× away from the real value (ISSUES.md 2026-12-10). The contract now is refusal:
// an extraction whose arithmetic does not fit stays unsimplified rather than becoming
// a different number.
#include "expression_framework.hpp"

#include <iostream>
#include <string>

namespace expr_tests {

auto run_sqrt_extract() -> void {
    using test::expect_simplify;
    std::cout << "\n== Square-root extraction of exact numbers (SX) ==\n";

    // SX-01: n·d exceeds int64 — refuse instead of factorising a wrapped product.
    expect_simplify("sqrt(7000000000000000000/3)", "sqrt(7000000000000000000/3)");
    expect_simplify("sqrt(9223372036854775807/2)", "sqrt(9223372036854775807/2)");

    // SX-02..04: the extraction itself still works, including at the edge that fits.
    expect_simplify("sqrt(8)", "2*sqrt(2)");
    expect_simplify("sqrt(4611686018427387904/2)", "1073741824*sqrt(2)");
    expect_simplify("sqrt(1/4)", "1/2");

    // SX-05: refusals that were already the policy — negatives and non-square roots
    // of an integer stay intact (no silent complex promotion here).
    expect_simplify("sqrt(-4)", "sqrt(-4)");
    expect_simplify("sqrt(7)", "sqrt(7)");
}

}  // namespace expr_tests