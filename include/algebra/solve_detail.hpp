#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// Term classification (via matching) and the per-degree solvers used by
// solve(). Internal: include <algebra/solve.hpp>, not this header — it
// assumes SolveResult is already declared by solve.hpp before the include.

#include <algebra/expr.hpp>
#include <algebra/matching.hpp>
#include <algebra/parser.hpp>

#include <cmath>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

struct SolveResult {
    bool        solved = false;
    std::vector<std::string> roots;
    std::string method;
};

// ── Term classification via matching ──────────────────────────────────────────

namespace detail {

// Attempt to match a single term (no Add/Sub at top level) against
// known polynomial-term shapes. Returns (coefficient, degree) on success.
//
// Patterns tried (in order):
//   1. Number(c)                → (c, 0)
//   2. var^n                    → (1, n)
//   3. a * var^n                → (a, n)
//   4. var                      → (1, 1)
//   5. a * var                  → (a, 1)
//   6. -(a * var^n) / -var^n    → (-a, n)  [Neg wrapper]

template <Numeric N>
struct TermInfo {
    N   coeff{};
    int degree = 0;
};

// Extract the numeric value from a binding that should be a Number node.
template <Numeric N>
[[nodiscard]] auto binding_as_number(const std::shared_ptr<const Expr<N>>& e) -> std::optional<N> {
    if (!e) return std::nullopt;
    if (e->op == Expr<N>::Op::Number) return e->value;
    return std::nullopt;
}

// Classify a single term using match() against polynomial-term patterns.
// Tries patterns in order of specificity:
//   1. a*x^n  → degree n, coeff a
//   2. x^n    → degree n, coeff 1
//   3. a*x    → degree 1, coeff a
//   4. x      → degree 1, coeff 1
//   5. a      → degree 0, coeff a

template <Numeric N>
[[nodiscard]] auto classify_term(const Expr<N>& term, std::string_view var)
    -> std::optional<TermInfo<N>> {
    using E = Expr<N>;
    const std::string v{var};   // pattern strings below need std::string

    // Handle Neg wrapper
    const E* target = &term;
    bool negated = false;
    if (term.op == E::Op::Neg) {
        target = term.lhs.get();
        negated = true;
    }

    auto apply_sign = [&](N c) -> N { return negated ? -c : c; };

    // Pattern 1: a * x^n  (explicit coefficient + power ≥ 2)
    {
        auto pat = parse<N>(v + "^n"); // x^n
        auto pat_mul = E::mul(E::variable("a"), std::move(pat));
        auto res = match(*target, *pat_mul, {"a", "n"});
        if (res.matched) {
            auto a = binding_as_number<N>(res.bindings["a"]);
            auto n = binding_as_number<N>(res.bindings["n"]);
            if (a && n && static_cast<int>(*n) >= 2)
                return TermInfo<N>{apply_sign(*a), static_cast<int>(*n)};
        }
    }

    // Pattern 2: x^n  (implicit coefficient 1, power ≥ 2)
    {
        auto pat = parse<N>(v + "^n");
        auto res = match(*target, *pat, {"n"});
        if (res.matched) {
            auto n = binding_as_number<N>(res.bindings["n"]);
            if (n && static_cast<int>(*n) >= 2)
                return TermInfo<N>{apply_sign(N{1}), static_cast<int>(*n)};
        }
    }

    // Pattern 3: a * x  (linear with explicit coefficient)
    {
        auto pat = parse<N>("a*" + v);
        auto res = match(*target, *pat, {"a"});
        if (res.matched) {
            auto a = binding_as_number<N>(res.bindings["a"]);
            if (a)
                return TermInfo<N>{apply_sign(*a), 1};
        }
    }

    // Pattern 4: x  (bare variable, coeff=1, degree=1)
    if (target->op == E::Op::Variable && target->name == var)
        return TermInfo<N>{apply_sign(N{1}), 1};

    // Pattern 5: a  (constant)
    if (target->op == E::Op::Number)
        return TermInfo<N>{apply_sign(target->value), 0};

    return std::nullopt;
}

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
template <Numeric N>
auto walk_add_tree(const Expr<N>& node, std::string_view var,
                   std::vector<TermInfo<N>>& out) -> bool {
    using E = Expr<N>;
    if (node.op == E::Op::Add) {
        if (!walk_add_tree(*node.lhs, var, out)) return false;
        if (!walk_add_tree(*node.rhs, var, out)) return false;
        return true;
    }
    // Base case: single term
    auto info = classify_term(node, var);
    if (!info) return false;
    out.push_back(*info);
    return true;
}

} // namespace detail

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

} // namespace algebra
