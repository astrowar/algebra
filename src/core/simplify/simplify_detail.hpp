#pragma once
// ── Simplification — internal machinery (umbrella) ───────────────────────────
// Split per concern (each header ≤ 200 lines):
//   simplify_term.hpp        exact sqrt fold + term analysis (degree/key/coeff)
//   simplify_flatten.hpp     Add/Sub/Neg tree flattening
//   simplify_combine.hpp     like-term combining strategies
//   simplify_pi.hpp          pi-multiple matching + exact sin/cos/tan tables
//   simplify_elementary.hpp  elementary folds + Pythagorean identity
// Internal: include <algebra/simplify.hpp>.
#include <algebra/simplify/simplify_term.hpp>
#include <algebra/simplify/simplify_flatten.hpp>
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_pi.hpp>
#include <algebra/simplify/simplify_elementary.hpp>
