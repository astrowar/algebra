#pragma once
// ── Equation solver — per-degree solvers ─────────────────────────────────────
// solve_linear / solve_quadratic / solve_higher. Coefficients are Expr trees,
// which allows symbolic (parameter) coefficients. When all coefficients are
// simple Number leaves, a fast-path uses the existing numeric logic.
// Internal: include <algebra/solve.hpp>.
//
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

// Helper: check if all coefficients are simple Number leaves.
[[nodiscard]] inline auto all_numeric(const std::vector<std::unique_ptr<Expr>>& coeffs) -> bool {
    for (const auto& c : coeffs)
        if (c->op != Expr::Op::Number) return false;
    return true;
}

// ── Linear: a*x + b = 0 → x = -b/a ───────────────────────────────────────────

inline auto solve_linear(std::unique_ptr<Expr> a, std::unique_ptr<Expr> b)
    -> SolveResult {
    auto x = algebra::simplify(Expr::div(Expr::neg(std::move(b)), std::move(a)));
    SolveResult r;
    r.status = SolveStatus::Finite;
    r.roots.push_back(x->print());
    r.expr_roots.push_back(std::move(x));
    r.method = "linear";
    return r;
}

// ── Quadratic: a*x² + b*x + c = 0 ────────────────────────────────────────────

// Forward declaration: numeric version (NumValue coefficients).
inline auto solve_quadratic_numeric(NumValue a, NumValue b, NumValue c) -> SolveResult;

// Symbolic version: works with Expr coefficients.
inline auto solve_quadratic(std::unique_ptr<Expr> a, std::unique_ptr<Expr> b,
                             std::unique_ptr<Expr> c) -> SolveResult {
    // Numeric fast-path: all coefficients are simple Number leaves.
    if (a->op == Expr::Op::Number && b->op == Expr::Op::Number
        && c->op == Expr::Op::Number) {
        return solve_quadratic_numeric(a->num, b->num, c->num);
    }

    // Symbolic path: x = (-b ± sqrt(b² - 4ac)) / (2a)
    auto a_clone = a->clone();
    auto b_clone = b->clone();
    auto c_clone = c->clone();

    auto b_sq = Expr::mul(std::move(b_clone), b->clone());
    auto ac = Expr::mul(std::move(a_clone), std::move(c_clone));
    auto four_ac = Expr::mul(Expr::number_int(4), std::move(ac));
    auto disc = Expr::sub(std::move(b_sq), std::move(four_ac));
    std::vector<std::unique_ptr<Expr>> sqrt_args;
    sqrt_args.push_back(std::move(disc));
    auto sqrt_disc = Expr::apply("sqrt", std::move(sqrt_args));

    auto neg_b = Expr::neg(b->clone());
    auto sqrt_disc_clone = sqrt_disc->clone();
    auto two_a = Expr::mul(Expr::number_int(2), a->clone());
    auto x1 = Expr::div(Expr::add(std::move(neg_b), std::move(sqrt_disc)), std::move(two_a));

    auto neg_b2 = Expr::neg(b->clone());
    auto two_a2 = Expr::mul(Expr::number_int(2), a->clone());
    auto x2 = Expr::div(Expr::sub(std::move(neg_b2), std::move(sqrt_disc_clone)), std::move(two_a2));

    SolveResult r;
    r.status = SolveStatus::Finite;
    r.roots.push_back(x1->print());
    r.roots.push_back(x2->print());
    r.expr_roots.push_back(algebra::simplify(std::move(x1)));
    r.expr_roots.push_back(algebra::simplify(std::move(x2)));
    r.method = "quadratic (symbolic)";
    return r;
}

// Numeric quadratic solver (NumValue coefficients).
inline auto solve_quadratic_numeric(NumValue a, NumValue b, NumValue c) -> SolveResult {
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

// ── Higher degree: rational root theorem + synthetic division ─────────────────

inline auto solve_higher(std::vector<std::unique_ptr<Expr>> coeffs) -> SolveResult {
    // Symbolic coefficients → not supported for degree ≥ 3.
    if (!all_numeric(coeffs)) {
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "symbolic coefficients not supported for degree >= 3";
        return r;
    }

    // Numeric path: extract NumValues.
    std::vector<NumValue> numeric_coeffs;
    for (const auto& c : coeffs)
        numeric_coeffs.push_back(c->num);

    // Reduce to int64 coefficients.
    std::vector<std::int64_t> ci;
    ci.reserve(numeric_coeffs.size());
    for (auto& c : numeric_coeffs) {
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

    SolveResult r;
    for (auto& s : roots) {
        auto e = parse(s);
        r.expr_roots.push_back(std::move(e));
    }
    r.roots = roots;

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
