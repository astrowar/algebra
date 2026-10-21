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
#include <algebra/systems/systems.hpp>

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
[[nodiscard]] auto linear_row(const Atom& a,
                              const std::vector<std::string>& vars)
    -> std::optional<LinRow>;

// Gauss-Jordan elimination of the rows over the exact Rational.
//   infeasible — a fully-reduced 0 = c ≠ 0 row (contradiction);
//   points[v] = q — v is uniquely determined by the pivot rows.
struct LinSolution {
    std::map<std::string, Rational> points;
    bool infeasible = false;
};

[[nodiscard]] auto solve_linear_rows(const std::vector<LinRow>& rows,
                                           const std::vector<std::string>& vars)
    -> LinSolution;

// A non-pure conjunct whose disjuncts are all single linear atoms pinning
// the SAME variable: the disjunction holds only for v in the finite union
// of integer roots. Returns {variable, candidates} — an EMPTY candidate set
// is an infeasible disjunction; nullopt = the rule does not apply.
[[nodiscard]] auto disjunct_candidates(const Conjunct& cj,
                                       const std::vector<std::string>& vars)
    -> std::optional<std::pair<std::string, std::set<std::int64_t>>>;

}  // namespace systems
}  // namespace detail
} // namespace algebra
