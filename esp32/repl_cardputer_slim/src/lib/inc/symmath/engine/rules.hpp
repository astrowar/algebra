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

  SYMMATH_API static RuleResult not_applicable() { return RuleResult{}; }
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
  SYMMATH_API RuleSet() = default;
  SYMMATH_API explicit RuleSet(std::vector<Rule> rules) : rules_(std::move(rules)) {}

  SYMMATH_API RuleSet with_rule(Rule rule) const;  // novo conjunto, este intacto

  SYMMATH_API const std::vector<Rule>& rules() const { return rules_; }
  SYMMATH_API std::size_t size() const { return rules_.size(); }
  SYMMATH_API bool empty() const { return rules_.empty(); }

 private:
  std::vector<Rule> rules_;
};

/// Presets sonoros do motor por domínio (cada um devolve um RuleSet imutável pronto).
/// Os presets kMulZero/kReciprocalCancel/kPowZero consultam o canal de hipóteses:
/// sem ele, bases simbólicas NÃO comprovadamente não-nulas são recusadas (ausência
/// preferível a palpite); literais ≠0 dispensam declaração.
SYMMATH_API RuleSet algebraic_rules();
SYMMATH_API RuleSet polynomial_rules();
SYMMATH_API RuleSet rational_rules();
SYMMATH_API RuleSet trigonometric_rules();
SYMMATH_API RuleSet complex_rules();
SYMMATH_API RuleSet special_function_rules();

/// União imutável: conjunto novo, operandos intactos (pureza C1).
SYMMATH_API RuleSet union_of(const RuleSet& left, const RuleSet& right);
/// Forma operadores de `union_of` (`a | b`).
SYMMATH_API RuleSet operator|(const RuleSet& left, const RuleSet& right);
/// Concatena vários conjuntos em ordem determinística (mesma pureza).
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
  SYMMATH_API bool converged() const { return !is_failure(failure) && stop_reason == StopReason::FixedPoint; }
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

/// Transformação dirigida por regras com limites padrão (`TransformOptions{}`).
/// CANAL HONESTO: leia `failed()` antes de interpretar `stop_reason` — quando falha,
/// apenas failure+stop_reason significam; `.expression` ecoa a forma observada (D14).
/// Ex.: estabilizar sob ciclo detectado chega como StopReason::CycleDetected + FailureKind estruturado.
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules);
/// Variante com opções explícitas (iterações/nós/detecção de ciclo).
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options);
// [DEC-13] Overload ADITIVO: liga as hipóteses do chamador ao TransformContext::assumptions
// (campo já existente). Os presets sonoros kMulZero/kReciprocalCancel/kPowZero consultam esse
// canal: sem ele, bases simbólicas NÃO comprovadamente não-nulas são recusadas (ausência
// preferível a palpite); literais numéricos ≠0 dispensam declaração.
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options, const Assumptions& assumptions);

}  // namespace symmath
