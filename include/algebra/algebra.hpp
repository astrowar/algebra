#pragma once
// ── Umbrella header — the whole public API in one include ─────────────────────
// README / API_SURFACE.md promise `<algebra/algebra.hpp>` for consumers that do
// not want to pick headers one by one. It forwards the public entry points only:
// the *_detail.hpp / per-tier headers stay out, so the umbrella is a contract,
// not a dump of the internals.
//
// Layer 0: values and the tree
#include <algebra/limits.hpp>
#include <algebra/num_value.hpp>
#include <algebra/rational_number.hpp>
#include <algebra/expr.hpp>
#include <algebra/condition.hpp>
// Layer 1: reading and writing the tree
#include <algebra/canonicalize.hpp>
#include <algebra/derivative.hpp>
#include <algebra/matching.hpp>
#include <algebra/parser.hpp>
#include <algebra/rewrite.hpp>
// Layer 2: semantic analysis
#include <algebra/domain.hpp>
#include <algebra/equality.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_ops.hpp>
#include <algebra/proof_recorder.hpp>
#include <algebra/proof_verify.hpp>
#include <algebra/rational.hpp>
// Layer 3: value-producing transforms
#include <algebra/apart.hpp>
#include <algebra/cancel.hpp>
#include <algebra/coefficient.hpp>
#include <algebra/collect.hpp>
#include <algebra/elementary.hpp>
#include <algebra/expand.hpp>
#include <algebra/factor.hpp>
#include <algebra/factor_terms.hpp>
#include <algebra/formal/formal.hpp>
#include <algebra/manipulation/radical_forms.hpp>
#include <algebra/rules/axioms.hpp>
#include <algebra/rules/axiom_eval.hpp>
#include <algebra/rules/definitions.hpp>
#include <algebra/formula.hpp>
#include <algebra/full_simplify.hpp>
#include <algebra/horner.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/parts.hpp>
#include <algebra/refine.hpp>
#include <algebra/replace.hpp>
#include <algebra/simplify.hpp>
#include <algebra/simplify_checked.hpp>
#include <algebra/simplify_context.hpp>
#include <algebra/simplify_low.hpp>
#include <algebra/solve.hpp>
#include <algebra/systems.hpp>
#include <algebra/together.hpp>
#include <algebra/trig.hpp>
// Layer 4: quantifier elimination
#include <algebra/eliminate.hpp>
