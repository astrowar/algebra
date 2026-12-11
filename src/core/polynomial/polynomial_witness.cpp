// ── Definitions for <algebra/polynomial_witness.hpp> (compiled once, not per TU)──────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <polynomial.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_witness.hpp>

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::polynomial {

auto find_polynomial_witness(
        const CoefficientMap& pa, const CoefficientMap& pb,
        const std::map<SymbolId, unsigned>& symbol_regions,
        std::size_t max_degree )
    -> std::optional<Valuation> {
    auto delta = sub_map(pa, pb);
    if (!delta || delta->empty()) return std::nullopt;

    // Size bounds for the overflow-safe candidate pool: |a(v)| ≤ S_a·k^d_a
    // where k bounds candidate magnitude, d_a the total degree, S_a the sum
    // of absolute coefficients (a bound, computed inexact — only used to
    // reject, so conservatism is safe).
    auto size_of = [](const CoefficientMap& m, std::int64_t& degree,
                      long double& sum) {
        degree = 0;
        sum = 0.0L;
        for (const auto& [mon, c] : m) {
            std::int64_t s = 0;
            for (const auto& [name, deg] : mon) s += deg;
            degree = std::max(degree, s);
            sum += std::abs(static_cast<long double>(c.numerator()));
        }
    };
    std::int64_t d_a = 0, d_b = 0;
    long double S_a = 0.0L, S_b = 0.0L;
    size_of(pa, d_a, S_a);
    size_of(pb, d_b, S_b);

    // Candidate k is usable when both sides' certified values stay ≤ 2^62.
    const auto value_ok = [&](long double k) {
        const auto side = [&](std::int64_t d, long double S) {
            if (S <= 0.0L) return true;
            const long double e = std::log2(S);
            if (e > 62.0L) return false;
            if (k <= 1.0L) return true;
            return std::log2(k) * static_cast<long double>(d) <= 62.0L - e - 1e-6L;
        };
        return side(d_a, S_a) && side(d_b, S_b);
    };

    Valuation v;
    CoefficientMap m = *delta;
    while (true) {
        // Next variable (the LOWEST-priority one in the support) and its degree D —
        // selected by identity, priority asked of var_less() once instead of decoding.
        SymbolId x = kNoSymbol;
        std::int64_t D = 0;
        for (const auto& [mon, c] : m)
            for (const auto& [id, deg] : mon) {
                if (x == kNoSymbol || var_less(id, x)) x = id;
            }
        if (x == kNoSymbol) break;   // nonzero constant remainder: done
        for (const auto& [mon, c] : m)
            for (const auto& [id, deg] : mon)
                if (id == x) D = std::max(D, deg);
        if (D > static_cast<std::int64_t>(max_degree)) return std::nullopt;

        // Regions are keyed by the SAME identities this search walks: no name needed.
        const auto reg_it = symbol_regions.find(x);
        const unsigned region = reg_it != symbol_regions.end() ? reg_it->second : 7u;
        const auto allowed = [&](const Rational& t) {
            const unsigned r = t < Rational{0} ? 1u : (t == Rational{0} ? 2u : 4u);
            return (region & r) != 0u;
        };

        // Candidates 0, 1, -1, 2, -2, … — the first D+1 that are both
        // admissible for the context and in the exact-evaluation range.
        // (A region that excludes 0 must not stop the search: larger
        // magnitudes may still be admissible. For t ≥ 1, "nothing added"
        // means the pool is exhausted — regions are sign-based and
        // value_ok is monotone in t.)
        std::vector<Rational> cands;
        for (std::int64_t t = 0; cands.size() <= static_cast<std::size_t>(D); ++t) {
            if (t == 0) {
                if (allowed(Rational{0})) cands.push_back(Rational{0});
                continue;
            }
            const bool ok = value_ok(static_cast<long double>(t));
            bool any = false;
            if (ok && allowed(Rational{t})) { cands.push_back(Rational{t}); any = true; }
            if (ok && allowed(Rational{-t})) { cands.push_back(Rational{-t}); any = true; }
            if (!any) break;
        }
        if (cands.empty()) return std::nullopt;

        bool found = false;
        for (const auto& t : cands) {
            auto sub = substitute(m, x, t);
            if (!sub || sub->empty()) continue;   // killed or undecidable
            v[x] = t;   // a valuation ja e indexada por IDENTIDADE: nada a resolver
            m = std::move(*sub);
            found = true;
            break;
        }
        if (!found) return std::nullopt;
    }
    return v;
}
}  // namespace algebra::detail::polynomial
