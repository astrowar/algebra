// Nucleo: construtores dos nos especiais (Hold/List/Derivative/Extended/Custom/Piecewise/
// Inactive/relacionais/RootOf). PARTICIONAMENTO MECANICO de expression.cpp: mesmo codigo,
// mesma semantica — apenas unidade de compilacao separada do nucleo aritmetico.
#include "symmath/core/expression.hpp"
#include "symmath/core/trap.hpp"
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

#include <algorithm>
#include <array>
#include <string_view>

namespace symmath {

const char* hold_kind_name(HoldKind kind) {
  switch (kind) {
    case HoldKind::None: return "none";
    case HoldKind::All: return "all";
    case HoldKind::First: return "first";
    case HoldKind::Rest: return "rest";
  }
  return "?";
}
Expression hold(HoldKind kind, const std::vector<Expression>& arguments) {
  auto node = new_node(NodeType::Hold);
  // O modo de seguranca e guardado como literal tipado: nenhum texto participa.
  auto mode = new_node(NodeType::Rational);
  mode->value = NumericValue(static_cast<long long>(kind));   // [F6] tag tipada como literal exato
  node->args.push_back(adopt(std::move(mode)));
  for (const auto& argument : arguments) push_operand(node, argument, "hold");
  return Expression(adopt(std::move(node)));
}

HoldKind hold_kind_of(const Expression& expression) {
  if (expression.is_null() || expression.type() != NodeType::Hold) return HoldKind::None;
  if (ast_arg_count(expression) == 0 || ast_arg_at(expression, 0).type() != NodeType::Rational)
    return HoldKind::None;
  // Aqui o inteiro pequeno é exigência do domínio (um enumerador de Hold), não do número:
  // fora do intervalo devolvemos None em vez de truncar.
  const Integer raw = ast_arg_at(expression, 0).rational_value().numerator();  // cópia: rational_value é por valor
  if (!raw.fits_long_long()) return HoldKind::None;
  const long long value = raw.to_long_long();
  if (value < 0 || value > static_cast<long long>(HoldKind::Rest)) return HoldKind::None;
  return static_cast<HoldKind>(value);
}

bool is_held(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Hold;
}
Expression list(std::initializer_list<Expression> elements) {
  return list(std::vector<Expression>(elements));
}

Expression list(const std::vector<Expression>& elements) {
  auto node = new_node(NodeType::List);
  for (const auto& element : elements) push_operand(node, element, "list");
  return Expression(adopt(std::move(node)));
}

bool is_list(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::List;
}

Expression rebuild(NodeType head, const std::vector<Expression>& arguments) {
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
  auto node = new_node(NodeType::Derivative);
  push_operand(node, function_term, "derivative_term");
  node->args.push_back(list(elements).node());   // lista construída internamente
  return Expression(adopt(std::move(node)));
}

bool is_derivative(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Derivative;
}
/**
 * @details Cria um nó Extended da espécie indicada.
 * @param kind Espécie do valor estendido.
 * @return Nó Extended construído.
 */
Expression make_extended(ExtendedKind kind) {
  auto node = new_node(NodeType::Extended);
  node->extended = kind;
  return Expression(adopt(std::move(node)));
}

Expression positive_infinity() { return make_extended(ExtendedKind::PosInfinity); }
Expression negative_infinity() { return make_extended(ExtendedKind::NegInfinity); }
Expression complex_infinity() { return make_extended(ExtendedKind::ComplexInfinity); }
Expression indeterminate() { return make_extended(ExtendedKind::Indeterminate); }

bool is_extended(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Extended;
}

ExtendedKind extended_kind_of(const Expression& expression) {
  if (!is_extended(expression)) return ExtendedKind::Indeterminate;
  return expression.node()->extended;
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
  auto node = new_node(NodeType::Fn);
  node->fn_payload.identity = name;   // preserva a procedência do token (User ou Generated)
  for (const Expression& argument : arguments) push_operand(node, argument, "custom_function");
  return Expression(adopt(std::move(node)));
}

bool is_custom_function(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Fn &&
         !expression.node()->fn_payload.identity.empty();
}

// Fábrica aditiva da Fase 1 "funções abstratas": o assento é o MESMO nó Fn + fn_identity,
// sem argumento — a delegação em custom_function garante o gate de nomes (reject_reserved_name)
// e a procedência do Identifier. Ver DEC-A=A1 em docs/archive/questionario_decisoes.md (APÊNDICE QV2).
Expression abstract_function(const Identifier& name) { return custom_function(name, {}); }

Identifier custom_function_name(const Expression& expression) {
  if (!is_custom_function(expression)) return Identifier();
  return expression.node()->fn_payload.identity;
}

Expression inactive(const Expression& expression) {
  auto node = new_node(NodeType::Inactive);
  push_operand(node, expression, "inactive");
  return Expression(adopt(std::move(node)));
}

bool is_inactive(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Inactive;
}

Expression piecewise(const std::vector<Expression>& condition_value_pairs,
                     const Expression& otherwise) {
  auto node = new_node(NodeType::Piecewise);
  if (condition_value_pairs.size() % 2 != 0)
    reject("piecewise: exige pares completos (condição, valor)");
  for (const auto& element : condition_value_pairs) push_operand(node, element, "piecewise");
  if (!otherwise.is_null()) node->args.push_back(otherwise.node());
  return Expression(adopt(std::move(node)));
}

bool is_piecewise(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Piecewise;
}

Expression apply_to_args(const Expression& function_term, const Expression& target) {
  // Equivalent a f @@ expr: o termo aplicado permanece a cabeca da aplicacao e os
  // demais operandos vem do alvo. Nada e reduzido neste estagio.
  return apply_function(function_term, target.args());
}
/**
 * @details Constrói um relacional ou lógico nível expressão.
 * @param kind Enumerador relacional/lógico.
 * @param operands Operandos do nó.
 * @return Nó Fn construído.
 */
Expression make_relation(FnKind kind, std::vector<Expression> operands) {
  return make_fn(kind, std::move(operands));
}

Expression cond_equal(const Expression& left, const Expression& right) {
  return make_relation(FnKind::EvEqual, {left, right});
}

Expression cond_not_equal(const Expression& left, const Expression& right) {
  return make_relation(FnKind::EvNotEqual, {left, right});
}

Expression cond_less(const Expression& left, const Expression& right) {
  return make_relation(FnKind::EvLess, {left, right});
}

Expression cond_greater(const Expression& left, const Expression& right) {
  return make_relation(FnKind::EvGreater, {left, right});
}

// [DESIG-FASE1/spec §1] Relacionais NÃO-ESTRITOS: '>=' e '<=' como portadores em AST.
Expression cond_geq(const Expression& left, const Expression& right) {
  return make_relation(FnKind::EvGreaterEq, {left, right});
}

Expression cond_leq(const Expression& left, const Expression& right) {
  return make_relation(FnKind::EvLessEq, {left, right});
}

Expression cond_and(std::initializer_list<Expression> operands) {
  return make_relation(FnKind::EvAnd, std::vector<Expression>(operands));
}

Expression cond_or(std::initializer_list<Expression> operands) {
  return make_relation(FnKind::EvOr, std::vector<Expression>(operands));
}

Expression cond_not(const Expression& operand) {
  return make_relation(FnKind::EvNot, {operand});
}

bool is_conditional(const Expression& expression) {
  if (expression.is_null() || expression.type() != NodeType::Fn) return false;
  switch (expression.fn_kind()) {
    case FnKind::EvEqual:
    case FnKind::EvNotEqual:
    case FnKind::EvLess:
    case FnKind::EvGreater:
    case FnKind::EvGreaterEq:
    case FnKind::EvLessEq:
    case FnKind::EvAnd:
    case FnKind::EvOr:
    case FnKind::EvNot:
      return true;

    case FnKind::None:

    case FnKind::Sin:

    case FnKind::Cos:

    case FnKind::Tan:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Sinh:

    case FnKind::Cosh:

    case FnKind::Tanh:

    case FnKind::Exp:

    case FnKind::Log:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:

    case FnKind::BigO:

    case FnKind::Sum:

    case FnKind::Product:

    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:

    case FnKind::IndefiniteIntegral:
    default:
      return false;
  }
}
Expression root_of(const Expression& polynomial, long long index) {
  auto node = new_node(NodeType::RootOf);
  push_operand(node, polynomial, "root_of");
  node->args.push_back(number(index).node());
  return Expression(adopt(std::move(node)));
}

bool is_root_object(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::RootOf;
}

}  // namespace symmath
