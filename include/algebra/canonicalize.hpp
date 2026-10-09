#pragma once
// ── Canonicalization ───────────────────────────────────────────────────────────
// canonicalize(e) rewrites an expression into a deterministic, idempotent,
// semantics-preserving canonical form. It is *structural standardization*,
// deliberately distinct from simplify/expand:
//
//   - Add / Mul: flatten nested chains (associativity) and sort operands by a
//     stable key (commutativity) → stable, unique operand order.
//   - Identity elimination (universal): drop 0 from a sum, 1 from a product.
//   - Double negation (universal): -(-x) -> x.
//   - Sign normalization (universal, domain-preserving):
//       0 - x   -> -x          (a - a -> 0 when a has no division)
//       (-1) * x -> -x          (a -1 factor is a sign, not a coefficient)
//     Sub stays a first-class operator; it is NOT rewritten as Add(a, -b).
//
// It does NOT:
//   - expand products over sums            (CA-08: (x+1)*(x+2) stays factored)
//   - combine like terms                   (CA-07: that belongs to simplify)
//   - reorder Apply arguments              (CA-10: no function symmetry assumed)
//   - apply conditional rules              (CA-11 x/x=1, CA-12 sqrt(x^2)=x)
//     because no domain assumptions are made — such sub-trees are left intact.
//   - apply exponent rules                 (x^0, 0^x, x*x -> x^2 stay in simplify)
//
// Ordering policy: variable-bearing operands first, then pure constants; ties
// and groups are broken by an injective structural S-expression key.

// Internal helpers (sort key, operand order, gather/build) live in
// <algebra/canonicalize_detail.hpp>.

#include <algebra/canonicalize_detail.hpp>
#include <algebra/expr.hpp>
#include <algebra/rewrite_common.hpp>

#include <memory>
#include <utility>
#include <vector>

namespace algebra {

// Rewrite an expression into its canonical form (see file header for contract).
[[nodiscard]] inline auto canonicalize(std::unique_ptr<Expr> node) -> std::unique_ptr<Expr> {
    using E = Expr;
    using NV = NumValue;

    switch (node->op) {
        case E::Op::Number:
        case E::Op::Variable:
            return node;

        case E::Op::Neg: {
            auto child = canonicalize(std::move(node->lhs));
            if (detail::simplify::is_double_neg(*child))
                return std::move(child->lhs);   // -(-x) -> x
            return E::neg(std::move(child));
        }

        case E::Op::Add:
        case E::Op::Mul: {
            const bool is_add = (node->op == E::Op::Add);

            std::vector<std::unique_ptr<E>> terms;
            detail::canonicalize::gather(std::move(node->lhs), is_add, terms);
            detail::canonicalize::gather(std::move(node->rhs), is_add, terms);

            // Identities are dropped; in products a factor of exactly -1 is a
            // sign, not a coefficient: (-1)*x → -x (CAN-11).
            bool negative = false;
            std::vector<std::unique_ptr<E>> kept;
            kept.reserve(terms.size());
            for (auto& t : terms) {
                if (detail::simplify::is_identity(is_add, *t)) continue;
                if (!is_add && t->op == E::Op::Neg && t->lhs
                    && t->lhs->op == E::Op::Number && t->lhs->num == NV{std::int64_t{1}}) {
                    negative = !negative;
                    continue;
                }
                kept.push_back(std::move(t));
            }

            if (kept.empty()) {
                auto id = E::number(detail::simplify::identity_value(is_add));
                return negative ? E::neg(std::move(id)) : std::move(id);
            }

            std::sort(kept.begin(), kept.end(),
                      [](const auto& a, const auto& b) {
                          return detail::canonicalize::operand_order(*a) < detail::canonicalize::operand_order(*b);
                      });

            auto result = kept.size() == 1
                ? std::move(kept.front())
                : detail::canonicalize::build_chain(kept, is_add);

            if (negative) {
                // Operands are already canonical, so fold a resulting -(-x).
                if (result->op == E::Op::Neg) {
                    auto inner = std::move(result->lhs);
                    return inner;
                }
                return E::neg(std::move(result));
            }
            return result;
        }

        case E::Op::Sub: {
            auto l = canonicalize(std::move(node->lhs));
            auto r = canonicalize(std::move(node->rhs));
            // a - a → 0 — universal where defined; restricted to division-free
            // a so no exclusion is erased ((1/x)-(1/x) stays intact, DOM-02).
            if (detail::canonicalize::sort_key(*l) == detail::canonicalize::sort_key(*r) && !detail::canonicalize::has_division(*l))
                return E::number(NV{std::int64_t{0}});
            // 0 - x → -x (same domain on both sides).
            if (l->op == E::Op::Number && l->num == NV{std::int64_t{0}}) {
                if (r->op == E::Op::Neg) return std::move(r->lhs);  // 0 - -x → x
                return E::neg(std::move(r));
            }
            return E::sub(std::move(l), std::move(r));
        }
        case E::Op::Div:
            return E::div(canonicalize(std::move(node->lhs)),
                          canonicalize(std::move(node->rhs)));
        case E::Op::Pow:
            return E::pow(canonicalize(std::move(node->lhs)),
                          canonicalize(std::move(node->rhs)));

        case E::Op::Apply: {
            std::vector<std::unique_ptr<E>> args;
            args.reserve(node->args.size());
            for (auto& a : node->args)
                args.push_back(canonicalize(std::move(a)));
            return E::apply(std::move(node->name), std::move(args));
        }
    }
    return node;
}

} // namespace algebra
