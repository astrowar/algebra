#pragma once
// ── Product-pair decomposition (see the umbrella product_pairs.hpp) ──────────
// Enumerate the structural decompositions f = g*h suggested by the expression
// tree, including quotients read as products with a reciprocal (Div(n,d)
// contributes 1/d as a factor) and integer powers split across their base.

#include <algebra/core/generator.hpp>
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

// Lazy stream of all structural pairs of f, in generation order: splits of f's
// own multiplicative bag first, then factor(f)'s splits when factoring changed
// the shape, then factor_terms' per-variable splits. Unit sides (1) never
// surface — 1*f asserts nothing about f's shape — and neither do bare
// reciprocals (the redundant h*(1/k) wrap).
//
// The stream is a C++20 coroutine: each pass runs ONLY while the consumer keeps
// iterating, so an early break skips every remaining pair AND the later passes
// — the expensive factor()/factor_terms work never happens at all when an
// earlier pair answers. Range-for and early return work unchanged.
// Enumeration is capped at kMaxPairs per pass; when the cap bites (many
// distinct factors), only earlier pairs survive — the stream never silently
// claims completeness for combinatorial monsters. An expression with no
// non-trivial split (an atomic factor, or an irreducible fraction with nothing
// to divide) yields an empty stream.
[[nodiscard]] auto product_pairs(const Expr& f) -> lazy::generator<ProductPair>;

// Drain helper for callers that need the concrete list (tests, demos, tools):
// identical contents and order to iterating the generator to completion.
[[nodiscard]] auto collect_product_pairs(const Expr& f) -> std::vector<ProductPair>;

// When f has EXACTLY ONE structural decomposition, that pair IS the answer:
// returned directly, no list-wrapping for the caller to unwrap. Zero pairs
// (nothing to decompose) and two-or-more (genuine ambiguity between valid
// shapes) are both nullopt — ambiguity is a fact about the expression, never
// an error, so this stays an optional rather than picking a favourite.
// Lazy by construction: iteration stops the moment a SECOND pair surfaces, so
// answering "exactly one?" never pays for enumerating and verifying the rest.
[[nodiscard]] auto only_product_pair(const Expr& f) -> std::optional<ProductPair>;

inline constexpr int kMaxPairs = 4096;

} // namespace algebra