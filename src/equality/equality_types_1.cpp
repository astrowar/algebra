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

auto to_string(EqualityStatus s) -> const char* {
    switch (s) {
        case EqualityStatus::Equal:    return "Equal";
        case EqualityStatus::NotEqual: return "NotEqual";
        case EqualityStatus::Unknown:  return "Unknown";
    }
    return "?";
}

auto to_string(ProofMethod m) -> const char* {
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

auto to_string(UnknownReason r) -> const char* {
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

auto to_string(DomainPolicy p) -> const char* {
    switch (p) {
        case DomainPolicy::SameDomain:   return "SameDomain";
        case DomainPolicy::CommonDomain: return "CommonDomain";
    }
    return "?";
}

auto to_string(ProofTier t) -> const char* {
    switch (t) {
        case ProofTier::StructuralOnly: return "StructuralOnly";
        case ProofTier::Canonical:      return "Canonical";
        case ProofTier::Polynomial:     return "Polynomial";
        case ProofTier::Rational:       return "Rational";
        case ProofTier::Rewrite:        return "Rewrite";
    }
    return "?";
}

// EqualityContext::id — STRING-FREE and buffer-free (TODO_PRIORITARIO.md P4):
// FNV-1a fed DIRECTLY from the context's fields — enums as raw bytes, symbol
// names as views, guard keys streamed once. No Sink, no to_string, no
// intermediate std::string concatenation (the old body dragged the whole
// string-template machinery into this TU and back out again). Determinism
// contract unchanged: stable within a process; identical contexts hash equal.
namespace {
struct ContextHasher {
    std::size_t h = 1469598103934665603ull;   // FNV-1a offset basis

    void byte(unsigned char b) noexcept {
        h ^= b;
        h *= 1099511628211ull;                // FNV-1a prime
    }
    void text(std::string_view v) noexcept {
        for (char c : v) byte(static_cast<unsigned char>(c));
        byte(0x1f);                           // unit separator: injective framing
    }
    void word(long long v) noexcept {         // fixed-width, endian-stable enough
        for (int i = 0; i < static_cast<int>(sizeof(v)); ++i)
            byte(static_cast<unsigned char>((static_cast<unsigned long long>(v) >> (8 * i)) & 0xff));
    }
};
}  // namespace

auto EqualityContext::id() const -> std::size_t {
    ContextHasher f;
    f.word(static_cast<long long>(arithmetic));
    f.word(static_cast<long long>(base_domain));
    for (std::size_t i = 0; i < symbols.size(); ++i) {   // handle opaco: index-based
        f.text(symbols.name_at(i));
        unsigned cs[kMaxConstraintProbe] = {};
        const std::size_t n = symbols.constraints_at(i, cs, kMaxConstraintProbe);
        for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
            f.word(static_cast<long long>(cs[k]));
        f.byte('|');
    }
    for (const auto& [name, sem] : functions) {
        f.text(name);
        f.word(static_cast<long long>(sem.arg_requirement));
        f.byte(sem.pure ? 'p' : 'i');
        f.byte('#');
    }
    for (const auto& g : assumptions) {
        f.text(g.key());                      // one temporary per guard, streamed
        f.byte('@');
    }
    return f.h;
}
}  // namespace algebra
