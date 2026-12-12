// ESQUELETO: tabelas de definicoes imutaveis; reescrita ainda nao executa.
#include "symmath/engine/definitions.hpp"

#include "symmath/core/failure.hpp"

#include <algorithm>

namespace symmath {

const char* evaluation_strategy_name(EvaluationStrategy strategy) {
  switch (strategy) {
    case EvaluationStrategy::Sequential: return "sequential";
    case EvaluationStrategy::LeftmostOutermost: return "leftmost-outermost";
    case EvaluationStrategy::LeftmostInnermost: return "leftmost-innermost";
  }
  return "?";
}

RewriteRule rule_immediate(RuleId id, Pattern left, const Expression& replacement) {
  RewriteRule rule;
  rule.id = id;
  rule.left = std::move(left);
  // Valor pronto: o lado direito e compartilhado por todas as tentativas.
  rule.right = [replacement](const MatchResult&) { return replacement; };
  rule.delayed = false;
  return rule;
}

RewriteRule rule_delayed(RuleId id, Pattern left,
                         std::function<Expression(const MatchResult&)> builder) {
  RewriteRule rule;
  rule.id = id;
  rule.left = std::move(left);
  rule.right = std::move(builder);
  rule.delayed = true;
  return rule;
}

RewriteTable RewriteTable::with_rule(const Identifier& subject, RewriteRule rule) const {
  RewriteTable copy = *this;
  for (auto& entry : copy.entries_) {
    if (entry.subject == subject) {
      entry.rules.push_back(std::move(rule));
      return copy;
    }
  }
  Entry entry{subject, {std::move(rule)}};
  copy.entries_.push_back(std::move(entry));
  return copy;
}

std::vector<RewriteRule> RewriteTable::rules_for(const Identifier& subject) const {
  for (const auto& entry : entries_)
    if (entry.subject == subject) return entry.rules;  // copia: valor imutavel externamente
  return {};
}

RewriteTable definition_table(
    std::initializer_list<std::pair<const Identifier&, RewriteRule>> initial) {
  RewriteTable table;
  for (const auto& entry : initial) table = table.with_rule(entry.first, entry.second);
  return table;
}

RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table) {
  RewriteOptions options;
  return rewrite(expression, table, options);
}

RewriteOutcome rewrite(const Expression& expression, const RewriteTable&, const RewriteOptions&) {
  return rewrite(expression, RewriteTable(), RewriteOptions(), every_level());
}

RewriteOutcome rewrite(const Expression& expression, const RewriteTable&, const RewriteOptions&,
                       LevelSpec) {
  // TODO(Rule Engine):
  //   * despacho: usar head(e) para localizar definicoes na tabela (simbolo definido),
  //     mantendo separadas das transformacoes anonimas do RuleSet;
  //   * tentativa em ordem de insercao, respeitando stop_on_first_match;
  //   * percorrida conforme EvaluationStrategy + LevelSpec (LevelSpec decide ONDE);
  //   * reportar FailureKind::ResourceLimit ao estourar max_iterations/max_nodes e
  //     StopReason::CycleDetected quando uma forma ja visitada reaparecer.
  RewriteOutcome outcome;
  outcome.expression = expression;
  outcome.iterations = 0;
  // "estabilizou" implicaria sucesso: em stub o correto é false, pois nada foi provado.
  outcome.stabilized = false;
  outcome.failure = FailureKind::NotSupported;   // honesto: a reescrita nao existe ainda
  return outcome;
}

}  // namespace symmath
