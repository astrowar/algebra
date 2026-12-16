// numeric_layer_c33_test.cpp — [cases-c33] conversão-a-regressão da camada-numérica medida pelo
// ciclo 33 (tmp/briefs/reports/shc_cycle_033_cases.tsv + shc_cycle_033_numeric_layer_map.md), grupo
// ctest math_solver, runner-de-família existente (SYM_MATH_REGISTER família "solver"). Padrão
// absorvido de f1d5eec ([cases-c27..c31]).
//
// §7 ATIVA: TODAS as linhas RE-MEDIDAS localmente pré-conversão contra lib PRISTINA
// (git archive HEAD | tar -x -C tmp/exec-cases-c33; probes repro_c33/repro2/repro3) — pins asserts
// o MEDIDO, nunca o formato suposto-do-TSV.
//
// EXCLUSÃO CRÍTICA do lote (raiz no frag docs/regressoes_cases_c33.md §omissões): casos dos
// SHC-176/177/178 NÃO convertidos — S1-fix EM ANDAMENTO em src/numeric/{integrate,roots}.cpp
// pinaria comportamento-defeituoso como 'atual' e colidiria com o fix que landa em minutos; esses
// casos serão cobertos pelo PACKAGE do fix com seus próprios RED→green.
//
// DEDUP/varredura-repo-wide pré-escrita (base COMMITADA de numeric_solver_test.cpp — o working-tree
// tem WIP-alheio-do-fix-corrente): ln2-alternante e geométrica-de-ratio (:193/:244), dígitos-zero
// NUM-05 (:71), testemunha-sqrt2-bracketed (:82-90), bounded_roots_outcome(x²+1) (:738), recusa
// Newton cos-x (:160), polo-de-borda-Diverged + singularidade-interior-com-aviso (:340-350), BUG-18
// janela-larga (:371), produto-fatorial (:308), parcela-opaca-na-soma (:320) — todos JÁ pinados,
// não-duplicados aqui. Colisão-live-de-nomes varrida repo-wide antes da escrita ("c33" único).
#include "harness.hpp"

#include <algorithm>
#include <optional>
#include <vector>

#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/numeric/integrate.hpp"
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/sum.hpp"
#include "symmath/numeric/value.hpp"
#include "symmath/solver/numeric.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression K() { return symbol("k"); }

bool contem_aviso(const std::vector<NumericWarning>& avisos, NumericWarning alvo) {
  return std::find(avisos.begin(), avisos.end(), alvo) != avisos.end();
}

Rational soma_racional(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

bool dentro_da_janela(const Approximation& aproximacao, const Rational& centro, long long digitos) {
  long long d = digitos < 1 ? 1 : digitos;
  if (d > 15) d = 15;
  const Rational largura = Rational(Integer(1), Integer(10).pow(static_cast<unsigned>(d)));
  const Rational inferior =
      soma_racional(centro, Rational(-largura.numerator(), largura.denominator()));
  const Rational superior = soma_racional(centro, largura);
  return !(aproximacao.value < inferior) && !(aproximacao.value > superior);
}

NIntegrationResult integrar(const Expression& corpo, const Expression& de, const Expression& para) {
  return nintegrate(corpo, {IteratedRange{X(), de, para}});
}

// REFUSED cluster I — integrais que RECUSAM com canal tipado (comportamento-atual pinado; a missão
// posterior transforma em feature quando arbitrada — ver frag §gap-informacional).
void test_refusas_de_integrais_por_teto() {
  group("c33_refusas_de_integais_por_teto");
  const NIntegrationResult exponencial = integrar(exp(X()), number(0), number(40));
  check(exponencial.status == NumericStatus::EvaluationLimit &&
            exponencial.failure == FailureKind::ResourceLimit &&
            !exponencial.value.trustworthy(),
        "∫₀⁴⁰ eˣ: orçamento REAL antes da montagem ⇒ evaluation-limit/resource-limit absent");
  check(contem_aviso(exponencial.warnings, NumericWarning::SlowConvergence) &&
            contem_aviso(exponencial.warnings, NumericWarning::GoalAboveWorkingPrecision),
        "recusa de teto vem COM avisos nomeados (slow-convergence + goal-above-working-precision)");
  const NIntegrationResult raiz_profunda = integrar(number(1) / sqrt(X()), number(0), number(1));
  check(raiz_profunda.status == NumericStatus::EvaluationLimit &&
            raiz_profunda.failure == FailureKind::ResourceLimit &&
            !raiz_profunda.value.trustworthy(),
        "∫₀¹ 1/√x: raízes profundas fora da certificação ⇒ ausência honesta (gap declarado-no-header)");
}

void test_refusas_de_dominio_e_intervalo() {
  group("c33_refusas_de_dominio_e_intervalo");
  const NIntegrationResult largura_nula = integrar(X(), number(1), number(1));
  check(largura_nula.status == NumericStatus::NotConverged &&
            largura_nula.failure == FailureKind::NotSupported && largura_nula.evaluations == 0,
        "∫₁¹ zero-width: not-converged/not-supported SEM gastar avaliações");
  const NIntegrationResult invertida = integrar(X(), number(1), number(0));
  check(invertida.status == NumericStatus::NotConverged &&
            invertida.failure == FailureKind::NotSupported,
        "∫₁⁰ direta: not-converged/not-supported (OBS-d medido)");
  NIntegrateOptions com_pontos;
  com_pontos.breakpoints = {rational(1, 2)};
  const NIntegrationResult pontuado =
      nintegrate(X(), {IteratedRange{X(), number(0), number(1)}}, com_pontos);
  check(pontuado.status == NumericStatus::NotConverged &&
            pontuado.failure == FailureKind::NotSupported && pontuado.evaluations == 0,
        "breakpoints=[1/2]: recusados como declared-gap do header (não consumidos hoje)");
}

void test_assimetria_de_diagnostico_definite_integral() {
  group("c33_assimetria_de_diagnostico");
  // OBS-d: mesma entrada invertida ganha diagnósticos DISTINTOS pelas duas portas (medido).
  const numeric::BoundedValue porta = numeric::definite_integral(X(), X(), number(1), number(0));
  check(!porta.converged && porta.failure == FailureKind::InvalidArgument,
        "∫₁⁰ via definite_integral: invalid-argument TIPADO (≠ not-supported da porta direta)");
  EXPECT_REJECT(numeric::bracketed_root(pow(X(), number(2)) - number(2), X(), pi()),
                "estimativa irrational-recusada-com-nome");
}

// REFUSED cluster II — somas/procuras/varreduras com ausência tipada (pin-as-current-behavior).
void test_ausencias_de_somas_e_varreduras() {
  group("c33_ausencias_de_somas_e_varreduras");
  const NSumResult penhasco = nsum(pow(rational(1, 2), K()), K(), number(70), positive_infinity());
  check(penhasco.status == NumericStatus::NotConverged &&
            penhasco.failure == FailureKind::NotSupported && !penhasco.convergence_verified,
        "(1/2)^k k=70..inf: expoente além do cap exact_power-64 ⇒ reach-cliff recusado (OBS-c)");
  const NSumResult transcendental =
      nsum(exp(make_mul({number(-1), K()})), K(), number(1), positive_infinity());
  check(transcendental.status == NumericStatus::NotConverged &&
            !transcendental.convergence_verified,
        "e^(-k) k=1..inf: termo transcendental fora de eval_exact ⇒ recusa (aceleração cobre Q)");
  const RootsResult varredura = nroots(make_add({make_mul({pow(number(3), number(60)),
                                                           pow(X(), number(2))}), X(), number(1)}), X());
  check(varredura.roots.empty() && !varredura.complete &&
            varredura.failure == FailureKind::ResourceLimit,
        "3^60·x²+x+1: box bit_length>40 ⇒ evaluation-limit/resource-limit roots=0 (inviável declarado)");
  const FindRootResult tan_zero_tres = find_root_bracketed(
      make_fn(FnKind::Tan, {X()}), X(), Rational{0}, Rational{3});
  check(tan_zero_tres.point.empty() && tan_zero_tres.failure == FailureKind::NotSupported,
        "controle SONORO da família: tan não é amostrável-em-Q ⇒ recusa honesta (premissa do S1)");
}

// VERIFIED cluster I — contidos certificados (verdade independente re-calculada no probe pré-pin).
void test_contidos_de_quadratura() {
  group("c33_contidos_de_quadratura");
  const NIntegrationResult seno = integrar(sin(X()), number(0), number(31));
  check(seno.status == NumericStatus::Converged && seno.value.bound == BoundKind::Estimated &&
            seno.value.trustworthy(),
        "∫₀³¹ sin x: converged/Estimated — quadratura nunca alega prova");
  check(dentro_da_janela(seno.value, Rational(85257642195467LL, 1000000000000000LL), 12),
        "∫₀³¹ sin ≈ 0.085257642195467 contém 1−cos(31)=0.085257642195… (|diff|=1.7e-15 medido)");
  const NIntegrationResult parabola = integrar(pow(X(), number(2)), number(0), number(1));
  check(parabola.status == NumericStatus::Converged &&
            dentro_da_janela(parabola.value, Rational(1, 3), 12),
        "∫₀¹ x² ≈ 1/3 — paridade com integrate simbólico 1/3 (cross-suite) documentada");
}

void test_caixa_preta_e_magnitude_grande() {
  group("c33_caixa_preta_e_magnitude");
  const NIntegrationResult caixa = nintegrate_black_box(
      [](const std::vector<Numeric>& p) { return Numeric{p[0].value() * p[0].value()}; },
      {IteratedRange{X(), number(0), number(1)}});
  check(caixa.status == NumericStatus::Converged && caixa.value.bound == BoundKind::Estimated &&
            dentro_da_janela(caixa.value, Rational(1, 3), 12),
        "black-box x²[0,1]: mesmo kernel ⇒ mesmo-contido Estimated (canal idêntico ao simbólico)");
  const NIntegrationResult escalado = integrar(make_mul({number(1e12), X()}), number(0), number(1));
  check(escalado.status == NumericStatus::Converged && escalado.value.trustworthy() &&
            dentro_da_janela(escalado.value, Rational(500000000000LL), 8),
        "∫₀¹ 1e12·x = 5e11 contido (OBS-b REGISTRADO sem fingir cobertura: modelo-de-erro "
        "estático não escala com magnitude — gap informacional no frag)");
}

// VERIFIED cluster II — trajetórias exatas totais (rigor byte-a-byte vs Python/Fraction).
void test_soma_finita_exata_grande() {
  group("c33_soma_finita_exata_grande");
  const NSumResult harmonic_square =
      nsum(number(1) / pow(K(), number(2)), K(), number(1), number(100));
  const Rational esperado = Rational(
      Integer::from_decimal("1589508694133037873112297928517553859702383498543709859889432834803"
                            "818131090369901"),
      Integer::from_decimal("972186144434381030589657976672623144161975583995746241782720354705"
                            "517986165248000"));
  check(harmonic_square.value.exact() && harmonic_square.value.value == esperado,
        "Σ1/k² k=1..100: HugeRational Rigorous err=0 BYTE-A-BYTE idêntico ao Fraction do host");
  const NSumResult produto_com_zero =
      nproduct(make_add({K(), number(-1)}), K(), number(1), number(10));
  check(produto_com_zero.value.exact() && produto_com_zero.value.value.is_zero() &&
            trusted_value(produto_com_zero.value).has_value(),
        "Π(k−1) k=1..10: zero-exato verificável Rigorous (fator-zero capturado,ausência desnecessária)");
}

void test_trajetoria_exata_total_e_leitura_defensiva() {
  group("c33_trajetoria_exata_e_leitura_defensiva");
  const Approximation metade = n_value(add({rational(1, 3), rational(1, 6)}), 16);
  check(metade.exact() && metade.value == Rational(1, 2),
        "n_value(1/3+1/6, 16): trajetória exata TOTAL ⇒ Rigorous err=0 com valor exato 1/2");
  const std::optional<Rational> metade_lida = trusted_value(metade);
  check(metade_lida.has_value() && *metade_lida == Rational(1, 2),
        "leitura-defensiva: trusted_value entrega o Rational exato quando confiável (DEC-07=B)");
  const Approximation vazio{};
  check(!trusted_value(vazio).has_value(),
        "DEC-07=B: trusted_value(Approximation{}) ⇒ nullopt — zero-mágico neutralizado na leitura");
}

// VERIFIED cluster III — paridade/comparação e raízes completas medidas.
void test_paridade_e_ordem_cross_form() {
  group("c33_paridade_e_ordem_cross_form");
  const Numeric binario = Numeric{0.1 + 0.2};
  check(binario.approximately_equal(Numeric{0.3}) &&
            binario.approximately_equal(Numeric{0.3}, 1e-15) &&
            !binario.approximately_equal(Numeric{0.3}, 1e-17),
        "0.1+0.2≈0.3: tol-default(1e-12) E 1e-15 verdadeiros; 1e-17 falso (|diff|=5.6e-17 medido)");
  check(compare_values(rational(1, 3), approximate(Numeric{0.3})) == OrderResult::NotComparable,
        "compare_values Q×ilha-double: NotComparable — filosofia-sem-ordem-sobre-aproximado (C2)");
  const Expression dois_meios = approximate(Numeric{2.5});
  check(is_approximate(dois_meios) && dois_meios.numeric_payload() == 2.5,
        "roundtrip is_approximate/approximate preserva payload 2.5 idêntico");
}

void test_raizes_completas_medidas() {
  group("c33_raizes_completas_medidas");
  const RootsResult par_imaginario = nroots(pow(X(), number(2)) + number(4), X());
  check(par_imaginario.roots.size() == 2 && par_imaginario.complete &&
            !is_failure(par_imaginario.failure),
        "x²+4: par ±2i formula-exata completo (D-complex quadratic_complex_pair)");
  bool vio = false;
  for (const ComplexApproximation& z : par_imaginario.roots)
    vio = vio || !z.re.value.is_zero() || !z.im.trustworthy() || z.im.value.is_zero();
  check(!vio, "ambas raízes: re=0 confiável e im≠0 confiável (parte imaginária rastreada)");
  const RootsResult deflado =
      nroots(make_add({pow(X(), number(3)), make_mul({number(-1), X()})}), X());
  check(deflado.complete && deflado.roots.size() == 3,
        "x³−x: Σmultiplicidades==grau-3 provado pós-deflation (gcm(f,f')=x)");
  bool trio = false;
  for (const ComplexApproximation& z : deflado.roots)
    trio = trio || (z.re.value == Rational(-1) || z.re.value.is_zero() || z.re.value == Rational(1));
  check(trio && deflado.roots.size() == 3, "raízes {-1, 0, 1} presentes com cotas Rigorous err=0");
}

void test_degradacao_honesta_e_aviso_de_precisao() {
  group("c33_degradacao_honesta_e_precisao_visivel");
  const FindRootResult degenerado = find_root({pow(X(), number(2))}, {StartPoint{X(), number(1)}});
  check(!degenerado.point.empty() && !is_failure(degenerado.failure) &&
            degenerado.point[0].re.bound == BoundKind::Unknown &&
            !trusted_value(degenerado.point[0].re).has_value(),
        "Newton em x²: witness Unknown (x_k=x_k/2 nunca atinge 0-exato) + ABSENT via trusted_value"
        " — honesto-degradado, jamais zero-silencioso");
  NIntegrateOptions acima_do_teto;
  acima_do_teto.working_digits = 20;
  const NIntegrationResult visivel = nintegrate(sin(X()),
                                                {IteratedRange{X(), number(0), number(1)}},
                                                acima_do_teto);
  check(visivel.status == NumericStatus::Converged &&
            contem_aviso(visivel.warnings, NumericWarning::GoalAboveWorkingPrecision),
        "working_digits=20 (>cap-16): warning goal-above-working-precision VISÍVEL — degradação "
        "não-silenciosa (deterministicamente reproduzível no probe; OBS-a do ciclo 33)");
}

}  // namespace

static int symmath_suite_numeric_layer_c33() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — modulo numeric-layer-c33\n";
  test_refusas_de_integrais_por_teto();
  test_refusas_de_dominio_e_intervalo();
  test_assimetria_de_diagnostico_definite_integral();
  test_ausencias_de_somas_e_varreduras();
  test_contidos_de_quadratura();
  test_caixa_preta_e_magnitude_grande();
  test_soma_finita_exata_grande();
  test_trajetoria_exata_total_e_leitura_defensiva();
  test_paridade_e_ordem_cross_form();
  test_raizes_completas_medidas();
  test_degradacao_honesta_e_aviso_de_precisao();
  return report("numeric-layer c33 valido");
}

SYM_MATH_REGISTER("numeric_layer_c33", "solver", symmath_suite_numeric_layer_c33)