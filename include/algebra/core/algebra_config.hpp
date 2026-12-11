#pragma once
// ── THE memory & usage configuration hub ──────────────────────────────────────
// Every environment-tunable ceiling lives HERE, in ONE file, so a deployment
// (ESP32 bare target ↔ dev host ↔ big server) re-sizes the whole library by
// overriding -D macros at configure time instead of hunting through headers.
// Everything is a compile-time constant: zero runtime cost, zero dynamic
// behavior change, and every consumer keeps its "refusal, never fabrication"
// contract when a ceiling is hit.
//
// Typical profiles:
//   ESP32 (small):  -DALGEBRA_SYMBOL_SLOT_BITS=11 -DALGEBRA_NAME_BLOCK_COUNT=8
//                   plus -DALGEBRA_POOL_SIZE=65536 and ALGEBRA_EMBEDDED=ON
//   Dev host:       defaults below (~1 MB static footprint, lazy-committed)
//   Big server:     -DALGEBRA_SYMBOL_SLOT_BITS=20 -DALGEBRA_NAME_BLOCK_COUNT=512
//   Tiny/symbolic:  -DALGEBRA_SYMBOL_CAPACITY=64 -DALGEBRA_SYMBOL_SLOT_BITS=7
//                   -DALGEBRA_NAME_BLOCK_COUNT=4 -DALGEBRA_NAME_BLOCK_SIZE=1024
//                   -> the whole registry shrinks from ~1.05 MiB to ~7 KiB
//                      (CMake spelling: -DALGEBRA_TINY_REGISTRY=ON)
//
// Related files that are NOT here (different kind of knob, same philosophy):
//   - work/recursion ceilings of the transform pipelines -> core/limits.hpp
//     (parser nesting, expand/simplify budgets — mathematical policy, not
//     environment memory);
//   - the operator-new pool -> memory/pool_alloc.hpp + CMake ALGEBRA_POOL_SIZE
//     (routes through THIS file's note when embedded).
#include <cstddef>
#include <cstdint>

namespace algebra {
namespace config {

// ── Symbol registry (expr/symbol_store.hpp) ───────────────────────────────────
// Hash-table slots for name <-> id interning. Powers of two; load factor must
// stay <= ~0.61 for linear probing to stay short. Each slot costs ~12 bytes.
#ifndef ALGEBRA_SYMBOL_SLOT_BITS
#  define ALGEBRA_SYMBOL_SLOT_BITS 15u   // 32768 slots ≈ 384 KiB
#endif

// Name TEXT arena: fixed blocks, bump-allocated, never freed. Exhaustion is a
// REFUSAL (intern returns kNoSymbol), never growth or truncation.
#ifndef ALGEBRA_NAME_BLOCK_COUNT
#  define ALGEBRA_NAME_BLOCK_COUNT 64u   // worst case 64 * 4 KiB = 256 KiB
#endif
#ifndef ALGEBRA_NAME_BLOCK_SIZE
#  define ALGEBRA_NAME_BLOCK_SIZE 4096u
#endif

// Exact ceiling on how many DISTINCT names may be interned at once. Zero means
// "derive from the slot count" (the default rule keeps the linear-probing load
// factor <= ~0.61). A non-zero value is an OVERRIDE for deployments that want a
// deliberate, symbolic budget rather than a derived one -- it costs nothing in
// bytes (by_id only ever holds `capacity + 1` entries), but pick the slots so the
// table can still hold them at that load factor:
//   capacity 64  -> SLOT_BITS >= 7   (128 slots, load 0.50)
//   capacity 256 -> SLOT_BITS >= 9   (512 slots, load 0.50)
// Past the ceiling intern() REFUSES (kNoSymbol), same contract as every other
// limit here: no recycling, no truncation, no fabrication.
#ifndef ALGEBRA_SYMBOL_CAPACITY
#  define ALGEBRA_SYMBOL_CAPACITY 0u
#endif

// Identifier length ceiling (NUL excluded). Longer names are parse errors.
#ifndef ALGEBRA_MAX_SYMBOL_LEN
#  define ALGEBRA_MAX_SYMBOL_LEN 31
#endif

inline constexpr std::uint32_t kSymbolSlotCount = 1u << ALGEBRA_SYMBOL_SLOT_BITS;
inline constexpr std::uint32_t kSymbolSlotMask = kSymbolSlotCount - 1u;
inline constexpr std::size_t kNameBlockCount = ALGEBRA_NAME_BLOCK_COUNT;
inline constexpr std::size_t kNameBlockSize = ALGEBRA_NAME_BLOCK_SIZE;
inline constexpr std::size_t kMaxSymbolLen = ALGEBRA_MAX_SYMBOL_LEN;
// 0 = no explicit budget; the effective ceiling is picked just below.
inline constexpr std::uint32_t kSymbolCapacityOverride = ALGEBRA_SYMBOL_CAPACITY;
// Effective interned-symbol ceiling: the deployment's budget when given, otherwise the
// derived rule that keeps the linear-probing load factor <= ~0.61.
inline constexpr std::uint32_t kSymbolCapacity =
    kSymbolCapacityOverride != 0u
        ? kSymbolCapacityOverride
        : static_cast<std::uint32_t>((kSymbolSlotCount * 3u) / 5u);

// ── Hash-consing table (expr/expr_cons.hpp) ─────────────────────────────────
// ExprCons owns the clones it interns, so its storage is per-instance and heap
// side (the symbol registry is process-wide and can afford static blocks; a
// local `ExprCons cons;` in a rewrite pass cannot). Ceilings below, same rule:
// exhaustion REFUSES (intern returns nullptr — "no claim made"), never fabricates.
//
//   initial slots : grown by doubling while the load factor stays under ~0.75;
//   max slots     : hard ceiling — past it intern refuses instead of growing;
//   chunk nodes   : node arena granularity; chunks are APPEND-ONLY, which is what
//                   keeps every interned address stable for the table's lifetime.
#ifndef ALGEBRA_CONS_SLOT_BITS
#  define ALGEBRA_CONS_SLOT_BITS 12u    // 4096 slots x 16 B = 64 KiB on first use
#endif
#ifndef ALGEBRA_CONS_MAX_SLOT_BITS
#  define ALGEBRA_CONS_MAX_SLOT_BITS 18u // 262144 slots ≈ 4 MiB worst case
#endif
#ifndef ALGEBRA_CONS_CHUNK_NODES
#  define ALGEBRA_CONS_CHUNK_NODES 128u
#endif

inline constexpr std::size_t kConsInitialSlots = std::size_t{1} << ALGEBRA_CONS_SLOT_BITS;
inline constexpr std::size_t kConsMaxSlots = std::size_t{1} << ALGEBRA_CONS_MAX_SLOT_BITS;
inline constexpr std::size_t kConsChunkNodes = ALGEBRA_CONS_CHUNK_NODES;
// Nodes the table can ever hold: one slot each at most, bounded by the ceiling.
inline constexpr std::size_t kConsMaxNodes = kConsMaxSlots;

}  // namespace config

// Re-exported at namespace scope for the existing public surface.
using config::kMaxSymbolLen;

}  // namespace algebra