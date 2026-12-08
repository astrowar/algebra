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

auto explain(const EqualityResult& r) -> std::string {
    // Rational text form, local to this TU: the numeric headers carry no
    // stream operators (core-I/O rule). Same text as the old `os << r`:
    // "n" when the denominator is 1, else "n/d".
    const auto rat_text = [](const Rational& q) -> std::string {
        std::ostringstream os;
        os << q.numerator();
        if (q.denominator() != 1) os << '/' << q.denominator();
        return os.str();
    };
    const auto value = [&rat_text](const std::optional<Rational>& v) -> std::string {
        if (!v) return "undefined";
        return rat_text(*v);
    };
    std::ostringstream os;
    os << to_string(r.status) << " (";
    os << (r.method ? std::string(to_string(*r.method)) : std::string(to_string(r.reason)));
    os << ")\n";
    os << "  policy: " << to_string(r.used_options.domain_policy)
       << ", max_tier: " << to_string(r.used_options.max_tier) << "\n";
    if (!r.explanation.left_domain.empty())
        os << "  left domain:  " << r.explanation.left_domain << "\n";
    if (!r.explanation.right_domain.empty())
        os << "  right domain: " << r.explanation.right_domain << "\n";
    if (r.counterexample) {
        std::string vals;
        for (const auto& [sym, v] : *r.counterexample) {
            if (!vals.empty()) vals += ", ";
            std::ostringstream vs;
            vs << sym << "=" << rat_text(v);
            vals += vs.str();
        }
        os << "  at " << vals << ": left " << value(r.explanation.left_at_witness)
           << ", right " << value(r.explanation.right_at_witness) << "\n";
    }
    if (!r.conditions.empty()) {
        std::string conds;
        for (const auto& g : r.conditions) {
            if (!conds.empty()) conds += ", ";
            conds += g.print();
        }
        os << "  conditions: " << conds << "\n";
    }
    if (!r.explanation.summary.empty())
        os << "  " << r.explanation.summary << "\n";
    return os.str();
}
}  // namespace algebra
