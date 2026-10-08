#pragma once
// ── Canonicalization — internal machinery ─────────────────────────────────────
// Injective sort key, operand ordering, and chain gather/build used by
// canonicalize. Part of the split of the former single canonicalize.hpp.
#include <algebra/expr.hpp>
#include <algebra/rewrite_common.hpp>

#include <algorithm>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace algebra {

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

// Does the sub-tree contain a division? Div is the only singularity producer
// in this language; the a - a -> 0 rule is restricted to division-free a so
// it never erases an exclusion (e.g. (1/x) - (1/x) stays intact).
template <Numeric N>
[[nodiscard]] auto has_division(const Expr<N>& e) -> bool {
    using E = Expr<N>;
    switch (e.op) {
        case E::Op::Div:  return true;
        case E::Op::Neg:  return has_division(*e.lhs);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Pow:  return has_division(*e.lhs) || has_division(*e.rhs);
        case E::Op::Apply:
            for (auto& a : e.args)
                if (has_division(*a)) return true;
            return false;
        case E::Op::Number:
        case E::Op::Variable:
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
} // namespace algebra
