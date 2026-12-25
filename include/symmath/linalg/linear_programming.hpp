// Programação linear — EXATA, por isso mora em linalg/ e não no eixo numérico.
//
// A Wolfram lista LinearProgramming entre as funções numéricas, mas com dados racionais um simplex em
// aritmética racional dá resposta exata. Convênções herdadas daqui:
//   * o sentido da restrição é enum (AtLeast/Equal/AtMost) em vez dos códigos 1/0/-1;
//   * o limite inferior padrão (variáveis >= 0) fica explícito no tipo, não implícito na função;
//   * status distingue Optimal / Infeasible / Unbounded em vez de devolver valor mudo.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/linalg/solve.hpp"   // LinalgOptions

namespace symmath {

enum class ConstraintSense { AtLeast, Equal, AtMost };

/**
 * @details Devolve o nome textual do sentido de uma restrição.
 * @return Literal ASCII do sentido, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* constraint_sense_name(ConstraintSense sense);

struct VariableBounds {
  long long variable_index = 0;   // 1-based, coerente com Index e Matrix::at
  Expression lower;               // Expression() nulo = sem limite inferior
  Expression upper;               // Expression() nulo = sem limite superior
};

struct LinearProgram {
  Vector cost;
  Matrix constraints;
  Vector rhs;
  std::vector<ConstraintSense> senses;
  std::vector<VariableBounds> bounds;
  bool assume_nonnegative = true;   // o padrão da Wolfram, agora declarado
};

enum class LpStatus { Optimal, Infeasible, Unbounded, Unknown };

/**
 * @details Devolve o nome textual de um status de programação linear.
 * @return Literal ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* lp_status_name(LpStatus status);

struct LpResult {
  Vector solution;
  Expression objective;
  LpStatus status = LpStatus::Unknown;
  FailureKind failure = FailureKind::NotSupported;
  /**
   * @details Indica se o resultado carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Resolve um programa linear exato por simplex racional.
 * @param program Custos, restrições, sentidos e limites das variáveis.
 * @return Solução, valor objetivo e status (Optimal/Infeasible/Unbounded), ou failure nomeada quando entrada inválida ou fora do domínio.
 * @note O custo é minimizado; entradas simbólicas só são aceitas no ramo paramétrico certificado.
 */
SYMMATH_API LpResult linear_programming(const LinearProgram& program,
                                        const LinalgOptions& options = {});

}  // namespace symmath
