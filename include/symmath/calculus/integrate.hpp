// Integracao — ESQUELETO (superficie da pagina de referencia de Integrate).
//
// A referencia detalha quatro coisas que o tutorial nao menciona e que precisam estar na
// assinatura, nao escondidas no algoritmo:
//
//   GenerateConditions   resultados podem vir condicionados (ConditionalExpression);
//   PrincipalValue       valor no sentido de Cauchy, valido apenas nesse sentido;
//   Analytic             exige Interpretation/analyticidade no dominio complexo;
//   regioes             limites aninhados, Integrate[f, {x,a,b}, {y,c,d}].
//
// A validade das condicoes viaja com o resultado por GuardedExpression no espirito ja usado
// em cancel_with_domain: uma forma simplificada nunca deve chegar sem suas restricoes.
#pragma once

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/engine/limits.hpp"   // ResourceLimits compartilhado

namespace symmath {

enum class IntegrationOutcomeStatus {
  Unresolved,          // nada calculado (estagio atual)
  Converged,           // resultado valido sem condicoes adicionais
  Conditional,         // resultado valido sob condicoes (GenerateConditions)
  PrincipalValueOnly,  // vale apenas como valor principal de Cauchy
  Divergent            // integral divergente declarada explicitamente
};

const char* integration_outcome_status_name(IntegrationOutcomeStatus status);  // diagnostico

struct IntegralOptions {
  bool generate_conditions = true;    // GenerateConditions (padrao do Wolfram: condicoes)
  bool principal_value = false;       // PrincipalValue
  bool analytic = false;              // Analytic
  ResourceLimits limits;              // mesmo orcamento de transform/rewrite
};

// Um limite de integracao: variavel com intervalos [from, to].
struct IntegrationBound {
  Expression variable;
  Expression from;
  Expression to;
};

struct IntegralResult {
  Expression expression;                       // forma encontrada; vazia se nao resolvida
  Assumptions conditions;                      // condicoes de validade (ConditionalExpression)
  bool has_free_constant = false;              // +C presente na indeterminada
  IntegrationOutcomeStatus status = IntegrationOutcomeStatus::Unresolved;

  bool resolved() const { return !expression.is_null(); }
  bool needs_conditions() const { return !conditions.empty(); }
};

// Integral indeterminada: Integrate[f, x]. Carrega constante livre quando ha primitiva.
IntegralResult integrate(const Expression& expression, const Expression& variable,
                         const IntegralOptions& options = {});

// Integral definida: Integrate[f, {x, a, b}].
IntegralResult integrate_definite(const Expression& expression, const Expression& variable,
                                  const Expression& from, const Expression& to,
                                  const IntegralOptions& options = {});

// Integracao sobre regioes: limites aninhados, como Integrate[f, {x,a,b}, {y,c,d}].
IntegralResult integrate_over(const Expression& expression,
                              const std::vector<IntegrationBound>& domain,
                              const IntegralOptions& options = {});

}  // namespace symmath
