// ── Definitions for <algebra/solve.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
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
auto solve_system(std::vector<UExpr> equations,
                  std::vector<std::string> vars,
                  std::string* err)
    -> std::map<std::string, UExpr> {
    if (equations.size() != 2 || vars.size() != 2) {
        if (err) *err = "solve_system: only 2x2 linear systems supported";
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
