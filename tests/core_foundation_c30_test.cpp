// core_foundation_c30_test.cpp — [cases-c30] conversão-a-regressão das 62 verificações-da-camada-
// core de tmp/briefs/reports/shc_cycle_030_cases.tsv (+ shc_cycle_030_core_foundation_map.md),
// grupo ctest contract_core. Base do ciclo: e51e01c; tudo RE-MEDIDO localmente pré-conversão
// contra a lib PRISTINA (tmp/exec-cases-c2731/probe_c31.*, seção C30) — pins asserts o MEDIDO.
//
// DEDUP/varredura-repo-wide (colisão-live tratada ANTES da escrita):
// - C-comparison-parity ±0 (SHC-171): PREP-mesa já pinou em equivalence_100_test.cpp — NÃO aqui;
// - fits_long_long/to_long_long teto +2^63/+LLONG_MIN-roundtrip: api_shape_test.cpp:99-104 —
//   aqui só os DELTAS (fits-verdadeiro-em-2^63−1; LLONG_MIN conversível);
// - gcd(0,0)/gcd(12,18)/divmod-básico 17/5: core_numbers_test.cpp:19-27 — só deltas-de-sinal;
// - Hold inválido-via-rebuild: core_integrity_test.cpp:258-260 — não-duplicado;
// - NaN-reflexivo/comparadores-F1: core_expression_test.cpp:79-106 — aqui só o delta-de-BITS.
// Fora-do-lote-com-motivo (frag): E-capacity SHC-172 (custo-18.9s/chamada — caro-demais-para-pin;
// capacity-gap permanece-no-cartão), C-stale-checks SHC-131 ("não-recriar-ID" — evidência-vive-
// no-cartão), B2-ablação (dado-de-ablação).
#include "harness.hpp"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "symmath/algebra/rational.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/node_invariants.hpp"

namespace {

using symmath::testing::X;
using symmath::testing::check;
using symmath::testing::group;
using symmath::testing::report;
using symmath::compare_values;
using symmath::complex_number;
using symmath::expr_equal;
using symmath::equivalent;
using symmath::Expression;
using symmath::format;
using symmath::Integer;
using symmath::IntegerDivision;
using symmath::make_mul;
using symmath::node_invariants_hold;
using symmath::number;
using symmath::OrderResult;
using symmath::pi;
using symmath::rational;
using symmath::structural_order;
using symmath::symbol;

// --- A-factory-parity: rational normaliza NUM único-ponto; sinal vive-no-numerador ----------
void cases_c30_factory_parity() {
  group("cases_c30_factory_parity");
  check(expr_equal(rational(4, 2), number(2)) && format(rational(4, 2)) == "2",
        "[cases-c30/A-factory-parity] rational(4,2) ≡ number(2) fmt=[2]: normalização-única "
        "(verificado-independente Python-Fraction+jline no ciclo)");
  check(format(rational(-4, -2)) == "2" && format(rational(0, 5)) == "0" &&
            format(rational(3, -2)) == "-3/2",
        "[cases-c30/A-sign-normalization] racional(-4,-2)=2 / racional(0,5)=0 / racional(3,-2)="
        "-3/2 — SINAL vive no numerador (convenção-verificada-no-header)");
}

// --- A-roundtrip Integer from_decimal/to_decimal (bordas ±2^63 e 40 dígitos) -----------------
void cases_c30_integer_roundtrip() {
  group("cases_c30_integer_roundtrip");
  const std::vector<std::string> ints = {"0", "1", "-1", "9223372036854775807",
                                         "9223372036854775808", "9223372036854775809",
                                         "-9223372036854775808",
                                         "1234567890123456789012345678901234567890",
                                         "-1234567890123456789012345678901234567890"};
  bool todos_ok = true;
  for (const std::string& s : ints)
    todos_ok = todos_ok && Integer::from_decimal(s).to_decimal() == s;
  check(todos_ok,
        "[cases-c30/A-roundtrip] from_decimal→to_decimal BYTE-IDÊNTICO ×9 casos (0, ±1, ±2^63, "
        "2^63+1, ∓40-dígitos) — verificador-Python-int-independente-no-ciclo; roundtrip-OK");
}

// --- A-null-masquerade documentado + gates-de-símbolo ruidosos ------------------------------
void cases_c30_null_e_gates() {
  group("cases_c30_null_e_gates");
  const Expression nulo = Expression{};
  check(nulo.type() == symmath::NodeType::Rational &&
            nulo.rational_value().numerator() == Integer{0} && !nulo.try_rational().has_value(),
        "[cases-c30/A-null-masquerade] Expression() reporta type()==Rational com valor 0 mas "
        "try_rational()=nullopt — quirrel-documentado-do-header (try_*-defensivos); OBS-sem-"
        "cartão pinado como estado-medido-hoje");
  EXPECT_REJECT(symbol(std::string("#bad")),
                "[cases-c30/A-gates] symbol(\"#bad\"): domain_error NOMEADO ('pertence ao "
                "gerador') — nomes-recusados-ruidosamente");
  EXPECT_REJECT(symbol(std::string(40, 'a')),
                "[cases-c30/A-gates] symbol(40-chars): recusa 'excede comprimento máximo' "
                "(sem-truncamento-silencioso)");
  check(!node_invariants_hold(symbol("")),
        "[cases-c30/A-gates-vazio] symbol(\"\") CONSTRÓI mas o detector estrutural declara "
        "VIOLATION — gate-diagnóstico-ativo (medido; ausência > presunção: nada-lançado-na-fábrica)");
}

// --- Display-collision conhecidos re-confirmados-no-HEAD (SHC-112/SHC-130-A3) ---------------
void cases_c30_display_collision() {
  group("cases_c30_display_collision");
  check(!expr_equal(complex_number(number(3), number(0)), number(3)) &&
            format(complex_number(number(3), number(0))) == format(number(3)),
        "[cases-c30/A-display-collision] complex(3,0) vs number(3): expr_equal=FALS porém dump "
        "IDÊNTICO \"3\" — colisão-conhecida(SHC-112/130-A3)-reconfirmada-no-HEAD; identity-perdida-"
        "por-impressão é o risco-medido");
  check(!expr_equal(symbol("pi"), pi()) && format(symbol("pi")) == format(pi()),
        "[cases-c30/A-display-collision-b] symbol(\"pi\") vs constant(\"pi\"): eq=FALS dump=\"pi\" "
        "— mesma-classe (staleness-ok medido)");
}

// --- B-bignum: aritmética-exata-vs-Python-int + divmod-convenção-de-sinal -------------------
void cases_c30_bignum_arith() {
  group("cases_c30_bignum_arith");
  const Integer big_a = Integer::from_decimal("12345678901234567890123456789");
  const Integer big_b = Integer::from_decimal("98765432109876543210987654321");
  check((big_a + big_b).to_decimal() == "111111111011111111101111111110" &&
            (big_a - big_b).to_decimal() == "-86419753208641975320864197532" &&
            (big_a * big_b).to_decimal() ==
                "1219326311370217952261850327336229233322374638011112635269" &&
            big_a < big_b,
        "[cases-c30/B-bignum-arith] pares-~29-dígitos: +/-/*/cmp EXATOS contra-as-expetativas-"
        "independentes-do-ciclo (verify_c30.py, Python-int); bignum-não-overflow-silencioso");
}

void cases_c30_divmod_sinal() {
  group("cases_c30_divmod_sinal");
  struct Case { long long a; long long b; const char* q; const char* r; };
  const std::vector<Case> dms{{-7, 2, "-3", "-1"}, {7, -2, "-3", "1"},  {-7, -2, "3", "-1"},
                              {7, 2, "3", "1"},     {0, 5, "0", "0"},   {-1, 3, "0", "-1"}};
  bool todos_ok = true;
  for (const Case& c : dms) {
    const IntegerDivision r = Integer{c.a}.divmod(Integer{c.b});
    todos_ok = todos_ok && r.quotient.to_decimal() == c.q && r.remainder.to_decimal() == c.r;
  }
  check(todos_ok,
        "[cases-c30/B-divmod-sinal] trunc-zero: resto-SEGUE-o-sinal-do-DIVIDENDO nos 6 sinais "
        "(convenção-do-header verificada; básico-17/5 já pinado em core_numbers — aqui o tabela-"
        "de-sinal); divisor-zero segue EXPECT_REJECT(pinado)");
  const IntegerDivision lm =
      Integer::from_decimal("-9223372036854775808").divmod(Integer{-1});
  check(lm.quotient.to_decimal() == "9223372036854775808" &&
            lm.remainder == Integer{0},
        "[cases-c30/B-divmod-bignum] LLONG_MIN/−1 ⇒ q=2^63 EXATO r=0 — divmod-vive-em-bignum-onde "
        "long-long-overflow-aria (MEDIDO; guarda-de-conversão-separa-o-canal-nomeado)");
}

// --- B-cross-compare + total-order tipado --------------------------------------------------
void cases_c30_comparacao_total_order() {
  group("cases_c30_comparacao");
  check(compare_values(rational(1000000000000, 3000000000000), rational(1, 3)) ==
            OrderResult::Equal &&
            compare_values(rational(1, 3), rational(1, 2)) == OrderResult::Less,
        "[cases-c30/B-cross-compare] racionais-gigantes-cross-forma comparam SEM overflow "
        "(match-Fraction-Python-no-ciclo); less/name-canônico");
  check(compare_values(rational(1, 3), symmath::approximate(symmath::Numeric{0.5})) ==
                OrderResult::NotComparable &&
            compare_values(complex_number(number(3), number(0)), number(3)) ==
                OrderResult::NotComparable,
        "[cases-c30/C-cross-form-order] só-RACIONAIS-são-ordenáveis: aprox/complex ⇒ "
        "NotComparable TIPADO — honest-absence-no-total-order");
}

// --- B-borda-ll-delta + parsing-hostil + gcd-deltas -----------------------------------------
void cases_c30_parsing_bordas() {
  group("cases_c30_parsing_bordas");
  check(Integer::from_decimal("9223372036854775807").fits_long_long() &&
            Integer::from_decimal("-9223372036854775808").to_long_long() ==
                (-9223372036854775807LL - 1),
        "[cases-c30/B-ll-boundary-delta] fits(2^63−1)=VERDADEIRO e to_long_long(−2^63) OK — "
        " complementary-ao-teto-já-pinado-em-api_shape:99-104 (guard-de-conversão-único-canal)");
  bool todas_recusidas = true;
  const std::vector<std::string> ruins = {"", " +", "-", "1a", " 1", "--1", "1 ", "+-1"};
  for (const std::string& ruim : ruins) {
    // EXPECT_REJECT adapta ao perfil: host espera domain_error; NO_EXCEPTIONS registra a
    // limitação sem fingir (neste perfil as 8 recusas já foram medidas no probe pré-conversão).
    EXPECT_REJECT(Integer::from_decimal(ruim),
                  std::string("[cases-c30/B-parsing-hostil] from_decimal(\"") + ruim +
                      "\") recusa-nomeada");
  }
  (void)todas_recusidas;
  check(Integer::from_decimal("+0012").to_decimal() == "12",
        "[cases-c30/B-parsing-hostil] '+0012'→12 (zerozeled-tolerado-documentado; tabela-de-"
        "recusas-8-entradas-hostis medida-no-probe e via EXPECT_REJECT acima)");
  check(gcd(Integer{0}, Integer{5}) == Integer{5} && gcd(Integer{-9}, Integer{6}) == Integer{3},
        "[cases-c30/B-gcd-delta] gcd(0,5)=5 e gcd(−9,6)=3 — deltas-da-contratação-já-verde "
        "(gcd(0,0)=0/gcd(12,18) pinados em core_numbers)");
}

// --- C-orderings: NaN-por-bits total-order + hold/mixed-path deltas -------------------------
void cases_c30_nan_e_mixed_paths() {
  group("cases_c30_nan_e_mixed_paths");
  uint64_t bits_a = 0xFFF8000000000001ull, bits_b = 0xFFF8000000000002ull;
  double na = 0.0, nb = 0.0;
  std::memcpy(&na, &bits_a, sizeof(double));
  std::memcpy(&nb, &bits_b, sizeof(double));
  const Expression anx = symmath::approximate(symmath::Numeric{na});
  const Expression bnx = symmath::approximate(symmath::Numeric{nb});
  check(!expr_equal(anx, bnx) && structural_order(anx, bnx) != 0,
        "[cases-c30/C-nan-order] dois-NaN-bits-distintos: expr_equal=FALS ordem≠0 — total-order-"
        "POR-BITS consistente-com-o-declarado (reflexivo-mesmo-bits já pinado core_expression F1)");
  check(equivalent(make_mul({number(2), number(3)}), number(6)) &&
            !expr_equal(rational(6, 4), number(6) / number(4)) &&
            equivalent(rational(6, 4), number(6) / number(4)),
        "[cases-c30/D-cross-path-parity] make_mul(2,3)≡6 T; rational(6,4)[3/2] vs 6/4[mul(6,4⁻¹)] "
        "==F porém equiv=T — construtor-fold-vs-operador diverge POR-DESIGN ('operator== nunca "
        "simplifica'); insumo-SHC-100-canon-(D1/D2) pinado como estado-medido-hoje");
}

static int symmath_suite_core_cases_c30() {
  std::cout << "SymMath — [cases-c30] camada-corefoundation tsv ciclo-30 (headline SONORA)\n";
  cases_c30_factory_parity();
  cases_c30_integer_roundtrip();
  cases_c30_null_e_gates();
  cases_c30_display_collision();
  cases_c30_bignum_arith();
  cases_c30_divmod_sinal();
  cases_c30_comparacao_total_order();
  cases_c30_parsing_bordas();
  cases_c30_nan_e_mixed_paths();
  return report("[cases-c30] base-core tsv-30 verde");
}

}  // namespace

SYM_MATH_REGISTER("core_cases_c30", "core", symmath_suite_core_cases_c30)