#pragma once
// ── OBSOLETE: legacy symbolic integration (superseded by Integration Engine v2) ─
// Use <algebra/integration_engine/engine.hpp>; see the note in integration.hpp.
#if !defined(ALGEBRA_ACCEPT_OBSOLETE_INTEGRATION)
#error "algebra/integration/* is obsolete: use <algebra/integration_engine/engine.hpp> (algebra::engine::integrate)."
#endif
// ── Symbolic integration: result types ───────────────────────────────────────
// One-variable indefinite integration over exact real expressions (first
// stage, see docs/archive/Plano_Integracao_Simbolica.md). `integrate()` returns an
// IntegrationResult whose axes are kept deliberately separate:
//
//   Completion   — Complete / Partial / Unevaluated
//   StopReason   — why the run stopped (a budget or an unsupported shape)
//   Validation   — how the returned primitive is certified
//   Coverage     — how much of the original domain the primitive covers
//
// A search failure is never reported as "no elementary primitive exists":
// out-of-fragment inputs come back Unevaluated with an explicit reason, not
// NonElementary.
//
#include <algebra/expr/expr.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Completion ──────────────────────────────────────────────────────────────
enum class IntegrationCompletion {
    Complete,     // d(primitive)/dx == integrand on the declared region
    Partial,      // a primitive P plus unresolved residuals r_i:
                  //   integrand = dP/dx + sum(r_i) on the region
    Unevaluated   // no primitive produced; the integrand is preserved
};

// ── StopReason ──────────────────────────────────────────────────────────────
enum class IntegrationStopReason {
    Finished,             // a normal, justified end
    UnsupportedExpression, // a subexpression is outside the supported fragment
    UnsupportedSemantics,  // a leaf kind this stage refuses (e.g. a Real leaf)
    ResourceLimit,        // a shared budget was exhausted
    ArithmeticOverflow,   // an exact integer/rational overflow (e.g. n+1)
    InvalidContext,       // the context is contradictory
    ValidationInconclusive
};

// ── Validation ──────────────────────────────────────────────────────────────
// Kept distinct on purpose: a rule with explicit preconditions (RuleChecked)
// can yield a valid primitive even when the equality engine is incomplete;
// DerivativeChecked means the candidate's derivative was proven to the
// integrand; Unverified means no independent route confirmed it.
enum class IntegrationValidation {
    RuleChecked,       // an audited rule with explicit preconditions fired
    DerivativeChecked, // dF/dx was proven equal to the integrand
    Unverified
};

// ── Coverage ─────────────────────────────────────────────────────────────────
enum class IntegrationCoverage {
    OriginalDomainCovered, // the primitive is valid on the whole original domain
    ConditionalRegion,     // valid only where the listed conditions hold
    Unresolved            // coverage could not be established
};

// ── ResidualTerm ────────────────────────────────────────────────────────────
// One unresolved part of a Partial result: the integrand is
// d(primitive)/dx + sum(residuals) on the declared region; the residual still
// contains the (unintegrated) integral of `expression`. Kept outside Expr on
// purpose (an `Integral` node is a later stage).
struct ResidualTerm {
    UExpr                        expression;  // owned
    std::string                  variable;    // the integration variable
    std::vector<std::string>     conditions;  // symbolic validity conditions
};

// ── IntegrationUsage ────────────────────────────────────────────────────────
struct IntegrationUsage {
    long long rules_tried     = 0;
    long long rules_fired     = 0;
    long long nodes_generated = 0;
};

// ── IntegrationContext ──────────────────────────────────────────────────────
// Assumptions about the parameters (the other free variables) of the
// integrand. A contradictory context must yield InvalidContext, never a
// vacuous Complete.
struct IntegrationContext {
    std::vector<std::string> assumptions;
    bool contradictory = false;
};

// ── IntegrationOptions ──────────────────────────────────────────────────────
struct IntegrationOptions {
    int max_rule_firings = 1000;   // shared budget across the whole run
    int max_nodes        = 10000;  // preflight ceiling on tree size
    bool trace           = false;
};

// ── IntegrationResult ───────────────────────────────────────────────────────
struct IntegrationResult {
    UExpr                         primitive;             // owned; empty when none
    std::vector<ResidualTerm>     residual_terms;
    std::vector<std::string>     validity_conditions;    // symbolic, e.g. "x != 0"
    IntegrationCoverage           coverage    = IntegrationCoverage::Unresolved;
    IntegrationCompletion         completion  = IntegrationCompletion::Unevaluated;
    IntegrationStopReason         stop_reason = IntegrationStopReason::Finished;
    IntegrationValidation         validation  = IntegrationValidation::Unverified;
    IntegrationUsage              usage{};
    std::string                   diagnostic;
};

} // namespace algebra
