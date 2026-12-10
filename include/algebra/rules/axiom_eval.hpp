#pragma once
// ── Literal evaluation and directed expansion by recurrence (Batch B) ────────
// Batch B of TODO_FUNCOES_NAO_INTERPRETADAS.md (plan §4, recorte 6a). The
// registry (rules/axioms.hpp) stores relations declaratively; THIS header is one
// of the point-of-use consumers that derive directed behaviour from them —
// storage stays declarative, execution is derived (DESIGN §4).
//
// Two derivations live here, both built on the existing machinery (Pattern /
// match / Replacement from rewrite/rule.hpp, simplify, N):
//
//   * eval_recurrence — node-driven LITERAL evaluation: f(k) for a literal Int
//     k ≥ 0 unfolds through the functional axioms until it hits a knot, under a
//     firing/depth budget (exceeding a limit is never a mathematical claim —
//     ResourceLimit is reported honestly, like every bounded pipeline);
//   * expand_recurrence — SYMBOLIC directed expansion with an explicit step
//     count: expand(f(x), 2) → x·(x−1)·f(x−2); the symbol never disappears and
//     steps run out mid-way leave the rest folded (honest partial reduction).
//
// Honest-refusal contract (the product, not a detail): arguments outside the
// evaluator's scope — f(-1), f(0.5), symbolic f(x) — stay exactly as they are;
// nothing is "simplified" into a fabricated value, and every refusal carries a
// reason (house convention: err/reason strings, never silence). A domain that
// cannot be VERIFIED for the argument never fires the axiom either: gates refuse
// when membership is unknown, exactly as NonZero/Positive guards do today.
//
// What this module deliberately does NOT do: symbolic induction ∀n∈ℕ₀ (batch
// 6b, registered future work) and premiss-aware equality proving (Batch C —
// check_equality under an EqualityContext carrying these axioms).

#include <algebra/core/limits.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/rewrite/rule.hpp>
#include <algebra/rules/axioms.hpp>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra {

// ── Budgets ───────────────────────────────────────────────────────────────────
struct AxiomEvalBudget {
    // Total axiom firings across all nested unfoldings of one call.
    int max_fires = 1024;
    // Nesting depth of recursive calls (one frame per level, like every
    // recursive pass — clamped to kMaxTransformDepth so the stack ceiling is
    // honoured even where the caller asks for more).
    int max_depth = 200;
};

// Firing ceiling for expand_recurrence's step parameter (same policy as every
// bounded pipeline: clamp, never run away).
inline constexpr int kMaxAxiomExpandSteps = 4096;

// ── Literal evaluation ────────────────────────────────────────────────────────
enum class AxiomEvalStatus {
    Value,         // exact value obtained under the declared domains
    OutOfDomain,   // argument outside the evaluator scope / no axiom's domain holds
    NoAxiom,       // nothing matched structurally, in any declared domain
    ResourceLimit, // firing or depth budget exhausted — partial truth refused
    Overflow,      // closed arithmetic left the representable range (poison)
};

struct AxiomEvalResult {
    AxiomEvalStatus status = AxiomEvalStatus::NoAxiom;
    UExpr           value;        // owned number leaf, only when status == Value
    std::string     reason;       // honest report for every non-Value outcome
    int             fires    = 0; // budget consumed (reported, not assumed free)
    // Ids of the axioms that fired during this evaluation (provenance for
    // consumers like the equality engine's premiss trace — Batch C).
    std::vector<std::string> used;
};

// Evaluates f(k): the argument must be a LITERAL Int ≥ 0 (the 6a recorte — plan
// §4); anything else (f(-1), f(0.5), symbolic f(x)) is refused with a reason and
// the tree is left alone. An axiom fires only when its instantiated domain HOLDS
// for the argument (evaluate_condition-style tri-state over literals: false AND
// unverifiable both refuse to fire). Nested f-calls produced by an instantiation
// unfold recursively under the same budget; the final closed arithmetic folds
// exactly (Int while it fits, Rational promotion — overflow poisons honestly).
[[nodiscard]] auto eval_recurrence(const FunctionAxioms& fa, const Expr& arg,
                                   const AxiomEvalBudget& budget = {})
    -> AxiomEvalResult;

// ── Directed symbolic expansion ───────────────────────────────────────────────
// Rewrites every f(...) occurrence outward through the FIRST axiom whose lhs
// matches it, outermost-first, for at most `steps` firings (clamped into
// [1, kMaxAxiomExpandSteps]). Each instantiated right-hand side is simplified,
// so expand(f(x), 2) lands on x·(x−1)·f(x−2) — the symbol never disappears and
// a steps-exhausted result is a HONEST PARTIAL reduction, never completeness.
// Knot axioms (closed lhs like f(0)) never match a symbolic argument, so they
// simply do not fire here. The identity is claimed WITHIN the axiom's declared
// domain; transporting it into verdicts (premiss trace) is Batch C.
// Always returns a tree: an unchanged clone when nothing applies — callers keep
// the input untouched contract.
[[nodiscard]] auto expand_recurrence(const FunctionAxioms& fa, const Expr& e,
                                     int steps = 1) -> UExpr;

// ── Derived unit quotient (recurrence family, narrow recorte) ────────────────
// From the first functional-shape axiom f(v) = e(v) whose shift f(t+1) reduces
// (after simplify) to q·f(t), derives the quotient rule f(t+1)/f(t) → q(t)
// WITH its guard: DomainGuard{NonZero, f(t)} — a DERIVED premise reported to the
// consumer, cancel_checked style, never silently assumed. Refused (nullopt) when
// no functional-shape axiom exists or the shifted rhs does not carry f(t) as a
// factor (other recurrence families register as future mechanics — DESIGN §2).
struct ShiftQuotient {
    Rule        rule;      // f(t+1)/f(t) → q(t), compiled via make_rule
    DomainGuard guard;     // NonZero(f(t)): the division's price, reported
    std::string axiom_id;  // provenance label of the source axiom
};

[[nodiscard]] auto derive_shift_quotient(const FunctionAxioms& fa)
    -> std::optional<ShiftQuotient>;

} // namespace algebra