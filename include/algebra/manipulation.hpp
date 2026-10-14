#pragma once
// ── Manipulation (umbrella) ────────────────────────────────────────────────────
// Expression manipulation entry points. The implementation is split by
// operation into focused headers:
//
//   simplify.hpp  — simplify() (bottom-up algebraic rewrite)
//   expand.hpp    — expand()   (distribute products over sums, then simplify)
//   collect.hpp   — collect()  (group terms in a common variable)
//   factor.hpp    — factor()   (difference of squares, quadratic factoring)
//   replace.hpp   — replace()  (variable substitution)
//   trig.hpp      — trig_expand() / trig_reduce() (fixed trig relation table)
//
// Include this umbrella for all six, or a specific header for one.

#include <algebra/collect.hpp>
#include <algebra/expand.hpp>
#include <algebra/factor.hpp>
#include <algebra/replace.hpp>
#include <algebra/simplify.hpp>
#include <algebra/trig.hpp>
