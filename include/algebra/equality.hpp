#pragma once
// ── Equality engine — Phase 1 + 2 + 3 ─────────────────────────────────────────
// Context-aware equality query over Expr<N>.
//
// Implements the interface and the structural / canonical / polynomial tiers
// of the layered design (Algebra_Equality_Engine_Design.md) under the
// context/policy model of Algebra_Equality_Context_and_Policies.md:
//
//   1. Context validation  — contradictory assumptions ⇒ Unknown (PL-04).
//   2. Structural tier     — valid under ANY arithmetic semantics (identical
//                             trees share meaning and domain under any
//                             interpretation).
//   3. Domain analysis     — original-domain guards (domain.hpp); a verified
//                             domain witness (one side undefined, the other
//                             defined) proves NotEqual under SameDomain at
//                             ANY tier — it is a policy argument, not a value
//                             proof method, and is exact (rational
//                             valuation), so it stays sound under IEEE 754
//                             (0/0 → NaN ≠ value).
//   4. Canonical tier      — only under exact arithmetic (the canonicalizer
//                             is an exact-arithmetic primitive; under IEEE 754
//                             reassociation is not semantics-preserving —
//                             CT-02 Equal vs CT-03 Unknown).
//   5. Polynomial tier     — only under exact arithmetic. Exact coefficient
//                             maps (polynomial.hpp): equal maps prove Equal
//                             (total domains); distinct maps prove NotEqual
//                             at a verified rational witness.
//
// Soundness contract (Phase 1+2+3):
//   - A value-level NotEqual requires a verified rational witness: either a
//     domain witness (Phase 2) or a point where both polynomials evaluate to
//     exact, different values (Phase 3). A canonical-form mismatch is
//     Unknown, never "disproved".
//   - Equal under SameDomain requires proven domain equivalence: identical
//     guard sets, or all guards implied by the context, or both sides
//     polynomials (total domains). Unresolved domains (unregistered
//     functions, symbolic exponents) block Equal (PL-10).
//   - Equal under CommonDomain carries the common-domain guards not implied
//     by the context as explicit conditions.
//   - No rewrite-tier identities yet (Phase 5): x/x, (x²-1)/(x-1),
//     sin²+cos² etc. remain Unknown at this layer.

#include <algebra/canonicalize.hpp>
#include <algebra/domain.hpp>
#include <algebra/domain_witness.hpp>
#include <algebra/matching.hpp>
#include <algebra/polynomial.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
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
    FunctionRegistry functions;                       // known builtins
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
    PolynomialRational,  // Phase 3: exact polynomials; Phase 4: rational functions
    Rewrite              // reserved (Phase 5)
};

[[nodiscard]] constexpr auto tier_at_least(ProofTier t, ProofTier min) -> bool {
    return static_cast<int>(t) >= static_cast<int>(min);
}

struct ResourceLimits {
    int max_ast_nodes = 10000;
    int max_rewrite_steps = 1000;   // Phase 5
    int max_search_states = 1000;   // Phase 5
    int max_recursion_depth = 256;
};

struct EqualityOptions {
    DomainPolicy domain_policy = DomainPolicy::SameDomain;
    ProofTier max_tier = ProofTier::PolynomialRational;   // all implemented tiers
    bool allow_conditional = false;          // no-op until conditions can be hidden
    bool enable_counterexample_search = false;  // Phase 5
    ResourceLimits limits = {};
};

// ── 3. Result ─────────────────────────────────────────────────────────────────

enum class EqualityStatus { Equal, NotEqual, Unknown };

enum class ProofMethod {
    Structural, Canonical, Polynomial, Rational, Rewrite, Counterexample,
    DomainWitness    // valuation where one side is undefined, the other defined
};

template <Numeric N>
struct EqualityResult {
    EqualityStatus status = EqualityStatus::Unknown;
    std::optional<ProofMethod> method;   // set iff status != Unknown

    // Common-domain conditions (CommonDomain Equal) — original-domain guards
    // not implied by the context. Never in Phase 1 results.
    std::vector<DomainGuard> conditions;
    std::string domain_note;             // e.g. "left undefined, right defined at witness"
    // Verified valuation witness (DomainWitness / later Counterexample).
    // Rational, not N: witnesses are base-domain objects, exact by construction.
    std::optional<Valuation> counterexample;

    // Reproducibility invariant: the result identifies what was used.
    EqualityOptions used_options{};
    std::size_t context_id = 0;

    std::string diagnostic;              // why Unknown: budget, tier gap, gating...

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
        case ProofMethod::Rewrite:        return "Rewrite";
        case ProofMethod::Counterexample: return "Counterexample";
        case ProofMethod::DomainWitness:  return "DomainWitness";
    }
    return "?";
}

}  // namespace algebra

// §4 (context helpers) and §4b (polynomial tier) live in
// <algebra/equality_detail.hpp> — pulled in after the §1–§3 types above.
#include <algebra/equality_detail.hpp>

namespace algebra {

// ── 5. Entry point ────────────────────────────────────────────────────────────

template <Numeric N>
[[nodiscard]] auto check_equality(const Expr<N>& a, const Expr<N>& b,
                                  const EqualityContext& context,
                                  EqualityOptions options = {})
    -> EqualityResult<N> {
    EqualityResult<N> r;
    r.used_options = options;
    r.context_id = context.id();

    // 1. Consistency before any reasoning (PL-04): an inconsistent context
    //    proves nothing — not even structural identity.
    if (auto diag = context.validate(); !diag.empty()) {
        r.diagnostic = "inconsistent context: " + diag;
        return r;
    }

    // 2. Structural fast path — sound under any arithmetic semantics
    //    (identical trees share meaning and domain under any interpretation).
    if (structurally_equal(a, b)) {
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Structural;
        return r;
    }

    // 3. Domain analysis (original-domain guards of both sides).
    const auto da = analyze_domain(a, context.functions);
    const auto db = analyze_domain(b, context.functions);
    const auto universe = make_universe_filter(context);

    // SameDomain: a verified domain witness proves NotEqual at ANY tier —
    // exact rational valuation, one side undefined, the other defined.
    if (options.domain_policy == DomainPolicy::SameDomain) {
        if (auto w = find_domain_witness(da, db, universe)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            r.counterexample = std::move(*w);
            r.domain_note = "left undefined, right defined at witness";
            return r;
        }
        if (auto w = find_domain_witness(db, da, universe)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            r.counterexample = std::move(*w);
            r.domain_note = "right undefined, left defined at witness";
            return r;
        }
    }

    // Canonical + polynomial tiers — exact arithmetic only (CT-03 gate).
    if (tier_at_least(options.max_tier, ProofTier::Canonical)) {
        if (context.arithmetic != ArithmeticSemantics::Exact) {
            r.diagnostic = "exact-arithmetic tiers (canonical, polynomial) "
                           "require exact arithmetic; reassociation is not "
                           "semantics-preserving under IEEE 754";
            return r;
        }
        auto ca = canonicalize(a.clone());
        auto cb = canonicalize(b.clone());
        if (structurally_equal(*ca, *cb)) {
            if (da.empty_domain || db.empty_domain) {
                r.diagnostic = "degenerate: empty domain";
                return r;
            }
            if (options.domain_policy == DomainPolicy::CommonDomain) {
                if (da.unresolved || db.unresolved) {
                    r.diagnostic = "domain unresolved: "
                        + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                    return r;
                }
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                for (const auto& g : da.guards)
                    if (!guard_implied_by_context(g, context))
                        r.conditions.push_back(g);
                for (const auto& g : db.guards) {
                    if (guard_implied_by_context(g, context)) continue;
                    if (std::none_of(r.conditions.begin(), r.conditions.end(),
                                     [&](const auto& c) { return c.key() == g.key(); }))
                        r.conditions.push_back(g);
                }
                if (da.key() != db.key())
                    r.domain_note = "original domains differ; equality on common domain";
                return r;
            }
            // SameDomain: Equal requires proven domain equivalence.
            if (da.unresolved || db.unresolved) {
                r.diagnostic = "canonical forms match but domain equivalence "
                               "unresolved: "
                    + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                return r;
            }
            const bool all_implied =
                std::all_of(da.guards.begin(), da.guards.end(),
                            [&](const auto& g) { return guard_implied_by_context(g, context); })
                && std::all_of(db.guards.begin(), db.guards.end(),
                               [&](const auto& g) { return guard_implied_by_context(g, context); });
            if (da.key() == db.key() || all_implied) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                return r;
            }
            r.diagnostic = "canonical forms match but domain equivalence unresolved";
            return r;
        }
        // Canonical forms differ — never a disproof (incomplete theory).
        // Try the polynomial tier (Phase 3) before giving up.
        if (tier_at_least(options.max_tier, ProofTier::PolynomialRational))
            return try_polynomial_tier(r, a, b, universe, context);

        if (options.domain_policy == DomainPolicy::CommonDomain) {
            r.diagnostic = (da.unresolved || db.unresolved)
                ? "value equality unproved; domain unresolved"
                : "value equality unproved (rational/rewrite tiers not yet implemented)";
            return r;
        }
        r.diagnostic = "canonical forms differ (mismatch is not a disproof)";
        return r;
    }

    // StructuralOnly tier exhausted (domain witness already handled above).
    r.diagnostic = "not structurally equal";
    return r;
}

// Convenience wrapper: conservative default context (Exact, Reals, no
// assumptions, no registered functions).
template <Numeric N>
[[nodiscard]] auto equals(const Expr<N>& a, const Expr<N>& b,
                          EqualityOptions options = {})
    -> EqualityResult<N> {
    return check_equality(a, b, EqualityContext{}, options);
}

}  // namespace algebra
