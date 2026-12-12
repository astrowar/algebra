// Polinomios — ESQUELETO. Superficie de Collect, Coefficient, CoefficientList,
// CoefficientRules, MonomialList, Exponent, Degree, PolynomialQuotient,
// PolynomialRemainder e PolynomialGCD.
#pragma once

#include <string>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

// Agrupa termos pela(s) variavel(is) indicada(s).
Expression collect(const Expression& expression, const Expression& variable);
Expression collect(const Expression& expression,
                   const std::vector<Expression>& variables);

Expression coefficient(const Expression& expression, const Expression& variable);
Expression coefficient(const Expression& expression, const Expression& variable, long long n);

std::vector<Expression> coefficient_list(const Expression& expression,
                                         const Expression& variable);

// Regra (expoentes, coeficiente), como CoefficientRules.
struct CoefficientRule {
  std::vector<long long> exponents;
  Expression coefficient;
};
std::vector<CoefficientRule> coefficient_rules(const Expression& expression);

std::vector<Expression> monomial_list(const Expression& expression);
std::vector<Expression> terms_list(const Expression& expression);

// Resultado de degree: um inteiro nao carrega bem tres significados distintos
// (nao polinomial, polinomio zero, grau n).
struct DegreeResult {
  bool is_polynomial = false;
  bool is_zero = false;
  long long degree = -1;   // valido apenas quando is_polynomial && !is_zero
};

Expression exponent(const Expression& expression, const Expression& variable);
DegreeResult degree(const Expression& expression, const Expression& variable);

Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);
Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable);
Expression polynomial_gcd(const Expression& a, const Expression& b);

}  // namespace symmath
