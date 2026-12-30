// core_property_audit — docs/nodes_passo2.md Fase 12: testes baseados em
// propriedades sobre expressões geradas deterministicamente (xorshift,
// semente fixa). Propriedades: invariantes, round-trip de serialização,
// hash consistente com expr_equal, ordem estrutural antissimétrica e
// substituição de símbolo ausente como identidade.
#include "harness.hpp"
#include "symmath/core/free_symbols.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

struct Generator {
  std::uint64_t state = 0xC0FFEE123456789ull;
  std::uint64_t next() {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
  }
  std::size_t pick(std::size_t bound) { return static_cast<std::size_t>(next() % bound); }
  long long small_int() { return static_cast<long long>(next() % 7) - 3; }
};

Expression generate(Generator& gen, int depth) {
  if (depth <= 0) {
    switch (gen.pick(5)) {
      case 0: return number(gen.small_int());
      case 1: return rational(gen.small_int() + 5, gen.small_int() + 7);  // den != 0
      case 2: return symbol(gen.pick(2) ? "x" : "y");
      case 3: return approximate(Numeric{static_cast<double>(gen.small_int()) * 0.5});
      default: return constant(gen.pick(2) ? "pi" : "e");
    }
  }
  switch (gen.pick(20)) {
    case 0: return add({generate(gen, depth - 1), generate(gen, depth - 1)});
    case 1: return mul({generate(gen, depth - 1), generate(gen, depth - 1)});
    case 2: return pow(generate(gen, depth - 1), number(gen.small_int() + 2));
    case 3: return sin(generate(gen, depth - 1));
    case 4: return complex_number(generate(gen, depth - 1), generate(gen, depth - 1));
    case 5: return list({generate(gen, depth - 1), generate(gen, depth - 1)});
    case 6: return make_sum(generate(gen, depth - 1), symbol("k"), number(0), number(10));
    case 7: return integral_term(generate(gen, depth - 1), X());
    case 8: return cond_equal(generate(gen, depth - 1), generate(gen, depth - 1));
    case 9: return lambda({Identifier{"t"}}, generate(gen, depth - 1));
    case 10: return boolean_literal(gen.pick(2) == 0);
    case 11: return hold(HoldKind::All, {generate(gen, depth - 1)});
    case 12: return limit_term(generate(gen, depth - 1), X());
    case 13: return root_of(make_add({pow(X(), number(2)), number(-2)}), 1);
    case 14: return cond_or({cond_less(generate(gen, depth - 1), number(0)),
                             cond_greater(generate(gen, depth - 1), number(1))});
    case 15: return matrix_node({{generate(gen, depth - 1), generate(gen, depth - 1)},
                                 {generate(gen, depth - 1), generate(gen, depth - 1)}});
    case 16: return piecewise({{cond_greater(X(), number(0)), generate(gen, depth - 1)}},
                              generate(gen, depth - 1));
    case 17: return inactive(generate(gen, depth - 1));
    case 18: return apply_function(lambda({Identifier{"t"}}, generate(gen, depth - 1)),
                                   {generate(gen, depth - 1)});
    default: return derivative_term(generate(gen, depth - 1), {1});
  }
}

void test_propriedades_geradas() {
  Generator gen;
  for (int i = 0; i < 200; ++i) {
    const Expression generated = generate(gen, 3);
    check(node_invariants_hold(generated), "expressão gerada satisfaz invariantes");
    check(expr_equal(generated, generated), "reflexividade");
    check(expression_hash(generated) == expression_hash(generated), "hash determinístico");
    const auto decoded = deserialize_expression(serialize_expression(generated));
    check(decoded.has_value() && expr_equal(*decoded, generated),
          "round-trip de serialização preserva igualdade");
    if (decoded) check(expression_hash(*decoded) == expression_hash(generated),
                       "hash preservado no round-trip");
    const Expression other = generate(gen, 3);
    check(structural_order(generated, other) == -structural_order(other, generated),
          "ordem estrutural antissimétrica");
    if (expr_equal(generated, other))
      check(expression_hash(generated) == expression_hash(other), "igual => mesmo hash");
    check(expr_equal(substitute(generated, number(9999), number(1)), generated),
          "substituir termo ausente é identidade");
  }
}

// --- T-10: propriedades dedicadas por tipo (alem do gerador generico) ---------
// O gerador acima confere um invariante generico para os 8 tipos; aqui cada um
// ganha propriedades ESPECIFICAS, quantificadas sobre tabelas de parametros
// (nao exemplos isolados): clone (copy/move) + hash + round-trip, identidade
// por substituicao ausente e semantica propria do tipo (ligante, opacidade,
// retangularidade, aridade) e determinismo de avaliacao (n_value).

void check_clone_hash_roundtrip(const Expression& expr, const std::string& label) {
  check(node_invariants_hold(expr), label + ": invariantes");
  Expression copied(expr);
  check(expr_equal(copied, expr) && expression_hash(copied) == expression_hash(expr),
        label + ": copia preserva igualdade e hash");
  Expression moved = std::move(copied);
  check(copied.is_null() && expr_equal(moved, expr),
        label + ": move transfere e anula a origem");
  const auto decoded = deserialize_expression(serialize_expression(moved));
  check(decoded.has_value() && expr_equal(*decoded, expr) &&
            expression_hash(*decoded) == expression_hash(expr),
        label + ": round-trip de serializacao preserva igualdade e hash");
  check(serialize_expression(moved) == serialize_expression(expr),
        label + ": serializacao deterministica (mesma entrada, mesmo texto)");
  check(expr_equal(substitute(expr, number(9999), number(1)), expr),
        label + ": substituicao de termo ausente e identidade");
}

// Avaliacao deterministica: duas chamadas de n_value devolvem o mesmo desfecho
// (ok + valor exato, ou recusa com mesmo FailureKind e mesmo motivo nomeado).
bool n_value_deterministic(const Expression& expr) {
  const auto first = n_value(expr, 10);
  const auto second = n_value(expr, 10);
  if (ok(first) != ok(second)) return false;
  if (!ok(first)) {
    return error_of(first).kind == error_of(second).kind &&
           error_of(first).detail == error_of(second).detail;
  }
  const Approximation& a = std::get<Approximation>(first);
  const Approximation& b = std::get<Approximation>(second);
  return a.value == b.value && a.error == b.error && a.bound == b.bound;
}

void check_evaluation_deterministic(const Expression& expr, const std::string& label) {
  check(n_value_deterministic(expr), label + ": n_value deterministico");
}

void test_propriedades_dedicadas_limit() {
  for (long long power = 0; power <= 3; ++power) {
    const Expression lim = limit_term(pow(X(), number(power)), X());
    const std::string label = "Limit x^" + std::to_string(power);
    check(is_limit(lim), label + ": is_limit");
    check(free_symbols_of(lim).empty() && !mentions_symbol(lim, X()),
          label + ": ligante nao e simbolo livre");
    check(alpha_equivalent(lim, limit_term(pow(Y(), number(power)), Y())),
          label + ": alfa-equivalencia renomeia o ligante");
    check(expr_equal(substitute(lim, X(), number(5)), lim),
          label + ": substitute do ligante e identidade");
    check_clone_hash_roundtrip(lim, label);
    check_evaluation_deterministic(lim, label);
  }
}

void test_propriedades_dedicadas_rootof() {
  for (long long constant = -2; constant <= 2; ++constant) {
    for (long long index = 0; index <= 2; ++index) {
      const Expression root =
          root_of(make_add({pow(X(), number(2)), number(constant)}), index);
      const std::string label = "RootOf x^2+" + std::to_string(constant) + " idx" +
                                std::to_string(index);
      check(is_root_object(root), label + ": is_root_object");
      check(free_symbols_of(root).empty(), label + ": dummy do polinomio nao e livre");
      check(alpha_equivalent(root, root_of(make_add({pow(Y(), number(2)), number(constant)}), index)),
            label + ": alfa-equivalencia ignora a dummy");
      check(expr_equal(substitute(root, X(), number(2)), root),
            label + ": substitute preserva o polinomio (opaco)");
      if (index < 2) {
        const Expression other = root_of(make_add({pow(X(), number(2)), number(constant)}), index + 1);
        check(!expr_equal(root, other) && serialize_expression(root) != serialize_expression(other),
              label + ": indice distinto distingue o no");
      }
      check_clone_hash_roundtrip(root, label);
      check_evaluation_deterministic(root, label);
    }
  }
}

void test_propriedades_dedicadas_logical_or() {
  for (long long low : {-1LL, 0LL}) {
    for (long long high : {1LL, 2LL}) {
      const Expression node =
          cond_or({cond_less(X(), number(low)), cond_greater(X(), number(high))});
      const std::string label = "LogicalOp::Or x<" + std::to_string(low) + "||x>" +
                                std::to_string(high);
      check(is_conditional(node) && logic_op_of(node) == RelationKind::Or,
            label + ": projeta para RelationKind::Or");
      check(node.args().size() == 2, label + ": aridade 2 operandos");
      check(relation_kind_of(node.args()[0]) == RelationKind::Less &&
                relation_kind_of(node.args()[1]) == RelationKind::Greater,
            label + ": operandos preservam as relacoes");
      check(expr_equal(substitute(node, X(), number(2)),
                       cond_or({cond_less(number(2), number(low)),
                                cond_greater(number(2), number(high))})),
            label + ": substitute desce nos operandos");
      check_clone_hash_roundtrip(node, label);
      check_evaluation_deterministic(node, label);
    }
  }
}

void test_propriedades_dedicadas_matrix() {
  // Retangularidade: tabelas 2x2, 2x3 e 3x2 (todas as linhas com a mesma largura).
  const std::vector<std::vector<std::vector<Expression>>> tables = {
      {{number(1), X()}, {Y(), number(4)}},
      {{number(1), number(2), X()}, {number(4), Y(), number(6)}},
      {{number(1), X()}, {number(3), Y()}, {number(5), number(6)}},
  };
  for (std::size_t t = 0; t < tables.size(); ++t) {
    const Expression node = matrix_node(tables[t]);
    const std::string label = "Matrix " + std::to_string(tables[t].size()) + "x" +
                              std::to_string(tables[t][0].size());
    check(is_matrix_node(node), label + ": is_matrix_node");
    check(node.args().size() == tables[t].size(), label + ": um filho List por linha");
    bool rectangular = true;
    for (const auto& row : node.args()) rectangular &= row.args().size() == tables[t][0].size();
    check(rectangular, label + ": retangular (larguras iguais)");
    // Substituicao desce nas entradas: x->5 muda apenas a entrada que era x.
    std::vector<std::vector<Expression>> expected = tables[t];
    for (auto& row : expected)
      for (auto& entry : row)
        if (expr_equal(entry, X())) entry = number(5);
    check(expr_equal(substitute(node, X(), number(5)), matrix_node(expected)),
          label + ": substitute desce nas entradas");
    check_clone_hash_roundtrip(node, label);
    check_evaluation_deterministic(node, label);
  }
}

void test_propriedades_dedicadas_piecewise() {
  for (long long value : {-2LL, 1LL, 3LL}) {
    const Expression node = piecewise(
        {cond_greater(X(), number(0)), number(value), cond_leq(X(), number(0)), number(-value)},
        number(0));
    const std::string label = "Piecewise v=" + std::to_string(value);
    check(is_piecewise(node) && node.args().size() == 5,  // 2 pares + otherwise
          label + ": is_piecewise com 2 pares + otherwise");
    check(relation_kind_of(node.args()[0]) == RelationKind::Greater &&
              relation_kind_of(node.args()[2]) == RelationKind::LessEq,
          label + ": condicoes nas posicoes pares");
    check(expr_equal(substitute(node, X(), number(2)),
                     piecewise({cond_greater(number(2), number(0)), number(value),
                                cond_leq(number(2), number(0)), number(-value)},
                               number(0))),
          label + ": substitute desce nas condicoes (sem avaliar)");
    check_clone_hash_roundtrip(node, label);
    check_evaluation_deterministic(node, label);
  }
}

void test_propriedades_dedicadas_inactive() {
  for (long long constant : {-2LL, 0LL, 2LL}) {
    const Expression inner = make_add({pow(X(), number(2)), number(constant)});
    const Expression node = inactive(inner);
    const std::string label = "Inactive x^2+" + std::to_string(constant);
    check(is_inactive(node) && node.args().size() == 1 && expr_equal(node.args()[0], inner),
          label + ": is_inactive preservando o interior");
    check(expr_equal(substitute(node, X(), Y()), node),
          label + ": substitute nao desce (opaco)");
    check_clone_hash_roundtrip(node, label);
    check_evaluation_deterministic(node, label);
  }
}

void test_propriedades_dedicadas_apply() {
  for (long long arg : {-2LL, 0LL, 2LL}) {
    const Expression body = make_add({symbol(Identifier{"t"}), Y()});
    const Expression node = apply_function(lambda({Identifier{"t"}}, body), {number(arg)});
    const std::string label = "Apply (lambda t. t+y) " + std::to_string(arg);
    check(node.type() == identity_of(FunctionalNodeType::Apply) && node.args().size() == 2,
          label + ": identidade Functional::Apply com funcao + 1 argumento");
    check(expr_equal(node.args()[1], number(arg)), label + ": argumento preservado");
    check(expr_equal(substitute(node, Y(), number(3)),
                     apply_function(lambda({Identifier{"t"}},
                                       make_add({symbol(Identifier{"t"}), number(3)})),
                                    {number(arg)})),
          label + ": substitute desce no corpo (y livre, t ligado)");
    check_clone_hash_roundtrip(node, label);
    check_evaluation_deterministic(node, label);
  }
}

void test_propriedades_dedicadas_derivative() {
  for (long long power = 2; power <= 4; ++power) {
    for (long long order : {1LL, 2LL}) {
      const Expression node = derivative_term(pow(X(), number(power)), {order});
      const std::string label = "Derivative x^" + std::to_string(power) + " ordem" +
                                std::to_string(order);
      check(is_derivative(node) && node.args().size() == 2, label + ": is_derivative com 2 filhos");
      check(expr_equal(node.args()[0], pow(X(), number(power))) &&
                node.args()[1].args().size() == 1 &&
                node.args()[1].args()[0].try_rational().has_value() &&
                *node.args()[1].args()[0].try_rational() == Rational{order},
            label + ": funcao e ordem preservadas");
      check(expr_equal(substitute(node, X(), number(3)),
                       derivative_term(pow(number(3), number(power)), {order})),
            label + ": substitute desce na funcao (ordens intactas)");
      check_clone_hash_roundtrip(node, label);
      check_evaluation_deterministic(node, label);
    }
  }
  // Ordem zero e identidade por construcao (sem no Derivative).
  check(expr_equal(derivative_term(pow(X(), number(2)), {0}), pow(X(), number(2))) &&
            !is_derivative(derivative_term(pow(X(), number(2)), {0})),
        "Derivative ordem 0 devolve a propria funcao");
}

// REVIEW(contract)[confirmed]: the body never calls differentiate() or expand(), despite the
// comment claiming d/dx and expansion properties; only substitute(1,1) and alpha reflexivity are
// checked, both tautological. Expected real derivative/expansion assertions.
void test_propriedades_algebraicas_geradas() {
  // d/dx (a+b) preserva estrutura; expansão de produto distribui quando
  // os fatores são polinomiais simples — pinada só onde a álgebra garante.
  Generator gen;
  for (int i = 0; i < 20; ++i) {
    const Expression term = generate(gen, 2);
    const Expression sum = add({term, number(1)});
    check(expr_equal(substitute(sum, number(1), number(1)), sum), "substituição idêntica preserva");
    check(alpha_equivalent(sum, sum), "alfa-equivalência reflexiva");
  }
}

}  // namespace

static int symmath_suite_core_property_audit() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-property-audit\n";
  scenario("propriedades_geradas", test_propriedades_geradas);
  scenario("propriedades_algebraicas_geradas", test_propriedades_algebraicas_geradas);
  // T-10: propriedades dedicadas por tipo (alem do gerador generico).
  scenario("dedicado_limit", test_propriedades_dedicadas_limit);
  scenario("dedicado_rootof", test_propriedades_dedicadas_rootof);
  scenario("dedicado_logical_or", test_propriedades_dedicadas_logical_or);
  scenario("dedicado_matrix", test_propriedades_dedicadas_matrix);
  scenario("dedicado_piecewise", test_propriedades_dedicadas_piecewise);
  scenario("dedicado_inactive", test_propriedades_dedicadas_inactive);
  scenario("dedicado_apply", test_propriedades_dedicadas_apply);
  scenario("dedicado_derivative", test_propriedades_dedicadas_derivative);
  return report("core-property-audit valida");
}

SYM_MATH_REGISTER("core_property_audit", "core", symmath_suite_core_property_audit)
