// core_serialization — docs/nodes_passo2.md Fase 10: round-trip de
// serialização estrutural por família e rejeição de entrada corrompida
// (identidade desconhecida/reservada, payload ausente/incompatível,
// aridade inválida, lixo trailing). Nome estável, nunca valor de enum.
#include "harness.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

#include <cstdint>
#include <string>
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
  check_round_trip(arcsinh(X()), "Fn arcsinh");
  check_round_trip(arccosh(X()), "Fn arccosh");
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

// [L-CORE-DEC] Escaping de nomes em serialize_expression/deserialize_expression:
// o esquema único é text::escape_name (o mesmo de dump_name/format()).
// Grammar-safe verbatim (byte-idêntico ao formato histórico); demais nomes são
// citados com aspas duplas e escapes (\\, \", \n, \t, \r, \xNN) e decodificados
// de volta — antes, espaço/parênteses/controles quebravam o round-trip
// (payload virava token truncado e '(' era lido como abertura de filhos).
void test_nomes_com_caracteres_especiais() {
  // Byte-identidade para nomes grammar-safe (inclusive sufixo gerado).
  check(serialize_expression(X()) == "atomic.symbol s:U:x ()",
        "L-CORE-DEC: nome grammar-safe serializa verbatim (byte-idêntico)");
  check(serialize_expression(constant("pi")) == "atomic.constant s:U:pi ()",
        "L-CORE-DEC: constante grammar-safe serializa verbatim");
  check(serialize_expression(symbol(Identifier{"C#1", Identifier::Origin::Generated})) ==
            "atomic.symbol s:G:C#1 ()",
        "L-CORE-DEC: sufixo gerado base#contador serializa verbatim");
  // Formas citadas exatas do esquema único.
  check(serialize_expression(symbol("x y")) == "atomic.symbol s:U:\"x y\" ()",
        "L-CORE-DEC: espaço no nome é citado");
  check(serialize_expression(symbol("a\"b")) == "atomic.symbol s:U:\"a\\\"b\" ()",
        "L-CORE-DEC: aspa interna escapa como \\\" (serialize)");
  check(serialize_expression(symbol("a\\b")) == "atomic.symbol s:U:\"a\\\\b\" ()",
        "L-CORE-DEC: barra invertida escapa como \\\\ (serialize)");
  check(serialize_expression(symbol("a(b")) == "atomic.symbol s:U:\"a(b\" ()",
        "L-CORE-DEC: '(' no nome é citado, não abre filhos");
  check(serialize_expression(symbol("a\nb")) == "atomic.symbol s:U:\"a\\nb\" ()",
        "L-CORE-DEC: LF escapa como \\n em uma linha");
  check(serialize_expression(symbol(std::string("a") + static_cast<char>(1) + "b")) ==
            "atomic.symbol s:U:\"a\\x01b\" ()",
        "L-CORE-DEC: byte de controle vira \\xNN em hex minúsculo");
  check(serialize_expression(custom_function(Identifier{"f g"}, {X()})) ==
            "functional.fn c:U:\"f g\" (atomic.symbol s:U:x ())",
        "L-CORE-DEC: cabeça de função de usuário não-segura é citada (c:)");
  // Round-trip completo (decodifica, preserva igualdade e re-serializa igual).
  check_round_trip(symbol("x y"), "Symbol com espaço");
  check_round_trip(symbol("a\"b"), "Symbol com aspa");
  check_round_trip(symbol("a\\b"), "Symbol com barra invertida");
  check_round_trip(symbol("a(b"), "Symbol com '(' ");
  check_round_trip(symbol("a)b"), "Symbol com ')' ");
  check_round_trip(symbol("a\nb"), "Symbol com LF");
  check_round_trip(symbol("a\tb"), "Symbol com TAB");
  check_round_trip(symbol("a\rb"), "Symbol com CR");
  check_round_trip(symbol("2x"), "Symbol com dígito inicial");
  check_round_trip(symbol("x-y"), "Symbol com hífen");
  check_round_trip(symbol("a:b"), "Symbol com ':' ");
  check_round_trip(symbol("a,b"), "Symbol com vírgula");
  check_round_trip(symbol(std::string("a") + static_cast<char>(1) + "b"), "Symbol com byte 0x01");
  check_round_trip(symbol(std::string("a") + static_cast<char>(0x7f) + "b"), "Symbol com DEL 0x7f");
  check_round_trip(symbol(std::string("caf") + static_cast<char>(0xc3) + static_cast<char>(0xa9)),
                   "Symbol com bytes UTF-8");
  check_round_trip(constant("my const"), "Constant com espaço");
  check_round_trip(constant("a\"b"), "Constant com aspa");
  check_round_trip(add({symbol("x y"), symbol("a(b"), number(1)}), "Add com nomes especiais");
  check_round_trip(custom_function(Identifier{"f g"}, {symbol("x y")}), "Fn custom com nomes especiais");
  check_round_trip(custom_function(Identifier{"f\""}, {X()}), "Fn custom com aspa na cabeça");
  check_round_trip(symbol(Identifier{"x y#0", Identifier::Origin::Generated}),
                   "Gerado com base não-segura");
  // Corrupção de payload citado: decodificador recusa, nunca trap.
  check(!deserialize_expression("atomic.symbol s:U:\"x y ()").has_value(),
        "L-CORE-DEC: payload citado sem aspa de fechamento é recusado");
  check(!deserialize_expression("atomic.symbol s:U:\"a\\qb\" ()").has_value(),
        "L-CORE-DEC: escape desconhecido \\q é recusado");
  check(!deserialize_expression("atomic.symbol s:U:\"a\\x1\" ()").has_value(),
        "L-CORE-DEC: \\x com um dígito é recusado");
  check(!deserialize_expression("atomic.symbol s:U:\"a\\xg1\" ()").has_value(),
        "L-CORE-DEC: \\x com dígito não-hex é recusado");
  check(!deserialize_expression("atomic.symbol s:U:\"a#b\" ()").has_value(),
        "L-CORE-DEC: '#' em nome de usuário citado é recusado");
  check(!deserialize_expression("atomic.symbol s:U:\"x\"extra ()").has_value(),
        "L-CORE-DEC: lixo após aspa de fechamento é recusado");
  // Compatibilidade legada: forma verbatim crua com aspa (sem aspa inicial) segue aceita.
  check(deserialize_expression("atomic.symbol s:U:a\"b ()").has_value() &&
            expr_equal(*deserialize_expression("atomic.symbol s:U:a\"b ()"), symbol("a\"b")),
        "L-CORE-DEC: payload verbatim legado com aspa crua continua decodificando");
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
    // REVIEW(unhandled)[confirmed]: only depth 600 is checked; 512 nested levels abort (511 is ok,
    // 600 returns nullopt). Expected a boundary probe at 512/513, not only far above the ceiling.
    check(!deserialize_expression(deep).has_value(), "aninhamento 600 devolve nullopt sem abortar");
  }
  check(deserialize_expression("null").has_value() && deserialize_expression("null")->is_null(),
        "\"null\" decodifica como expressão nula (presença distinguível)");
}

// [§42 S-04/T-08] deserialize_report(): face rica sobre deserialize_expression.
// Classifica a recusa (DeserializationRefusal + FailureKind + reason), respeita
// o orçamento de profundidade (só aperta o teto auditado) e a projeção legada
// segue sendo o .value dela. DEC-13 não se aplica aqui: nenhum 0^0 é dobrado.
void test_deserialize_report() {
  const auto ok = deserialize_report(serialize_expression(add({X(), number(2)})));
  check(ok.accepted() && !ok.refused() && ok.value.has_value() &&
            ok.refusal == DeserializationRefusal::None && ok.failure == FailureKind::None &&
            ok.reason == FailureDetail::None,
        "deserialize_report: sucesso carrega value e None/None");
  check(ok.value.has_value() && expr_equal(*ok.value, add({X(), number(2)})),
        "deserialize_report: round-trip preserva a expressão");
  // "null" decodifica como expressão nula presente (não é recusa).
  const auto null_result = deserialize_report("null");
  check(null_result.accepted() && null_result.value.has_value() && null_result.value->is_null(),
        "deserialize_report: \"null\" é aceito como expressão nula");
  // Identidade desconhecida / reservada: UnknownIdentity + InvalidArgument.
  const auto unknown_family = deserialize_report("bogus.rational r:1/1 ()");
  check(unknown_family.refused() && !unknown_family.value.has_value() &&
            unknown_family.refusal == DeserializationRefusal::UnknownIdentity &&
            unknown_family.failure == FailureKind::InvalidArgument &&
            unknown_family.reason != FailureDetail::None,
        "deserialize_report: família desconhecida -> UnknownIdentity");
  const auto reserved = deserialize_report("quantum.commutator ()");
  check(reserved.refusal == DeserializationRefusal::UnknownIdentity &&
            std::string(deserialization_refusal_name(reserved.refusal)) == "unknown_identity",
        "deserialize_report: reservada -> UnknownIdentity com nome diagnóstico");
  // Payload defeituoso: BadPayload + InvalidArgument (distinto de identidade).
  const auto bad_payload = deserialize_report("numeric.rational r:1/0 ()");
  check(bad_payload.refusal == DeserializationRefusal::BadPayload &&
            bad_payload.failure == FailureKind::InvalidArgument &&
            std::string(deserialization_refusal_name(bad_payload.refusal)) == "bad_payload",
        "deserialize_report: denominador zero -> BadPayload");
  check(deserialize_report("numeric.rational ()").refusal == DeserializationRefusal::BadPayload,
        "deserialize_report: payload ausente -> BadPayload");
  check(deserialize_report("numeric.rational r:1/1 () lixo").refusal ==
            DeserializationRefusal::BadPayload,
        "deserialize_report: lixo trailing -> BadPayload");
  // Aridade: invariante de filhos e lista não fechada.
  check(deserialize_report("algebraic.add ()").refusal == DeserializationRefusal::Arity,
        "deserialize_report: Add vazio -> Arity");
  check(deserialize_report("algebraic.pow (atomic.symbol s:U:x)").refusal ==
            DeserializationRefusal::Arity,
        "deserialize_report: Pow com um operando -> Arity");
  check(deserialize_report("numeric.rational r:1/1").refusal == DeserializationRefusal::Arity,
        "deserialize_report: sem '(' de filhos -> Arity");
  // Orçamento: max_depth pequeno recusa aninhamento e reporta BudgetExhausted;
  // orçamento 0 / maior que o teto auditado usa o teto auditado (só aperta).
  const std::string nested = "algebraic.add (algebraic.add (numeric.rational r:1/1 () "
                             "numeric.rational r:1/1 ()) numeric.rational r:1/1 ())";
  check(deserialize_report(nested).accepted(), "deserialize_report: aninhamento 2 aceito por padrão");
  const auto tight = deserialize_report(nested, DeserializeBudget{1});
  check(tight.refused() && tight.refusal == DeserializationRefusal::DepthBudget &&
            tight.failure == FailureKind::BudgetExhausted && tight.budget.max_depth == 1,
        "deserialize_report: max_depth=1 -> DepthBudget/BudgetExhausted");
  const auto default_budget = deserialize_report(serialize_expression(X()));
  check(default_budget.budget.max_depth > 0 && default_budget.budget.max_depth <= 512,
        "deserialize_report: orçamento 0 resolve para o teto auditado (<= 512)");
  const auto loose = deserialize_report(serialize_expression(X()), DeserializeBudget{100000});
  check(loose.accepted() && loose.budget.max_depth == default_budget.budget.max_depth,
        "deserialize_report: orçamento maior que o teto auditado é limitado ao teto");
  // Mapeamento refusal -> FailureKind é total e o nome diagnóstico existe.
  check(deserialization_refusal_failure_kind(DeserializationRefusal::None) == FailureKind::None &&
            deserialization_refusal_failure_kind(DeserializationRefusal::DepthBudget) ==
                FailureKind::BudgetExhausted &&
            deserialization_refusal_failure_kind(DeserializationRefusal::Arity) ==
                FailureKind::InvalidArgument &&
            std::string(deserialization_refusal_name(static_cast<DeserializationRefusal>(99))) == "?",
        "deserialize_report: mapeamento refusal->FailureKind e nome diagnóstico");
  // Projeção legada: mesmo veredito aceito/recusado que o report.
  check(deserialize_expression(serialize_expression(X())).has_value() &&
            deserialize_report(serialize_expression(X())).accepted() &&
            !deserialize_expression("numeric.rational r:1/0 ()").has_value() &&
            !deserialize_report("numeric.rational r:1/0 ()").accepted(),
        "deserialize_report: projeção legada preserva aceitação/recusa");
}

// --- T-06: fuzz determinístico (§14.4) --------------------------------------
// Nenhum libFuzzer: PRNG xorshift64 com tabela de sementes FIXAS (8 sementes x
// 200 textos mutados + 8 x 100 árvores mutadas). Invariantes sob mutação:
// (a) texto malformado devolve nullopt sem abortar (sobrevivência é o teste;
//     um trap encerraria o processo e falharia o ctest); (b) texto que
//     decodifica satisfaz invariantes, clone/hash consistentes e
//     re-serializa de forma estável; (c) accessors de payload são seguros
//     sobre qualquer nó decodificado/mutado. Árvores mutadas (folha com
//     payload alterado ou embrulho estrutural) devem, ao contrário,
//     round-tripar sempre — foram construídas por fábricas públicas.
struct FuzzRng {
  std::uint64_t state;
  explicit FuzzRng(std::uint64_t seed) : state(seed ? seed : 0x9E3779B97F4A7C15ull) {}
  std::uint64_t next() {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
  }
  std::size_t pick(std::size_t bound) { return bound ? static_cast<std::size_t>(next() % bound) : 0; }
  long long range(long long lo, long long hi) {
    return lo + static_cast<long long>(pick(static_cast<std::size_t>(hi - lo + 1)));
  }
  char alpha() {
    static constexpr char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                    "0123456789.:/()+-#_eE ";
    return chars[pick(sizeof(chars) - 1)];
  }
};

inline constexpr std::uint64_t kFuzzSeeds[] = {
    1ull, 42ull, 0xC0FFEE123456789ull, 0xDEADBEEFCAFEF00Dull,
    7ull, 0x123456789ABCDEF0ull, 20261227ull, 0xFFFFFFFFFFFFFFF0ull};

std::vector<Expression> fuzz_bases() {
  return {number(42), rational(-7, 3), approximate(Numeric{2.5}), X(), constant("pi"),
          add({X(), mul({number(2), Y()})}), pow(X(), N(2)), sin(X()),
          complex_number(N(1), N(2)), list({X(), N(1)}), hold(HoldKind::All, {X()}),
          piecewise({cond_greater(X(), N(0)), X()}), matrix_node({{X(), Y()}, {N(1), N(2)}}),
          make_sum(pow(symbol("k"), N(2)), symbol("k"), N(0), N(10)),
          integral_term(pow(X(), N(2)), X()), limit_term(pow(X(), N(2)), X())};
}

Expression fuzz_leaf(FuzzRng& rng) {
  switch (rng.pick(8)) {
    case 0: return number(rng.range(-5, 5));
    case 1: return rational(rng.range(-5, 5), rng.range(1, 5));  // denominador != 0 por construção
    case 2:
      return rng.pick(4) == 0 ? approximate(Numeric{-0.0})
                              : approximate(Numeric{static_cast<double>(rng.range(-3, 3)) * 0.5});
    case 3:
      return rng.pick(4) == 0 ? X() : rng.pick(3) == 0 ? Y() : rng.pick(2) ? symbol("z") : symbol("t");
    case 4: return constant(rng.pick(2) ? "pi" : "e");
    case 5:
      return rng.pick(3) == 0 ? positive_infinity()
                              : rng.pick(2) ? negative_infinity() : indeterminate();
    case 6: return boolean_literal(rng.pick(2) == 0);
    default: return sin(X());
  }
}

Expression fuzz_wrap(FuzzRng& rng, const Expression& base) {
  switch (rng.pick(6)) {
    case 0: return add({base, fuzz_leaf(rng)});
    case 1: return mul({base, fuzz_leaf(rng)});
    case 2: return list({base, fuzz_leaf(rng)});
    case 3: return hold(HoldKind::All, {base});
    case 4: return sin(base);
    default: return pow(base, N(rng.range(0, 3)));
  }
}

// Accessors de payload + clone/hash + re-serialização: seguros sobre qualquer
// nó não-nulo (o trap de type()/args() sobre nulo é contrato, não fuzz).
void check_fuzz_accessors(const Expression& expr, const std::string& tag) {
  check(!expr.is_null(), tag + ": nó não-nulo");
  if (expr.is_null()) return;
  check(node_invariants_hold(expr), tag + ": invariantes");
  check(!format(expr).empty(), tag + ": impressão não-vazia");
  check(expression_hash(expr) == expression_hash(expr), tag + ": hash determinístico");
  Expression cloned(expr);
  check(cloned == expr && expression_hash(cloned) == expression_hash(expr),
        tag + ": clone preserva igualdade e hash");
  Expression moved = std::move(cloned);
  check(cloned.is_null() && moved == expr, tag + ": move transfere e anula a origem");
  (void)expr.try_rational();
  (void)expr.try_symbol_identity();
  (void)expr.try_fn_kind();
  (void)expr.try_numeric_payload();
  // REVIEW(contract)[likely]: discarding accessor results checks only non-crash; wrong defaults
  // (0 / empty) on a mismatched node would still pass. Expected value checks for at least one type.
  (void)expr.rational_value();
  (void)expr.numeric_payload();
  (void)expr.symbol_identity();
  (void)expr.fn_kind();
  bool children_non_null = true;
  for (const Expression& child : expr.args()) children_non_null &= !child.is_null();
  check(children_non_null, tag + ": filhos diretos não-nulos");
  const std::string encoded = serialize_expression(expr);
  const auto again = deserialize_expression(encoded);
  check(again.has_value() && expr_equal(*again, expr) &&
            expression_hash(*again) == expression_hash(expr),
        tag + ": re-serialização estável (\"" + encoded + "\")");
  if (again) check(serialize_expression(*again) == encoded, tag + ": encoding idempotente");
}

std::string fuzz_mutate_text(FuzzRng& rng, const std::string& original) {
  if (original.empty()) return std::string(1, rng.alpha());
  switch (rng.pick(11)) {
    case 0: return original.substr(0, rng.pick(original.size() + 1));  // truncamento
    case 1: {
      const std::size_t at = rng.pick(original.size());
      std::string out = original;
      out.erase(at, 1);
      return out;
    }
    case 2: {
      std::string out = original;
      out.insert(rng.pick(original.size() + 1), 1, rng.alpha());
      return out;
    }
    case 3: {
      std::string out = original;
      out[rng.pick(original.size())] = rng.alpha();
      return out;
    }
    case 4: {
      std::string out = original;
      const std::size_t at = rng.pick(original.size());
      out.insert(at + 1, 1, original[at]);
      return out;
    }
    case 5: {
      if (original.size() < 2) return original;
      std::string out = original;
      const std::size_t at = rng.pick(original.size() - 1);
      std::swap(out[at], out[at + 1]);
      return out;
    }
    case 6: {
      static constexpr const char* junk[] = {"", " ", " lixo", ")", "()", "xyz",
                                             "numeric.rational r:1/1 ()"};
      return original + junk[rng.pick(sizeof(junk) / sizeof(junk[0]))];
    }
    case 7: {
      std::vector<std::size_t> digits;
      for (std::size_t i = 0; i < original.size(); ++i)
        if (original[i] >= '0' && original[i] <= '9') digits.push_back(i);
      if (digits.empty()) return original + "9";
      std::string out = original;
      const std::size_t at = digits[rng.pick(digits.size())];
      char replacement;
      do {
        replacement = static_cast<char>('0' + rng.range(0, 9));
      } while (replacement == out[at]);
      out[at] = replacement;
      return out;
    }
    case 8: {
      std::string out = original;
      out.insert(rng.pick(original.size() + 1), 1, ' ');  // espaço: benigno (parser pula)
      return out;
    }
    case 9: return "algebraic.add (" + original + " numeric.rational r:1/1 ())";
    default: return "algebraic.add (" + original + ")";  // aridade 1: recusa esperada
  }
}

void test_fuzz_textos_mutados() {
  std::size_t total = 0;
  std::size_t accepted = 0;
  std::size_t rejected = 0;
  std::vector<std::string> first_seed_sequence;
  for (const std::uint64_t seed : kFuzzSeeds) {
    FuzzRng rng(seed);
    const std::vector<Expression> bases = fuzz_bases();
    for (int iter = 0; iter < 200; ++iter) {
      const std::string base_text = serialize_expression(bases[rng.pick(bases.size())]);
      const std::string mutated = fuzz_mutate_text(rng, base_text);
      if (seed == kFuzzSeeds[0]) first_seed_sequence.push_back(mutated);
      ++total;
      const auto decoded = deserialize_expression(mutated);
      const std::string tag = "fuzz texto seed=" + std::to_string(seed) +
                              " iter=" + std::to_string(iter) + " mut=\"" + mutated + "\"";
      if (decoded) {
        ++accepted;
        check_fuzz_accessors(*decoded, tag);
      } else {
        ++rejected;
      }
    }
  }
  check(total == sizeof(kFuzzSeeds) / sizeof(kFuzzSeeds[0]) * 200,
        "fuzz texto: 8 sementes x 200 mutações executadas");
  check(accepted > 0 && rejected > 0,
        "fuzz texto: mutações aceitas e rejeitadas ambas ocorreram (não-vacuo)");
  // Determinismo: regenerar a primeira semente do zero reproduz a sequência.
  {
    FuzzRng replay(kFuzzSeeds[0]);
    const std::vector<Expression> bases = fuzz_bases();
    std::vector<std::string> replayed;
    for (int iter = 0; iter < 200; ++iter) {
      const std::string base_text = serialize_expression(bases[replay.pick(bases.size())]);
      replayed.push_back(fuzz_mutate_text(replay, base_text));
    }
    check(replayed == first_seed_sequence, "fuzz texto: mesma semente reproduz a mesma sequência");
  }
}

void test_fuzz_arvores_mutadas() {
  std::size_t total = 0;
  for (const std::uint64_t seed : kFuzzSeeds) {
    FuzzRng rng(seed);
    const std::vector<Expression> bases = fuzz_bases();
    for (int iter = 0; iter < 100; ++iter) {
      const Expression base = bases[rng.pick(bases.size())];
      const Expression mutated = rng.pick(2) == 0 ? fuzz_leaf(rng) : fuzz_wrap(rng, base);
      ++total;
      const std::string tag = "fuzz árvore seed=" + std::to_string(seed) +
                              " iter=" + std::to_string(iter);
      check_fuzz_accessors(mutated, tag);
      const auto decoded = deserialize_expression(serialize_expression(mutated));
      check(decoded.has_value() && expr_equal(*decoded, mutated) &&
                expression_hash(*decoded) == expression_hash(mutated),
            tag + ": árvore construída round-tripa");
    }
  }
  check(total == sizeof(kFuzzSeeds) / sizeof(kFuzzSeeds[0]) * 100,
        "fuzz árvore: 8 sementes x 100 mutações executadas");
}

}  // namespace

static int symmath_suite_core_serialization() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-serialization\n";
  scenario("round_trips", test_round_trips);
  scenario("nomes_com_caracteres_especiais", test_nomes_com_caracteres_especiais);
  scenario("corrupcao", test_corrupcao);
  scenario("deserialize_report", test_deserialize_report);
  scenario("fuzz_textos_mutados", test_fuzz_textos_mutados);
  scenario("fuzz_arvores_mutadas", test_fuzz_arvores_mutadas);
  return report("core-serialization valida");
}

SYM_MATH_REGISTER("core_serialization", "core", symmath_suite_core_serialization)
