// Integracao — ESQUELETO (superficie da pagina de referencia de Integrate).
//
// Fonte: https://reference.wolfram.com/language/ref/Integrate.html (conteudo real, nao
// inferido). O que a pagina efetivamente documenta:
//
//   Assumptions        -> condicoes sobre parametros para garantir convergencia
//   GenerateConditions -> default Automatic; True gera condicoes, False acelera
//   PrincipalValue     -> default False; valor principal de Cauchy
//   GeneratedParameters-> C | None | f  (constante da integral indeterminada)
//   regioes            -> limites aninhados, ex.: {x, 0, a}, {y, 0, b}
//
// Duas particularidades que viram contrato explicito:
//   * GenerateConditions e tri-estado (Automatic/True/False), logo nao cabe em bool;
//   * a propria documentacao avisa que "the condition that the integral is divergent was
//     lost" quando as condicoes nao sao geradas — por isso existe o status
//     ConditionalUnchecked, que distingue "convergente verificado" de "assumido".
#pragma once

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/engine/limits.hpp"   // ResourceLimits compartilhado

namespace symmath {

enum class ConditionPolicy { Automatic, Always, Never };   // GenerateConditions
const char* condition_policy_name(ConditionPolicy policy);  // diagnostico

enum class ConstantPolicy { NamedConstant, IndexedConstants, None };  // GeneratedParameters
const char* constant_policy_name(ConstantPolicy policy);    // diagnostico

enum class IntegrationOutcomeStatus {
  Unresolved,             // nada calculado (estagio atual)
  Converged,              // resultado valido, convergencia verificada
  Conditional,            // resultado valido sob condicoes geradas
  ConditionalUnchecked,   // sem verificacao de convergencia (hazard documentado na pagina)
  PrincipalValueOnly,     // vale apenas como valor principal de Cauchy
  Divergent               // divergencia declarada explicitamente
};

const char* integration_outcome_status_name(IntegrationOutcomeStatus status);  // diagnostico

struct IntegralOptions {
  ConditionPolicy conditions = ConditionPolicy::Automatic;   // GenerateConditions
  ConstantPolicy constants = ConstantPolicy::NamedConstant;  // GeneratedParameters -> C
  bool principal_value = false;                             // PrincipalValue
  Assumptions assumptions;                                  // Assumptions
  ResourceLimits limits;                                   // orcamento compartilhado
};

// Um limite de integracao: variavel com intervalo [from, to].
struct IntegrationBound {
  Expression variable;
  Expression from;
  Expression to;
};

struct IntegralResult {
  Expression expression;                       // forma encontrada; vazia se nao resolvida
  Assumptions conditions;                      // condicoes de validade (ConditionalExpression)
  bool has_free_constant = false;              // constante presente conforme ConstantPolicy
  IntegrationOutcomeStatus status = IntegrationOutcomeStatus::Unresolved;

  bool resolved() const { return !expression.is_null(); }
  bool needs_conditions() const { return !conditions.empty(); }
  // true quando o resultado pode ter perdido uma condicao de convergencia.
  bool unverified() const { return status == IntegrationOutcomeStatus::ConditionalUnchecked; }
};

// Integral indeterminada: Integrate[f, x].
IntegralResult integrate(const Expression& expression, const Expression& variable,
                         const IntegralOptions& options = {});

// Integral definida: Integrate[f, {x, a, b}].
IntegralResult integrate_definite(const Expression& expression, const Expression& variable,
                                  const Expression& from, const Expression& to,
                                  const IntegralOptions& options = {});

// Regioes com limites aninhados: Integrate[f, {x,a,b}, {y,c,d}].
IntegralResult integrate_over(const Expression& expression,
                              const std::vector<IntegrationBound>& domain,
                              const IntegralOptions& options = {});

}  // namespace symmath
