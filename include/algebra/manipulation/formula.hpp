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
//   denest_sqrt()      — sqrtdenest: sqrt(a ± c·sqrt(n)) -> sum/diff of roots
//   rationalize_denominator() — radsimp: conjugate multiplication over surds

#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/collect.hpp>
#include <algebra/manipulation/coefficient.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/factor.hpp>
#include <algebra/manipulation/factor_terms.hpp>
#include <algebra/manipulation/full_simplify.hpp>
#include <algebra/manipulation/horner.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/manipulation/refine.hpp>
#include <algebra/manipulation/radical_forms.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/simplify/simplify_checked.hpp>
#include <algebra/manipulation/together.hpp>
