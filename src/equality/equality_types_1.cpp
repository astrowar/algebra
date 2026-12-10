// ── Definitions for <algebra/equality_types.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/core/text_sink.hpp>
#include <algebra/equality/equality_types.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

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
