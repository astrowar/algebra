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

/**
 * @details Lê um expoente como Rational exato, dobrando a aritmética quando necessário.
 * @return Rational exato do expoente, ou std::nullopt quando não é um racional exato.
 */
std::optional<Rational> exact_rational_exponent(const Expression& exponent) {
  if (const auto direct = exponent.try_rational()) return direct;
  return full_simplify(exponent).try_rational();
}

/**
 * @details Reduz um sujeito de condição nonzero à sua forma canônica, descendo potências racionais e somas com zero.
 * @return Sujeito canônico (base da potência ou termo não nulo da soma), intacto quando nenhuma redução se aplica.
 */
Expression peel_nonzero_subject(const Expression& subject) {
  Expression current = subject;
  for (int depth = 0; depth < kPeelDepthLimit; ++depth) {
    if (current.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(current) == 2u) {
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
    if (current.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(current) == 2u) {
      const auto exponent = exact_rational_exponent(ast_arg_at(current, 1));
      if (!exponent || exponent->is_zero()) break;   // expoente 0/indecidível: para (DEC-09=A)
      current = ast_arg_at(current, 0);
      continue;
    }
    break;
  }
  return current;
}

/**
 * @details Publica uma condição nonzero inferida sobre o sujeito canônico indicado.
 * @return Condição nonzero sobre o sujeito reduzido.
 */
Assumption nonzero_canonical(const Expression& subject) {
  return nonzero(peel_nonzero_subject(subject));
}

/**
 * @details Constrói um item de condição Nonzero sem canonicalizar o sujeito.
 * @return Item Nonzero sobre o sujeito exatamente como recebido.
 */
Assumption nonzero_item(const Expression& subject) {
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = subject;
  return item;
}

}  // namespace detail
}  // namespace symmath
