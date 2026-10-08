#pragma once
// ── Equation solver — per-degree solvers ─────────────────────────────────────
// solve_linear / solve_quadratic / solve_higher (rational root theorem +
// synthetic division). Split out of solve_detail.hpp; requires SolveResult
// from <algebra/solve_detail.hpp>.
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/solve_detail.hpp>

#include <concepts>
#include <cmath>
#include <cstdint>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace algebra {

// ── Solvers by degree ─────────────────────────────────────────────────────────
namespace detail {

template <Numeric N>
auto solve_linear(N a, N b) -> SolveResult {
    if (a == N{0})
        throw std::runtime_error{"solve: degenerate linear equation"};
    auto x = -b / a;
    std::ostringstream os;
    os << x;
    return {true, {os.str()}, "linear"};
}

template <Numeric N>
auto solve_quadratic(N a, N b, N c) -> SolveResult {
    if (a == N{0})
        throw std::runtime_error{"solve: degenerate quadratic"};

    auto disc = b * b - N{4} * a * c;

    if constexpr (std::same_as<N, int> || std::same_as<N, Rational>) {
        if (disc < N{0})
            return {true, {"no real roots"}, "quadratic"};

        // Perfect square check
        auto isqrt = [](std::int64_t v) -> std::optional<std::int64_t> {
            if (v < 0) return std::nullopt;
            std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(v)));
            while (r * r < v) ++r;
            while (r > 0 && r * r > v) --r;
            if (r * r == v) return r;
            return std::nullopt;
        };

        std::int64_t d_num, d_den;
        if constexpr (std::same_as<N, Rational>) {
            d_num = disc.numerator();
            d_den = disc.denominator();
        } else {
            d_num = static_cast<std::int64_t>(disc);
            d_den = 1;
        }

        auto sn = isqrt(d_num);
        auto sd = isqrt(d_den);
        if (sn && sd) {
            auto sqrt_disc = Rational{*sn, *sd};
            auto x1 = (-b + N{sqrt_disc}) / (N{2} * a);
            auto x2 = (-b - N{sqrt_disc}) / (N{2} * a);
            std::ostringstream o1, o2;
            o1 << x1; o2 << x2;
            if (x1 == x2)
                return {true, {o1.str()}, "quadratic"};
            return {true, {o1.str(), o2.str()}, "quadratic"};
        }

        // Irrational
        std::ostringstream os;
        if constexpr (std::same_as<N, Rational>) {
            os << "(-" << b << " ± " << disc << "^(1/2)) / (" << N{2} << " * " << a << ")";
        } else {
            os << "(-" << b << " ± sqrt(" << disc << ")) / " << (N{2} * a);
        }
        return {true, {os.str()}, "quadratic (irrational)"};
    } else {
        // Floating point
        double d = static_cast<double>(disc);
        if (d < 0)
            return {true, {"no real roots"}, "quadratic"};
        double sd = std::sqrt(d);
        double x1 = (static_cast<double>(-b) + sd) / (2.0 * static_cast<double>(a));
        double x2 = (static_cast<double>(-b) - sd) / (2.0 * static_cast<double>(a));
        std::ostringstream o1, o2;
        o1.precision(12); o1 << x1;
        o2.precision(12); o2 << x2;
        if (std::abs(x1 - x2) < 1e-12)
            return {true, {o1.str()}, "quadratic"};
        return {true, {o1.str(), o2.str()}, "quadratic"};
    }
}

// Rational root theorem + synthetic division for degree ≥ 3.
template <Numeric N>
auto solve_higher(std::vector<N> coeffs) -> SolveResult {
    std::vector<std::string> roots;

    auto eval = [](const std::vector<N>& c, N x) -> N {
        N r = c.back();
        for (int i = static_cast<int>(c.size()) - 2; i >= 0; --i)
            r = r * x + c[i];
        return r;
    };

    auto synthetic_div = [](std::vector<N> c, N r) -> std::vector<N> {
        // Coeffs are [a_0, a_1, ..., a_{n-1}] (low to high).
        // Dividing by (x - r): q[n-2] = c[n-1], q[i-1] = c[i] + r*q[i]
        std::size_t n = c.size();
        std::vector<N> q(n - 1);
        q[n - 2] = c[n - 1];
        for (std::size_t i = n - 2; i >= 1; --i)
            q[i - 1] = c[i] + r * q[i];
        return q;
    };

    auto divisors = [](N v) -> std::vector<N> {
        std::vector<N> d;
        auto av = v < N{0} ? -v : v;
        if (av == N{0}) return d;
        for (N i = 1; i * i <= av; ++i) {
            if (av % i == N{0}) {
                d.push_back(i);
                if (i != av / i) d.push_back(av / i);
            }
        }
        return d;
    };

    int attempts = 0;
    while (coeffs.size() > 1 && attempts < 100) {
        // Trim leading zeros
        while (coeffs.size() > 1 && coeffs.back() == N{0})
            coeffs.pop_back();
        if (coeffs.size() <= 1) break;

        auto& lead = coeffs.back();
        auto& const_term = coeffs[0];

        auto p_factors = divisors(const_term);
        auto q_factors = divisors(lead);
        if (p_factors.empty() || q_factors.empty()) break;

        bool found = false;
        for (auto& p : p_factors) {
            for (auto& q : q_factors) {
                for (N sign : {N{1}, N{-1}}) {
                    auto cand = sign * p / q;
                    if (eval(coeffs, cand) == N{0}) {
                        std::ostringstream os;
                        os << cand;
                        roots.push_back(os.str());
                        coeffs = synthetic_div(std::move(coeffs), cand);
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            if (found) break;
        }
        if (!found) break;
        ++attempts;
    }

    if (roots.empty())
        return {false, {}, "no rational roots"};

    // Check if remaining polynomial is non-trivial
    if (coeffs.size() > 1) {
        // Remaining factor has no rational roots — note it
        std::ostringstream os;
        os << "(+" << coeffs.size() - 1 << " remaining degree)";
        return {true, roots, "rational_root " + os.str()};
    }

    return {true, roots, "rational_root"};
}

} // namespace detail
}  // namespace algebra
