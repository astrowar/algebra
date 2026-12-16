// series_limits_c35_test.cpp — [cases-c35] conversão-a-regressão dos DELTAS do ciclo-35 (camada
// séries/convergência), tmp/briefs/reports/shc_cycle_035_cases.tsv (57 casos) + relatório-fonte.
// Padrão absorvido da série: f13e8eb ([cases-c34]) e 2d767b0 ([cases-c33]). Runner existente via
// SYM_MATH_REGISTER("series_limits_c35","calculus",…) — família ctest math_calculus.
//
// §7 ATIVA: TODO caso pinado re-medido pré-conversão contra lib PRISTINA (git archive HEAD | tar -x
// -C tmp/exec-cases-c35; probes repro_c35.cpp/repro35b.cpp) — pins asserts o MEDIDO. Desvios caught:
// (i) SER-EXPNEGSQ-integ e F(1/2)=4133/8960 JÁ-pinados em calculus_coverage_series_limits
// (:443-461 sercrossi) → aqui só o coeficiente-BRUTO o8 como delta-complementar; (ii) objetivo-de-infinito
// de limit() exige target explícito negative_infinity() (Expression()==0!) — medido-corrigido-pré-pin.
//
// HEADLINE-c35 honored: camada SONORA ⇒ pins são majoritariamente current-behavior-HONESTOS (não gap);
// zeros marcadores-esperado-falhar (nenhum cartão-da-zona aguarda arbitragem; reserva SHC-181+ intocada).
// Exceção-registrada (§5 do frag): SER-142-STALE NÃO-pinado — o próprio TSV declara card-aguardando-
// arbitragem/não-recriado; pin-shape-colidiria-com-a-mesa (mesma-raiz-do-stop-early-da-série).
#include "harness.hpp"

#include <string>
#include <vector>

#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression K() { return symbol("k"); }
Expression div_e(const Expression& a, const Expression& b) { return make_mul({a, pow(b, number(-1))}); }

std::string fmt(const Expression& e) { return e.is_null() ? std::string("<null>") : format(e); }

bool sersum_val_is(const SeriesSumOutcome& o, const char* texto_esperado) {
  return !o.value.is_null() && fmt(o.value) == texto_esperado &&
         o.status == SeriesSumStatus::ConvergedConditional;
}

// DELTAS-taylor pós-dedup (coeficientes sin/cos/exp/arctan/√(1+x)/geométrica já-pinados na base).
void test_taylor_deltas_post_dedup() {
  group("c35_taylor_deltas");
  const SeriesData polynomials = taylor(make_add({make_mul({number(2), X()}), number(-3),
                                                  pow(X(), number(2))}), X(), 4);
  check(!polynomials.expression.is_null() && polynomials.order == 4 &&
            fmt(polynomials.expression) == "add(-3,mul(2,x),pow(x,2),O(pow(x,4)))",
        "SER-POLY-o4: caminho-rápido-polinomial-exato por-construção (residual+estrutura exatos)");
  const SeriesData cosecante = taylor(div_e(number(1), sin(X())), X(), 5);
  check(fmt(cosecante.expression) == "add(pow(x,-1),mul(1/6,x),mul(7/360,pow(x,3)),O(pow(x,5)))",
        "SER-LAU-1-OV-SIN-o5: canal-Laurent csc x⁻¹+x/6+7x³/360 (sympy-independent no auditor)");
  EXPECT_REJECT(taylor(sin(X()), X(), -1), "ordem-negativa-recusa-nomeada");
}

void test_ausencias_serie_e_composicao() {
  group("c35_ausencias_serie_e_composicao");
  const SeriesData integral_polo = integrate_series(taylor(div_e(number(1), X()), X(), 4));
  check(integral_polo.expression.is_null(),
        "SER-INTEG-POLO-SIMPLES: polo-simples⇒log-fora-da-família-integrável (ausência-null nomeada, "
        "jamais série-plausível-fabricada)");
  const Expression composta = compose_series(taylor(sin(X()), X(), 5).expression,
                                             taylor(make_add({X(), pow(X(), number(2))}), X(), 4).expression);
  check(fmt(composta) == "add(add(add(x,pow(x,2)),mul(-1/6,pow(add(x,pow(x,2)),3))),O(pow(x,4)))",
        "SER-COMPOSE: ordem-mínima=min(5,4)=4-residual-na-base-composta u=x+x² (exato-a-partir-de-gr-X05)");
  const SeriesData bruta = taylor(exp(make_mul({number(-1), pow(X(), number(2))})), X(), 8);
  check(fmt(bruta.expression) == "add(1,mul(-1,pow(x,2)),mul(1/2,pow(x,4)),mul(-1/6,pow(x,6)),O(pow(x,8)))",
        "SER-EXPNEGSQ-o8 BRUTO 1−x²+x⁴/2−x⁶/6 (delta-complementar: INTEGRAL+F(1/2)=4133/8960 já-pinados "
        "em calculus_coverage_series_limits:443-461 — dedup respeitado)");
}

// DELTAS-series_sum pós-dedup (r=±1/±2/harmônica/p-series/no-band/cfrac/lower65/cap2049/split-set
// zero-coeff/kpoly-base-0 — todos já-pinados em calculus_coverage_series_limits; ver frag §dedup).
void test_sersum_deltas_bignum_e_band() {
  group("c35_sersum_deltas_bignum_e_band");
  const auto sessenta_tres = series_sum(pow(rational(63, 64), K()), K());
  check(sersum_val_is(sessenta_tres, "64"),
        "SS-r63/64→64 EXATO (fração-de-cauda-longa fecha-em-Q; conds=0 por-aritmética-literal)");
  const auto inicio_negativo = series_sum(pow(rational(1, 2), K()), K(), number(-64));
  check(sersum_val_is(inicio_negativo, "36893488147419103232") &&
            sersum_val_is(series_sum(make_mul({K(), pow(rational(1, 2), K())}), K(), number(2)), "3/2"),
        "SS-startNEG-64→2^65 bignum-exato na-borda-do-cap-local + kpoly-start2→3/2 (fórmulas r^s/(1−r))");
  const Expression base_nula_exp_neg = pow(number(0), make_mul({number(-1), K()}));
  const auto zero_negativo = series_sum(base_nula_exp_neg, K());
  check(zero_negativo.value.is_null() &&
            zero_negativo.status == SeriesSumStatus::RefusedOutOfFamily &&
            zero_negativo.failure == FailureKind::InvalidArgument,
        "SS-BASE-ZERO-NEG-EXPO Σ0^(−k): InvalidArgument nomeado (0⁰-indeterminado-construção-fora)");
}

void test_sersum_hipotese_consome_e_limit_descarta() {
  group("c35_assimetria_hipoteses_sersum_x_limit");
  // LADO-A medido: series_sum CONSOME hipóteses do chamador — band-viaja-em-conditions.
  const Expression a = symbol("a");
  const Assumptions banda{less(a, number(1)), greater(a, number(-1))};
  const auto com_band = series_sum(make_mul({a, pow(a, K())}), K(), number(0), banda);
  check(com_band.status == SeriesSumStatus::ConvergedConditional && com_band.conditions.size() == 2 &&
            fmt(com_band.value) == "mul(a,pow(add(1,mul(-1,a)),-1))",
        "SS-SYMBOL-RATIO-BAND: Σa·a^k COM band publica a/(1−a) com AS-2-condições-viagando (DEC-32(ii))");
  const auto sem_band = series_sum(make_mul({a, pow(a, K())}), K(), number(0));
  check(sem_band.value.is_null() && sem_band.status == SeriesSumStatus::ConvergedConditional,
        "controle: MESMA-série SEM band ⇒ ausência-nomeada (hipótese-exigida; policy-atual pinada)");
  // LADO-B medido: limit() DESCARTA-assunções-na-porta (src/calculus/limit.cpp:117 parâmetro-sem-nome;
  // resultados IDÊNTICOS com-e-sem-band — GAP-informacional registrado-no-frag §gaps para o gate-central
  // cluster-definedade#1 quando o dono arbitrar DEC-55; NENHUM marcador-aqui: gap-futuro-etiquetado).
  const Expression alvo = sin(make_mul({a, X()}));
  const LimitResult sem = limit(div_e(alvo, X()), limit_point(X(), number(0)));
  const LimitResult com = limit(div_e(alvo, X()), limit_point(X(), number(0)), banda);
  check(sem.status == LimitStatus::Exists && com.status == LimitStatus::Exists &&
            fmt(sem.value) == fmt(com.value) && fmt(sem.value) == "a",
        "ASSIMETRIA-MEDIDA: sen(a·x)/x→a SAME-com-e-sem-band em limit() (hipótese-descartada-na-porta)");
}

// LIMITES-c35: Exists-verificados vs verificadores independentes (mpmath dps60 no auditor) + recusas-honestas.
void test_limites_exists_verificados() {
  group("c35_limites_exists_verificados");
  const auto expoencial_zero = limit(div_e(make_add({exp(make_mul({number(2), X()})), number(-1)}),
                                          make_mul({number(3), X()})), limit_point(X(), number(0)));
  const auto cancelling = limit(div_e(make_add({exp(make_mul({number(3), X()})), number(-1), X()}), X()),
                                limit_point(X(), number(0)));
  check(expoencial_zero.status == LimitStatus::Exists && fmt(expoencial_zero.value) == "2/3" &&
            cancelling.status == LimitStatus::Exists && fmt(cancelling.value) == "4",
        "CPL-09 deltas: (e^{2x}−1)/3x→2/3 e (e^{3x}−1+x)/x→4 (GLD-01 geral≡fast-path concordam, B3-paridade)");
  const auto coincidente = limit(make_add({div_e(number(1), X()),
      make_mul({number(-2), div_e(number(1), make_add({sin(X()), X()}))})}), limit_point(X(), number(0)));
  const auto curvatura = limit(make_add({div_e(number(1), X()),
      make_mul({number(-1), div_e(number(1), make_add({X(), pow(X(), number(2))}))})}), limit_point(X(), number(0)));
  check(coincidente.status == LimitStatus::Exists && fmt(coincidente.value) == "0" &&
            curvatura.status == LimitStatus::Exists && fmt(curvatura.value) == "1",
        "CPL-10: multidimensional-boundary 1/x−2/(sin x+x)→0 e 1/x−1/(x+x²)→1 (fronteiras-coincidem)");
  Direction abaixo{};
  abaixo.kind = DirectionKind::FromBelow;
  const auto raiz_lateral = limit(sqrt(X()), limit_point(X(), number(0), abaixo));
  check(raiz_lateral.status == LimitStatus::Exists && fmt(raiz_lateral.value) == "0",
        "LIM-DEC10 FromBelow √x@0→0 (convenção-temporária-registrada-NÃO-defeito; header limit.hpp:70+)");
}

void test_limites_recusas_e_def_inf() {
  group("c35_limites_recusas_e_def_inf");
  const auto divergente_positivo = limit(div_e(sin(X()), pow(X(), number(3))), limit_point(X(), number(0)));
  const auto irracional_em_2 = limit(div_e(sin(X()), X()), limit_point(X(), number(2)));
  check(divergente_positivo.status == LimitStatus::Unknown && divergente_positivo.value.is_null() &&
            irracional_em_2.status == LimitStatus::Unknown && irracional_em_2.value.is_null(),
        "recusas-divergente-honestas: sen x/x³→±∞-lateral-NUNCA-publicado (unknown/null, failure=none) "
        "e sen x/x@2-irracional-unknown (sem-palpite-sin2/2)");
  const auto guard_fails = limit(make_add({div_e(number(2), make_add({X(), number(-1)})),
      make_mul({number(-1), div_e(number(1), make_add({X(), number(-1)}))})}), limit_point(X(), number(1)));
  const auto oscilante = limit(sin(div_e(number(1), X())), limit_point(X(), number(0)));
  check(guard_fails.status == LimitStatus::DoesNotExist && guard_fails.value.is_null() &&
            oscilante.status == LimitStatus::Bounded && oscilante.value.is_null(),
        "CPL-10-guard-fails two-sided-DoesNotExist + OSC sin(1/x)-Bounded-not-resolved (restrição-sintática)");
  const auto cauda_exponencial = limit(exp(make_mul({number(-1), X()})), limit_point(X(), negative_infinity()));
  const auto cauda_arctan = limit(arctan(X()), limit_point(X(), negative_infinity()));
  check(cauda_exponencial.status == LimitStatus::Exists && fmt(cauda_exponencial.value) == "+infinity" &&
            cauda_arctan.status == LimitStatus::Exists && fmt(cauda_arctan.value) == "mul(-1/2,pi)",
        "DEF-INF: e^(−x)@−∞→+∞ (slope·direction matematicamente-correto) e arctan@−∞→−π/2-form "
        "(DEC-34R1 ramo-principal-Unconditional-real; inconformidade-zero-com-card)");
}

}  // namespace

static int symmath_suite_series_limits_c35() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — suite series-limits-c35\n";
  test_taylor_deltas_post_dedup();
  test_ausencias_serie_e_composicao();
  test_sersum_deltas_bignum_e_band();
  test_sersum_hipotese_consome_e_limit_descarta();
  test_limites_exists_verificados();
  test_limites_recusas_e_def_inf();
  return report("series-limits c35 valido");
}

SYM_MATH_REGISTER("series_limits_c35", "calculus", symmath_suite_series_limits_c35)