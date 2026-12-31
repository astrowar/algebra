// Tabelas de definicoes imutaveis + motor de reescrita REAL dirigido por definicoes.
#include "symmath/engine/definitions.hpp"
#include "engine/limits_detail.hpp"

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

/**
 * @details Obtém o assunto de despacho de um nó, quando ele carrega identidade de usuário.
 * @param node Nó consultado.
 * @return Identifier de Symbol, Constant ou Fn com identidade própria; nullopt para nós estruturais e funções de catálogo.
 * @note A comparação usa texto e origem do Identifier; Symbol, Constant e Fn compartilham um namespace por texto e origem.
 */
std::optional<Identifier> subject_of(const Expression& node) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (node.type().family) {
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          return node.symbol_identity();
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node.type().subtype)) {
        case FunctionalNodeType::Fn:
          if (!node.node()->fn_payload_ref().identity.empty()) return node.node()->fn_payload_ref().identity;
          return std::nullopt;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(node.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(node.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(node.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(node.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(node.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;
}

/**
 * @details Aplica as regras do assunto de um nó na ordem de inserção da tabela.
 * @param node Nó a reescrever.
 * @param table Tabela de definições consultada.
 * @param options Opções, incluindo parada na primeira correspondência.
 * @param state Auditoria de regras aplicadas, atualizada.
 * @return Forma reescrita, ou nullopt quando o nó não tem assunto ou nenhuma regra casa.
 */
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

/**
 * @details Executa uma passada de reescrita sobre uma árvore nos níveis dados.
 * @param root Raiz percorrida.
 * @param table Tabela de definições.
 * @param options Estratégia e opções da passada.
 * @param levels Níveis onde aplicar.
 * @param state Auditoria de regras aplicadas, atualizada.
 * @return Árvore após uma passada.
 * @note LeftmostInnermost percorre em pós-ordem; as demais estratégias usam pré-ordem.
 */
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

// form_seen: versão única em internal/walk.hpp.

/**
 * @details Consolida um outcome de reescrita com auditoria e status da passada.
 * @param out Outcome a completar.
 * @param state Estado com as regras aplicadas.
 * @param stabilized true quando a forma estabilizou.
 * @param failure Falha estruturada registrada, se houver.
 * @return Outcome com applied, stabilized e failure preenchidos.
 */
RewriteOutcome commit(RewriteOutcome out, const RewriteState& state, bool stabilized,
                      FailureKind failure) {
  out.applied = state.applied;
  out.stabilized = stabilized;
  out.failure = failure;
  return out;
}

/**
 * @details Executa reescritas iteradas até estabilizar, ciclo ou teto.
 * @param expression Expressão inicial.
 * @param table Tabela de definições.
 * @param options Estratégia, tetos e parada em primeira correspondência.
 * @param levels Níveis onde aplicar.
 * @return RewriteOutcome com a forma final, regras aplicadas, iterações, estabilização e falha, se houver.
 * @note Orçamento de memória é cobrado antes e depois de cada passada; forma repetida é tratada como ciclo.
 */
RewriteOutcome run_rewrites(const Expression& expression, const RewriteTable& table,
                            const RewriteOptions& options, const LevelSpec& levels) {
  // [MEM-BUDGET/R4(1)(3)] Cobrança PRÉ-alocação POR OPERAÇÃO: mesma receita do motor de
  // transformacao — footprint × fator de segurança; teto de nós mantém precedência.
  auto over_memory = [&options](const Expression& form) {
    return over_memory_estimate(form, options.memory_budget_bytes);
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
    // D14: em falha, out.expression continua ecoando o recebido (inicializado
    // acima); só a estabilização publica a forma corrente. Por isso `current`
    // não escreve em out.expression aqui.
    current = run_pass(current, table, options, levels, state);
    if (options.max_nodes != 0 && count_nodes(current) > options.max_nodes)
      return commit(out, state, false, FailureKind::ResourceLimit);
    if (over_memory(current))  // cobrança na adoção da passada
      return commit(out, state, false, FailureKind::ResourceLimit);
    if (current == state.seen.back()) {
      out.expression = current;
      return commit(out, state, true, FailureKind::None);
    }
    if (form_seen(state.seen, current))
      return commit(out, state, false, FailureKind::ResourceLimit);  // ciclo estrutural
    state.seen.push_back(current);
    if (iteration >= options.max_iterations)
      return commit(out, state, false, FailureKind::ResourceLimit);
  }
}

}  // namespace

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

/**
 * @details Monta uma tabela de definições a partir de pares símbolo-regra, na ordem dada.
 * @param initial Pares símbolo-regra já na ordem de tentativa.
 * @return Tabela com as regras acrescentadas em ordem.
 */
// REVIEW(contract)[LIKELY]: definition_table is defined here but declared in no header, so external
// callers cannot name it (the header only documents it in an example); expected a declaration in definitions.hpp.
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