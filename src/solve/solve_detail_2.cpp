// ── Definitions for <algebra/solve_detail.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/solve/solve_detail.hpp>
// Pulled after the target header: its bodies need it and the header
// itself cannot include it without a cycle back onto solve_detail.hpp.
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::solve {

auto walk_add_tree(const Expr& node, std::string_view var,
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

auto polynomial_coefficients(UExpr expr,
                             std::string_view var)
    -> std::vector<UExpr> {
    auto simplified = algebra::simplify(std::move(expr));

    std::vector<TermInfo> terms;
    if (simplified->op == Expr::Op::Number) {
        terms.push_back({simplified->clone(), 0});
    } else {
        if (!walk_add_tree(*simplified, var, terms))
            throw std::runtime_error{"solve: cannot parse expression as univariate polynomial"};
    }

    if (terms.empty()) {
        std::vector<UExpr> result;
        result.push_back(Expr::number_int(0));
        return result;
    }

    std::int64_t max_deg = 0;
    for (auto& t : terms) max_deg = std::max(max_deg, t.degree);

    // The one place solve's degree ceiling is stated. Without it the vector
    // below is sized by an exponent the caller never agreed to pay for — and
    // before TermInfo::degree was int64, a wrapped degree indexed it out of
    // range. Refusing is honest: solve reports "not polynomial".
    if (max_deg > kMaxSolveDegree)
        throw std::runtime_error{"solve: polynomial degree above the coefficient-vector ceiling"};

    std::vector<UExpr> coeffs;
    coeffs.reserve(static_cast<std::size_t>(max_deg) + 1);
    for (std::int64_t i = 0; i <= max_deg; ++i)
        coeffs.push_back(Expr::number_int(0));
    for (auto& t : terms) {
        // classify_term only accepts degrees in [0, kMaxSolveDegree] (checked
        // above), so this index is in range.
        const auto idx = static_cast<std::size_t>(t.degree);
        coeffs[idx] = algebra::simplify(Expr::add(std::move(coeffs[idx]), std::move(t.coeff)));
    }

    // Trim leading zeros
    while (coeffs.size() > 1 && coeffs.back()->is_zero())
        coeffs.pop_back();
    return coeffs;
}

auto classify_linear_term(const Expr& term,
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

auto walk_linear_add_tree(const Expr& node,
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

auto extract_linear_eq(const Expr& expr,
                       const std::vector<std::string>& vars)
    -> LinearEq {
    using E = Expr;
    LinearEq eq;
    eq.constant = nullptr;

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
            auto term = negated ? Expr::neg(std::move(info->coeff)) : std::move(info->coeff);
            if (!eq.constant)
                eq.constant = std::move(term);
            else
                eq.constant = Expr::add(std::move(eq.constant), std::move(term));
        } else {
            auto term = negated ? Expr::neg(std::move(info->coeff)) : std::move(info->coeff);
            auto& slot = eq.coeffs[info->var];
            if (slot) {
                slot = Expr::add(std::move(slot), std::move(term));
            } else {
                slot = std::move(term);
            }
        }
    };

    collect(expr, false);
    if (!eq.constant) eq.constant = Expr::number_int(0);
    eq.constant = algebra::simplify(std::move(eq.constant));
    for (auto& [v, c] : eq.coeffs) {
        c = algebra::simplify(std::move(c));
    }
    return eq;
}
}  // namespace algebra::detail::solve
