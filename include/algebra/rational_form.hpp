#pragma once
// ── Rational functions — form + internal helpers (Phase 4) ───────────────────
// RationalForm (exact (num, den) polynomial pair) and the detail helpers
// (degree/bounds checks, symbol collection). Split out of rational.hpp.
#include <algebra/domain.hpp>
#include <algebra/polynomial.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace algebra {
namespace detail {
namespace rational {
// An exact quotient of multivariate polynomials. An empty map is the zero
// polynomial, so `den` empty means "undefined everywhere" (e.g. 1/0).
struct RationalForm {
    polynomial::CoefficientMap num{{polynomial::Monomial{}, Rational{1}}};
    polynomial::CoefficientMap den{{polynomial::Monomial{}, Rational{1}}};

    [[nodiscard]] auto zero_denominator() const -> bool { return den.empty(); }
};

[[nodiscard]] inline auto monomial_degree(const polynomial::Monomial& m) -> std::int64_t {
    std::int64_t d = 0;
    for (const auto& [name, deg] : m) d += deg;
    return d;
}

// Bounded: fits the resource limits of the rational tier.
[[nodiscard]] inline auto map_within(const polynomial::CoefficientMap& m, int max_monomials,
                                     int max_degree) -> bool {
    if (static_cast<int>(m.size()) > max_monomials) return false;
    for (const auto& [mon, c] : m)
        if (monomial_degree(mon) > max_degree) return false;
    return true;
}

inline auto collect_symbols(const Expr& e,
                            std::set<std::string>& out) -> void {
    using E = Expr;
    switch (e.op) {
        case E::Op::Number:   break;
        case E::Op::Variable: out.insert(e.name); break;
        case E::Op::Neg:      collect_symbols(*e.lhs, out); break;
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Div:
        case E::Op::Pow:      collect_symbols(*e.lhs, out);
                              collect_symbols(*e.rhs, out);
                              break;
        case E::Op::Apply:
            for (const auto& a : e.args) collect_symbols(*a, out);
            break;
    }
}

}  // namespace rational
}  // namespace detail
}  // namespace algebra
