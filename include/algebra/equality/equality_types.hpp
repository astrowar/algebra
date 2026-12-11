#pragma once
// ── Equality engine — context / options / result types (§1–§3) ───────────────
// The query context (mathematical facts), the behavioral options (policy,
// proof tier, resource limits), and the typed result. Split out of
// equality.hpp; the tier internals include this directly instead of relying
// on include order.
#include <algebra/core/status.hpp>
#include <algebra/equality/constraint_map.hpp>
#include <algebra/core/text_sink.hpp>
#include <algebra/rational/rational_form.hpp>
#include <algebra/rules/axioms.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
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
    // `RealValued`, not `Real`: the enumerator spelled `Real` shadowed the public
    // `algebra::Real` alias sitting above it in the same namespace (-Wshadow).
    RealValued, Integer,    // domain-of-value facts (no sign restriction)
    Positive, Negative, Zero,
    NonNegative, NonPositive, NonZero
};

// Probe width for reading one symbol's constraint list through the opaque handle:
// the enum has fewer values than this, so a read is never truncated.
inline constexpr std::size_t kMaxConstraintProbe = 8;

struct EqualityContext {
    ArithmeticSemantics arithmetic = ArithmeticSemantics::Exact;
    BaseDomain base_domain = BaseDomain::Reals;
    // Symbol -> constraint facts. OPAQUE HANDLE (equality/constraint_map.hpp): the
    // map/vector instantiations live in ONE translation unit instead of every TU
    // that touches the context — measured family cost 402.6 KB across 462 linked
    // symbols. Reads go through find()/name_at(); writes through set_symbol()/
    // add_constraint(). Iteration order is lexicographic, as std::map gave.
    detail::ConstraintMap symbols;
    FunctionRegistry functions = default_function_registry();  // builtin functions (Phase 5)
    std::vector<DomainGuard> assumptions;             // rich universe predicates (e.g. x != 1)

    // Batch C of TODO_FUNCOES_NAO_INTERPRETADAS: per-function axiom bundles the
    // engine may use as PREMISSSES. The pipeline folds literal calls f(knot)
    // through them before the tiers run (trace records the fired ids); symbolic
    // calls stay untouched — an honest Unknown downstream is the correct answer
    // there. Empty by default: zero behaviour change for every existing caller.
    std::vector<FunctionAxioms> axioms;

    // Axiom bundles are move-only data (UExpr trees), but the context stays a
    // VALUE type like every existing caller assumes: copies deep-clone the
    // bundles. Refused clones (impossible from validated input) degrade to an
    // empty bundle rather than throwing — the house has no exceptions, and a
    // dropped premiss only weakens provability, never soundness.
    EqualityContext() = default;
    EqualityContext(const EqualityContext& o)
        : arithmetic{o.arithmetic}, base_domain{o.base_domain}, symbols{o.symbols},
          functions{o.functions}, assumptions{o.assumptions}, shifted{o.shifted} {
        for (const auto& fa : o.axioms)
            if (auto c = clone_axiom_bundle(fa))
                axioms.push_back(std::move(*c));
    }
    EqualityContext& operator=(const EqualityContext& o) {
        if (this != &o) {
            arithmetic  = o.arithmetic;
            base_domain = o.base_domain;
            symbols     = o.symbols;
            functions   = o.functions;
            assumptions = o.assumptions;
            shifted     = o.shifted;
            axioms.clear();
            for (const auto& fa : o.axioms)
                if (auto c = clone_axiom_bundle(fa))
                    axioms.push_back(std::move(*c));
        }
        return *this;
    }

    // Linear bound facts not captured by symbols(): a sign constraint on
    // (variable + offset) — x >= -1 stores {+1, NonNegative} so that
    // sign_of can prove x + 1 ≥ 0 on shifted sums.
    struct ShiftedFact { std::int64_t offset; Constraint sign; };
    std::map<std::string, std::vector<ShiftedFact>> shifted;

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
            case Constraint::RealValued:
            case Constraint::Integer:     return NEG | ZERO | POS;
        }
        return NEG | ZERO | POS;
    }

    // PL-04: empty string = consistent; otherwise a diagnostic naming the
    // first symbol whose assumptions admit no valuation.
    [[nodiscard]] auto validate() const -> std::string {
        constexpr unsigned ALL = 1u | 2u | 4u;
        for (std::size_t i = 0; i < symbols.size(); ++i) {   // handle opaco: index-based
            unsigned allowed = ALL;
            unsigned cs[kMaxConstraintProbe] = {};
            const std::size_t n = symbols.constraints_at(i, cs, kMaxConstraintProbe);
            for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
                allowed &= sign_regions(static_cast<Constraint>(cs[k]));
            if (allowed == 0u)
                return "symbol '" + std::string(symbols.name_at(i))
                       + "' has contradictory assumptions";
        }
        return {};
    }

    // Reproducibility: results record which context produced them. Stable
    // within a process (Phase 1); a named-context registry is the upgrade
    // path for cross-run identity. Body in equality_types_1.cpp (one TU, not
    // per includer) and STRING-FREE: hashes the Sink's raw bytes.
    [[nodiscard]] auto id() const -> std::size_t;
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
    int max_trace_events = 128;     // Phase 6C: detailed-trace event budget
};

// Phase 6C/6D: how much evidence the result carries (§17.1). Off: the
// mathematical result only. Summary (default): + the 6B explanation and the
// 6D replayable certificate for decisive results. Detailed: + the ordered
// event trace (bounded by max_trace_events). Tracing never changes the
// verdict (trace-mode independence, §20.1).
enum class EvidenceMode { Off, Summary, Detailed };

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
    EvidenceMode evidence_mode = EvidenceMode::Summary;  // Phase 6C/6D
};

// ── 3. Result ─────────────────────────────────────────────────────────────────

enum class EqualityStatus { Equal, NotEqual, Unknown };

enum class ProofMethod {
    Structural, Canonical, Polynomial, Rational, ElementaryIdentity,
    Rewrite, Counterexample,
    DomainWitness    // valuation where one side is undefined, the other defined
};

// ── 3b. Proof evidence (Phase 6C/6D) ─────────────────────────────────────────
// Two distinct artifacts (Phase 6 §3), kept separate from the diagnostic
// (informational) and the 6B explanation (human-oriented summary):
//
//   Trace        detailed execution log — the ordered events the pipeline
//                actually performed. Audit/debugging; NOT a formal proof.
//                Populated only when evidence_mode == Detailed.
//   Certificate  small, versioned, replayable artifact carrying the evidence
//                for a decisive verdict. An independent checker
//                (proof_verify.hpp) re-derives its claims with trusted
//                primitives and never re-runs the decision pipeline.
//
// Lifetime safety (§12.3): expressions are captured as owned snapshots or
// interned printed strings addressed by stable integer IDs — never as
// Expr* into temporary nodes.
//
// Versioning (§7.4): a version mismatch yields Unsupported, never a silent
// assumption that old and new mathematical contracts are interchangeable.
inline constexpr int kCertificateSchemaVersion = 1;
inline constexpr std::string_view kMathSemanticsVersion = "exact-v1";

// What a trace event records (§5.4 categories, adapted to the implemented
// tiers). `ResourceStop` is an execution event, never a mathematical claim.
enum class TraceStepKind {
    Query,               // header: both sides + policy/tier
    ContextValidation,   // PL-04 gate
    StructuralComparison,
    DomainExtract,       // original-domain guards of one side
    DomainWitness,       // verified domain witness (decisive)
    CanonicalTransform,  // canonical form of one side
    CanonicalComparison, // comparison of the two canonical forms
    PolynomialExtract,   // coefficient-map extraction (one side)
    PolynomialIdentity,  // exact coefficient-map equality (decisive)
    RationalExtract,     // (num, den) extraction (one side)
    CrossMultiply,       // delta = P1·Q2 − P2·Q1
    ElementaryRewrite,   // one context rule fired (name + side condition)
    AxiomPremiss,        // literal recurrence folded via declared axioms (Batch C;
                         // the note names the fired ids and the folded call)
    NormalizationResult, // fixed point reached / budget-stopped
    ValueWitness,        // verified value witness (decisive)
    ResourceStop,        // a limit blocked progress
    Diagnostic           // why a tier declined or stopped
};

#ifdef ALGEBRA_NO_REPORT
inline auto to_string(TraceStepKind) -> std::string_view { return {}; }
#else
[[nodiscard]] auto to_string(TraceStepKind k) -> std::string_view;
#endif

// One recorded event. `expr_refs` are stable IDs into Trace::expressions;
// `decisive` marks evidence that actually supports the verdict, in contrast
// to exploration and diagnostics (§12.4 — the display must never render
// exploration as a valid deduction).
struct TraceEvent {
    int step_id = 0;
    TraceStepKind kind = TraceStepKind::Diagnostic;
    std::string note;
    std::vector<int> expr_refs;
    bool decisive = false;
};

struct Trace {
    std::vector<std::string> expressions;  // interned snapshots; index = stable ID
    std::vector<TraceEvent> events;
    bool truncated = false;   // the event budget cut recording short (§11.2)
    bool complete = false;    // the decisive argument was fully recorded
};

// §16 presentation: readable numbered steps, decisive vs explored,
// truncation labeled explicitly.
#ifdef ALGEBRA_NO_REPORT
inline auto render_trace(const Trace&) -> std::string { return {}; }
#else
[[nodiscard]] auto render_trace(const Trace& t) -> std::string;
#endif

// The evidence kind a certificate carries. The checker switches on this, not
// on the method label: a witness found during the elementary tier is checked
// as a witness.
enum class CertStepKind {
    Structural,       // claim: the original trees are structurally equal
    Canonical,        // claim: the recorded canonical snapshots are identical
                      //        canonical fixed points
    Polynomial,       // claim: the recorded coefficient maps are identical
    Rational,         // claim: the recorded forms' cross product is zero
    ValueWitness,     // claim: exact values differ at the recorded valuation
    DomainWitness,    // claim: one side is decisively undefined at the
                      //        recorded valuation
    ElementaryRewrite // rewrite argument — no independent checker yet
                      //        (verify => Unsupported, never Verified)
};

#ifdef ALGEBRA_NO_REPORT
inline auto to_string(CertStepKind) -> std::string_view { return {}; }
#else
[[nodiscard]] auto to_string(CertStepKind k) -> std::string_view;
#endif

struct Certificate {
    int schema_version = 0;
    std::string math_semantics_version;
    CertStepKind kind = CertStepKind::Structural;
    EqualityStatus claimed_status = EqualityStatus::Unknown;
    ProofMethod claimed_method = ProofMethod::Structural;

    // Canonical: owned snapshots of the claimed canonical forms.
    UExpr left_canonical;
    UExpr right_canonical;
    // Polynomial: the coefficient maps as recorded at the decision site.
    std::optional<detail::polynomial::CoefficientMap> left_poly;
    std::optional<detail::polynomial::CoefficientMap> right_poly;
    // Rational: the (num, den) forms as recorded.
    std::optional<detail::rational::RationalForm> left_form;
    std::optional<detail::rational::RationalForm> right_form;
    // Witness evidence (NotEqual).
    std::optional<Valuation> witness;
    std::optional<Rational> left_value;   // exact value of the left side there
    std::optional<Rational> right_value;
    int witness_side = -1;                // DomainWitness: 0 = left undefined,
                                          //                 1 = right undefined
    // ElementaryRewrite: the rules that fired, with side conditions (for a
    // future checker).
    std::vector<std::string> rewrite_log;
};

// Factory: stamps the current versions and the claim.
[[nodiscard]] auto make_certificate(EqualityStatus st, ProofMethod m,
                                    CertStepKind k) -> Certificate;

// §7.1: three distinct outcomes that must not be merged — Unsupported means
// "the checker cannot judge" (unknown version, or no checker for the rule
// set yet), never "the certificate is wrong".
enum class VerifyStatus { Verified, Rejected, Unsupported };

#ifdef ALGEBRA_NO_REPORT
inline auto to_string(VerifyStatus) -> std::string_view { return {}; }
inline auto to_string(EvidenceMode) -> std::string_view { return {}; }
#else
[[nodiscard]] auto to_string(VerifyStatus s) -> std::string_view;

[[nodiscard]] auto to_string(EvidenceMode m) -> std::string_view;
#endif

struct VerificationReport {
    VerifyStatus status = VerifyStatus::Unsupported;
    std::string detail;
};

// Phase 6B: a short, human-oriented summary of the decision (Phase 6 §3, §16).
// Informational ONLY — it explains the verdict, it does not verify it: no
// field here is evidence and nothing here re-derives a proof (that is the
// job of Phase 6C/6D traces and certificates). Populated at the decision
// site that produced the result.
struct EqualityExplanation {
    std::string summary;          // method-specific, one or two sentences
    std::string left_domain;      // original-domain guards of the left side ("total", "x !=0", ...)
    std::string right_domain;     // original-domain guards of the right side
    // Exact values at the witness (counterexample). nullopt = the side is
    // undefined there or not exactly evaluable.
    std::optional<Rational> left_at_witness;
    std::optional<Rational> right_at_witness;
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

    // Phase 6B: method-specific explanation of the decision.
    EqualityExplanation explanation{};

    // Phase 6D: replayable evidence for a decisive verdict (nullopt for
    // Unknown or evidence_mode Off). Verified separately by
    // verify_certificate / verify_result — the result itself never claims
    // verification.
    std::optional<Certificate> certificate;

    // Phase 6C: detailed event trace (populated iff evidence_mode == Detailed).
    Trace trace;

    [[nodiscard]] auto is_decisive() const -> bool {
        return status != EqualityStatus::Unknown;
    }
};

// Core rule (TODO_PRIORITARIO.md P4): no std::string — the name table is a
// STATIC LITERAL POINTER; composition/rendering belongs to the frontend.
[[nodiscard]] auto to_string(EqualityStatus s) -> const char*;

// Core rule (TODO_PRIORITARIO.md P4): no std::string — the name table is a
// STATIC LITERAL POINTER; composition/rendering belongs to the frontend.
[[nodiscard]] auto to_string(ProofMethod m) -> const char*;

// Core rule (TODO_PRIORITARIO.md P4): no std::string — the name table is a
// STATIC LITERAL POINTER; composition/rendering belongs to the frontend.
[[nodiscard]] auto to_string(UnknownReason r) -> const char*;

// TODO_PRIORITARIO.md P5: map the engine's stable cause codes down to the
// cross-module interchange code (core/status.hpp). The frontend renders text;
// hosts branch on this enum. Mapping is total — -Wswitch enforces that a new
// UnknownReason cannot slip through unmapped.
[[nodiscard]] inline auto to_error_code(UnknownReason r) -> ErrorCode {
    switch (r) {
        case UnknownReason::None: return ErrorCode::Ok;
        case UnknownReason::InvalidContext: return ErrorCode::InvalidContext;
        case UnknownReason::UnsupportedSemantics: return ErrorCode::UnsupportedSemantics;
        case UnknownReason::UnsupportedExpression: return ErrorCode::UnsupportedExpression;
        case UnknownReason::UnprovenDomain: return ErrorCode::UnprovenDomain;
        case UnknownReason::UnprovenSideCondition: return ErrorCode::UnprovenSideCondition;
        case UnknownReason::EmptyDomain: return ErrorCode::EmptyDomain;
        case UnknownReason::InsufficientProofMethods: return ErrorCode::UnsupportedExpression;
        case UnknownReason::ResourceLimit: return ErrorCode::ResourceLimit;
        case UnknownReason::ArithmeticLimit: return ErrorCode::ArithmeticLimit;
    }
    return ErrorCode::InternalError;
}

// Core rule (TODO_PRIORITARIO.md P4): no std::string — the name table is a
// STATIC LITERAL POINTER; composition/rendering belongs to the frontend.
[[nodiscard]] auto to_string(DomainPolicy p) -> const char*;

// Core rule (TODO_PRIORITARIO.md P4): no std::string — the name table is a
// STATIC LITERAL POINTER; composition/rendering belongs to the frontend.
[[nodiscard]] auto to_string(ProofTier t) -> const char*;

// Phase 6B: render the result's explanation as a human-readable block
// (Phase 6 §16). Pure over the result — read-only, safe to call at any
// time. Prints the verdict, the policy, the original-domain guards, the
// exact witness values when a witness exists, the conditions, and the
// method-specific summary.
#ifdef ALGEBRA_NO_REPORT
inline auto explain(const EqualityResult&) -> std::string { return {}; }
#else
[[nodiscard]] auto explain(const EqualityResult& r) -> std::string;
#endif
}  // namespace algebra
