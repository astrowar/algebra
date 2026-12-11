// ── Definitions for <algebra/equality_rational_tier.hpp> (compiled once, not per TU)──
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <equality_detail.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include "core/polynomial/polynomial_detail.hpp"
#include "core/equality/equality_detail.hpp"
#include <algebra/domain/domain_coerce.hpp>
#include "core/domain/domain_analyze.hpp"
#include "core/equality/equality_rational_tier.hpp"
// Pulled after the target header: its bodies need it and the header
// itself cannot include it without a cycle back onto equality_rational_tier.hpp.
#include <algebra/elementary/elementary_tier.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::equality {

auto try_rational_tier(EqualityResult& r, const Expr& a,
                       const Expr& b,
                       const std::function<bool(const Valuation&)>& universe,
                       const EqualityContext& context,
                       const EqualityOptions& options,
                       ResourceBudget& budget,
                       detail::proof::ProofRecorder& rec)
    -> EqualityResult {
    const auto ea = domain::to_exact(a);
    const auto eb = domain::to_exact(b);
    if (!ea || !eb) {
        r.diagnostic = "exact tiers require exact (Int/Rational) constants; "
                       "a Real leaf gates them off (IEEE-754)";
        r.reason = UnknownReason::UnsupportedSemantics;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return std::move(r);
    }
    const auto da = domain::analyze_domain(**ea, context.functions);
    const auto db = domain::analyze_domain(**eb, context.functions);

    // No default form: extraction has to say which pair it is building (R10/R12).
    rational::RationalForm fa = rational::RationalForm::zero(),
                             fb = rational::RationalForm::zero();
    const PolyLimits lim{options.limits.max_poly_monomials, options.limits.max_poly_degree};
    const auto ok_a = rational::try_to_rational_form(**ea, fa, lim);
    const auto ok_b = rational::try_to_rational_form(**eb, fb, lim);
    if (!ok_a || !ok_b) {
        rec.record(TraceStepKind::Diagnostic,
                   std::string("rational extraction failed (unsupported syntax "
                                "or exact-arithmetic/resource limits) — ") +
                       (tier_at_least(options.max_tier, ProofTier::Rewrite)
                            && (has_apply(**ea) || has_apply(**eb))
                           ? "trying the elementary tier"
                           : "no further tier available"),
                   true, {&a, &b});
        // Phase 5: function applications are not rational — try the
        // elementary tier (context-aware identity rewriting + witnesses).
        if (tier_at_least(options.max_tier, ProofTier::Rewrite)
            && (has_apply(**ea) || has_apply(**eb)))
            return elementary::try_elementary_tier(r, a, b, universe, context, options,
                                                   budget, rec);
        r.diagnostic = "rational extraction failed (unsupported syntax or "
                       "exact-arithmetic/resource limits)";
        // A function application means the grammar itself is the obstacle;
        // an Apply-free exact tree can only fail on overflow or the
        // monomial/degree bounds.
        r.reason = (has_apply(**ea) || has_apply(**eb))
            ? UnknownReason::UnsupportedExpression
            : UnknownReason::ResourceLimit;
        return std::move(r);
    }
    rec.record(TraceStepKind::RationalExtract, "left rational form extracted", false, {&a});
    rec.record(TraceStepKind::RationalExtract, "right rational form extracted", false, {&b});
    // Zero denominator: undefined everywhere — never Equal (§10.1). Under
    // SameDomain the domain witness already decided; here: Unknown.
    if (fa.zero_denominator() || fb.zero_denominator()) {
        r.diagnostic = "expression undefined everywhere (zero denominator)";
        r.reason = UnknownReason::EmptyDomain;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return std::move(r);
    }

    auto d1 = polynomial::mul_map(fa.num, fb.den);
    auto d2 = polynomial::mul_map(fb.num, fa.den);
    std::optional<polynomial::CoefficientMap> delta;
    if (d1 && d2) delta = polynomial::sub_map(*d1, *d2);
    if (!delta) {
        r.diagnostic = "exact rational comparison exceeded limits";
        r.reason = UnknownReason::ArithmeticLimit;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return std::move(r);
    }

    // Context sign regions for witness construction (as in Phase 3).
    std::map<SymbolId, unsigned> regions;
    for (std::size_t i = 0; i < context.symbols.size(); ++i) {
        unsigned allowed = 7u;
        unsigned cs[kMaxConstraintProbe] = {};
        const std::size_t n = context.symbols.constraints_at(i, cs, kMaxConstraintProbe);
        for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
            allowed &= EqualityContext::sign_regions(static_cast<Constraint>(cs[k]));
        regions[intern_name(context.symbols.name_at(i))] = allowed;   // borda: nome -> id
    }
    // Symbols the witness search may vary: free variables + context symbols.
    std::set<SymbolId> grid_symbols;   // identidade, nao nome
    {   // identidade direto: sem decode nem re-internagem de nome
        SymbolId buf[kFreeSymbolScratch];
        const std::size_t n1 = expr_free_symbols(*ea, buf, kFreeSymbolScratch);
        const std::size_t n2 = expr_free_symbols(*eb, buf, kFreeSymbolScratch);
        for (std::size_t i = 0; i < n1 && i < kFreeSymbolScratch; ++i) grid_symbols.insert(buf[i]);
        for (std::size_t i = 0; i < n2 && i < kFreeSymbolScratch; ++i) grid_symbols.insert(buf[i]);
    }
    for (std::size_t i = 0; i < context.symbols.size(); ++i)
        grid_symbols.insert(intern_name(context.symbols.name_at(i)));

    if (delta->empty()) {
        rec.record(TraceStepKind::CrossMultiply,
                   "cross product P1·Q2 − P2·Q1 is identically zero", true, {&a, &b});
        // Values agree on the common domain — discharge the domain
        // obligation (§5 + §6).
        if (da.unresolved || db.unresolved) {
            r.diagnostic = "value equality proved; domain unresolved: "
                + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
            r.reason = UnknownReason::UnprovenDomain;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        if (options.domain_policy == DomainPolicy::SameDomain) {
            if (same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Rational;
                r.explanation.summary =
                    "rational cross product is zero; domains are equivalent in this context";
                r.explanation.left_domain = da.describe();
                r.explanation.right_domain = db.describe();
                if (options.evidence_mode != EvidenceMode::Off) {
                    Certificate cert =
                        make_certificate(EqualityStatus::Equal, ProofMethod::Rational,
                                         CertStepKind::Rational);
                    cert.left_form = fa;
                    cert.right_form = fb;
                    r.certificate = std::move(cert);
                }
                return std::move(r);
            }
            r.diagnostic = "value equality proved; same-domain equivalence "
                           "unresolved (guard sets differ and are not implied "
                           "by the context)";
            r.reason = UnknownReason::UnprovenDomain;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        // CommonDomain (§3.2): an empty or unproven-nonempty common domain
        // is Unknown, not a vacuous Equal.
        if (da.empty_domain || db.empty_domain ||
            !rational::common_domain_nonempty(da, db, universe, regions, budget)) {
            r.diagnostic = "empty or unproven nonempty common domain";
            r.reason = UnknownReason::UnprovenDomain;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Rational;
        r.explanation.summary =
            "rational cross product is zero; values agree on the common domain";
        r.explanation.left_domain = da.describe();
        r.explanation.right_domain = db.describe();
        auto [conds, note] = common_domain_conditions(da, db, context);
        r.conditions = std::move(conds);
        r.domain_note = std::move(note);
        if (options.evidence_mode != EvidenceMode::Off) {
            Certificate cert =
                make_certificate(EqualityStatus::Equal, ProofMethod::Rational,
                                 CertStepKind::Rational);
            cert.left_form = fa;
            cert.right_form = fb;
            r.certificate = std::move(cert);
        }
        return std::move(r);
    }

    // Δ ≠ 0: NotEqual only at a verified point in the common domain.
    if (const auto w = rational::find_rational_value_witness(**ea, **eb, da, db, universe,
                                                             regions, *delta,
                                                             grid_symbols, budget)) {
        r.status = EqualityStatus::NotEqual;
        r.method = ProofMethod::Rational;
        if (options.evidence_mode != EvidenceMode::Off) {
            Certificate cert =
                make_certificate(EqualityStatus::NotEqual, ProofMethod::Rational,
                                 CertStepKind::ValueWitness);
            cert.witness = *w;
            cert.left_value = domain::try_eval(**ea, *w);
            cert.right_value = domain::try_eval(**eb, *w);
            r.certificate = std::move(cert);
        }
        r.counterexample = *w;   // `*w` is const: copied
        r.domain_note = "values differ at witness";
        r.explanation.summary = "exact values differ at the witness";
        r.explanation.left_domain = da.describe();
        r.explanation.right_domain = db.describe();
        r.explanation.left_at_witness = domain::try_eval(**ea, *r.counterexample);
        r.explanation.right_at_witness = domain::try_eval(**eb, *r.counterexample);
        rec.record(TraceStepKind::ValueWitness,
                   "values differ at the witness (exact re-evaluation)", true, {&a, &b});
        return std::move(r);
    }
    r.diagnostic = "distinct rational forms, but no context-admissible value "
                   "witness within the resource limits";
    // The shared candidate budget was fully consumed (by this search or an
    // earlier one) → a bounded reasoning effort, not a theory gap.
    r.reason = budget.candidates_count() >= budget.max_search_states
        ? UnknownReason::ResourceLimit
        : UnknownReason::InsufficientProofMethods;
    rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
    return std::move(r);
}
}  // namespace algebra::detail::equality
