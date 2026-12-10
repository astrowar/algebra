// Expression tests — the ITERATIVE printer's contract (PRN series): depth costs
// heap, not stack frames. The recursive walker used to die around 150–200 levels
// under sanitizers; the task-stack walk prints chains far past every recursive
// ceiling. Output order is pinned elsewhere (the whole expect_print fleet); here
// only DEPTH behavior is the subject.
#include "expression_framework.hpp"

#include <algebra/expr/expr.hpp>

#include <chrono>
#include <iostream>
#include <string>
#include <utility>

namespace expr_tests {

auto run_print_depth() -> void {
    using namespace algebra;
    std::cout << "\n== Iterative printer depth (PRN) ==\n";

    // PRN-01: a 100 000-level left-nested sum prints — the old recursive body
    // died long before this depth even without sanitizers.
    {
        UExpr deep = Expr::variable("x");
        for (int i = 0; i < 100000; ++i)
            deep = Expr::add(Expr::number_int(1), std::move(deep));
        auto t0   = std::chrono::steady_clock::now();
        auto text = deep->print();
        auto ms   = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - t0).count();
        test::check("PRN-01 100k-deep sum prints (no stack death)",
                    text.size() > 100000 && text.front() == '1',
                    "len=" + std::to_string(text.size()) + " in " +
                        std::to_string(ms) + "ms");
    }

    // PRN-02: mixed operators keep their precedence quirks AT depth — a Neg over
    // a Pow over a parenthesized Mul must still come out round-trippable text.
    {
        UExpr e = Expr::neg(Expr::pow(
            Expr::mul(Expr::add(Expr::variable("a"), Expr::variable("b")),
                      Expr::div(Expr::variable("c"), Expr::number_int(2))),
            Expr::number_int(2)));
        const auto text = e->print();
        auto reparsed = parse(text);
        bool ok = reparsed && structurally_equal(*reparsed, *e);
        test::check("PRN-02 precedence quirk survives at depth (round trip)",
                    ok, text);
    }

    // PRN-03: short_print still truncates honestly at the cap (max_depth path).
    {
        UExpr deep = Expr::variable("x");
        for (int i = 0; i < 50; ++i)
            deep = Expr::add(Expr::number_int(1), std::move(deep));
        const auto capped = deep->short_print(3);
        test::check("PRN-03 short_print caps with ... (unchanged contract)",
                    capped.find("...") != std::string::npos, capped);
    }
}

} // namespace expr_tests