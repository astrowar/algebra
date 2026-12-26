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

bool relation_from_expression(const Expression& expression, Relation* out) {
  if (out == nullptr) return false;
  if (expression.is_null() || expression.type() != NodeType::Fn) return false;
  if (ast_arg_count(expression) != 2) return false;
  // Relacoes via RelationKind (segunda camada de FnKind::Ev*): mesma
  // projecao usada em qualquer outro sítio que precise da familia.
  const auto kind = relation_kind_of(expression.fn_kind());
  if (!kind) return false;
  switch (*kind) {
    case RelationKind::Equal: *out = Relation::Equal; return true;
    case RelationKind::NotEqual: *out = Relation::NotEqual; return true;
    case RelationKind::Less: *out = Relation::Less; return true;
    case RelationKind::LessEq: *out = Relation::LessEqual; return true;
    case RelationKind::Greater: *out = Relation::Greater; return true;
    case RelationKind::GreaterEq: *out = Relation::GreaterEqual; return true;
    case RelationKind::And: case RelationKind::Or: case RelationKind::Not:
      return false;
  }
  return false;  // inatingivel: todos os RelationKind cobertos acima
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

bool is_valid_constraint(const InequalityConstraint& constraint) {
  return !constraint.lhs.is_null() && !constraint.rhs.is_null();
}

InequalityConstraint make_constraint(const Expression& lhs, Relation relation,
                                    const Expression& rhs) {
  InequalityConstraint constraint;
  constraint.lhs = lhs;
  constraint.relation = relation;
  constraint.rhs = rhs;
  return constraint;
}

std::optional<Expression> constraint_to_expression(const InequalityConstraint& constraint) {
  return relation_to_expression(constraint.relation, constraint.lhs, constraint.rhs);
}

bool constraint_from_expression(const Expression& expression, InequalityConstraint* out) {
  if (out == nullptr) return false;
  Relation relation;
  if (!relation_from_expression(expression, &relation)) return false;  // aridade 2 garantida aí
  *out = make_constraint(ast_arg_at(expression, 0), relation, ast_arg_at(expression, 1));
  return true;
}

namespace {

/**
 * @details Indica se um filho é uma constraint atômica válida.
 * @param child Expressão a inspecionar.
 * @param out Destino da constraint quando reconhecida.
 * @return true quando `child` é um nó relacional binário válido e `out` recebe a constraint.
 */
bool child_is_constraint(const Expression& child, InequalityConstraint* out) {
  return constraint_from_expression(child, out);
}

}  // namespace

bool system_from_expression(const Expression& expression, InequalitySystem* out) {
  if (out == nullptr || expression.is_null()) return false;
  InequalitySystem system;
  // Nó relacional solto => sistema unitário (identidade legítima, sem operador local visível).
  if (child_is_constraint(expression, &system.constraints.emplace_back(InequalityConstraint{}))) {
    out->constraints = system.constraints;
    out->op = LogicalOperator::And;
    return true;
  }
  system.constraints.clear();
  if (ast_arg_count(expression) == 0) return false;
  // Cabeça do agregador: List n-ária OU raiz lógica EvAnd/EvOr (os dois hosts de sistemas).
  const bool is_list = expression.type() == NodeType::List;
  const FnKind head = expression.type() == NodeType::Fn ? expression.fn_kind() : FnKind::None;
  if (!is_list && head != FnKind::EvAnd && head != FnKind::EvOr) return false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    InequalityConstraint constraint;
    if (!child_is_constraint(child, &constraint)) return false;   // tudo-ou-nada: um filho fora
    system.constraints.push_back(constraint);                     // invalida o sistema inteiro
  }
  out->constraints = std::move(system.constraints);
  out->op = (!is_list && head == FnKind::EvOr) ? LogicalOperator::Or : LogicalOperator::And;
  return true;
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
  // make_fn direto: cond_and/cond_or aceitam apenas initializer_list (aridade literal);
  // a vetor aqui é o MESMO caminho interno das fábricas (make_relation => make_fn).
  return make_fn(system.op == LogicalOperator::Or ? FnKind::EvOr : FnKind::EvAnd,
                 std::move(nodes));
}

// --- operadores inline extraídos do header (declarações ficam no .hpp) ---
bool operator==(const InequalityConstraint& a, const InequalityConstraint& b) {
  return a.lhs == b.lhs && a.relation == b.relation && a.rhs == b.rhs;
}

bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b) {
  return !(a == b);
}

}  // namespace symmath