#pragma once
// ── The shared test harness ─────────────────────────────────────────────────
// The single reporting layer for the whole suite (both the `algebra_tests`
// and equality binaries include this). Every test in the tree reports through
// exactly one of the primitives below, so there is exactly one place that
// emits a failure line and exactly one counter it increments:
//
//   check(label, ok, info)   a pass/fail gate — the workhorse
//   fail(label, info)        the single failure choke point check() funnels to
//   defer(label, reason)     a known-unsupported case: reported, never counted
//   expect_print(...)        the "parse → run op → compare printed form" helper
//   TEST_ASSERT(cond)        an always-live assertion (survives -DNDEBUG)
//
// The per-domain `expect_*` helpers (expression_framework.hpp,
// equality_framework.hpp) are thin layers on top of these; they run their
// operation and then report through the same primitives, so a failing check
// always looks the same no matter which file it comes from.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

#if defined(ALGEBRA_POOL_ALLOC)
#include <algebra/memory/pool_alloc.hpp>
#endif

namespace test {

// RAM measurement (opt-in via ALGEBRA_RAM_MEASURE, pool builds only): the
// allocator tracks a high-water mark of live bytes since the last reset. We
// reset after every report, so the mark read here is the peak of the single
// operation that just ran — attributed to that operation's label.
#if defined(ALGEBRA_RAM_MEASURE) && defined(ALGEBRA_POOL_ALLOC)
#include <cstdio>
inline auto ram_note(const char* label) -> void {
    long long pk = algebra::algebra_peak_heap();
    std::fprintf(stderr, "RAMTEST %lld %s\n", pk / 1024, label);
    algebra::algebra_pool_reset();
}
#else
inline auto ram_note(const char*) -> void {}
#endif

// One failure counter; both test mains exit non-zero iff this is nonzero.
// (DEFERRED cases are tracked separately and do NOT count as failures.)
inline int g_failures = 0;
inline int g_deferred = 0;
// Pass counter — mirrors the failure one so every verdict line emitted by the
// harness (ok:/FAIL:/DEFERRED:) is accounted for in the final summary below.
inline int g_passes = 0;

// The single failure choke point. One format, one counter:
//   FAIL: label — info
inline auto fail(std::string_view label, const std::string& info = "") -> void {
    ram_note(label.data());
    std::cerr << "FAIL: " << label << (info.empty() ? "" : " — " + info) << "\n";
    ++g_failures;
}

// A pass/fail gate. Pass:  "  ok: label".  Fail: routes through fail().
inline auto check(std::string_view label, bool ok,
                 const std::string& info = "") -> void {
    if (!ok)
        fail(label, info);
    else {
        ram_note(label.data());
        ++g_passes;
        std::cout << "  ok: " << label << "\n";
    }
}

// A known-unsupported case. Reported so it is visible, but never counted as a
// failure:  "  DEFERRED: label — reason".
inline auto defer(std::string_view label,
                 const std::string& reason = "") -> void {
    std::cout << "  DEFERRED: " << label << (reason.empty() ? "" : " — " + reason)
              << "\n";
    ++g_deferred;
}

// The uniform section banner:  "== Name =="
inline auto section(std::string_view name) -> void {
    std::cout << "\n== " << name << " ==\n";
}

// ── stress gating ────────────────────────────────────────────────────────────────
// Some rows are expensive by construction (degree-29 expansions, nine-fold by-parts
// recursions, multi-family combinations). They belong in the suite — a slow path
// that silently stops running is how regressions ship — but not in every quick run.
// Set ALGEBRA_STRESS=1 to execute them; otherwise they report through defer() so
// the omission stays visible and counted instead of quietly vanishing.
inline auto stress_mode() -> bool {
    static const bool on = [] {
        const char* v = std::getenv("ALGEBRA_STRESS");
        return v && v[0] && v[0] != '0';
    }();
    return on;
}

// True when a row tagged with `level` should run now: only "stress" and
// "combined" are the heavy tier, everything else runs unconditionally.
inline auto level_enabled(std::string_view level) -> bool {
    return stress_mode() || (level != "stress" && level != "combined");
}

// Whitespace-insensitive comparison of two printed forms (the printer's spaces
// carry no meaning). Public so the domain helpers can share one notion.
inline auto squash(std::string s) -> std::string {
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
    return s;
}

inline auto forms_equal(const std::string& a, const std::string& b) -> bool {
    return squash(a) == squash(b);
}

// The "parse → run op → compare the printed form" workhorse. Compares two
// printed forms, whitespace-insensitively; on a match it prints
//   ok: label → actual
// and otherwise funnels the mismatch through fail(). Returns whether the two
// forms matched, so a caller can still apply a looser (structural) fallback.
inline auto expect_print(std::string_view label, std::string actual,
                         std::string expected) -> bool {
    bool ok = forms_equal(actual, expected);
    if (ok) {
        ++g_passes;
        std::cout << "  ok: " << label << " → " << actual << "\n";
    } else
        fail(label, actual + " (expected " + expected + ")");
    return ok;
}

// The uniform suite finale: one banner, three counters, one exit code. Every
// main ends here so a run always closes with the same shape of summary —
// no section may invent its own "all … passed" farewell line.
[[nodiscard]] inline auto suite_summary(std::string_view name) -> int {
    std::cout << "\n== Suite summary: " << name << " ==\n"
              << "  passed:   " << g_passes << "\n"
              << "  failed:   " << g_failures << "\n"
              << "  deferred: " << g_deferred << "\n";
    return g_failures == 0 ? 0 : 1;
}

// An assertion that stays live under -DNDEBUG (Release / RelWithDebInfo add
// -DNDEBUG, which would silence a plain assert() in CI while it still costs
// nothing to run). Reports through the same counter as check().
inline auto require_true(bool cond, const char* text, const char* file,
                         int line) -> void {
    if (!cond)
        fail(std::string("assertion `") + text + "` at " + file + ":" +
             std::to_string(line));
}

}  // namespace test

#define TEST_ASSERT(cond) \
    ::test::require_true(static_cast<bool>(cond), #cond, __FILE__, __LINE__)
