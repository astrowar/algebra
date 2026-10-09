#pragma once
// ── Equality engine — elementary tier (§4d, Phase 5, internal) ───────────────
// try_elementary_tier: reached from the rational tier when extraction fails
// on a function application and the Rewrite tier is enabled. All reasoning is
// on the coerced exact rational trees; witnesses are verified by exact
// evaluation (try_eval) against the ORIGINAL trees' domain guards.
// Split out of elementary.hpp.
#include <algebra/domain.hpp>
#include <algebra/domain_coerce.hpp>
#include <algebra/equality_detail.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/elementary_rules.hpp>
#include <algebra/matching.hpp>
#include <algebra/numeric.hpp>
#include <algebra/proof_recorder.hpp>
#include <algebra/rational.hpp>
#include <algebra/resource_budget.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::elementary {
// ── 4d. Elementary tier (Phase 5) ────────────────────────────────────────────
// Reached from try_rational_tier when extraction fails on a function
// application and the Rewrite tier is enabled. All reasoning is on the
// coerced exact rational trees; witnesses are verified by exact evaluation
// (try_eval) against the ORIGINAL trees' domain guards.
[[nodiscard]] inline auto try_elementary_tier(EqualityResult& r, const Expr& a,
                                              const Expr& b,
                                              const std::function<bool(const Valuation&)>& universe,
                                              const EqualityContext& context,
                                              const EqualityOptions& options,
                                              equality::ResourceBudget& budget,
                                              detail::proof::ProofRecorder& rec)
    -> EqualityResult {
    using E = Expr;
    auto ea = domain::to_exact(a);
    auto eb = domain::to_exact(b);
    if (!ea || !eb) {
        r.diagnostic = "exact tiers require exact (Int/Rational) constants; "
                       "a Real leaf gates them off (IEEE-754)";
        r.reason = UnknownReason::UnsupportedSemantics;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return std::move(r);
    }
    const auto da = domain::analyze_domain(**ea, context.functions);
    const auto db = domain::analyze_domain(**eb, context.functions);
    if (da.unresolved || db.unresolved) {
        r.diagnostic = "elementary tier: domain unresolved: "
            + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
        r.reason = UnknownReason::UnprovenDomain;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return std::move(r);
    }

    std::vector<std::string> rules_a, rules_b, rules_diff;
    auto na_r = elementary_normalize(std::move(*ea), context, budget, &rules_a);
    auto nb_r = elementary_normalize(std::move(*eb), context, budget, &rules_b);
    auto* na = na_r.tree.get();
    auto* nb = nb_r.tree.get();

    const bool direct_match = structurally_equal(*na, *nb);
    NormalizeResult diff_r;
    if (!direct_match) {
        diff_r = elementary_normalize(E::sub(na->clone(), nb->clone()),
                                      context, budget, &rules_diff);
    }
    const bool values_equal =
        direct_match || (diff_r.tree && diff_r.tree->is_number(Rational{0}));
    // A budget-stopped reduction is not a normal form: the identity might
    // still have been provable with more steps (RB-05).
    const bool rewrite_incomplete =
        !na_r.fixed_point || !nb_r.fixed_point ||
        (!values_equal && !diff_r.fixed_point);

    const auto record_rules = [&](bool decisive) {
        for (const auto& entry : rules_a)
            rec.record(TraceStepKind::ElementaryRewrite, "left: " + entry, decisive);
        for (const auto& entry : rules_b)
            rec.record(TraceStepKind::ElementaryRewrite, "right: " + entry, decisive);
        for (const auto& entry : rules_diff)
            rec.record(TraceStepKind::ElementaryRewrite, "difference: " + entry, decisive);
    };
    const auto record_normalization = [&]() {
        rec.record(TraceStepKind::NormalizationResult,
                   na_r.fixed_point ? "left: fixed point reached"
                                    : "left: INCOMPLETE — stopped by budget",
                   na_r.fixed_point, {na});
        rec.record(TraceStepKind::NormalizationResult,
                   nb_r.fixed_point ? "right: fixed point reached"
                                    : "right: INCOMPLETE — stopped by budget",
                   nb_r.fixed_point, {nb});
    };
    const auto make_elementary_cert = [&]() -> Certificate {
        Certificate cert = make_certificate(EqualityStatus::Equal,
                                            ProofMethod::ElementaryIdentity,
                                            CertStepKind::ElementaryRewrite);
        for (const auto& entry : rules_a) cert.rewrite_log.push_back("left: " + entry);
        for (const auto& entry : rules_b) cert.rewrite_log.push_back("right: " + entry);
        for (const auto& entry : rules_diff)
            cert.rewrite_log.push_back("difference: " + entry);
        return cert;
    };

    // Context sign regions and grid symbols (as in the rational tier).
    std::map<std::string, unsigned> regions;
    for (const auto& [sym, cs] : context.symbols) {
        unsigned allowed = 7u;
        for (auto c : cs) allowed &= EqualityContext::sign_regions(c);
        regions[sym] = allowed;
    }
    std::set<std::string> grid_symbols;
    for (const auto& s : na->free_variables()) grid_symbols.insert(s);
    for (const auto& s : nb->free_variables()) grid_symbols.insert(s);
    for (const auto& [s, cs] : context.symbols) grid_symbols.insert(s);

    if (values_equal) {
        if (options.domain_policy == DomainPolicy::SameDomain) {
            if (equality::same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::ElementaryIdentity;
                r.explanation.summary =
                    "context-aware normalization yields identical forms; domains "
                    "are equivalent in this context";
                r.explanation.left_domain = da.describe();
                r.explanation.right_domain = db.describe();
                record_normalization();
                record_rules(/*decisive=*/true);
                if (options.evidence_mode != EvidenceMode::Off)
                    r.certificate = make_elementary_cert();
                return std::move(r);
            }
            r.diagnostic = "elementary identity proved; same-domain equivalence "
                           "unresolved (guard sets differ and are not implied "
                           "by the context)";
            r.reason = UnknownReason::UnprovenDomain;
            record_normalization();
            record_rules(/*decisive=*/false);
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        if (da.empty_domain || db.empty_domain ||
            !rational::common_domain_nonempty(da, db, universe, regions, budget)) {
            r.diagnostic = "identity proved; empty or unproven nonempty "
                           "common domain";
            r.reason = UnknownReason::UnprovenDomain;
            record_normalization();
            record_rules(/*decisive=*/false);
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::ElementaryIdentity;
        r.explanation.summary =
            "context-aware normalization yields identical forms; values agree "
            "on the common domain";
        r.explanation.left_domain = da.describe();
        r.explanation.right_domain = db.describe();
        auto [conds, note] = equality::common_domain_conditions(da, db, context);
        r.conditions = std::move(conds);
        r.domain_note = std::move(note);
        record_normalization();
        record_rules(/*decisive=*/true);
        if (options.evidence_mode != EvidenceMode::Off)
            r.certificate = make_elementary_cert();
        return std::move(r);
    }

    // Not provably equal: NotEqual only at a verified value witness.
    record_normalization();
    record_rules(/*decisive=*/false);
    if (const auto w = rational::find_grid_value_witness(
            *na, *nb, da, db, universe, regions, grid_symbols, budget)) {
        r.status = EqualityStatus::NotEqual;
        r.method = ProofMethod::ElementaryIdentity;
        if (options.evidence_mode != EvidenceMode::Off) {
            Certificate cert =
                make_certificate(EqualityStatus::NotEqual,
                                 ProofMethod::ElementaryIdentity,
                                 CertStepKind::ValueWitness);
            cert.witness = *w;
            cert.left_value = domain::try_eval(a, *w);
            cert.right_value = domain::try_eval(b, *w);
            r.certificate = std::move(cert);
        }
        r.counterexample = std::move(*w);
        r.domain_note = "values differ at witness";
        r.explanation.summary = "exact values differ at the witness";
        r.explanation.left_domain = da.describe();
        r.explanation.right_domain = db.describe();
        // The originals (a, b) are exact here (to_exact succeeded above), so
        // evaluating them at the witness is exact; the moved-from ea/eb are
        // not usable.
        r.explanation.left_at_witness = domain::try_eval(a, *r.counterexample);
        r.explanation.right_at_witness = domain::try_eval(b, *r.counterexample);
        rec.record(TraceStepKind::ValueWitness,
                   "values differ at the witness (exact re-evaluation)", true, {&a, &b});
        return std::move(r);
    }
    r.diagnostic = "elementary tier: no identity found and no context-"
                   "admissible value witness within the resource limits";
    r.reason = (rewrite_incomplete ||
                budget.candidates_count() >= budget.max_search_states)
        ? UnknownReason::ResourceLimit
        : UnknownReason::InsufficientProofMethods;
    if (rewrite_incomplete)
        rec.record(TraceStepKind::ResourceStop,
                   "normalization incomplete: rewrite budget exhausted", true, {&a, &b});
    rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
    return std::move(r);
}

}  // namespace algebra::detail::elementary
