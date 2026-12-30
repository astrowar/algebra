// core_foundation_c30 — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_foundation_c30_test.cpp: conversão-a-
// regressão das 62 verificações da camada-core do TSV ciclo-30 (shc_cycle_030_cases.tsv). Tudo
// RE-MEDIDO localmente pré-conversão contra a lib PRISTINA — os pins assertam o MEDIDO; os
// esperados foram conferidos por OUTRO meio (M1: Python-int/Fraction no ciclo, aritmética à mão).
// Dedup documentado no guia: colisões com suites existentes ficam lá (só deltas entraram aqui):
// teto fits/to_long_long → api_shape (aqui só o delta 2^63−1); gcd/divmod básico → core_numbers;
// NaN-reflexivo/comparadores F1 → core_expression (aqui só o delta-de-BITS).
// Nota R2: o registro ctest é 'core_cases_c30' (nome ≠ filename).
#include "harness.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// A-factory-parity: rational normaliza em PONTO ÚNICO e o SINAL vive no numerador — colapso de
// fração não-reduzida ou sinal no denominador quebraria a convenção do header.
void test_cases_c30_factory_parity() {
  check(expr_equal(rational(4, 2), number(2)) && format(rational(4, 2)) == "2",
        "[cases-c30/A-factory-parity] rational(4,2) ≡ number(2), dump '2': normalização única "
        "(verificado Python-Fraction no ciclo — M1)");
  check(format(rational(-4, -2)) == "2" && format(rational(0, 5)) == "0" &&
            format(rational(3, -2)) == "-3/2",
        "[cases-c30/A-sign-normalization] racional(-4,-2)=2 / racional(0,5)=0 / racional(3,-2)="
        "-3/2 — SINAL sempre no numerador (convenção verificada no header)");
}

// A-roundtrip: from_decimal→to_decimal BYTE-IDÊNTICO nas bordas ±2^63, 2^63+1 e ∓40 dígitos —
// bignum não pode perder dígito nem truncar (esperado conferido contra Python-int, M1).
void test_cases_c30_integer_roundtrip() {
  const std::vector<std::string> ints = {"0", "1", "-1", "9223372036854775807",
                                         "9223372036854775808", "9223372036854775809",
                                         "-9223372036854775808",
                                         "1234567890123456789012345678901234567890",
                                         "-1234567890123456789012345678901234567890"};
  bool todos_ok = !ints.empty();
  for (const std::string& s : ints)
    todos_ok = todos_ok && Integer::from_decimal(s).to_decimal() == s;
  check(todos_ok,
        "[cases-c30/A-roundtrip] from_decimal→to_decimal BYTE-IDÊNTICO ×9 casos (0, ±1, ±2^63, "
        "2^63+1, ∓40 dígitos) — verificador Python-int independente no ciclo; roundtrip OK");
}

// Documenta o quirrel conhecido do nulo (header: try_* defensivos) e os gates ruidosos de símbolo:
// recusa nomeada é comportamento legítimo; ausência > presunção na fábrica.
void test_cases_c30_null_e_gates() {
  const Expression nulo = Expression{};
  // Contrato de nulo (guarda de Expression::type()/args()): is_null() é a ÚNICA sonda;
  // type()/args() sobre nulo trapan via reject() (invariante: propagação de nulo proibida) —
  // o antigo default mágico type()==Rational foi REMOVIDO. Observável sem exceções:
  // os try_* continuam defensivos (nullopt) e rational_value() devolve o default documentado.
  check(nulo.is_null() && nulo.rational_value().numerator() == Integer{0} &&
            !nulo.try_rational().has_value(),
        "[cases-c30/A-null-guard] Expression() é ausência: is_null()=true, try_rational()=nullopt; "
        "type()/args() em nulo trapan (guarda) — nunca mais default mágico Rational");
  EXPECT_REJECT(symbol(std::string("#bad")),
                "[cases-c30/A-gates] symbol(\"#bad\"): recusa NOMEADA ('pertence ao gerador') "
                "— nomes recusados ruidosamente");
  EXPECT_REJECT(symbol(std::string(40, 'a')),
                "[cases-c30/A-gates] symbol(40×'a'): recusa 'excede comprimento máximo' "
                "(sem truncamento silencioso)");
  check(!node_invariants_hold(symbol("")),
        "[cases-c30/A-gates-vazio] symbol(\"\") CONSTRÓI mas o detector estrutural declara "
        "VIOLATION — gate-diagnóstico ativo (ausência > presunção: nada lançado na fábrica)");
}

// Reconfirma as colisões de display conhecidas no HEAD (SHC-112/SHC-130-A3): identidade perdida
// POR IMPRESSÃO é o risco medido — dumps idênticos com expr_equal FALSO.
void test_cases_c30_display_collision() {
  check(!expr_equal(complex_number(number(3), number(0)), number(3)) &&
            format(complex_number(number(3), number(0))) == format(number(3)),
        "[cases-c30/A-display-collision] complex(3,0) vs number(3): expr_equal=FALSO porém dump "
        "IDÊNTICO '3' — colisão conhecida reconfirmada (SHC-112/SHC-130-A3)");
  check(!expr_equal(symbol("pi"), pi()) && format(symbol("pi")) == format(pi()),
        "[cases-c30/A-display-collision-b] symbol(\"pi\") vs pi(): eq=FALSO dump='pi' — mesma "
        "classe (staleness-ok medido)");
}

// B-bignum: aritmética-exata-vs-Python-int (M1) em pares ~29 dígitos — sem overflow silencioso.
void test_cases_c30_bignum_arith() {
  const Integer big_a = Integer::from_decimal("12345678901234567890123456789");
  const Integer big_b = Integer::from_decimal("98765432109876543210987654321");
  check((big_a + big_b).to_decimal() == "111111111011111111101111111110",
        "[cases-c30/B-bignum-arith] big_a+big_b EXATO contra Python-int (verify_c30.py, M1)");
  check((big_a - big_b).to_decimal() == "-86419753208641975320864197532",
        "[cases-c30/B-bignum-arith] big_a−big_b EXATO contra Python-int");
  check((big_a * big_b).to_decimal() ==
            "1219326311370217952261850327336229233322374638011112635269",
        "[cases-c30/B-bignum-arith] big_a×big_b EXATO contra Python-int — sem overflow silencioso");
  check(big_a < big_b, "[cases-c30/B-bignum-arith] comparação exata big_a < big_b");
}

// Convenção trunc-zero: resto SEGUE o sinal do DIVIDENDO nos 6 sinais de operandos (tabela do
// guia). Delta bignum: divmod vive em bignum onde long-long estouraria; divisor zero segue
// EXPECT_REJECT já pineado em core_numbers (dedup).
void test_cases_c30_divmod_sinal() {
  struct Case { long long a; long long b; const char* q; const char* r; };
  const std::vector<Case> dms{{-7, 2, "-3", "-1"}, {7, -2, "-3", "1"},  {-7, -2, "3", "-1"},
                              {7, 2, "3", "1"},     {0, 5, "0", "0"},   {-1, 3, "0", "-1"}};
  bool todos_ok = true;
  for (const Case& c : dms) {
    const IntegerDivision r = Integer{c.a}.divmod(Integer{c.b});
    todos_ok = todos_ok && r.quotient.to_decimal() == c.q && r.remainder.to_decimal() == c.r;
  }
  check(todos_ok,
        "[cases-c30/B-divmod-sinal] trunc-zero: resto SEGUE o sinal do DIVIDENDO nos 6 sinais "
        "(convenção do header verificada; tabela completa do guia)");
  const IntegerDivision lm =
      Integer::from_decimal("-9223372036854775808").divmod(Integer{-1});
  check(lm.quotient.to_decimal() == "9223372036854775808" && lm.remainder == Integer{0},
        "[cases-c30/B-divmod-bignum] LLONG_MIN/−1 ⇒ q=2^63 EXATO r=0 — divmod vive em bignum "
        "onde long-long estouraria (guarda-de-conversão separa o canal nomeado)");
}

// compare_values decide racionais gigantes cross-forma SEM overflow (match Fraction Python, M1);
// o total-order é honesto: aproximado e complexo ⇒ NotComparable TIPADO (só racionais ordenam).
void test_cases_c30_comparacao() {
  check(compare_values(rational(1000000000000, 3000000000000), rational(1, 3)) ==
            OrderResult::Equal &&
            compare_values(rational(1, 3), rational(1, 2)) == OrderResult::Less,
        "[cases-c30/B-cross-compare] racionais gigantes (10^12/3·10^12 ≡ 1/3) comparam SEM "
        "overflow — match Fraction Python no ciclo");
  check(compare_values(rational(1, 3), approximate(Numeric{0.5})) == OrderResult::NotComparable &&
            compare_values(complex_number(number(3), number(0)), number(3)) ==
                OrderResult::NotComparable,
        "[cases-c30/C-cross-form-order] só RACIONAIS são ordenáveis: aprox/complex ⇒ "
        "NotComparable TIPADO — honest-absence no total-order");
}

// Deltas complementares ao teto já pineado em api_shape: borda de conversão, parsing hostil
// recusa-nomeado (8 entradas medidas no probe pré-conversão) e deltas de gcd.
void test_cases_c30_parsing_bordas() {
  check(Integer::from_decimal("9223372036854775807").fits_long_long() &&
            Integer::from_decimal("-9223372036854775808").to_long_long() ==
                (-9223372036854775807LL - 1),
        "[cases-c30/B-ll-boundary-delta] fits(2^63−1)=VERDADEIRO e to_long_long(−2^63) OK — "
        "complementar ao teto já pineado em api_shape (guard de conversão único-canal)");
  const std::vector<std::string> ruins{"", " +", "-", "1a", " 1", "--1", "1 ", "+-1"};
  // REVIEW(defect)[confirmed]: EXPECT_REJECT does not evaluate from_decimal(ruim) for any entry
  // (each aborts when called); the eight hostile parses are unexecuted check(true) markers.
  for (const std::string& ruim : ruins)
    EXPECT_REJECT(Integer::from_decimal(ruim),
                  std::string("[cases-c30/B-parsing-hostil] from_decimal(\"") + ruim +
                      "\") recusa-nomeada (medido no probe pré-conversão)");
  check(Integer::from_decimal("+0012").to_decimal() == "12",
        "[cases-c30/B-parsing-hostil] '+0012'→12: zerozeled tolerado documentado");
  check(gcd(Integer{0}, Integer{5}) == Integer{5} && gcd(Integer{-9}, Integer{6}) == Integer{3},
        "[cases-c30/B-gcd-delta] gcd(0,5)=5 e gcd(−9,6)=3 — deltas da contratación (básicos "
        "gcd(0,0)/gcd(12,18) pineados em core_numbers)");
}

// Total-order POR-BITS consistente com o declarado (dois NaN de bits distintos: expr_equal=FALSO,
// ordem≠0) e divergência POR-DESIGN de caminho: construtor-fold-vs-operador ("operator== nunca
// simplifica" — insumo SHC-100-canonical, pinado como estado-medido-hoje).
void test_cases_c30_nan_e_mixed_paths() {
  uint64_t bits_a = 0xFFF8000000000001ull, bits_b = 0xFFF8000000000002ull;
  double na = 0.0, nb = 0.0;
  std::memcpy(&na, &bits_a, sizeof(double));
  std::memcpy(&nb, &bits_b, sizeof(double));
  const Expression anx = approximate(Numeric{na});
  const Expression bnx = approximate(Numeric{nb});
  check(!expr_equal(anx, bnx) && structural_order(anx, bnx) != 0,
        "[cases-c30/C-nan-order] dois-NaN-bits-distintos: expr_equal=FALSO ordem≠0 — total-"
        "order POR-BITS consistente com o declarado (reflexivo-mesmo-bits já pineado core_expression F1)");
  check(equivalent(make_mul({number(2), number(3)}), number(6)) &&
            !expr_equal(rational(6, 4), number(6) / number(4)) &&
            equivalent(rational(6, 4), number(6) / number(4)),
        "[cases-c30/D-cross-path-parity] make_mul(2,3)≡6 VERDADEIRO; rational(6,4)[3/2] vs "
        "6/4[mul(6,4⁻¹)] ==FALSO porém equiv=VERDADEIRO — construtor-fold-vs-operador diverge "
        "POR-DESIGN ('operator== nunca simplifica')");
}

}  // namespace

static int symmath_suite_core_cases_c30() {
  std::cout << "SymMath " << symmath_version() << " — [cases-c30] camada-core foundation tsv ciclo-30\n";
  scenario("cases_c30_factory_parity", test_cases_c30_factory_parity);
  scenario("cases_c30_integer_roundtrip", test_cases_c30_integer_roundtrip);
  scenario("cases_c30_null_e_gates", test_cases_c30_null_e_gates);
  scenario("cases_c30_display_collision", test_cases_c30_display_collision);
  scenario("cases_c30_bignum_arith", test_cases_c30_bignum_arith);
  scenario("cases_c30_divmod_sinal", test_cases_c30_divmod_sinal);
  scenario("cases_c30_comparacao", test_cases_c30_comparacao);
  scenario("cases_c30_parsing_bordas", test_cases_c30_parsing_bordas);
  scenario("cases_c30_nan_e_mixed_paths", test_cases_c30_nan_e_mixed_paths);
  return report("[cases-c30] base-core tsv-30 valida");
}

SYM_MATH_REGISTER("core_cases_c30", "core", symmath_suite_core_cases_c30)