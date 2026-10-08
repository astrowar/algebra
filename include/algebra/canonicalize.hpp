#pragma once
#include <algebra/expr.hpp>
#include <algebra/rewrite_common.hpp>
#include <algorithm>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace algebra {

// ── Canonicalization ───────────────────────────────────────────────────────────
// canonicalize(e) rewrites an expression into a deterministic, idempotent,
// semantics-preserving canonical form. It is *structural standardization*,
// deliberately distinct from simplify/expand:
//
//   - Add / Mul: flatten nested chains (associativity) and sort operands by a
//     stable key (commutativity) → stable, unique operand order.
//   - Identity elimination (universal): drop 0 from a sum, 1 from a product.
//   - Double negation (universal): -(-x) -> x.
//
// It does NOT:
//   - expand products over sums            (CA-08: (x+1)*(x+2) stays factored)
//   - combine like terms                   (CA-07: that belongs to simplify)
//   - reorder Apply arguments              (CA-10: no function symmetry assumed)
//   - apply conditional rules              (CA-11 x/x=1, CA-12 sqrt(x^2)=x)
//     because no domain assumptions are made — such sub-trees are left intact.
//
// Ordering policy: variable-bearing operands first, then pure constants; ties
// and groups are broken by an injective structural S-expression key.

// Forward declaration: detail::gather (below) calls canonicalize.
template <Numeric N>
[[nodiscard]] auto canonicalize(std::unique_ptr<Expr<N>>) -> std::unique_ptr<Expr<N>>;

namespace detail {

// Value -> string, with full round-trip precision for floating point.
template <Numeric N>
[[nodiscard]] auto format_number(N v) -> std::string {
    std::ostringstream os;
    if constexpr (std::is_floating_point_v<N>)
        os.precision(std::numeric_limits<N>::max_digits10);
    os << v;
    return os.str();
}

// Injective structural key: two trees share a key iff they are structurally
// equal. Gives commutative operands a total, deterministic order.
template <Numeric N>
[[nodiscard]] auto sort_key(const Expr<N>& e) -> std::string {
    using E = Expr<N>;
    switch (e.op) {
        case E::Op::Number:   return "n:" + format_number(e.value);
        case E::Op::Variable: return "v:" + e.name;
        case E::Op::Neg:      return "(neg " + sort_key(*e.lhs) + ")";
        case E::Op::Add:      return "(add " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Sub:      return "(sub " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Mul:      return "(mul " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Div:      return "(div " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Pow:      return "(pow " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Apply: {
            std::string s = "(call " + e.name;
            for (auto& a : e.args) s += " " + sort_key(*a);
            s += ")";
            return s;
        }
    }
    return {};
}

// Does the sub-tree mention any variable?
template <Numeric N>
[[nodiscard]] auto has_variable(const Expr<N>& e) -> bool {
    using E = Expr<N>;
    switch (e.op) {
        case E::Op::Variable: return true;
        case E::Op::Number:   return false;
        case E::Op::Neg:      return has_variable(*e.lhs);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Div:
        case E::Op::Pow:      return has_variable(*e.lhs) || has_variable(*e.rhs);
        case E::Op::Apply:
            for (auto& a : e.args)
                if (has_variable(*a)) return true;
            return false;
    }
    return false;
}

// (group, key): variable-bearing operands sort before pure constants.
template <Numeric N>
[[nodiscard]] auto operand_order(const Expr<N>& e) -> std::pair<int, std::string> {
    return {has_variable(e) ? 0 : 1, sort_key(e)};
}

// Destructively collect the operands of an associative chain, canonicalizing
// each atomic operand. Only nested Add (resp. Mul) are flattened; any other
// node (including the *other* commutative operator) is an atomic operand that
// is canonicalized as a whole and kept.
template <Numeric N>
auto gather(std::unique_ptr<Expr<N>> node, bool is_add,
            std::vector<std::unique_ptr<Expr<N>>>& out) -> void {
    using E = Expr<N>;
    const auto target = is_add ? E::Op::Add : E::Op::Mul;
    if (node->op == target) {
        gather(std::move(node->lhs), is_add, out);
        gather(std::move(node->rhs), is_add, out);
    } else {
        out.push_back(canonicalize(std::move(node)));
    }
}

// Rebuild a left-associative chain from a non-empty, ordered operand list.
template <Numeric N>
[[nodiscard]] auto build_chain(std::vector<std::unique_ptr<Expr<N>>>& terms,
                               bool is_add) -> std::unique_ptr<Expr<N>> {
    using E = Expr<N>;
    auto acc = std::move(terms.front());
    for (std::size_t i = 1; i < terms.size(); ++i) {
        auto next = std::move(terms[i]);
        if (is_add) acc = E::add(std::move(acc), std::move(next));
        else        acc = E::mul(std::move(acc), std::move(next));
    }
    return acc;
}

} // namespace detail

// Rewrite an expression into its canonical form (see file header for contract).
template <Numeric N>
[[nodiscard]] auto canonicalize(std::unique_ptr<Expr<N>> node) -> std::unique_ptr<Expr<N>> {
    using E = Expr<N>;

    switch (node->op) {
        case E::Op::Number:
        case E::Op::Variable:
            return node;

        case E::Op::Neg: {
            auto child = canonicalize(std::move(node->lhs));
            if (detail::is_double_neg(*child))
                return std::move(child->lhs);   // -(-x) -> x
            return E::neg(std::move(child));
        }

        case E::Op::Add:
        case E::Op::Mul: {
            const auto op     = node->op;
            const bool is_add = (op == E::Op::Add);

            std::vector<std::unique_ptr<E>> terms;
            detail::gather(std::move(node->lhs), is_add, terms);
            detail::gather(std::move(node->rhs), is_add, terms);

            std::vector<std::unique_ptr<E>> kept;
            kept.reserve(terms.size());
            for (auto& t : terms)
                if (!detail::is_identity(is_add, *t))
                    kept.push_back(std::move(t));

            if (kept.empty()) return E::number(detail::identity_value<N>(is_add));
            if (kept.size() == 1) return std::move(kept.front());

            std::sort(kept.begin(), kept.end(),
                      [](const auto& a, const auto& b) {
                          return detail::operand_order(*a) < detail::operand_order(*b);
                      });
            return detail::build_chain(kept, is_add);
        }

        case E::Op::Sub:
            return E::sub(canonicalize(std::move(node->lhs)),
                          canonicalize(std::move(node->rhs)));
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
