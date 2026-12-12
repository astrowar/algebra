// Motor de transformacao por regras — ESQUELETO (API puramente funcional, sem
// strings na semantica).
//
// PUREZA: uma Rule e uma funcao pura (expressao, contexto) -> nova expressao; ela
// devolve a propria entrada quando nao se aplica, sem parametros de saida. RuleSet
// e imutavel (`with_rule`, `operator|` devolvem conjuntos novos). O rastreamento
// usa ids inteiros, nunca texto.
#pragma once

#include <functional>
#include <initializer_list>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

// Identidade opaca de uma regra, fornecida pelo chamador (sem contador global).
using RuleId = unsigned;

struct TransformContext {
  Assumptions assumptions;  // hipoteses vigentes na rodada atual
  long long iteration = 0;
  std::size_t nodes = 0;    // tamanho da AST no momento da aplicacao
};

// Devolve se a regra se aplicou E qual forma resulta. Distincao importante:
// "nao aplicada" nao eh o mesmo que "aplicada com resultado identico" — o motor
// precisa saber isso para auditoria, deteccao de ciclos e ponto fixo.
struct RuleResult {
  bool applied = false;
  Expression expression;

  static RuleResult not_applicable() { return RuleResult{}; }
  static RuleResult produced(Expression value) {
    RuleResult result;
    result.applied = true;
    result.expression = std::move(value);
    return result;
  }
};

using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;

struct Rule {
  RuleId id = 0;
  RuleFunction apply;
};

class RuleSet {
 public:
  RuleSet() = default;
  explicit RuleSet(std::vector<Rule> rules) : rules_(std::move(rules)) {}

  RuleSet with_rule(Rule rule) const;  // novo conjunto, este intacto

  const std::vector<Rule>& rules() const { return rules_; }
  std::size_t size() const { return rules_.size(); }
  bool empty() const { return rules_.empty(); }

 private:
  std::vector<Rule> rules_;
};

RuleSet algebraic_rules();
RuleSet polynomial_rules();
RuleSet rational_rules();
RuleSet trigonometric_rules();
RuleSet complex_rules();
RuleSet special_function_rules();

RuleSet union_of(const RuleSet& left, const RuleSet& right);
RuleSet operator|(const RuleSet& left, const RuleSet& right);
RuleSet transformation_rules(std::initializer_list<RuleSet> sets);

struct TransformOptions {
  long long max_iterations = 32;
  std::size_t max_nodes = 1024;
  bool cycle_detection = true;
};

enum class StopReason {
  FixedPoint,
  MaxIterations,
  NodeLimit,
  RecursionLimit,
  CycleDetected,
  TimeBudget,
  NoRules
};

const char* stop_reason_name(StopReason reason);  // diagnostico

struct TransformResult {
  Expression expression;         // forma final observada
  long long iterations = 0;
  std::size_t nodes = 0;
  // REGRA DE PRECEDÊNCIA (D14): quando `failure != None`, apenas ele é significativo —
  // `stop_reason` descreve por que o MOTOR parou, e um motor inexistente não "parou por
  // falta de regras". Consumidores devem ler `failed()` antes de interpretar o motivo.
  StopReason stop_reason = StopReason::NoRules;
  FailureKind failure = FailureKind::None;   // item 3.3: motivo estruturado
  std::vector<RuleId> applied;   // sequencia de regras aplicadas (auditoria)
  bool converged() const { return !is_failure(failure) && stop_reason == StopReason::FixedPoint; }
  bool failed() const { return is_failure(failure); }
};

TransformResult transform(const Expression& expression, const RuleSet& rules);
TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options);

}  // namespace symmath
