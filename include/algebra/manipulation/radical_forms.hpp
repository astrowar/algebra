#pragma once
// ── Radical forms: nested-radical denesting and denominator rationalization ──
// The public counterparts of SymPy's `sqrtdenest` and `radsimp`, kept to the
// exact-rational class where both identities close by construction — nothing
// is ever fabricated, unsupported shapes decline honestly (empty stream /
// unchanged input + reason).
//
//   denest_sqrt()            sqrt(a ± c·sqrt(n)) -> sqrt(p) ± sqrt(q), the
//                            principal (non-negative) form; a generator, so
//                            multi-branch answers stay possible without an
//                            API change when symbolic arguments land.
//   rationalize_denominator() num/(a + c·sqrt(n)) -> surd-free denominator
//                            (conjugate multiplication); deterministic, so a
//                            plain optional-returning function, not a stream.
//
// House rules honoured: no exceptions cross these entry points; every value-
// producing entry checks Expr::too_deep(); results are owned UExpr trees built
// from the same static factories the rest of the library uses.

#include <algebra/core/generator.hpp>
#include <algebra/expr/expr.hpp>

#include <optional>
#include <string>

namespace algebra {

// sqrtdenest equivalent over exact rationals. Accepts sqrt(X) whose content X
// matches a ± c·sqrt(n) with a, c, n exact rational numbers (c signed, n >= 0;
// the constant term may be absent, e.g. sqrt(3 - 2*sqrt(2))). Denesting exists
// exactly when the quadratic p+q = a, 4pq = c^2·n has non-negative rational
// roots, i.e. a^2 − c^2·n is a perfect rational square r^2: the answer is
// sqrt((a+r)/2) ± sign(c)·sqrt((a−r)/2), which squares back to X by identity —
// correctness is structural, never sampled. Perfect-square pieces fold to
// numbers (sqrt(7 − 4·sqrt(3)) -> 2 − sqrt(3)); anything else (symbolic
// content, non-perfect discriminant, complex branches) yields an EMPTY stream,
// the honest "no denest found in this class".
//
// Generator contract: each iteration hands over one candidate expression owned
// by the coroutine — take it with std::move or clone() it before advancing.
// Like every generator in this library, denest_sqrt reads its input LAZILY and
// only holds a reference: the referenced Expr must outlive the iteration
// (keep the parsed tree in a named variable; never pass a temporary).
// Today the supported class admits at most one principal candidate per input;
// the stream shape is deliberate so branch/assumption variants (the reason
// sqrtdenest is a multi-answer concept upstream) can appear later without
// breaking callers. Consumers that only want the principal answer should use
// denest_sqrt_first().
[[nodiscard]] auto denest_sqrt(const Expr& e) -> lazy::generator<UExpr>;

// Convenience over the generator: the principal (first) candidate, cloned for
// the caller, or nullopt when nothing denests. Stops iterating at the first
// answer — remaining candidates are never computed.
[[nodiscard]] inline auto denest_sqrt_first(const Expr& e) -> std::optional<UExpr> {
    auto gen = denest_sqrt(e);
    for (auto&& cand : gen) {
        if (cand) return cand->clone();
        break;
    }
    return std::nullopt;
}

// radsimp equivalent: multiply top and bottom of a fraction by the conjugate
// of a surd denominator, leaving an exact rational denominator. Supported
// shapes (exact rational a, c, n; n >= 0):
//
//   m/(a + c·sqrt(n))  ->  (m·a − c·m·sqrt(n)) / (a^2 − c^2·n)   [a^2 ≠ c^2·n]
//   m/(c·sqrt(n))      ->  (m·sqrt(n)) / (c·n)
//
// The norm identity (a + c√n)(a − c√n) = a^2 − c^2·n closes in Rational
// arithmetic, so the result is correct by construction; the numerator keeps
// its surd (that is the point of the transformation) and no automatic cleanup
// runs — pipe the result through simplify()/together() when a canonical form
// is wanted. Deterministic single answer: any other input (non-fraction,
// denominator without a recognised surd, zero-norm denominator such as
// sqrt(2) − sqrt(2)) returns the input unchanged; when `err` is non-null it
// receives the reason. Depth-guarded like every public entry point.
[[nodiscard]] auto rationalize_denominator(const Expr& e, std::string* err = nullptr) -> UExpr;

} // namespace algebra