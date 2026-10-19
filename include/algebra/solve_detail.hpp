#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// SolveResult + term classification (via matching) used by solve(). Split per
// concern (each header ≤ 200 lines); the per-degree solvers live in
// <algebra/solve_solvers.hpp>. Internal: include <algebra/solve.hpp>.
//
#include <algebra/expr.hpp>
#include <algebra/matching.hpp>
#include <algebra/parser.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

enum class SolveStatus { Finite, All, None, Partial, Unknown };

struct SolveResult {
    SolveStatus                        status = SolveStatus::Unknown;
    std::vector<std::unique_ptr<Expr>> expr_roots;  // symbolic roots (Phase E)
    std::vector<std::string> roots;                 // legacy string roots
    std::string method;

    [[nodiscard]] auto solved() const -> bool {
        return status != SolveStatus::Unknown;
    }
};

// ── Term classification via matching ──────────────────────────────────────────

namespace detail {
namespace solve {

// Extract the bound sub-expression as a cloned Expr (symbolic coefficient).
[[nodiscard]] inline auto binding_as_expr(const Expr& e)
    -> std::optional<std::unique_ptr<Expr>> {
    return e.clone();
}

// Extract a NumValue from an Expr if it is a Number leaf.
[[nodiscard]] inline auto expr_as_num(const Expr& e) -> std::optional<NumValue> {
    if (e.op == Expr::Op::Number) return e.num;
    return std::nullopt;
}

// Classify a single term by inspecting the expression tree directly.
// Returns (coefficient expression, degree).
//
//   1. a * x^n  → coeff = a, degree = n   (n >= 2)
//   2. x^n      → coeff = 1, degree = n   (n >= 2)
//   3. a * x    → coeff = a, degree = 1
//   4. x        → coeff = 1, degree = 1
//   5. a        → coeff = a, degree = 0
//
// Handles Mul operands in any order (simplify may reorder them).
struct TermInfo {
    std::unique_ptr<Expr> coeff;
    int      degree = 0;
};

[[nodiscard]] inline auto classify_term(const Expr& term, std::string_view var)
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
        if (target->lhs->op == E::Op::Variable && target->lhs->name == var) {
            auto n = binding_as_expr(*target->rhs);
            if (n) {
                auto ni = expr_as_num(**n);
                if (ni) {
                    auto ni_int = ni->as_int();
                    if (ni_int && *ni_int >= 2) {
                        TermInfo r;
                        r.coeff = negated ? Expr::neg(Expr::number_int(1)) : Expr::number_int(1);
                        r.degree = static_cast<int>(*ni_int);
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
        if (rhs->op == E::Op::Pow && rhs->lhs->op == E::Op::Variable && rhs->lhs->name == var) {
            auto n = binding_as_expr(*rhs->rhs);
            if (n) {
                auto ni = expr_as_num(**n);
                if (ni) {
                    auto ni_int = ni->as_int();
                    if (ni_int && *ni_int >= 2) {
                        TermInfo r;
                        if (negated) r.coeff = Expr::neg(target->lhs->clone());
                        else r.coeff = target->lhs->clone();
                        r.degree = static_cast<int>(*ni_int);
                        return r;
                    }
                }
            }
        }
        // x^n * a
        if (lhs->op == E::Op::Pow && lhs->lhs->op == E::Op::Variable && lhs->lhs->name == var) {
            auto n = binding_as_expr(*lhs->rhs);
            if (n) {
                auto ni = expr_as_num(**n);
                if (ni) {
                    auto ni_int = ni->as_int();
                    if (ni_int && *ni_int >= 2) {
                        TermInfo r;
                        if (negated) r.coeff = Expr::neg(target->rhs->clone());
                        else r.coeff = target->rhs->clone();
                        r.degree = static_cast<int>(*ni_int);
                        return r;
                    }
                }
            }
        }

        // a * x * x  (left-assoc: Mul(Mul(a, x), x))  → coeff = a, degree = 2
        if (lhs->op == E::Op::Mul && lhs->lhs->op == E::Op::Variable && lhs->lhs->name != var
            && lhs->rhs->op == E::Op::Variable && lhs->rhs->name == var
            && rhs->op == E::Op::Variable && rhs->name == var) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(lhs->lhs->clone());
            else r.coeff = lhs->lhs->clone();
            r.degree = 2;
            return r;
        }
        // a * x * x  (right-assoc: Mul(a, Mul(x, x)))  → coeff = a, degree = 2
        if (rhs->op == E::Op::Mul && rhs->lhs->op == E::Op::Variable && rhs->lhs->name == var
            && rhs->rhs->op == E::Op::Variable && rhs->rhs->name == var
            && !(lhs->op == E::Op::Variable && lhs->name == var)) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(lhs->clone());
            else r.coeff = lhs->clone();
            r.degree = 2;
            return r;
        }

        // a * x  or  x * a  (linear, degree = 1)
        if (lhs->op == E::Op::Variable && lhs->name == var) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(target->rhs->clone());
            else r.coeff = target->rhs->clone();
            r.degree = 1;
            return r;
        }
        if (rhs->op == E::Op::Variable && rhs->name == var) {
            TermInfo r;
            if (negated) r.coeff = Expr::neg(target->lhs->clone());
            else r.coeff = target->lhs->clone();
            r.degree = 1;
            return r;
        }
    }

    // x  (bare variable, coeff=1, degree=1)
    if (target->op == E::Op::Variable && target->name == var) {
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

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
inline auto walk_add_tree(const Expr& node, std::string_view var,
                          std::vector<TermInfo>& out) -> bool {
    using E = Expr;
    if (node.op == E::Op::Add) {
        if (!walk_add_tree(*node.lhs, var, out)) return false;
        if (!walk_add_tree(*node.rhs, var, out)) return false;
        return true;
    }
    auto info = classify_term(node, var);
    if (!info) return false;
    out.push_back(std::move(*info));
    return true;
}

// ── Polynomial coefficient extraction ─────────────────────────────────────────

// Returns [c_0, c_1, ..., c_n] where c_i is the coefficient of x^i as an Expr.
[[nodiscard]] inline auto polynomial_coefficients(std::unique_ptr<Expr> expr,
                                                   std::string_view var)
    -> std::vector<std::unique_ptr<Expr>> {
    auto simplified = algebra::simplify(std::move(expr));

    std::vector<TermInfo> terms;
    if (simplified->op == Expr::Op::Number) {
        terms.push_back({simplified->clone(), 0});
    } else {
        if (!walk_add_tree(*simplified, var, terms))
            throw std::runtime_error{"solve: cannot parse expression as univariate polynomial"};
    }

    if (terms.empty()) {
        std::vector<std::unique_ptr<Expr>> result;
        result.push_back(Expr::number_int(0));
        return result;
    }

    int max_deg = 0;
    for (auto& t : terms) max_deg = std::max(max_deg, t.degree);

    std::vector<std::unique_ptr<Expr>> coeffs;
    coeffs.reserve(max_deg + 1);
    for (int i = 0; i <= max_deg; ++i)
        coeffs.push_back(Expr::number_int(0));
    for (auto& t : terms) {
        coeffs[t.degree] = algebra::simplify(Expr::add(std::move(coeffs[t.degree]), std::move(t.coeff)));
    }

    // Trim leading zeros
    while (coeffs.size() > 1 && coeffs.back()->is_zero())
        coeffs.pop_back();
    return coeffs;
}

// ── Multi-variable linear term classification ─────────────────────────────────

struct LinearTerm {
    std::unique_ptr<Expr> coeff;
    std::string var;  // empty = constant
};

[[nodiscard]] inline auto classify_linear_term(const Expr& term,
                                                const std::vector<std::string>& vars)
    -> std::optional<LinearTerm> {
    using E = Expr;

    // Constant: Number leaf
    if (term.op == E::Op::Number)
        return LinearTerm{term.clone(), ""};

    // Variable: bare variable
    if (term.op == E::Op::Variable) {
        for (const auto& v : vars) {
            if (term.name == v)
                return LinearTerm{Expr::number_int(1), v};
        }
        return LinearTerm{term.clone(), ""};
    }

    // Neg wrapper
    if (term.op == E::Op::Neg) {
        auto sub = classify_linear_term(*term.lhs, vars);
        if (!sub) return std::nullopt;
        return LinearTerm{Expr::neg(std::move(sub->coeff)), sub->var};
    }

    // Mul: a * v or v * a
    if (term.op == E::Op::Mul) {
        if (term.lhs->op == E::Op::Variable) {
            for (const auto& v : vars) {
                if (term.lhs->name == v)
                    return LinearTerm{term.rhs->clone(), v};
            }
        }
        if (term.rhs->op == E::Op::Variable) {
            for (const auto& v : vars) {
                if (term.rhs->name == v)
                    return LinearTerm{term.lhs->clone(), v};
            }
        }
    }

    return LinearTerm{term.clone(), ""};
}

inline auto walk_linear_add_tree(const Expr& node,
                                  const std::vector<std::string>& vars,
                                  std::vector<LinearTerm>& out) -> bool {
    using E = Expr;
    if (node.op == E::Op::Add) {
        if (!walk_linear_add_tree(*node.lhs, vars, out)) return false;
        if (!walk_linear_add_tree(*node.rhs, vars, out)) return false;
        return true;
    }
    auto info = classify_linear_term(node, vars);
    if (!info) return false;
    out.push_back(std::move(*info));
    return true;
}

// ── Linear equation extraction ────────────────────────────────────────────────

struct LinearEq {
    std::map<std::string, std::unique_ptr<Expr>> coeffs;
    std::unique_ptr<Expr> constant;
};

[[nodiscard]] inline auto extract_linear_eq(const Expr& expr,
                                             const std::vector<std::string>& vars)
    -> LinearEq {
    using E = Expr;
    LinearEq eq;
    eq.constant = Expr::number_int(0);

    std::function<void(const Expr&, bool)> collect = [&](const Expr& node, bool negated) {
        if (node.op == E::Op::Add) {
            collect(*node.lhs, negated);
            collect(*node.rhs, negated);
            return;
        }
        if (node.op == E::Op::Sub) {
            collect(*node.lhs, negated);
            collect(*node.rhs, !negated);
            return;
        }
        auto info = classify_linear_term(node, vars);
        if (!info) return;
        if (info->var.empty()) {
            if (negated)
                eq.constant = Expr::sub(std::move(eq.constant), std::move(info->coeff));
            else
                eq.constant = Expr::add(std::move(eq.constant), std::move(info->coeff));
        } else {
            auto& slot = eq.coeffs[info->var];
            if (slot) {
                auto existing = std::move(slot);
                if (negated)
                    slot = Expr::sub(std::move(existing), std::move(info->coeff));
                else
                    slot = Expr::add(std::move(existing), std::move(info->coeff));
            } else {
                if (negated)
                    slot = Expr::neg(std::move(info->coeff));
                else
                    slot = std::move(info->coeff);
            }
        }
    };

    collect(expr, false);
    return eq;
}

}  // namespace solve
}  // namespace detail
}  // namespace algebra
