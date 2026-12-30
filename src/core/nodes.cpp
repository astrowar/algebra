// Nucleo: construtores dos nos especiais (Hold/List/Derivative/Extended/Custom/Piecewise/
// Inactive/relacionais/RootOf). PARTICIONAMENTO MECANICO de expression.cpp: mesmo codigo,
// mesma semantica — apenas unidade de compilacao separada do nucleo aritmetico.
#include "symmath/core/expression.hpp"
#include "symmath/core/logic.hpp"
#include "symmath/core/trap.hpp"
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <vector>

namespace symmath {

Expression hold(HoldKind kind, const std::vector<Expression>& arguments) {
  auto node = new_node(identity_of(EvaluationNodeType::Hold));
  // O modo de seguranca e guardado como literal tipado: nenhum texto participa.
  auto mode = new_node(identity_of(NumericNodeType::Rational));
  mode->numeric_value_ref() = NumericValue(static_cast<long long>(kind));   // [F6] tag tipada como literal exato
  { const Expression mode_expr(adopt(std::move(mode))); node->arg_push_back(mode_expr.node()); note_child_depth(node, mode_expr); }
  for (const auto& argument : arguments) push_operand(node, argument, "hold");
  return Expression(adopt(std::move(node)));
}

HoldKind hold_kind_of(const Expression& expression) {
  if (expression.is_null() || expression.type() != identity_of(EvaluationNodeType::Hold)) return HoldKind::None;
  if (ast_arg_count(expression) == 0 || ast_arg_at(expression, 0).type() != identity_of(NumericNodeType::Rational))
    return HoldKind::None;
  // Aqui o inteiro pequeno é exigência do domínio (um enumerador de Hold), não do número:
  // fora do intervalo devolvemos None em vez de truncar.
  const Integer raw = ast_arg_at(expression, 0).rational_value().numerator();  // cópia: rational_value é por valor
  if (!raw.fits_long_long()) return HoldKind::None;
  // REVIEW(defect)[confirmed]: Hold mode Rational 1/2 -> numerator 1, returns HoldKind 1; expected None (denominator != 1 is not a HoldKind).
  const long long value = raw.to_long_long();
  if (value < 0 || value > static_cast<long long>(HoldKind::Rest)) return HoldKind::None;
  return static_cast<HoldKind>(value);
}

bool is_held(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(EvaluationNodeType::Hold);
}
Expression list(std::initializer_list<Expression> elements) {
  return list(std::vector<Expression>(elements));
}

Expression list(const std::vector<Expression>& elements) {
  auto node = new_node(identity_of(StructuralNodeType::List));
  for (const auto& element : elements) push_operand(node, element, "list");
  return Expression(adopt(std::move(node)));
}

bool is_list(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(StructuralNodeType::List);
}

Expression rebuild(NodeIdentity head, const std::vector<Expression>& arguments) {
  auto node = new_node(head);
  for (const auto& argument : arguments) push_operand(node, argument, "rebuild");
  return Expression(adopt(std::move(node)));
}

Expression derivative_term(const Expression& function_term,
                           const std::vector<long long>& orders) {
  // Derivative[0][f] == f: identidade por construcao, sem precisar de algebra.
  bool all_zero = true;
  for (const long long order : orders)
    if (order != 0) all_zero = false;
  if (all_zero) return function_term;

  std::vector<Expression> elements;
  for (const long long order : orders) elements.push_back(number(order));
  // REVIEW(defect)[confirmed]: derivative_term(x, {-1}) builds Derivative with negative order; expected refusal (node_invariants_hold requires orders >= 0).
  auto node = new_node(identity_of(CalculusNodeType::Derivative));
  push_operand(node, function_term, "derivative_term");
  { const Expression list_expr = list(elements); node->arg_push_back(list_expr.node()); note_child_depth(node, list_expr); }
  return Expression(adopt(std::move(node)));
}

bool is_derivative(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(CalculusNodeType::Derivative);
}
/**
 * @details Cria um nó Extended da espécie indicada.
 * @param kind Espécie do valor estendido.
 * @return Nó Extended construído.
 */
Expression make_extended(ExtendedKind kind) {
  auto node = new_node(identity_of(NumericNodeType::Extended));
  node->extended_ref() = kind;
  return Expression(adopt(std::move(node)));
}

Expression positive_infinity() { return make_extended(ExtendedKind::PosInfinity); }
Expression negative_infinity() { return make_extended(ExtendedKind::NegInfinity); }
Expression complex_infinity() { return make_extended(ExtendedKind::ComplexInfinity); }
Expression indeterminate() { return make_extended(ExtendedKind::Indeterminate); }

bool is_extended(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(NumericNodeType::Extended);
}

ExtendedKind extended_kind_of(const Expression& expression) {
  if (!is_extended(expression)) return ExtendedKind::Indeterminate;
  return expression.node()->extended_ref();
}

// Colisões de nome são recusadas: `custom_function("sin", {x})` impressa é indistinguível
// da função nativa, e o dump alimenta testes e ferramentas. Predicado público para que
// chamadores recusem ANTES da chamada (exception-free: sem catch, a prevenção é o canal).
bool is_reserved_function_name(std::string_view text) {
  // [POLÍTICA-STRINGS docs/politica_strings.md] tabela de literais estáticos: nomes reservados
  // são identidades CANÔNICAS — vivem como views, sem texto nem heap em init/lookup.
  static constexpr std::array<std::string_view, 14> reserved{
      "add",      "mul",       "pow",       "list",
      "hold",     "lambda",    "apply",     "piecewise",
      "derivative", "rootof",  "inactive",  "fn",
      "complex",  "numeric"};
  if (std::find(reserved.begin(), reserved.end(), text) != reserved.end()) return true;
  for (const auto& catalog : catalog_fn_names())
    if (catalog == text) return true;
  return false;
}

namespace {

/**
 * @details Recusa um nome reservado ou do catálogo.
 * @param text Nome examinado.
 * @note Recusa via trap quando reservado.
 */
void reject_reserved_name(std::string_view text) {
  if (is_reserved_function_name(text))
    reject("custom_function: nome reservado ou do catálogo — ambiguo com construção nativa");
}

}  // namespace

// Portão de '#' (F11): quem chega aqui já passou pela validação do Identifier — texto User
// com '#' foi barrado na fábrica; sufixo GERADO (renomeação alfa) é legítimo, então
// symbol(id) e custom_function(id) aceitam o mesmo token (gates simétricos).
Expression custom_function(Identifier name, const std::vector<Expression>& arguments) {
  reject_reserved_name(name.text());
  auto node = new_node(identity_of(FunctionalNodeType::Fn));
  node->fn_payload_ref().identity = name;   // preserva a procedência do token (User ou Generated)
  for (const Expression& argument : arguments) push_operand(node, argument, "custom_function");
  return Expression(adopt(std::move(node)));
}

bool is_custom_function(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(FunctionalNodeType::Fn) &&
         !expression.node()->fn_payload_ref().identity.empty();
}

// Fábrica aditiva da Fase 1 "funções abstratas": o assento é o MESMO nó Fn + fn_identity,
// sem argumento — a delegação em custom_function garante o gate de nomes (reject_reserved_name)
// e a procedência do Identifier. Ver DEC-A=A1 em docs/archive/questionario_decisoes.md (APÊNDICE QV2).
Expression abstract_function(const Identifier& name) { return custom_function(name, {}); }

Identifier custom_function_name(const Expression& expression) {
  if (!is_custom_function(expression)) return Identifier();
  return expression.node()->fn_payload_ref().identity;
}

Expression inactive(const Expression& expression) {
  auto node = new_node(identity_of(EvaluationNodeType::Inactive));
  push_operand(node, expression, "inactive");
  return Expression(adopt(std::move(node)));
}

bool is_inactive(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(EvaluationNodeType::Inactive);
}

Expression piecewise(const std::vector<Expression>& condition_value_pairs,
                     const Expression& otherwise) {
  // REVIEW(defect)[confirmed]: piecewise({}, Expression()) builds arity-0 Piecewise; expected refusal (invariant requires arity >= 2, empty pairs plus null otherwise).
  auto node = new_node(identity_of(StructuralNodeType::Piecewise));
  if (condition_value_pairs.size() % 2 != 0)
    reject("piecewise: exige pares completos (condição, valor)");
  for (const auto& element : condition_value_pairs) push_operand(node, element, "piecewise");
  if (!otherwise.is_null()) { node->arg_push_back(otherwise.node()); note_child_depth(node, otherwise); }
  return Expression(adopt(std::move(node)));
}

bool is_piecewise(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(StructuralNodeType::Piecewise);
}

Expression apply_to_args(const Expression& function_term, const Expression& target) {
  // Equivalent a f @@ expr: o termo aplicado permanece a cabeca da aplicacao e os
  // demais operandos vem do alvo. Nada e reduzido neste estagio.
  return apply_function(function_term, target.args());
}
/**
 * @details Constrói um nó Logic::Relation (2 operandos: esquerda, direita).
 * @param kind Espécie da comparação.
 * @param left Primeiro operando.
 * @param right Segundo operando.
 */
Expression make_relation(RelationKind kind, const Expression& left, const Expression& right) {
  auto node = new_node(identity_of(LogicNodeType::Relation));
  node->relation_ref() = kind;
  push_operand(node, left, "relation");
  push_operand(node, right, "relation");
  return Expression(adopt(std::move(node)));
}

/**
 * @details Constrói um nó Logic::LogicalOp (operandos variádicos).
 * @param kind Espécie do operador (And/Or/Not).
 * @param operands Operandos do nó.
 */
// REVIEW(defect)[confirmed]: make_logical_op(And/Or, <2 operands) (e.g. cond_and({x})) builds node violating LogicalOp arity >= 2; expected refusal.
Expression make_logical_op(RelationKind kind, const std::vector<Expression>& operands) {
  auto node = new_node(identity_of(LogicNodeType::LogicalOp));
  node->relation_ref() = kind;
  for (const Expression& operand : operands) push_operand(node, operand, "logical_op");
  return Expression(adopt(std::move(node)));
}

Expression cond_equal(const Expression& left, const Expression& right) {
  return make_relation(RelationKind::Equal, left, right);
}

Expression cond_not_equal(const Expression& left, const Expression& right) {
  return make_relation(RelationKind::NotEqual, left, right);
}

Expression cond_less(const Expression& left, const Expression& right) {
  return make_relation(RelationKind::Less, left, right);
}

Expression cond_greater(const Expression& left, const Expression& right) {
  return make_relation(RelationKind::Greater, left, right);
}

// [DESIG-FASE1/spec §1] Relacionais NÃO-ESTRITOS: '>=' e '<=' como portadores em AST.
Expression cond_geq(const Expression& left, const Expression& right) {
  return make_relation(RelationKind::GreaterEq, left, right);
}

Expression cond_leq(const Expression& left, const Expression& right) {
  return make_relation(RelationKind::LessEq, left, right);
}

Expression cond_and(std::initializer_list<Expression> operands) {
  return make_logical_op(RelationKind::And, std::vector<Expression>(operands));
}

Expression cond_or(std::initializer_list<Expression> operands) {
  return make_logical_op(RelationKind::Or, std::vector<Expression>(operands));
}

Expression cond_not(const Expression& operand) {
  return make_logical_op(RelationKind::Not, {operand});
}

bool is_conditional(const Expression& expression) {
  return !expression.is_null() &&
         (is_any_of(expression.type(), LogicNodeType::Relation, LogicNodeType::LogicalOp));
}

std::optional<RelationKind> relation_kind_of(const Expression& expression) {
  if (expression.is_null() || !is_kind(expression.type(), LogicNodeType::Relation))
    return std::nullopt;
  return expression.node()->relation_ref();
}

std::optional<RelationKind> logic_op_of(const Expression& expression) {
  if (expression.is_null() || !is_kind(expression.type(), LogicNodeType::LogicalOp))
    return std::nullopt;
  return expression.node()->relation_ref();
}

Expression boolean_literal(bool value) {
  auto node = new_node(identity_of(LogicNodeType::Boolean));
  node->boolean_value_ref() = value;
  return Expression(adopt(std::move(node)));
}

bool is_boolean(const Expression& expression) {
  return !expression.is_null() && is_kind(expression.type(), LogicNodeType::Boolean);
}

bool bool_value_of(const Expression& expression) {
  return is_boolean(expression) ? expression.node()->boolean_value_ref() : false;
}

Expression cond_implies(const Expression& antecedent, const Expression& consequent) {
  return cond_or({cond_not(antecedent), consequent});
}

namespace {

// Resultado por valor da coleta de átomos Relation distintos.
// Em recusa (`ok() == false`), `atoms` preserva os átomos já coletados
// (em ordem de primeira aparição) até a falha: `validate_formula`
// publica essa contagem parcial em `variables_used`, como antes —
// apenas o canal mudou, de out-param para retorno.
struct LogicAtomsResult {
  std::vector<Expression> atoms;
  bool collected = false;

  bool ok() const { return collected; }
};

// Coleta os átomos Relation distintos em ordem de primeira aparição.
// Devolve ok() == false (recusa nomeada) para qualquer nó fora do
// fragmento: símbolo aritmético, Add/Mul/Pow, Fn, Hold/List, aridade
// lógica inválida ou Relation com payload lógico (And/Or/Not). Não
// avalia relações.
LogicAtomsResult collect_logic_atoms(const Expression& expression) {
  if (is_kind(expression.type(), LogicNodeType::Boolean)) {
    LogicAtomsResult result;
    result.collected = true;
    return result;
  }
  if (is_kind(expression.type(), LogicNodeType::Relation)) {
    const auto kind = relation_kind_of(expression);
    if (!kind || *kind == RelationKind::And || *kind == RelationKind::Or ||
        *kind == RelationKind::Not || ast_arg_count(expression) != 2)
      return LogicAtomsResult{};
    LogicAtomsResult result;
    result.collected = true;
    const bool present = std::any_of(result.atoms.begin(), result.atoms.end(),
                                     [&](const Expression& atom) { return atom == expression; });
    if (!present) result.atoms.push_back(expression);
    return result;
  }
  if (is_kind(expression.type(), LogicNodeType::LogicalOp)) {
    const auto kind = logic_op_of(expression);
    if (!kind) return LogicAtomsResult{};
    if (*kind == RelationKind::Not) {
      if (ast_arg_count(expression) != 1) return LogicAtomsResult{};
    } else if (*kind == RelationKind::And || *kind == RelationKind::Or) {
      if (ast_arg_count(expression) < 2) return LogicAtomsResult{};
    } else {
      return LogicAtomsResult{};
    }
    LogicAtomsResult result;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
      LogicAtomsResult child = collect_logic_atoms(ast_arg_at(expression, i));
      // Mesclagem em ordem de primeira aparição, com deduplicação
      // global (como o acumulador compartilhado original): um átomo
      // repetido em outra subárvore não entra de novo. Em falha, os
      // átomos parciais da criança são mesclados antes de devolver.
      for (const Expression& atom : child.atoms) {
        const bool present = std::any_of(result.atoms.begin(), result.atoms.end(),
                                         [&](const Expression& kept) { return kept == atom; });
        if (!present) result.atoms.push_back(atom);
      }
      if (!child.ok()) return result;  // collected == false, com o parcial preservado
    }
    result.collected = true;
    return result;
  }
  return LogicAtomsResult{};
}

bool eval_logic_formula(const Expression& expression, const std::vector<Expression>& atoms,
                        const std::vector<bool>& assignment) {
  if (is_kind(expression.type(), LogicNodeType::Boolean)) return bool_value_of(expression);
  if (is_kind(expression.type(), LogicNodeType::Relation)) {
    for (std::size_t i = 0; i < atoms.size(); ++i)
      if (atoms[i] == expression) return assignment[i];
    return false;  // inalcançável: collect_logic_atoms já registrou todo Relation
  }
  // LogicalOp: And/Or/Not — aridades já validadas na coleta.
  const auto kind = logic_op_of(expression);
  if (kind && *kind == RelationKind::Not)
    return !eval_logic_formula(ast_arg_at(expression, 0), atoms, assignment);
  bool result = (*kind == RelationKind::And);
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const bool child = eval_logic_formula(ast_arg_at(expression, i), atoms, assignment);
    if (*kind == RelationKind::And) {
      result = result && child;
    } else if (*kind == RelationKind::Or) {
      result = result || child;
    }
  }
  return result;
}

}  // namespace

ValidityResult validate_formula(const Expression& formula, std::size_t assignment_budget) {
  ValidityResult result;
  if (formula.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::EmptyFormula;
    return result;
  }
  const LogicAtomsResult collection = collect_logic_atoms(formula);
  if (!collection.ok()) {
    result.variables_used = static_cast<long long>(collection.atoms.size());
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::NotPropositional;
    return result;
  }
  const std::vector<Expression>& atoms = collection.atoms;
  result.variables_used = static_cast<long long>(atoms.size());
  // Dobra 2^n só enquanto o resultado permanecer <= assignment_budget:
  // checked_total <= budget/2 antes de dobrar garante doubling sem overflow
  // (budget é size_t de 64 bits no host; o teto do loop também vale para
  // n grande). Qualquer interrupção — ou orçamento zero, que nem 2^0 cabe —
  // significa 2^n > assignment_budget, sem enumerar.
  bool within_budget = assignment_budget > 0;
  unsigned long long checked_total = 1;
  for (std::size_t i = 0; i < atoms.size() && within_budget; ++i) {
    if (checked_total > assignment_budget / 2ULL) {
      within_budget = false;
      break;
    }
    checked_total *= 2ULL;
  }
  if (!within_budget) {
    result.failure = FailureKind::ResourceLimit;
    result.reason = FailureDetail::AssignmentBudgetExceeded;
    return result;
  }
  const unsigned long long assignments = checked_total;
  std::vector<bool> assignment(atoms.size());
  for (unsigned long long mask = 0; mask < assignments; ++mask) {
    for (std::size_t i = 0; i < atoms.size(); ++i)
      assignment[i] = ((mask >> i) & 1ULL) != 0;
    const bool value = eval_logic_formula(formula, atoms, assignment);
    if (value && !result.satisfiable) result.witness = assignment;
    if (!value && !result.falsifiable) result.counterexample = assignment;
    result.satisfiable = result.satisfiable || value;
    result.falsifiable = result.falsifiable || !value;
  }
  result.assignments_checked = static_cast<long long>(assignments);
  result.tautology = !result.falsifiable;
  result.contradiction = !result.satisfiable;
  result.origin = ProofOrigin::ExhaustiveEnumeration;
  return result;
}

Expression make_sum(const Expression& term, const Expression& index, const Expression& lower,
                    const Expression& upper) {
  auto node = new_node(identity_of(CalculusNodeType::Sum));
  push_operand(node, term, "sum");
  push_operand(node, list({index, lower, upper}), "sum");
  return Expression(adopt(std::move(node)));
}

Expression make_product(const Expression& term, const Expression& index, const Expression& lower,
                        const Expression& upper) {
  auto node = new_node(identity_of(CalculusNodeType::Product));
  push_operand(node, term, "product");
  push_operand(node, list({index, lower, upper}), "product");
  return Expression(adopt(std::move(node)));
}

Expression integral_term(const Expression& integrand, const Expression& variable) {
  auto node = new_node(identity_of(CalculusNodeType::Integral));
  push_operand(node, integrand, "integral");
  push_operand(node, variable, "integral");
  return Expression(adopt(std::move(node)));
}

Expression limit_term(const Expression& expression, const Expression& variable) {
  auto node = new_node(identity_of(CalculusNodeType::Limit));
  push_operand(node, expression, "limit");
  push_operand(node, variable, "limit");
  return Expression(adopt(std::move(node)));
}

bool is_limit(const Expression& expression) {
  return !expression.is_null() && is_kind(expression.type(), CalculusNodeType::Limit);
}

Expression integral_term(const Expression& integrand, const Expression& variable,
                         const Expression& lower, const Expression& upper) {
  auto node = new_node(identity_of(CalculusNodeType::Integral));
  push_operand(node, integrand, "integral");
  push_operand(node, variable, "integral");
  push_operand(node, lower, "integral");
  push_operand(node, upper, "integral");
  return Expression(adopt(std::move(node)));
}

Expression series_term(const Expression& expression, const Expression& variable,
                       const Expression& expansion_point, long long order) {
  auto node = new_node(identity_of(CalculusNodeType::Series));
  push_operand(node, expression, "series");
  push_operand(node, variable, "series");
  push_operand(node, expansion_point, "series");
  { const Expression order_expr = number(order); node->arg_push_back(order_expr.node()); note_child_depth(node, order_expr); }
  return Expression(adopt(std::move(node)));
}

Expression matrix_node(const std::vector<std::vector<Expression>>& rows) {
  // REVIEW(defect)[confirmed]: matrix_node({}) and ragged rows build Matrix violating invariants; expected refusal (non-empty, rectangular rows).
  auto node = new_node(identity_of(LinearAlgebraNodeType::Matrix));
  for (const auto& row : rows) push_operand(node, list(row), "matrix");
  return Expression(adopt(std::move(node)));
}

bool is_matrix_node(const Expression& expression) {
  return !expression.is_null() && is_kind(expression.type(), LinearAlgebraNodeType::Matrix);
}

Expression root_of(const Expression& polynomial, long long index) {
  // REVIEW(defect)[confirmed]: root_of(p, -1) builds RootOf with negative index; expected refusal (invariant requires index >= 0).
  auto node = new_node(identity_of(AlgebraicNodeType::RootOf));
  push_operand(node, polynomial, "root_of");
  { const Expression index_expr = number(index); node->arg_push_back(index_expr.node()); note_child_depth(node, index_expr); }
  return Expression(adopt(std::move(node)));
}

bool is_root_object(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(AlgebraicNodeType::RootOf);
}

}  // namespace symmath
