#pragma once
// ── Apart: partial fraction decomposition ─────────────────────────────────────
// apart(1/(x*(x+1))) → 1/x - 1/(x+1)
//
// Full general algorithm:
//   1. Extract (num, den) via try_to_rational_form.
//   2. Factor den into irreducible linear + quadratic factors over Q.
//   3. Set up partial fraction ansatz terms for each factor's powers.
//   4. Solve the resulting linear system over Q (Gaussian elimination).
//   5. Build the result as a sum of (numerator_poly / factor^power) terms.
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/rational/rational_extract.hpp>

#include <cstdint>
#include <numeric>
#include <vector>

namespace algebra {
namespace detail {
namespace apart {

using polynomial::CoefficientMap;
using polynomial::Monomial;

// The variable these helpers work on is an IDENTITY (SymbolId), never a name: the
// coefficient maps are keyed by id, so nothing here decodes or interns text (P4). A
// kNoSymbol matches no variable — it reads as "not univariate in anything".

// Find all rational roots of a univariate polynomial (rational root theorem).
[[nodiscard]] auto rational_roots(const CoefficientMap& poly, SymbolId var)
    -> std::vector<Rational>;

// Divide a univariate polynomial by (x - r); return the quotient.
// Returns an empty map if (x - r) is not a factor.
[[nodiscard]] auto divide_by_linear(CoefficientMap poly,
                                    Rational r, SymbolId var)
    -> CoefficientMap;

// Factor a polynomial into linear factors + a remaining part.
struct FactorInfo {
    CoefficientMap poly;
    std::int64_t multiplicity;
    Rational lead_coeff;
};

[[nodiscard]] auto factor_univariate(CoefficientMap poly, SymbolId var)
    -> std::vector<FactorInfo>;

// Solve A * x = b. A may be rectangular (rows >= cols).
// Returns nullopt if inconsistent or singular.
[[nodiscard]] auto solve_linear_system(std::vector<std::vector<Rational>> A,
                                       std::vector<Rational> b)
    -> std::optional<std::vector<Rational>>;

// Get degree of a monic factor in var.
[[nodiscard]] auto factor_degree(const CoefficientMap& f, SymbolId var)
    -> int;

}  // namespace apart
}  // namespace detail

// ── Public API ─────────────────────────────────────────────────────────────────

[[nodiscard]] auto apart(UExpr e) -> UExpr;

}  // namespace algebra
