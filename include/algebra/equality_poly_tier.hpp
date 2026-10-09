#pragma once
// ── Equality engine — polynomial tier (§4b, Phase 3, internal) ──────────────
// try_polynomial_tier: exact coefficient maps (polynomial.hpp); equal maps
// prove Equal, distinct maps prove NotEqual at a verified witness. Falls
// through to the rational tier when a side is non-polynomial and Rational is
// enabled. Split out of equality_detail.hpp; the §4 helpers come from
// <algebra/equality_detail.hpp>.
#include <algebra/domain.hpp>
#include <algebra/equality_detail.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/proof_recorder.hpp>
#include <algebra/rational.hpp>
#include <algebra/resource_budget.hpp>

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
// ── 4b. Polynomial tier (Phase 3) ─────────────────────────────────────────────
// Reached when the canonical forms differ. Both sides are coerced to exact
// rational arithmetic and translated into coefficient maps (polynomial.hpp):
//
//   - equal maps    → Equal (Polynomial). Both sides are then total
//                     functions (polynomials have no domain guards), so
//                     domain equivalence is trivial under either policy.
//   - distinct maps → NotEqual (Polynomial) at an explicit valuation where
//                     both sides evaluate to exact, different values; the
//                     point is re-verified by exact evaluation (try_eval).
//
// Expressions outside the polynomial grammar (variable denominator, function
// call, negative/symbolic exponent) fall through to the rational tier
// (Phase 4) when it is enabled; otherwise Unknown.
[[nodiscard]] inline auto try_rational_tier(EqualityResult& r, const Expr& a,
                                            const Expr& b,
                                            const std::function<bool(const Valuation&)>& universe,
                                            const EqualityContext& context,
                                            const EqualityOptions& options,
                                            ResourceBudget& budget,
                                            detail::proof::ProofRecorder& rec)
    -> EqualityResult;

[[nodiscard]] inline auto try_polynomial_tier(EqualityResult& r, const Expr& a,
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
    const auto ok_a = polynomial::try_to_polynomial(**ea, pa, options.limits.max_poly_monomials,
                                                    options.limits.max_poly_degree);
    const auto ok_b = polynomial::try_to_polynomial(**eb, pb, options.limits.max_poly_monomials,
                                                    options.limits.max_poly_degree);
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
        std::int64_t degree = 0;
        for (const auto& [mon, c] : pa) {
            (void)c;
            std::int64_t deg = 0;
            for (const auto& [sym, exp] : mon) deg += exp;
            if (deg > degree) degree = deg;
        }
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
    std::map<std::string, unsigned> regions;
    for (const auto& [sym, cs] : context.symbols) {
        unsigned allowed = 7u;
        for (auto c : cs) allowed &= EqualityContext::sign_regions(c);
        regions[sym] = allowed;
    }
    if (const auto w = polynomial::find_polynomial_witness(pa, pb, regions)) {
        Valuation v = *w;
        // Complete the valuation: every free variable of both sides and
        // every context symbol needs a value for exact evaluation.
        const auto admissible = [&context](const std::string& s) {
            unsigned reg = 7u;
            if (auto it = context.symbols.find(s); it != context.symbols.end())
                for (auto c : it->second) reg &= EqualityContext::sign_regions(c);
            if (reg & 2u) return Rational{0};
            if (reg & 4u) return Rational{1};
            return Rational{-1};
        };
        for (const auto& s : (*ea)->free_variables())
            if (!v.contains(s)) v[s] = admissible(s);
        for (const auto& s : (*eb)->free_variables())
            if (!v.contains(s)) v[s] = admissible(s);
        for (const auto& [s, cs] : context.symbols)
            if (!v.contains(s)) v[s] = admissible(s);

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
