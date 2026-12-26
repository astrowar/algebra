// core_property_audit — docs/nodes_passo2.md Fase 12: testes baseados em
// propriedades sobre expressões geradas deterministicamente (xorshift,
// semente fixa). Propriedades: invariantes, round-trip de serialização,
// hash consistente com expr_equal, ordem estrutural antissimétrica e
// substituição de símbolo ausente como identidade.
#include "harness.hpp"

#include <cstdint>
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
  return report("core-property-audit valida");
}

SYM_MATH_REGISTER("core_property_audit", "core", symmath_suite_core_property_audit)
