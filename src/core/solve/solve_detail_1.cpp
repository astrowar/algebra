// ── Definitions for <algebra/solve_detail.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/solve/solve_detail.hpp"
// Pulled after the target header: its bodies need it and the header
// itself cannot include it without a cycle back onto solve_detail.hpp.
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::solve {

auto binding_as_expr(const Expr& e)
    -> std::optional<UExpr> {
    return e.clone();
}

auto expr_as_num(const Expr& e) -> std::optional<NumValue> {
    if (e.op == Expr::Op::Number) return e.num();
    return std::nullopt;
}

// General product classifier: walks an arbitrarily-nested Mul/Pow chain and
// returns (coefficient, degree), where the coefficient is the product of all
// leaves that are not `var` powers. Handles what simplify actually emits for
// products with several non-numeric factors, e.g. `2 * (a * x^3)` — the
// hand-rolled patterns in classify_term only see two-factor products.
auto split_mul_chain(const Expr& node, std::string_view var)
    -> std::optional<std::pair<UExpr, std::int64_t>> {
    using E = Expr;
    if (node.op == E::Op::Variable && name_eq(node.name(), var))
        return std::make_pair(Expr::number_int(1), std::int64_t{1});
    if (node.op == E::Op::Pow && node.lhs->op == E::Op::Variable
        && name_eq(node.lhs->name(), var)) {
        auto n = binding_as_expr(*node.rhs);
        if (!n) return std::nullopt;
        auto ni = expr_as_num(**n);
        if (!ni) return std::nullopt;
        auto ni_int = ni->as_int();
        if (!ni_int || *ni_int < 1) return std::nullopt;
        return std::make_pair(Expr::number_int(1), *ni_int);
    }
    if (node.op == E::Op::Mul) {
        auto l = split_mul_chain(*node.lhs, var);
        auto r = split_mul_chain(*node.rhs, var);
        if (!l || !r) return std::nullopt;
        return std::make_pair(Expr::mul(std::move(l->first), std::move(r->first)),
                              l->second + r->second);
    }
    // Any other leaf (number, another variable, a function call…) is a
    // coefficient factor — same looseness the two-factor patterns already have.
    return std::make_pair(node.clone(), std::int64_t{0});
}

auto classify_term(const Expr& term, std::string_view var)
    -> std::optional<TermInfo> {
    using E = Expr;
    const std::string v{var};

    // Handle Neg wrapper
    const E* target = &term;
    bool negated = false;
    if (term.op == E::Op::Neg) {
        target = term.lhs.get();
        negated = true;
    }

    // --- Dispatch on target node type ---

    // Pow(var, n)  → coeff = 1, degree = n  (n >= 2)
    if (target->op == E::Op::Pow) {
        if (target->lhs->op == E::Op::Variable && name_eq(target->lhs->name(), var)) {
            auto n = binding_as_expr(*target->rhs);
            if (n) {
                auto ni = expr_as_num(**n);
                if (ni) {
                    auto ni_int = ni->as_int();
                    if (ni_int && *ni_int >= 2) {
                        TermInfo r;
                        r.coeff = negated ? Expr::neg(Expr::number_int(1)) : Expr::number_int(1);
                        r.degree = *ni_int;   // int64: the degree indexes a vector, never an int wrapper
                        return r;
                    }
                }
            }
        }
    }

    // Mul: a * x^n or x^n * a  (power >= 2)
    if (target->op == E::Op::Mul) {
        auto lhs = target->lhs.get();
        auto rhs = target->rhs.get();

        // a * x^n
        if (rhs->op == E::Op::Pow && rhs->lhs->op == E::Op::Variable && name_eq(rhs->lhs->name(), var)) {
            auto n = binding_as_expr(*rhs->rhs);
            if (n) {
                auto ni = expr_as_num(**n);
                if (ni) {
                    auto ni_int = ni->as_int();
                    if (ni_int && *ni_int >= 2) {
                        TermInfo r;
                        if (negated) r.coeff = Expr::neg(target->lhs->clone());
                        else r.coeff = target->lhs->clone();
                        r.degree = *ni_int;   // int64: the degree indexes a vector, never an int wrapper
                        return r;
                    }
                }
            }
        }
        // x^n * a
        if (lhs->op == E::Op::Pow && lhs->lhs->op == E::Op::Variable && name_eq(lhs->lhs->name(), var)) {
            auto n = binding_as_expr(*lhs->rhs);
            if (n) {
                auto ni = expr_as_num(**n);
                if (ni) {
                    auto ni_int = ni->as_int();
                    if (ni_int && *ni_int >= 2) {
                        TermInfo r;
                        if (negated) r.coeff = Expr::neg(target->rhs->clone());
                        else r.coeff = target->rhs->clone();
                        r.degree = *ni_int;   // int64: the degree indexes a vector, never an int wrapper
                        return r;
                    }
                }
            }
        }

        // a * x * x  (left-assoc: Mul(Mul(a, x), x))  → coeff = a, degree = 2
        if (lhs->op == E::Op::Mul && lhs->lhs->op == E::Op::Variable && !name_eq(lhs->lhs->name(), var)
            && lhs->rhs->op == E::Op::Variable && name_eq(lhs->rhs->name(), var)
            && rhs->op == E::Op::Variable && name_eq(rhs->name(), var)) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(lhs->lhs->clone());
            else r.coeff = lhs->lhs->clone();
            r.degree = 2;
            return r;
        }
        // a * x * x  (right-assoc: Mul(a, Mul(x, x)))  → coeff = a, degree = 2
        if (rhs->op == E::Op::Mul && rhs->lhs->op == E::Op::Variable && name_eq(rhs->lhs->name(), var)
            && rhs->rhs->op == E::Op::Variable && name_eq(rhs->rhs->name(), var)
            && !(lhs->op == E::Op::Variable && name_eq(lhs->name(), var))) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(lhs->clone());
            else r.coeff = lhs->clone();
            r.degree = 2;
            return r;
        }

        // a * x  or  x * a  (linear, degree = 1)
        if (lhs->op == E::Op::Variable && name_eq(lhs->name(), var)) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(target->rhs->clone());
            else r.coeff = target->rhs->clone();
            r.degree = 1;
            return r;
        }
        if (rhs->op == E::Op::Variable && name_eq(rhs->name(), var)) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(target->lhs->clone());
            else r.coeff = target->lhs->clone();
            r.degree = 1;
            return r;
        }

        // General nested product (e.g. simplify's `2 * (a * x^3)`):
        // classify the whole chain, coefficient = product of non-var leaves.
        if (auto cd = split_mul_chain(*target, var)) {
            if (cd->second >= 1) {
                TermInfo r;
                r.coeff = negated ? Expr::neg(std::move(cd->first))
                                  : std::move(cd->first);
                r.degree = cd->second;
                return r;
            }
        }
    }

    // x  (bare variable, coeff=1, degree=1)
    if (target->op == E::Op::Variable && name_eq(target->name(), var)) {
        TermInfo r;
        r.coeff = negated ? Expr::neg(Expr::number_int(1)) : Expr::number_int(1);
        r.degree = 1;
        return r;
    }

    // Variable that is not var → constant term (degree 0), e.g. 'b' in a*x+b
    if (target->op == E::Op::Variable) {
        TermInfo r;
        r.coeff = negated ? Expr::neg(target->clone()) : target->clone();
        r.degree = 0;
        return r;
    }

    // a  (constant — the term itself is the coefficient)
    if (target->op == E::Op::Number) {
        TermInfo r;
        r.coeff = negated ? Expr::neg(target->clone()) : target->clone();
        r.degree = 0;
        return r;
    }

    return std::nullopt;
}
}  // namespace algebra::detail::solve
