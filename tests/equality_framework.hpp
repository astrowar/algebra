#pragma once
// Shared helpers for the equality test sections (equality_*_tests.cpp):
// parse both sides, run check_equality, and report through the shared
// counter (framework.hpp).
#include "framework.hpp"

#include <algebra/equality/equality.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/parser/parser.hpp>

#include <optional>
#include <sstream>
#include <string>

namespace test {

// Parse both sides and run the query; report the result on pass/fail.
inline auto expect(const char* label, algebra::EqualityStatus want, const char* a,
                   const char* b,
                   const algebra::EqualityContext& ctx = {},
                   const algebra::EqualityOptions& opts = {}) -> void {
    auto ea = algebra::parse(a);
    auto eb = algebra::parse(b);
    auto r = algebra::check_equality(*ea, *eb, ctx, opts);
    auto info = std::string(a) + " vs " + b + " → "
                + std::string(algebra::to_string(r.status));
    if (r.method) info += " (" + std::string(algebra::to_string(*r.method)) + ")";
    if (!r.diagnostic.empty()) info += " [" + r.diagnostic + "]";
    check(label, r.status == want, info);
}

// Like expect, but also pins the proof method (only for decisive results).
inline auto expect_method(const char* label, algebra::ProofMethod want,
                          const char* a, const char* b,
                          const algebra::EqualityContext& ctx = {},
                          const algebra::EqualityOptions& opts = {}) -> void {
    auto ea = algebra::parse(a);
    auto eb = algebra::parse(b);
    auto r = algebra::check_equality(*ea, *eb, ctx, opts);
    auto info = std::string(a) + " vs " + b + " → "
                + std::string(algebra::to_string(r.status));
    if (r.method) info += " (" + std::string(algebra::to_string(*r.method)) + ")";
    check(label, r.status != algebra::EqualityStatus::Unknown && r.method == want,
          info);
}

// Run the query and return the full result (for witness/condition inspection).
inline auto run(const char* a, const char* b,
                const algebra::EqualityContext& ctx = {},
                const algebra::EqualityOptions& opts = {}) -> algebra::EqualityResult {
    auto ea = algebra::parse(a);
    auto eb = algebra::parse(b);
    return algebra::check_equality(*ea, *eb, ctx, opts);
}

// Print a valuation witness, e.g. "{x = 1}".
inline auto print_witness(const std::optional<algebra::Valuation>* w) -> std::string {
    if (!w || !*w) return "(none)";
    std::string s = "{";
    for (const auto& [k, v] : w->value()) {
        std::ostringstream os;
        os << v;
        s += (s.size() > 1 ? ", " : "") + k + " = " + os.str();
    }
    return s + "}";
}

}  // namespace test
