#pragma once
// ── Equality engine — sign provers (§4d, Phase 5, internal) ──────────────────
// Provable subset of {-, 0, +} as a bitmask (1 = can be negative, 2 = can be
// zero, 4 = can be positive): the smaller the set, the stronger the proof.
// Sound and deliberately incomplete; recursion is depth-bounded.
// Split out of elementary.hpp.
#include <algebra/domain/domain.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

namespace algebra {
// ── 4d. Sign provers ─────────────────────────────────────────────────────────
// Provable subset of {-, 0, +} as a bitmask (1 = can be negative, 2 = can be
// zero, 4 = can be positive): the smaller the set, the stronger the proof.
// Sound and deliberately incomplete; recursion is depth-bounded.

namespace detail {
namespace elementary {

[[nodiscard]] auto sign_of(const Expr& e,
                           const EqualityContext& ctx, int depth = 8)
    -> unsigned;

[[nodiscard]] auto prove_positive(const Expr& e,
                                  const EqualityContext& ctx) -> bool;

[[nodiscard]] auto prove_nonnegative(const Expr& e,
                                     const EqualityContext& ctx) -> bool;

[[nodiscard]] auto prove_nonpositive(const Expr& e,
                                     const EqualityContext& ctx) -> bool;

}  // namespace elementary
}  // namespace detail
}  // namespace algebra
