#pragma once
// ── Expand ─────────────────────────────────────────────────────────────────────
// Distributes products over sums, then simplifies.
//   Mul(A, Add(B, C)) → Add(Mul(A,B), Mul(A,C))
//   Mul(Add(B, C), A) → Add(Mul(B,A), Mul(C,A))

#include <algebra/simplify.hpp>

namespace algebra {

template <Numeric N>
auto expand(std::unique_ptr<Expr<N>> e) -> std::unique_ptr<Expr<N>> {
    using E = Expr<N>;

    auto rec = [&](auto&& self, std::unique_ptr<E> node) -> std::unique_ptr<E> {
        if (node->op == E::Op::Number || node->op == E::Op::Variable)
            return node;

        // Apply: recurse into args
        if (node->op == E::Op::Apply) {
            for (auto& a : node->args)
                a = self(self, std::move(a));
            return node;
        }

        // Recurse into children
        if (node->lhs) node->lhs = self(self, std::move(node->lhs));
        if (node->rhs) node->rhs = self(self, std::move(node->rhs));

        // Distribute: Mul(A, Add) → Add(Mul(A, lhs), Mul(A, rhs))
        if (node->op == E::Op::Mul) {
            if (node->rhs->op == E::Op::Add) {
                auto a1 = node->lhs->clone();
                auto a2 = node->lhs->clone();
                auto b1 = E::mul(std::move(a1), std::move(node->rhs->lhs));
                auto b2 = E::mul(std::move(a2), std::move(node->rhs->rhs));
                return self(self, E::add(std::move(b1), std::move(b2)));
            }
            if (node->rhs->op == E::Op::Sub) {
                auto a1 = node->lhs->clone();
                auto a2 = node->lhs->clone();
                auto b1 = E::mul(std::move(a1), std::move(node->rhs->lhs));
                auto b2 = E::mul(std::move(a2), std::move(node->rhs->rhs));
                return self(self, E::sub(std::move(b1), std::move(b2)));
            }
            if (node->lhs->op == E::Op::Add) {
                auto b1 = E::mul(std::move(node->lhs->lhs), node->rhs->clone());
                auto b2 = E::mul(std::move(node->lhs->rhs), std::move(node->rhs));
                return self(self, E::add(std::move(b1), std::move(b2)));
            }
            if (node->lhs->op == E::Op::Sub) {
                auto b1 = E::mul(std::move(node->lhs->lhs), node->rhs->clone());
                auto b2 = E::mul(std::move(node->lhs->rhs), std::move(node->rhs));
                return self(self, E::sub(std::move(b1), std::move(b2)));
            }
        }

        return node;
    };

    auto expanded = rec(rec, std::move(e));
    return simplify(std::move(expanded));
}

} // namespace algebra
