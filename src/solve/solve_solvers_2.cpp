// ── Definitions for <algebra/solve_solvers.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/solve/solve_solvers.hpp>

#include <cmath>
#include <cstdint>
#include <iterator>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace algebra::detail::solve {

auto solve_higher(std::vector<UExpr> coeffs) -> SolveResult {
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
        numeric_coeffs.push_back(c->num());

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

    // Trailing zeros may remain after the last division — re-trim.
    while (ci.size() > 1 && ci.back() == 0)
        ci.pop_back();

    // Quadratic remainder → exact quadratic solver (rational, irrational or
    // no real roots): completes the solve without a general cubic solver.
    if (ci.size() == 3) {
        auto qres = solve_quadratic_numeric(NumValue{ci[2]},
                                             NumValue{ci[1]},
                                             NumValue{ci[0]});
        if (qres.status == SolveStatus::Finite) {
            r.roots.insert(r.roots.end(), qres.roots.begin(), qres.roots.end());
            r.expr_roots.insert(r.expr_roots.end(),
                                 std::make_move_iterator(qres.expr_roots.begin()),
                                 std::make_move_iterator(qres.expr_roots.end()));
            r.status = SolveStatus::Finite;
            r.method = "rational_root (+quadratic factor)";
            return r;
        }
        if (qres.status == SolveStatus::None) {
            // The quadratic factor has no real roots: every real root was
            // already found by the rational-root search.
            r.status = SolveStatus::Finite;
            r.method = "rational_root (+quadratic factor: no real roots)";
            return r;
        }
    }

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
}  // namespace algebra::detail::solve
