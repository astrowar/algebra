#pragma once
// ── TrigExpand — fixed trig relation table, expanding direction ─────────────
// Pure one-pass bottom-up rewrite (no domain machinery, no budgets, no
// trailing simplify): a double-angle argument 2·u is expanded to the base
// argument u, for the pre-defined relations of the table in trig.hpp:
//
//   sin(2u) → 2·sin(u)·cos(u)
//   cos(2u) → cos(u)² − sin(u)²
//   tan(2u) → 2·tan(u)/(1 − tan(u)²)
//
// Only the exact 2·u argument shape expands (sin(3x) is left alone); every
// other node is untouched, so tan(x) → tan(x) and sin(x) → sin(x).
#include <algebra/expr.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace algebra::detail::trig_rewrite {

// (duplicated from trig_reduce.hpp — the two direction files stay
// independent; same precedent as isqrt in expr_eval/domain_eval)
inline auto collect_mul_factors_x(const Expr& n, std::vector<const Expr*>& out)
    -> void {
    if (n.op == Expr::Op::Mul && n.lhs && n.rhs) {
        collect_mul_factors_x(*n.lhs, out);
        collect_mul_factors_x(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

inline auto is_number_x(const Expr& e, std::int64_t v) -> bool {
    return e.op == Expr::Op::Number && e.num == NumValue{v};
}

// arg is 2·u with u a single non-numeric factor? (2·2 does not expand.)
inline auto is_two_times(const Expr& arg, const Expr** u) -> bool {
    using E = Expr;
    std::vector<const E*> factors;
    collect_mul_factors_x(arg, factors);
    const E* two = nullptr;
    const E* rest = nullptr;
    for (const E* f : factors) {
        if (is_number_x(*f, 1)) continue;
        if (is_number_x(*f, 2)) { if (two) return false; two = f; continue; }
        if (f->op == E::Op::Number) return false;
        if (rest) return false;
        rest = f;
    }
    if (!two || !rest) return false;
    *u = rest;
    return true;
}

}  // namespace algebra::detail::trig_rewrite

namespace algebra {

// One bottom-up pass of the fixed table (trig.hpp).
[[nodiscard]] inline auto trig_expand(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr> {
    namespace T = detail::trig_rewrite;
    using E = Expr;
    auto one = [](std::unique_ptr<E> a) {
        std::vector<std::unique_ptr<E>> v;
        v.push_back(std::move(a));
        return v;
    };
    std::function<void(std::unique_ptr<E>&)> rec =
        [&](std::unique_ptr<E>& n) {
            if (n->lhs) rec(n->lhs);
            if (n->rhs) rec(n->rhs);
            for (auto& a : n->args) rec(a);
            if (n->op != E::Op::Apply || n->args.size() != 1) return;
            const auto& arg = *n->args[0];

            // Angle addition: sin(a+b) → sin(a)*cos(b) + cos(a)*sin(b)
            if ((n->name == "sin" || n->name == "cos" || n->name == "tan")
                && arg.op == E::Op::Add) {
                auto a1 = arg.lhs->clone();
                auto a2 = arg.rhs->clone();
                if (n->name == "sin") {
                    auto t1 = E::mul(E::apply("sin", one(a1->clone())),
                                     E::apply("cos", one(a2->clone())));
                    auto t2 = E::mul(E::apply("cos", one(std::move(a1))),
                                     E::apply("sin", one(std::move(a2))));
                    n = E::add(std::move(t1), std::move(t2));
                } else if (n->name == "cos") {
                    auto t1 = E::mul(E::apply("cos", one(a1->clone())),
                                     E::apply("cos", one(a2->clone())));
                    auto t2 = E::mul(E::apply("sin", one(std::move(a1))),
                                     E::apply("sin", one(std::move(a2))));
                    n = E::sub(std::move(t1), std::move(t2));
                } else {  // tan
                    auto num = E::add(E::apply("tan", one(a1->clone())),
                                       E::apply("tan", one(a2->clone())));
                    auto den = E::sub(E::number(NumValue{std::int64_t{1}}),
                                     E::mul(E::apply("tan", one(std::move(a1))),
                                           E::apply("tan", one(std::move(a2)))));
                    n = E::div(std::move(num), std::move(den));
                }
                return;
            }

            // Double-angle: sin(2u) → 2*sin(u)*cos(u), etc.
            const E* u = nullptr;
            if (!T::is_two_times(arg, &u)) return;
            if (n->name == "sin") {
                // Left-leaning so the printer emits "2 * sin(x) * cos(x)"
                // (a composite right-hand factor would get parentheses).
                n = E::mul(E::mul(E::number(NumValue{std::int64_t{2}}),
                                  E::apply("sin", one(u->clone()))),
                          E::apply("cos", one(u->clone())));
            } else if (n->name == "cos") {
                n = E::sub(E::pow(E::apply("cos", one(u->clone())),
                                 E::number(NumValue{std::int64_t{2}})),
                          E::pow(E::apply("sin", one(u->clone())),
                                 E::number(NumValue{std::int64_t{2}})));
            } else if (n->name == "tan") {
                n = E::div(E::mul(E::number(NumValue{std::int64_t{2}}),
                                 E::apply("tan", one(u->clone()))),
                          E::sub(E::number(NumValue{std::int64_t{1}}),
                                 E::pow(E::apply("tan", one(u->clone())),
                                       E::number(NumValue{std::int64_t{2}}))));
            }
        };
    rec(e);
    return e;
}

}  // namespace algebra
