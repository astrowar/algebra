#pragma once
// ── Expression tree ───────────────────────────────────────────────────────────
// Expr is a move-only expression tree. Numeric type is a property of each
// Number leaf (NumValue: Int / Rational / Real), not of the tree — a single
// tree may mix kinds (e.g. 1 + 3.14). Leaves are Number / Variable; internal
// nodes are unary Neg, binary Add/Sub/Mul/Div/Pow, or variadic
// Apply(name, args...).
//

#include <algebra/core/limits.hpp>
#include <algebra/expr/expr_core.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {

class Expr {
public:
    enum class Op { Number, Variable, Neg, Add, Sub, Mul, Div, Pow, Apply };

    NumValue      num{};   // Number leaf
    std::string   name;    // Variable / Apply
    Op            op    = Op::Number;
    UExpr lhs;
    UExpr rhs;
    std::vector<UExpr> args; // for Apply: function arguments

    Expr() = default;
    Expr(Expr&&) noexcept = default;
    Expr& operator=(Expr&&) noexcept = default;
    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;

    // Destruction is iterative on purpose. The implicit member-wise destructor
    // would chain one frame per level through unique_ptr<Expr>, so releasing a
    // deep tree (a 20 000-level expression parsed from an untrusted string)
    // overflows the stack while freeing it. Here the children are detached into
    // a worklist and each node is destroyed with its child pointers already
    // null, so the recursion never goes deeper than one frame.
    ~Expr() {
        std::vector<UExpr> pending;
        pending.push_back(std::move(lhs));
        pending.push_back(std::move(rhs));
        for (auto& a : args) pending.push_back(std::move(a));
        while (!pending.empty()) {
            UExpr top = std::move(pending.back());
            pending.pop_back();
            if (!top) continue;
            pending.push_back(std::move(top->lhs));
            pending.push_back(std::move(top->rhs));
            for (auto& a : top->args) pending.push_back(std::move(a));
        }
    }

    // ── Factories ──────────────────────────────────────────────────────────

    [[nodiscard]] static auto number(NumValue v) -> UExpr {
        auto e = std::make_unique<Expr>();
        e->op = Op::Number;
        e->num = v;   // NumValue is trivially copyable: no move to be had
        return e;
    }

    [[nodiscard]] static auto number_int(std::int64_t v) -> UExpr {
        return number(NumValue{v});
    }
    [[nodiscard]] static auto number_rational(Rational v) -> UExpr {
        return number(NumValue{v});   // Rational is trivially copyable
    }
    [[nodiscard]] static auto number_real(double v) -> UExpr {
        return number(NumValue{v});
    }

    [[nodiscard]] static auto variable(std::string_view n) -> UExpr {
        auto e  = std::make_unique<Expr>();
        e->op   = Op::Variable;
        e->name = n;
        return e;
    }

    [[nodiscard]] static auto neg(UExpr operand) -> UExpr {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Neg;
        e->lhs = std::move(operand);
        return e;
    }

    [[nodiscard]] static auto add(UExpr l, UExpr r) -> UExpr {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Add;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto sub(UExpr l, UExpr r) -> UExpr {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Sub;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto mul(UExpr l, UExpr r) -> UExpr {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Mul;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto div(UExpr l, UExpr r) -> UExpr {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Div;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto pow(UExpr base, UExpr exp) -> UExpr {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Pow;
        e->lhs = std::move(base);
        e->rhs = std::move(exp);
        return e;
    }

    // Function application: name(arg1, arg2, ..., argN)
    [[nodiscard]] static auto apply(std::string_view name,
                                    std::vector<UExpr> a) -> UExpr {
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

    // Iterative (stack-safe) deep copy: same reason as the destructor.
    [[nodiscard]] auto clone() const -> UExpr {
        auto root = std::make_unique<Expr>();
        std::vector<std::pair<const Expr*, Expr*>> work;
        work.emplace_back(this, root.get());
        while (!work.empty()) {
            const auto [src, dst] = work.back();
            work.pop_back();
            dst->op   = src->op;
            dst->num  = src->num;
            dst->name = src->name;
            if (src->lhs) {
                dst->lhs = std::make_unique<Expr>();
                work.emplace_back(src->lhs.get(), dst->lhs.get());
            }
            if (src->rhs) {
                dst->rhs = std::make_unique<Expr>();
                work.emplace_back(src->rhs.get(), dst->rhs.get());
            }
            for (const auto& a : src->args) {
                dst->args.push_back(std::make_unique<Expr>());
                work.emplace_back(a.get(), dst->args.back().get());
            }
        }
        return root;
    }

    [[nodiscard]] auto print() const -> std::string {
        std::ostringstream os;
        detail::expr::print_into_impl(os, *this, 0, 0, -1);
        return os.str();
    }

    [[nodiscard]] auto short_print(int max_depth = 2) const -> std::string {
        std::ostringstream os;
        detail::expr::print_into_impl(os, *this, 0, 0, max_depth);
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
    // Iterative walk (stack-safe on deep trees).
    [[nodiscard]] auto free_variables() const -> std::vector<std::string> {
        std::vector<std::string> out;
        std::vector<const Expr*> stack;
        stack.push_back(this);
        while (!stack.empty()) {
            const Expr* e = stack.back();
            stack.pop_back();
            switch (e->op) {
                case Op::Variable: out.push_back(e->name); break;
                case Op::Neg:      stack.push_back(e->lhs.get()); break;
                case Op::Add:
                case Op::Sub:
                case Op::Mul:
                case Op::Div:
                case Op::Pow:
                    stack.push_back(e->lhs.get());
                    stack.push_back(e->rhs.get());
                    break;
                case Op::Apply:    for (const auto& a : e->args) stack.push_back(a.get()); break;
                case Op::Number:   break;
            }
        }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    }

    // True when the tree is deeper than the recursive passes can safely walk.
    // Every value-producing transform recurses one frame per level, so the entry
    // points ask this once and refuse (input returned unchanged / refusal reported)
    // instead of running the stack out. The walk stops as soon as the ceiling is
    // exceeded, so the check itself is O(cap + nodes visited).
    [[nodiscard]] auto too_deep(int cap = kMaxTransformDepth) const -> bool {
        if (cap <= 0) return true;
        std::vector<std::pair<const Expr*, int>> stack;
        stack.emplace_back(this, 1);
        while (!stack.empty()) {
            const auto [e, d] = stack.back();
            stack.pop_back();
            if (d > cap) return true;
            const int nd = d + 1;
            switch (e->op) {
                case Op::Neg:
                    stack.emplace_back(e->lhs.get(), nd);
                    break;
                case Op::Add:
                case Op::Sub:
                case Op::Mul:
                case Op::Div:
                case Op::Pow:
                    stack.emplace_back(e->lhs.get(), nd);
                    stack.emplace_back(e->rhs.get(), nd);
                    break;
                case Op::Apply:
                    for (const auto& a : e->args) stack.emplace_back(a.get(), nd);
                    break;
                case Op::Number:
                case Op::Variable:
                    break;
            }
        }
        return false;
    }

    // Longest root-to-leaf path (1 for a leaf). Iterative, and capped at
    // kMaxReportedDepth so a pathological tree still answers in bounded work.
    // Callers use it to decide whether a recursive transform is safe to run.
    [[nodiscard]] auto depth() const -> int {
        int best = 0;
        std::vector<std::pair<const Expr*, int>> stack;
        stack.emplace_back(this, 1);
        while (!stack.empty()) {
            const auto [e, d] = stack.back();
            stack.pop_back();
            if (d > best) best = d;
            if (d >= kMaxReportedDepth) continue;   // capped, not truncated silently: best is the cap
            const int nd = d + 1;
            switch (e->op) {
                case Op::Neg:      stack.emplace_back(e->lhs.get(), nd); break;
                case Op::Add:
                case Op::Sub:
                case Op::Mul:
                case Op::Div:
                case Op::Pow:
                    stack.emplace_back(e->lhs.get(), nd);
                    stack.emplace_back(e->rhs.get(), nd);
                    break;
                case Op::Apply:    for (const auto& a : e->args) stack.emplace_back(a.get(), nd); break;
                case Op::Number:
                case Op::Variable: break;
            }
        }
        return best;
    }

};

} // namespace algebra

#include <algebra/expr/expr_eval.hpp>
#include <algebra/expr/expr_print.hpp>
#include <algebra/expr/expr_shape.hpp>
