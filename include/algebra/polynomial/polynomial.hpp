#pragma once
// ── Polynomials — Phase 3 ─────────────────────────────────────────────────────
// Exact polynomial forms (sum of monomials with Rational coefficients)
// behind the equality engine's polynomial tier
// (Phase_3_Polynomial_Equality.md). Split per concern (each header ≤ 200
// lines):
//   polynomial.hpp         try_to_polynomial (§5.2 extraction)
//   polynomial_detail.hpp  detail helpers (map keys, monomial degree)
//   polynomial_witness.hpp find_polynomial_witness (§5.5)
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
// NotEqual from an aborted expansion, RB-03). Bounds: 0 = unbounded.
[[nodiscard]] auto try_to_polynomial(const Expr& e, CoefficientMap& out,
                                     int max_monomials = 0, int max_degree = 0)
    -> bool;
}  // namespace algebra::detail::polynomial

#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/polynomial/polynomial_witness.hpp>
