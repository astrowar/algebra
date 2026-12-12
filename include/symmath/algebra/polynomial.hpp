// Polinomios — ESQUELETO. Superficie de Collect, Coefficient, CoefficientList,
// CoefficientRules, MonomialList, Exponent, Degree, PolynomialQuotient,
// PolynomialRemainder e PolynomialGCD.
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

// Agrupa termos pela(s) variavel(is) indicada(s).
SYMMATH_API Expression collect(const Expression& expression, const Expression& variable);
SYMMATH_API Expression collect(const Expression& expression,
                   const std::vector<Expression>& variables);

SYMMATH_API Expression coefficient(const Expression& expression, const Expression& variable);
SYMMATH_API Expression coefficient(const Expression& expression, const Expression& variable, long long n);

SYMMATH_API std::vector<Expression> coefficient_list(const Expression& expression,
                                         const Expression& variable);

// Regra (expoentes, coeficiente), como CoefficientRules.
struct CoefficientRule {
  std::vector<long long> exponents;
  Expression coefficient;
};
SYMMATH_API std::vector<CoefficientRule> coefficient_rules(const Expression& expression);

SYMMATH_API std::vector<Expression> monomial_list(const Expression& expression);
SYMMATH_API std::vector<Expression> terms_list(const Expression& expression);

// Resultado de degree: um inteiro nao carrega bem tres significados distintos
// (nao polinomial, polinomio zero, grau n).
struct DegreeResult {
  bool is_polynomial = false;
  bool is_zero = false;
  long long degree = -1;   // valido apenas quando is_polynomial && !is_zero
};

SYMMATH_API Expression exponent(const Expression& expression, const Expression& variable);
SYMMATH_API DegreeResult degree(const Expression& expression, const Expression& variable);

SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);
SYMMATH_API Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable);
SYMMATH_API Expression polynomial_gcd(const Expression& a, const Expression& b);

}  // namespace symmath
