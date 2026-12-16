// core_numbers — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_numbers_test.cpp: Integer arbitrário,
// Rational normalizado e Numeric aproximado. A torre inteira é EXATA até a fronteira opt-in
// de double (D7/D29) — inteiros/racionais comparam por igualdade estrutural SEM epsilon; toda
// tolerância numérica vem dos constexpr nomeados de tests/harness.hpp (M2). Regras:
// tests/CONVENTIONS.md.
#include "harness.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

using namespace symmath;
using namespace symmath::testing;

namespace {

// M2: tolerância MAIS estrita que tol_decimal exige constexpr nomeado + justificativa. Aqui o
// valor é ARGUMENTO da API (approximately_equal): pinamos que epsilon mínimo recusa a comparação.
constexpr double tol_recusada_apertada = 1e-20;   // abaixo do ulp de 0.1+0.2 vs 0.3 → deve recusar

// Aritmética inteira: −2^63 ainda cabe em long long; referências pequenas conferem à mão (M1).
void test_integer_aritmetica() {
  const Integer big{-9223372036854775807LL - 1};          // -2^63
  check(big.fits_long_long(), "-2^63 ainda cabe em long long");
  check((Integer{3} * Integer{4}) == Integer{12}, "multiplicação pequena exata");
  check(Integer{2}.pow(10) == Integer{1024}, "2^10 = 1024 confere com a referência");
  check(gcd(Integer{12}, Integer{18}) == Integer{6}, "MDC bate com aritmética local");
  check(gcd(Integer{0}, Integer{0}) == Integer{0}, "gcd(0,0)=0 declarado no contrato");
  check(Integer{-7}.abs() == Integer{7} && Integer{7}.sign() == 1, "abs/sign coerentes");
}

// Divisão: divmod trunc-zero; divisor zero e conversão estourada são RECUSAS por nome (A2/M3).
void test_integer_divisao() {
  const IntegerDivision result = Integer{17}.divmod(Integer{5});
  check(result.quotient == Integer{3} && result.remainder == Integer{2}, "divmod(17,5) → q=3, r=2");
  EXPECT_REJECT(Integer{1}.divmod(Integer{0}), "divisor zero é entrada inválida na fábrica");
  EXPECT_REJECT((Integer{9223372036854775807LL} * Integer{9223372036854775807LL}).to_long_long(),
                "conversão estourada LANÇA em vez de truncar");
  check(Integer::from_decimal("1208925819614629174706176").bit_length() > 64,
        "magnitude além de 64 bits (2^80) é representável");
}

// Ordem exata ALÉM da precisão de double; hash determinístico é contrato de mapa.
void test_integer_ordem() {
  const Integer minimum{-9223372036854775807LL - 1};
  check(minimum < Integer{9223372036854775807LL}, "ordem exata além da precisão de double (−2^63 < 2^63−1)");
  check(Integer{0}.is_zero() && !Integer{-1}.is_zero(), "zero reconhecível sem sinal falso");
  check((-Integer{5}) == Integer{-5}, "inversão de sinal é involutiva nos casos simples");
  check(hash_integer(Integer{42}) == hash_integer(Integer{42}), "hash determinístico (contrato de mapa)");
}

// Rational: gcd na construção (ponto único de normalização); ordem por multiplicação cruzada
// EXATA — frações vizinhas de 2^63±1 distinguíveis onde double colapsaria ambas em 1.0.
void test_racional_normalizacao() {
  const Rational half{2, 4};
  check(half.numerator() == Integer{1} && half.denominator() == Integer{2},
        "fração normalizada na construção (gcd aplicado)");
  check(Rational{1, 2} < Rational{2, 3}, "ordem por multiplicação cruzada EXATA");
  const Rational near_a{9223372036854775807LL, 9223372036854775807LL - 1};
  const Rational near_b{9223372036854775807LL - 1, 9223372036854775807LL};
  check(near_a > near_b, "frações próximas (2^63±1) distinguíveis — double colapsaria ambas em 1.0");
  check(Rational{}.is_zero() && Rational{3}.is_integer(), "zero padrão e teste de integralidade");
  check(igcd(Integer{12}, Integer{18}) == Integer{6}, "igcd disponível na borda de racionais");
}

// Numeric: honestidade binária mantida (0.1+0.2 ≠ 0.3); comparação exige tolerância EXPLÍCITA.
void test_numeric_aproximado() {
  const Numeric sum = Numeric{0.1} + Numeric{0.2};
  check(sum.value() != Numeric{0.3}.value(), "soma binária NÃO iguala 0.3 — honestidade mantida");
  check(sum.approximately_equal(Numeric{0.3}), "comparação exige tolerância explícita e funciona");
  check(!sum.approximately_equal(Numeric{0.3}, tol_recusada_apertada),
        "tolerância apertada recusa comparação frouxa");
  check(Numeric{}.is_zero() && !Numeric{std::numeric_limits<double>::infinity()}.is_finite(),
        "zero padrão e finitude são consultas do próprio tipo");
  check(Numeric{1.0 / 3.0}.to_string(4) == "0.3333", "to_string com precisão declarada");
}

// Ponte número→AST: literais exatos entram como Rational; payload recuperável por acessor.
void test_ponte_com_ast() {
  check_dump(number(3), "3", "inteiro como literal na árvore");
  check_dump(rational(1, 2), "1/2", "fração literal preservada na impressão");
  const Expression huge = number(Integer::from_decimal("1208925819614629174706176"));
  check(huge.type() == NodeType::Rational, "literal arbitrário entra como Rational exato");
  check(!format(huge).empty(), "formatação lida com magnitude fora de long long");
  check(estimate_footprint(huge) > estimate_footprint(number(7)),
        "literais grandes cobram o excedente no orçamento de memória");
  const Expression tree_number = rational(9223372036854775807LL, 3);
  check(tree_number.rational_value().denominator() == Integer{3},
        "payload racional recuperável sem pattern matching manual");
}

}  // namespace

static int symmath_suite_core_numbers() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-numbers\n";
  scenario("integer_aritmetica", test_integer_aritmetica);
  scenario("integer_divisao", test_integer_divisao);
  scenario("integer_ordem", test_integer_ordem);
  scenario("racional_normalizacao", test_racional_normalizacao);
  scenario("numeric_aproximado", test_numeric_aproximado);
  scenario("ponte_com_ast", test_ponte_com_ast);
  return report("core-numbers valida");
}

SYM_MATH_REGISTER("core_numbers", "core", symmath_suite_core_numbers)
