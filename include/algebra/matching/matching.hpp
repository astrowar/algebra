#pragma once
#include <algebra/expr/expr.hpp>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace algebra {

// ── Structural equality ───────────────────────────────────────────────────────

[[nodiscard]] auto structurally_equal(const Expr& a, const Expr& b) -> bool;

// ── Pattern Matching ──────────────────────────────────────────────────────────
// Structural pattern matching with metavariables.
//
// A metavariable is a variable name listed in `pattern_vars`. During matching,
// metavariables bind to sub-expressions; all other variables must match literally.
//
// Example:
//   expr   = (x+1)^2        →  Pow(Add(x,1), 2)
//   pattern = a^2           →  Pow(a, 2)
//   pattern_vars = {"a"}
//   → matched: a = (x+1)
//
//   expr   = (x+3)(x-4)     →  Mul(Add(x,3), Sub(x,4))
//   pattern = (x+a)*(x-a)   →  Mul(Add(x,a), Sub(x,a))
//   pattern_vars = {"a"}
//   → not matched (a would need to be both 3 and 4)

// Metavariable bindings keyed by SYMBOL ID (TODO_PRIORITARIO.md P4):
// identity is an integer, not a decoded name — no strings cross this API.
using Bindings = std::map<SymbolId, std::shared_ptr<const Expr>>;

// ── Result honesty (spec externa §2.1; TODO_PATTERN_MATCHING_AVANCADO M1) ─────
// A negative verdict and an exhausted budget are DIFFERENT answers: a limit is
// never a mathematically established NO_MATCH. `matched` keeps its historical
// meaning (a witness exists); `outcome` says WHY a non-match is a non-match.
enum class MatchOutcome {
    NoMatch,        // exhaustive search in the selected fragment found nothing
    Matched,        // at least one valid substitution was found
    LimitExceeded,  // node/iteration budget ran out — inconclusive by contract
};

// Stable cause codes for non-decisive outcomes — the core reports a CODE, the
// frontend renders text (TODO_PRIORITARIO.md P4: no std::string in core).
enum class MatchStop {
    None,                  // decisive verdict; no stop
    ExpansionLimit,        // node/iteration budget ran out (limit holds the cap)
    NoStructuralCandidate, // nothing matched even structurally
    GuardRefuted,          // the candidate was refuted by the guard
    GuardUnknownBranch,    // a branch's guard stayed Unknown
    CandidatesSomeUnknown, // some evaluated candidates stayed Unknown
    CandidatesAllRefuted,  // all evaluated candidates were refuted
};

struct MatchResult {
    bool        matched  = false;
    Bindings    bindings;
    // Defaults to NoMatch so every legacy construction site stays well-formed;
    // each engine sets the honest outcome on its way out.
    MatchOutcome outcome = MatchOutcome::NoMatch;
    MatchStop   stop     = MatchStop::None;   // stable code; see MatchStop
    std::int64_t limit   = 0;                 // meaningful when stop == ExpansionLimit
};

[[nodiscard]] auto match(
    const Expr& expr,
    const Expr& pattern,
    const std::set<SymbolId>& pattern_vars
) -> MatchResult;

// Convenience: boolean check without extracting bindings.
[[nodiscard]] auto matches(
    const Expr& expr,
    const Expr& pattern,
    const std::set<SymbolId>& pattern_vars
) -> bool;

} // namespace algebra
