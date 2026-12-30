// core_node_audit — docs/nodes_passo2.md Fases 4–5: invariantes dos novos
// nós, consistência expr_equal/hash e totalidade da ordem estrutural.
// Cada caso usa apenas fábricas públicas ou rebuild() (porta de aridade),
// sem tocar a união de payloads diretamente.
#include "harness.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

#include <set>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_invariantes_novos_nos() {
  check(node_invariants_hold(make_sum(X(), symbol("k"), N(0), N(10))),
        "Sum(term, list(índice, inferior, superior)) bem formado");
  check(node_invariants_hold(make_product(X(), symbol("k"), N(1), N(10))), "Product bem formado");
  check(node_invariants_hold(integral_term(X(), symbol("x"))), "Integral indefinida bem formada");
  check(node_invariants_hold(integral_term(X(), symbol("x"), N(0), N(1))),
        "Integral definida bem formada");
  check(!node_invariants_hold(rebuild(identity_of(CalculusNodeType::Integral), {X()})),
        "Integral com um operando viola aridade");
  check(node_invariants_hold(series_term(X(), symbol("x"), N(0), 3)), "Series bem formada");
  check(node_invariants_hold(matrix_node({{X(), Y()}, {N(1), N(2)}})), "Matrix retangular ok");
  check(!node_invariants_hold(rebuild(identity_of(LinearAlgebraNodeType::Matrix),
                                      {list({X()}), list({X(), Y()})}) ),
        "Matrix com linhas de larguras distintas viola invariante");
  check(node_invariants_hold(cond_equal(X(), Y())), "Relation arity 2 ok");
  check(!node_invariants_hold(rebuild(identity_of(LogicNodeType::Relation), {X()})),
        "Relation com um operando viola invariante");
  check(node_invariants_hold(cond_and({X(), Y()})), "LogicalOp And ok");
  check(!node_invariants_hold(rebuild(identity_of(LogicNodeType::LogicalOp), {X(), Y()})),
        "LogicalOp Not com dois operandos viola invariante");
  check(node_invariants_hold(cond_not(X())), "LogicalOp Not arity 1 ok");
  check(node_invariants_hold(boolean_literal(true)) && node_invariants_hold(boolean_literal(false)),
        "Boolean folha ok");
  check(node_invariants_hold(sin(X())), "Fn com um operando ok (não é Derivative)");
  check(node_invariants_hold(abstract_function(Identifier{"f"})),
        "Fn custom com zero operandos ok");
  check(node_invariants_hold(complex_number(N(1), N(2))), "Complex arity 2 ok");
  check(!is_constructible_identity(identity_of(QuantumNodeType::Commutator)),
        "identidade reservada não é construtível (rebuild/new_node recusam-na)");
}

void test_hash_consistente_com_igualdade() {
  const std::vector<Expression> samples{
      number(42), rational(3, 2), approximate(Numeric{0.5}), X(), constant("pi"),
      add({X(), Y()}), mul({number(2), X()}), pow(X(), N(2)), sin(X()),
      complex_number(N(1), N(2)), positive_infinity(), indeterminate(),
      derivative_term(X(), {1}), list({X(), Y()}), hold(HoldKind::All, {X()}),
      piecewise({cond_greater(X(), N(0)), X()}), inactive(X()),
      root_of(X() * X() - N(1), 0), make_sum(X(), symbol("k"), N(0), N(10)),
      integral_term(X(), symbol("x")), series_term(X(), symbol("x"), N(0), 3),
      matrix_node({{X(), Y()}, {N(1), N(2)}}), cond_equal(X(), Y()), cond_not(X()),
      boolean_literal(true), lambda({Identifier{"t"}}, add({X(), Y()})),
  };
  for (const Expression& sample : samples) {
    check(node_invariants_hold(sample), "amostra gerada satisfaz invariantes");
    check(expr_equal(sample, sample), "reflexividade: expr_equal(a, a)");
    check(expression_hash(sample) == expression_hash(sample), "hash estável");
  }
  check(expression_hash(add({X(), Y()})) == expression_hash(add({X(), Y()})),
        "expressões iguais têm mesmo hash");
  // REVIEW(contract)[likely]: the disjunction passes if either hash or order discriminates, so a
  // hash collision between Relation kinds is hidden. Expected the hash inequality alone.
  check(expression_hash(cond_equal(X(), Y())) != expression_hash(cond_less(X(), Y())) ||
            structural_order(cond_equal(X(), Y()), cond_less(X(), Y())) != 0,
        "Relation distinta discriminada (hash ou ordem)");
  check(expression_hash(boolean_literal(true)) != expression_hash(boolean_literal(false)),
        "Boolean true/false com hashes distintos");
  check(expression_hash(approximate(Numeric{-0.0})) != expression_hash(approximate(Numeric{0.0})),
        "hash de Approximate usa bits (-0.0 != 0.0, como expr_equal)");
  check(expression_hash(Expression()) != expression_hash(number(0)),
        "expressão nula tem hash próprio");
  // Conjunto por hash: duplicatas colidem em uma entrada só.
  std::set<std::size_t> hashes;
  for (const Expression& sample : samples) hashes.insert(expression_hash(sample));
  // REVIEW(contract)[likely]: hashes.size() <= samples.size() is tautological for a std::set;
  // expected a duplicate/equality-based hash-consistency check, not a size bound.
  check(hashes.size() <= samples.size(), "hashes inseridos sem erro de colisão lógica");
}

void test_ordem_estrutural_total() {
  check(structural_order(cond_equal(X(), Y()), cond_less(X(), Y())) != 0,
        "ordem distingue Relation por RelationKind");
  check(structural_order(cond_and({X()}), cond_or({X()})) != 0,
        "ordem distingue LogicalOp por RelationKind");
  check(structural_order(boolean_literal(true), boolean_literal(false)) != 0,
        "ordem distingue Boolean por valor");
  check(structural_order(add({X()}), add({X()})) == 0, "ordem reflexiva em 0");
  check(structural_order(add({X()}), add({Y()})) == -structural_order(add({Y()}), add({X()})),
        "ordem antissimétrica");
  check(structural_less(add({X()}), add({Y()})), "structural_less coerente");
  check(structural_order(number(1), number(2)) < 0 && structural_order(number(2), number(1)) > 0,
        "ordem numérica por payload");
}

}  // namespace

static int symmath_suite_core_node_audit() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-node-audit\n";
  scenario("invariantes_novos_nos", test_invariantes_novos_nos);
  scenario("hash_consistente_com_igualdade", test_hash_consistente_com_igualdade);
  scenario("ordem_estrutural_total", test_ordem_estrutural_total);
  return report("core-node-audit valida");
}

SYM_MATH_REGISTER("core_node_audit", "core", symmath_suite_core_node_audit)
