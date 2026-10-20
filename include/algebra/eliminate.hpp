#pragma once
// ── Variable Elimination ─────────────────────────────────────────────────────
// Eliminates one or more variables from a system of equations, returning the
// constraint on the remaining variables.
//
// Strategy (per eliminated variable):
//   1. Substitution: find an equation linear in the target, isolate,
//      substitute into all others.
//   2. Quadratic combination: when no equation is linear but two are
//      quadratic in the target, eliminate by cross-multiplication.
//   3. Disjunction distribution: eliminate independently through each Or branch.
//
// Example:
//   eliminate(parse_condition("x + y == 10 && x - y == 4"), {"y"})
//   → x == 7
//
//   eliminate(parse_condition("x^2 + y^2 == 25 && y == x + 1"), {"y"})
//   → x^2 + x - 12 == 0

#include <algebra/condition.hpp>
#include <algebra/expr.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/solve_detail.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Result ──────────────────────────────────────────────────────────────────

struct EliminateResult {
    std::unique_ptr<Condition> condition;
    bool complete = true;
    std::string method;
};

// ── Internal ─────────────────────────────────────────────────────────────────

namespace detail {
namespace eliminate {

// Does the expression contain the variable?
[[nodiscard]] inline auto has_var(const Expr& e, std::string_view var) -> bool {
    if (e.op == Expr::Op::Variable) return e.name == var;
    if (e.op == Expr::Op::Neg) return has_var(*e.lhs, var);
    if (e.op == Expr::Op::Add || e.op == Expr::Op::Sub ||
        e.op == Expr::Op::Mul || e.op == Expr::Op::Div ||
        e.op == Expr::Op::Pow) {
        if (e.lhs && has_var(*e.lhs, var)) return true;
        if (e.rhs && has_var(*e.rhs, var)) return true;
        return false;
    }
    if (e.op == Expr::Op::Apply) {
        for (auto& a : e.args) if (has_var(*a, var)) return true;
    }
    return false;
}

// Is the expression at most linear in `var`?
// Children not containing `var` are trivially at-most-linear (degree 0).
[[nodiscard]] inline auto is_linear_in(const Expr& e, std::string_view var) -> bool {
    if (!has_var(e, var)) return false;
    if (e.op == Expr::Op::Variable) return e.name == var;
    if (e.op == Expr::Op::Neg) return is_linear_in(*e.lhs, var);
    if (e.op == Expr::Op::Add || e.op == Expr::Op::Sub) {
        auto l_ok = has_var(*e.lhs, var) ? is_linear_in(*e.lhs, var) : true;
        auto r_ok = has_var(*e.rhs, var) ? is_linear_in(*e.rhs, var) : true;
        return l_ok && r_ok;
    }
    if (e.op == Expr::Op::Mul) {
        auto l = has_var(*e.lhs, var);
        auto r = has_var(*e.rhs, var);
        if (l && r) return false;
        if (l) return is_linear_in(*e.lhs, var);
        if (r) return is_linear_in(*e.rhs, var);
        return false;
    }
    if (e.op == Expr::Op::Pow) {
        if (e.lhs->is_var(var)) {
            auto ex = e.rhs->num.as_int();
            return ex && *ex <= 1;
        }
        return false;
    }
    if (e.op == Expr::Op::Div)
        return !has_var(*e.rhs, var) && is_linear_in(*e.lhs, var);
    return false;
}

// Split E into (coeff * var + rest). Returns nullopt if var doesn't appear.
struct LinearSplit {
    std::unique_ptr<Expr> coeff;
    std::unique_ptr<Expr> rest;
};

[[nodiscard]] inline auto split_linear(const Expr& e, std::string_view var)
    -> std::optional<LinearSplit> {
    using E = Expr;
    std::function<LinearSplit(const Expr&)> go =
        [&](const Expr& node) -> LinearSplit {
        if (node.op == E::Op::Number)
            return {nullptr, node.clone()};
        if (node.op == E::Op::Variable) {
            if (node.name == var)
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
            auto merge = [](std::unique_ptr<E> x, std::unique_ptr<E> y)
                -> std::unique_ptr<E> {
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
            auto merge = [](std::unique_ptr<E> x, std::unique_ptr<E> y)
                -> std::unique_ptr<E> {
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

// Equation side: lhs - rhs for an Eq atom.
[[nodiscard]] inline auto equation_side(const Condition& c) -> std::unique_ptr<Expr> {
    return Expr::sub(c.lhs->clone(), c.rhs->clone());
}

// Flatten a conjunction of equations into a list of (lhs - rhs) expressions.
// Returns false (and leaves `out` empty) if the condition contains
// non-equation atoms that cannot be expressed as polynomial sides.
[[nodiscard]] inline auto to_equation_list(const Condition& c,
                                            std::vector<std::unique_ptr<Expr>>& out)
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

// Rebuild a Condition from equation sides.
[[nodiscard]] inline auto from_equation_list(std::vector<std::unique_ptr<Expr>>& eqs)
    -> std::unique_ptr<Condition> {
    if (eqs.empty()) return Condition::true_c();
    std::vector<std::unique_ptr<Condition>> atoms;
    for (auto& e : eqs) {
        if (e->is_zero()) continue;
        if (e->op == Expr::Op::Number && !e->is_zero())
            return Condition::false_c();
        atoms.push_back(Condition::eq(std::move(e), Expr::number_int(0)));
    }
    if (atoms.empty()) return Condition::true_c();
    if (atoms.size() == 1) return std::move(atoms[0]);
    return Condition::connective(Condition::Op::And, std::move(atoms));
}

// Eliminate one variable from a list of equation sides (moved in/out).
[[nodiscard]] inline auto eliminate_one(
    std::vector<std::unique_ptr<Expr>> eqs,
    std::string_view var)
    -> std::vector<std::unique_ptr<Expr>> {

    // Try linear isolation.
    int lin_idx = -1;
    for (int i = 0; i < static_cast<int>(eqs.size()); ++i) {
        if (eqs[i]->is_zero()) continue;
        if (is_linear_in(*eqs[i], var)) { lin_idx = i; break; }
    }

    if (lin_idx >= 0) {
        auto split = split_linear(*eqs[lin_idx], var);
        if (!split) return std::move(eqs);
        auto coeff = std::move(split->coeff);
        auto rest = std::move(split->rest);
        if (!rest) rest = Expr::number_int(0);

        // var = -rest / coeff
        auto isolation = Expr::div(Expr::neg(std::move(rest)), std::move(coeff));

        std::vector<std::unique_ptr<Expr>> survivors;
        for (int i = 0; i < static_cast<int>(eqs.size()); ++i) {
            if (i == lin_idx) continue;
            if (eqs[i]->is_zero()) continue;
            auto sub = algebra::replace(std::move(eqs[i]), var, isolation->clone());
            auto s = algebra::simplify(std::move(sub));
            if (s->is_zero()) continue;
            if (s->op == Expr::Op::Number && !s->is_zero()) {
                // Contradiction: return a single "1" (= 0 means False).
                survivors.clear();
                survivors.push_back(Expr::number_int(1));
                return survivors;
            }
            survivors.push_back(std::move(s));
        }
        return survivors;
    }

    // Try quadratic combination (both at degree 2 in var).
    struct QInfo {
        std::unique_ptr<Expr> lead, mid, c;
        int degree = 0;
    };
    std::vector<QInfo> infos;
    for (auto& eq : eqs) {
        if (eq->is_zero()) { infos.push_back({}); continue; }
        QInfo q;
        std::map<std::string, std::unique_ptr<Expr>> terms;
        std::function<void(const Expr&)> collect = [&](const Expr& node) {
            if (node.op == Expr::Op::Add) {
                collect(*node.lhs); collect(*node.rhs); return;
            }
            if (node.op == Expr::Op::Sub) {
                auto neg = Expr::neg(node.rhs->clone());
                collect(*node.lhs); collect(*neg); return;
            }
            auto opt = detail::solve::classify_term(node, var);
            if (!opt) {
                if (!terms["c"]) terms["c"] = node.clone();
                else terms["c"] = Expr::add(std::move(terms["c"]), node.clone());
                return;
            }
            auto key = opt->degree == 2 ? "lead" : (opt->degree == 1 ? "mid" : "c");
            if (!terms[key]) terms[key] = std::move(opt->coeff);
            else terms[key] = Expr::add(std::move(terms[key]), std::move(opt->coeff));
        };
        collect(*eq);
        q.lead = std::move(terms["lead"]);
        q.mid  = std::move(terms["mid"]);
        q.c    = std::move(terms["c"]);
        q.degree = q.lead ? 2 : (q.mid ? 1 : 0);
        infos.push_back(std::move(q));
    }

    int q1 = -1, q2 = -1;
    for (int i = 0; i < static_cast<int>(infos.size()); ++i)
        if (infos[i].degree == 2) { if (q1 < 0) q1 = i; else { q2 = i; break; } }

    if (q1 >= 0 && q2 >= 0) {
        auto& A = infos[q1];
        auto& B = infos[q2];
        // Result: (A.lead * B.mid - B.lead * A.mid) * v
        //        + (A.lead * B.c - B.lead * A.c)
        auto mul_or_null = [](const std::unique_ptr<Expr>& a,
                              const std::unique_ptr<Expr>& b)
            -> std::unique_ptr<Expr> {
            if (!a || !b) return nullptr;
            return Expr::mul(a->clone(), b->clone());
        };
        auto sub_expr = [](std::unique_ptr<Expr> a, std::unique_ptr<Expr> b)
            -> std::unique_ptr<Expr> {
            if (!a) return b ? Expr::neg(std::move(b)) : nullptr;
            if (!b) return std::move(a);
            return Expr::sub(std::move(a), std::move(b));
        };

        auto lin_a = mul_or_null(A.lead, B.mid);
        auto lin_b = mul_or_null(B.lead, A.mid);
        auto lin = sub_expr(std::move(lin_a), std::move(lin_b));

        auto con_a = mul_or_null(A.lead, B.c);
        auto con_b = mul_or_null(B.lead, A.c);
        auto con = sub_expr(std::move(con_a), std::move(con_b));

        auto v = Expr::variable(var);
        std::unique_ptr<Expr> result;
        if (lin && con)
            result = Expr::add(Expr::mul(std::move(lin), std::move(v)), std::move(con));
        else if (lin)
            result = Expr::mul(std::move(lin), std::move(v));
        else if (con)
            result = std::move(con);
        else
            result = Expr::number_int(0);

        auto s = algebra::simplify(std::move(result));
        std::vector<std::unique_ptr<Expr>> survivors;
        if (!s->is_zero()) survivors.push_back(std::move(s));
        // Keep any non-quadratic equations (linear, constant) untouched.
        for (int i = 0; i < static_cast<int>(eqs.size()); ++i) {
            if (i == q1 || i == q2) continue;
            if (eqs[i]->is_zero()) continue;
            survivors.push_back(std::move(eqs[i]));
        }
        return survivors;
    }

    return std::move(eqs);
}

// Recursive driver.
[[nodiscard]] inline auto eliminate_inner(
    std::unique_ptr<Condition> system,
    std::vector<std::string> vars)
    -> EliminateResult {

    if (system->op == Condition::Op::Or) {
        std::vector<std::unique_ptr<Condition>> results;
        for (auto& ch : system->children) {
            auto sub = eliminate_inner(ch->clone(), vars);
            results.push_back(std::move(sub.condition));
        }
        return {Condition::connective(Condition::Op::Or, std::move(results)),
                true, "disjunction"};
    }

    std::vector<std::unique_ptr<Expr>> eqs;
    if (!to_equation_list(*system, eqs))
        return {std::move(system), false, "unsupported"};

    for (auto& v : vars) {
        auto tmp = eliminate_one(std::move(eqs), v);
        eqs.swap(tmp);
        // Check if the variable was actually eliminated
        for (auto& eq : eqs) {
            if (has_var(*eq, v))
                return {from_equation_list(eqs), false, "incomplete"};
        }
    }

    return {from_equation_list(eqs), true, "substitution"};
}

}  // namespace eliminate
}  // namespace detail

// ── Public entry point ───────────────────────────────────────────────────────

[[nodiscard]] inline auto eliminate(std::unique_ptr<Condition> system,
                                     std::vector<std::string> vars)
    -> EliminateResult {
    return detail::eliminate::eliminate_inner(std::move(system), std::move(vars));
}

}  // namespace algebra
