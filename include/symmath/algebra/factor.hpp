// Fatoracao — ESQUELETO. Cobre a superficie de Factor, FactorTerms, FactorList,
// FactorComplete e FactorTermsList do tutorial Algebraic Manipulation.
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API Expression factor(const Expression& expression);
SYMMATH_API Expression factor(const Expression& expression, const Assumptions& assumptions);

// Extrai fatores que nao dependem da variavel indicada.
SYMMATH_API Expression factor_terms(const Expression& expression, const Expression& variable);

// Um fator com sua multiplicidade: (x - 2)^1, (x + 3)^2, ...
struct FactorEntry {
  Expression base;
  long long exponent = 1;
};

// Lista de fatores contentores e primitivos, como FactorList.
SYMMATH_API std::vector<FactorEntry> factor_list(const Expression& expression);

// Fatoracao completa sobre a extensao algébrica permitida pelas hipoteses.
SYMMATH_API Expression factor_complete(const Expression& expression);
SYMMATH_API Expression factor_complete(const Expression& expression, const Assumptions& assumptions);

// Conteudo (fator numerico/nao dependente) mais a parte primitiva restante.
// Sao duas expressoes com papeis distintos, logo nao se usa FactorEntry aqui.
struct FactorTermsResult {
  Expression content;
  Expression primitive_part;
};

SYMMATH_API FactorTermsResult factor_terms_list(const Expression& expression);

}  // namespace symmath
