// ── Definitions for <algebra/equality_poly_tier.hpp> (compiled once, not per TU)──────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <equality_detail.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include "core/polynomial/polynomial_detail.hpp"
#include "core/equality/equality_detail.hpp"
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/equality/equality_poly_tier.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::equality {

auto try_polynomial_tier(EqualityResult& r, const Expr& a,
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

    polynomial::CoefficientMap pa, pb;
    const PolyLimits lim{options.limits.max_poly_monomials, options.limits.max_poly_degree};
    const auto ok_a = polynomial::try_to_polynomial(**ea, pa, lim);
    const auto ok_b = polynomial::try_to_polynomial(**eb, pb, lim);
    if (!ok_a || !ok_b) {
        rec.record(TraceStepKind::Diagnostic,
                   "not a polynomial within the monomial/degree bounds "
                   "(falling through to the rational tier)",
                   false, {&a, &b});
        if (tier_at_least(options.max_tier, ProofTier::Rational))
            return try_rational_tier(r, a, b, universe, context, options, budget, rec);
        r.diagnostic = "not a polynomial over the base domain "
                       "(raise max_tier to Rational)";
        r.reason = UnknownReason::UnsupportedExpression;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return std::move(r);
    }
    rec.record(TraceStepKind::PolynomialExtract,
               "left → " + std::to_string(pa.size()) + " monomial(s)", false, {&a});
    rec.record(TraceStepKind::PolynomialExtract,
               "right → " + std::to_string(pb.size()) + " monomial(s)", false, {&b});

    if (pa == pb) {
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Polynomial;
        std::int64_t degree = polynomial::max_total_degree(pa);
        r.explanation.summary = "identical exact polynomials ("
            + std::to_string(pa.size()) + " monomials, total degree "
            + std::to_string(degree) + ")";
        // Polynomials are total functions — no domain guards (tier invariant).
        r.explanation.left_domain = "total";
        r.explanation.right_domain = "total";
        if (options.evidence_mode != EvidenceMode::Off) {
            Certificate cert =
                make_certificate(EqualityStatus::Equal, ProofMethod::Polynomial,
                                 CertStepKind::Polynomial);
            cert.left_poly = pa;
            cert.right_poly = pb;
            r.certificate = std::move(cert);
        }
        rec.record(TraceStepKind::PolynomialIdentity,
                   "coefficient maps identical (" + std::to_string(pa.size())
                       + " monomials, total degree " + std::to_string(degree) + ")",
                   true, {&a, &b});
        return std::move(r);
    }

    // Distinct maps: certify the difference at an explicit point.
    std::map<SymbolId, unsigned> regions;
    for (std::size_t i = 0; i < context.symbols.size(); ++i) {
        unsigned allowed = 7u;
        unsigned cs[kMaxConstraintProbe] = {};
        const std::size_t n = context.symbols.constraints_at(i, cs, kMaxConstraintProbe);
        for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
            allowed &= EqualityContext::sign_regions(static_cast<Constraint>(cs[k]));
        regions[intern_name(context.symbols.name_at(i))] = allowed;   // borda: nome -> id
    }
    if (const auto w = polynomial::find_polynomial_witness(pa, pb, regions)) {
        Valuation v = *w;
        // Complete the valuation: every free variable of both sides and
        // every context symbol needs a value for exact evaluation.
        const auto admissible = [&context](std::string_view s) {
            unsigned reg = 7u;
            unsigned cs[kMaxConstraintProbe] = {};
            const std::size_t n = context.symbols.find(s, cs, kMaxConstraintProbe);
            for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
                reg &= EqualityContext::sign_regions(static_cast<Constraint>(cs[k]));
            if (reg & 2u) return Rational{0};
            if (reg & 4u) return Rational{1};
            return Rational{-1};
        };
        // A valuation keys by SYMBOL IDENTITY; the name is only what the search and
        // the context speak. Translation happens here, at the boundary — once per
        // symbol instead of inside every evaluation path.
        // A tradução nome->valor-de-domínio acontece AQUI, uma vez por símbolo; a coleta em si
        // é por identidade (sem decode/re-internagem).
        const auto fill_id = [&](SymbolId id) {
            if (!v.contains(id)) v[id] = admissible(name_of(id));
        };
        {
            SymbolId buf[kFreeSymbolScratch];
            const std::size_t n1 = expr_free_symbols(*ea, buf, kFreeSymbolScratch);
            const std::size_t n2 = expr_free_symbols(*eb, buf, kFreeSymbolScratch);
            for (std::size_t i = 0; i < n1 && i < kFreeSymbolScratch; ++i) fill_id(buf[i]);
            for (std::size_t i = 0; i < n2 && i < kFreeSymbolScratch; ++i) fill_id(buf[i]);
        }
        for (std::size_t i = 0; i < context.symbols.size(); ++i) fill_id(context.symbols.id_at(i));

        if (!universe(v)) {
            r.diagnostic = "polynomial witness violates a context assumption";
            r.reason = UnknownReason::InsufficientProofMethods;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        const auto va = domain::try_eval(**ea, v);
        const auto vb = domain::try_eval(**eb, v);
        if (!va || !vb || *va == *vb) {
            r.diagnostic = "polynomial witness not re-verifiable by exact "
                           "evaluation (expression beyond the evaluator's reach)";
            r.reason = UnknownReason::UnsupportedSemantics;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return std::move(r);
        }
        r.status = EqualityStatus::NotEqual;
        r.method = ProofMethod::Polynomial;
        if (options.evidence_mode != EvidenceMode::Off) {
            Certificate cert =
                make_certificate(EqualityStatus::NotEqual, ProofMethod::Polynomial,
                                 CertStepKind::ValueWitness);
            cert.witness = v;
            cert.left_value = va;
            cert.right_value = vb;
            r.certificate = std::move(cert);
        }
        r.counterexample = std::move(v);
        r.domain_note = "values differ at witness";
        r.explanation.summary = "exact values differ at the witness";
        // Polynomials are total functions — no domain guards (tier invariant).
        r.explanation.left_domain = "total";
        r.explanation.right_domain = "total";
        r.explanation.left_at_witness = va;
        r.explanation.right_at_witness = vb;
        rec.record(TraceStepKind::ValueWitness,
                   "values differ at the witness (exact re-evaluation)", true, {&a, &b});
        return std::move(r);
    }
    // The witness sweep is bounded by the exact-evaluation range (2^62) and
    // the degree bound — an arithmetic limit, not a candidate budget.
    r.diagnostic = "distinct polynomials, but no context-admissible witness "
                   "within the exact-arithmetic range";
    r.reason = UnknownReason::ArithmeticLimit;
    rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
    return std::move(r);
}
}  // namespace algebra::detail::equality
