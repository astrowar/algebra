// ESQUELETO: classificacao de nos por tipo — funcoes puras, sem estado nem texto.
#include "symmath/core/symbol.hpp"

namespace symmath {

bool is_symbol(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Symbol;
}

bool is_constant(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Constant;
}

bool is_rational(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Rational;
}

bool is_operator(const Expression& expression) {
  if (expression.is_null()) return false;
  switch (expression.type()) {
    case NodeType::Add:
    case NodeType::Mul:
    case NodeType::Pow:
      return true;
    default:
      return false;
  }
}

Identifier symbol_of(const Expression& expression) {
  return is_symbol(expression) ? expression.symbol_identity() : Identifier();
}

}  // namespace symmath
