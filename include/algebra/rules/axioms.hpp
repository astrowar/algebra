#pragma once
// ── Declarative axiom registry (uninterpreted user functions) ─────────────────
// Batch A of TODO_FUNCOES_NAO_INTERPRETADAS.md. An Axiom is a mathematical
// RELATION with an explicit quantifier domain: lhs ≡ rhs for every value
// satisfying `domain`. Free variables of lhs/rhs are UNIVERSALLY quantified
// over that domain; an axiom without a domain is refused — consistency verdicts
// are meaningless without one (DESIGN_FUNCOES_NAO_INTERPRETADAS.md §5.1: the same
// recurrence is contradictory over ℝ and perfectly consistent over ℤ⁺).
//
// Storage is declarative — AST trees plus a parsed Condition, never executable
// rule form. Directed rewrites derived from these axioms (literal recurrence
// evaluation, equality-context premisses) are generated at point of use by the
// Batch B/C consumers; this header holds only the data and its validation.
//
// Verdict mapping (DESIGN §3): there is no parallel truth system — contradictions
// are DETECTED here by comparing same-LHS right-hand sides through the existing
// equality engine (a decisive NotEqual is a conflict; Equal redundancy and
// Unknown inconclusiveness both report nothing).

#include <algebra/condition/condition.hpp>
#include <algebra/expr/expr.hpp>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra {

struct Axiom {
    std::string id;   // provenance label ("A1") carried into conflict reports
    UExpr lhs;        // pattern side, e.g. f(x)
    UExpr rhs;        // value side,  e.g. x*f(x-1)
    UCond domain;     // quantifier-domain predicate, e.g. "x > 0"
};

using AxiomSet = std::vector<Axiom>;

// Builds and validates one axiom. Refused (nullopt) on: null trees, a null or
// constant-false domain (an axiom scoped to no value proves nothing and would
// poison every consumer), or an empty id (reports cite ids).
[[nodiscard]] auto make_axiom(std::string id, UExpr lhs, UExpr rhs, UCond domain)
    -> std::optional<Axiom>;

// Construction-boundary convenience mirroring parse(): source text for the two
// sides and the domain, parsed through parse()/parse_condition(). Refused when
// any side fails to parse or make_axiom vetoes the bundle. `err` receives the
// reason (house convention), optional.
[[nodiscard]] auto make_axiom_from_text(const std::string& id, const std::string& lhs_src,
                                        const std::string& rhs_src,
                                        const std::string& domain_src,
                                        std::string* err = nullptr)
    -> std::optional<Axiom>;

// Function-scoped bundle: the axioms attached to ONE uninterpreted function.
struct FunctionAxioms {
    std::string name;
    AxiomSet axioms;
};

// True when the registry already owns `name` (built-ins are vetoed here exactly
// as define_function vetoes them — the funclib table is the single owner of
// built-in knowledge; a shadowing axiom would fork it).
[[nodiscard]] auto axiom_name_vetoed(const std::string& name) -> bool;

// Deep clone helpers (Expr/Condition are move-only): value semantics for
// consumers that must COPY bundles — e.g. EqualityContext carries axioms while
// staying a value type. nullopt only on null parts (validated input never hits
// it); the failure degrades to "dropped premiss", which weakens provability,
// never soundness.
[[nodiscard]] auto clone_axiom(const Axiom& a) -> std::optional<Axiom>;
[[nodiscard]] auto clone_axiom_bundle(const FunctionAxioms& fa)
    -> std::optional<FunctionAxioms>;

// Builds the bundle. Refused (nullopt) on: an empty/vetoed name, an empty set,
// or any null axiom inside. The set order is preserved for report stability.
[[nodiscard]] auto declare_axioms(const std::string& name, std::vector<Axiom> axs)
    -> std::optional<FunctionAxioms>;

// ── Contradiction detection (Batch A scope: same-LHS pairs) ───────────────────
struct ConflictReport {
    // Id pairs whose right-hand sides the equality engine decisively refutes
    // ("A1" vs "A2"): jointly they cannot hold. Equal right-hand sides are
    // redundancy, Unknown is inconclusiveness — neither is reported.
    std::vector<std::pair<std::string, std::string>> pairs;
    // false when the pair scan hit kMaxAxiomCompare cap: an incomplete scan
    // never claims "no conflicts".
    bool complete = true;
};

inline constexpr std::size_t kMaxAxiomCompare = 64;

// Compares every pair of axioms sharing a structurally equal LHS through the
// equality engine's conservative default context; decisive NotEqual ⇒ conflict.
// Full premiss-aware proving (instantiating a functional axiom at a knot, e.g.
// f(x)=x·f(x−1) ⊢ f(0)=0 colliding with f(0)=1) is Batch C/D territory — this
// report compares what the axioms ASSERT directly, and says so.
[[nodiscard]] auto find_axiom_conflicts(const AxiomSet& axs) -> ConflictReport;

} // namespace algebra