// Nucleo: construcao da AST e igualdade estrutural. Nenhum texto participa da
// semantica; a impressao vive em core/format.cpp.
#include "symmath/core/expression.hpp"
#include "symmath/core/trap.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>

namespace symmath {

const char* node_type_name(NodeType type) {
  switch (type) {
    case NodeType::Rational: return "rational";
    case NodeType::Symbol: return "symbol";
    case NodeType::Constant: return "constant";
    case NodeType::Add: return "add";
    case NodeType::Mul: return "mul";
    case NodeType::Pow: return "pow";
    case NodeType::Fn: return "fn";
    case NodeType::Lambda: return "lambda";
    case NodeType::Apply: return "apply";
    case NodeType::Hold: return "hold";
    case NodeType::List: return "list";
    case NodeType::Derivative: return "derivative";
    case NodeType::RootOf: return "rootof";
    case NodeType::Complex: return "complex";
    case NodeType::Numeric: return "numeric";
    case NodeType::Extended: return "extended";
    case NodeType::Piecewise: return "piecewise";
    case NodeType::Inactive: return "inactive";
  }
  return "?";
}

const char* extended_kind_name(ExtendedKind kind) {
  switch (kind) {
    case ExtendedKind::PosInfinity: return "+infinity";
    case ExtendedKind::NegInfinity: return "-infinity";
    case ExtendedKind::ComplexInfinity: return "complex-infinity";
    case ExtendedKind::Indeterminate: return "indeterminate";
  }
  return "?";
}

const char* hold_kind_name(HoldKind kind) {
  switch (kind) {
    case HoldKind::None: return "none";
    case HoldKind::All: return "all";
    case HoldKind::First: return "first";
    case HoldKind::Rest: return "rest";
  }
  return "?";
}

std::string_view fn_kind_name(FnKind kind) {
  switch (kind) {
    case FnKind::None: return "";
    case FnKind::Sin: return "sin";
    case FnKind::Cos: return "cos";
    case FnKind::Tan: return "tan";
    case FnKind::Exp: return "exp";
    case FnKind::Log: return "log";
    case FnKind::Gamma: return "gamma";
    case FnKind::Abs: return "abs";
    case FnKind::ArcSin: return "arcsin";
    case FnKind::ArcCos: return "arccos";
    case FnKind::ArcTan: return "arctan";
    case FnKind::Sinh: return "sinh";
    case FnKind::Cosh: return "cosh";
    case FnKind::Tanh: return "tanh";
    case FnKind::Erf: return "erf";
    case FnKind::Floor: return "floor";
    case FnKind::Sign: return "sign";
    case FnKind::EvEqual: return "==";
    case FnKind::EvNotEqual: return "!=";
    case FnKind::EvLess: return "<";
    case FnKind::EvGreater: return ">";
    case FnKind::EvAnd: return "and";
    case FnKind::EvOr: return "or";
    case FnKind::EvNot: return "not";
    case FnKind::BigO: return "O";
  }
  return "?";
}

std::vector<std::string_view> catalog_fn_names() {
  // Lista derivada do mesmo switch que imprime: não há uma segunda verdade sobre nomes.
  std::vector<std::string_view> names;
  for (int k = static_cast<int>(FnKind::None) + 1;   // pula None (sem nome)
       k <= static_cast<int>(FnKind::BigO); ++k) {
    const std::string_view text = fn_kind_name(static_cast<FnKind>(k));
    if (!text.empty()) names.push_back(text);
  }
  return names;
}

FnKind fn_kind_of(std::string_view name) {
  if (name == "sin") return FnKind::Sin;
  if (name == "cos") return FnKind::Cos;
  if (name == "tan") return FnKind::Tan;
  if (name == "exp") return FnKind::Exp;
  if (name == "log") return FnKind::Log;
  if (name == "gamma") return FnKind::Gamma;
  if (name == "abs") return FnKind::Abs;
  if (name == "arcsin") return FnKind::ArcSin;
  if (name == "arccos") return FnKind::ArcCos;
  if (name == "arctan") return FnKind::ArcTan;
  if (name == "sinh") return FnKind::Sinh;
  if (name == "cosh") return FnKind::Cosh;
  if (name == "tanh") return FnKind::Tanh;
  if (name == "erf") return FnKind::Erf;
  if (name == "floor") return FnKind::Floor;
  if (name == "sign") return FnKind::Sign;
  if (name == "==") return FnKind::EvEqual;
  if (name == "!=") return FnKind::EvNotEqual;
  if (name == "<") return FnKind::EvLess;
  if (name == ">") return FnKind::EvGreater;
  if (name == "O") return FnKind::BigO;
  return FnKind::None;
}

NodeType Expression::type() const {
  static const NodeType kDefault = NodeType::Rational;
  if (node_ == nullptr) return kDefault;
  return node_->type;
}

Rational Expression::rational_value() const {
  if (node_ == nullptr || node_->type != NodeType::Rational) return Rational();
  return node_->rational;
}

Identifier Expression::symbol_identity() const {
  if (node_ == nullptr) return Identifier();
  if (node_->type != NodeType::Symbol && node_->type != NodeType::Constant)
    return Identifier();
  return node_->symbol_id;
}

FnKind Expression::fn_kind() const {
  if (node_ == nullptr || node_->type != NodeType::Fn) return FnKind::None;
  return node_->fn;
}

std::optional<Rational> Expression::try_rational() const {
  if (node_ == nullptr || node_->type != NodeType::Rational) return std::nullopt;
  return node_->rational;
}

std::optional<Identifier> Expression::try_symbol_identity() const {
  if (node_ == nullptr) return std::nullopt;
  if (node_->type != NodeType::Symbol && node_->type != NodeType::Constant)
    return std::nullopt;
  return node_->symbol_id;
}

std::optional<FnKind> Expression::try_fn_kind() const {
  if (node_ == nullptr || node_->type != NodeType::Fn) return std::nullopt;
  return node_->fn;
}

std::vector<Expression> Expression::args() const {
  std::vector<Expression> out;
  if (node_ == nullptr) return out;
  out.reserve(node_->args.size());
  for (const auto& arg : node_->args) out.emplace_back(arg);
  return out;
}

bool Expression::operator==(const Expression& other) const {
  return expr_equal(*this, other);
}

namespace {

NodePtr adopt(std::shared_ptr<Node> node) { return NodePtr(std::move(node)); }

// Operandos nulos são entrada inválida: lançam na construção, conforme a política de falhas.
// Ausência de resultado é coisa de RETORNO (Expression()), nunca de operando.
void push_operand(const std::shared_ptr<Node>& node, const Expression& operand,
                  const char* context) {
  if (operand.is_null())
    reject(std::string("construção inválida: operando nulo em ") + context);
  node->args.push_back(operand.node());
}

std::shared_ptr<Node> new_node(NodeType type) {
  auto node = std::make_shared<Node>();
  node->type = type;
  return node;
}

Expression build_add(const std::vector<Expression>& terms) {
  auto node = new_node(NodeType::Add);
  for (const auto& term : terms) push_operand(node, term, "add");
  return Expression(adopt(std::move(node)));
}

Expression build_mul(const std::vector<Expression>& factors) {
  auto node = new_node(NodeType::Mul);
  for (const auto& factor : factors) push_operand(node, factor, "mul");
  return Expression(adopt(std::move(node)));
}

}  // namespace

// --- Construtores -----------------------------------------------------------

Expression symbol(std::string_view name) {
  // '#' marca sufixo GERADO (renomeação alfa, C#N de condições); usuário não usa.
  if (std::string_view(name).find('#') != std::string_view::npos)
    reject("symbol: nome de usuario nao pode conter '#' — pertence ao gerador");
  auto node = new_node(NodeType::Symbol);
  node->symbol_id = Identifier(name);
  return Expression(adopt(std::move(node)));
}

Expression symbol(const Identifier& id) {
  auto node = new_node(NodeType::Symbol);
  node->symbol_id = id;
  return Expression(adopt(std::move(node)));
}

Expression constant(std::string_view name) {
  auto node = new_node(NodeType::Constant);
  node->symbol_id = Identifier(name);
  return Expression(adopt(std::move(node)));
}

Expression approximate(Numeric value) {
  auto node = new_node(NodeType::Numeric);
  // O double viaja como Rational de bits? Não: guardamos o valor em campo próprio para que a
  // fronteira permaneça visível no tipo do nó (é "numeric", nunca "rational").
  node->numeric_payload = value.value();
  return Expression(adopt(std::move(node)));
}

bool is_approximate(const Expression& value) {
  return !value.is_null() && value.type() == NodeType::Numeric;
}

Numeric numeric_value_of(const Expression& value) {
  if (!is_approximate(value)) return Numeric{};
  return Numeric{value.numeric_payload()};
}

Expression complex_number(const Expression& real_part, const Expression& imaginary_part) {
  auto node = new_node(NodeType::Complex);
  push_operand(node, real_part, "complex_number");        // operando nulo é entrada inválida (D17)
  push_operand(node, imaginary_part, "complex_number");
  return Expression(adopt(std::move(node)));
}

bool is_complex_number(const Expression& value) {
  return !value.is_null() && value.type() == NodeType::Complex;
}

Expression complex_real_part(const Expression& value) {
  if (!is_complex_number(value)) return Expression();
  const auto parts = value.args();
  return parts.empty() ? Expression() : parts[0];
}

Expression complex_imaginary_part(const Expression& value) {
  if (!is_complex_number(value)) return Expression();
  const auto parts = value.args();
  return parts.size() < 2 ? Expression() : parts[1];
}

Expression number(long long value) {
  auto node = new_node(NodeType::Rational);
  node->rational = Rational(value);
  return Expression(adopt(std::move(node)));
}

Expression rational(long long numerator, long long denominator) {
  auto node = new_node(NodeType::Rational);
  node->rational = Rational(numerator, denominator);
  return Expression(adopt(std::move(node)));
}

// Coeficientes arbitrários (D7): mesma construção, corpo vindo de Integer.
Expression number(const Integer& value) {
  auto node = new_node(NodeType::Rational);
  node->rational = Rational(value);
  return Expression(adopt(std::move(node)));
}

Expression rational(const Integer& numerator, const Integer& denominator) {
  auto node = new_node(NodeType::Rational);
  node->rational = Rational(numerator, denominator);
  return Expression(adopt(std::move(node)));
}

Expression make_add(const std::vector<Expression>& terms) { return build_add(terms); }

Expression make_mul(const std::vector<Expression>& factors) { return build_mul(factors); }

Expression make_pow(const Expression& base, const Expression& exponent) {
  auto node = new_node(NodeType::Pow);
  push_operand(node, base, "pow");
  push_operand(node, exponent, "pow");
  return Expression(adopt(std::move(node)));
}

Expression make_fn(FnKind kind, const std::vector<Expression>& args) {
  auto node = new_node(NodeType::Fn);
  node->fn = kind;
  for (const auto& arg : args) push_operand(node, arg, "make_fn");
  return Expression(adopt(std::move(node)));
}

Expression lambda(const std::vector<Identifier>& parameters, const Expression& body) {
  auto node = new_node(NodeType::Lambda);
  // Parametros sao identidades atomicas, guardadas como nos Symbol folha.
  for (const auto& parameter : parameters) {
    auto leaf = new_node(NodeType::Symbol);
    leaf->symbol_id = parameter;
    node->args.push_back(adopt(std::move(leaf)));
  }
  push_operand(node, body, "lambda");
  return Expression(adopt(std::move(node)));
}

Expression apply_function(const Expression& function_term,
                          const std::vector<Expression>& arguments) {
  auto node = new_node(NodeType::Apply);
  push_operand(node, function_term, "apply_function");
  for (const auto& argument : arguments) push_operand(node, argument, "apply_function");
  return Expression(adopt(std::move(node)));
}

Expression hold(HoldKind kind, const std::vector<Expression>& arguments) {
  auto node = new_node(NodeType::Hold);
  // O modo de seguranca e guardado como literal tipado: nenhum texto participa.
  auto mode = new_node(NodeType::Rational);
  mode->rational = Rational(static_cast<long long>(kind));
  node->args.push_back(adopt(std::move(mode)));
  for (const auto& argument : arguments) push_operand(node, argument, "hold");
  return Expression(adopt(std::move(node)));
}

HoldKind hold_kind_of(const Expression& expression) {
  if (expression.is_null() || expression.type() != NodeType::Hold) return HoldKind::None;
  const auto args = expression.args();
  if (args.empty() || args[0].type() != NodeType::Rational) return HoldKind::None;
  // Aqui o inteiro pequeno é exigência do domínio (um enumerador de Hold), não do número:
  // fora do intervalo devolvemos None em vez de truncar.
  const Integer raw = args[0].rational_value().numerator();  // cópia: rational_value é por valor
  if (!raw.fits_long_long()) return HoldKind::None;
  const long long value = raw.to_long_long();
  if (value < 0 || value > static_cast<long long>(HoldKind::Rest)) return HoldKind::None;
  return static_cast<HoldKind>(value);
}

bool is_held(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Hold;
}

NodeType expression_head(const Expression& expression) {
  if (expression.is_null()) return NodeType::Rational;
  return expression.type();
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
  for (const auto& argument : arguments) push_operand(node, argument, "custom_function");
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

Expression custom_function(Identifier name, const std::vector<Expression>& arguments) {

  // Colisões de nome são recusadas: `custom_function("sin", {x})` impressa é indistinguível

  // da função nativa, e o dump alimenta testes e ferramentas. Marcador '#' pertence ao gerador.

  static const std::vector<std::string> reserved{"add",   "mul",      "pow",       "list",

                                                "hold",  "lambda",   "apply",     "piecewise",

                                                "derivative", "rootof", "inactive", "fn", "complex", "numeric"};

  const std::string_view text{name.text()};

  if (text.find('#') != std::string_view::npos)

    reject("custom_function: marcador '#' pertence ao gerador");

  if (std::find(reserved.begin(), reserved.end(), text) != reserved.end())

    reject("custom_function: nome reservado — ambiguo com construção nativa");

  for (const auto& catalog : catalog_fn_names())

    if (catalog == text)

      reject("custom_function: nome do catálogo nativo já existe");

  auto node = new_node(NodeType::Fn);

  node->fn_identity = Identifier(text, Identifier::Origin::User);

  for (const auto& argument : arguments) push_operand(node, argument, "custom_function");

  return Expression(adopt(std::move(node)));

}

bool is_custom_function(const Expression& expression) {
  return !expression.is_null() && expression.type() == NodeType::Fn &&
         !expression.node()->fn_identity.empty();
}

Identifier custom_function_name(const Expression& expression) {
  if (!is_custom_function(expression)) return Identifier();
  return expression.node()->fn_identity;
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

Expression add(std::initializer_list<Expression> terms) {
  return build_add(std::vector<Expression>(terms));
}

Expression mul(std::initializer_list<Expression> factors) {
  return build_mul(std::vector<Expression>(factors));
}

// --- Operadores -------------------------------------------------------------

Expression operator+(Expression a) { return a; }
Expression operator-(Expression a) { return mul({number(-1), a}); }

Expression operator+(const Expression& a, const Expression& b) { return add({a, b}); }
Expression operator-(const Expression& a, const Expression& b) { return add({a, -b}); }
Expression operator*(const Expression& a, const Expression& b) { return mul({a, b}); }
Expression operator/(const Expression& a, const Expression& b) {
  return mul({a, pow(b, -1LL)});
}
Expression operator^(const Expression& a, const Expression& b) { return pow(a, b); }

Expression pow(const Expression& base, const Expression& exponent) {
  return make_pow(base, exponent);
}

Expression pow(const Expression& base, long long exponent) {
  return make_pow(base, number(exponent));
}

#define SYMMATH_FN(kind, fname) \
  Expression fname(const Expression& x) { return make_fn(FnKind::kind, {x}); }

SYMMATH_FN(Sin, sin)
SYMMATH_FN(Cos, cos)
SYMMATH_FN(Tan, tan)
SYMMATH_FN(ArcSin, arcsin)
SYMMATH_FN(ArcCos, arccos)
SYMMATH_FN(ArcTan, arctan)
SYMMATH_FN(Erf, erf)
SYMMATH_FN(Floor, floor)
SYMMATH_FN(Sign, sign)
SYMMATH_FN(Sinh, sinh)
SYMMATH_FN(Cosh, cosh)
SYMMATH_FN(Tanh, tanh)
SYMMATH_FN(Exp, exp)
SYMMATH_FN(Log, log)
SYMMATH_FN(Gamma, gamma)
SYMMATH_FN(Abs, abs)

#undef SYMMATH_FN

Expression sqrt(const Expression& x) { return pow(x, rational(1, 2)); }

// --- Utilitarios ------------------------------------------------------------

bool expr_equal(const Expression& a, const Expression& b) {
  if (a.is_null() || b.is_null()) return a.is_null() && b.is_null();
  if (a.type() != b.type()) return false;
  switch (a.type()) {
    case NodeType::Rational: return a.rational_value() == b.rational_value();
    case NodeType::Symbol:
    case NodeType::Constant: return a.symbol_identity() == b.symbol_identity();
    case NodeType::Fn: {
      if (a.fn_kind() != b.fn_kind()) return false;
      break;
    }
    default: break;
  }
  const auto left = a.args();
  const auto right = b.args();
  if (left.size() != right.size()) return false;
  for (std::size_t i = 0; i < left.size(); ++i)
    if (!expr_equal(left[i], right[i])) return false;
  return true;
}

std::size_t count_nodes(const Expression& e) {
  if (e.is_null()) return 0;
  std::size_t total = 1;
  for (const auto& arg : e.args()) total += count_nodes(arg);
  return total;
}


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
    case FnKind::EvAnd:
    case FnKind::EvOr:
    case FnKind::EvNot:
      return true;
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
