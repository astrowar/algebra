// Tabelas de definicoes imutaveis + motor de reescrita REAL dirigido por definicoes.
#include "symmath/engine/definitions.hpp"

#include "internal/walk.hpp"
#include "symmath/core/complexity.hpp"  // [MEM-BUDGET] estimate_footprint da cobrança por operação
#include "symmath/core/failure.hpp"

#include <algorithm>
#include <optional>

namespace symmath {

namespace {

struct RewriteState {
  std::vector<RuleId> applied;
  std::vector<Expression> seen;  // formas ja visitadas entre passadas (politica anti-ciclo)
};

// Despacho por DEFINICAO (item 3.7): um no so consulta a tabela quando carrega identidade
// de usuario — simbolo proprio ou funcao indefinida (Fn com fn_identity). Nos estruturais
// (Add/Mul/Pow...) nao tem subject e ficam fora das definicoes; transformacoes anonimas
// vivem no RuleSet, nunca aqui.
// [COR-01/F2b] O retorno descarta o NodeType do no: Symbol/Constant/custom-Fn compartilham
// um UNICO namespace por texto+ORIGEN do Identifier (design estilo Wolfram, documentado no
// bloco de RewriteTable em definitions.hpp; pins: engine_rewriting_test cor01-*).
// A sensibilidade a ORIGEN (User != Generated, sonda P4) mora em Identifier::operator==.
std::optional<Identifier> subject_of(const Expression& node) {
  switch (node.type()) {
    case NodeType::Symbol:
    case NodeType::Constant:
      return node.symbol_identity();
    case NodeType::Fn:
      if (!node.node()->fn_payload.identity.empty()) return node.node()->fn_payload.identity;
      return std::nullopt;
    default:
      return std::nullopt;
  }
}

// Aplica as regras do subject em ordem de insercao; sem stop_on_first_match as regras
// subsequitiveis podem reescrever o resultado (encadeamento dentro do mesmo no).
std::optional<Expression> apply_definitions(const Expression& node, const RewriteTable& table,
                                            const RewriteOptions& options, RewriteState& state) {
  const std::optional<Identifier> subject = subject_of(node);
  if (!subject) return std::nullopt;
  Expression current = node;
  bool changed = false;
  for (const RewriteRule& rule : table.rules_for(*subject)) {
    const MatchResult match = match_with_bindings(current, rule.left);
    if (!match.matched()) continue;
    current = rule.right(match);
    state.applied.push_back(rule.id);
    changed = true;
    if (options.stop_on_first_match) break;
  }
  return changed ? std::optional<Expression>(current) : std::nullopt;
}

Expression run_pass(const Expression& root, const RewriteTable& table,
                    const RewriteOptions& options, const LevelSpec& levels, RewriteState& state) {
  if (options.strategy == EvaluationStrategy::LeftmostInnermost) {
    return rewrite_postorder(root, levels, [&](const Expression& node) {
      return apply_definitions(node, table, options, state);
    });
  }
  // Sequential e LeftmostOutermost coincidem nesta AST: o walker compartilhado eh pre-order
  // (no mais externo primeiro), que eh exatamente a ordem outermost-leftmost.
  return rewrite_levels(root, levels, [&](const Expression& node, long long) {
    return apply_definitions(node, table, options, state);
  });
}

bool form_seen(const std::vector<Expression>& seen, const Expression& form) {
  return std::any_of(seen.begin(), seen.end(),
                     [&](const Expression& known) { return known == form; });
}

// Toda saida carrega a auditoria: applied eh parte do CONTRATO do outcome (D14), nao um detalhe
// do caminho feliz — estabilizacao/ciclo/teto tambem devem reportar o que foi aplicado.
RewriteOutcome commit(RewriteOutcome out, const RewriteState& state, bool stabilized,
                      FailureKind failure) {
  out.applied = state.applied;
  out.stabilized = stabilized;
  out.failure = failure;
  return out;
}

RewriteOutcome run_rewrites(const Expression& expression, const RewriteTable& table,
                            const RewriteOptions& options, const LevelSpec& levels) {
  // [MEM-BUDGET/R4(1)(3)] Cobrança PRÉ-alocação POR OPERAÇÃO: mesma receita do motor de
  // transformacao — footprint × fator de segurança; teto de nós mantém precedência.
  auto over_memory = [&options](const Expression& form) {
    return options.memory_budget_bytes != 0 &&
           estimate_footprint(form) * kFootprintSafetyFactor > options.memory_budget_bytes;
  };
  RewriteOutcome out;
  out.expression = expression;
  if (options.max_iterations <= 0) {
    out.failure = FailureKind::ResourceLimit;  // orcamento zero: motor parado antes de trabalhar
    return out;
  }
  RewriteState state;
  state.seen.push_back(expression);
  Expression current = expression;
  for (long long iteration = 1;; ++iteration) {
    out.iterations = iteration;
    if (over_memory(current))  // ANTES de alocar dentro da passada
      return commit(out, state, false, FailureKind::ResourceLimit);
    out.expression = current = run_pass(current, table, options, levels, state);
    if (options.max_nodes != 0 && count_nodes(current) > options.max_nodes)
      return commit(out, state, false, FailureKind::ResourceLimit);
    if (over_memory(current))  // cobrança na adoção da passada
      return commit(out, state, false, FailureKind::ResourceLimit);
    if (current == state.seen.back()) return commit(out, state, true, FailureKind::None);
    if (form_seen(state.seen, current))
      return commit(out, state, false, FailureKind::ResourceLimit);  // ciclo estrutural
    state.seen.push_back(current);
    if (iteration >= options.max_iterations)
      return commit(out, state, false, FailureKind::ResourceLimit);
  }
}

}  // namespace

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

RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
                       const RewriteOptions& options) {
  // Definições dirigem-se à PRÓPRIA expressão: o despacho por subject deve alcanzar tambem
  // a raiz (including_root); every_level() excluiria um no-simbolo na raiz do percurso.
  return rewrite(expression, table, options, LevelSpec{-1, true});
}

RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
                       const RewriteOptions& options, LevelSpec levels) {
  return run_rewrites(expression, table, options, levels);
}

}  // namespace symmath