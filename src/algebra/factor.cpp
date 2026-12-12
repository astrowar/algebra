// ESQUELETO: Factor, FactorTerms, FactorList, FactorComplete, FactorTermsList.
#include "symmath/algebra/factor.hpp"

namespace symmath {

Expression factor(const Expression& expression) { return expression; }

Expression factor(const Expression& expression, const Assumptions&) { return expression; }

Expression factor_terms(const Expression& expression, const Expression&) {
  return expression;
}

std::vector<FactorEntry> factor_list(const Expression&) { return {}; }

Expression factor_complete(const Expression& expression) { return expression; }

Expression factor_complete(const Expression& expression, const Assumptions&) {
  return expression;
}

FactorTermsResult factor_terms_list(const Expression&) { return {}; }

// TODO(Algebra Engine): fatoracao sobre Q — teorema da raiz racional, leima de
// Gauss, fatores quadraticos irredutiveis, extensao algébrica por hipoteses.

}  // namespace symmath
