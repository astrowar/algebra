#pragma once
// ── Symbolic integration (public umbrella) ──────────────────────────────────
// One-variable indefinite integration over exact real expressions.
//
// integrate(integrand, variable, context, options) -> IntegrationResult
//
// The integrand is borrowed and never mutated; every expression the result
// returns is owned by the IntegrationResult. The result's Completion /
// StopReason / Validation / Coverage axes are independent: a search failure
// is an Unevaluated result with an explicit reason, never a claim that no
// elementary primitive exists.
//
// First-stage scope (Plano_Integracao_Simbolica.md): exact leaves only (Real
// leaves are refused), the polynomial MVP (IN-01..IN-07) and the elementary
// affine table (IN-08..IN-15), plus honest out-of-fragment failures. The
// rational backend, inner-derivative substitution, and integration by parts
// are later stages.
//
#include <algebra/integration/integration_types.hpp>

#include <string_view>

namespace algebra {

// Module gating (ESP32 size): the integration module is ~25% of the library
// and is a leaf — nothing else in the tree calls integrate(). Building with
// -DALGEBRA_WITH_INTEGRATION=OFF drops the module's sources and this
// declaration; ALGEBRA_NO_INTEGRATION is the visible marker (propagated
// PUBLIC by CMake, so drivers and tests can #ifndef it too).
#ifndef ALGEBRA_NO_INTEGRATION

// Integrate `integrand` with respect to `variable`. Other free variables are
// treated as parameters constant in `variable`. `context.assumptions` may
// carry symbolic conditions on those parameters; `context.contradictory`
// forces InvalidContext (never a vacuous Complete).
[[nodiscard]] auto integrate(const Expr& integrand, std::string_view variable,
                            const IntegrationContext& context,
                            const IntegrationOptions& options = {})
    -> IntegrationResult;

#endif  // ALGEBRA_NO_INTEGRATION

} // namespace algebra
