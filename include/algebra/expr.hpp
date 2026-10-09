#pragma once
// ── Expression tree ───────────────────────────────────────────────────────────
// Expr is a move-only expression tree. Numeric type is a property of each
// Number leaf (NumValue: Int / Rational / Real), not of the tree — a single
// tree may mix kinds (e.g. 1 + 3.14). Leaves are Number / Variable; internal
// nodes are unary Neg, binary Add/Sub/Mul/Div/Pow, or variadic
// Apply(name, args...).
//

#include <algebra/expr_core.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

class Expr {
public:
    enum class Op { Number, Variable, Neg, Add, Sub, Mul, Div, Pow, Apply };

    NumValue      num{};   // Number leaf
    std::string   name;    // Variable / Apply
    Op            op    = Op::Number;
    std::unique_ptr<Expr> lhs;
    std::unique_ptr<Expr> rhs;
    std::vector<std::unique_ptr<Expr>> args; // for Apply: function arguments

    Expr() = default;
    Expr(Expr&&) noexcept = default;
    Expr& operator=(Expr&&) noexcept = default;
    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;

    // ── Factories ──────────────────────────────────────────────────────────

    [[nodiscard]] static auto number(NumValue v) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op = Op::Number;
        e->num = std::move(v);
        return e;
    }

    [[nodiscard]] static auto number_int(std::int64_t v) -> std::unique_ptr<Expr> {
        return number(NumValue{v});
    }
    [[nodiscard]] static auto number_rational(Rational v) -> std::unique_ptr<Expr> {
        return number(NumValue{std::move(v)});
    }
    [[nodiscard]] static auto number_real(double v) -> std::unique_ptr<Expr> {
        return number(NumValue{v});
    }

    [[nodiscard]] static auto variable(std::string_view n) -> std::unique_ptr<Expr> {
        auto e  = std::make_unique<Expr>();
        e->op   = Op::Variable;
        e->name = n;
        return e;
    }

    [[nodiscard]] static auto neg(std::unique_ptr<Expr> operand) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Neg;
        e->lhs = std::move(operand);
        return e;
    }

    [[nodiscard]] static auto add(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Add;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto sub(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Sub;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto mul(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Mul;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto div(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Div;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto pow(std::unique_ptr<Expr> base, std::unique_ptr<Expr> exp) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Pow;
        e->lhs = std::move(base);
        e->rhs = std::move(exp);
        return e;
    }

    // Function application: name(arg1, arg2, ..., argN)
    [[nodiscard]] static auto apply(std::string_view name,
                                    std::vector<std::unique_ptr<Expr>> a) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op   = Op::Apply;
        e->name = name;
        e->args = std::move(a);
        return e;
    }

    // ── Evaluation ─────────────────────────────────────────────────────────

    // Evaluates the tree to a single promoted NumValue. Mathematical
    // constants (pi, e) evaluate to Real values; transcendentals require a
    // Real argument. Throws on unbound variables or domain errors.
    [[nodiscard]] auto evaluate() const -> NumValue {
        return detail::expr::evaluate_impl(*this);
    }

    // ── Tree operations ────────────────────────────────────────────────────

    [[nodiscard]] auto clone() const -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op    = op;
        e->num   = num;
        e->name  = name;
        if (lhs) e->lhs = lhs->clone();
        if (rhs) e->rhs = rhs->clone();
        for (auto& a : args) e->args.push_back(a->clone());
        return e;
    }

    [[nodiscard]] auto print() const -> std::string {
        std::ostringstream os;
        detail::expr::print_into_impl(os, *this, 0);
        return os.str();
    }

    // ── Structural helpers ─────────────────────────────────────────────────

    [[nodiscard]] auto is_number(const NumValue& v) const -> bool {
        return op == Op::Number && num == v;
    }

    [[nodiscard]] auto is_zero() const -> bool {
        return op == Op::Number && num == NumValue{std::int64_t{0}};
    }
    [[nodiscard]] auto is_one() const -> bool {
        return op == Op::Number && num == NumValue{std::int64_t{1}};
    }
    [[nodiscard]] auto is_neg_one() const -> bool {
        return op == Op::Number && num == NumValue{std::int64_t{-1}};
    }

    [[nodiscard]] auto is_var(std::string_view n) const -> bool {
        return op == Op::Variable && name == n;
    }

    // Sorted list of distinct variable names occurring in the tree.
    [[nodiscard]] auto free_variables() const -> std::vector<std::string> {
        std::vector<std::string> out;
        std::function<void(const Expr&)> walk = [&](const Expr& e) {
            switch (e.op) {
                case Op::Variable: out.push_back(e.name); break;
                case Op::Neg:      walk(*e.lhs); break;
                case Op::Add:
                case Op::Sub:
                case Op::Mul:
                case Op::Div:
                case Op::Pow:      walk(*e.lhs); walk(*e.rhs); break;
                case Op::Apply:    for (auto& a : e.args) walk(*a); break;
                case Op::Number:   break;
            }
        };
        walk(*this);
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    }

};

} // namespace algebra

#include <algebra/expr_eval.hpp>
#include <algebra/expr_print.hpp>
