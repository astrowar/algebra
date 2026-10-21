#pragma once
// ── Canonicalization — internal machinery ─────────────────────────────────────
// Injective sort key, operand ordering, and chain gather/build used by
// canonicalize. Part of the split of the former single canonicalize.hpp.
#include <algebra/expr/expr.hpp>
#include <algebra/rewrite/rewrite_common.hpp>

#include <algorithm>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace algebra {

// Forward declaration: detail::gather (below) calls canonicalize.
[[nodiscard]] auto canonicalize(UExpr) -> UExpr;

namespace detail {
namespace canonicalize {
// Value -> string, with full round-trip precision for floating point.
[[nodiscard]] auto format_number(const NumValue& v) -> std::string;

// Injective structural key: two trees share a key iff they are structurally
// equal. Gives commutative operands a total, deterministic order.
[[nodiscard]] auto sort_key(const Expr& e) -> std::string;

// Does the sub-tree mention any variable?
[[nodiscard]] auto has_variable(const Expr& e) -> bool;

// Does the sub-tree contain a division? Div is the only singularity producer
// in this language; the a - a -> 0 rule is restricted to division-free a so
// it never erases an exclusion (e.g. (1/x) - (1/x) stays intact).
[[nodiscard]] auto has_division(const Expr& e) -> bool;

// (group, key): variable-bearing operands sort before pure constants.
[[nodiscard]] auto operand_order(const Expr& e) -> std::pair<int, std::string>;

// Destructively collect the operands of an associative chain, canonicalizing
// each atomic operand. Only nested Add (resp. Mul) are flattened; any other
// node (including the *other* commutative operator) is an atomic operand that
// is canonicalized as a whole and kept.
auto gather(UExpr node, bool is_add,
            std::vector<UExpr>& out) -> void;

// Rebuild a left-associative chain from a non-empty, ordered operand list.
[[nodiscard]] auto build_chain(std::vector<UExpr>& terms,
                               bool is_add) -> UExpr;

}  // namespace canonicalize
}  // namespace detail
} // namespace algebra
