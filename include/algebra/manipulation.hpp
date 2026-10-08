#pragma once
// ── Manipulation (umbrella) ────────────────────────────────────────────────────
// Expression manipulation entry points. The implementation is split by
// operation into focused headers:
//
//   simplify.hpp  — simplify() (bottom-up algebraic rewrite)
//   expand.hpp    — expand()   (distribute products over sums, then simplify)
//   replace.hpp   — replace()  (variable substitution)
//
// Include this umbrella for all three, or a specific header for one.

#include <algebra/expand.hpp>
#include <algebra/replace.hpp>
#include <algebra/simplify.hpp>
