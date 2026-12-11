// ── Definitions for <algebra/eliminate.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/eliminate/eliminate.hpp>
#include "core/expr/expr_shape.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::eliminate {

auto has_var(const Expr& e, Var target) -> bool {
    if (e.op == Expr::Op::Variable) return target.matches(e.sym_id());
    if (e.op == Expr::Op::Neg) return has_var(*e.lhs, target);
    if (e.op == Expr::Op::Add || e.op == Expr::Op::Sub ||
        e.op == Expr::Op::Mul || e.op == Expr::Op::Div ||
        e.op == Expr::Op::Pow) {
        if (e.lhs && has_var(*e.lhs, target)) return true;
        if (e.rhs && has_var(*e.rhs, target)) return true;
        return false;
    }
    if (e.op == Expr::Op::Apply) {
        for (auto& a : e.args()) if (has_var(*a, target)) return true;
    }
    return false;
}

auto is_linear_in(const Expr& e, Var target) -> bool {
    if (!has_var(e, target)) return false;
    if (e.op == Expr::Op::Variable) return target.matches(e.sym_id());
    if (e.op == Expr::Op::Neg) return is_linear_in(*e.lhs, target);
    if (e.op == Expr::Op::Add || e.op == Expr::Op::Sub) {
        auto l_ok = has_var(*e.lhs, target) ? is_linear_in(*e.lhs, target) : true;
        auto r_ok = has_var(*e.rhs, target) ? is_linear_in(*e.rhs, target) : true;
        return l_ok && r_ok;
    }
    if (e.op == Expr::Op::Mul) {
        auto l = has_var(*e.lhs, target);
        auto r = has_var(*e.rhs, target);
        if (l && r) return false;
        if (l) return is_linear_in(*e.lhs, target);
        if (r) return is_linear_in(*e.rhs, target);
        return false;
    }
    if (e.op == Expr::Op::Pow) {
        // Pow(var, k) with an integral k is linear when k <= 1; a symbolic
        // exponent (x^y) is not a power of `var` the isolator can use.
        // The exponent helper still speaks in NAMES (a different module's debt); the
        // identity decodes once, here, and only on this branch.
        auto ex = detail::expr::as_var_power(e, name_of(target.id()));
        return ex && *ex <= 1;
    }
    if (e.op == Expr::Op::Div)
        return !has_var(*e.rhs, target) && is_linear_in(*e.lhs, target);
    return false;
}

auto split_linear(const Expr& e, Var target)
    -> std::optional<LinearSplit> {
    using E = Expr;
    std::function<LinearSplit(const Expr&)> go =
        [&](const Expr& node) -> LinearSplit {
        if (node.op == E::Op::Number)
            return {nullptr, node.clone()};
        if (node.op == E::Op::Variable) {
            if (target.matches(node.sym_id()))
                return {E::number_int(1), E::number_int(0)};
            return {nullptr, node.clone()};
        }
        if (node.op == E::Op::Neg) {
            auto s = go(*node.lhs);
            if (s.coeff) s.coeff = E::neg(std::move(s.coeff));
            if (s.rest)  s.rest  = E::neg(std::move(s.rest));
            return s;
        }
        if (node.op == E::Op::Add) {
            auto a = go(*node.lhs);
            auto b = go(*node.rhs);
            auto merge = [](UExpr x, UExpr y)
                -> UExpr {
                if (!x) return y;
                if (!y) return x;
                return E::add(std::move(x), std::move(y));
            };
            return {merge(std::move(a.coeff), std::move(b.coeff)),
                    merge(std::move(a.rest), std::move(b.rest))};
        }
        if (node.op == E::Op::Sub) {
            auto a = go(*node.lhs);
            auto b = go(*node.rhs);
            if (b.coeff) b.coeff = E::neg(std::move(b.coeff));
            if (b.rest)  b.rest  = E::neg(std::move(b.rest));
            auto merge = [](UExpr x, UExpr y)
                -> UExpr {
                if (!x) return y;
                if (!y) return x;
                return E::add(std::move(x), std::move(y));
            };
            return {merge(std::move(a.coeff), std::move(b.coeff)),
                    merge(std::move(a.rest), std::move(b.rest))};
        }
        if (node.op == E::Op::Mul) {
            auto l = go(*node.lhs);
            auto r = go(*node.rhs);
            bool lc = !!l.coeff, rc = !!r.coeff;
            if (lc && !rc) {
                // coeff = l.coeff * r.rest; rest = l.rest (if any)
                auto c = r.rest
                    ? E::mul(std::move(l.coeff), std::move(r.rest))
                    : std::move(l.coeff);
                return {std::move(c), std::move(l.rest)};
            }
            if (rc && !lc) {
                auto c = l.rest
                    ? E::mul(std::move(r.coeff), std::move(l.rest))
                    : std::move(r.coeff);
                return {std::move(c), std::move(r.rest)};
            }
            return {nullptr, node.clone()};
        }
        return {nullptr, node.clone()};
    };
    auto r = go(e);
    if (!r.coeff) return std::nullopt;
    return r;
}

auto equation_side(const Condition& c) -> UExpr {
    return Expr::sub(c.lhs->clone(), c.rhs->clone());
}

auto to_equation_list(const Condition& c,
                      std::vector<UExpr>& out)
    -> bool {
    if (c.op == Condition::Op::True) return true;  // out stays empty
    if (c.op == Condition::Op::False) {
        out.push_back(Expr::number_int(1));  // 1=0 → contradiction
        return true;
    }
    if (c.is_atom() && c.op == Condition::Op::Eq) {
        out.push_back(equation_side(c));
        return true;
    }
    if (c.op == Condition::Op::And) {
        for (auto& ch : c.children) {
            if (!to_equation_list(*ch, out)) return false;
        }
        return true;
    }
    return false;
}
}  // namespace algebra::detail::eliminate
