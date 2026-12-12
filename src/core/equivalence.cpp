// ESQUELETO: equivalencia reduzida a igualdade estrutural (prova trivial) e ordenação tipada.
#include "symmath/core/equivalence.hpp"

namespace symmath {

bool equivalent(const Expression& left, const Expression& right) {
  return expr_equal(left, right);
}

bool equivalent(const Expression& left, const Expression& right, const Assumptions&) {
  return expr_equal(left, right);
}

bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
  if (expr_equal(left, right)) return true;
  if (count_nodes(left) > query.max_nodes || count_nodes(right) > query.max_nodes) return false;
  // TODO(Algebra Engine): normalizar ambos os lados para a forma canonica e provar a
  // diferenca nula sob as hipoteses do EquivalenceQuery.
  return false;
}

OrderResult compare_values(const Expression& left, const Expression& right) {
  // Regra honesta do estágio atual: só literais racionais são ordenáveis. Expressões genéricas
  // exigem prova de positividade; complexos NÃO têm ordem total. Os dois casos devolvem
  // NotComparable em vez de um palpite — é a diferença entre "não sei" e "mentir".
  if (left.is_null() || right.is_null()) return OrderResult::NotComparable;
  if (is_complex_number(left) || is_complex_number(right)) return OrderResult::NotComparable;

  const bool left_is_rational = left.type() == NodeType::Rational;
  const bool right_is_rational = right.type() == NodeType::Rational;
  if (!left_is_rational || !right_is_rational) return OrderResult::NotComparable;

  const Rational lhs = left.rational_value();
  const Rational rhs = right.rational_value();
  if (lhs < rhs) return OrderResult::Less;
  if (rhs < lhs) return OrderResult::Greater;
  return OrderResult::Equal;
}

const char* order_result_name(OrderResult result) {
  switch (result) {
    case OrderResult::Less: return "less";
    case OrderResult::Equal: return "equal";
    case OrderResult::Greater: return "greater";
    case OrderResult::NotComparable: return "not-comparable";
  }
  return "?";
}

}  // namespace symmath