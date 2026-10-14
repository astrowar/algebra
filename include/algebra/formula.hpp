#pragma once
// ── Formula manipulation (umbrella) ────────────────────────────────────────────
// All public formula-manipulation entry points in one include:
//
//   expand()           — distribute products over sums
//   factor()           — algebraic factoring (difference of squares, quadratic)
//   factor_terms()     — extract common monomial factor
//   collect()          — group terms in a common variable
//   together()         — put over common denominator
//   apart()            — partial fraction decomposition
//   cancel_checked()   — cancel common num/den factors with guards
//   horner_form()      — nested multiplication layout
//   coefficient()      — extract coefficient of var^n
//   coefficient_list() — all coefficients in ascending degree
//   is_polynomial()    — check polynomial-ness
//   polynomial_gcd()   — polynomial GCD
//   polynomial_divide()— polynomial long division
//   polynomial_remainder() — polynomial division remainder
//   simplify()         — context-free algebraic rewrite
//   simplify_checked() — simplify + domain guards
//   refine()           — condition-specific simplification
//   full_simplify()    — composite (simplify → trig → simplify)
//   trig_expand()      — expand compound angles
//   trig_reduce()      — reduce to compound form
//   replace()          — variable substitution
//   derivative()       — symbolic differentiation

#include <algebra/apart.hpp>
#include <algebra/cancel.hpp>
#include <algebra/collect.hpp>
#include <algebra/coefficient.hpp>
#include <algebra/expand.hpp>
#include <algebra/factor.hpp>
#include <algebra/factor_terms.hpp>
#include <algebra/full_simplify.hpp>
#include <algebra/horner.hpp>
#include <algebra/polynomial_ops.hpp>
#include <algebra/refine.hpp>
#include <algebra/simplify.hpp>
#include <algebra/simplify_checked.hpp>
#include <algebra/together.hpp>
