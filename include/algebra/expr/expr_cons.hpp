#pragma once
// ── Hash-consing (structural interning) for Expr trees ───────────────────────
// Two structurally equal trees (in the sense of structurally_equal) intern to
// the same canonical pointer; equality then costs one pointer comparison.
// This is the foundation SymbolicUtils.jl builds on for O(1) structural
// equality, cheap cycle detection, and shared-structure memory savings.
//
// Contract, in the spirit of the rest of the library:
//   - The hash is ITERATIVE (explicit worklist), like the Expr destructor and
//     clone(): a deep tree must never overflow the stack here.
//   - The hash is CONSISTENT with NumValue::operator== — equal values must
//     hash equal, including across numeric kinds (2 == 2/1 == 2.0). Poison
//     values (bad) are never equal to anything, so they need no consistency;
//     they share a tag and the verification step keeps them distinct.
//   - Interning VERIFIES every hash-bucket candidate with
//     structurally_equal, so a hash collision can never fabricate equality.
//   - Over the node budget, structural_hash refuses (nullopt) and intern
//     returns nullptr: an honest refusal, never a claim about the input.
//     Refusal has exactly two causes: the per-call node budget (ConsOptions)
//     and the table ceiling (core/algebra_config.hpp) — both say "no claim",
//     neither ever merges or drops what it was asked about.
//
// ExprCons owns everything it interns (deep clones); pointers returned by
// intern() stay valid until clear() or destruction of the table. Storage is
// STL-free by design (embedded contract): open-addressed slots + append-only
// node chunks, ceilings configurable in algebra_config.hpp. Sizes live behind
// pointers, so a local table costs nothing until it interns something.
//
// ESP32 contract: single-context by design. There is NO internal
// synchronization — an instance belongs to one caller context (e.g. the
// local table inside one replace_repeated call, or one test thread). Never
// share an ExprCons across threads; give each context its own. The library
// as a whole is lock-free (enforced by tests/check_ownership.sh §4).

#include <algebra/expr/expr.hpp>
#include <algebra/core/algebra_config.hpp>

#include <cstddef>

namespace algebra {

// Node-visit ceiling for one hash computation. A tree above it is refused,
// never hashed with an incomplete claim.
struct ConsOptions {
    long long max_nodes = 1000000;
};

// Refusal sentinel for structural_hash: a tree over the node budget. Distinct
// from every value mix() can produce being irrelevant — the caller never feeds
// it back, it only checks "did the hash refuse". A sentinel instead of
// std::optional keeps <optional> out of this header (P3): interning is the only
// consumer and it needs exactly one bit of information.
inline constexpr std::size_t kHashRefused = ~std::size_t{0};

// Iterative, stack-safe structural hash. kHashRefused above the budget.
[[nodiscard]] auto structural_hash(const Expr& e,
                                   const ConsOptions& opts = {}) -> std::size_t;

// ── ExprCons ──────────────────────────────────────────────────────────────────
// Interning table: structurally equal trees share one canonical node.
class ExprCons {
public:
    ExprCons() = default;
    ~ExprCons();
    // Move transfers ownership (the source ends empty); copy is not meaningful —
    // the canonical pointers would outlive the table that owns their nodes.
    ExprCons(ExprCons&& other) noexcept;
    auto operator=(ExprCons&& other) noexcept -> ExprCons&;
    ExprCons(const ExprCons&) = delete;
    auto operator=(const ExprCons&) -> ExprCons& = delete;

    // Canonical representative of `e`'s structural equivalence class, owned
    // by this table. nullptr when the tree exceeds opts.max_nodes OR the table
    // hit its configured ceiling (refusal, never a fabricated merge).
    [[nodiscard]] auto intern(const Expr& e, const ConsOptions& opts = {})
        -> const Expr*;

    // Number of distinct interned nodes.
    [[nodiscard]] auto size() const -> std::size_t { return size_; }

    // Drops every interned node (and invalidates all previous pointers).
    auto clear() -> void;

private:
    // One open-addressing slot: stored hash + canonical pointer. node == nullptr
    // means EMPTY (interned addresses are never null), so no separate flag.
    struct Slot {
        std::size_t hash = 0;
        const Expr* node = nullptr;
    };

    auto ensure_slots(std::size_t want) -> bool;   // false = ceiling reached
    auto ensure_room() -> bool;
    auto reserve_node() -> UExpr*;
    void reset_to_empty() noexcept;

    Slot*   slots_       = nullptr;
    std::size_t mask_    = 0;          // slot_count - 1 (power of two)
    std::size_t used_    = 0;          // occupied slots (drives growth)
    UExpr** chunks_      = nullptr;    // APPEND-ONLY chunk heads: address stability
    std::size_t chunk_cap_   = 0;
    std::size_t chunk_count_ = 0;
    std::size_t cursor_      = 0;      // nodes filled inside chunks_[chunk_count_-1]
    std::size_t size_        = 0;
};

} // namespace algebra