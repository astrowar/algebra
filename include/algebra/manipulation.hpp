#pragma once
// ── Manipulation (umbrella) ────────────────────────────────────────────────────
// Expression manipulation entry points. The implementation is split by
// operation into focused headers:
//
//   simplify.hpp  — simplify() (bottom-up algebraic rewrite)
//   expand.hpp    — expand()   (distribute products over sums, then simplify)
//   replace.hpp   — replace()  (variable substitution)
//   trig.hpp      — trig_expand() / trig_reduce() (fixed trig relation table)
//
// Include this umbrella for all four, or a specific header for one.

#include <algebra/expand.hpp>
#include <algebra/replace.hpp>
#include <algebra/simplify.hpp>
#include <algebra/trig.hpp>
