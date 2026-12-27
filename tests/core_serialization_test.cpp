// core_serialization — docs/nodes_passo2.md Fase 10: round-trip de
// serialização estrutural por família e rejeição de entrada corrompida
// (identidade desconhecida/reservada, payload ausente/incompatível,
// aridade inválida, lixo trailing). Nome estável, nunca valor de enum.
#include "harness.hpp"

#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void check_round_trip(const Expression& expression, const char* description) {
  const std::string encoded = serialize_expression(expression);
  const auto decoded = deserialize_expression(encoded);
  check(decoded.has_value(), std::string(description) + " decodifica (\"" + encoded + "\")");
  if (decoded)
    check(expr_equal(*decoded, expression), std::string(description) + " round-trip preserva igualdade");
  check(serialize_expression(decoded.value_or(Expression())) == encoded ||
            !decoded.has_value(),
        std::string(description) + " serialização estável");
}

void test_round_trips() {
  check_round_trip(number(42), "Rational");
  check_round_trip(rational(-7, 3), "Rational negativo");
  check_round_trip(rational(Integer::from_decimal("1208925819614629174706176"),
                            Integer::from_decimal("7")),
                   "Rational bignum");
  check_round_trip(approximate(Numeric{2.5}), "Approximate");
  check_round_trip(approximate(Numeric{-0.0}), "Approximate -0.0 (bits)");
  check_round_trip(X(), "Symbol");
  check_round_trip(constant("pi"), "Constant");
  check_round_trip(add({X(), mul({number(2), Y()})}), "Add/Mul");
  check_round_trip(pow(X(), N(2)), "Pow");
  check_round_trip(complex_number(N(1), N(2)), "Complex");
  check_round_trip(positive_infinity(), "Extended +inf");
  check_round_trip(indeterminate(), "Extended Indeterminate");
  check_round_trip(sin(X()), "Fn de catálogo");
  // [ERFI-SER] Erfi faltava das tabelas fn_kind_* (array declarada com 29,
  // 28 inicializadores): serializava como f:29 e não decodificava.
  check_round_trip(make_fn(FnKind::Erfi, {X()}), "Fn erfi");
  check_round_trip(make_fn(FnKind::ZetaDeriv, {X()}), "Fn zeta_deriv");
  check_round_trip(make_fn(FnKind::LambertW, {X()}), "Fn lambert_w");
  check_round_trip(make_fn(FnKind::Si, {X()}), "Fn si");
  check_round_trip(make_fn(FnKind::Ei, {X()}), "Fn ei");
  check_round_trip(custom_function(Identifier{"f"}, {X(), Y()}), "Fn custom");
  check_round_trip(abstract_function(Identifier{"g"}), "Fn custom sem operandos");
  check_round_trip(derivative_term(X(), {1, 2}), "Derivative");
  check_round_trip(list({X(), N(1), list({Y()})}), "List aninhada");
  check_round_trip(hold(HoldKind::All, {X(), Y()}), "Hold");
  check_round_trip(inactive(sin(X())), "Inactive");
  check_round_trip(piecewise({cond_greater(X(), N(0)), X()}), "Piecewise");
  check_round_trip(root_of(X() * X() - N(1), 0), "RootOf");
  check_round_trip(make_sum(pow(symbol("k"), N(2)), symbol("k"), N(0), N(10)), "Sum");
  check_round_trip(make_product(symbol("k"), symbol("k"), N(1), N(10)), "Product");
  check_round_trip(integral_term(pow(X(), N(2)), X()), "Integral indefinida");
  check_round_trip(integral_term(pow(X(), N(2)), X(), N(0), N(1)), "Integral definida");
  check_round_trip(series_term(X(), X(), N(0), 3), "Series");
  check_round_trip(matrix_node({{X(), Y()}, {N(1), N(2)}}), "Matrix");
  check_round_trip(cond_geq(X(), Y()), "Relation GreaterEq");
  check_round_trip(cond_not(X()), "LogicalOp Not");
  check_round_trip(cond_and({X(), Y()}), "LogicalOp And");
  check_round_trip(boolean_literal(false), "Boolean false");
  check_round_trip(lambda({Identifier{"t"}}, add({X(), Y()})), "Lambda");
  check_round_trip(apply_function(sin(X()), {N(1)}), "Apply");
}

void test_corrupcao() {
  check(!deserialize_expression("bogus.rational r:1/1 ()").has_value(), "família desconhecida");
  check(!deserialize_expression("numeric.nope r:1/1 ()").has_value(), "subtipo desconhecido");
  check(!deserialize_expression("quantum.commutator ()").has_value(), "identidade reservada");
  check(!deserialize_expression("linear_algebra.tensor ()").has_value(), "Tensor reservado");
  check(!deserialize_expression("numeric.rational ()").has_value(), "payload ausente");
  check(!deserialize_expression("numeric.rational r:1/0 ()").has_value(), "denominador zero");
  check(!deserialize_expression("numeric.rational r:x/1 ()").has_value(), "numerador não decimal");
  check(!deserialize_expression("numeric.approximate a:xyz ()").has_value(), "bits hex inválidos");
  check(!deserialize_expression("numeric.extended e:9 ()").has_value(), "ExtendedKind fora da faixa");
  check(!deserialize_expression("logic.relation k:9 (atomic.symbol s:U:x atomic.symbol s:U:y)")
             .has_value(),
        "RelationKind fora da faixa");
  check(!deserialize_expression("algebraic.add ()").has_value(), "Add vazio viola invariante");
  check(!deserialize_expression("algebraic.pow (atomic.symbol s:U:x)").has_value(),
        "Pow com um operando viola invariante");
  check(!deserialize_expression("numeric.rational r:1/1 () lixo").has_value(), "lixo trailing");
  check(!deserialize_expression("").has_value(), "texto vazio");
  check(!deserialize_expression("numeric.rational r:1/1").has_value(), "sem parênteses de filhos");
  check(!deserialize_expression("atomic.symbol s:U: ()").has_value(), "identificador vazio");
  check(!deserialize_expression("atomic.symbol s:U:a#b ()").has_value(), "'#' em nome de usuário");
  // [DESERIALIZE-DEPTH] Entrada aninhada acima do teto de construção (512)
  // devolve nullopt — antes abortava o processo em push_operand.
  {
    std::string deep;
    for (int i = 0; i < 600; ++i) deep += "algebraic.add (";
    deep += "numeric.rational r:1/1 ()";
    for (int i = 0; i < 600; ++i) deep += " numeric.rational r:1/1 ())";
    check(!deserialize_expression(deep).has_value(), "aninhamento 600 devolve nullopt sem abortar");
  }
  check(deserialize_expression("null").has_value() && deserialize_expression("null")->is_null(),
        "\"null\" decodifica como expressão nula (presença distinguível)");
}

}  // namespace

static int symmath_suite_core_serialization() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-serialization\n";
  scenario("round_trips", test_round_trips);
  scenario("corrupcao", test_corrupcao);
  return report("core-serialization valida");
}

SYM_MATH_REGISTER("core_serialization", "core", symmath_suite_core_serialization)
