#pragma once
// ── Polynomial — value witness (Phase 3) ─────────────────────────────────────
// find_polynomial_witness: bounded grid search for a common-domain valuation
// where two polynomial forms differ (Phase_3 §5.5). Split out of
// polynomial.hpp.
#include <algebra/polynomial/polynomial.hpp>

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::polynomial {

// For two distinct coefficient maps, an exact rational valuation at which the
// polynomials evaluate to different values (nullopt: maps equal, or no
// context-admissible, in-range witness was found — incompleteness, never a
// false proof).
//
// `symbol_regions`: symbol → allowed sign region (bit0 = x<0, bit1 = x=0,
// bit2 = x>0, as in EqualityContext::sign_regions); missing symbol =
// unrestricted.
[[nodiscard]] auto find_polynomial_witness(
        const CoefficientMap& pa, const CoefficientMap& pb,
        const std::map<std::string, unsigned>& symbol_regions,
        std::size_t max_degree = 512)
    -> std::optional<Valuation>;

}  // namespace algebra::detail::polynomial
