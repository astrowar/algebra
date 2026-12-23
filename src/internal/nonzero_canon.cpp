// nonzero_canon.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include "internal/nonzero_canon.hpp"
#include "internal/ast_args.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace detail {

std::optional<Rational> exact_rational_exponent(const Expression& exponent) {
  if (const auto direct = exponent.try_rational()) return direct;
  return full_simplify(exponent).try_rational();
}

Expression peel_nonzero_subject(const Expression& subject) {
  Expression current = subject;
  for (int depth = 0; depth < kPeelDepthLimit; ++depth) {
    if (current.type() == NodeType::Add && ast_arg_count(current) == 2u) {
      if (const auto zero = ast_arg_at(current, 0).try_rational(); zero && zero->is_zero()) {
        current = ast_arg_at(current, 1);
        continue;
      }
      if (const auto zero = ast_arg_at(current, 1).try_rational(); zero && zero->is_zero()) {
        current = ast_arg_at(current, 0);
        continue;
      }
      break;
    }
    if (current.type() == NodeType::Pow && ast_arg_count(current) == 2u) {
      const auto exponent = exact_rational_exponent(ast_arg_at(current, 1));
      if (!exponent || exponent->is_zero()) break;   // expoente 0/indecidível: para (DEC-09=A)
      current = ast_arg_at(current, 0);
      continue;
    }
    break;
  }
  return current;
}

Assumption nonzero_canonical(const Expression& subject) {
  return nonzero(peel_nonzero_subject(subject));
}

Assumption nonzero_item(const Expression& subject) {
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = subject;
  return item;
}

}  // namespace detail
}  // namespace symmath
