#pragma once
// ── Manipulation (umbrella) ────────────────────────────────────────────────────
// Expression manipulation entry points. The implementation is split by
// operation into focused headers:
//
//   simplify.hpp       — simplify() (bottom-up algebraic rewrite)
//   simplify_checked.hpp — simplify_checked() (domain-aware variant)
//   expand.hpp         — expand()   (distribute products over sums)
//   collect.hpp        — collect()  (group terms in a common variable)
//   factor.hpp         — factor()   (difference of squares, quadratic factoring)
//   factor_terms.hpp   — factor_terms() (common monomial factor extraction)
//   together.hpp       — together() (common denominator)
//   apart.hpp          — apart()    (partial fraction decomposition)
//   cancel.hpp         — cancel_checked() (cancel with domain guards)
//   horner.hpp         — horner_form() (nested multiplication layout)
//   coefficient.hpp    — coefficient(), coefficient_list(), is_polynomial()
//   polynomial_ops.hpp — polynomial_gcd(), polynomial_divide(), remainder()
//   refine.hpp         — refine() (condition-specific simplification)
//   full_simplify.hpp  — full_simplify() (composite pipeline)
//   replace.hpp        — replace()  (variable substitution)
//   trig.hpp           — trig_expand() / trig_reduce()
//
// Include this umbrella for all, or a specific header for one.
// For the full formula-manipulation API (including derivative), see
// <algebra/formula.hpp>.

#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/collect.hpp>
#include <algebra/manipulation/coefficient.hpp>
#include <algebra/eliminate/eliminate.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/factor.hpp>
#include <algebra/manipulation/factor_terms.hpp>
#include <algebra/manipulation/full_simplify.hpp>
#include <algebra/manipulation/horner.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/manipulation/refine.hpp>
#include <algebra/manipulation/replace.hpp>
#include <algebra/rewrite/rewrite.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/simplify/simplify_checked.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/trig/trig.hpp>
