#pragma once
// ── Diophantine systems — linear derivation (Phase 7, internal) ────────────────
// Box rules that span MULTIPLE atoms of pure conjuncts (sound because they
// use only atoms that hold unconditionally):
//   • a pure-linear subsystem — Gauss-Jordan over the exact Rational: every
//     variable uniquely determined by the pivot rows (a pivot row with no
//     free-variable coefficients) gets a POINT box; a non-integer point
//     value means infeasible (no integer solution);
//   • a disjunction pinning one variable (v == a || v == b || ...): the
//     variable is confined to the finite union of integer roots → box.
#include <algebra/systems.hpp>

#include <map>
#include <optional>
#include <set>
#include <vector>

namespace algebra {
namespace detail {
namespace systems {

// One linear equation, variables on the left, constant on the right:
//   Σ coef[v]·v = const_term
struct LinRow {
    std::map<std::string, Rational> coef;
    Rational const_term = Rational{0};
};

// Read an atom as a linear equation over the listed variables (nullopt
// otherwise: non-equation, a mixed monomial, or an exponent > 1).
[[nodiscard]] inline auto linear_row(const Atom& a,
                                     const std::vector<std::string>& vars)
    -> std::optional<LinRow> {
    if (!a.is_equation()) return std::nullopt;
    auto m = a.polynomial();
    if (!m || m->empty()) return std::nullopt;
    LinRow row;
    for (const auto& [mon, c] : *m) {
        if (mon.empty()) { row.const_term = -c; continue; }
        if (mon.size() != 1) return std::nullopt;    // mixed / degree ≥ 2
        auto [name, exp] = *mon.begin();
        if (exp != 1) return std::nullopt;
        if (std::find(vars.begin(), vars.end(), name) == vars.end())
            return std::nullopt;
        row.coef[name] = c;
    }
    // P = d only: Σ 0·v = −d is a contradiction (the solver reports it);
    // d = 0 is a tautology — nothing to derive.
    if (row.coef.empty() && row.const_term == Rational{0}) return std::nullopt;
    return row;
}

// Gauss-Jordan elimination of the rows over the exact Rational.
//   infeasible — a fully-reduced 0 = c ≠ 0 row (contradiction);
//   points[v] = q — v is uniquely determined by the pivot rows.
struct LinSolution {
    std::map<std::string, Rational> points;
    bool infeasible = false;
};

[[nodiscard]] inline auto solve_linear_rows(const std::vector<LinRow>& rows,
                                           const std::vector<std::string>& vars)
    -> LinSolution {
    LinSolution out;
    const int n = static_cast<int>(vars.size());
    std::vector<std::vector<Rational>> A;       // augmented [coefs | rhs]
    A.reserve(rows.size());
    for (auto& r : rows) {
        std::vector<Rational> row(n + 1, Rational{0});
        for (auto& [v, c] : r.coef)
            for (int i = 0; i < n; ++i)
                if (vars[i] == v) { row[i] = c; break; }
        row[n] = r.const_term;
        A.push_back(std::move(row));
    }
    int r = 0;
    for (int j = 0; j < n && r < static_cast<int>(A.size()); ++j) {
        int piv = -1;
        for (int i = r; i < static_cast<int>(A.size()); ++i)
            if (A[i][j] != Rational{0}) { piv = i; break; }
        if (piv < 0) continue;
        std::swap(A[r], A[piv]);
        const auto d = A[r][j];
        for (int k = j; k <= n; ++k) A[r][k] = A[r][k] / d;
        for (int i = 0; i < static_cast<int>(A.size()); ++i) {
            if (i == r) continue;
            auto f = A[i][j];
            if (f == Rational{0}) continue;
            for (int k = j; k <= n; ++k) A[i][k] = A[i][k] - f * A[r][k];
        }
        ++r;
    }
    // Rows without a pivot: a zero lhs with a nonzero rhs is a contradiction.
    for (int i = r; i < static_cast<int>(A.size()); ++i) {
        bool allzero = true;
        for (int j = 0; j < n; ++j)
            if (A[i][j] != Rational{0}) { allzero = false; break; }
        if (allzero && A[i][n] != Rational{0}) { out.infeasible = true; return out; }
    }
    // A pivot row determines its variable iff all its non-pivot
    // coefficients are zero (otherwise the value depends on a free var).
    for (int i = 0; i < r; ++i) {
        int pj = -1;
        bool determined = true;
        for (int j = 0; j < n; ++j) {
            if (A[i][j] != Rational{0}) {
                if (pj >= 0) { determined = false; break; }
                pj = j;
            }
        }
        if (pj >= 0 && determined) out.points[vars[pj]] = A[i][n];
    }
    return out;
}

// A non-pure conjunct whose disjuncts are all single linear atoms pinning
// the SAME variable: the disjunction holds only for v in the finite union
// of integer roots. Returns {variable, candidates} — an EMPTY candidate set
// is an infeasible disjunction; nullopt = the rule does not apply.
[[nodiscard]] inline auto disjunct_candidates(const Conjunct& cj,
                                              const std::vector<std::string>& vars)
    -> std::optional<std::pair<std::string, std::set<std::int64_t>>> {
    if (cj.disjuncts.size() < 2) return std::nullopt;
    std::string v;
    std::set<std::int64_t> S;
    for (auto& ds : cj.disjuncts) {
        if (ds.size() != 1) return std::nullopt;        // multi-atom disjunct
        auto row = linear_row(ds[0], vars);
        if (!row) return std::nullopt;
        if (row->coef.size() != 1) return std::nullopt;  // must pin exactly one variable
        auto [name, c] = *row->coef.begin();
        if (v.empty()) v = name;
        else if (name != v) return std::nullopt;
        const auto t = row->const_term / c;             // v = rhs / c
        if (t.denominator() == 1) S.insert(t.numerator());
        // a non-integer root: that disjunct has no integer v — contributes nothing
    }
    return std::pair{v, S};
}

}  // namespace systems
}  // namespace detail
} // namespace algebra
