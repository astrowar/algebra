// ── Definitions for <algebra/solve.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/solve/solve_detail.hpp"
#include <algebra/solve/solve.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace algebra {
namespace {

// ── Strict numeric linear extraction ────────────────────────────────────────
// Walks the Add/Sub tree and requires every term to be a Number, a bare
// solve-variable, a Neg of those, or a Number times one of those. Anything
// else (other variables, function calls, products of variables) makes the
// extraction fail, so the caller falls back to the Cramer path instead of
// silently treating nonlinear structure as a constant.
struct StrictLinear {
    std::map<std::string, NumValue> coeffs;  // var → coefficient
    NumValue constant{0};
};

auto strict_linear_terms(const Expr& node, bool negated,
                         const std::vector<std::string>& vars,
                         StrictLinear& out) -> bool {
    using E = Expr;
    if (node.op == E::Op::Add || node.op == E::Op::Sub) {
        const bool rn = (node.op == E::Op::Sub) != negated;
        return strict_linear_terms(*node.lhs, negated, vars, out)
            && strict_linear_terms(*node.rhs, rn, vars, out);
    }
    NumValue factor{std::int64_t{1}};
    if (negated) factor = NumValue{std::int64_t{0}} - factor;
    const Expr* leaf = &node;
    if (node.op == E::Op::Neg) {
        factor = NumValue{std::int64_t{0}} - factor;
        leaf = node.lhs.get();
    } else if (node.op == E::Op::Mul) {
        if (node.lhs->op == E::Op::Number) {
            factor = factor * node.lhs->num();
            leaf = node.rhs.get();
        } else if (node.rhs->op == E::Op::Number) {
            factor = factor * node.rhs->num();
            leaf = node.lhs.get();
        } else {
            return false;
        }
    }
    if (leaf->op == E::Op::Number) {
        out.constant = out.constant + factor * leaf->num();
        return true;
    }
    if (leaf->op == E::Op::Variable) {
        for (const auto& v : vars)
            if (name_eq(leaf->name(), v)) {
                out.coeffs[v] = out.coeffs[v] + factor;
                return true;
            }
    }
    return false;
}

// ── Exact rational Gauss elimination (any n×n, numeric coefficients) ───────
// Returns true when the system was fully numeric-linear and the outcome is
// final (solution filled, or error describing inconsistency / singularity).
// Returns false when the caller must fall back (nonlinear / symbolic input).
auto try_gauss(std::vector<UExpr>& equations,
               const std::vector<std::string>& vars,
               std::map<std::string, UExpr>& solution,
               std::string& error) -> bool {
    using R = Rational;
    const std::size_t n = vars.size();
    std::vector<std::vector<R>> A;
    A.reserve(equations.size());
    for (const auto& eq : equations) {
        StrictLinear lin;
        if (!strict_linear_terms(*eq, false, vars, lin)) return false;
        if (!lin.constant.ok()) return false;
        for (const auto& [v, c] : lin.coeffs)
            if (!c.ok()) return false;
        A.emplace_back(n + 1, R{0});
        auto& row = A.back();
        for (std::size_t j = 0; j < n; ++j) {
            auto it = lin.coeffs.find(vars[j]);
            if (it != lin.coeffs.end())
                row[j] = R{it->second.to_rational()};
        }
        row[n] = R{0} - R{lin.constant.to_rational()};
    }

    if (A.size() != n) {
        error = "solve_system: requires #equations == #variables";
        return true;
    }

    // Forward elimination with exact-rational pivoting (no zero pivots
    // needed: rows are swapped; a missing pivot marks a free column).
    std::size_t row = 0;
    bool has_free = false;
    for (std::size_t col = 0; col < n; ++col) {
        std::size_t piv = row;
        while (piv < A.size() && A[piv][col] == R{0}) ++piv;
        if (piv == A.size()) { has_free = true; continue; }
        if (piv != row) std::swap(A[piv], A[row]);
        for (std::size_t i = row + 1; i < A.size(); ++i) {
            if (A[i][col] == R{0}) continue;
            const R f = A[i][col] / A[row][col];
            for (std::size_t j = col; j <= n; ++j) {
                A[i][j] = A[i][j] - f * A[row][j];
                if (!A[i][j].ok()) {
                    error = "solve_system: coefficient overflow";
                    return true;
                }
            }
        }
        ++row;
    }

    // Consistency: a zero left-hand row with nonzero rhs is a contradiction.
    for (std::size_t i = row; i < A.size(); ++i) {
        if (A[i][n] != R{0}) {
            error = "solve_system: inconsistent system (no solution)";
            return true;
        }
    }
    if (has_free) {
        error = "solve_system: singular system (infinitely many solutions)";
        return true;
    }

    // Back substitution. Pivot columns are ascending with no free columns,
    // so row i has its pivot in column i; the general form below keeps the
    // code honest anyway.
    std::map<std::string, R> sol;
    for (std::size_t i = row; i-- > 0;) {
        // Locate this row's pivot column.
        std::size_t p = 0;
        while (p < n && A[i][p] == R{0}) ++p;
        R x = A[i][n];
        for (std::size_t j = p + 1; j < n; ++j) {
            auto it = sol.find(vars[j]);
            x = x - A[i][j] * (it != sol.end() ? it->second : R{0});
        }
        x = x / A[i][p];
        if (!x.ok()) {
            error = "solve_system: coefficient overflow";
            return true;
        }
        sol[vars[p]] = x;
    }
    for (const auto& [v, x] : sol)
        solution[v] = Expr::number(NumValue{x});
    return true;
}

}  // namespace

auto solve_system(std::vector<UExpr> equations,
                  std::vector<std::string> vars,
                  std::string* err)
    -> std::map<std::string, UExpr> {
    if (equations.empty() || vars.empty()) {
        if (err) *err = "solve_system: empty system";
        return {};
    }

    // Numeric path: exact rational Gauss elimination for any n×n system.
    {
        std::map<std::string, UExpr> solution;
        std::string gerr;
        if (try_gauss(equations, vars, solution, gerr)) {
            if (err) *err = gerr;
            return solution;
        }
    }

    // Fallback: symbolic-coefficient Cramer, 2×2 only (unchanged behavior).
    if (equations.size() != 2 || vars.size() != 2) {
        if (err) *err = "solve_system: nonlinear/symbolic system; only 2x2 "
                        "linear systems with symbolic coefficients are supported";
        return {};
    }
    // Extract linear coefficients from each equation.
    auto eq1 = detail::solve::extract_linear_eq(*equations[0], vars);
    auto eq2 = detail::solve::extract_linear_eq(*equations[1], vars);
    // Helper: get coefficient of a variable (0 if absent).
    auto get_coeff = [&](const detail::solve::LinearEq& eq, const std::string& v)
        -> UExpr {
        auto it = eq.coeffs.find(v);
        if (it == eq.coeffs.end()) return Expr::number_int(0);
        return it->second->clone();
    };
    auto negate_linear_combo = [](UExpr node) -> UExpr {
        using E = Expr;
        auto rec = [](auto&& self, UExpr n) -> UExpr {
            if (!n) return nullptr;
            if (n->op == E::Op::Add) {
                auto l = self(self, std::move(n->lhs));
                auto r = self(self, std::move(n->rhs));
                return E::add(std::move(l), std::move(r));
            }
            if (n->op == E::Op::Sub) {
                auto l = self(self, std::move(n->lhs));
                auto r = self(self, std::move(n->rhs));
                return E::sub(std::move(l), std::move(r));
            }
            if (n->op == E::Op::Neg) {
                return std::move(n->lhs);
            }
            if (n->op == E::Op::Number) {
                return E::number(-n->num());
            }
            return E::neg(std::move(n));
        };
        return algebra::simplify(rec(rec, std::move(node)));
    };
    // Equation i: a_i1*x + a_i2*y = b_i  where b_i = -constant_i
    auto a11 = get_coeff(eq1, vars[0]);
    auto a12 = get_coeff(eq1, vars[1]);
    auto b1 = negate_linear_combo(eq1.constant->clone());
    auto a21 = get_coeff(eq2, vars[0]);
    auto a22 = get_coeff(eq2, vars[1]);
    auto b2 = negate_linear_combo(eq2.constant->clone());
    // Cramer's rule:
    //   det = a11*a22 - a21*a12
    //   x   = (b1*a22 - b2*a12) / det
    //   y   = (a11*b2 - a21*b1)  / det
    auto a11_y  = a11->clone();  // y_num
    auto a12_x  = a12->clone();  // x_num
    auto a21_y  = a21->clone(); // y_num
    auto a22_x  = a22->clone(); // x_num
    auto b1_y   = b1->clone();  // y_num
    auto b2_x   = b2->clone();  // x_num
    auto det = algebra::simplify(Expr::sub(Expr::mul(std::move(a11), std::move(a22)),
                                         Expr::mul(std::move(a21), std::move(a12))));
    auto det_clone = det->clone();
    auto x_num = algebra::simplify(algebra::expand(Expr::sub(Expr::mul(std::move(b1), std::move(a22_x)),
                                                            Expr::mul(std::move(b2_x), std::move(a12_x)))));
    auto y_num = algebra::simplify(algebra::expand(Expr::sub(Expr::mul(std::move(a11_y), std::move(b2)),
                                                            Expr::mul(std::move(a21_y), std::move(b1_y)))));
    // Reduce Div(tree, Number) by expanding the tree, then canceling
    // each numeric leaf against the denominator.
    auto reduce_by_number = [](UExpr e) -> UExpr {
        if (e->op != Expr::Op::Div) return e;
        if (e->rhs->op != Expr::Op::Number || e->rhs->is_one()) return e;
        if (e->lhs->op != Expr::Op::Add && e->lhs->op != Expr::Op::Sub)
            return algebra::simplify(std::move(e));
        auto di = e->rhs->num().as_int();
        if (!di || *di == 0) return algebra::simplify(std::move(e));
        auto den = e->rhs->clone();
        // Expand numerator: distribute Mul(Number, Add/Sub) into flat terms.
        auto num = algebra::expand(std::move(e->lhs));
        auto try_cancel = [&](UExpr num_part, UExpr other)
            -> std::optional<UExpr> {
            if (num_part->op != Expr::Op::Number) return std::nullopt;
            auto ni = num_part->num().as_int();
            if (!ni || *ni % *di != 0) return std::nullopt;
            auto q = *ni / *di;
            if (q == 1) return std::make_optional(std::move(other));
            if (q == -1) return std::make_optional(Expr::neg(std::move(other)));
            return std::make_optional(Expr::mul(Expr::number_int(q), std::move(other)));
        };
        auto reduce_leaf = [&](UExpr term) -> UExpr {
            if (term->op == Expr::Op::Neg && term->lhs
                && term->lhs->op == Expr::Op::Mul) {
                auto inner = std::move(term->lhs);
                if (inner->lhs->op == Expr::Op::Number) {
                    auto n = inner->lhs->clone();
                    auto o = inner->rhs->clone();
                    auto r = try_cancel(std::move(inner->lhs), std::move(inner->rhs));
                    if (r) return Expr::neg(std::move(*r));
                    return Expr::neg(Expr::div(Expr::mul(std::move(n), std::move(o)),
                                             den->clone()));
                } else if (inner->rhs->op == Expr::Op::Number) {
                    auto n = inner->rhs->clone();
                    auto o = inner->lhs->clone();
                    auto r = try_cancel(std::move(inner->rhs), std::move(inner->lhs));
                    if (r) return Expr::neg(std::move(*r));
                    return Expr::neg(Expr::div(Expr::mul(std::move(o), std::move(n)),
                                             den->clone()));
                }
                return Expr::neg(Expr::div(std::move(inner), den->clone()));
            }
            if (term->op == Expr::Op::Mul) {
                if (term->lhs->op == Expr::Op::Number) {
                    auto n = term->lhs->clone();
                    auto o = term->rhs->clone();
                    auto r = try_cancel(std::move(term->lhs), std::move(term->rhs));
                    if (r) return std::move(*r);
                    return Expr::div(Expr::mul(std::move(n), std::move(o)), den->clone());
                }
                if (term->rhs->op == Expr::Op::Number) {
                    auto n = term->rhs->clone();
                    auto o = term->lhs->clone();
                    auto r = try_cancel(std::move(term->rhs), std::move(term->lhs));
                    if (r) return std::move(*r);
                    return Expr::div(Expr::mul(std::move(o), std::move(n)), den->clone());
                }
            }
            if (term->op == Expr::Op::Number) {
                auto ti = term->num().as_int();
                if (ti && *ti % *di == 0) return Expr::number_int(*ti / *di);
            }
            return Expr::div(std::move(term), den->clone());
        };
        auto rec = [&](auto&& self, UExpr node) -> UExpr {
            if (node->op == Expr::Op::Add || node->op == Expr::Op::Sub) {
                auto op = node->op;
                auto l = self(self, std::move(node->lhs));
                auto r = self(self, std::move(node->rhs));
                return (op == Expr::Op::Add)
                    ? Expr::add(std::move(l), std::move(r))
                    : Expr::sub(std::move(l), std::move(r));
            }
            return reduce_leaf(std::move(node));
        };
        return algebra::simplify(rec(rec, std::move(num)));
    };
    auto reduce_fraction = [&](UExpr e) -> UExpr {
        if (e->op != Expr::Op::Div) return e;
        if (e->rhs->is_one()) return std::move(e->lhs);
        if (e->lhs->is_zero()) return Expr::number_int(0);
        auto cr = algebra::cancel_checked(e->clone());
        if (cr.changed && cr.value) {
            e = std::move(cr.value);
            if (e->op != Expr::Op::Div) return algebra::simplify(std::move(e));
        }
        if (e->rhs->op == Expr::Op::Number) {
            return reduce_by_number(std::move(e));
        }
        return algebra::simplify(std::move(e));
    };
    auto x = reduce_fraction(Expr::div(std::move(x_num), std::move(det)));
    auto y = reduce_fraction(Expr::div(std::move(y_num), std::move(det_clone)));
    std::map<std::string, UExpr> result;
    result[vars[0]] = std::move(x);
    result[vars[1]] = std::move(y);
    return result;
}
}  // namespace algebra
