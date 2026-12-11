#pragma once
// ── Simplification — term machinery (internal) ────────────────────────────────
// Exact square-root folding and term analysis (degree / key / coefficient) used
// by the combine strategies. Part of the split of the former
// simplify_detail.hpp; include <algebra/simplify.hpp> from user code.
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace simplify {

// Exact square-root folding (perfect squares for Int/Rational; std::sqrt for
// Real); nullopt otherwise.
[[nodiscard]] auto sqrt_fold(const NumValue& v) -> std::optional<NumValue>;

// Square-factor extraction for Int/Rational sqrt arguments: 8 → 2·sqrt(2),
// 18 → 3·sqrt(2); perfect squares fold to the number. nullopt when nothing
// improves (Real arguments are folded numerically by sqrt_fold instead).
[[nodiscard]] auto sqrt_extract(const NumValue& v) -> std::optional<UExpr>;

// A single term in a flattened sum.
struct Term {
    UExpr expr;
};

// ── Term analysis ─────────────────────────────────────────────────────────────

// Degree of a single term (Number → 0, Variable → 1, Pow → exponent,
// Mul → sum of operand degrees). int64: the exponent in the tree is int64, and
// keeping it in an `int` here wrapped x^2147483649 into a negative degree, which
// sorted the largest term last (the R24 shape — see ISSUES.md R24 and
// <algebra/expr/expr_shape.hpp>). Saturates rather than wraps: this value orders
// terms, it is never an index.
std::int64_t degree_of(const Expr& t);

// Canonical key for like-term matching (sorted var:power pairs).
// "x:1|y:2" for x * y^2. The empty string means "pure number" — ONLY
// Number leaves key to it. Non-monomial terms (Add, Sub, Div, functions,
// powers of non-variables, products or negations containing one) key by
// full S-expression, so only structurally identical terms combine and
// composites are never pooled with constants.
std::string term_key(const Expr& t);

// Injective structural key (S-expression) for like-term matching of
// non-monomial terms: like terms are exactly those with identical keys.
std::string skey(const Expr& t);

// Extract numeric coefficient from a term (sign-aware).
NumValue term_coeff(const Expr& t);

// One descent over a term that yields the three things the combine strategies
// each used to read with their own walker (TODO_DUPRICAO §1 lot 5): the numeric
// coefficient (every number factor and every Neg), the non-numeric parts in
// tree order, and the monomial grouping key. A single traversal forces them to
// agree about where a nested Neg lives — the R27/R29/R30 defects were exactly
// those walkers disagreeing on that: a Neg is a coefficient factor and never
// survives into `rest` or `key`. `term_coeff` / `term_key` / `mul_non_num_parts`
// are thin projections of this one result.
struct TermSplit {
    NumValue coeff{NumValue{std::int64_t{1}}};
    std::vector<const Expr*> rest;
    std::string key;   // sorted monomial pieces joined by '|', or "" for a number
};

[[nodiscard]] auto split_term(const Expr& t) -> TermSplit;

// Same single descent, STRUCTURE ONLY: `coeff` and `rest` are filled, `key` is
// left empty (no string is built). This is the projection the combine strategies
// use — like terms are found by comparing structures, not by concatenating text,
// so the core never manipulates strings on this path (2026-12-10 direction).
// `term_key`/`skey` stay in the API for consumers that want a printable key; they
// are no longer what the engine decides on.
[[nodiscard]] auto split_structure(const Expr& t) -> TermSplit;

}  // namespace simplify
}  // namespace detail
} // namespace algebra
