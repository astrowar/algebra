// Somas e produtos numéricos — com o método usado declarado no resultado.
//
// Euler–Maclaurin, Wynn epsilon e sinais alternados assumem propriedades dos termos; quando a suposição
// falha o resultado fica ERRADO sem sinalizar nada na Wolfram. Aqui `method_used` e `warnings` são o que
// permite ao chamador desconfiar do número, e `convergence_verified` diz se algo foi provado.
//
// Núcleo tem nó de soma: Calculus::Sum (make_sum). As
// funções abaixo aceitam Expressões genéricas justamente para não criar semântica nova por conveniência.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

enum class SumMethod { Auto, Direct, EulerMaclaurin, WynnEpsilon, AlternatingSigns };

/**
 * @details Devolve o nome diagnóstico do método de soma.
 * @return Nome ASCII do método, ou "?" para valor desconhecido.
 */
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
  // [C-G04] Motivo nomeado da recusa do método explícito (ex.: "em_derivative_unavailable",
  // "em_bound_uncertified"). nullptr = ausência sem motivo específico. Additive-only.
  const char* reason = nullptr;

  /**
   * @details Verifica se a soma convergiu sem falha tipada.
   * @return true quando status é Converged e failure é None.
   */
  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

/**
 * @details Calcula numericamente a soma do termo sobre o índice dado.
 * @param first primeiro termo do índice.
 * @param last último termo do índice.
 * @param step passo do índice, com padrão 1.
 * @return NSumResult com valor, método usado, verificação de convergência e status.
 */
SYMMATH_API NSumResult n_sum(const Expression& term, const Expression& index, const Expression& first,
                            const Expression& last, const Expression& step = number(1),
                            const NSumOptions& options = {});

/**
 * @details Calcula numericamente o produto do fator sobre o índice dado.
 * @param first primeiro termo do índice.
 * @param last último termo do índice.
 * @param step passo do índice, com padrão 1.
 * @return NSumResult com valor, método usado, verificação de convergência e status.
 */
SYMMATH_API NSumResult n_product(const Expression& factor, const Expression& index,
                                const Expression& first, const Expression& last,
                                const Expression& step = number(1),
                                const NSumOptions& options = {});

}  // namespace symmath
