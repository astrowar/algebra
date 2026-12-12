// ESQUELETO: inspecao de polinomios (Collect, Coefficient*, MonomialList,
// Degree, PolynomialQuotient/Remainder/GCD). Tudo devolve a entrada ou vazio.
#include "symmath/algebra/polynomial.hpp"

namespace symmath {

Expression collect(const Expression& expression, const Expression&) { return expression; }

Expression collect(const Expression& expression, const std::vector<Expression>&) {
  return expression;
}

Expression coefficient(const Expression&, const Expression&) { return Expression(); }

Expression coefficient(const Expression&, const Expression&, long long) {
  return Expression();
}

std::vector<Expression> coefficient_list(const Expression&, const Expression&) {
  return {};
}

std::vector<CoefficientRule> coefficient_rules(const Expression&) { return {}; }

std::vector<Expression> monomial_list(const Expression&) { return {}; }

std::vector<Expression> terms_list(const Expression&) { return {}; }

Expression exponent(const Expression&, const Expression&) { return Expression(); }

DegreeResult degree(const Expression&, const Expression&) { return {}; }

Expression polynomial_quotient(const Expression&, const Expression&, const Expression&) {
  return Expression();
}

Expression polynomial_remainder(const Expression&, const Expression&, const Expression&) {
  return Expression();
}

Expression polynomial_gcd(const Expression&, const Expression&) { return Expression(); }

// TODO(Algebra Engine): representacao canonica polinomio -> coeficiente racional
// e derivar dessa camada unica todas as operacoes acima.

}  // namespace symmath
