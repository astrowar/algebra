#pragma once
// ── Static pool allocator (optional; embedded builds) ──────────────────────────
// When the library is compiled with ALGEBRA_POOL_ALLOC defined (see
// CMake option ALGEBRA_POOL_ALLOC), EVERY operator new/delete in the program —
// the library's unique_ptr<Expr>, and std::string / vector / map / set — is
// served from one fixed-size static buffer instead of the system allocator.
// That is what makes the RAM footprint a hard, known, bounded number on a
// device, and lets the frontend report the real high-water mark.
//
// This header is the *public query surface* only. The operator new/delete
// overrides themselves live in src/memory/pool_alloc.cpp and are compiled into
// the library solely when ALGEBRA_POOL_ALLOC is set, so a normal (desktop)
// build still uses glibc's malloc and the test suite is unaffected.

#include <cstddef>

namespace algebra {

// Call before each command in a request/response (REPL) loop. Collapses the
// whole pool back into a single free block and clears the per-command stats,
// so the high-water mark that follows is the peak live memory of THAT command.
void algebra_pool_reset();

// Peak live bytes since the last reset — the RAM a single command really needs.
[[nodiscard]] long long algebra_peak_heap();

// Live bytes right now (grows/shrinks within a command).
[[nodiscard]] long long algebra_heap_used();

// Total bytes handed out since the last reset (alloc churn; upper bound of
// live for a bump-style workload, equal to live plus what was freed and not
// yet reused).
[[nodiscard]] long long algebra_heap_allocated();

// Number of operator-new calls since the last reset that could NOT be
// satisfied because the pool was too small. A non-zero value means the pool
// must be grown (or the workload split); those commands failed cleanly via the
// sentinel pattern instead of corrupting memory.
[[nodiscard]] long long algebra_heap_overflow();

// Number of operator-new calls since the last reset.
[[nodiscard]] long long algebra_alloc_count();

// Debug (ALGEBRA_POOL_CHECK builds): true iff the pool is a clean,
// non-overlapping partition with consistent block links.
bool algebra_pool_verify();

}  // namespace algebra
