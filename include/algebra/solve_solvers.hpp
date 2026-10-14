#pragma once
// ── Equation solver — per-degree solvers ─────────────────────────────────────
// solve_linear / solve_quadratic / solve_higher (rational root theorem +
// synthetic division). Split out of solve_detail.hpp; requires SolveResult
// from <algebra/solve_detail.hpp>.
//
// Coefficients are NumValue. Exact kinds (Int/Rational) get exact roots
// (perfect-square discriminant → closed form, else an "irrational" form);
// a Real coefficient anywhere switches the quadratic to the double path.
// solve_higher requires integral coefficients for the rational root theorem.
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/solve_detail.hpp>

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
namespace solve {

inline auto solve_linear(NumValue a, NumValue b) -> SolveResult {
    if (a == NumValue{std::int64_t{0}})
        throw std::runtime_error{"solve: degenerate linear equation"};
    auto x = -b / a;
    std::ostringstream os;
    os << x;
    SolveResult r;
    r.status = SolveStatus::Finite;
    r.expr_roots.push_back(Expr::number(x));
    r.roots.push_back(os.str());
    r.method = "linear";
    return r;
}

inline auto solve_quadratic(NumValue a, NumValue b, NumValue c) -> SolveResult {
    if (a == NumValue{std::int64_t{0}})
        throw std::runtime_error{"solve: degenerate quadratic"};

    const NumValue disc = b * b - NumValue{std::int64_t{4}} * a * c;

    // Real coefficients → floating-point path.
    if (a.is_real() || b.is_real() || c.is_real() || disc.is_real()) {
        double da = a.to_real(), db = b.to_real(), dc = c.to_real();
        double d = db * db - 4.0 * da * dc;
        SolveResult r;
        r.method = "quadratic";
        if (d < 0) {
            r.status = SolveStatus::None;
            r.roots.push_back("no real roots");
            return r;
        }
        double sd = std::sqrt(d);
        double x1 = (-db + sd) / (2.0 * da);
        double x2 = (-db - sd) / (2.0 * da);
        std::ostringstream o1, o2;
        o1.precision(12); o1 << x1;
        o2.precision(12); o2 << x2;
        r.status = SolveStatus::Finite;
        r.expr_roots.push_back(Expr::number(NumValue{x1}));
        r.roots.push_back(o1.str());
        if (std::abs(x1 - x2) >= 1e-12) {
            r.expr_roots.push_back(Expr::number(NumValue{x2}));
            r.roots.push_back(o2.str());
        }
        return r;
    }

    // Exact path: discriminant < 0 → no real roots.
    if (disc < NumValue{std::int64_t{0}}) {
        SolveResult r;
        r.status = SolveStatus::None;
        r.roots.push_back("no real roots");
        r.method = "quadratic";
        return r;
    }

    std::int64_t d_num = disc.is_rational() ? disc.q.numerator() : disc.i;
    std::int64_t d_den = disc.is_rational() ? disc.q.denominator() : 1;

    // Perfect square → closed-form rational roots.
    auto sn = expr::isqrt(d_num);
    auto sd = expr::isqrt(d_den);
    if (sn && sd) {
        auto sqrt_disc = NumValue{Rational{*sn, *sd}};
        auto x1 = (-b + sqrt_disc) / (NumValue{std::int64_t{2}} * a);
        auto x2 = (-b - sqrt_disc) / (NumValue{std::int64_t{2}} * a);
        std::ostringstream o1, o2;
        o1 << x1; o2 << x2;
        SolveResult r;
        r.status = SolveStatus::Finite;
        r.method = "quadratic";
        r.expr_roots.push_back(Expr::number(x1));
        r.roots.push_back(o1.str());
        if (x1 != x2) {
            r.expr_roots.push_back(Expr::number(x2));
            r.roots.push_back(o2.str());
        }
        return r;
    }

    // Irrational
    std::ostringstream os;
    if (disc.is_rational())
        os << "(-" << b << " ± " << disc << "^(1/2)) / (" << NumValue{std::int64_t{2}} << " * " << a << ")";
    else
        os << "(-" << b << " ± sqrt(" << disc << ")) / " << (NumValue{std::int64_t{2}} * a);
    SolveResult r;
    r.status = SolveStatus::Finite;
    r.roots.push_back(os.str());
    r.method = "quadratic (irrational)";
    return r;
}

// Rational root theorem + synthetic division for degree ≥ 3.
// Requires integral coefficients (Int, or Rational/Real with a whole value).
inline auto solve_higher(std::vector<NumValue> coeffs) -> SolveResult {
    // Reduce to int64 coefficients.
    std::vector<std::int64_t> ci;
    ci.reserve(coeffs.size());
    for (auto& c : coeffs) {
        auto v = c.as_int();
        if (!v) {
            SolveResult r;
            r.status = SolveStatus::Unknown;
            r.method = "no rational roots";
            return r;
        }
        ci.push_back(*v);
    }

    auto eval = [](const std::vector<std::int64_t>& c, std::int64_t x) -> std::int64_t {
        std::int64_t r = c.back();
        for (int i = static_cast<int>(c.size()) - 2; i >= 0; --i)
            r = r * x + c[i];
        return r;
    };

    auto synthetic_div = [](std::vector<std::int64_t> c, std::int64_t r)
        -> std::vector<std::int64_t> {
        // Coeffs are [a_0, a_1, ..., a_{n-1}] (low to high).
        // Dividing by (x - r): q[n-2] = c[n-1], q[i-1] = c[i] + r*q[i]
        std::size_t n = c.size();
        std::vector<std::int64_t> q(n - 1);
        q[n - 2] = c[n - 1];
        for (std::size_t i = n - 2; i >= 1; --i)
            q[i - 1] = c[i] + r * q[i];
        return q;
    };

    auto divisors = [](std::int64_t v) -> std::vector<std::int64_t> {
        std::vector<std::int64_t> d;
        auto av = v < 0 ? -v : v;
        if (av == 0) return d;
        for (std::int64_t i = 1; i * i <= av; ++i) {
            if (av % i == 0) {
                d.push_back(i);
                if (i != av / i) d.push_back(av / i);
            }
        }
        return d;
    };

    std::vector<std::string> roots;
    int attempts = 0;
    while (ci.size() > 1 && attempts < 100) {
        // Trim leading zeros
        while (ci.size() > 1 && ci.back() == 0)
            ci.pop_back();
        if (ci.size() <= 1) break;

        auto& lead = ci.back();
        auto& const_term = ci[0];

        auto p_factors = divisors(const_term);
        auto q_factors = divisors(lead);
        if (p_factors.empty() || q_factors.empty()) break;

        bool found = false;
        for (auto p : p_factors) {
            for (auto q : q_factors) {
                for (std::int64_t sign : {1, -1}) {
                    auto cand = sign * p / q;
                    if (eval(ci, cand) == 0) {
                        std::ostringstream os;
                        os << cand;
                        roots.push_back(os.str());
                        ci = synthetic_div(std::move(ci), cand);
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

    if (roots.empty()) {
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "no rational roots";
        return r;
    }

    // Build expr_roots from the found string roots.
    SolveResult r;
    for (auto& s : roots) {
        auto e = parse(s);
        r.expr_roots.push_back(std::move(e));
    }
    r.roots = roots;

    // Check if remaining polynomial is non-trivial.
    if (ci.size() > 1) {
        std::ostringstream os;
        os << "(+" << ci.size() - 1 << " remaining degree)";
        r.status = SolveStatus::Partial;
        r.method = "rational_root " + os.str();
        return r;
    }

    r.status = SolveStatus::Finite;
    r.method = "rational_root";
    return r;
}

}  // namespace solve
}  // namespace detail
}  // namespace algebra
