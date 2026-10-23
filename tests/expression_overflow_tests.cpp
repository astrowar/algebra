// Expression tests — NumValue Int overflow safety (Phase A).
// Verifies every Int arithmetic path detects and reports int64 overflow
// instead of undefined behavior. Maps to plan E2-01..E2-12.
#include "expression_framework.hpp"

#include <algebra/numeric/num_value.hpp>

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace expr_tests {

auto run_overflow() -> void {
    using NV = algebra::NumValue;
    constexpr std::int64_t MAX = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t MIN = std::numeric_limits<std::int64_t>::min();

    // The arithmetic operators are [[nodiscard]] on purpose; these blocks assert
    // on the *throw*, not on the value, so the computed value goes to a sink.
    auto sink = [](const NV&) -> void {};

    std::cout << "\n== NumValue Int overflow safety ==\n";

    // ── Normal arithmetic (regression: no spurious throws) ──────────────────────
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
        bool threw = false;
        try { sink(NV{MAX} + NV{1}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-01 INT64_MAX + 1 throws", threw);
    }
    {
        bool threw = false;
        try { sink(NV{MIN} + NV{-1}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-01 INT64_MIN + -1 throws", threw);
    }

    // ── E2-02: subtraction overflow ───────────────────────────────────────────
    {
        bool threw = false;
        try { sink(NV{MIN} - NV{1}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-02 INT64_MIN - 1 throws", threw);
    }
    {
        bool threw = false;
        try { sink(NV{MAX} - NV{-1}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-02 INT64_MAX - (-1) throws", threw);
    }

    // ── E2-03: multiplication overflow ────────────────────────────────────────
    {
        bool threw = false;
        try { sink(NV{MAX} * NV{2}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-03 INT64_MAX * 2 throws", threw);
    }
    {
        bool threw = false;
        try { sink(NV{MIN} * NV{2}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-03 INT64_MIN * 2 throws", threw);
    }
    {
        bool threw = false;
        try { sink(NV{-2} * NV{MIN}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-03 -2 * INT64_MIN throws", threw);
    }

    // ── E2-08: negation of INT64_MIN ─────────────────────────────────────────
    {
        bool threw = false;
        try { sink(-NV{MIN}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-08 negation of INT64_MIN throws", threw);
    }
    {
        // Normal negation still works
        NV r{-NV{123}};
        TEST_ASSERT(r == NV{-123});
        NV r2{-NV{MIN + 1}};
        // -(MIN+1), not -MIN: negating INT64_MIN is exactly the overflow
        // this file is about, and would be UB in the test itself.
        TEST_ASSERT(r2 == NV{-(MIN + 1)});
        test::check("normal negation (regression)", true);
    }

    // ── E2-09: division INT64_MIN / -1 ──────────────────────────────────────
    {
        bool threw = false;
        try { sink(NV{MIN} / NV{-1}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("E2-09 INT64_MIN / -1 throws", threw);
    }
    {
        // Normal Int/Int still exact
        TEST_ASSERT((NV{10} / NV{2}) == NV{5});
        // Int/Int not divisible promotes to Rational
        TEST_ASSERT((NV{1} / NV{3}).is_rational());
        test::check("normal int division (regression)", true);
    }

    // ── E2-04: division by zero ─────────────────────────────────────────────
    {
        bool threw = false;
        try { sink(NV{5} / NV{0}); }
        catch (const std::runtime_error&) { threw = true; }
        test::check("E2-04 division by zero throws", threw);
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

    // ── compound += propagates check ──────────────────────────────────────────
    {
        NV a{MAX};
        bool threw = false;
        try { sink(a += NV{1}); }
        catch (const std::overflow_error&) { threw = true; }
        test::check("operator+= overflow propagates", threw);
    }

    std::cout << "  overflow checks complete\n";
}

} // namespace expr_tests
