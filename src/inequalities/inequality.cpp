// Desigualdades — tipos fundamentais e pontes AST (§1/§10 da spec do dono).
// Implementação pura: tabelas fechadas + conversões estruturais. Nada aqui decide ordem nem
// sinal — isso vive em analysis.cpp (SignAnalysis) e transformations.cpp (regras com.conditions).
#include "internal/ast_args.hpp"
#include "symmath/inequalities/inequality.hpp"

namespace symmath {

std::string_view relation_symbol(Relation relation) {
  switch (relation) {
    case Relation::Equal: return "=";
    case Relation::NotEqual: return "!=";
    case Relation::Less: return "<";
    case Relation::LessEqual: return "<=";
    case Relation::Greater: return ">";
    case Relation::GreaterEqual: return ">=";
  }
  return "?";   // fora do enumerador: ausência tipada de diagnostico (nunca palpite)
}

std::optional<Expression> relation_to_expression(Relation relation, const Expression& lhs,
                                                 const Expression& rhs) {
  if (lhs.is_null() || rhs.is_null()) return std::nullopt;   // entrada invalida => ausencia
  switch (relation) {
    case Relation::Equal: return cond_equal(lhs, rhs);
    case Relation::NotEqual: return cond_not_equal(lhs, rhs);
    case Relation::Less: return cond_less(lhs, rhs);
    case Relation::LessEqual: return cond_leq(lhs, rhs);
    case Relation::Greater: return cond_greater(lhs, rhs);
    case Relation::GreaterEqual: return cond_geq(lhs, rhs);
  }
  return std::nullopt;
}

std::optional<Relation> relation_from_expression(const Expression& expression) {
  if (expression.is_null() || !is_kind(expression.type(), LogicNodeType::Relation)) return std::nullopt;
  if (ast_arg_count(expression) != 2) return std::nullopt;
  // Relacoes sao nos Logic::Relation: projeta a especie via relation_kind_of.
  // (And/Or/Not vivem em Logic::LogicalOp e nao chegam aqui.)
  const auto kind = relation_kind_of(expression);
  if (!kind) return std::nullopt;
  switch (*kind) {
    case RelationKind::Equal: return Relation::Equal;
    case RelationKind::NotEqual: return Relation::NotEqual;
    case RelationKind::Less: return Relation::Less;
    case RelationKind::LessEq: return Relation::LessEqual;
    case RelationKind::Greater: return Relation::Greater;
    case RelationKind::GreaterEq: return Relation::GreaterEqual;
    default: return std::nullopt;  // [Q-02] And/Or/Not: especies de LogicalOp, inatingiveis sob a guarda Relation acima
  }
}

bool relation_is_strict(Relation relation) {
  return relation == Relation::Less || relation == Relation::Greater;
}

Relation relation_reverse(Relation relation) {
  switch (relation) {
    case Relation::Less: return Relation::Greater;
    case Relation::LessEqual: return Relation::GreaterEqual;
    case Relation::Greater: return Relation::Less;
    case Relation::GreaterEqual: return Relation::LessEqual;
    // = e != sao simétricas: inverter os lados não muda o predicado.
    case Relation::Equal: return Relation::Equal;
    case Relation::NotEqual: return Relation::NotEqual;
  }
  return Relation::Equal;
}

Relation relation_negate(Relation relation) {
  switch (relation) {
    case Relation::Less: return Relation::GreaterEqual;
    case Relation::LessEqual: return Relation::Greater;
    case Relation::Greater: return Relation::LessEqual;
    case Relation::GreaterEqual: return Relation::Less;
    case Relation::Equal: return Relation::NotEqual;
    case Relation::NotEqual: return Relation::Equal;
  }
  return Relation::Equal;
}

// REVIEW(defect)[confirmed]: manually built constraint with lhs=Expression() inside optional -> is_valid_constraint returns true; expected false (optional presence alone does not prove non-null).
bool is_valid_constraint(const InequalityConstraint& constraint) {
  return constraint.lhs && constraint.rhs;
}

InequalityConstraint make_constraint(const Expression& lhs, Relation relation,
                                    const Expression& rhs) {
  InequalityConstraint constraint;
  constraint.lhs = lhs.is_null() ? std::nullopt : std::optional<Expression>{lhs};
  constraint.relation = relation;
  constraint.rhs = rhs.is_null() ? std::nullopt : std::optional<Expression>{rhs};
  return constraint;
}

std::optional<Expression> constraint_to_expression(const InequalityConstraint& constraint) {
  if (!constraint.lhs || !constraint.rhs) return std::nullopt;
  return relation_to_expression(constraint.relation, *constraint.lhs, *constraint.rhs);
}

std::optional<InequalityConstraint> constraint_from_expression(const Expression& expression) {
  const auto relation = relation_from_expression(expression);
  if (!relation) return std::nullopt;  // aridade 2 garantida aí
  return make_constraint(ast_arg_at(expression, 0), *relation, ast_arg_at(expression, 1));
}

namespace {

/**
 * @details Indica se um filho é uma constraint atômica válida.
 * @param child Expressão a inspecionar.
 * @return Constraint quando `child` é um nó relacional binário válido; nullopt caso contrário.
 */
std::optional<InequalityConstraint> child_is_constraint(const Expression& child) {
  return constraint_from_expression(child);
}

/**
 * @details Coleta constraints de um filho do agregador, achatando aninhamentos do MESMO
 *          operador (And dentro de And, Or dentro de Or). Aninhamento de operador
 *          diferente (ex.: And dentro de Or) não se achata aqui — o consumidor
 *          (reduce_inequality_system) já distribui; a parse honesta recusa.
 * @return Constraints coletadas em ordem de travessia, ou nullopt quando algum
 *         descendente não é Relation nem aninhamento do mesmo op (tudo-ou-nada).
 */
std::optional<std::vector<InequalityConstraint>> collect_constraints(
    const Expression& child, LogicalOperator parent_op) {
  if (const auto constraint = child_is_constraint(child)) {
    return std::vector<InequalityConstraint>{*constraint};
  }
  const auto op = logic_op_of(child);
  const bool same_op = op && ((parent_op == LogicalOperator::Or && *op == RelationKind::Or) ||
                              (parent_op == LogicalOperator::And && *op == RelationKind::And));
  if (!same_op || ast_arg_count(child) == 0) return std::nullopt;
  // REVIEW(unhandled)[uncertain]: deeply nested same-op And/Or (2000 levels) aborts with stack overflow somewhere in this recursion/build chain; expected a depth cap and nullopt refusal (verified only that 500 works, 2000 aborts).
  std::vector<InequalityConstraint> collected;
  for (std::size_t i = 0; i < ast_arg_count(child); ++i) {
    const auto child_collected = collect_constraints(ast_arg_at(child, i), parent_op);
    if (!child_collected) return std::nullopt;
    collected.insert(collected.end(), child_collected->begin(), child_collected->end());
  }
  return collected;
}

}  // namespace

std::optional<InequalitySystem> system_from_expression(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  InequalitySystem system;
  // Nó relacional solto => sistema unitário (identidade legítima, sem operador local visível).
  if (const auto single = child_is_constraint(expression)) {
    system.constraints.push_back(*single);
    system.op = LogicalOperator::And;
    return system;
  }
  if (ast_arg_count(expression) == 0) return std::nullopt;
  // Cabeça do agregador: List n-ária OU raiz lógica And/Or (Logic::LogicalOp).
  const bool is_list = expression.type() == identity_of(StructuralNodeType::List);
  const auto logic_op = logic_op_of(expression);
  const bool is_logical = logic_op && (*logic_op == RelationKind::And || *logic_op == RelationKind::Or);
  if (!is_list && !is_logical) return std::nullopt;
  system.op = (!is_list && logic_op && *logic_op == RelationKind::Or) ? LogicalOperator::Or : LogicalOperator::And;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const auto collected = collect_constraints(ast_arg_at(expression, i), system.op);
    if (!collected) return std::nullopt;  // tudo-ou-nada: um filho fora invalida o sistema inteiro
    system.constraints.insert(system.constraints.end(), collected->begin(), collected->end());
  }
  return system;
}

std::optional<Expression> system_to_expression(const InequalitySystem& system) {
  std::vector<Expression> nodes;
  nodes.reserve(system.constraints.size());
  for (const InequalityConstraint& constraint : system.constraints) {
    const auto node = constraint_to_expression(constraint);
    if (!node) return std::nullopt;   // constraint inválido => ausência tipada
    nodes.push_back(*node);
  }
  if (nodes.size() == 1) return nodes.front();
  if (nodes.empty()) return std::nullopt;
  // cond_and/cond_or aceitam apenas initializer_list: dobra binária preserva a
  // aridade 2 (roundtrip exato) e aninha os demais elos à esquerda.
  Expression combined = nodes.front();
  for (std::size_t i = 1; i < nodes.size(); ++i) {
    combined = system.op == LogicalOperator::Or ? cond_or({combined, nodes[i]})
                                               : cond_and({combined, nodes[i]});
  }
  return combined;
}

// --- operadores inline extraídos do header (declarações ficam no .hpp) ---
bool operator==(const InequalityConstraint& a, const InequalityConstraint& b) {
  return a.lhs == b.lhs && a.relation == b.relation && a.rhs == b.rhs;
}

bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b) {
  return !(a == b);
}

}  // namespace symmath