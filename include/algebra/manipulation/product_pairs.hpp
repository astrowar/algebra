#pragma once
// ── Product-pair decomposition (see the umbrella product_pairs.hpp) ──────────
// Enumerate the structural decompositions f = g*h suggested by the expression
// tree, including quotients read as products with a reciprocal (Div(n,d)
// contributes 1/d as a factor) and integer powers split across their base.

#include <algebra/expr/expr.hpp>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace algebra {

// One decomposition candidate: g * h is structurally equal to f whenever
// `verified` is true (simplified printed forms match). Unverified pairs are
// still reported — the flag lets the consumer filter or display them.
struct ProductPair {
    UExpr g;
    UExpr h;
    bool verified = false;
};

// All structural pairs of f, in generation order: splits of f's own multiplicative
// bag first, then factor(f)'s splits when factoring changed the shape, then
// factor_terms' per-variable splits. Unit sides (1) never surface — 1*f asserts
// nothing about f's shape — and neither do bare reciprocals (the redundant
// h*(1/k) wrap). Enumeration is capped at kMaxPairs total; when the cap
// bites (many distinct factors), only earlier pairs survive — the list never
// silently claims completeness for combinatorial monsters. An expression with no
// non-trivial split (an atomic factor, or an irreducible fraction with nothing
// to divide) yields an empty list.
[[nodiscard]] auto product_pairs(const Expr& f) -> std::vector<ProductPair>;

// When f has EXACTLY ONE structural decomposition, that pair IS the answer:
// returned directly, no list-wrapping for the caller to unwrap. Zero pairs
// (nothing to decompose) and two-or-more (genuine ambiguity between valid
// shapes) are both nullopt — ambiguity is a fact about the expression, never
// an error, so this stays an optional rather than picking a favourite.
[[nodiscard]] auto only_product_pair(const Expr& f) -> std::optional<ProductPair>;
[[nodiscard]] auto product_pairs(const Expr& f) -> std::vector<ProductPair>;

inline constexpr int kMaxPairs = 4096;

} // namespace algebra