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
//
// ExprCons owns everything it interns (deep clones); pointers returned by
// intern() stay valid until clear() or destruction of the table.
//
// ESP32 contract: single-context by design. There is NO internal
// synchronization — an instance belongs to one caller context (e.g. the
// local table inside one replace_repeated call, or one test thread). Never
// share an ExprCons across threads; give each context its own. The library
// as a whole is lock-free (enforced by tests/check_ownership.sh §4).

#include <algebra/expr/expr.hpp>

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

namespace algebra {

// Node-visit ceiling for one hash computation. A tree above it is refused,
// never hashed with an incomplete claim.
struct ConsOptions {
    long long max_nodes = 1000000;
};

// Iterative, stack-safe structural hash. nullopt above the budget.
[[nodiscard]] auto structural_hash(const Expr& e,
                                   const ConsOptions& opts = {})
    -> std::optional<std::size_t>;

// ── ExprCons ──────────────────────────────────────────────────────────────────
// Interning table: structurally equal trees share one canonical node.
class ExprCons {
public:
    // Canonical representative of `e`'s structural equivalence class, owned
    // by this table. nullptr when the tree exceeds opts.max_nodes (refusal).
    [[nodiscard]] auto intern(const Expr& e, const ConsOptions& opts = {})
        -> const Expr*;

    // Number of distinct interned nodes.
    [[nodiscard]] auto size() const -> std::size_t { return size_; }

    // Drops every interned node (and invalidates all previous pointers).
    auto clear() -> void;

private:
    // hash -> verified-distinct candidates (a collision keeps both).
    std::unordered_map<std::size_t, std::vector<const Expr*>> table_;
    // Ownership of the clones (vector moves unique_ptrs, not Exprs, so the
    // interned addresses stay stable across growth).
    std::vector<UExpr> nodes_;
    std::size_t        size_ = 0;
};

} // namespace algebra