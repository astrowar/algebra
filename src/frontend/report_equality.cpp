// ── Report layer — the ONLY place the library turns data into human text ──────
// Everything here is presentation: it reads the structured result and produces a
// string for a frontend to emit. The core never calls it (verified by grep), so
// ALGEBRA_WITH_REPORT=OFF drops these TUs from an embedded build and the headers
// fall back to empty stubs — see TODO_TAMANHO_ESP32.md §U. Diagnostic fields that
// are RESULT DATA (EqualityResult::diagnostic, DomainInfo::describe, ...) stay in
// core until/unless they become structured too (that is S3, an API decision).
#include <algebra/core/text_sink.hpp>
#include <algebra/equality/equality_types.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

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
    detail::text::Sink os;
    os.put("Proof trace \xe2\x80\x94 ");
    os.put_size(t.events.size());
    os.put(" event(s), ");
    os.put(t.complete ? "complete" : (t.truncated ? "TRUNCATED" : "incomplete"));
    os.put("\n");
    if (!t.expressions.empty()) {
        os.put("  expressions:\n");
        for (std::size_t i = 0; i < t.expressions.size(); ++i) {
            os.put("    #");
            os.put_size(i);
            os.put(": ");
            os.put(t.expressions[i]);
            os.put("\n");
        }
    }
    os.put("  steps:\n");
    for (const auto& e : t.events) {
        os.put("    ");
        os.put(e.step_id);
        os.put("  ");
        os.put(to_string(e.kind));
        if (e.decisive) os.put("  [decisive]");
        os.put(": ");
        os.put(e.note);
        for (int ref : e.expr_refs) {
            os.put(" [#");
            os.put_int(ref);
            os.put("]");
        }
        os.put("\n");
    }
    if (t.truncated)
        os.put("  ... trace truncated: max_trace_events reached ...\n");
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

auto explain(const EqualityResult& r) -> std::string {
    // Rational text form, local to this TU: the numeric headers carry no
    // stream operators (core-I/O rule). Same text as the old `os << r`:
    // "n" when the denominator is 1, else "n/d".
    const auto rat_text = [](const Rational& q) -> std::string {
        detail::text::Sink os;
        os.put_int(q.numerator());
        if (q.denominator() != 1) {
            os.put("/");
            os.put_int(q.denominator());
        }
        return os.str();
    };
    const auto value = [&rat_text](const std::optional<Rational>& v) -> std::string {
        if (!v) return "undefined";
        return rat_text(*v);
    };
    detail::text::Sink os;
    os.put(to_string(r.status));
    os.put(" (");
    os.put(r.method ? std::string(to_string(*r.method)) : std::string(to_string(r.reason)));
    os.put(")\n");
    os.put("  policy: ");
    os.put(to_string(r.used_options.domain_policy));
    os.put(", max_tier: ");
    os.put(to_string(r.used_options.max_tier));
    os.put("\n");
    if (!r.explanation.left_domain.empty()) {
        os.put("  left domain:  ");
        os.put(r.explanation.left_domain);
        os.put("\n");
    }
    if (!r.explanation.right_domain.empty()) {
        os.put("  right domain: ");
        os.put(r.explanation.right_domain);
        os.put("\n");
    }
    if (r.counterexample) {
        std::string vals;
        for (const auto& [sym, v] : *r.counterexample) {
            if (!vals.empty()) vals += ", ";
            detail::text::Sink vs;
            // A valuation key is a SYMBOL IDENTITY; naming it is presentation work
            // and lives here (P4: the core hands out ids, the frontend decodes).
            vs.put(name_of(sym));
            vs.put("=");
            vs.put(rat_text(v));
            vals += vs.str();
        }
        os.put("  at ");
        os.put(vals);
        os.put(": left ");
        os.put(value(r.explanation.left_at_witness));
        os.put(", right ");
        os.put(value(r.explanation.right_at_witness));
        os.put("\n");
    }
    if (!r.conditions.empty()) {
        std::string conds;
        for (const auto& g : r.conditions) {
            if (!conds.empty()) conds += ", ";
            conds += g.print();
        }
        os.put("  conditions: ");
        os.put(conds);
        os.put("\n");
    }
    if (!r.explanation.summary.empty()) {
        os.put("  ");
        os.put(r.explanation.summary);
        os.put("\n");
    }
    return os.str();
}
}  // namespace algebra
