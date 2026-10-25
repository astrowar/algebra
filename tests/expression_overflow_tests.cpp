// Expression tests — NumValue Int overflow safety (Phase A).
// Verifies every Int arithmetic path detects and reports int64 overflow
// instead of undefined behavior. With exceptions disabled the report is a
// poison value (check .ok()); the same paths throw in an exceptions-enabled
// build. Maps to plan E2-01..E2-12.
#include "expression_framework.hpp"

#include <algebra/numeric/num_value.hpp>

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>

namespace expr_tests {

auto run_overflow() -> void {
    using NV = algebra::NumValue;
    constexpr std::int64_t MAX = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t MIN = std::numeric_limits<std::int64_t>::min();

    // An overflowed operation yields a poison value: .ok() is false. These
    // blocks assert on that flag, not on the (meaningless) computed value.
    auto poison = [](const NV& v) -> bool { return !v.ok(); };

    std::cout << "\n== NumValue Int overflow safety ==\n";

    // ── Normal arithmetic (regression: no spurious poison) ──────────────────────
    {
        NV a{100}, b{200};
        TEST_ASSERT((a + b) == NV{300});
        TEST_ASSERT((a - b) == NV{-100});
        TEST_ASSERT((NV{300} / NV{3}) == NV{100});
        TEST_ASSERT((NV{6} * NV{7}) == NV{42});
        TEST_ASSERT((NV{1} * NV{0}) == NV{0});
        TEST_ASSERT((NV{-5} + NV{5}) == NV{0});
        TEST_ASSERT((NV{MAX} - NV{0}) == NV{MAX});
        TEST_ASSERT((NV{MIN} + NV{0}) == NV{MIN});
        test::check("normal int add/sub/mul/div (regression)", true);
    }

    // ── E2-01: addition overflow ─────────────────────────────────────────────
    {
        test::check("E2-01 INT64_MAX + 1 is poison", poison(NV{MAX} + NV{1}));
        test::check("E2-01 INT64_MIN + -1 is poison", poison(NV{MIN} + NV{-1}));
    }

    // ── E2-02: subtraction overflow ───────────────────────────────────────────
    {
        test::check("E2-02 INT64_MIN - 1 is poison", poison(NV{MIN} - NV{1}));
        test::check("E2-02 INT64_MAX - (-1) is poison", poison(NV{MAX} - NV{-1}));
    }

    // ── E2-03: multiplication overflow ────────────────────────────────────────
    {
        test::check("E2-03 INT64_MAX * 2 is poison", poison(NV{MAX} * NV{2}));
        test::check("E2-03 INT64_MIN * 2 is poison", poison(NV{MIN} * NV{2}));
        test::check("E2-03 -2 * INT64_MIN is poison", poison(NV{-2} * NV{MIN}));
    }

    // ── E2-08: negation of INT64_MIN ─────────────────────────────────────────
    {
        test::check("E2-08 negation of INT64_MIN is poison", poison(-NV{MIN}));
        // Normal negation still works
        NV r{-NV{123}};
        TEST_ASSERT(r == NV{-123});
        NV r2{-NV{MIN + 1}};
        // -(MIN+1), not -MIN: negating INT64_MIN is exactly the overflow
        // this file is about.
        TEST_ASSERT(r2 == NV{-(MIN + 1)});
        test::check("normal negation (regression)", true);
    }

    // ── E2-09: division INT64_MIN / -1 ──────────────────────────────────────
    {
        test::check("E2-09 INT64_MIN / -1 is poison", poison(NV{MIN} / NV{-1}));
        // Normal Int/Int still exact
        TEST_ASSERT((NV{10} / NV{2}) == NV{5});
        // Int/Int not divisible promotes to Rational
        TEST_ASSERT((NV{1} / NV{3}).is_rational());
        test::check("normal int division (regression)", true);
    }

    // ── E2-04: division by zero ─────────────────────────────────────────────
    {
        test::check("E2-04 division by zero is poison", poison(NV{5} / NV{0}));
    }

    // ── E2-10: exact/real separation ─────────────────────────────────────────
    {
        NV int_v{42};
        NV real_v{2.5};
        NV sum = int_v + real_v;   // promotes to Real
        TEST_ASSERT(sum.is_real());
        NV prod = int_v * real_v;  // promotes to Real
        TEST_ASSERT(prod.is_real());
        // Exact stays exact
        NV r1{algebra::Rational{1, 2}};
        NV r2{algebra::Rational{1, 3}};
        NV rsum = r1 + r2;
        TEST_ASSERT(rsum.is_rational());
        TEST_ASSERT(!rsum.is_real());
        test::check("E2-10 exact/real kind separation", true);
    }

    // ── compound += propagates the check ──────────────────────────────────────
    {
        NV a{MAX};
        a += NV{1};
        test::check("operator+= overflow yields poison", poison(a));
    }

    std::cout << "  overflow checks complete\n";
}

} // namespace expr_tests
