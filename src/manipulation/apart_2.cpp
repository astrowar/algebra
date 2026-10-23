// ── Definitions for <algebra/apart.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/apart.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <numeric>
#include <vector>

namespace algebra::detail::apart {

auto solve_linear_system(std::vector<std::vector<Rational>> A,
                         std::vector<Rational> b)
    -> std::optional<std::vector<Rational>> {
    auto n_rows = A.size();
    auto n_cols = (n_rows > 0) ? A[0].size() : 0;
    if (n_rows == 0 || n_rows != b.size() || n_rows < n_cols)
        return std::nullopt;
    for (auto& row : A)
        if (row.size() != n_cols) return std::nullopt;

    // Gaussian elimination with partial pivoting.
    for (std::size_t col = 0; col < n_cols; ++col) {
        std::size_t pivot = col;
        for (std::size_t r = col + 1; r < n_rows; ++r)
            if (A[r][col] != Rational{0}) { pivot = r; break; }
        if (A[pivot][col] == Rational{0})
            return std::nullopt;
        if (pivot != col) {
            std::swap(A[pivot], A[col]);
            std::swap(b[pivot], b[col]);
        }
        auto inv = Rational{1} / A[col][col];
        for (std::size_t j = col; j < n_cols; ++j) A[col][j] = A[col][j] * inv;
        b[col] = b[col] * inv;
        for (std::size_t r = 0; r < n_rows; ++r) {
            if (r == col) continue;
            auto factor = A[r][col];
            if (factor == Rational{0}) continue;
            for (std::size_t j = col; j < n_cols; ++j)
                A[r][j] = A[r][j] - factor * A[col][j];
            b[r] = b[r] - factor * b[col];
        }
    }
    // Check consistency of extra rows (overdetermined case).
    for (std::size_t r = n_cols; r < n_rows; ++r) {
        if (b[r] != Rational{0})
            return std::nullopt;  // inconsistent
    }
    return b;  // solution in first n_cols entries (b has n_rows entries)
}

auto factor_degree(const CoefficientMap& f, const std::string& var)
    -> int {
    // The MAXIMUM exponent of `var`, not the first one found: a map is sorted by
    // monomial, so "first positive" reported x^2+x+1 as degree 1, which made the
    // partial-fraction system too small and therefore singular — `apart` refused
    // 1/(x^3-1) even though it factors over Q.
    int best = 0;
    for (const auto& [mon, c] : f) {
        (void)c;
        auto it = mon.find(var);
        if (it != mon.end() && it->second > best)
            best = static_cast<int>(it->second);
    }
    return best;
}
}  // namespace algebra::detail::apart
