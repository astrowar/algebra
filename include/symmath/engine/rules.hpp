// Motor de transformacao por regras REAL desde a Fase 2 (API puramente funcional,
// sem strings na semantica): iterativo, com limites de recursos e auditoria de regras.
//
// PUREZA: uma Rule e uma funcao pura (expressao, contexto) -> nova expressao; ela
// devolve a propria entrada quando nao se aplica, sem parametros de saida. RuleSet
// e imutavel (`with_rule`, `operator|` devolvem conjuntos novos). O rastreamento
// usa ids inteiros, nunca texto.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <initializer_list>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/engine/limits.hpp"  // [MEM-BUDGET] kDefaultMemoryBudgetBytes do campo por-operação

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

  /**
   * @details Cria um resultado indicando que a regra não se aplicou.
   * @return RuleResult com applied falso.
   */
  SYMMATH_API static RuleResult not_applicable() { return RuleResult{}; }
  /**
   * @details Cria um resultado indicando que a regra produziu uma forma.
   * @param value Forma produzida.
   * @return RuleResult com applied verdadeiro e a forma produzida.
   */
  SYMMATH_API static RuleResult produced(Expression value) {
    RuleResult result;
    result.applied = true;
    result.expression = std::move(value);
    return result;
  }
};

SYMMATH_API using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;

struct Rule {
  RuleId id = 0;
  RuleFunction apply;
};

class RuleSet {
 public:
  /**
   * @details Cria um conjunto de regras vazio.
   * @return RuleSet sem regras.
   */
  SYMMATH_API RuleSet() = default;
  /**
   * @details Cria um conjunto de regras a partir de uma lista de regras.
   * @param rules Regras iniciais, em ordem.
   * @return RuleSet com as regras fornecidas.
   */
  SYMMATH_API explicit RuleSet(std::vector<Rule> rules) : rules_(std::move(rules)) {}

  /**
   * @details Devolve um conjunto novo com uma regra acrescentada.
   * @param rule Regra acrescentada.
   * @return Cópia do conjunto com a nova regra; o conjunto original permanece intacto.
   */
  SYMMATH_API RuleSet with_rule(Rule rule) const;  // novo conjunto, este intacto

  /**
   * @details Lista as regras do conjunto em ordem.
   * @return Referência constante às regras do conjunto.
   */
  SYMMATH_API const std::vector<Rule>& rules() const { return rules_; }
  /**
   * @details Conta as regras do conjunto.
   * @return Número de regras no conjunto.
   */
  SYMMATH_API std::size_t size() const { return rules_.size(); }
  /**
   * @details Indica se o conjunto de regras está vazio.
   * @return true quando não há regras.
   */
  SYMMATH_API bool empty() const { return rules_.empty(); }

 private:
  std::vector<Rule> rules_;
};

/**
 * @details Cria o conjunto padrão de regras algébricas de identidade.
 * @return RuleSet com adição de zero, multiplicação por zero e multiplicação por um.
 * @note As regras de zero consultam hipóteses quando a base simbólica não é comprovadamente não-nula.
 */
SYMMATH_API RuleSet algebraic_rules();
/**
 * @details Cria o conjunto padrão de regras polinomiais.
 * @return RuleSet com potência de expoente 1 e potência de expoente 0.
 */
SYMMATH_API RuleSet polynomial_rules();
/**
 * @details Cria o conjunto padrão de regras racionais.
 * @return RuleSet com cancelamento recíproco.
 */
SYMMATH_API RuleSet rational_rules();
/**
 * @details Cria o conjunto padrão de regras trigonométricas.
 * @return RuleSet com valores trigonométricos de zero para seno, cosseno e tangente.
 */
SYMMATH_API RuleSet trigonometric_rules();
/**
 * @details Cria o conjunto padrão de regras de números complexos.
 * @return RuleSet com redução de complexo de parte imaginária zero ao número real.
 */
SYMMATH_API RuleSet complex_rules();
/**
 * @details Cria o conjunto padrão de regras de funções especiais.
 * @return RuleSet com valores especiais de zero para exp, log e abs.
 */
SYMMATH_API RuleSet special_function_rules();

/**
 * @details Une dois conjuntos de regras sem duplicar identidades.
 * @param left Primeiro conjunto, preservado em ordem.
 * @param right Segundo conjunto, acrescentado sem duplicar ids.
 * @return Conjunto novo com a união deduplicada por RuleId; os operandos permanecem intactos.
 * @note A deduplicação usa somente o id, pois closures não são comparáveis.
 */
SYMMATH_API RuleSet union_of(const RuleSet& left, const RuleSet& right);
/**
 * @details Une dois conjuntos de regras usando o operador de barra.
 * @param left Primeiro conjunto.
 * @param right Segundo conjunto.
 * @return Mesma união deduplicada por RuleId de union_of.
 */
SYMMATH_API RuleSet operator|(const RuleSet& left, const RuleSet& right);
/**
 * @details Concatena vários conjuntos de regras em ordem determinística.
 * @param sets Conjuntos concatenados em ordem.
 * @return Conjunto novo com os conjuntos unidos na ordem dada.
 */
SYMMATH_API RuleSet transformation_rules(std::initializer_list<RuleSet> sets);

struct TransformOptions {
  long long max_iterations = 32;
  std::size_t max_nodes = 1024;
  bool cycle_detection = true;
  // [MEM-BUDGET/R4(3)(5)] Configuração POR OPERAÇÃO: orçamento de memória desta transformação em
  // bytes, cobrado como estimate_footprint × kFootprintSafetyFactor ANTES de cada alocada.
  // 0 = ilimitado (desligamento explícito documentado); o default acompanha o valor global ligado.
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;
};

/// Por que o motor PAROU (diagnóstico do fluxo, nunca semântica):
/// FixedPoint é sucesso; os demais descrevem tetos/ciclo/motor inexistente.
enum class StopReason {
  FixedPoint,
  MaxIterations,
  NodeLimit,
  RecursionLimit,
  CycleDetected,
  TimeBudget,
  NoRules,
  MemoryBudget   // [MEM-BUDGET] append-only: ordinais históricos preservados; nome canônico
                 // alignado com limit_exceeded_name(LimitExceeded::MemoryBudget) = "memory-budget"
};

/**
 * @details Devolve o nome textual de um motivo de parada do motor de regras.
 * @param reason Motivo cuja representação textual é pedida.
 * @return Nome ASCII do motivo ou ? para valor desconhecido.
 */
SYMMATH_API const char* stop_reason_name(StopReason reason);  // diagnostico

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
  /**
   * @details Indica se o motor parou em ponto fixo sem falha.
   * @return true quando não há falha e stop_reason é FixedPoint.
   */
  SYMMATH_API bool converged() const { return !is_failure(failure) && stop_reason == StopReason::FixedPoint; }
  /**
   * @details Indica se o resultado de transformação registrou uma falha tipada.
   * @return true quando failure não é None.
   */
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

/**
 * @details Transforma uma expressão com regras e opções padrão.
 * @param expression Expressão transformada.
 * @param rules Conjunto de regras aplicado.
 * @return TransformResult com a forma final, iterações, nós, motivo de parada, falha e regras aplicadas.
 * @note Leia failed() antes de interpretar stop_reason; quando há falha, apenas failure e stop_reason são significativos.
 */
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules);
/**
 * @details Transforma uma expressão com regras e opções explícitas.
 * @param expression Expressão transformada.
 * @param rules Conjunto de regras aplicado.
 * @param options Iterações, nós, detecção de ciclo e orçamento de memória.
 * @return TransformResult com a forma final, iterações, nós, motivo de parada, falha e regras aplicadas.
 */
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options);
/**
 * @details Transforma uma expressão com regras, opções e hipóteses do chamador.
 * @param expression Expressão transformada.
 * @param rules Conjunto de regras aplicado.
 * @param options Iterações, nós, detecção de ciclo e orçamento de memória.
 * @param assumptions Hipóteses vigentes na rodada.
 * @return TransformResult com a forma final, iterações, nós, motivo de parada, falha e regras aplicadas.
 * @note As hipóteses chegam ao contexto das regras, permitindo provas de não nulidade de bases simbólicas.
 */
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options, const Assumptions& assumptions);

}  // namespace symmath
