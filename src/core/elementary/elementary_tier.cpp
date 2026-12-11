// ── Definitions for <algebra/elementary_tier.hpp> (compiled once, not per TU)─────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/elementary/elementary_tier.hpp>
#include <algebra/elementary/elementary_rules.hpp>
#include "core/equality/equality_detail.hpp"
#include <algebra/domain/domain_coerce.hpp>
#include "core/domain/domain_analyze.hpp"

#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::elementary {

auto try_elementary_tier(EqualityResult& r, const Expr& a,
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

    // The rule logs feed EVIDENCE, not just the trace: Certificate::rewrite_log is
    // built from them below, and a certificate exists whenever evidence_mode != Off
    // — including Summary, where the recorder itself is off. Gating on
    // rec.enabled() therefore emptied rewrite_log in the default mode (caught by
    // the Debug assertion in TAM-21, invisible in Release). What decides whether
    // the work is wasted is evidence_mode == Off: no trace AND no certificate.
    std::vector<std::string> rules_a, rules_b, rules_diff;
    const bool want_logs = options.evidence_mode != EvidenceMode::Off;
    std::vector<std::string>* const log_a = want_logs ? &rules_a : nullptr;
    std::vector<std::string>* const log_b = want_logs ? &rules_b : nullptr;
    std::vector<std::string>* const log_diff = want_logs ? &rules_diff : nullptr;
    auto na_r = elementary_normalize(std::move(*ea), context, budget, log_a);
    auto nb_r = elementary_normalize(std::move(*eb), context, budget, log_b);
    auto* na = na_r.tree.get();
    auto* nb = nb_r.tree.get();

    const bool direct_match = structurally_equal(*na, *nb);
    NormalizeResult diff_r;
    if (!direct_match) {
        diff_r = elementary_normalize(E::sub(na->clone(), nb->clone()),
                                      context, budget, log_diff);
    }
    const bool values_equal =
        direct_match || (diff_r.tree && expr_is_number(diff_r.tree, Rational{0}));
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
    std::map<SymbolId, unsigned> regions;
    for (std::size_t i = 0; i < context.symbols.size(); ++i) {
        unsigned allowed = 7u;
        unsigned cs[kMaxConstraintProbe] = {};
        const std::size_t n = context.symbols.constraints_at(i, cs, kMaxConstraintProbe);
        for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
            allowed &= EqualityContext::sign_regions(static_cast<Constraint>(cs[k]));
        regions[intern_name(context.symbols.name_at(i))] = allowed;   // borda: nome -> id
    }
    std::set<SymbolId> grid_symbols;   // identidade, nao nome
    // Coleta por IDENTIDADE: o antigo caminho decodificava cada nome e re-internava
    // (nome -> texto -> id), um ciclo inteiro a mais por símbolo.
    {
        SymbolId buf[kFreeSymbolScratch];
        const std::size_t na_n = expr_free_symbols(na, buf, kFreeSymbolScratch);
        const std::size_t nb_n = expr_free_symbols(nb, buf, kFreeSymbolScratch);
        for (std::size_t i = 0; i < na_n && i < kFreeSymbolScratch; ++i) grid_symbols.insert(buf[i]);
        for (std::size_t i = 0; i < nb_n && i < kFreeSymbolScratch; ++i) grid_symbols.insert(buf[i]);
    }
    for (std::size_t i = 0; i < context.symbols.size(); ++i)
        grid_symbols.insert(intern_name(context.symbols.name_at(i)));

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
        // Final verification: the witness was found on normalized forms, but
        // normalization may have introduced unsound rewrites (e.g. abs→id).
        // Verify on the ORIGINAL expressions before declaring NotEqual.
        auto la = domain::try_eval(a, *w);
        auto lb = domain::try_eval(b, *w);
        if (la && lb && *la == *lb) {
            // Originals agree at the witness: the normalized mismatch is
            // an artefact of the rewrite — do NOT claim NotEqual.
            r.diagnostic = "elementary tier: normalized witness refuted by "
                           "original-expression evaluation";
            r.reason = UnknownReason::InsufficientProofMethods;
            return std::move(r);
        }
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
        r.counterexample = *w;   // `*w` is const: copied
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
