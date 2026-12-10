// ── Definitions for <algebra/solve_solvers.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/core/text_sink.hpp>
#include <algebra/numeric/int128.hpp>
#include <algebra/solve/solve_solvers.hpp>

#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/polynomial/polynomial_gcd.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>

#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::solve {
namespace {

// A coefficient map that is empty or entirely zero represents the polynomial 0.
auto is_zero_map(const polynomial::CoefficientMap& m) -> bool {
    for (const auto& [mon, v] : m)
        if (v != Rational{0}) return false;
    return true;
}

// Content-GCD factoring (TODO_CAPACIDAD.md §2 item 3): fold the checked
// multivariate GCD over the non-zero coefficients; when it is non-constant,
// divide every coefficient by it. Returns false when the coefficients are not
// polynomials in the remaining variables, when the GCD refuses (overflow /
// resource limit — a refusal is never read as "coprime"), or when the GCD is a
// unit (nothing to divide out). `gcd_str` receives the printed GCD on success.
auto divide_content(std::vector<UExpr>& coeffs, std::string& gcd_str) -> bool {
    std::optional<polynomial::CoefficientMap> g;
    for (const auto& c : coeffs) {
        polynomial::CoefficientMap m;
        if (!polynomial::try_to_polynomial(*c, m)) return false;
        if (is_zero_map(m)) continue;
        if (!g) { g = std::move(m); continue; }
        auto res = poly_ops::gcd_multivariate_checked(*g, m);
        if (!res.completed()) return false;
        g = std::move(res.value);
    }
    if (!g || is_zero_map(*g) || polynomial::is_unit(*g)) return false;

    std::vector<UExpr> reduced;
    reduced.reserve(coeffs.size());
    for (const auto& c : coeffs) {
        polynomial::CoefficientMap m;
        if (!polynomial::try_to_polynomial(*c, m) || is_zero_map(m)) {
            reduced.push_back(Expr::number_int(0));
            continue;
        }
        auto [q, r] = poly_ops::divide(m, *g);
        if (!is_zero_map(r)) return false;   // GCD must divide exactly
        // from_polynomial emits Neg(Number) for negative constants; fold them
        // back to plain Number leaves so the reduced vector stays all-numeric
        // when the content division landed on numeric coefficients.
        reduced.push_back(algebra::simplify(polynomial::from_polynomial(std::move(q))));
    }
    gcd_str = polynomial::from_polynomial(*g)->print();
    coeffs = std::move(reduced);
    return true;
}

}  // namespace

auto solve_higher(std::vector<UExpr> coeffs) -> SolveResult {
    // Symbolic coefficients → no parametric formula for degree ≥ 3. Report a
    // Partial with an explicit reason (TODO_CAPACIDAD.md §2: never a silent
    // Unknown).
    if (!all_numeric(coeffs)) {
        // Divide out a non-constant content GCD of the coefficients first:
        // a*(x^3 + x) becomes the numeric x^3 + x. The roots are those of the
        // reduced polynomial under the assumption content ≠ 0 (content = 0
        // makes the whole polynomial identically zero); the method says so.
        std::string gcd_str;
        if (divide_content(coeffs, gcd_str)) {
            auto r = solve_higher(std::move(coeffs));
            r.method = "content-gcd(" + gcd_str
                     + ") divided out, roots assume content != 0"
                     + (r.method.empty() ? std::string()
                                         : "; " + r.method);
            return r;
        }
        SolveResult r;
        r.status = SolveStatus::Partial;
        r.method = "symbolic coefficients: no parametric formula for degree >= 3 "
                   "(rational-root search requires numeric coefficients)";
        return r;
    }

    // Numeric path: extract NumValues.
    std::vector<NumValue> numeric_coeffs;
    for (const auto& c : coeffs)
        numeric_coeffs.push_back(c->num());

    const std::size_t degree = numeric_coeffs.size() - 1;

    // Closed-form dispatch by coefficient count (shared by the exact and
    // real paths): 4 coefficients = cubic, 5 = quartic.
    auto closed_form = [&](std::vector<std::int64_t> ci) -> SolveResult {
        if (ci.size() == 4) {
            return solve_cubic_numeric(NumValue{ci[3]}, NumValue{ci[2]},
                                       NumValue{ci[1]}, NumValue{ci[0]});
        }
        if (ci.size() == 5) {
            return solve_quartic_numeric(NumValue{ci[4]}, NumValue{ci[3]},
                                         NumValue{ci[2]}, NumValue{ci[1]},
                                         NumValue{ci[0]});
        }
        SolveResult r;
        r.status = SolveStatus::Partial;
        detail::text::Sink os;
        os.put("no rational roots (+");
        os.put_size(ci.size() - 1);
        os.put(" remaining degree)");
        r.method = os.str();
        return r;
    };

    // Real (floating) coefficients: the rational-root theorem does not apply;
    // go straight to Cardano/Ferrari.
    bool any_real = false;
    for (const auto& c : numeric_coeffs)
        any_real = any_real || c.is_real();
    if (any_real) {
        if (degree == 3)
            return solve_cubic_numeric(numeric_coeffs[3], numeric_coeffs[2],
                                       numeric_coeffs[1], numeric_coeffs[0]);
        if (degree == 4)
            return solve_quartic_numeric(numeric_coeffs[4], numeric_coeffs[3],
                                         numeric_coeffs[2], numeric_coeffs[1],
                                         numeric_coeffs[0]);
        SolveResult r;
        r.status = SolveStatus::Partial;
        detail::text::Sink os;
        os.put("real coefficients: degree ");
        os.put_int(degree);
        os.put(" beyond Cardano/Ferrari");
        r.method = os.str();
        return r;
    }

    // Exact path: scale rational coefficients to int64 (LCM of denominators),
    // guarded against overflow.
    std::vector<std::int64_t> ci;
    {
        std::int64_t lcm = 1;
        for (const auto& c : numeric_coeffs) {
            if (!c.ok()) {
                SolveResult r;
                r.status = SolveStatus::Unknown;
                r.method = "coefficient overflow";
                return r;
            }
            if (c.is_rational()) {
                auto d = c.to_rational().denominator();
                std::int64_t g = std::gcd(lcm, d);
                lcm = lcm / g * d;
            }
        }
        // Overflow guard: numerator * lcm must fit int64 (128-bit check).
        bool fits = true;
        ci.reserve(numeric_coeffs.size());
        for (const auto& c : numeric_coeffs) {
            auto rat = c.to_rational();
            auto prod = static_cast<Int128>(rat.numerator()) * lcm;
            auto scaled = prod / rat.denominator();
            if (scaled > std::numeric_limits<std::int64_t>::max()
                || scaled < std::numeric_limits<std::int64_t>::min()) {
                fits = false;
                break;
            }
            ci.push_back(static_cast<std::int64_t>(scaled));
        }
        if (!fits || lcm <= 0) {
            SolveResult r;
            r.status = SolveStatus::Unknown;
            r.method = "coefficient overflow (cannot scale to int64)";
            return r;
        }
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
                        roots.push_back(std::to_string(cand));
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

    SolveResult r;
    // Repeated rational roots arrive once per extraction (e.g. (x-1)^3 finds
    // "1" three times): keep the first occurrence only.
    {
        std::vector<std::string> seen;
        std::vector<std::string> uniq;
        for (auto& s : roots)
            if (std::find(seen.begin(), seen.end(), s) == seen.end()) {
                seen.push_back(s);
                uniq.push_back(std::move(s));
            }
        roots = std::move(uniq);
    }
    for (auto& s : roots) {
        auto e = parse(s);
        r.expr_roots.push_back(std::move(e));
    }
    r.roots = roots;

    // Trailing zeros may remain after the last division — re-trim.
    while (ci.size() > 1 && ci.back() == 0)
        ci.pop_back();

    // Quadratic remainder → exact quadratic solver (rational, irrational or
    // no real roots): completes the solve.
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
            r.method = roots.empty() ? qres.method
                                     : "rational_root (+quadratic factor)";
            return r;
        }
        if (qres.status == SolveStatus::None) {
            // The quadratic factor has no real roots: every real root was
            // already found by the rational-root search.
            r.status = SolveStatus::Finite;
            r.method = roots.empty()
                ? qres.method
                : "rational_root (+quadratic factor: no real roots)";
            return r;
        }
    }

    // Cubic / quartic remainder → Cardano / Ferrari (TODO_CAPACIDAD.md §2).
    if (ci.size() == 4 || ci.size() == 5) {
        auto cres = closed_form(ci);
        if (cres.status == SolveStatus::Finite) {
            r.roots.insert(r.roots.end(), cres.roots.begin(), cres.roots.end());
            r.expr_roots.insert(r.expr_roots.end(),
                                 std::make_move_iterator(cres.expr_roots.begin()),
                                 std::make_move_iterator(cres.expr_roots.end()));
            r.status = SolveStatus::Finite;
            r.method = roots.empty()
                ? cres.method
                : std::string("rational_root (+") + (ci.size() == 4 ? "cubic" : "quartic")
                    + " factor)";
            return r;
        }
        if (cres.status == SolveStatus::None) {
            // Irreducible cubic/quartic with no real roots: the rational
            // roots found are all of them.
            r.status = SolveStatus::Finite;
            r.method = roots.empty()
                ? "no real roots"
                : "rational_root (no real roots in the remaining factor)";
            return r;
        }
    }

    if (ci.size() > 1) {
        detail::text::Sink os;
        os.put("(+");
        os.put_size(ci.size() - 1);
        os.put(" remaining degree)");
        r.status = SolveStatus::Partial;
        r.method = (roots.empty() ? std::string("no rational roots ")
                                  : std::string("rational_root ")) + os.str();
        return r;
    }

    r.status = SolveStatus::Finite;
    r.method = "rational_root";
    return r;
}
}  // namespace algebra::detail::solve