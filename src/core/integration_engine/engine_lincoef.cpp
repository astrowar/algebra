// ── Integration Engine v2 — linear-algebra coeficients (#11): Gauss-Jordan particular solution ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/integration_engine/engine.hpp>
#include "core/integration_engine/engine_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <cstdint>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace detail {
auto poly_degree(const CoefficientMap& p, std::string_view var) -> int {
    int best = -1;
    for (const auto& [mon, c] : p) {
        (void)c;
        const auto d = static_cast<int>(detail::polynomial::degree_of_var(mon, var));
        if (d > best)
            best = d;
    }
    return best;
}

// Coefficient of var^r in a univariate map (0 when absent).
auto coeff_at(const CoefficientMap& p, int r, std::string_view var) -> Rational {
    for (const auto& [mon, c] : p) {
        if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == r
            && mon.size() == (r == 0 ? 0u : 1u))
            return c;
    }
    return Rational{0};
}

// The monomial var^e — the CONSTANT is the empty map, never {var:0}: a map keyed
// {x:0} has degree 0 but size 1, so every coefficient lookup keyed on size misses
// it and the column silently comes back all-zero.
auto mono_pow(std::string_view var, std::int64_t e) -> Monomial {
    return (e == 0) ? Monomial{} : Monomial{{std::string(var), e}};
}

// Rank-revealing Gauss-Jordan returning ONE solution of A·x = b (free columns stay
// zero), or nullopt on inconsistency. The #11 condition is singular BY CONSTRUCTION:
// f = c·φ is always in the kernel (f'φ − φ'f = 0 there), because adding c·φ to any
// solution only shifts F = f/φ by a constant — an antiderivative ambiguity, not an
// error. A plain "refuse when singular" solver therefore rejects every true case.
auto solve_particular(std::vector<std::vector<Rational>> A, std::vector<Rational> b)
    -> std::optional<std::vector<Rational>> {
    if (A.empty() || A.size() != b.size())
        return std::nullopt;
    const auto cols = A[0].size();
    if (cols == 0)
        return std::nullopt;
    for (const auto& row : A)
        if (row.size() != cols)
            return std::nullopt;

    std::vector<int> pivot_of(A.size(), -1);
    int pivot_row = 0;
    for (std::size_t col = 0; col < cols && pivot_row < static_cast<int>(A.size()); ++col) {
        int pick = -1;
        for (int r = pivot_row; r < static_cast<int>(A.size()); ++r)
            if (A[static_cast<std::size_t>(r)][col] != Rational{0}) {
                pick = r;
                break;
            }
        if (pick < 0)
            continue;                                   // this column is free
        std::swap(A[static_cast<std::size_t>(pick)], A[static_cast<std::size_t>(pivot_row)]);
        std::swap(b[static_cast<std::size_t>(pick)], b[static_cast<std::size_t>(pivot_row)]);
        auto& pr = A[static_cast<std::size_t>(pivot_row)];
        const auto inv = Rational{1} / pr[col];
        for (std::size_t j = col; j < cols; ++j)
            pr[j] = pr[j] * inv;
        b[static_cast<std::size_t>(pivot_row)] = b[static_cast<std::size_t>(pivot_row)] * inv;
        for (std::size_t r = 0; r < A.size(); ++r) {
            if (static_cast<int>(r) == pivot_row)
                continue;
            const auto factor = A[r][col];
            if (factor == Rational{0})
                continue;
            for (std::size_t j = col; j < cols; ++j)
                A[r][j] = A[r][j] - factor * pr[j];
            b[r] = b[r] - factor * b[static_cast<std::size_t>(pivot_row)];
        }
        pivot_of[static_cast<std::size_t>(pivot_row)] = static_cast<int>(col);
        ++pivot_row;
    }
    // Every eliminated-away row must read 0 = 0; anything else is inconsistent.
    for (int r = pivot_row; r < static_cast<int>(A.size()); ++r)
        if (b[static_cast<std::size_t>(r)] != Rational{0})
            return std::nullopt;
    std::vector<Rational> x(cols, Rational{0});
    for (int r = 0; r < pivot_row; ++r)
        x[static_cast<std::size_t>(pivot_of[static_cast<std::size_t>(r)])]
            = b[static_cast<std::size_t>(r)];
    // Residual check: elimination can only be trusted if the chosen particular
    // solution actually satisfies A·x = b. Free columns were set to zero by fiat,
    // so this is what turns "some solution" into "THE equation holds".
    for (std::size_t r = 0; r < A.size(); ++r) {
        Rational acc{0};
        for (std::size_t c = 0; c < cols; ++c)
            acc = acc + A[r][c] * x[c];
        if (acc != b[r])
            return std::nullopt;
    }
    return x;
}

} // namespace detail
} // namespace algebra::engine
