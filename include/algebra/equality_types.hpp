#pragma once
// ── Equality engine — context / options / result types (§1–§3) ───────────────
// The query context (mathematical facts), the behavioral options (policy,
// proof tier, resource limits), and the typed result. Split out of
// equality.hpp; the tier internals include this directly instead of relying
// on include order.
#include <algebra/domain.hpp>
#include <algebra/expr.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {
// ── 1. Context: mathematical facts ────────────────────────────────────────────

enum class ArithmeticSemantics {
    Exact,        // algebraic laws (AC, cancellation) valid
    IEEE754,      // machine double: no reassociation, no real-number identities
    BoundedInt    // reserved: checked integer arithmetic
};

enum class BaseDomain { Integers, Rationals, Reals /*, Complex — reserved */ };

// Closed constraint set — small enough for a sound consistency check with a
// sign-region intersection; richer predicates go in `assumptions`.
enum class Constraint {
    Real, Integer,          // domain-of-value facts (no sign restriction)
    Positive, Negative, Zero,
    NonNegative, NonPositive, NonZero
};

struct EqualityContext {
    ArithmeticSemantics arithmetic = ArithmeticSemantics::Exact;
    BaseDomain base_domain = BaseDomain::Reals;
    std::map<std::string, std::vector<Constraint>> symbols;
    FunctionRegistry functions = default_function_registry();  // builtin functions (Phase 5)
    std::vector<DomainGuard> assumptions;             // rich universe predicates (e.g. x != 1)

    // Sign regions a constraint permits: bit0 = x<0, bit1 = x=0, bit2 = x>0.
    [[nodiscard]] static constexpr auto sign_regions(Constraint c) -> unsigned {
        constexpr unsigned NEG = 1u, ZERO = 2u, POS = 4u;
        switch (c) {
            case Constraint::Positive:    return POS;
            case Constraint::Negative:    return NEG;
            case Constraint::Zero:        return ZERO;
            case Constraint::NonNegative: return ZERO | POS;
            case Constraint::NonPositive: return ZERO | NEG;
            case Constraint::NonZero:     return NEG | POS;
            case Constraint::Real:
            case Constraint::Integer:     return NEG | ZERO | POS;
        }
        return NEG | ZERO | POS;
    }

    // PL-04: empty string = consistent; otherwise a diagnostic naming the
    // first symbol whose assumptions admit no valuation.
    [[nodiscard]] auto validate() const -> std::string {
        constexpr unsigned ALL = 1u | 2u | 4u;
        for (const auto& [sym, constraints] : symbols) {
            unsigned allowed = ALL;
            for (auto c : constraints) allowed &= sign_regions(c);
            if (allowed == 0u)
                return "symbol '" + sym + "' has contradictory assumptions";
        }
        return {};
    }

    // Reproducibility: results record which context produced them. Stable
    // within a process (Phase 1); a named-context registry is the upgrade
    // path for cross-run identity.
    [[nodiscard]] auto id() const -> std::size_t {
        std::ostringstream os;
        os << static_cast<int>(arithmetic) << '/' << static_cast<int>(base_domain);
        for (const auto& [sym, cs] : symbols) {
            os << '|' << sym;
            for (auto c : cs) os << ':' << static_cast<int>(c);
        }
        for (const auto& [name, sem] : functions)
            os << '#' << name << (sem.pure ? 'p' : 'i')
               << static_cast<int>(sem.arg_requirement);
        for (const auto& g : assumptions) os << '@' << g.key();
        return std::hash<std::string>{}(os.str());
    }
};

// ── 2. Options: query behavior ────────────────────────────────────────────────

enum class DomainPolicy { SameDomain, CommonDomain };  // SameDomain = default

// Upper bound on proof effort, NOT a set: enabling a tier never weakens
// soundness, disabling one can only turn provable → Unknown, never
// false → true.
enum class ProofTier {
    StructuralOnly,
    Canonical,
    Polynomial,   // Phase 3: exact coefficient maps
    Rational,     // Phase 4: rational functions (exact cross products)
    Rewrite       // Phase 5: elementary identities (elementary.hpp)
};

[[nodiscard]] constexpr auto tier_at_least(ProofTier t, ProofTier min) -> bool {
    return static_cast<int>(t) >= static_cast<int>(min);
}

struct ResourceLimits {
    int max_ast_nodes = 10000;
    int max_rewrite_steps = 1000;   // Phase 5
    int max_search_states = 1000;   // Phase 5
    int max_recursion_depth = 256;
    int max_poly_monomials = 4096;  // Phase 4: per-coefficient-map size bound
    int max_poly_degree = 512;      // Phase 4: total-degree bound
};

// Phase 6A: stable machine-readable cause codes for Unknown verdicts (§18).
// Tests and UIs branch on the code, not on diagnostic substrings. None iff
// the verdict is decisive (Equal/NotEqual).
enum class UnknownReason {
    None,                     // status != Unknown
    InvalidContext,           // contradictory context (PL-04)
    UnsupportedSemantics,     // IEEE-754 gate (CT-03) or a Real leaf in an exact tier
    UnsupportedExpression,    // outside the grammar of the enabled tiers
    UnprovenDomain,           // domain equivalence / non-emptiness unresolved (PL-10)
    UnprovenSideCondition,    // reserved (Phase 6B): rewrite side condition unproved
    EmptyDomain,              // undefined everywhere: no comparison domain exists
    InsufficientProofMethods, // enabled tiers exhausted without a decision
    ResourceLimit,            // a budget bound stopped the reasoning
    ArithmeticLimit           // exact-arithmetic range / overflow bound
};

// Phase 6A: work performed by one equality request. O(1) counters shared
// across tiers (§10.3 aggregate accounting) — always populated, no trace
// storage. `budget_stop` marks that a limit stopped a search or rewrite
// before it completed; that is incompleteness, never a mathematical claim.
struct ResourceUsage {
    std::int64_t witness_candidates = 0;   // valuations tested in every witness search
    std::int64_t rewrite_steps = 0;        // elementary normalization iterations
    std::int64_t ast_nodes_peak = 0;       // largest intermediate normalized AST
    // Per-search breakdown of witness_candidates.
    std::int64_t domain_witness_candidates = 0;  // same-domain mismatch search
    std::int64_t common_domain_candidates = 0;   // nonempty-common-domain proof
    std::int64_t value_witness_candidates = 0;   // rational/elementary value grid
    bool budget_stop = false;
};

struct EqualityOptions {
    DomainPolicy domain_policy = DomainPolicy::SameDomain;
    ProofTier max_tier = ProofTier::Rewrite;            // all implemented tiers
    bool allow_conditional = false;          // no-op until conditions can be hidden
    bool enable_counterexample_search = false;  // Phase 5
    ResourceLimits limits = {};
};

// ── 3. Result ─────────────────────────────────────────────────────────────────

enum class EqualityStatus { Equal, NotEqual, Unknown };

enum class ProofMethod {
    Structural, Canonical, Polynomial, Rational, ElementaryIdentity,
    Rewrite, Counterexample,
    DomainWitness    // valuation where one side is undefined, the other defined
};

struct EqualityResult {
    EqualityStatus status = EqualityStatus::Unknown;
    std::optional<ProofMethod> method;   // set iff status != Unknown

    // Common-domain conditions (CommonDomain Equal) — original-domain guards
    // not implied by the context. Never in Phase 1 results.
    std::vector<DomainGuard> conditions;
    std::string domain_note;             // e.g. "left undefined, right defined at witness"
    // Verified valuation witness (DomainWitness / later Counterexample).
    // Rational, not the leaf type: witnesses are base-domain objects,
    // exact by construction.
    std::optional<Valuation> counterexample;

    // Reproducibility invariant: the result identifies what was used.
    EqualityOptions used_options{};
    std::size_t context_id = 0;

    std::string diagnostic;              // why Unknown: budget, tier gap, gating...

    // Phase 6A: machine-readable cause of an Unknown verdict (None iff the
    // verdict is decisive) and the shared work counters of this request.
    UnknownReason reason = UnknownReason::None;
    ResourceUsage usage{};

    [[nodiscard]] auto is_decisive() const -> bool {
        return status != EqualityStatus::Unknown;
    }
};

[[nodiscard]] inline auto to_string(EqualityStatus s) -> std::string_view {
    switch (s) {
        case EqualityStatus::Equal:    return "Equal";
        case EqualityStatus::NotEqual: return "NotEqual";
        case EqualityStatus::Unknown:  return "Unknown";
    }
    return "?";
}

[[nodiscard]] inline auto to_string(ProofMethod m) -> std::string_view {
    switch (m) {
        case ProofMethod::Structural:     return "Structural";
        case ProofMethod::Canonical:      return "Canonical";
        case ProofMethod::Polynomial:     return "Polynomial";
        case ProofMethod::Rational:       return "Rational";
        case ProofMethod::ElementaryIdentity: return "ElementaryIdentity";
        case ProofMethod::Rewrite:        return "Rewrite";
        case ProofMethod::Counterexample: return "Counterexample";
        case ProofMethod::DomainWitness:  return "DomainWitness";
    }
    return "?";
}

[[nodiscard]] inline auto to_string(UnknownReason r) -> std::string_view {
    switch (r) {
        case UnknownReason::None:                   return "None";
        case UnknownReason::InvalidContext:         return "InvalidContext";
        case UnknownReason::UnsupportedSemantics:   return "UnsupportedSemantics";
        case UnknownReason::UnsupportedExpression:  return "UnsupportedExpression";
        case UnknownReason::UnprovenDomain:         return "UnprovenDomain";
        case UnknownReason::UnprovenSideCondition:  return "UnprovenSideCondition";
        case UnknownReason::EmptyDomain:            return "EmptyDomain";
        case UnknownReason::InsufficientProofMethods: return "InsufficientProofMethods";
        case UnknownReason::ResourceLimit:          return "ResourceLimit";
        case UnknownReason::ArithmeticLimit:        return "ArithmeticLimit";
    }
    return "?";
}
}  // namespace algebra
