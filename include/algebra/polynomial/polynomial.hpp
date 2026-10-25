#pragma once
// ── Polynomials — Phase 3 ─────────────────────────────────────────────────────
// Exact polynomial forms (sum of monomials with Rational coefficients) behind
// the equality engine's polynomial tier (ARCHITECTURE.md § Equality engine,
// Phase 3). Split per concern (each header ≤ 200 lines):
//   polynomial.hpp         try_to_polynomial (§5.2 extraction)
//   polynomial_detail.hpp  detail helpers (map keys, monomial degree)
//   polynomial_witness.hpp find_polynomial_witness (§5.5)
#include <algebra/core/limits.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/polynomial/polynomial_detail.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::polynomial {

// Translate an expression into its exact coefficient map. Returns false when
// the expression is outside the polynomial grammar, the coefficient
// arithmetic would overflow, or the map would exceed the bounds (all mean:
// this tier is not applicable — the caller degrades to Unknown, never a
// NotEqual from an aborted expansion, RB-03).
//
// Bounds: `PolyLimits` (from <algebra/core/limits.hpp>) defaults to the library
// ceilings; a non-positive field also means "library default", never "unbounded".
// There is no request path that expands a polynomial without a ceiling; callers
// that need a different bound (the equality tiers, expand()) pass their own.
[[nodiscard]] auto try_to_polynomial(const Expr& e, CoefficientMap& out,
                                     PolyLimits limits = PolyLimits::defaults())
    -> bool;
}  // namespace algebra::detail::polynomial

#include <algebra/polynomial/dense_poly.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/polynomial/polynomial_witness.hpp>
