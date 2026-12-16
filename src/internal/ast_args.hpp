// ast_args.hpp — private read-only access to AST operands without rebuilding a vector.
//
// PRIVATE INTERNAL HEADER (src/internal): not part of the public API. `Expression::args()` builds
// an independent owning vector of child handles on every call; arithmetic-heavy modules call it
// hundreds of times for a single arity test or one child. These helpers read the node's operand
// list directly and avoid that construction.
//
// Contract:
//   * a null Expression has zero arguments; arg_at yields a null Expression;
//   * out-of-range indices yield a null Expression (absence, never a guess); callers still check
//     arity first, exactly as they checked the size of the previous temporary vector;
//   * an operand returned by ast_arg_at shares ownership of its parent node through the returned
//     Expression handle, so it stays alive independently of the receiver;
//   * operand storage is never reinterpreted as another node type; ast_args only ever reads the
//     NodePtr operands already stored in Node::args.
//
// Mutable copies keep using Expression::args().
#pragma once

#include "internal/ast_args.hpp"
#include <cstddef>

#include "symmath/core/expression.hpp"

namespace symmath {

// Number of direct operands; 0 for a null Expression.
inline std::size_t ast_arg_count(const Expression& expression) {
  const NodePtr& node = expression.node();
  return node ? node->args.size() : 0;
}

// Direct operand at `index`; null when the receiver or the index is absent.
inline Expression ast_arg_at(const Expression& expression, std::size_t index) {
  const NodePtr& node = expression.node();
  if (!node || index >= node->args.size()) return Expression();
  return Expression(node->args[index]);
}

}  // namespace symmath