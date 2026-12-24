// Otimização numérica — com o ALCANCE declarado no resultado.
//
// FindMinimum acha um mínimo LOCAL e NMinimize "não garante" o global, segundo a própria página. Aqui
// isso não fica na documentação: OptimizationScope diz qual dos dois foi tentado, e n_minimize jamais
// devolve BoundKind::Rigorous — não existe prova de otimalidade por amostragem.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/roots.hpp"   // StartPoint
#include "symmath/numeric/value.hpp"

namespace symmath {

enum class OptimizationScope { Local, GlobalAttempt };

SYMMATH_API const char* optimization_scope_name(OptimizationScope scope);

struct OptimizationResult {
  Approximation value;
  std::vector<ComplexApproximation> point;
  OptimizationScope scope = OptimizationScope::Local;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported;
  // [B1] Motivo nomeado da ausência quando a recusa é específica (ex.: restrições
  // enviadas a um método que não as implementa). nullptr = ausência sem motivo
  // específico — distinto de "não convergido": a busca nem começou. Additive-only.
  const char* reason = nullptr;
  // [follow-up] avisos viram DADOS (§princípio 4): estimativa sem prova viaja rotulada.
  std::vector<NumericWarning> warnings;

  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

SYMMATH_API OptimizationResult find_minimum(const Expression& objective,
                                            const std::vector<StartPoint>& starts,
                                            const std::vector<Expression>& constraints = {},
                                            const NumericOptions& options = {});

SYMMATH_API OptimizationResult n_minimize(const Expression& objective,
                                          const std::vector<Expression>& variables,
                                          const std::vector<Expression>& constraints = {},
                                          const NumericOptions& options = {});

// Projeções finas: maximizar é minimizar o negativo. Existem separadas só por legibilidade.
SYMMATH_API OptimizationResult find_maximum(const Expression& objective,
                                            const std::vector<StartPoint>& starts,
                                            const std::vector<Expression>& constraints = {},
                                            const NumericOptions& options = {});

SYMMATH_API OptimizationResult n_maximize(const Expression& objective,
                                          const std::vector<Expression>& variables,
                                          const std::vector<Expression>& constraints = {},
                                          const NumericOptions& options = {});

}  // namespace symmath
