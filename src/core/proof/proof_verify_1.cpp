// ── Definitions for <algebra/proof_verify.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/proof/proof_verify.hpp>
#include <algebra/matching/matching.hpp>
#include "core/equality/equality_detail.hpp"
#include "core/domain/domain_analyze.hpp"
#include <algebra/domain/domain_coerce.hpp>

#include <algorithm>
#include <string>

namespace algebra {

auto verify_certificate(const Certificate& c, const Expr& a,
                        const Expr& b,
                        const EqualityContext& ctx,
                        const EqualityOptions& opts)
    -> VerificationReport {
    // Version gate (§7.4): a mismatch is Unsupported, not a guess.
    if (c.schema_version != kCertificateSchemaVersion)
        return {VerifyStatus::Unsupported,
                "unknown certificate schema version " + std::to_string(c.schema_version)};
    if (c.math_semantics_version != kMathSemanticsVersion)
        return {VerifyStatus::Unsupported,
                "unknown math semantics version '" + c.math_semantics_version + "'"};
    if (c.claimed_status == EqualityStatus::Unknown)
        return {VerifyStatus::Unsupported, "no certificate exists for a non-decisive result"};

    const auto universe = detail::equality::make_universe_filter(ctx);
    const auto exact_of = [](const Expr& e) { return detail::domain::to_exact(e); };

    // Context/policy binding: the claim must hold under the caller-supplied
    // context and policy, not merely for the recorded evidence. The original
    // domains are re-derived with the supplied function registry, and the
    // claimed method must agree with the evidence kind (a flipped tag is a
    // false claim about how the verdict was established).
    const auto da = detail::domain::analyze_domain(a, ctx.functions);
    const auto db = detail::domain::analyze_domain(b, ctx.functions);
    const auto method_ok = [](CertStepKind k, ProofMethod m) {
        switch (k) {
            case CertStepKind::Structural:        return m == ProofMethod::Structural;
            case CertStepKind::Canonical:         return m == ProofMethod::Canonical;
            case CertStepKind::Polynomial:        return m == ProofMethod::Polynomial;
            case CertStepKind::Rational:          return m == ProofMethod::Rational;
            case CertStepKind::ValueWitness:      return m == ProofMethod::Polynomial
                                                  || m == ProofMethod::Rational
                                                  || m == ProofMethod::ElementaryIdentity;
            case CertStepKind::DomainWitness:     return m == ProofMethod::DomainWitness;
            case CertStepKind::ElementaryRewrite: return m == ProofMethod::ElementaryIdentity;
        }
        return false;
    };
    if (!method_ok(c.kind, c.claimed_method))
        return {VerifyStatus::Rejected, "claimed method does not match the evidence kind"};
    // An Equal claim must be domain-sound under the supplied policy:
    // SameDomain requires proven domain equivalence; CommonDomain requires a
    // nonempty common domain. A diagnostic string (nonempty = Rejected).
    const auto domain_binding = [&]() -> std::string {
        if (opts.domain_policy == DomainPolicy::SameDomain) {
            if (detail::equality::same_domain_equivalence(da, db, ctx)) return {};
            return "original domains are not equivalent under the supplied context";
        }
        std::map<SymbolId, unsigned> regions;
        for (std::size_t i = 0; i < ctx.symbols.size(); ++i) {
            unsigned allowed = 7u;
            unsigned cs[kMaxConstraintProbe] = {};
            const std::size_t n = ctx.symbols.constraints_at(i, cs, kMaxConstraintProbe);
            for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
                allowed &= EqualityContext::sign_regions(static_cast<Constraint>(cs[k]));
            regions[intern_name(ctx.symbols.name_at(i))] = allowed;   // borda: nome -> id
        }
        detail::equality::ResourceBudget budget(opts.limits);
        if (detail::rational::common_domain_nonempty(da, db, universe, regions, budget))
            return {};
        return "the common domain is empty under the supplied context";
    };

    switch (c.kind) {
        case CertStepKind::Structural: {
            if (c.claimed_status != EqualityStatus::Equal)
                return {VerifyStatus::Rejected, "structural evidence cannot support NotEqual"};
            if (const auto dom = domain_binding(); !dom.empty())
                return {VerifyStatus::Rejected, dom};
            if (!structurally_equal(a, b))
                return {VerifyStatus::Rejected, "original trees are not structurally equal"};
            return {VerifyStatus::Verified, "original trees are structurally equal"};
        }
        case CertStepKind::Canonical: {
            if (!c.left_canonical || !c.right_canonical)
                return {VerifyStatus::Rejected, "canonical snapshot missing"};
            if (c.claimed_status != EqualityStatus::Equal)
                return {VerifyStatus::Rejected, "canonical evidence cannot support NotEqual"};
            if (const auto dom = domain_binding(); !dom.empty())
                return {VerifyStatus::Rejected, dom};
            const auto ca = canonicalize(a.clone());
            const auto cb = canonicalize(b.clone());
            if (!structurally_equal(*ca, *c.left_canonical)
                || !structurally_equal(*cb, *c.right_canonical))
                return {VerifyStatus::Rejected,
                        "recorded canonical form does not match the re-derived form"};
            if (!structurally_equal(*c.left_canonical, *c.right_canonical))
                return {VerifyStatus::Rejected, "canonical forms are not identical"};
            // Idempotence: the recorded form really is a canonical fixed
            // point, not an arbitrary tree the author chose.
            if (!structurally_equal(*canonicalize(c.left_canonical->clone()),
                                    *c.left_canonical))
                return {VerifyStatus::Rejected,
                        "recorded canonical form is not a canonical fixed point"};
            return {VerifyStatus::Verified, "canonical forms are identical fixed points"};
        }
        case CertStepKind::Polynomial: {
            if (c.claimed_status != EqualityStatus::Equal)
                return {VerifyStatus::Rejected, "polynomial evidence cannot support NotEqual"};
            if (!c.left_poly || !c.right_poly)
                return {VerifyStatus::Rejected, "coefficient map missing"};
            if (const auto dom = domain_binding(); !dom.empty())
                return {VerifyStatus::Rejected, dom};
            const auto ea = exact_of(a);
            const auto eb = exact_of(b);
            if (!ea || !eb)
                return {VerifyStatus::Rejected,
                        "a side is not exact; a polynomial certificate is impossible"};
            detail::polynomial::CoefficientMap pa, pb;
            const PolyLimits lim{opts.limits.max_poly_monomials, opts.limits.max_poly_degree};
            if (!detail::polynomial::try_to_polynomial(**ea, pa, lim)
                || !detail::polynomial::try_to_polynomial(**eb, pb, lim))
                return {VerifyStatus::Rejected,
                        "coefficient maps do not re-derive from the original query"};
            if (pa != *c.left_poly || pb != *c.right_poly)
                return {VerifyStatus::Rejected,
                        "recorded coefficient maps differ from the re-derived maps"};
            if (pa != pb)
                return {VerifyStatus::Rejected,
                        "re-derived coefficient maps differ; Equal is unsupported"};
            return {VerifyStatus::Verified, "coefficient maps are identical (re-derived)"};
        }
        case CertStepKind::Rational: {
            if (c.claimed_status != EqualityStatus::Equal)
                return {VerifyStatus::Rejected, "cross-product evidence cannot support NotEqual"};
            if (!c.left_form || !c.right_form)
                return {VerifyStatus::Rejected, "rational form missing"};
            if (const auto dom = domain_binding(); !dom.empty())
                return {VerifyStatus::Rejected, dom};
            const auto ea = exact_of(a);
            const auto eb = exact_of(b);
            if (!ea || !eb)
                return {VerifyStatus::Rejected,
                        "a side is not exact; a rational certificate is impossible"};
            detail::rational::RationalForm fa = detail::rational::RationalForm::zero(),
                                          fb = detail::rational::RationalForm::zero();
            const PolyLimits vlim{opts.limits.max_poly_monomials, opts.limits.max_poly_degree};
            if (!detail::rational::try_to_rational_form(**ea, fa, vlim)
                || !detail::rational::try_to_rational_form(**eb, fb, vlim))
                return {VerifyStatus::Rejected,
                        "rational forms do not re-derive from the original query"};
            if (fa.num != c.left_form->num || fa.den != c.left_form->den
                || fb.num != c.right_form->num || fb.den != c.right_form->den)
                return {VerifyStatus::Rejected,
                        "recorded rational forms differ from the re-derived forms"};
            const auto d1 = detail::polynomial::mul_map(fa.num, fb.den);
            const auto d2 = detail::polynomial::mul_map(fb.num, fa.den);
            const auto delta = (d1 && d2) ? detail::polynomial::sub_map(*d1, *d2)
                                          : std::nullopt;
            if (!delta || !delta->empty())
                return {VerifyStatus::Rejected,
                        "cross product P1Q2 − P2Q1 is not zero on the re-derived forms"};
            return {VerifyStatus::Verified,
                    "cross product P1Q2 − P2Q1 is zero (re-derived)"};
        }
        case CertStepKind::ValueWitness: {
            if (c.claimed_status != EqualityStatus::NotEqual)
                return {VerifyStatus::Rejected, "witness evidence cannot support Equal"};
            if (!c.witness || !c.left_value || !c.right_value)
                return {VerifyStatus::Rejected, "witness evidence incomplete"};
            const Valuation& v = *c.witness;
            if (!universe(v))
                return {VerifyStatus::Rejected, "witness violates the context assumptions"};
            const auto va = detail::domain::try_eval(a, v);
            const auto vb = detail::domain::try_eval(b, v);
            if (!va || !vb)
                return {VerifyStatus::Rejected,
                        "a side is not exactly evaluable at the witness"};
            if (*va != *c.left_value || *vb != *c.right_value)
                return {VerifyStatus::Rejected,
                        "recorded values do not match exact re-evaluation"};
            if (*va == *vb)
                return {VerifyStatus::Rejected, "values coincide at the witness"};
            return {VerifyStatus::Verified, "exact values differ at the witness"};
        }
        case CertStepKind::DomainWitness: {
            if (c.claimed_status != EqualityStatus::NotEqual)
                return {VerifyStatus::Rejected, "witness evidence cannot support Equal"};
            // A domain mismatch disproves only under SameDomain: on the
            // common domain the sides are compared where BOTH are defined, so
            // one-sided undefinedness is not a disproof there.
            if (opts.domain_policy == DomainPolicy::CommonDomain)
                return {VerifyStatus::Rejected,
                        "a domain mismatch is not a disproof under the CommonDomain policy"};
            if (!c.witness || (c.witness_side != 0 && c.witness_side != 1))
                return {VerifyStatus::Rejected, "domain witness evidence incomplete"};
            const Valuation& v = *c.witness;
            if (!universe(v))
                return {VerifyStatus::Rejected, "witness violates the context assumptions"};
            const auto& off = (c.witness_side == 0) ? da : db;
            const auto& on = (c.witness_side == 0) ? db : da;
            // "Undefined" must be PROVED: a decisive guard violation (or an
            // empty domain); "defined" requires every guard to hold.
            const bool off_undefined =
                off.empty_domain
                || std::any_of(off.guards.begin(), off.guards.end(),
                               [&](const auto& g) { return g.decisively_violated_at(v); });
            const bool on_defined =
                !on.unresolved && !on.empty_domain
                && std::all_of(on.guards.begin(), on.guards.end(),
                               [&](const auto& g) { return g.satisfied_at(v); });
            if (!off_undefined || !on_defined)
                return {VerifyStatus::Rejected,
                        "the witness does not separate the domains as claimed"};
            return {VerifyStatus::Verified,
                    "one side is decisively undefined at the witness, the other defined"};
        }
        case CertStepKind::ElementaryRewrite:
            // §3: a proof method without a certificate checker must not be
            // presented as certified. The verdict stands, unverified.
            return {VerifyStatus::Unsupported,
                    "no independent checker for elementary rewrite certificates yet"};
    }
    return {VerifyStatus::Unsupported, "unrecognized certificate kind"};
}
}  // namespace algebra
