// Fatoracao — ESQUELETO. Cobre a superficie de Factor, FactorTerms, FactorList,
// FactorComplete e FactorTermsList do tutorial Algebraic Manipulation.
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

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

// [SHC-195] Report sibling of factor() following the DES12-F additive pattern: names scan
// interruptions instead of silently returning the input. FailureKind::ResourceLimit with a named
// reason when the rational-root scan was interrupted (budget exhaustion:
// "scan_interrupted_by_budget" or "divisor_enumeration_over_budget"; coefficient outside the
// long long range: "coefficient_outside_long_long"; root-candidate cap exceeded:
// "root_candidate_cap_exceeded"; degree ceiling exceeded: "degree_ceiling_exceeded");
// FailureKind::InvalidArgument ("outside_polynomial_domain") when the input is not
// polynomializable. Otherwise failure == None: an honest identity (fully scanned but
// irreducible over Q) is class-L, not a failure. On refusal `expression` echoes the received
// input per the D14 precedence rule; it must never be interpreted as a mathematical result.
SYMMATH_API FrontierReport factor_report(const Expression& expression);
SYMMATH_API FrontierReport factor_report(const Expression& expression,
                                         const Assumptions& assumptions);

}  // namespace symmath
