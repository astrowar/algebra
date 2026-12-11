// ── Walks for <algebra/expr/expr.hpp>: clone and the structural walks ──────────
// Companion TU to expr_ops.cpp (factories/destructor/printing). These four are
// the iterative tree WALKS — separated so each TU stays inside the line gate.
#include <algebra/expr/expr.hpp>

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace algebra {

// ── Tree operations ────────────────────────────────────────────────────────────

// Iterative (stack-safe) deep copy: same reason as the destructor.
auto Expr::clone() const -> UExpr {
    auto root = std::make_unique<Expr>();
    std::vector<std::pair<const Expr*, Expr*>> work;
    work.emplace_back(this, root.get());
    while (!work.empty()) {
        const auto [src, dst] = work.back();
        work.pop_back();

        dst->op = src->op;
        if (src->extra) {
            dst->extra = std::make_unique<Extra>();
            dst->num() = src->num();
            dst->extra->sym = src->extra->sym;  // ids are values: shared trivially
            for (const auto& a : src->args()) {
                dst->args().push_back(std::make_unique<Expr>());
                work.emplace_back(a.get(), dst->args().back().get());
            }
        }
        if (src->lhs) {
            dst->lhs = std::make_unique<Expr>();
            work.emplace_back(src->lhs.get(), dst->lhs.get());
        }
        if (src->rhs) {
            dst->rhs = std::make_unique<Expr>();
            work.emplace_back(src->rhs.get(), dst->rhs.get());
        }
    }
    return root;
}

// Sorted list of distinct variable names occurring in the tree.
// Iterative walk (stack-safe on deep trees).
auto Expr::free_variables() const -> std::vector<std::string> {
    std::vector<std::string> out;
    std::vector<const Expr*> stack;
    stack.push_back(this);
    while (!stack.empty()) {
        const Expr* e = stack.back();
        stack.pop_back();
        switch (e->op) {
            case Op::Variable: out.push_back(std::string(e->name())); break;
            case Op::Neg:      stack.push_back(e->lhs.get()); break;
            case Op::Add:
            case Op::Sub:
            case Op::Mul:
            case Op::Div:
            case Op::Pow:
                stack.push_back(e->lhs.get());
                stack.push_back(e->rhs.get());
                break;
            case Op::Apply:    for (const auto& a : e->args()) stack.push_back(a.get()); break;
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
auto expr_too_deep(const Expr& root, int cap) -> bool {
    if (cap <= 0) return true;
    std::vector<std::pair<const Expr*, int>> stack;
    stack.emplace_back(&root, 1);
    while (!stack.empty()) {
        const auto [e, d] = stack.back();
        stack.pop_back();
        if (d > cap) return true;
        const int nd = d + 1;
        switch (e->op) {
            case Expr::Op::Neg:
                stack.emplace_back(e->lhs.get(), nd);
                break;
            case Expr::Op::Add:
            case Expr::Op::Sub:
            case Expr::Op::Mul:
            case Expr::Op::Div:
            case Expr::Op::Pow:
                stack.emplace_back(e->lhs.get(), nd);
                stack.emplace_back(e->rhs.get(), nd);
                break;
            case Expr::Op::Apply:
                for (const auto& a : e->args()) stack.emplace_back(a.get(), nd);
                break;
            case Expr::Op::Number:
            case Expr::Op::Variable:
                break;
        }
    }
    return false;
}

// Longest root-to-leaf path (1 for a leaf). Iterative, and capped at
// kMaxReportedDepth so a pathological tree still answers in bounded work.
auto Expr::depth() const -> int {
    int best = 0;
    std::vector<std::pair<const Expr*, int>> stack;
    stack.emplace_back(this, 1);
    while (!stack.empty()) {
        const auto [e, d] = stack.back();
        stack.pop_back();
        if (d > best) best = d;
        if (d >= kMaxReportedDepth) continue;   // capped, not truncated silently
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
            case Op::Apply:    for (const auto& a : e->args()) stack.emplace_back(a.get(), nd); break;
            case Op::Number:
            case Op::Variable: break;
        }
    }
    return best;
}
auto expr_too_deep(const UExpr& e, int cap) -> bool {
    return e && expr_too_deep(*e, cap);
}

}  // namespace algebra
