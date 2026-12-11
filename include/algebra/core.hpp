#pragma once
// ── CORE umbrella — everything a program needs WITHOUT text I/O ─────────────────────
// Include this and link ONLY `algebra_core` on a bare target (ESP32): every value type,
// the expression tree, the transforms (simplify/expand/factor/derivative/equality/solve/
// systems/trig/eliminate) and the SYMBOL STORE that owns names (interning, id <-> name,
// decode through name_of) are here. Nothing in this header reaches the parser or the
// report layer, so no iostream/stdio device coupling enters the TU either: output is a
// caller buffer (Expr::print returns std::string built over detail::text::Sink; numeric
// formatting uses snprintf into memory).
//
// Text IN  (parse, make_axiom_from_text, simplify(e, assumptions), refine) and text OUT
// (report/explain) live in <algebra/algebra.hpp>, which is core + frontend. On an ESP32
// those are the serial port / I2C / screen side of the design -- the application's job,
// not the library's.
// ── Umbrella header — the whole public API in one include ─────────────────────
// README / API_SURFACE.md promise `<algebra/algebra.hpp>` for consumers that do
// not want to pick headers one by one. It forwards the public entry points only:
// the *_detail.hpp / per-tier headers stay out, so the umbrella is a contract,
// not a dump of the internals.
//
// Layer 0: values and the tree
#include <algebra/core/limits.hpp>
#include <algebra/core/status.hpp>
#include <algebra/numeric/num_value.hpp>
#include <algebra/numeric/rational_number.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/condition/condition.hpp>
// Layer 1: reading and writing the tree
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/rewrite/replace.hpp>
// Layer 2: semantic analysis
#include <algebra/domain/domain.hpp>
#include <algebra/equality/equality.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/proof/proof_recorder.hpp>
#include <algebra/proof/proof_verify.hpp>
#include <algebra/rational/rational.hpp>
// Layer 3: value-producing transforms
#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/coefficient.hpp>
#include <algebra/manipulation/collect.hpp>
#include <algebra/elementary/elementary.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/factor.hpp>
#include <algebra/manipulation/factor_terms.hpp>
#include <algebra/formal/formal.hpp>
#include <algebra/manipulation/radical_forms.hpp>
#include <algebra/rules/axioms.hpp>
#include <algebra/rules/axiom_eval.hpp>
#include <algebra/rules/definitions.hpp>
#include <algebra/manipulation/formula.hpp>
#include <algebra/manipulation/full_simplify.hpp>
#include <algebra/manipulation/horner.hpp>
#include <algebra/manipulation/manipulation.hpp>
#include <algebra/manipulation/parts.hpp>
#include <algebra/manipulation/replace.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/simplify/simplify_checked.hpp>
#include <algebra/simplify/simplify_context.hpp>
#include <algebra/simplify/simplify_low.hpp>
#include <algebra/solve/solve.hpp>
#include <algebra/systems/systems.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/trig/trig.hpp>
// Layer 4: quantifier elimination
#include <algebra/eliminate/eliminate.hpp>
