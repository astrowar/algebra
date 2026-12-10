// ── Definitions for <algebra/equality_types.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/equality/equality_types.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

auto to_string(TraceStepKind k) -> std::string_view {
    switch (k) {
        case TraceStepKind::Query:                return "query";
        case TraceStepKind::ContextValidation:    return "context_validation";
        case TraceStepKind::StructuralComparison: return "structural_comparison";
        case TraceStepKind::DomainExtract:        return "domain_extract";
        case TraceStepKind::DomainWitness:        return "domain_witness";
        case TraceStepKind::CanonicalTransform:   return "canonical_transform";
        case TraceStepKind::CanonicalComparison:  return "canonical_comparison";
        case TraceStepKind::PolynomialExtract:    return "polynomial_extract";
        case TraceStepKind::PolynomialIdentity:   return "polynomial_identity";
        case TraceStepKind::RationalExtract:      return "rational_extract";
        case TraceStepKind::CrossMultiply:        return "cross_multiply";
        case TraceStepKind::ElementaryRewrite:    return "elementary_rewrite";
        case TraceStepKind::AxiomPremiss:         return "axiom_premiss";
        case TraceStepKind::NormalizationResult:  return "normalization_result";
        case TraceStepKind::ValueWitness:         return "value_witness";
        case TraceStepKind::ResourceStop:         return "resource_stop";
        case TraceStepKind::Diagnostic:           return "diagnostic";
    }
    return "?";
}

auto render_trace(const Trace& t) -> std::string {
    if (t.events.empty()) return "(no trace recorded)";
    std::ostringstream os;
    os << "Proof trace — " << t.events.size() << " event(s), "
       << (t.complete ? "complete" : (t.truncated ? "TRUNCATED" : "incomplete"))
       << "\n";
    if (!t.expressions.empty()) {
        os << "  expressions:\n";
        for (std::size_t i = 0; i < t.expressions.size(); ++i)
            os << "    #" << i << ": " << t.expressions[i] << "\n";
    }
    os << "  steps:\n";
    for (const auto& e : t.events) {
        os << "    " << e.step_id << "  " << to_string(e.kind);
        if (e.decisive) os << "  [decisive]";
        os << ": " << e.note;
        for (int ref : e.expr_refs) os << " [#" << ref << "]";
        os << "\n";
    }
    if (t.truncated)
        os << "  ... trace truncated: max_trace_events reached ...\n";
    return os.str();
}

auto to_string(CertStepKind k) -> std::string_view {
    switch (k) {
        case CertStepKind::Structural:        return "Structural";
        case CertStepKind::Canonical:         return "Canonical";
        case CertStepKind::Polynomial:        return "Polynomial";
        case CertStepKind::Rational:          return "Rational";
        case CertStepKind::ValueWitness:      return "ValueWitness";
        case CertStepKind::DomainWitness:     return "DomainWitness";
        case CertStepKind::ElementaryRewrite: return "ElementaryRewrite";
    }
    return "?";
}

auto make_certificate(EqualityStatus st, ProofMethod m,
                      CertStepKind k) -> Certificate {
    Certificate c;
    c.schema_version = kCertificateSchemaVersion;
    c.math_semantics_version = std::string(kMathSemanticsVersion);
    c.kind = k;
    c.claimed_status = st;
    c.claimed_method = m;
    return c;
}

auto to_string(VerifyStatus s) -> std::string_view {
    switch (s) {
        case VerifyStatus::Verified:    return "Verified";
        case VerifyStatus::Rejected:    return "Rejected";
        case VerifyStatus::Unsupported: return "Unsupported";
    }
    return "?";
}

auto to_string(EvidenceMode m) -> std::string_view {
    switch (m) {
        case EvidenceMode::Off:      return "Off";
        case EvidenceMode::Summary:  return "Summary";
        case EvidenceMode::Detailed: return "Detailed";
    }
    return "?";
}

auto to_string(EqualityStatus s) -> std::string_view {
    switch (s) {
        case EqualityStatus::Equal:    return "Equal";
        case EqualityStatus::NotEqual: return "NotEqual";
        case EqualityStatus::Unknown:  return "Unknown";
    }
    return "?";
}

auto to_string(ProofMethod m) -> std::string_view {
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

auto to_string(UnknownReason r) -> std::string_view {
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

auto to_string(DomainPolicy p) -> std::string_view {
    switch (p) {
        case DomainPolicy::SameDomain:   return "SameDomain";
        case DomainPolicy::CommonDomain: return "CommonDomain";
    }
    return "?";
}

auto to_string(ProofTier t) -> std::string_view {
    switch (t) {
        case ProofTier::StructuralOnly: return "StructuralOnly";
        case ProofTier::Canonical:      return "Canonical";
        case ProofTier::Polynomial:     return "Polynomial";
        case ProofTier::Rational:       return "Rational";
        case ProofTier::Rewrite:        return "Rewrite";
    }
    return "?";
}
}  // namespace algebra
