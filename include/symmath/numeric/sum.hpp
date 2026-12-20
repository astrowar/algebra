// Somas e produtos numéricos — com o método usado declarado no resultado.
//
// Euler–Maclaurin, Wynn epsilon e sinais alternados assumem propriedades dos termos; quando a suposição
// falha o resultado fica ERRADO sem sinalizar nada na Wolfram. Aqui `method_used` e `warnings` são o que
// permite ao chamador desconfiar do número, e `convergence_verified` diz se algo foi provado.
//
// Lacuna registrada: o núcleo ainda não tem nó de soma (não há Sum em NodeType nem FnKind::Sum). As
// funções abaixo aceitam Expressões genéricas justamente para não criar semântica nova por conveniência.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

enum class SumMethod { Auto, Direct, EulerMaclaurin, WynnEpsilon, AlternatingSigns };

SYMMATH_API const char* sum_method_name(SumMethod method);

struct NSumOptions : NumericOptions {
  SumMethod method = SumMethod::Auto;   // o efetivo vem em NSumResult::method_used
  long long explicit_terms = 15;
  bool verify_convergence = true;
};

struct NSumResult {
  Approximation value;
  SumMethod method_used = SumMethod::Auto;
  bool convergence_verified = false;
  NumericStatus status = NumericStatus::NotConverged;
  std::vector<NumericWarning> warnings;
  FailureKind failure = FailureKind::NotSupported;

  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

SYMMATH_API NSumResult n_sum(const Expression& term, const Expression& index, const Expression& first,
                            const Expression& last, const Expression& step = number(1),
                            const NSumOptions& options = {});

SYMMATH_API NSumResult n_product(const Expression& factor, const Expression& index,
                                const Expression& first, const Expression& last,
                                const Expression& step = number(1),
                                const NSumOptions& options = {});

}  // namespace symmath
