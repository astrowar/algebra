// ── Definitions for <algebra/eliminate.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
//
// Resultant-based elimination: the Sylvester matrix of two polynomial
// equations in the target variable; its determinant is the eliminant
// (resultant) on the remaining variables. The matrix is ≤ 6×6 (total
// degree in the variable ≤ 6); the determinant is the full permutation
// expansion (factorial, no division — exact over the coefficient ring).
//
#include <algebra/eliminate/eliminate.hpp>
#include <algebra/polynomial/polynomial.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::eliminate {

// ── Coefficient collection ─────────────────────────────────────────────────────
// Coefficients of E as a univariate polynomial in `var`, ascending powers
// [c_0, c_1, ..., c_n], each c_i an Expr tree (possibly symbolic).
// nullopt when E is not a polynomial in `var`: division by `var`, an
// application with `var` in its arguments, a non-integer exponent of `var`,
// or a product of two factors that both contain `var`.
auto poly_coeffs_in(const Expr& e, std::string_view var)
    -> std::optional<std::vector<UExpr>> {
    using E = Expr;
    std::map<int, UExpr> terms;  // degree → accumulated coefficient

    // Bound for a single var^k factor. The Sylvester path is documented for
    // total degree ≤ 6; anything beyond this is out of its range and refused.
    constexpr std::int64_t kMaxResultantVarDegree = 32;

    // Fold one factor into (coeff, degree). `sign` is ±1.
    // The target signature must mirror the lambda's parameters exactly
    // (incl. references): GCC rejects the lambda→std::function conversion
    // when a by-value parameter can't bind to the lambda's reference one.
    std::function<bool(const E&, std::int64_t, UExpr&, int&)> factor =
        [&](const E& n, std::int64_t sign, UExpr& coeff, int& deg) -> bool {
        if (n.op == E::Op::Neg)
            return factor(*n.lhs, -sign, coeff, deg);
        if (n.op == E::Op::Number) {
            if (sign < 0) coeff = E::number(-n.num);
            else coeff = E::number(n.num);
            return true;
        }
        if (n.op == E::Op::Variable) {
            if (n.name == var) {
                // A bare `var`: the variable part is the degree — the
                // coefficient gains only the sign (mirrors classify_term:
                // a bare var is coeff 1 at degree 1).
                if (sign < 0)
                    coeff = E::neg(coeff ? std::move(coeff) : E::number_int(1));
                else if (!coeff)
                    coeff = E::number_int(1);
                ++deg;
                return true;
            }
            // A different variable: a degree-0 coefficient atom.
            auto c = n.clone();
            if (sign < 0) c = E::neg(std::move(c));
            if (coeff) c = E::mul(std::move(coeff), std::move(c));
            coeff = std::move(c);
            return true;
        }
        if (n.op == E::Op::Pow) {
            auto ni = n.rhs->op == E::Op::Number ? n.rhs->num.as_int()
                                                  : std::optional<std::int64_t>{};
            if (!ni || *ni < 1) return false;
            if (n.lhs->is_var(var)) {
                // var^n: the power is the variable part — the coefficient
                // gains only the sign (the base contributes degree, not value).
                //
                // `*ni` is an int64 exponent while `deg` indexes the Sylvester
                // matrix (documented ≤ 6×6). An exponent past that bound is
                // refused: narrowing it made x^4294967297 look like degree 1 and
                // the eliminant came out of the wrong matrix.
                if (*ni > kMaxResultantVarDegree) return false;
                if (sign < 0)
                    coeff = E::neg(coeff ? std::move(coeff) : E::number_int(1));
                else if (!coeff)
                    coeff = E::number_int(1);
                deg += static_cast<int>(*ni);
                return true;
            }
            // A power of something other than `var`: a degree-0 atom
            // (reject when it still contains `var`, e.g. (x+y)^2).
            if (has_var(*n.lhs, var)) return false;
            auto c = n.clone();
            if (sign < 0) c = E::neg(std::move(c));
            if (coeff) c = E::mul(std::move(coeff), std::move(c));
            coeff = std::move(c);
            return true;
        }
        if (n.op == E::Op::Mul) {
            if (!factor(*n.lhs, sign, coeff, deg)) return false;
            if (!factor(*n.rhs, 1, coeff, deg)) return false;
            return true;
        }
        // Atoms (no `var` inside) stay degree-0 coefficients.
        if (n.op == E::Op::Div) {
            if (n.rhs && has_var(*n.rhs, var)) return false;  // division by var
            if (n.lhs && has_var(*n.lhs, var)) return false;  // compound numerator
            auto c = n.clone();
            if (sign < 0) c = E::neg(std::move(c));
            if (coeff) c = E::mul(std::move(coeff), std::move(c));
            coeff = std::move(c);
            return true;
        }
        if (n.op == E::Op::Apply) {
            for (auto& a : n.args)
                if (a && has_var(*a, var)) return false;
            auto c = n.clone();
            if (sign < 0) c = E::neg(std::move(c));
            if (coeff) c = E::mul(std::move(coeff), std::move(c));
            coeff = std::move(c);
            return true;
        }
        return false;
    };

    // The Add/Sub tree is walked with an explicit sign so that a `Sub`
    // whose rhs is a whole Add (e.g. y^2 - (y + x)) still splits into terms.
    std::function<bool(const E&, std::int64_t)> term =
        [&](const E& n, std::int64_t sign) -> bool {
        if (n.op == E::Op::Neg)
            return term(*n.lhs, -sign);
        if (n.op == E::Op::Add)
            return term(*n.lhs, sign) && term(*n.rhs, sign);
        if (n.op == E::Op::Sub)
            return term(*n.lhs, sign) && term(*n.rhs, -sign);
        UExpr coeff;
        int deg = 0;
        if (!factor(n, sign, coeff, deg)) return false;
        if (!coeff) return true;
        auto& slot = terms[deg];
        if (!slot)
            slot = std::move(coeff);
        else {
            auto sum = E::add(std::move(slot), std::move(coeff));
            slot = algebra::simplify(std::move(sum));
        }
        return true;
    };

    if (!term(e, 1)) return std::nullopt;
    if (terms.empty()) {
        std::vector<UExpr> out;
        out.push_back(E::number_int(0));
        return out;
    }
    auto top = terms.rbegin()->first;
    std::vector<UExpr> out;
    out.reserve(top + 1);
    for (int i = 0; i <= top; ++i) {
        auto it = terms.find(i);
        if (it != terms.end())
            out.push_back(std::move(it->second));
        else
            out.push_back(E::number_int(0));
    }
    // Trim trailing zeros (simplify may fold the top coefficient to 0).
    while (out.size() > 1 && out.back()->is_zero())
        out.pop_back();
    return out;
};

// ── Sylvester matrix + determinant ─────────────────────────────────────────────
// m: (d_a + d_b) × (d_a + d_b) with a's coefficients in the top d_b rows
// (shifted) and b's in the bottom d_a rows; null entries are zero.
auto sylvester_matrix(const std::vector<UExpr>& a,
                       const std::vector<UExpr>& b)
    -> std::vector<std::vector<UExpr>> {
    std::size_t d_a = a.size() - 1, d_b = b.size() - 1;
    std::size_t n = d_a + d_b;
    // Row-by-row (a vector<vector<UExpr>>(n, ...) copy-constructs the
    // inner vectors, which would require copying unique_ptr elements).
    std::vector<std::vector<UExpr>> m(n);
    for (auto& row : m) row.resize(n);
    for (std::size_t i = 0; i < d_b; ++i)
        for (std::size_t j = 0; j <= d_a; ++j)
            m[i][i + j] = a[j]->clone();
    for (std::size_t i = 0; i < d_a; ++i)
        for (std::size_t j = 0; j <= d_b; ++j)
            m[d_b + i][i + j] = b[j]->clone();
    return m;
}

// Full permutation expansion: Σ sign(p) · ∏ m[i][p[i]]. No division —
// exact over any integral domain of the entries.
auto determinant_of(std::vector<std::vector<UExpr>> m) -> UExpr {
    std::size_t n = m.size();
    std::vector<std::size_t> p(n);
    for (std::size_t i = 0; i < n; ++i) p[i] = i;
    UExpr sum = Expr::number_int(0);
    auto sign_of = [&p]() {
        std::int64_t s = 1;
        for (std::size_t i = 0; i < p.size(); ++i)
            for (std::size_t j = 0; j < i; ++j)
                if (p[j] > p[i]) s = -s;
        return s;
    };
    do {
        UExpr prod;
        for (std::size_t i = 0; i < n; ++i) {
            if (!m[i][p[i]]) { prod = nullptr; break; }
            if (!prod) prod = m[i][p[i]]->clone();
            else prod = Expr::mul(std::move(prod), m[i][p[i]]->clone());
        }
        if (!prod) continue;
        if (sign_of() < 0) prod = Expr::neg(std::move(prod));
        sum = Expr::add(std::move(sum), std::move(prod));
    } while (std::next_permutation(p.begin(), p.end()));
    return sum;
}

// Resultant of A and B (polynomials in the same variable, leading
// coefficients a, b) = a^(d_b) · ∏ B(α_i) = ± b^(d_a) · ∏ A(β_j).
// Resultant of A and B (polynomials in the same variable) =
// ± lc product · ∏ evaluation — the eliminant in the remaining variables.
// The permutation expansion is collected into canonical monomial form
// through the equality engine's exact coefficient map (overflow-safe,
// bounded); when the result lies outside the polynomial grammar the raw
// simplified tree is kept instead.
auto resultant_of(const std::vector<UExpr>& a, const std::vector<UExpr>& b)
    -> UExpr {
    auto raw = determinant_of(sylvester_matrix(a, b));
    detail::polynomial::CoefficientMap cm;
    if (detail::polynomial::try_to_polynomial(*raw, cm, PolyLimits::rational_tier()))
        return detail::polynomial::from_polynomial(cm);
    return algebra::simplify(std::move(raw));
}

// ── Resultant elimination driver ───────────────────────────────────────────────
// Tries to eliminate `var` from `eqs` using the resultant of a pair of
// polynomial equations in `var` (both degrees ≥ 1, total degree ≤ 6).
// The pair is dropped in favour of the eliminant (or a contradiction, or
// nothing when the resultant vanishes identically). Returns nullopt when
// the path is not applicable.
auto try_resultant(std::vector<UExpr>& eqs,
                   std::string_view var)
    -> std::optional<std::vector<UExpr>> {
    // Coefficient vectors (or null when the equation is not polynomial
    // in `var`; zero-degree / var-free equations are degree-0).
    std::vector<std::optional<std::vector<UExpr>>> coeffs;
    std::vector<int> deg;
    for (auto& e : eqs) {
        if (e->is_zero()) { coeffs.push_back({}); deg.push_back(0); continue; }
        auto c = poly_coeffs_in(*e, var);
        if (!c) { coeffs.push_back(std::nullopt); deg.push_back(-1); continue; }
        coeffs.push_back(std::move(*c));
        deg.push_back(static_cast<int>(coeffs.back()->size()) - 1);
    }

    // Pair candidate: both degrees ≥ 1, total degree ≤ 6.
    int best_i = -1, best_j = -1;
    int best_total = 7;
    for (std::size_t i = 0; i < eqs.size(); ++i) {
        if (deg[i] < 1) continue;
        for (std::size_t j = 0; j < eqs.size(); ++j) {
            if (i == j || deg[j] < 1) continue;
            auto t = deg[i] + deg[j];
            if (t < best_total) { best_total = t; best_i = static_cast<int>(i); best_j = static_cast<int>(j); }
        }
    }
    if (best_i < 0) return std::nullopt;
    auto& A = *coeffs[best_i];
    auto& B = *coeffs[best_j];

    // Every other equation must be free of `var`: the eliminant is a
    // necessary condition only, and a `var`-bearing survivor would still
    // need to be eliminated (out of scope for this path).
    for (std::size_t i = 0; i < eqs.size(); ++i) {
        if (i == static_cast<std::size_t>(best_i)
            || i == static_cast<std::size_t>(best_j))
            continue;
        if (eqs[i]->is_zero()) continue;
        if (has_var(*eqs[i], var)) return std::nullopt;
    }

    auto R = resultant_of(A, B);

    // A numeric constant (Number, or a Neg-wrapped Number — from_polynomial
    // wraps negative coefficients in Neg): zero → dependent pair (no
    // constraint survives), non-zero → contradiction marker, like
    // to_equation_list.
    auto is_num = [](const Expr& e) {
        if (e.op == Expr::Op::Number) return true;
        return e.op == Expr::Op::Neg && e.lhs
            && e.lhs->op == Expr::Op::Number;
    };

    std::vector<UExpr> survivors;
    if (R->is_zero()) {
        // A and B share a factor in `var` for every value of the other
        // variables: no constraint survives from the pair.
    } else if (is_num(*R)) {
        survivors.push_back(Expr::number_int(1));
    } else {
        survivors.push_back(std::move(R));
    }
    for (std::size_t i = 0; i < eqs.size(); ++i) {
        if (i == static_cast<std::size_t>(best_i)
            || i == static_cast<std::size_t>(best_j))
            continue;
        if (eqs[i]->is_zero()) continue;
        survivors.push_back(std::move(eqs[i]));
    }
    return survivors;
}
}  // namespace algebra::detail::eliminate
