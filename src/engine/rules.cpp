// ESQUELETO: conjuntos de regras vazios; transform nao aplica nada.
#include "symmath/core/failure.hpp"

#include "symmath/engine/rules.hpp"

namespace symmath {

RuleSet RuleSet::with_rule(Rule rule) const {
  std::vector<Rule> merged = rules_;
  merged.push_back(std::move(rule));
  return RuleSet(std::move(merged));
}

RuleSet algebraic_rules() { return RuleSet(); }
RuleSet polynomial_rules() { return RuleSet(); }
RuleSet rational_rules() { return RuleSet(); }
RuleSet trigonometric_rules() { return RuleSet(); }
RuleSet complex_rules() { return RuleSet(); }
RuleSet special_function_rules() { return RuleSet(); }

RuleSet union_of(const RuleSet& left, const RuleSet& right) {
  std::vector<Rule> merged = left.rules();
  merged.insert(merged.end(), right.rules().begin(), right.rules().end());
  return RuleSet(std::move(merged));
}

RuleSet operator|(const RuleSet& left, const RuleSet& right) { return union_of(left, right); }

RuleSet transformation_rules(std::initializer_list<RuleSet> sets) {
  RuleSet merged;
  for (const auto& set : sets) merged = union_of(merged, set);
  return merged;
}

const char* stop_reason_name(StopReason reason) {
  switch (reason) {
    case StopReason::FixedPoint: return "fixed-point";
    case StopReason::MaxIterations: return "max-iterations";
    case StopReason::NodeLimit: return "node-limit";
    case StopReason::RecursionLimit: return "recursion-limit";
    case StopReason::CycleDetected: return "cycle-detected";
    case StopReason::TimeBudget: return "time-budget";
    case StopReason::NoRules: return "no-rules";
  }
  return "?";
}

TransformResult transform(const Expression& expression, const RuleSet& rules) {
  TransformOptions options;
  return transform(expression, rules, options);
}

TransformResult transform(const Expression& expression, const RuleSet&,
                          const TransformOptions&) {
  // TODO(Transformation Engine): iterar as regras ate ponto fixo, com deteccao de
  // ciclos e limites de iteracoes/crescimento da AST. Cada regra deve ser aplicada
  // como funcao pura sobre uma copia imutavel da expressao, registrando seu id em
  // TransformResult::applied.
  TransformResult result;
  result.expression = expression;
  result.nodes = count_nodes(expression);
  result.stop_reason = StopReason::NoRules;
  // Honestidade de stub (item 3.3): o motor ainda nao existe, logo a operacao se
  // declara nao-suportada em vez de devolver a entrada em silencio.
  result.failure = FailureKind::NotSupported;
  return result;
}

}  // namespace symmath
