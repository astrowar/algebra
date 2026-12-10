#pragma once
// ── Rational functions — Phase 4 (umbrella) ───────────────────────────────────
// Exact (numerator, denominator) polynomial pairs behind the equality
// engine's rational tier (ARCHITECTURE.md §"Equality engine"; API.md
// Part II — Rational functions). Split per
// concern (each header ≤ 200 lines):
//   rational_form.hpp      RationalForm + internal helpers
//   rational_extract.hpp   try_to_rational_form (§4.1 extraction)
//   rational_witness.hpp   common_domain_nonempty + value witnesses
//
// Domain guards are NOT part of the rational form: they stay with the
// original tree, where analyze_domain reads them, so no transformation here
// can erase an original-domain exclusion (§3.3).
#include <algebra/rational/rational_form.hpp>
#include <algebra/rational/rational_extract.hpp>
#include <algebra/rational/rational_witness.hpp>
