#pragma once
// ── Collect ─────────────────────────────────────────────────────────────────────
// Collect terms in a common variable:
//   collect(x*y + x*z + w, "x") → x * (y + z) + w
//
// Algorithm: expand, group terms by degree in `var`, rebuild as
//   c_0 + var * c_1 + var^2 * c_2 + ...
// For non-polynomial inputs the expression is returned unchanged.

#include <algebra/expr.hpp>
#include <algebra/expand.hpp>
#include <algebra/simplify.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

namespace detail {
namespace collect {

// Count occurrences of `var` as a multiplicative factor in `node`.
inline auto degree_in(const Expr& node, std::string_view var) -> int {
    using E = Expr;
    switch (node.op) {
        case E::Op::Variable:
            return (node.name == var) ? 1 : 0;
        case E::Op::Number:
            return 0;
        case E::Op::Neg:
            return degree_in(*node.lhs, var);
        case E::Op::Mul:
            return degree_in(*node.lhs, var) + degree_in(*node.rhs, var);
        case E::Op::Pow:
            if (node.lhs->op == E::Op::Variable && node.lhs->name == var
                && node.rhs->op == E::Op::Number) {
                auto k = node.rhs->num.as_int();
                return k ? *k : 0;
            }
            return 0;
        default:
            return 0;
    }
}

// Factor out var^d from `node`; return the remaining expression.
// If d==0, returns a clone of node.
inline auto strip_var(const Expr& node, int d, std::string_view var)
    -> std::unique_ptr<Expr> {
    using E = Expr;
    using NV = NumValue;
    if (d == 0)
        return node.clone();
    switch (node.op) {
        case E::Op::Variable:
            // Either it's our var (consumed) or a different var (kept).
            return (node.name == var)
                ? nullptr  // caller handles: this factor was consumed
                : node.clone();
        case E::Op::Neg: {
            auto rest = strip_var(*node.lhs, d, var);
            if (!rest) return nullptr;
            if (rest->op == E::Op::Number && rest->num == NV{std::int64_t{1}})
                return nullptr;
            return E::neg(std::move(rest));
        }
        case E::Op::Mul: {
            int dl = degree_in(*node.lhs, var);
            int dr = degree_in(*node.rhs, var);
            auto rl = strip_var(*node.lhs, dl, var);
            auto rr = strip_var(*node.rhs, dr, var);
            std::vector<std::unique_ptr<E>> parts;
            if (rl) parts.push_back(std::move(rl));
            if (rr) parts.push_back(std::move(rr));
            if (parts.empty()) return E::number(NV{std::int64_t{1}});
            auto acc = std::move(parts.front());
            for (std::size_t i = 1; i < parts.size(); ++i)
                acc = E::mul(std::move(acc), std::move(parts[i]));
            return std::move(acc);
        }
        case E::Op::Pow:
            if (node.lhs->op == E::Op::Variable && node.lhs->name == var)
                return nullptr;  // fully consumed
            return node.clone();
        default:
            return node.clone();
    }
}

}  // namespace collect
}  // namespace detail

[[nodiscard]] inline auto collect(std::unique_ptr<Expr> e, std::string_view var)
    -> std::unique_ptr<Expr> {
    using E = Expr;
    using NV = NumValue;

    auto expanded = expand(std::move(e));

    // Group terms by their degree in `var`.
    std::map<int, std::vector<std::unique_ptr<E>>> by_degree;

    auto walk = [&](auto&& self, const E& node) -> void {
        if (node.op == E::Op::Add) {
            self(self, *node.lhs);
            self(self, *node.rhs);
            return;
        }
        if (node.op == E::Op::Sub) {
            self(self, *node.lhs);
            auto neg = E::neg(node.rhs->clone());
            self(self, *neg);
            return;
        }
        int deg = detail::collect::degree_in(node, var);
        if (deg == 0) {
            by_degree[0].push_back(node.clone());
        } else {
            auto rest = detail::collect::strip_var(node, deg, var);
            if (!rest) rest = E::number(NV{std::int64_t{1}});
            by_degree[deg].push_back(std::move(rest));
        }
    };
    walk(walk, *expanded);

    if (by_degree.empty())
        return expanded;

    // Rebuild: c_0 + var * c_1 + var^2 * c_2 + ...
    std::vector<std::unique_ptr<E>> terms;
    for (auto& [deg, exprs] : by_degree) {
        std::unique_ptr<E> sum;
        for (auto& e2 : exprs) {
            if (!sum)
                sum = std::move(e2);
            else
                sum = E::add(std::move(sum), std::move(e2));
        }
        if (!sum) continue;
        if (deg == 0) {
            terms.push_back(std::move(sum));
        } else {
            auto v = E::variable(var);
            auto varpow = (deg == 1)
                ? std::move(v)
                : E::pow(std::move(v), E::number(NV{static_cast<std::int64_t>(deg)}));
            terms.push_back(E::mul(std::move(sum), std::move(varpow)));
        }
    }

    if (terms.empty())
        return expanded;
    if (terms.size() == 1)
        return simplify(std::move(terms.front()));
    auto result = std::move(terms.front());
    for (std::size_t i = 1; i < terms.size(); ++i)
        result = E::add(std::move(result), std::move(terms[i]));
    return simplify(std::move(result));
}

} // namespace algebra
