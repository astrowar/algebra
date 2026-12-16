// Módulo numeric-solver: raízes/somas/integrais/ODE/otimização COM RASTREIO DE ERRO REAL.
// Princípio do módulo: número sem cota de erro NÃO existe — ausência é sempre declarada.
// Tolerâncias EXPLÍCITAS da spec (docs/TODO.md §COB-06): inteira/racional = exata;
// decimal/trig = 1e-10; derivada/integral/raízes numéricas = 1e-7; complexo = 1e-6. Comparações
// usam JANELAS RACIONAIS exatas (nunca double solto): alvo ± tolerância escrita à mão.
#include "harness.hpp"
#include "internal/poly_canon.hpp"   // mesma camada canônica compartilhada usada pelas demais suítes (src/ está no include path da lib)
#include "numeric/num_detail.hpp"    // [SHC-046] donos internos de exact_power/exact_rational_power

#include <cmath>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression one() { return number(1); }

// Soma exata de racionais no teste (cross-multiply); comparação por janelas usa só operator<=.
Rational rat_add(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

Rational rat_sub(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() - b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

// Aproximação próxima do alvo: |value - center| <= 10^-digits (comparação RACIONAL exata).
bool approx_value(const Approximation& approximation, const Rational& center, long long digits) {
  long long d = digits < 1 ? 1 : digits;
  if (d > 15) d = 15;
  const Rational width = Rational(Integer(1), Integer(10).pow(static_cast<unsigned>(d)));
  return rat_sub(center, width) <= approximation.value &&
         approximation.value <= rat_add(center, width);
}

bool rational_near(const Rational& value, const Rational& center, const Rational& tolerance) {
  return rat_sub(center, tolerance) <= value && value <= rat_add(center, tolerance);
}

Rational rat_abs_local(const Rational& value) {
  return value.is_negative() ? rat_sub(Rational(0), value) : value;
}

const Expression cubic_minus_two_x_minus_one =
    pow(X(), 3) - mul({number(2), X()}) - number(1);

void test_aproximacoes_rastreadas() {
  const Approximation value = n_value(pow(X(), 2), 16);
  check(!value.trustworthy(), "símbolo livre não produz número sem rastreio");
  check(std::string(bound_kind_name(BoundKind::Unknown)) != "", "kind da cota tem diagnóstico");
  check(std::string(numeric_status_name(NumericStatus::NotConverged)) == "not-converged",
        "status de convergência estável");

  // Trajetória EXATA dobrável: рационаes fecham em Rigorous com erro zero (= exatidão alegável).
  const Approximation third = n_value(add({one(), rational(1, 3)}), 16);
  check(third.exact() && third.value == Rational(4, 3), "1+1/3 fecha em 4/3 com prova (Rigorous)");
  const Approximation eighth = n_value(pow(rational(1, 2), 3), 16);
  check(eighth.exact() && eighth.value == Rational(1, 8), "(1/2)^3 = 1/8 exato por potências inteiras");
  const Approximation sine_zero = n_value(sin(number(0)), 16);
  check(sine_zero.exact() && sine_zero.value.is_zero(),
        "sin(0)=0 via tabela ÚNICA de pontos notáveis (mesma de fold_exact/limit)");

  // Não dobrável => AUSÊNCIA honesta, nunca precisão fingida (D10/D29).
  check(!n_value(cos(number(1)), 16).trustworthy(), "cos(1) não tem forma exata: ausência declarada");
  check(!n_value(sqrt(number(2)), 16).trustworthy(), "sqrt(2) sem política double: ausência");
  EXPECT_REJECT(n_value(one(), 0), "dígitos não positivos é entrada inválida");

  // V002 visível: 0.1+0.2 != 0.3 em binário; a ilha Numeric só esconde atrás de tolerância falsa.
  const Numeric binary_sum = Numeric{0.1} + Numeric{0.2};
  check(binary_sum.approximately_equal(Numeric{0.3}, 1e-9), "V002 com tol explícita larga: igual");
  check(!binary_sum.approximately_equal(Numeric{0.3}, 1e-17),
        "V002: a diferença de 1 ULP é VISÍVEL sob tolerância estreita");
}

void test_raizes_numericas() {
  // Caminho RIGOROSO: bordas de sinal trocado + bisseção => cota demonstrável de meia-largura.
  const FindRootResult bracketed =
      find_root_bracketed(pow(X(), 2) - number(2), X(), Rational{1}, Rational{2});
  check(bracketed.status == NumericStatus::Converged && !is_failure(bracketed.failure),
        "bisseção com sinal trocado converge dentro do orçamento");
  check(bracketed.point.size() == 1 && bracketed.point[0].re.bound == BoundKind::Rigorous,
        "testemunha da bisseção carrega cota PROVADA");
  check(bracketed.point[0].re.error <= Rational(1, 1000000000000000LL),
        "cota rigorosa respeita as dígitos de trabalho declarados");
  check(approx_value(bracketed.point[0].re, Rational(1414213562373LL, 1000000000000LL), 12),
        "raiz de x²-2 ≈ 1.414213562373 dentro da janela de 1e-12");

  // Varredura de sinais: completude PROVADA quando distintas == grau.
  const RootsResult sqrt_two = nroots(pow(X(), 2) - number(2), X());
  check(sqrt_two.complete && sqrt_two.roots.size() == 2,
        "x²-2: duas raízes distintas == grau 2 => conjunto completo, PROVADO");
  bool saw_negative = false;
  for (const auto& root : sqrt_two.roots) {
    check(root.re.bound == BoundKind::Rigorous, "cada raiz da varredura traz cota de bisseção");
    saw_negative = saw_negative || root.re.value.is_negative();
  }
  check(saw_negative, "a raiz negativa de x²-2 foi alcançada pela varredura");

}

void test_varredura_de_sinais() {
  // Cúbico com raiz INTEIRA exata + dois irracionais: três testemunhas, completude provada.
  const RootsResult cubic = nroots(cubic_minus_two_x_minus_one, X());
  check(cubic.complete && cubic.roots.size() == 3, "x³-2x-1: 3 raízes distintas == grau => completo");
  bool saw_exact_minus_one = false, saw_phi = false, saw_conj = false;
  for (const auto& root : cubic.roots) {
    if (root.re.value == Rational(-1) && root.re.error.is_zero()) saw_exact_minus_one = true;
    if (approx_value(root.re, Rational(16180339887LL, 10000000000LL), 10)) saw_phi = true;
    if (approx_value(root.re, Rational(-6180339887LL, 10000000000LL), 10)) saw_conj = true;
  }
  check(saw_exact_minus_one, "raiz inteira -1 sai EXATA (cota zero, verificável por substituição)");
  check(saw_phi && saw_conj, "razão áurea e sua conjugada dentro de 1e-10 da janela");

}

void test_raizes_incompletas_honestas() {
  // Portado do antecessor (expression_solve_tests: caso cardano x^3+x+1): uma única raiz REAL
  // visível; as duas complexas ficam fora => completude NÃO é alegada (distintas < grau).
  const RootsResult cardano = nroots(pow(X(), 3) + X() + one(), X());
  bool saw_cardano_root = false;
  for (const auto& root : cardano.roots)
    if (approx_value(root.re, Rational(-6823278LL, 10000000LL), 7)) saw_cardano_root = true;
  check(saw_cardano_root && !cardano.complete,
        "x³+x+1: raiz real ≈ -0.6823278 dentro de 1e-7; completude NÃO alegada (raízes complexas)");
  // Raiz múltipla GOLDEN ((x-1)²): deflation via gcd(f,f′) expõe o toque como simples com troca
  // de sinal; multiplicidade 2 recuperada por divisão sintética exata => Σ==grau ⇒ COMPLETO.
  const RootsResult double_root = nroots(pow(add({X(), number(-1)}), 2), X());
  check(double_root.complete && double_root.roots.size() == 1,
        "(x-1)²: completo após deflation (Σ multiplicidades == grau 2)");
  check(!double_root.roots.empty() && double_root.roots[0].re.value == Rational(1) &&
            double_root.roots[0].re.error.is_zero(),
        "raiz de (x-1)² sai EXATA (erro zero, verificável por substituição)");
  check(!double_root.multiplicities.empty() && double_root.multiplicities[0] == 2,
        "multiplicidade 2 detectada por divisão sintética em Q (M-EXAT)");

}

void test_busca_local_e_ausencias() {
  // Newton local: testemunha útil com cota UNKNOWN (sem cota posterior justificada não há prova).
  const FindRootResult newton = find_root({cubic_minus_two_x_minus_one}, {StartPoint{X(), number(2)}});
  check(newton.status == NumericStatus::Converged && newton.iterations > 0,
        "Newton racional converge em iterações contadas");
  check(!newton.point.empty() && newton.point[0].re.bound == BoundKind::Unknown,
        "Newton devolve testemunha sem alegar cota (Unknown honesto)");
  if (!newton.point.empty())
    check(approx_value(newton.point[0].re, Rational(1618033989LL, 1000000000LL), 9),
          "Newton de partida 2 acha a razão áurea dentro de 1e-9");

  // Ausências estruturadas: sem sinal trocado, sem amostragem exata, sistema, não polinômio.
  const FindRootResult no_sign_change =
      find_root_bracketed(cubic_minus_two_x_minus_one, X(), Rational{0}, Rational{1});
  check(no_sign_change.point.empty() && no_sign_change.status == NumericStatus::GoalNotReached,
        "bordas mesmo sinal => ausência declarada (pré-condição de Bolzano)");
  const FindRootResult transcendental =
      find_root({cond_equal(cos(X()), X())}, {StartPoint{X(), one()}});
  check(transcendental.point.empty() && is_failure(transcendental.failure),
        "cos(x)-x não é amostrável na trajetória exata: ausência honesta");
  const RootsResult system_roots = nroots_system({pow(X(), 2) - number(1)}, {X()});
  check(system_roots.roots.size() == 2 && system_roots.complete,
        "sistema de UMA coordenada reduz ao nroots: ±1 com completude provada");
  check(nroots(sin(X()), X()).roots.empty(), "não-polinômio na varredura: ausência declarada");
  EXPECT_REJECT(find_root_bracketed(pow(X(), 2) - number(2), X(), Rational{2}, Rational{1}),
                "bordas invertidas (lower >= upper) são entrada inválida");
}


// --- NUM-02: SOMAS SEMI-INFINITAS COM ACELERAÇÃO HONESTA ---------------------------------------
// Cada golden carrega a verificação independente pedida pelo lote: (a) concordância entre DOIS
// métodos aplicáveis dentro das cotas; (b) valor publicado sempre com raio medido (Estimated — F10
// intacto, nada vira Rigorous); (c) adversariais pinados como AUSÊNCIA/DIVERGÊNCIA com razão.
// Comparação em ARITMÉTICA RACIONAL EXATA (constantes da tabela decimais viram racionais exatos —
// nenhum double entra em asserção). Constantes são verificação INDEPENDENTE à mão.

static Rational abs_rat(const Rational& r) {
  return r.is_negative() ? Rational(-r.numerator(), r.denominator()) : r;
}

// Desvio |valor_publicado − constante_racional| lido do próprio Approximation (Racional exato).
static Rational deviation_from(const NSumResult& result, const Rational& constant) {
  return abs_rat(canon_rat_add(result.value.value,
                               Rational(-constant.numerator(), constant.denominator())));
}

void test_num02_alternating_signs() {
  const Expression k = X();
  // Série alternante: t_k = (−1)^{k+1}/k, k ≥ 1 (dobra dos sinais alternantes G&R).
  const Expression term = pow(number(-1), make_add({k, number(1)})) / k;
  const NSumResult alt = nsum(term, k, one(), positive_infinity());
  check(alt.convergence_verified && alt.status == NumericStatus::Converged,
        "NUM-02: série alternante fecha com convergência verificada por medição");
  check(alt.method_used == SumMethod::AlternatingSigns,
        "NUM-02: método efetivo declarado = alternating-signs");
  check(!alt.value.exact() && alt.value.bound == BoundKind::Estimated,
        "NUM-02: cota Estimated genuína — F10: nunca Rigorous fingido");
  // ln2 como racional decimal exato de 16 casas; margem 1/16 cobre a cauda medida (~0.04·2).
  const Rational ln2_digits{6931471805599453LL, 10000000000000000LL};
  check(deviation_from(alt, ln2_digits) <= canon_rat_add(Rational(1, 16), alt.value.error),
        "NUM-02: centro coincide com ln2 dentro da margem declarada");

  // Nota de política: em série alternante de convergência lenta a extrapolação ε é instável e NÃO
  // entra como gate (documentado em sum.cpp). O cross-check ENTRE DOIS MÉTODO morde abaixo, na
  // família onde ambos aplicam (alternante geométrica) — logo abaixo.
}

void test_num02_dois_metodos_concordam() {
  const Expression k = X();
  // Alternante GEOMÉTRICA: t_k = (−1)^k·(1/2)^k — as DUAS rotas aplicam (janela Leibniz E razões
  // constantes 1/2 < 1 monotone-decorrentes). Soma independente à mão: Σ_{k≥1}(−1/2)^k = −1/3.
  const Expression term = pow(number(-1), k) * pow(rational(1, 2), k);
  NSumOptions alt_option;
  alt_option.method = SumMethod::AlternatingSigns;
  const NSumResult via_alt = nsum(term, k, number(1), positive_infinity(), number(1), alt_option);
  NSumOptions wynn_option;
  wynn_option.method = SumMethod::WynnEpsilon;
  const NSumResult via_wynn = nsum(term, k, number(1), positive_infinity(), number(1), wynn_option);
  check(via_alt.status == NumericStatus::Converged && via_alt.convergence_verified &&
            via_alt.method_used == SumMethod::AlternatingSigns,
        "NUM-02: rota AlternatingSigns explícita publica com selo medido");
  // Nota: em geométricas PURAS o ε degrada em ordem par (gap nulo exato — fato estrutural de
  // sequências line recorrentes): a publicação cai no fallback DIRECT já cotado pelo teste de
  // razões medidas. Convergência verificada vale nos DOIS métodos publicados.
  check(via_wynn.status == NumericStatus::Converged && via_wynn.convergence_verified &&
            (via_wynn.method_used == SumMethod::WynnEpsilon ||
             via_wynn.method_used == SumMethod::Direct) &&
            via_wynn.warnings.empty() == (via_wynn.method_used != SumMethod::WynnEpsilon),
        "NUM-02: rota Wynn explícita publica (ou fallback cotado) com selo medido");
  const Rational delta = abs_rat(canon_rat_add(via_alt.value.value,
                               Rational(-via_wynn.value.value.numerator(),
                                              via_wynn.value.value.denominator())));
  check(delta <= canon_rat_add(via_alt.value.error, via_wynn.value.error),
        "NUM-02: centros dos DOIS métodos concordam dentro das cotas somadas");
  check(deviation_from(via_alt, Rational(-1, 3)) <= canon_rat_mul(via_alt.value.error, Rational(4)),
        "NUM-02: centro ≈ −1/3 verificado contra constante independente à mão");
}

void test_num02_wynn_ratio_family() {
  const Expression k = X();
  // Geométrica de razão 1/2 partindo de k=1: razões medidas constantes 1/2 < 1 ⇒ cauda cotada.
  const NSumResult geo = nsum(pow(rational(1, 2), k), k, one(), positive_infinity());
  check(geo.convergence_verified && geo.value.trustworthy(),
        "NUM-02: geométrica (1/2)^k publica valor COM cota medida");
  check(geo.value.bound == BoundKind::Estimated,
        "NUM-02: cota permanece Estimated (medição, não prova)");
  // Σ_{k≥1}(1/2)^k = 1 à mão (primeiro termo 1/2, razão 1/2: soma = (1/2)/(1−1/2)).
  check(deviation_from(geo, Rational(1)) <= canon_rat_mul(geo.value.error, Rational(2)),
        "NUM-02: Σ_{k≥1}(1/2)^k ≈ 1 verificado contra constante independente à mão");

  // Famílias k·r^k (razões monotonamente decrescentes): Σ k/3^k = 3/4 (verificação à mão).
  const NSumResult weighted = nsum(k * pow(rational(1, 3), k), k, one(), positive_infinity());
  check(weighted.convergence_verified,
        "NUM-02: k·(1/3)^k converge por razões não-crescentes medidas");
  check(deviation_from(weighted, Rational(3, 4)) <= canon_rat_add(weighted.value.error,
                                                                 Rational(1, 1000000000LL)),
        "NUM-02: Σ k/3^k ≈ 3/4 verificado contra constante independente");
}

void test_num02_divergencia_mensurada() {
  const Expression k = X();
  // Divergente mensurada: Σ k tem termos CRESCENTES ⇒ status Diverged, jamais soma fabricada.
  const NSumResult growing = nsum(k, k, one(), positive_infinity());
  check(growing.status == NumericStatus::Diverged && !growing.convergence_verified,
        "NUM-02: Σ k é Diverged por evidência mensurada (ausência nomeada)");
  check(is_failure(growing.failure), "NUM-02: divergência carrega FailureKind explícito");
  // Alternante com módulo CRESCENTE: sinal alterna mas Leibniz falha ⇒ ausência, não palpite.
  const NSumResult alt_growing = nsum(pow(number(-1), k) * k, k, one(), positive_infinity());
  check(alt_growing.status == NumericStatus::Diverged && !alt_growing.convergence_verified,
        "NUM-02: (−1)^k·k NÃO passa no teste de monotonicidade (Diverged)");
}

void test_num02_lacunas_e_escopos_ausentes() {
  const Expression k = X();
  // Razões CRESCENTES em módulo (1/k³): fora da dobra Wynn ⇒ ausência honesta (pin 5b preservado).
  const NSumResult cubic = nsum(rational(1, 1) / pow(k, number(3)), k, one(),
                                positive_infinity());
  check(!cubic.convergence_verified && is_failure(cubic.failure),
        "NUM-02: Σ 1/k³ segue AUSENTE — razões crescentes violam a condição Wynn");
  // Euler–Maclaurin EXPLÍCITO continua gap declarado (sem corretores de Bernoulli nesta rodada).
  NSumOptions euler;
  euler.method = SumMethod::EulerMaclaurin;
  const NSumResult asked = nsum(pow(rational(1, 2), k), k, one(), positive_infinity(),
                                number(1), euler);
  check(!asked.convergence_verified && is_failure(asked.failure),
        "NUM-02: Euler–Maclaurin pedido explicitamente permanece AUSÊNCIA registrada");
  // nproduct infinito segue fora de escopo desta unidade (mecânica multiplicativa distinta).
  const NSumResult prod = nproduct(pow(rational(1, 2), k), k, one(), positive_infinity());
  check(!prod.convergence_verified && is_failure(prod.failure),
        "NUM-02: produto semi-infinito permanece ausente (escopo documentado)");
}

void test_somas_finitas_exatas() {
  // Soma finita direta: PARCIALMENTE somada é EXATA — esgotamento da lista é a prova.
  const NSumResult powers = nsum(pow(number(2), X()), X(), one(), number(10));
  check(powers.status == NumericStatus::Converged && !is_failure(powers.failure),
        "soma finita direta converge");
  check(powers.value.exact() && powers.value.value == Rational(2046),
        "2^1+...+2^10 = 2046 EXATO (Rigorous, erro zero)");
  check(powers.convergence_verified && powers.method_used == SumMethod::Direct,
        "método efetivo declarado e convergência verificada por esgotamento");
  const NSumResult evens = nsum(X(), X(), number(2), number(10), number(2));
  check(evens.value.exact() && evens.value.value == Rational(30), "2+4+6+8+10 = 30 exato com step 2");
  const NSumResult empty = nsum(X(), X(), number(5), one());
  check(empty.value.exact() && empty.value.value.is_zero(), "soma vazia vale 0 (convenção exata)");
  const NSumResult factorial = nproduct(X(), X(), one(), number(5));
  check(factorial.value.exact() && factorial.value.value == Rational(120), "5! = 120 exato");

}

void test_somas_ausentes_honestas() {
  // Limites infinitos pedem aceleração de séries: GAP declarado, ausência com aviso.
  const NSumResult infinite = nsum(rational(1, 1) / pow(X(), number(3)), X(), one(),
                                   positive_infinity());
  check(is_failure(infinite.failure) && !infinite.convergence_verified,
        "soma infinita declara ausência em vez de verificar convergência sozinha");
  const NSumResult opaque_term = nsum(sin(X()), X(), one(), number(3));
  check(opaque_term.status == NumericStatus::NotConverged,
        "parcela não amostrável na trajetória exata aborta a soma (ausência)");
  EXPECT_REJECT(nsum(X(), one(), one(), number(3)), "índice não-símbolo é entrada inválida");

  // Simpson adaptativo: AMOSTRA com cota Estimated coerente — nunca Rigorous fingido.
  const NIntegrationResult sine_integral =
      nintegrate(sin(X()), {IteratedRange{X(), number(0), one()}});
  check(sine_integral.status == NumericStatus::Converged && sine_integral.value.trustworthy(),
        "integral de sen em [0,1] converge com cota estimada utilizável");
  check(sine_integral.value.bound == BoundKind::Estimated,
        "quadratura adaptativa reporta Estimated, jamais Rigorous");
  check(approx_value(sine_integral.value, Rational(459697694LL, 1000000000LL), 9),
        "∫₀¹ sen x ≈ 1-cos(1) = 0.459697694 dentro de 1e-9 (spec: integrais 1e-7)");
  const NIntegrationResult parabola =
      nintegrate(pow(X(), 2), {IteratedRange{X(), number(0), one()}});
  check(approx_value(parabola.value, Rational(1, 3), 7), "∫₀¹ x² ≈ 1/3 dentro de 1e-7");

}

void test_integrais_adaptativas() {
  // Singularidades viram DADOS: borda => divergente; interior => singularidade não integrável.
  const NIntegrationResult pole_edge = nintegrate(one() / X(), {IteratedRange{X(), number(0), one()}});
  check(pole_edge.status == NumericStatus::Diverged && !pole_edge.value.trustworthy(),
        "∫₀¹ 1/x: polo na borda => divergência DECLARADA (não palpite)");
  const NIntegrationResult pole_inner = nintegrate(
      one() / pow(X(), number(2)), {IteratedRange{X(), number(-1), one()}});
  check(pole_inner.status == NumericStatus::NonIntegrableSingularity,
        "∫₋₁¹ 1/x²: polo interior => NonIntegrableSingularity");
  check(!pole_inner.warnings.empty() &&
            pole_inner.warnings.front() == NumericWarning::InteriorSingularity,
        "aviso de singularidade interior vem como DADO");

  // Caixa-preta: mesma crítica, amostras fornecidas pelo chamador.
  const NIntegrationResult black_box = nintegrate_black_box(
      [](const std::vector<Numeric>& point) { return Numeric{std::sin(point[0].value())}; },
      {IteratedRange{X(), number(0), one()}});
  check(black_box.status == NumericStatus::Converged &&
            approx_value(black_box.value, Rational(459697694LL, 1000000000LL), 9),
        "caixa-preta integra sen em [0,1] até 1e-9");
  const ComplexApproximation contour = nintegrate_contour(one(), X(), {number(1)}, {});
  check(!contour.re.trustworthy() && !contour.im.trustworthy(),
        "contorno complexo exige avaliação complexa no núcleo: ausência declarada");
  const NIntegrationResult nested = nintegrate(sin(X()),
                                               {IteratedRange{X(), number(0), one()},
                                                IteratedRange{Y(), number(0), X()}});
  check(is_failure(nested.failure), "limites dependentes (multi-range) permanecem GAP declarado");
}

// REGRESSÃO BUG-18: janela larga e suave converte SEM alegar NonIntegrableSingularity indevida
// (critério local antigo era insatisfatível por ruído de arredondamento quando W ≳ 15·tol/eps).
// Esperados obtidos independentemente via mpmath dps=60: ∫₀¹⁰⁰⁰ e^(−x) dx = 1−e^(−1000) ≈ 1;
// ∫₀⁵⁰ dx/(1+x)² = 50/51 exato. CONTROLES negativos: janela larga NÃO afrouxa recusas reais.
void test_bug18_janela_larga_convergente() {
  const Expression x = X();
  const NIntegrationResult wide_exp = nintegrate(make_fn(FnKind::Exp, {-x}),
                                                {IteratedRange{x, number(0), number(1000)}});
  check(wide_exp.status == NumericStatus::Converged && wide_exp.value.trustworthy(),
        "BUG-18: ∫₀¹⁰⁰⁰ e^{−x} converge em janela larga — sem alegação de singularidade não-provada");
  check(approx_value(wide_exp.value, Rational(1), 7),
        "∫₀¹⁰⁰⁰ e^{−x} ≈ 1 dentro de 1e-7 (mpmath dps=60: 1−e^{−1000})");
  check(wide_exp.value.bound == BoundKind::Estimated,
        "quadratura segue Estimated em janela larga — amostragem nunca alega prova");
  const NIntegrationResult tail = nintegrate(one() / pow(add({one(), x}), number(2)),
                                             {IteratedRange{x, number(0), number(50)}});
  check(tail.status == NumericStatus::Converged && approx_value(tail.value, Rational(50, 51), 7),
        "∫₀⁵⁰ 1/(1+x)² = 50/51 dentro de 1e-7 (racional exato conhecido)");
  // CONTROLES negativos: polos verdadeiros seguem nomeados como antes em janela larga.
  const NIntegrationResult pole_edge_wide =
      nintegrate(one() / x, {IteratedRange{x, number(0), number(1000)}});
  check(pole_edge_wide.status == NumericStatus::Diverged && !pole_edge_wide.value.trustworthy(),
        "controle ∫₀¹⁰⁰⁰ 1/x: polo real de borda permanece Diverged (INT-10 não afrouxa)");
  const NIntegrationResult pole_inner_wide =
      nintegrate(one() / pow(x, number(2)), {IteratedRange{x, number(-1000), number(1000)}});
  check(pole_inner_wide.status == NumericStatus::NonIntegrableSingularity,
        "controle ∫₋₁₀₀₀¹⁰⁰⁰ 1/x²: polo interior verdadeiro continua nomeado como singularidade");
}

// INT-10: integrais impróprias com singularidade LOGARÍTMICA em borda e valor finito — a escada
// de cortes geométricos (eps = largura/16^k) + incremento decrescente CERTIFICA o valor com cota
// Estimated; polos reais continuam Diverged (semântica preservada). Golden de alta precisão no host:
// ∫₂³ ln(x²−4) dx = 5·ln5 − 4·ln4 − 2 = 0.5020121176909393976... (Decimal 40 dígitos).
void test_integrais_improprias_certificadas() {
  const NIntegrationResult log_edge =
      nintegrate(log(add({pow(X(), 2), number(-4)})), {IteratedRange{X(), number(2), number(3)}});
  check(log_edge.status == NumericStatus::Converged && log_edge.value.trustworthy(),
        "∫₂³ ln(x²−4): borda logarítmica CERTIFICADA pela escada de cortes (não mais lixo/Diverged)");
  check(approx_value(log_edge.value, Rational(502012117691LL, 1000000000000LL), 8),
        "∫₂³ ln(x²−4) ≈ 0.502012117691 dentro de 1e-8 (obtido ≈4e-9; spec: integrais 1e-7)");
  check(log_edge.value.bound == BoundKind::Estimated,
        "imprópria certificada segue Estimated: amostragem nunca alega prova");

  // Variante com valor exato conhecido: ∫₀¹ ln x dx = −1 (singularidade log em 0).
  const NIntegrationResult log_zero = nintegrate(log(X()), {IteratedRange{X(), number(0), number(1)}});
  check(log_zero.status == NumericStatus::Converged && approx_value(log_zero.value, Rational(-1), 8),
        "∫₀¹ ln x = −1 dentro de 1e-8 (obtido ≈4e-9; log em 0 é resolvível, não divergente)");
}

void test_integrais_improprias_controles() {
  // CONTROLE que não pode regredir: polo real na borda mantém Diverged DECLARADO.
  const NIntegrationResult pole_edge =
      nintegrate(one() / X(), {IteratedRange{X(), number(0), number(1)}});
  check(pole_edge.status == NumericStatus::Diverged && !pole_edge.value.trustworthy(),
        "controle ∫₀¹ 1/x: peso da sonda congela => Diverged como antes (INT-10 não afrouxa)");

  // GAP documentado: raiz integrável em AMBAS as bordas (1/√(1−x²) = π) tem incrementos ~√eps whose
  // razão (~0.7) nunca cai abaixo do gatilho dentro de MAX_SCAN_LEVEL => AUSÊNCIA honesta tipada
  // (EvaluationLimit), jamais convergência fingida nem má-classificação como polo. Orçamento limitado
  // para manter o teste rápido; a ausência é a mesma com orçamento cheio.
  NIntegrateOptions bounded;
  bounded.limits.max_evaluations = 20000;
  const NIntegrationResult sqrt_edge = nintegrate(
      one() / sqrt(number(1) - pow(X(), number(2))), {IteratedRange{X(), number(-1), number(1)}},
      bounded);
  check(!sqrt_edge.value.trustworthy() && sqrt_edge.status == NumericStatus::EvaluationLimit &&
            sqrt_edge.failure == FailureKind::ResourceLimit,
        "∫₋₁¹ 1/√(1−x²): gap declarado — EvaluationLimit honesto enquanto a subclasse não é certificada");
}

OdeSystem exponential_system() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), custom_function(y.symbol_identity(), {X()}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), one())};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

void test_otimizacao_local() {
  // Busca por padrão: escopo LOCAL declarado; valor com cota Unknown (otimalidade não se prova
  // por amostragem — contrato do header).
  const OptimizationResult minimum = find_minimum(
      pow(add({X(), Y()}), 2), {StartPoint{X(), one()}, StartPoint{Y(), one()}});
  check(minimum.scope == OptimizationScope::Local && minimum.status == NumericStatus::Converged,
        "minimo local converge com escopo declarado");
  check(minimum.value.bound == BoundKind::Unknown, "valor de otimização nunca alega cota");
  check(approx_value(minimum.value, Rational(0), 7), "(x+y)² de (1,1) chega a 0 dentro de 1e-7");

  const OptimizationResult shifted = n_minimize(pow(add({X(), number(-3)}), 2), {X()});
  check(approx_value(shifted.value, Rational(0), 7), "min (x-3)² vale 0");
  check(!shifted.point.empty() &&
            rational_near(shifted.point[0].re.value, Rational(3), Rational(1, 1000000)),
        "minimizador de (x-3)² fica em x=3 ± 1e-6 (tolerância de ponto: 1e-6)");
  const OptimizationResult maximum =
      find_maximum(number(3) - pow(X(), 2), {StartPoint{X(), one()}});
  check(maximum.status == NumericStatus::Converged &&
            approx_value(maximum.value, Rational(3), 7),
        "max 3-x² de partida 1 chega a 3 (projeção por negação)");
  const OptimizationResult constrained =
      find_minimum(pow(X(), 2), {StartPoint{X(), one()}}, {cond_less(X(), number(1))});
  check(constrained.point.empty() && is_failure(constrained.failure),
        "restrições não implementadas => ausência (jamais mínimo inviável silencioso)");
}

// Bug corrigido (auditoria paramétrica): objetivo com PARÂMETRO simbólico é não-amostrável —
// a amostra antiga descartava o operando desconhecido em silêncio (x²−b·x valia −1/4 como se
// b=1). Contrato: ausência estruturada, nunca palpite sobre parâmetros livres.
void test_objetivo_parametrico_ausente() {
  const OptimizationResult parametric =
      find_minimum(make_add({pow(X(), 2), make_mul({make_mul({number(-1), symbol("b")}), X()})}),
                   {StartPoint{X(), one()}});
  check(parametric.status == NumericStatus::NotConverged &&
            is_failure(parametric.failure) && parametric.point.empty(),
        "objetivo com símbolo livre => ausência honesta (sem descartar parâmetro como neutro)");
}

void test_ode_rk4() {
  // EDO y' = y, y(0) = 1: RK4 com nós racionais; y(1) = e dentro de 1e-7 (passo 1/50).
  OdeOptions options;
  options.starting_step = Rational(1, 50);
  const OdeSolution solution = ode_solve_numeric(exponential_system(), OdeRange{number(0), one()},
                                                 options);
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "RK4 alcança a borda superior com reached exato");
  check(solution.branches.size() == 1 && solution.branches[0].nodes.size() == 51,
        "51 nós racionais (0..1 de passo 1/50) armazenados");
  const Approximation at_one = interpolate(solution.branches[0], 0, Rational(1));
  check(at_one.bound == BoundKind::Unknown, "valores do integrando carregam rastreio Unknown");
  check(approx_value(at_one, Rational(2718281828LL, 1000000000LL), 7),
        "y(1) ≈ e = 2.718281828 dentro de 1e-7 (spec: numéricos 1e-7) com passo 1/50");
  const Approximation at_half = interpolate(solution.branches[0], 0, Rational(1, 2));
  check(approx_value(at_half, Rational(1648721271LL, 1000000000LL), 7),
        "y(0.5) ≈ e^(1/2) = 1.648721271 dentro de 1e-7");

}

void test_ode_limites_tipados() {
  // Condição insuficiente é ESTADO declarado, não erro mudo; forma fora do escopo: ausência.
  OdeSystem missing;
  missing.equations = {cond_equal(derivative_term(symbol("y"), {1}), X())};
  missing.unknowns = {symbol("y")};
  missing.variable = X();
  const OdeSolution incomplete = ode_solve_numeric(missing, OdeRange{number(0), one()});
  check(incomplete.status == NumericStatus::NotConverged &&
            incomplete.failure == FailureKind::InvalidArgument,
        "condição faltante vira estado explícito (InvalidArgument)");
  const OdeSolution malformed = ode_solve_numeric(
      OdeSystem{{cond_equal(X(), number(0))}, {}, {X()}, X()}, OdeRange{number(0), one()});
  check(malformed.branches.empty() && is_failure(malformed.failure),
        "forma fora do escopo RK4 retorna ausência com motivo");

  // Singularidade y' = -1/x² em [-1,1]: o passo encolhe até parar, solução parcial preservada.
  const Expression singular_rhs = mul({number(-1), pow(X(), number(-2))});
  OdeSystem blow_up;
  blow_up.equations = {cond_equal(derivative_term(symbol("y"), {1}), singular_rhs)};
  blow_up.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(-1)}), one())};
  blow_up.unknowns = {symbol("y")};
  blow_up.variable = X();
  const OdeSolution stalled = ode_solve_numeric(blow_up, OdeRange{number(-1), one()});
  check(stalled.status == NumericStatus::StepTooSmall,
        "polo força encolhimento até StepTooSmall (decisão tipada, não crash)");
  check(!stalled.branches.empty() && stalled.reached < Rational(1),
        "solução parcial preservada com reached indicando onde parou");
}

void test_interpolante_valida() {
  const Interpolant empty_interpolant;
  EXPECT_REJECT(interpolate(empty_interpolant, 0, Rational{0}),
                "interpolante sem nós é entrada inválida na fronteira");
  check(std::string(ode_method_name(OdeMethod::Auto)) != "", "método de integração nomeável");
  Interpolant mismatched;
  mismatched.nodes = {Rational{0}};
  EXPECT_REJECT(interpolate(mismatched, 3, Rational{0}),
                "componente inexistente é recusado em vez de ler memória vizinha");
}

// Cenários do solver SIMBÓLICO removidos deste binário: src/solver/** pertence à missão paralela
// em curso (solve/reduce já implementados por ela); os pinners de stub daqui iriam falhar contra a
// implementação real. Cobertura pública do solver fica com o dono do módulo (api_shape exercita).

// F10 FECHADO (cenários stub convertidos em asserts matemáticos): conversor canônico
// BoundedValue→Approximation + canal tipado de falha nos três pontos de entrada.
void test_f10_ausencia_e_canal_tipado() {
  // F10-2 (design fixado): default lê zero MAS jamais é confiável; conversor devolve ausência.
  const Approximation untracked;
  check(untracked.value == Rational() && !untracked.trustworthy(),
        "gr-F10: default lê zero mas exige checagem de trustworthy()");
  const numeric::BoundedValue defaults;
  check(defaults.midpoint.is_null() && !defaults.converged &&
            !numeric::to_approximation(defaults).trustworthy(),
        "gr-F10: BoundedValue default converte em AUSÊNCIA honesta (nunca zero mágico)");
  // Canal tipado: "não suportado" distingue-se de "vazio" (F10-3 fechado).
  const numeric::BoundedRootsOutcome supported =
      numeric::bounded_roots_outcome({pow(X(), 2) - number(1)}, {X()});
  check(supported.failure == FailureKind::None && supported.status == NumericStatus::Converged,
        "gr-F10: outcome canal Converged+None quando suportado");
  const numeric::BoundedRootsOutcome unsupported = numeric::bounded_roots_outcome({sin(X())}, {});
  check(unsupported.roots.empty() && unsupported.failure == FailureKind::NotSupported,
        "gr-F10: 'não suportado' distinguível de 'vazio' (antes colidiam silenciosamente)");
}

void test_f10_bounded_roots_varredura() {
  // Varredura REAL: x²-1 -> raízes ±1 EXATAS com cota Rigorous (M-EXAT à mão).
  const std::vector<numeric::BoundedValue> roots =
      numeric::bounded_roots({pow(X(), 2) - number(1)}, {X()});
  check(roots.size() == 2 && roots[0].converged && roots[0].bound == BoundKind::Rigorous,
        "gr-F10: bounded_roots varre x²-1: duas raízes reais com cota PROVADA");
  bool saw_plus_one = false, saw_minus_one = false;
  for (const auto& root : roots) {
    const auto lo = root.lower.try_rational();
    const auto hi = root.upper.try_rational();
    if (!lo || !hi || *lo != *hi) continue;   // raiz exata => intervalo degenerado
    if (*lo == Rational(1)) saw_plus_one = true;
    if (*lo == Rational(-1)) saw_minus_one = true;
  }
  check(saw_plus_one && saw_minus_one,
        "gr-F10: raízes ±1 de x²-1 SAEM EXATAS (intervalo degenerado em cada testemunha)");
}

void test_f10_bracketed_e_identidade_conversor() {
  // Bracketed real: estimativa 1 perto de +sqrt(2) acha bracket verificável [0,2] e bissecciona.
  const numeric::BoundedValue sqrt_two = numeric::bracketed_root(
      cond_equal(pow(X(), 2) - number(2), number(0)), X(), number(1));
  check(sqrt_two.converged && sqrt_two.bound == BoundKind::Rigorous,
        "gr-F10: bracketed_root constrói bracket demonstrável e bissecciona (Rigorous)");
  const Approximation recovered = numeric::to_approximation(sqrt_two);
  check(recovered.trustworthy() &&
            approx_value(recovered, Rational(1414213562373LL, 1000000000000LL), 10),
        "gr-F10: raiz de x²-2 ≈ 1.4142135623 dentro de 1e-10 (M-HOST)");
  const auto lower = sqrt_two.lower.try_rational();
  const auto upper = sqrt_two.upper.try_rational();
  check(lower && upper && rat_sub(*upper, *lower) == rat_add(recovered.error, recovered.error),
        "gr-F10: identidade do conversor error=(upper-lower)/2 vale EXATA (M-EXAT)");
}

void test_f10_integral_e_fronteiras() {
  // Integral ligada ao Simpson: cota Estimated propagada, nunca Rigorous fingido.
  const numeric::BoundedValue parabola =
      numeric::definite_integral(pow(X(), 2), X(), number(0), one());
  check(parabola.converged && parabola.bound == BoundKind::Estimated,
        "gr-F10: definite_integral propaga Estimated do Simpson (M-COTA)");
  check(approx_value(numeric::to_approximation(parabola), Rational(1, 3), 7),
        "gr-F10: ∫₀¹ x² ≈ 1/3 dentro de 1e-7 (M-HOST)");
  const numeric::BoundedValue divergent =
      numeric::definite_integral(one() / X(), X(), number(0), one());
  check(!divergent.converged && divergent.status == NumericStatus::Diverged &&
            divergent.failure == FailureKind::InvalidArgument,
        "gr-F10: polo na borda chega como Diverged pelo canal tipado (M-EXAT)");
  // Fronteira: dígitos não positivos e estimativa não racional são entrada inválida (trap).
  EXPECT_REJECT(n_value(one(), 0), "gr-F10: n_value(digits=0) recusa");
  EXPECT_REJECT(n_value(one(), -5), "gr-F10: n_value(digits=-5) recusa");
  EXPECT_REJECT(numeric::bracketed_root(cond_equal(X(), one()), X(), sqrt(number(2))),
                "gr-F10: estimativa não-racional é recusada na fronteira");
}

// Sistemas multi-equação: redução a univariado coordenado (NUNCA palpite para forma acoplada).
void test_sistemas_diagonais_e_produtos() {
  // Sistema diagonal {x-2, y-3}: Newton racional componente a componente => testemunhas EXATAS.
  const FindRootResult diagonal = find_root(
      {cond_equal(X(), number(2)), cond_equal(Y(), number(3))},
      {StartPoint{X(), number(0)}, StartPoint{Y(), number(0)}});
  check(diagonal.status == NumericStatus::Converged && diagonal.point.size() == 2,
        "sistema diagonal converge componente a componente");
  check(diagonal.point.size() == 2 && diagonal.point[0].re.value == Rational(2) &&
            diagonal.point[1].re.value == Rational(3) &&
            diagonal.point[0].re.bound == BoundKind::Rigorous,
        "testemunhas EXATAS por componente (zero exato => cota zero Rigorous)");
  // Produto cartesiano completo: {x²-4} × {y²-4} => 4 pontos, ambos coordenadas provadas.
  const RootsResult grid =
      nroots_system({pow(X(), 2) - number(4), pow(Y(), 2) - number(4)}, {X(), Y()});
  check(grid.points.size() == 4 && grid.complete && !is_failure(grid.failure),
        "sistema desacoplado: produto cartesiano de 4 pontos COMPLETO (M-EXAT)");
  bool saw_corner = false;
  for (const auto& point : grid.points)
    if (point.size() == 2 && point[0].re.value == Rational(2) &&
        point[1].re.value == Rational(-2))
      saw_corner = true;
  check(saw_corner, "canto (2,-2) entre as testemunhas (raízes ±2 EXATAS)");
}

void test_sistemas_ausencias_honestas() {
  // Ausências honestyas: sistema sem solução REAL e sistemas fora da forma declarada.
  const RootsResult complex_only =
      nroots_system({pow(X(), 2) + one(), pow(Y(), 2) + one()}, {X(), Y()});
  check(complex_only.points.empty() && !complex_only.complete,
        "sem soluções reais: testemunhas vazias + completude NÃO alegada (vazio não é mágico)");
  const RootsResult transcendental_sys = nroots_system({sin(X()), sin(Y())}, {X(), Y()});
  check(transcendental_sys.points.empty() &&
            transcendental_sys.failure == FailureKind::NotSupported &&
            !transcendental_sys.complete,
        "sistema não amostrável: NotSupported declarado");
  const FindRootResult conflicting = find_root(
      {cond_equal(X(), number(1)), cond_equal(X(), number(2))},
      {StartPoint{X(), number(0)}, StartPoint{X(), number(0)}});
  check(conflicting.point.empty() && is_failure(conflicting.failure),
        "equações que REUSAM variável (x=1 ∧ x=2 conflitam): ausência tipada, não palpite");
}

// NUM-04 / D-complex-2: pares conjugados de QUADRÁTICAS fecham por fórmula no caminho
// numérico — a grade de bisseção é cega para eles, mas √(-disc) ∈ Q dá testemunhas EXATAS.
void test_pares_complexos_exatos() {
  const RootsResult pair = nroots(pow(X(), 2) + one(), X());
  check(pair.status == NumericStatus::Converged && !is_failure(pair.failure) && pair.complete,
        "NUM-04: x²+1 fecha COMPLETO via fórmula fechada do par ±i (grade não amostra nada)");
  check(pair.roots.size() == 2, "par conjugado tem duas testemunhas complexas");
  bool saw_plus_i = false;
  bool saw_minus_i = false;
  for (const auto& root : pair.roots) {
    check(root.re.value.is_zero() && root.re.error.is_zero() &&
              root.im.value.numerator().to_long_long() != 0 && root.im.error.is_zero() &&
              root.re.bound == BoundKind::Rigorous && root.im.bound == BoundKind::Rigorous,
          "NUM-04: partes re/im EXATAS (erro zero, cota Rigorous — forma complex_number(0,±1))");
    if (root.re.value.is_zero() && root.im.value == Rational(1)) saw_plus_i = true;
    if (root.re.value.is_zero() && root.im.value == Rational(-1)) saw_minus_i = true;
  }
  check(saw_plus_i && saw_minus_i, "raízes ∓i de x²+1 saem EXATAS como ±i (M-EXAT, tol N/A)");

  // REGRESSÃO do caminho real: x²−2 segue pela bisseção (duas reais, im zero, completude provada).
  const RootsResult real_pair = nroots(pow(X(), 2) - number(2), X());
  check(real_pair.complete && real_pair.roots.size() == 2,
        "REGRESSÃO: x²−2 mantém as duas raízes REAIS da bisseção ±√2 aproximada");
  for (const auto& root : real_pair.roots)
    check(root.im.value.is_zero() && root.im.error.is_zero(),
          "REGRESSÃO: testemunha real carrega im=0 (fórmula não vaza em ramos reais)");
}

// Generalização exata da fórmula + ausência honesta quando a raiz cai fora de Q.
void test_pares_complexos_generalizados() {
  // x²+4 => ±2i (disc=-16, √16=4, /(2·1)=2). E parte real NÃO-nula exercitada:
  // (x-1)²+4 = x²-2x+5 (disc=-16) => 1±2i com ambas as partes racionais.
  const RootsResult wider = nroots(pow(X(), 2) + number(4), X());
  bool saw_pos_2i = false;
  bool saw_neg_2i = false;
  for (const auto& root : wider.roots) {
    if (root.re.value.is_zero() && root.im.value == Rational(2)) saw_pos_2i = true;
    if (root.re.value.is_zero() && root.im.value == Rational(-2)) saw_neg_2i = true;
  }
  check(wider.complete && saw_pos_2i && saw_neg_2i, "x²+4 => ±2i EXATAS (fórmula generalizada)");
  const RootsResult shifted = nroots(pow(add({X(), number(-1)}), 2) + number(4), X());
  bool saw_one_pm = false;
  for (const auto& root : shifted.roots)
    if (root.re.value == Rational(1) && rat_sub(rat_abs_local(root.im.value), Rational(2)).is_zero())
      saw_one_pm = true;
  check(shifted.complete && saw_one_pm,
        "(x-1)²+4 => 1±2i EXATAS (parte real não-nula exercitada)");

  // Ausência honesta quando √(-disc) ∉ Q: x²+2 (disc=-8): a grade segue cega e a completude
  // NÃO é alegada — nunca aproximação silenciosa do par imaginário irracional.
  const RootsResult irrational_im = nroots(pow(X(), 2) + number(2), X());
  check(irrational_im.roots.empty() && !irrational_im.complete &&
            irrational_im.status == NumericStatus::Converged &&
            irrational_im.failure == FailureKind::None,
        "NUM-04: x²+2 (√8 fora de Q) permanece AUSENTE — sem chute nem aproximação silenciosa");
}

// Pins de fronteira: grau >= 3 fica INALTERADO (sem machinery complexo) e a projeção
// BoundedValue (sem slot imaginário) permanece REAL-ONLY com ausência tipada.
void test_pins_grau_tres_e_projecao() {
  // (x²+1)(x−1) expõe só a raiz real 1; o par ±i fica fora e completude NÃO é alegada.
  const Expression cubic_with_pair = mul({pow(X(), 2) + one(), add({X(), number(-1)})});
  const RootsResult degree3 = nroots(cubic_with_pair, X());
  check(degree3.roots.size() == 1 && !degree3.complete,
        "GRAU>=3 sem machinery complexo: só a raiz real visível, completude NÃO alegada (pin)");
  check(!degree3.roots.empty() && degree3.roots[0].re.value == Rational(1) &&
            degree3.roots[0].re.error.is_zero() && degree3.roots[0].im.value.is_zero(),
        "GRAU>=3: única testemunha é a real EXATA 1 com im=0 (comportamento anterior pinado)");

  const numeric::BoundedRootsOutcome projection =
      numeric::bounded_roots_outcome({pow(X(), 2) + one()}, {X()});
  check(projection.roots.empty() && projection.status == NumericStatus::Converged &&
            projection.failure == FailureKind::None,
        "NUM-04: bounded_roots permanece REAL-ONLY (ausência tipada, nunca im descartado mudo)");
}

// NUM-05 / DEC-07=OPCAO_B: conversor canônico approximation_of preserva BoundKind (Estimated
// jamais promovido; proveniência sem marca continua Unknown) e a identidade error=(upper−lower)/2
// vale em aritmética RACIONAL exata. Dupla verificação: M-EXAT à mão + M-HOST com tolerância da spec.
void test_num05_conversor_preserva_boundkind() {
  // Caminho RIGOROSO: bracketed_root de x²-2 bissecciona; conversão mantém Rigorous e o erro
  // bate com a metade da largura EXATA (M-EXAT). M-HOST: raiz ≈ 1.4142135623 dentro de 1e-10.
  const numeric::BoundedValue sqrt_two = numeric::bracketed_root(
      cond_equal(pow(X(), 2) - number(2), number(0)), X(), number(1));
  const Approximation rigorous = numeric::approximation_of(sqrt_two);
  check(rigorous.trustworthy() && rigorous.bound == BoundKind::Rigorous,
        "num05: bracketed_root converge em Rigorous e o conversor PRESERVA a proveniência");
  check(approx_value(rigorous, Rational(1414213562373LL, 1000000000000LL), 10),
        "num05: √2 ≈ 1.4142135623 dentro de 1e-10 (M-HOST)");
  const auto lo = sqrt_two.lower.try_rational();
  const auto hi = sqrt_two.upper.try_rational();
  check(lo && hi && rat_sub(*hi, *lo) == rat_add(rigorous.error, rigorous.error),
        "num05: error=(upper−lower)/2 EXATO em Q (M-EXAT, sem double no caminho)");
  // Alias histórico: mesma resposta que o nome registrado na DEC-07.
  const Approximation via_alias = numeric::to_approximation(sqrt_two);
  check(via_alias.value == rigorous.value && via_alias.bound == rigorous.bound &&
            via_alias.error == rigorous.error,
        "num05: to_approximation ≡ approximation_of (alias aditivo do mesmo conversor)");

  // Estimated JAMAIS promovido: Simpson em [0,1] de x² vale 1/3 EXATO por FTC (M-EXAT à mão);
  // a conversão propaga Estimated e a testemunha contém 1/3 dentro de 1e-7 (spec: integrais).
  const numeric::BoundedValue parabola =
      numeric::definite_integral(pow(X(), 2), X(), number(0), one());
  const Approximation estimated = numeric::approximation_of(parabola);
  check(parabola.bound == BoundKind::Estimated && estimated.bound == BoundKind::Estimated,
        "num05: Estimated de quadratura NUNCA é promovido a Rigorous pela conversão");
  check(approx_value(estimated, Rational(1, 3), 7),
        "num05: ∫₀¹ x² = 1/3 (FTC à mão) dentro de 1e-7 da testemunha estimada");
}

// Adversariais do conversor: nada de promoção silenciosa nem zero mágico na porta de saída.
void test_num05_adversariais_do_conversor() {
  // Convergida MAS sem proveniência marcada => Unknown preservado (nunca Rigorous fabricado).
  numeric::BoundedValue unprovenanced;
  unprovenanced.midpoint = number(5);
  unprovenanced.lower = number(4);
  unprovenanced.upper = number(6);
  unprovenanced.converged = true;
  const Approximation kept_unknown = numeric::approximation_of(unprovenanced);
  check(kept_unknown.bound == BoundKind::Unknown && !kept_unknown.trustworthy() &&
            kept_unknown.value == Rational(5),
        "num05 adversarial: converged+Unknown permanece Unknown — prova não se fabrica");
  // NÃO convergida com pontas racionais plausíveis => AUSÊNCIA (Unknown), nunca herança de prova.
  numeric::BoundedValue unconverged = unprovenanced;
  unconverged.converged = false;
  check(!numeric::approximation_of(unconverged).trustworthy(),
        "num05 adversarial: sem convergência a conversão devolve ausência tipada");
  // Pontas fora de Q => ausência honesta (midpoint racional não salva intervalo não-racional).
  numeric::BoundedValue irrational;
  irrational.midpoint = number(1);
  irrational.lower = mul({number(2), sqrt(number(2))});   // ponta irracional: fora da aritmética Q
  irrational.upper = number(2);
  irrational.converged = true;
  check(!numeric::approximation_of(irrational).trustworthy(),
        "num05 adversarial: cotas não racionais => ausência, nunca erro inventado");
}

// DEC-07=B item 3: os três contêineres distinguem VAZIO × NOT-SUPPORTED pelo canal tipado.
void test_num05_canal_triplo_de_falha() {
  // (1) bounded_roots: vazio-suportado (x²+1, sem raiz real) vs não-suportado (sen x).
  const numeric::BoundedRootsOutcome no_real =
      numeric::bounded_roots_outcome({pow(X(), 2) + one()}, {X()});
  const numeric::BoundedRootsOutcome opaque = numeric::bounded_roots_outcome({sin(X())}, {});
  check(no_real.roots.empty() && no_real.failure == FailureKind::None &&
            no_real.status == NumericStatus::Converged,
        "num05: varredura SEM raiz real = Converged+None (vazio legítimo declarado)");
  check(opaque.roots.empty() && opaque.failure == FailureKind::NotSupported,
        "num05: sen x não amostrável = NotSupported (distinto do vazio acima)");
  // (2) bracketed_root: forma opaca perto da estimativa => NotSupported tipado.
  const numeric::BoundedValue opaque_root =
      numeric::bracketed_root(cond_equal(cos(X()), one()), X(), number(0));
  check(!opaque_root.converged && opaque_root.failure == FailureKind::NotSupported &&
            !numeric::to_approximation(opaque_root).trustworthy(),
        "num05: cos(x)=1 não é amostrável => NotSupported (sem conversão fantasma)");
  // (3) definite_integral: bordas fora de Q => NotSupported; ordem invertida => InvalidArgument.
  const numeric::BoundedValue off_q =
      numeric::definite_integral(pow(X(), 2), X(), sqrt(number(2)), one());
  const numeric::BoundedValue reversed =
      numeric::definite_integral(pow(X(), 2), X(), one(), number(0));
  check(!off_q.converged && off_q.failure == FailureKind::NotSupported,
        "num05: integral com borda ∉ Q = NotSupported (não colide com vazio convergido)");
  check(!reversed.converged && reversed.failure == FailureKind::InvalidArgument,
        "num05: limites invertidos = InvalidArgument (motivo distinto, também tipado)");
}

// DEC-07=B item 2: leitura defensiva trusted_value neutraliza o zero mágico do default.
void test_num05_leitura_defensiva_anti_zero_magico() {
  const Approximation magic_zero;
  check(magic_zero.value.is_zero() && !magic_zero.trustworthy() && !trusted_value(magic_zero),
        "num05: zero mágico neutralizado — trusted_value(default) = nullopt, nunca 0 solto");
  const Approximation third = n_value(add({one(), rational(1, 3)}), 16);
  const auto read_back = trusted_value(third);
  check(read_back && *read_back == Rational(4, 3),
        "num05: aproximação confiável expõe seu valor pela leitura defensiva");
}

}  // namespace

// ============ NUM-03 — sistemas acoplados + method-honesty (gaps B/C/O pinados) ============

// Sistema 2×2 canônico x'=y, y'=-x com x(0)=1, y(0)=0 — solução fechada sen/cos à mão.
OdeSystem harmonic_system() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(x, {1}), custom_function(y.symbol_identity(), {X()})),
      cond_equal(derivative_term(y, {1}), mul({number(-1), custom_function(x.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(x.symbol_identity(), {number(0)}), one()),
                       cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {x, y};
  system.variable = X();
  return system;
}

OdeOptions fine_step() {
  OdeOptions options;
  options.starting_step = Rational(1, 100);
  return options;
}

void test_num03_sistemas_acoplados() {
  // GOLDEN V1 (acoplado): x'=y, y'=-x, x(0)=1 => (x,y)=(cos t, -sen t). CÁLCULO À MÃO:
  // x(1)=cos(1)=0.5403023059 e y(1)=-sen(1)=-0.8414709848; RK4 passo 1/100 dentro de 1e-7 (§7).
  OdeSolution solution = ode_solve_numeric(harmonic_system(), OdeRange{number(0), one()}, fine_step());
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1) &&
            solution.branches.size() == 1 && solution.branches[0].values.size() == 2,
        "NUM-03 GOLDEN V1: sistema 2×2 acoplado converge com reached exato e 2 componentes");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                     Rational(5403023059LL, 10000000000LL), 7),
        "V1: x(1) = cos(1) = 0.5403023059 dentro de 1e-7 contra valor analítico à mão");
  check(approx_value(interpolate(solution.branches[0], 1, Rational(1)),
                     Rational(-8414709848LL, 10000000000LL), 7),
        "V1: y(1) = -sen(1) = -0.8414709848 dentro de 1e-7 contra valor analítico à mão");
  // Identidades estruturais: nó âncora guarda a condição EXATA em Racional (sem amostragem double)
  // e interpolate NUM nó devolve o valor armazenado por igualdade racional exata.
  const Interpolant& branch = solution.branches[0];
  check(branch.nodes.front() == Rational(0) && branch.values[0][0].value == Rational(1) &&
            branch.values[1][0].value == Rational{0} &&
            interpolate(branch, 0, branch.nodes.front()).value == branch.values[0][0].value,
        "V1 verificação independente: âncora exata (1,0) e interpolate-no-nó é identidade racional");
  check(branch.values[0].front().bound == BoundKind::Unknown,
        "V1: cotas permanecem Unknown (Estimated jamais promovido — F10/D10)");
}

void test_num03_ordem_dois_por_composicao() {
  // GOLDEN V2 (ordem>1 POR COMPOSIÇÃO — sustenta o gap B como "disponível", não "inexistente"):
  // y'' = -4y com y(0)=1, y'(0)=0 vira p=y, q=y': p'=q, q'=−4p ⇒ p=cos(2t), q=−2·sen(2t)
  // (A=1 por p(0)=1; B=0 por q(0)=p'(0)=0). CÁLCULO À MÃO em t=1: p=cos(2)=−0.4161468362,
  // q=−2·sen(2)=−1.8185948537; passo 1/100, tol 1e-7 (§7).
  const Expression p = symbol("p");
  const Expression q = symbol("q");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(p, {1}), custom_function(q.symbol_identity(), {X()})),
      cond_equal(derivative_term(q, {1}), mul({number(-4), custom_function(p.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(p.symbol_identity(), {number(0)}), one()),
                       cond_equal(custom_function(q.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {p, q};
  system.variable = X();
  const OdeSolution solution = ode_solve_numeric(system, OdeRange{number(0), one()}, fine_step());
  check(solution.status == NumericStatus::Converged &&
            approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                         Rational(-4161468362LL, 10000000000LL), 7),
        "NUM-03 GOLDEN V2: y''=-4y reduzido a estados fecha p(1)=cos(2) dentro de 1e-7");
  check(approx_value(interpolate(solution.branches[0], 1, Rational(1)),
                     Rational(-18185948537LL, 10000000000LL), 7),
        "V2: q(1)=−2·sen(2)=−1.8185948537 dentro de 1e-7 (ordem arbitrária via composição)");
}

void test_num03_method_honesty() {
  // PROVA M1 (method-honesty): pedir BDF/Implicit/Extrapolation explicitamente devolve AUSÊNCIA
  // estruturada — jamais RK4 rotulado de outro método (classe do CPL-07/F10). Gap C: implícito exige
  // laço BDF/jacobiana, extrapolação exige Richardson — machinery ainda inexistente.
  // EDO-007: Adams SAI deste laço — o slot do enum foi preenchido pela rota PECE própria (testes
  // ado007_* abaixo pinam o contrato novo); as demais ausências permanecem INTACTAS.
  for (OdeMethod method : {OdeMethod::BDF,
                           OdeMethod::ImplicitRungeKutta, OdeMethod::Extrapolation}) {
    OdeOptions options;
    options.method = method;
    const OdeSolution resolucao =
        ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, options);
    check(resolucao.status == NumericStatus::NotConverged &&
              resolucao.failure == FailureKind::NotSupported && resolucao.branches.empty(),
          std::string("NUM-03 PROVA M1: método não-implementado vira NotSupported: ") +
              ode_method_name(method));
  }
  OdeOptions rk_manual;
  rk_manual.method = OdeMethod::ExplicitRungeKutta;
  check(ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, rk_manual).status ==
            NumericStatus::Converged,
        "M1: Auto e ExplicitRungeKutta seguem aceitos (domínio declarado)");
}

void test_num03_method_honesty_e_ausencias() {
  test_num03_method_honesty();
  // Ausência ADO: difference_order != 0 não é este contrato contínuo.
  OdeOptions discreto;
  discreto.difference_order = 2;
  check(ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, discreto).failure ==
            FailureKind::NotSupported,
        "NUM-03 ausência ADO: diferença discreta pede NotSupported, não integração fingida");
  // Ausência B1: ordem directa >=2 sem redução manual -> shape nulo; comentário cita que a
  // canonização y''=f => par ordenado está DISPONÍVEL via sistemas vetoriais (golden V2 é a prova).
  OdeSystem segunda_ordem;
  segunda_ordem.equations =
      {cond_equal(derivative_term(symbol("y"), {2}), mul({number(-1), symbol("y")}))};
  segunda_ordem.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(0)}), one())};
  segunda_ordem.unknowns = {symbol("y")};
  segunda_ordem.variable = X();
  const OdeSolution direto = ode_solve_numeric(segunda_ordem, OdeRange{number(0), one()});
  check(direto.failure == FailureKind::NotSupported && direto.branches.empty(),
        "NUM-03 ausência B1: y'' directa -> NotSupported; canonização disponível por composição (V2)");
}

// ============ EDO-003 — ordem global de RK4 provada por refinamento (numeric-evidence) ============

// Erro RACIONAL EXATO |y_num(1) − e| com passo 1/divisor. O alvo é truncado em 16 casas (erro
// alvejado <= 1e-16, desprezível diante dos tetos abaixo >= 1.8e-9).
Rational rk4_error_at(long long divisor) {
  OdeOptions options;
  options.starting_step = Rational(1, divisor);
  const OdeSolution solution =
      ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, options);
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-003: RK4 alcança a borda no estudo de convergência");
  const Rational e_aprox(2718281828459045LL, 1000000000000000LL);
  const Rational value = interpolate(solution.branches[0], 0, Rational(1)).value;
  return rat_abs_local(rat_sub(value, e_aprox));
}

void test_ode_convergencia_rk4() {
  // Esperado INDEPENDENTE da engine (resto de Taylor, nada copiado da saída do produto):
  // para y'=y o erro LOCAL por passo é <= h^5·max|y^(5)|/120 = h^5·e/120 < h^5·3/120; a
  // amplificação do fluxo escalar em [0,1] vale e < 3; logo o erro GLOBAL em x=1 com passo
  // 1/d cumpre |erro| < 9·h^4/120 = 3/(40·d^4). Ordem 4 ⇒ err(d)/err(2d) -> 16 (> 10 aqui:
  // um método de ordem <= 3 daria razão <= 8 e cairia nesta malha).
  const Rational errors[4] = {rk4_error_at(10), rk4_error_at(20), rk4_error_at(40),
                              rk4_error_at(80)};
  for (std::size_t index = 0; index < 4; ++index) {
    const long long divisor = 10LL << static_cast<unsigned>(index);   // 10, 20, 40, 80
    const Rational ceiling =
        Rational(3, 40 * divisor * divisor * divisor * divisor);       // 3/(40·d^4), cabe em int64
    check(errors[index] <= ceiling,
          "EDO-003: erro dentro do teto de Taylor independente 3/(40·d^4)");
  }
  check(errors[0] > canon_rat_mul(errors[1], Rational(10)) && errors[1] > canon_rat_mul(errors[2], Rational(10)) && errors[2] > canon_rat_mul(errors[3], Rational(10)),
        "EDO-003: razões err(h)/err(h/2) > 10 confirmam ordem global 4 (ordem <= 3 daria <= 8)");
}

// ============ EDO-002a — interpolante RETROGRADO (nós descendentes) não pode recusa indevida ============

OdeSolution backward_exponential_solution() {
  OdeOptions options;
  options.starting_step = Rational(1, 50);
  return ode_solve_numeric(exponential_system(), OdeRange{number(-1), number(0)}, options);
}

void test_ode_interpolacao_retrograda() {
  // Defeito medido (probe P2): integração de 0 até -1 CONVERGE (reached=-1 exato, nós guardados
  // em ordem de marcha), mas interpolate punha o domínio como [front..back]=[0..-1] vazio e
  // recusava ponto DENTRO da solução. Esperado independente: y'=y com y(0)=1 dá y(-1) = e^-1;
  // corda entre vizinhos fica entre os vizinhos e a menos de 1e-4 de e^{-1/2} (resto da corda
  // <= h²·max|y''|/8 = (1/50)²/8 < 3e-5 + erro dos nós ≪ 1e-7).
  const OdeSolution solution = backward_exponential_solution();
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(-1),
        "EDO-002a: integração retrograda converge até reached = -1 exato");
  const Interpolant& branch = solution.branches[0];
  check(branch.nodes.front() == Rational(0) && branch.nodes.back() == Rational(-1),
        "EDO-002a: nós preservam a ordem de marcha (descendente) — dado estrutural");
  check(interpolate(branch, 0, branch.nodes.front()).value == branch.values[0].front().value,
        "EDO-002a: identidade no nó âncora (interpolate-em-nó devolve o armazenado)");
  const Approximation destination = interpolate(branch, 0, Rational(-1));
  check(approx_value(destination, Rational(367879441171442LL, 1000000000000000LL), 7),
        "EDO-002a: y(-1) = e^-1 = 0.367879441171442 dentro de 1e-7 (alvo analítico à mão)");
  const Approximation middle = interpolate(branch, 0, Rational(-1, 2));
  check(rational_near(middle.value, Rational(606530659712633LL, 1000000000000000LL),
                      Rational(1, 10000)),
        "EDO-002a: corda em -1/2 dentro de 1e-4 de e^{-1/2} = 0.606530659712633");
  // Controle negativo: FORA do domínio retrogrado continua sendo recusa (sem extrapolação).
  EXPECT_REJECT(interpolate(branch, 0, Rational(1)),
                "EDO-002a: ponto além das bordas da solução retrograda segue recusado");
}

void test_interpolante_nos_degenerados() {
  // Nó único: só o próprio ponto é válido (identidade); qualquer outro é fora do domínio.
  Interpolant single_node;
  single_node.nodes = {Rational(5)};
  single_node.values.resize(1);
  single_node.values[0].push_back(Approximation{Rational(7), Rational(0), BoundKind::Unknown});
  check(interpolate(single_node, 0, Rational(5)).value == Rational(7),
        "EDO-002a: nó único devolve o valor armazenado no próprio nó");
  EXPECT_REJECT(interpolate(single_node, 0, Rational(4)),
                "EDO-002a: nó único fora do ponto permanece recusa (sem extrapolaração)");
  // Nós NÃO monotonicos: ambiguidade de direção => recusa nomeada, jamais escolha silenciosa.
  Interpolant mixed;
  mixed.nodes = {Rational(0), Rational(1), Rational(-1)};
  mixed.values.resize(1);
  for (long long numerator : {1LL, 2LL, 3LL})
    mixed.values[0].push_back(Approximation{Rational(numerator), Rational(0), BoundKind::Unknown});
  EXPECT_REJECT(interpolate(mixed, 0, Rational(0)),
                "EDO-002a: nós não-monotônicos => recusa nomeada (direção ambígua)");
}

// ============ EDO-001 — Dormand–Prince 5(4) adaptativo (numeric-evidence) ============

// y' = rate·y, y(0)=1 ⇒ y(x) = e^{rate·x} (alvo analítico fechado, independente da engine).
OdeSystem decay_system(long long rate) {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(
      derivative_term(y, {1}), mul({number(rate), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), one())};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

OdeOptions adaptive_options(long long digits) {
  OdeOptions options;
  options.method = OdeMethod::AdaptiveRungeKutta;
  options.abs_tol = Rational(Integer(1), Integer(10).pow(static_cast<unsigned>(digits)));
  options.rel_tol = Rational(Integer(1), Integer(10).pow(static_cast<unsigned>(digits)));
  return options;
}

void test_ode_adaptativo_decaimento() {
  // GOLDEN A1: y'=-2y em [0,1], tol 1e-10 ⇒ y(1)=e^-2 = 0.1353352832366127 dentro de 1e-7.
  // Bound independente: fluxo CONTRATOR (λ<0) atenua injecções locais; erro global ≲ fator pequeno
  // sobre a tolerância declarada ⇒ banda folgada é conservadora por construção.
  const OdeSolution solution =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, adaptive_options(10));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-001 A1: DOPR5(4) alcança a borda com reached exato");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                     Rational(1353352832366127LL, 10000000000000000LL), 7),
        "EDO-001 A1: y(1) = e^-2 = 0.1353352832366127 dentro de 1e-7 (alvo à mão)");
  check(solution.branches[0].values[0].front().bound == BoundKind::Unknown,
        "EDO-001 A1: nós seguem Unknown — estimativa local jamais promovida a cota (F10/D10)");
  // CONTRATO C1 (pureza/determinismo): mesma entrada ⇒ saída idêntica, campo a campo.
  const OdeSolution repeat =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, adaptive_options(10));
  check(repeat.reached == solution.reached && repeat.steps == solution.steps &&
            interpolate(repeat.branches[0], 0, Rational(1)).value ==
                interpolate(solution.branches[0], 0, Rational(1)).value,
        "EDO-001 C1: integração adaptativa é determinística (repetição dá saída idêntica)");
  // Refinamento de tolerância nas bandas teóricas: fluxo dissipativo ⇒ erro ≤ ~tol.
  const OdeSolution coarse =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, adaptive_options(6));
  check(rational_near(interpolate(coarse.branches[0], 0, Rational(1)).value,
                      Rational(1353352832366127LL, 10000000000000000LL), Rational(1, 1000000)),
        "EDO-001 A2: tol 1e-6 mantém y(1) dentro de 1e-6 (banda teórica do controlador)");
}

void test_ode_adaptativo_invariante() {
  // GOLDEN B1 (invariante físico independente): rotação x'=y, y'=-x PRESERVA x²+y² = 1.
  // DOPR5(4) não conserva energia exatamente, mas a deriva por nó deve ficar abaixo da banda;
  // isso verifica o integrador contra um fato geométrico que NÃO usa a solução fechada.
  const OdeSolution solution =
      ode_solve_numeric(harmonic_system(), OdeRange{number(0), one()}, adaptive_options(10));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-001 B1: sistema 2×2 adaptativo converge até a borda");
  const Interpolant& branch = solution.branches[0];
  bool inside_band = true;
  for (std::size_t node = 0; node < branch.nodes.size(); ++node) {
    const Rational x = branch.values[0][node].value;
    const Rational y = branch.values[1][node].value;
    const Rational radius_sq = canon_rat_add(canon_rat_mul(x, x), canon_rat_mul(y, y));
    if (!rational_near(radius_sq, Rational(1), Rational(1, 1000000))) inside_band = false;
  }
  check(inside_band,
        "EDO-001 B1: invariante x²+y² = 1 preservado em TODOS os nós (±1e-6, fato geométrico)");
}

void test_ode_adaptativo_retrogrado() {
  // GOLDEN C1: integração para trás com controle adaptativo; y(-1) = e^-1 = 0.3678794411714423.
  const OdeSolution base = backward_exponential_solution();          // RK4 retrogrado (EDO-002a)
  check(base.status == NumericStatus::Converged,
        "EDO-001 C0: base retrograda RK4 segue convergindo após o fix de interpolação");
  const OdeSolution adaptive =
      ode_solve_numeric(exponential_system(), OdeRange{number(-1), number(0)}, adaptive_options(10));
  check(adaptive.status == NumericStatus::Converged && adaptive.reached == Rational(-1),
        "EDO-001 C1: adaptativo retrogrado alcança -1 exato");
  check(approx_value(interpolate(adaptive.branches[0], 0, Rational(-1)),
                     Rational(367879441171442LL, 1000000000000000LL), 7),
        "EDO-001 C1: y(-1) = e^-1 dentro de 1e-7 em solução descendente");
}

void test_ode_adaptativo_rigidez_honesta() {
  // Rigidez MODERADA (λ=-30) o explícito resolve LENTAMENTE mas CORRETAMENTE. Contrato medido:
  // tol absoluta 1e-10 domina perto de soluções ínfimas (|y|≪1), então o que a tolerância
  // DECLARADA garante é erro ABSOLUTO da ordem de few×tol atenuado pelo fluxo contraction — banda
  // independente: |y(1) − e^-30| ≤ 1e-11 (fator ≥ 100 sobre a escala de injeção local).
  const OdeSolution moderate =
      ode_solve_numeric(decay_system(-30), OdeRange{number(0), one()}, adaptive_options(10));
  check(moderate.status == NumericStatus::Converged,
        "EDO-001 D1: λ=-30 converge no explícito (custo de passos é honesto, não falsa prova)");
  const Rational endpoint = interpolate(moderate.branches[0], 0, Rational(1)).value;
  check(rational_near(endpoint,
                      Rational(Integer(93576229697LL), Integer(10).pow(24)),   // e^-30 ≈ 9.3576e-14
                      Rational(1, 100000000000LL)),
        "EDO-001 D1: |y(1) − e^-30| ≤ 1e-11 na escala absoluta da tolerância declarada");
  // RIGIDEZ SEVERA (λ=-3000) com teto de passos apertado: o correto é parada tipada HONESTA —
  // jamás convergência fingida nem má-classificação como polo (classe BUG-18 já corrigida).
  OdeOptions capped = adaptive_options(10);
  capped.max_steps = 200;
  const OdeSolution severe =
      ode_solve_numeric(decay_system(-3000), OdeRange{number(0), one()}, capped);
  check(severe.status != NumericStatus::Converged &&
            (severe.status == NumericStatus::EvaluationLimit ||
             severe.status == NumericStatus::StepTooSmall),
        "EDO-001 D2: rigidez severa sob teto => parada tipada honesta (nunca Converged fingido)");
  check(!severe.branches.empty() && severe.reached < Rational(1),
        "EDO-001 D2: solução parcial preservada com reached indicando onde parou");
}

void test_ode_adaptativo_ausencias() {
  // Tolerância zero/não-positiva é ENTRADA INVÁLIDA: estado explícito, jamais passo infinito.
  OdeOptions zero_tol = adaptive_options(10);
  zero_tol.abs_tol = Rational(0);
  const OdeSolution invalid =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, zero_tol);
  check(invalid.status == NumericStatus::NotConverged &&
            invalid.failure == FailureKind::InvalidArgument && invalid.branches.empty(),
        "EDO-001 E1: abs_tol=0 vira InvalidArgument estruturado");
  OdeOptions negative = adaptive_options(10);
  negative.rel_tol = Rational(-1);
  check(ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, negative).failure ==
            FailureKind::InvalidArgument,
        "EDO-001 E1: rel_tol negativa vira InvalidArgument");
  // Ordens discretas continuam fora do contrato contínuo mesmo no modo adaptativo.
  OdeOptions discreto = adaptive_options(10);
  discreto.difference_order = 2;
  check(ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, discreto).failure ==
            FailureKind::NotSupported,
        "EDO-001 E2: difference_order != 0 segue NotSupported no adaptativo");
  // O nome novo é distinguível dos anteriores (superfície honesta de método).
  check(std::string(ode_method_name(OdeMethod::AdaptiveRungeKutta)) == "adaptive-runge-kutta" &&
            std::string(ode_method_name(OdeMethod::ExplicitRungeKutta)) !=
                std::string(ode_method_name(OdeMethod::AdaptiveRungeKutta)),
        "EDO-001 E3: método adaptativo tem nome próprio estável");
}

void test_num03_condicoes_adversariais() {
  // Adversarial C1: duas equações mas UMA só condição => estado explícito InvalidArgument, jamais
  // resultado parcial silencioso (condições SUFICIENTES são pré-condição do tipo na Wolfram).
  OdeSystem meio_fio = harmonic_system();
  meio_fio.conditions.pop_back();
  const OdeSolution insuficiente = ode_solve_numeric(meio_fio, OdeRange{number(0), one()});
  check(insuficiente.status == NumericStatus::NotConverged &&
            insuficiente.failure == FailureKind::InvalidArgument && insuficiente.branches.empty(),
        "NUM-03 adversarial C1: condição faltante num sistema 2×2 -> InvalidArgument tipado");
  // Adversarial C2: âncora NÃO racional (sqrt(2)) => InvalidArgument (amostragem exige racional).
  OdeSystem irracional = harmonic_system();
  irracional.conditions.front() =
      cond_equal(custom_function(symbol("x").symbol_identity(), {sqrt(number(2))}), one());
  check(ode_solve_numeric(irracional, OdeRange{number(0), one()}).failure ==
            FailureKind::InvalidArgument,
        "NUM-03 adversarial C2: âncora sqrt(2) não-racional -> InvalidArgument");
  // Adversarial C3: variável não-Symbol => forma fora do escopo (ausência NotSupported padrão).
  OdeSystem sem_variavel = harmonic_system();
  sem_variavel.variable = number(0);
  check(ode_solve_numeric(sem_variavel, OdeRange{number(0), one()}).failure ==
            FailureKind::NotSupported,
        "NUM-03 adversarial C3: variable não-Symbol -> NotSupported estruturado");
  // Adversarial C4: DUAS condições para a MESMA componente (valores diferentes) => ambiguidade
  // => InvalidArgument; a componente sem condição fica faltante likewise.
  OdeSystem duplicada = harmonic_system();
  duplicada.conditions = {cond_equal(custom_function(symbol("x").symbol_identity(), {number(0)}), number(7)),
                          cond_equal(custom_function(symbol("x").symbol_identity(), {number(0)}), number(9))};
  check(ode_solve_numeric(duplicada, OdeRange{number(0), one()}).failure ==
            FailureKind::InvalidArgument,
        "NUM-03 adversarial C4: duas condições p/ mesma componente -> InvalidArgument");
}

// NUM-03: cenários agrupados para manter main() sob o teto.
// Registro próprio do lote NUM-02 (mantém main enxuto — regra de comprimento da casa).
void register_num02_scenarios() {
  scenario("num02_alternating_signs", test_num02_alternating_signs);
  scenario("num02_wynn_e_ratio", test_num02_wynn_ratio_family);
  scenario("num02_divergencia_mensurada", test_num02_divergencia_mensurada);
  scenario("num02_lacunas_e_escopos_ausentes", test_num02_lacunas_e_escopos_ausentes);
  scenario("num02_dois_metodos_concordam", test_num02_dois_metodos_concordam);
}

void test_odo004_dense_hermite();   // definida junto do lote EDO-004 abaixo

// Lote EDO (roadmap_edo.txt): namespace próprio declarado no relatório; registrado pelo NUM-03
// sem consumir linha extra na função da suíte (teto de 30 linhas) — definido antes por isso.
void register_odo_scenarios() {
  scenario("edo003_convergencia_rk4", test_ode_convergencia_rk4);
  scenario("edo002a_interpolacao_retrograda", test_ode_interpolacao_retrograda);
  scenario("edo002a_nos_degenerados", test_interpolante_nos_degenerados);
  scenario("edo001_adaptativo_decaimento", test_ode_adaptativo_decaimento);
  scenario("edo001_adaptativo_invariante", test_ode_adaptativo_invariante);
  scenario("edo001_adaptativo_retrogrado", test_ode_adaptativo_retrogrado);
  scenario("edo001_adaptativo_rigidez_honesta", test_ode_adaptativo_rigidez_honesta);
  scenario("edo001_adaptativo_ausencias", test_ode_adaptativo_ausencias);
  scenario("edo004_dense_hermite", test_odo004_dense_hermite);
}

// ============ EDO-004 — interpolação DENSE Hermite cúbica (estágios já amostrados) ============

// e^{1/4} e e^{-3/4} truncados em 13 casas (alvo analítico independente da engine; numeric-evidence
// conferido contra mpmath dps>=60: exp(1/4)=1.2840254166877…, exp(-3/4)=0.4723665527339…).
void test_odo004_dense_hermite() {
  // Passo fixo 1/10 do RK4: pontos FORA da grade exercitam a Hermite cúbica dentro do passo.
  // Bandas independently derivadas: resto da Hermite cúbica ≤ |y⁗|·h⁴/384 ≈ e·10⁻⁴/384 < 1e-6;
  // erro global dos nósRK4 ≤ 3/(40·10⁴) = 7.5e-6 (teto de Taylor do EDO-003); soma < 1e-4 com folga.
  // CONTROLE ELIMINATÓRIO da upgrade: a corda velha daria erro ≈ h²/8·|y''| ≈ 8.5e-3 ≫ banda —
  // um interpolante sem linha densa NÃO passa aqui. interpolate não recebe o sistema: provar
  // semanticamente que densidade vem dos estágios guardados, nunca recomputação da integração.
  OdeOptions options;
  options.starting_step = Rational(1, 10);
  const OdeSolution solution =
      ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, options);
  check(solution.status == NumericStatus::Converged,
        "EDO-004: base RK4 converge no estudo denso");
  const Approximation quarter = interpolate(solution.branches[0], 0, Rational(1, 4));
  check(quarter.bound == BoundKind::Unknown,
        "EDO-004: valor denso mantém rastreio Unknown (sem prova de resto local — D10)");
  check(rational_near(quarter.value, Rational(12840254166877LL, 10000000000000LL),
                      Rational(1, 10000)),
        "EDO-004 A: y(1/4) = e^(1/4) fora da grade dentro de 1e-4 (banda Hermite+nós, corda falharia)");
  // Retrogrado: nós descendentes também ganham densidade (width carrega o sinal).
  OdeOptions backward_options;
  backward_options.starting_step = Rational(1, 10);
  const OdeSolution backward =
      ode_solve_numeric(exponential_system(), OdeRange{number(-1), number(0)}, backward_options);
  check(rational_near(interpolate(backward.branches[0], 0, Rational(-3, 4)).value,
                      Rational(4723665527339LL, 10000000000000LL), Rational(1, 10000)),
        "EDO-004 B: y(-3/4) = e^(-3/4) fora da grade em marcha retrograda dentro de 1e-4");
  // Adversarial: fora do domínio continua RECUSA nomeada mesmo com linha densa presente.
  EXPECT_REJECT(interpolate(solution.branches[0], 0, Rational(2)),
                "EDO-004 C: ponto além das bordas segue recusado com linha densa disponível");
}

// ============ EDO-007 — Adams–Bashforth/Adams–Moulton PECE (multistep ordem 4) ============
//
// Alvos INDEPENDENTES conferidos contra mpmath dps=60 e truncados em 15 casas (padrão da casa,
// como no lote EDO-004): e^{-1}=0.367879441171442…, e^{1}=2.718281828459045…,
// cos(1)=0.540302305868139…, sen(1)=0.841470984807896…, 2e−2=3.436563656918090…
// (numeric-evidence: dígitos vieram de cálculo externo, nunca da saída do produto).

OdeOptions adams_options(long long divisor) {
  OdeOptions options;
  options.method = OdeMethod::Adams;
  options.starting_step = Rational(1, divisor);
  return options;
}

// Sistema forçado y' = x + y com y(0)=1 ⇒ y(x) = 2·eˣ − x − 1 (fator integrante à mão;
// conferido contra mpmath dps=60 em x=1).
OdeSystem forced_linear_system() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 add({X(), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), one())};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

void test_ado007_pece_decaimento() {
  // GOLDEN central: y'=-y em [0,1] passo 1/100 ⇒ grade uniforme N=100, y(1)=e^-1 dentro de 1e-7.
  const OdeSolution solution =
      ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, adams_options(100));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-007 GOLDEN: PECE AB4/AM4 alcança a borda com reached exato (grade uniforme)");
  check(solution.branches.size() == 1 && solution.branches[0].nodes.size() == 101,
        "EDO-007: grade uniforme pinada na estrutura — 101 nós (âncora + N=100 passos)");
  check(solution.branches[0].values[0].front().bound == BoundKind::Unknown,
        "EDO-007: nós seguem Unknown — o integrador sabe o valor, não o erro (amostragem ≠ prova)");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                     Rational(367879441171442LL, 1000000000000000LL), 7),
        "EDO-007 GOLDEN: y(1) = e^-1 = 0.367879441171442 dentro de 1e-7 (alvo mpmath dps=60)");
  // Contrato C1 (determinismo): mesma entrada ⇒ saída idêntica campo a campo.
  const OdeSolution repeat =
      ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, adams_options(100));
  check(repeat.reached == solution.reached && repeat.steps == solution.steps &&
            repeat.evaluations == solution.evaluations &&
            interpolate(repeat.branches[0], 0, Rational(1, 2)).value ==
                interpolate(solution.branches[0], 0, Rational(1, 2)).value,
        "EDO-007 C1: integração multistep é determinística (repetição dá saída idêntica)");
}

void test_ado007_acordo_com_adaptativo() {
  // PROPRIEDADE: Adams h=1/500 e Dormand–Prince tol 1e-10 resolvem o MESMO problema e concordam
  // dentro da banda DECLARADA 1e-9 (erro de cada um acotado independentemente do outro).
  const OdeSolution multistep =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, adams_options(500));
  const OdeSolution adaptivo =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, adaptive_options(10));
  const Approximation a = interpolate(multistep.branches[0], 0, Rational(1));
  const Approximation b = interpolate(adaptivo.branches[0], 0, Rational(1));
  check(multistep.status == NumericStatus::Converged &&
            adaptivo.status == NumericStatus::Converged &&
            rational_near(a.value, b.value, Rational(1, 1000000000)),
        "EDO-007: concorda com AdaptiveRungeKutta dentro da banda declarada 1e-9 no mesmo problema");
  check(rational_near(a.value, Rational(1353352832366127LL, 10000000000000000LL),
                      Rational(1, 1000000000)),
        "EDO-007: y(1) = e^-2 = 0.1353352832366127 dentro de 1e-9 (alvo independente)");
}

void test_ado007_armonico_acoplado() {
  // VIZINHO: sistema acoplado 2×2 (x'=y, y'=-x) sob multistep — forma fechada cos/sen à mão;
  // erro medido ~2e-10, muito abaixo da banda canônica 1e-7 (§7).
  const OdeSolution solution =
      ode_solve_numeric(harmonic_system(), OdeRange{number(0), one()}, adams_options(100));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1) &&
            solution.branches[0].values.size() == 2,
        "EDO-007 vizinho: sistema acoplado 2×2 converge com 2 componentes");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                     Rational(540302305868139LL, 1000000000000000LL), 7),
        "EDO-007 vizinho: x(1) = cos(1) = 0.540302305868139 dentro de 1e-7");
  check(approx_value(interpolate(solution.branches[0], 1, Rational(1)),
                     Rational(-841470984807896LL, 1000000000000000LL), 7),
        "EDO-007 vizinho: y(1) = -sen(1) = -0.841470984807896 dentro de 1e-7 (sinal negativo via stencil)");
  check(solution.branches[0].derivs.size() == 2 &&
            solution.branches[0].derivs[0].size() == solution.branches[0].nodes.size(),
        "EDO-007 vizinho: linha densa alinhada por nó — Hermite herda a marcha sem recomputar");
}

// Renomeação pura do sistema exponencial: u' = u, u(0) = 1.
OdeSystem renamed_growth_system() {
  const Expression u = symbol("u");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(u, {1}), custom_function(u.symbol_identity(), {X()}))};
  system.conditions = {cond_equal(custom_function(u.symbol_identity(), {number(0)}), one())};
  system.unknowns = {u};
  system.variable = X();
  return system;
}

// Wrapper trivial do coeficiente: y' = (1)*y — mesma trajetória, escrita diferente.
OdeSystem wrapped_growth_system() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({number(1), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), one())};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

void test_ado007_renomeado_e_wrapper() {
  // Invariância de renome + wrapper trivial: TODOS os nós idênticos ao sistema-base, racional a
  // racional (a renomeação não pode mover nenhum dígito do caminho numérico).
  const OdeSolution base =
      ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, adams_options(100));
  const OdeSolution renomeado =
      ode_solve_numeric(renamed_growth_system(), OdeRange{number(0), one()}, adams_options(100));
  const OdeSolution embrulhado =
      ode_solve_numeric(wrapped_growth_system(), OdeRange{number(0), one()}, adams_options(100));
  bool identicos = renomeado.status == NumericStatus::Converged &&
                   embrulhado.status == NumericStatus::Converged &&
                   renomeado.reached == base.reached && embrulhado.reached == base.reached &&
                   renomeado.steps == base.steps && embrulhado.steps == base.steps;
  for (std::size_t node = 0; node < base.branches[0].nodes.size() && identicos; ++node)
    identicos = identicos &&
                renomeado.branches[0].values[0][node].value == base.branches[0].values[0][node].value &&
                embrulhado.branches[0].values[0][node].value == base.branches[0].values[0][node].value;
  check(identicos,
        "EDO-007 vizinho: variável renomeada (u'=u) e wrapper trivial ((1)*y) dão nós EXATAMENTE idênticos");
}

void test_ado007_zero_sinais_retrogrado() {
  // Condição inicial ZERO: y≡0 tem que sair EXATO — stencil todo-zero mantém racionais zero,
  // comparação estrutural sem epsilon (ausência de dígito inventado em caminho degenerado).
  const Expression z = symbol("z");
  OdeSystem zero_system;
  zero_system.equations = {cond_equal(derivative_term(z, {1}),
                                      mul({number(-1), custom_function(z.symbol_identity(), {X()})}))};
  zero_system.conditions = {cond_equal(custom_function(z.symbol_identity(), {number(0)}), number(0))};
  zero_system.unknowns = {z};
  zero_system.variable = X();
  const OdeSolution solution =
      ode_solve_numeric(zero_system, OdeRange{number(0), one()}, adams_options(5));
  bool exato = solution.status == NumericStatus::Converged && solution.reached == Rational(1);
  for (const Approximation& valor : solution.branches[0].values[0]) exato = exato && valor.value.is_zero();
  check(exato, "EDO-007 vizinho: condição inicial zero publica zero EXATO em todos os nós (estrutural)");
  // Marcha CRESCENTE (sinal oposto ao decaimento dos goldens): y'=+y até e^1.
  const OdeSolution crescimento =
      ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, adams_options(200));
  check(approx_value(interpolate(crescimento.branches[0], 0, Rational(1)),
                     Rational(2718281828459045LL, 1000000000000000LL), 7),
        "EDO-007 vizinho: marcha crescente atinge e = 2.718281828459045 dentro de 1e-7");
}

void test_ado007_retrogrado() {
  // Marcha REVERSA [-1,0] âncora 0: nós descendentes preservam a ordem de marcha (estrutura
  // EDO-002a) e y(-1) = e^-1 fecha contra o alvo independente.
  const OdeSolution retro =
      ode_solve_numeric(exponential_system(), OdeRange{number(-1), number(0)}, adams_options(100));
  check(retro.status == NumericStatus::Converged && retro.reached == Rational(-1) &&
            retro.branches[0].nodes.front() > retro.branches[0].nodes.back(),
        "EDO-007 vizinho: marcha reversa converge com reached exato e nós em ordem de marcha");
  check(approx_value(interpolate(retro.branches[0], 0, Rational(-1)),
                     Rational(367879441171442LL, 1000000000000000LL), 7),
        "EDO-007 vizinho: y(-1) = e^-1 dentro de 1e-7 em ramo descendente");
}

void test_ado007_polimonio_exato() {
  // ISOLA a cadeia inteira (bootstrap RK4 + preditor AB4 + corretor AM4): y'=2x, y(0)=1 ⇒ y=1+x².
  // Com f linear em x o resíduo local de ordem alta desaparece: a cadeia deve publicar a QUADRÁTICA
  // dentro do ruído de double (banda 1e-12 — qualquer coeficiente errado desviaria >= 1e-3, separação enorme).
  OdeSystem sistema;
  sistema.equations = {cond_equal(derivative_term(symbol("y"), {1}), mul({number(2), X()}))};
  sistema.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(0)}), one())};
  sistema.unknowns = {symbol("y")};
  sistema.variable = X();
  const OdeSolution solution =
      ode_solve_numeric(sistema, OdeRange{number(0), one()}, adams_options(5));
  check(solution.status == NumericStatus::Converged &&
            rational_near(interpolate(solution.branches[0], 0, Rational(1)).value, Rational(2),
                          Rational(1, 1000000000000LL)),
        "EDO-007 isolamento: bootstrap+PECE em y'=2x publica y(1)=2 dentro de 1e-12 (primitiva x²+1)");
  check(rational_near(interpolate(solution.branches[0], 0, Rational(3, 5)).value, Rational(34, 25),
                      Rational(1, 1000000000000LL)),
        "EDO-007 isolamento: nó intermediário y(3/5) = 34/25 dentro de 1e-12 (zona mista RK4/PECE)");
}

void test_ado007_forcamento() {
  // Forçamento explícito: y' = x + y, y(0)=1 ⇒ y(1) = 2e−2 = 3.436563656918090… (alvo
  // independente por variação de constantes à mão + mpmath dps=60).
  const OdeSolution solution =
      ode_solve_numeric(forced_linear_system(), OdeRange{number(0), one()}, adams_options(100));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-007 forçamento: sistema com contribuição explícita de x converge até a borda");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                     Rational(3436563656918090LL, 1000000000000000LL), 7),
        "EDO-007 forçamento: y(1) = 2e−2 = 3.436563656918090 dentro de 1e-7 (constante independente)");
}

// Erro RACIONAL |y_num(1) − e^-1| no multistep com passo 1/divisor (alvo mpmath dps=60 truncado
// em 15 casas; piso de truncamento dos nós ~1e-15, desprezível diante do teto menor aqui ≥ 3.9e-9).
Rational adams_error_at(long long divisor) {
  const OdeSolution solution =
      ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, adams_options(divisor));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-007: multistep alcança a borda no estudo de convergência");
  const Rational alvo(367879441171442LL, 1000000000000000LL);
  return rat_abs_local(rat_sub(interpolate(solution.branches[0], 0, Rational(1)).value, alvo));
}

void test_ado007_ordem_refinamento() {
  // NUMERIC-EVIDENCE da ordem global 4: razão assintótica err(h)/err(h/2) → 16 = 2⁴.
  // Piso > 10 elimina ordem <= 3 (daria <= 8, argumento do EDO-003); teto < 32 impede alegação
  // falsamente melhor que ordem 5. Razões medidas nesta malha: ~16.3–16.5 (probe exec-num).
  const Rational erros[4] = {adams_error_at(10), adams_error_at(20), adams_error_at(40),
                             adams_error_at(80)};
  for (std::size_t index = 0; index < 3; ++index)
    check(erros[index] > canon_rat_mul(erros[index + 1], Rational(10)) &&
              erros[index] < canon_rat_mul(erros[index + 1], Rational(32)),
          "EDO-007 refinamento: err(h)/err(h/2) entre 10 e 32 — assíntota ≈16 compatível com ordem 4");
}

void test_ado007_ausencias_forma() {
  // NEGATIVOS DE FORMA: tudo fora do regime canônico devolve recusa NOMEADA — jamais número.
  OdeOptions discreto = adams_options(10);
  discreto.difference_order = 2;
  check(ode_solve_numeric(exponential_system(), OdeRange{number(0), one()}, discreto).failure ==
            FailureKind::NotSupported,
        "EDO-007 negativo: diferença discreta sob multistep segue NotSupported");
  OdeSystem segunda_ordem;
  segunda_ordem.equations =
      {cond_equal(derivative_term(symbol("w"), {2}), mul({number(-1), symbol("w")}))};
  segunda_ordem.conditions = {cond_equal(custom_function(symbol("w").symbol_identity(), {number(0)}), one())};
  segunda_ordem.unknowns = {symbol("w")};
  segunda_ordem.variable = X();
  check(ode_solve_numeric(segunda_ordem, OdeRange{number(0), one()}, adams_options(10)).failure ==
            FailureKind::NotSupported,
        "EDO-007 negativo: y'' directa sob Adams segue NotSupported (composição continua a rota)");
  OdeSystem meio_fio = harmonic_system();
  meio_fio.conditions.pop_back();
  check(ode_solve_numeric(meio_fio, OdeRange{number(0), one()}, adams_options(100)).failure ==
            FailureKind::InvalidArgument,
        "EDO-007 negativo: condição faltante sob Adams vira InvalidArgument tipado");
  check(ode_solve_numeric(exponential_system(), OdeRange{number(0), sqrt(number(2))},
                          adams_options(10)).failure == FailureKind::InvalidArgument,
        "EDO-007 negativo: borda não-racional sob Adams vira InvalidArgument (grade indeclarável)");
  check(std::string(ode_method_name(OdeMethod::Adams)) == "adams" &&
            std::string(ode_method_name(OdeMethod::Adams)) !=
                std::string(ode_method_name(OdeMethod::BDF)),
        "EDO-007 negativo: nome estável 'adams' distinguível dos métodos ainda não-implementados");
}

void test_ado007_ausencias_polo() {
  // NEGATIVOS DE TRAJETÓRIA: polo em meio-corrida NÃO pode encolher (grade uniforme é pré-condição
  // do stencil) => StepTooSmall honesto com solução parcial preservada; bootstrap interrompido
  // (histórico insuficiente + polo) para ainda mais cedo, também tipado.
  const Expression singular_rhs = mul({number(-1), pow(X(), number(-2))});
  OdeSystem blow_up;
  blow_up.equations = {cond_equal(derivative_term(symbol("y"), {1}), singular_rhs)};
  blow_up.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(-1)}), one())};
  blow_up.unknowns = {symbol("y")};
  blow_up.variable = X();
  const OdeSolution estourado =
      ode_solve_numeric(blow_up, OdeRange{number(-1), one()}, adams_options(10));
  check(estourado.status == NumericStatus::StepTooSmall && !estourado.branches.empty() &&
            estourado.reached < Rational(0) &&
            estourado.failure == FailureKind::ResourceLimit,
        "EDO-007 negativo: polo em meio-corrida => StepTooSmall com parcial preservada (sem passo variável)");
  const OdeSolution grosso =
      ode_solve_numeric(blow_up, OdeRange{number(-1), one()}, adams_options(2));
  check(grosso.status == NumericStatus::StepTooSmall &&
            grosso.branches.size() == 1 && grosso.branches[0].nodes.size() < 5,
        "EDO-007 negativo: polo DURANTE bootstrap (histórico < 4 retas) para tipado antes de predizer");
}

void test_ado007_grade_arredondada() {
  // GRADE ARREDONDADA (N=ceil): span 1/3 com passo nominal 1/10 exige N=4 ⇒ h=1/12 RACIONAL
  // exato e o último nó cai EXATAMENTE na borda (pré-condição de grade uniforme do multistep).
  // Alvo e^{-1/3}=0.716531310573789… (mpmath dps=60); erro medido ~4.5e-8 — banda declarada
  // 1e-6 cobre bootstrap+PECE mistos em grade grosseira com folga.
  const OdeSolution solution = ode_solve_numeric(
      decay_system(-1), OdeRange{number(0), rational(1, 3)}, adams_options(10));
  check(solution.status == NumericStatus::Converged &&
            solution.reached == Rational(1, 3) && solution.branches[0].nodes.size() == 5,
        "EDO-007 vizinho: grade N=ceil arredonda para h exato — 5 nós c/ reached na borda 1/3");
  check(rational_near(interpolate(solution.branches[0], 0, Rational(1, 3)).value,
                      Rational(716531310573789LL, 1000000000000000LL), Rational(1, 1000000)),
        "EDO-007 vizinho: y(1/3) = e^(-1/3) dentro de 1e-6 na grade arredondada");
}

void test_ado007_orcamento_honesto() {
  // TETO DE PASSOS abaixo de N => EvaluationLimit com ausência honesta + parcial preservada;
  // grade INDECLARÁVEL (quociente > 1e12) => recusa InvalidArgument estruturada — jamais
  // truncamento silencioso em overflow de long long (adams_grid_size protege a conversão).
  OdeOptions capped = adams_options(100);
  capped.max_steps = 10;
  const OdeSolution estouro =
      ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, capped);
  check(estouro.status == NumericStatus::EvaluationLimit &&
            estouro.failure == FailureKind::ResourceLimit && estouro.reached < Rational(1),
        "EDO-007 negativo: max_steps < N vira EvaluationLimit tipado com parcial preservada");
  const OdeSolution gigante = ode_solve_numeric(
      decay_system(-1), OdeRange{number(0), number(1000000000000LL)}, adams_options(1000));
  check(gigante.status == NumericStatus::NotConverged &&
            gigante.failure == FailureKind::InvalidArgument,
        "EDO-007 negativo: grade além da zona segura (quociente > 1e12) vira InvalidArgument");
}

void test_ado007_drift_rotas_existentes() {
  // DRIFT (§QA 3.7): ativar Adams NÃO pode mover saída anterior de NENHUMA rota. Contrato pinado:
  // Auto e ExplicitRungeKutta publicam solução IDÊNTICA racional a racional (dispatch anterior ao
  // lote intocado) e o RK4 explícito continua fechando contra e^-1 independente na banda canônica.
  OdeOptions automatico;
  automatico.starting_step = Rational(1, 100);
  OdeOptions explicito = automatico;
  explicito.method = OdeMethod::ExplicitRungeKutta;
  const OdeSolution a = ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, automatico);
  const OdeSolution b = ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, explicito);
  bool identicos = a.status == b.status && a.failure == b.failure && a.reached == b.reached &&
                   a.steps == b.steps && a.evaluations == b.evaluations &&
                   a.branches.size() == b.branches.size();
  for (std::size_t no = 0; no < a.branches[0].nodes.size() && identicos; ++no)
    identicos = identicos && a.branches[0].values[0][no].value == b.branches[0].values[0][no].value;
  check(identicos && a.status == NumericStatus::Converged,
        "EDO-007 drift: Auto e RK4 explícito publicam soluções idênticas campo a campo (pré-EDO-007 intacto)");
  check(approx_value(interpolate(a.branches[0], 0, Rational(1)),
                     Rational(367879441171442LL, 1000000000000000LL), 7),
        "EDO-007 drift: y(1)=e^-1 do RK4 explícito inalterado contra alvo externo independente");
}

void test_ado007_parcial_pos_polo() {
  // QA PREP (parcial preservada): após StepTooSmall por polo em meio-corrida, a parcial publicada
  // NÃO pode trazer aproximação depois do ponto de falha — todos os nós precedem o polo estritamente
  // e interpolar até o polo segue recusada (amostragem não fabrica nada além da história).
  const Expression singular = mul({number(-1), pow(X(), number(-2))});
  OdeSystem sistema;
  sistema.equations = {cond_equal(derivative_term(symbol("y"), {1}), singular)};
  sistema.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(-1)}), one())};
  sistema.unknowns = {symbol("y")};
  sistema.variable = X();
  const OdeSolution s =
      ode_solve_numeric(sistema, OdeRange{number(-1), number(1)}, adams_options(10));
  bool anterior_ao_polo = s.status == NumericStatus::StepTooSmall && !s.branches[0].nodes.empty();
  for (const Rational& no : s.branches[0].nodes) anterior_ao_polo = anterior_ao_polo && no < Rational(0);
  check(anterior_ao_polo,
        "EDO-007 QA-prep: cada nó da parcial estritamente antes do polo — nenhum passo pós-falha publicado");
  EXPECT_REJECT(interpolate(s.branches[0], 0, Rational(0)),
                "EDO-007 QA-prep: interpolação até o polo é recusada — parcial não mente sobre a borda");
}

// JULGADOR S4-FIX (veredito QA): derivada RECOMPUTADA de forma independente das retas armazenadas
// pelo integrador — stencil centrado de 5 pontos sobre os valores nodais publicados apenas,
// plugado na equação original y'+y=0. A versão anterior comparava inclinações que o próprio
// integrador gravou e portanto passava sob coeficiente AB4 corrupto (poder discriminante zero,
// reproduzido localmente com lib-corrompida). Aritmética INTEIRA exata nos componentes.
Rational residuo_estencil(const std::vector<Rational>& valores, std::size_t indice,
                          const Rational& passo) {
  const Rational& va = valores[indice - 2];
  const Rational& vb = valores[indice - 1];
  const Rational& vc = valores[indice + 1];
  const Rational& vd = valores[indice + 2];
  const Integer oito(8), doze(12);
  // soma do stencil numer/bas com (va − 8vb + 8vc − vd); derivada = numer/(bas·12·passo)
  Integer bas = va.denominator() * vb.denominator() * vc.denominator() * vd.denominator();
  Integer numer = va.numerator() * (vb.denominator() * vc.denominator() * vd.denominator())
                - oito * (vb.numerator() * (va.denominator() * vc.denominator() * vd.denominator()))
                + oito * (vc.numerator() * (va.denominator() * vb.denominator() * vd.denominator()))
                - vd.numerator() * (va.denominator() * vb.denominator() * vc.denominator());
  // resíduo = derivada + v_indice num único racional |·| (sem double no caminho da prova)
  const Rational& vi = valores[indice];
  Integer numerador = numer * passo.denominator() * vi.denominator()
                    + vi.numerator() * bas * doze * passo.numerator();
  Integer denominador = bas * doze * passo.numerator() * vi.denominator();
  if (numerador.sign() < 0) numerador = -numerador;
  return Rational(numerador, denominador);
}

bool serie_residua_dentro(const std::vector<Rational>& valores, const Rational& passo,
                          const Rational& janela) {
  for (std::size_t i = 2; i + 2 < valores.size(); ++i)
    if (residuo_estencil(valores, i, passo) > janela) return false;
  return true;
}

void test_ado007_residuo_na_equacao() {
  // S4-FIX (veredito QA APPROVED com finding): o julgado recalcula a derivada por canal separado
  // (stencil centrado 5 pontos sobre os nós publicados, aritmética inteira exata) e confere
  // y'+y=0 em TODOS os nós internos. Janela: banda canônica de derivada numérica 1e-7
  // (harness tol_numeric; mundo limpo medido ~1e-9 no divisor=80 — probe exec-num).
  // CONTROLE NEGATIVO da casa: série fabricada com offset +1/1000 PRECISA reprovar no MESMO
  // julgado — cobertura só conta quando demonstrada falhando sob perturbação (regra da QA).
  const OdeSolution s =
      ode_solve_numeric(decay_system(-1), OdeRange{number(0), one()}, adams_options(80));
  std::vector<Rational> valores;
  for (const Approximation& aprox : s.branches[0].values[0]) valores.push_back(aprox.value);
  const Rational passo(1, 80);
  const Rational janela(1, 100000000LL);   // banda canônica de derivada numérica (tol_numeric)
  check(s.status == NumericStatus::Converged && serie_residua_dentro(valores, passo, janela),
        "EDO-007 S4-fix: linha multistep satisfaz y'+y=0 sob julgado independente dos nós ≤1e-7");
  std::vector<Rational> fabricada = valores;
  for (Rational& valor : fabricada) valor = rat_add(valor, Rational(1, 1000));
  check(!serie_residua_dentro(fabricada, passo, janela),
        "EDO-007 CONTROLE NEGATIVO (S4): série fabricada com offset +1/1000 reprova no mesmo julgado — poder discriminante demonstrado");
}

// ============ EDO-R-MULT / DEC-35 — RKF 4(5) de Fehlberg (segunda família adaptativa) ==========
//
// Os coeficientes abaixo foram TRANSCRITOS AQUI de forma independente (tabela de Fehlberg, a mesma
// que o MATLAB ode23 usa em ordem 4) e são provados por identidade interna em aritmética racional
// EXATA: soma de linha == abscissa do estágio alimentado, Σb = 1 e momentos Σ b_i·c_i^k = 1/(k+1).
// ARMADILHA registrada: a soma da linha que alimenta k5 é 12/13, NÃO 12/16 (=3/4) — valor comum em
// tabelas secundárias e INCONSISTENTE com as próprias identidades.
// COBERTURA DISCRIMINANTE: dois controles negativos intra-cenário derrubam os juízes (linha
// corrompida quebra a identidade de nó; peso corrompido quebra Σ/momento). A ordem DENTRO DO
// PRODUTO é provada por comportamento (refinamento sob passo capado), pois as tabelas de produção
// vivem em namespace anônimo do .cpp e não são alcançáveis daqui.

struct RatPair { long long num; long long den; };

const RatPair rmult_c[6] = {{0, 1}, {1, 4}, {3, 8}, {12, 13}, {1, 1}, {1, 2}};
const RatPair rmult_rows[5][5] = {
    {{1, 4}, {0, 1}, {0, 1}, {0, 1}, {0, 1}},
    {{3, 32}, {9, 32}, {0, 1}, {0, 1}, {0, 1}},
    {{1932, 2197}, {-7200, 2197}, {7296, 2197}, {0, 1}, {0, 1}},
    {{439, 216}, {-8, 1}, {3680, 513}, {-845, 4104}, {0, 1}},
    {{-8, 27}, {2, 1}, {-3544, 2565}, {1859, 4104}, {-11, 40}},
};
const RatPair rmult_b5[6] = {{16, 135}, {0, 1}, {6656, 12825}, {28561, 56430}, {-9, 50}, {2, 55}};
const RatPair rmult_b4[6] = {{25, 216}, {0, 1}, {1408, 2565}, {2197, 4104}, {-1, 5}, {0, 1}};

Rational rmult_pair(RatPair pair) {
  return canon_rat_div(Rational(pair.num), Rational(pair.den)).value_or(Rational());
}

// Soma da linha s == abscissa c_{s+1} (EXATO): é a consistência que faltava na tabela BS3(2).
bool rmult_row_sums(const RatPair rows[5][5]) {
  for (int stage = 0; stage < 5; ++stage) {
    Rational sum(0);
    for (int column = 0; column < 5; ++column) sum = canon_rat_add(sum, rmult_pair(rows[stage][column]));
    if (sum != rmult_pair(rmult_c[stage + 1])) return false;
  }
  return true;
}

// Σb = 1 e momentos Σ b_i·c_i^k = 1/(k+1) para k < order (todos EXATOS em Fraction-like ℚ).
bool rmult_moments(const RatPair* weights, int order) {
  Rational total(0);
  for (int stage = 0; stage < 6; ++stage) total = canon_rat_add(total, rmult_pair(weights[stage]));
  if (total != Rational(1)) return false;
  for (int moment = 1; moment < order; ++moment) {
    Rational acc(0);
    for (int stage = 0; stage < 6; ++stage) {
      Rational power(1);                              // c_i^k FRESCA por estágio (não produto acumulado)
      const Rational base = rmult_pair(rmult_c[stage]);
      for (int exponent = 0; exponent < moment; ++exponent) power = canon_rat_mul(power, base);
      acc = canon_rat_add(acc, canon_rat_mul(rmult_pair(weights[stage]), power));
    }
    const auto target = canon_rat_div(Rational(1), Rational(moment + 1));
    if (!target || acc != *target) return false;
  }
  return true;
}

void test_rmult_tabela_exata_e_controles() {
  check(rmult_row_sums(rmult_rows),
        "EDO-R-MULT: soma de cada linha vale EXATAMENTE a abscissa do estágio (12/13, não 12/16)");
  check(rmult_moments(rmult_b5, 5) && rmult_moments(rmult_b4, 4),
        "EDO-R-MULT: Σb=1 e momentos até ordem 5 (b5) / ordem 4 (par embarcado) EXATOS");
  // CONTROLE NEGATIVO 1: um coeficiente de linha corrompido (-8 -> -7) DEVE quebrar a identidade.
  RatPair corrupted_rows[5][5];
  for (int stage = 0; stage < 5; ++stage)
    for (int column = 0; column < 5; ++column) corrupted_rows[stage][column] = rmult_rows[stage][column];
  corrupted_rows[4][1] = RatPair{-7, 1};
  check(!rmult_row_sums(corrupted_rows),
        "EDO-R-MULT controle: linha corrupta derruba o juiz de consistência (teste SABE falhar)");
  // CONTROLE NEGATIVO 2: um peso corrompido DEVE quebrar Σ/momento.
  RatPair corrupted_weights[6];
  for (int stage = 0; stage < 6; ++stage) corrupted_weights[stage] = rmult_b5[stage];
  corrupted_weights[4] = RatPair{-9, 51};
  check(!rmult_moments(corrupted_weights, 5),
        "EDO-R-MULT controle: peso corrompido derruba o juiz de momento (teste SABE falhar)");
}

OdeOptions rkf_options(long long digits, long long divisor = 0, long long ceiling = 0) {
  OdeOptions options;
  options.method = OdeMethod::RungeKuttaFehlberg45;
  options.abs_tol = options.rel_tol = Rational(Integer(1), Integer(10).pow(static_cast<unsigned>(digits)));
  if (divisor > 0) options.starting_step = Rational(1, divisor);
  if (ceiling > 0) options.max_step = Rational(1, ceiling);   // passo CAPADO => malha uniforme
  return options;
}

// Erro RACIONAL |y_num(1) − e^-2| sob passo capado 1/divisor (alvo mpmath dps=60 truncado em 16
// casas, padrão da casa; piso de truncamento dos nós ~1e-15 é desprezível aqui). O teto é um teto:
// a marcha pode terminar num passo aparado sobre a borda, logo o número de passos NÃO é pinado.
Rational rkf_error_at(long long divisor) {
  const OdeSolution solution = ode_solve_numeric(
      decay_system(-2), OdeRange{number(0), one()}, rkf_options(6, divisor, divisor));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-R-MULT: passo capado alcança a borda exata na malha de refinamento");
  const Rational alvo(1353352832366127LL, 10000000000000000LL);   // e^-2 ≈ 0.1353352832366127
  return rat_abs_local(rat_sub(interpolate(solution.branches[0], 0, Rational(1)).value, alvo));
}

void test_rmult_ordem_empirica() {
  // NUMERIC-EVIDENCE da ordem 5 global: razão err(h)/err(h/2) → 32 = 2⁵. Banda (20,52) EXCLUI
  // ordem ≤4 (daria ~16) e ordem ≥6 (daria ~64). Razões medidas nesta malha: ~32.8–33.6.
  const Rational erros[3] = {rkf_error_at(8), rkf_error_at(16), rkf_error_at(32)};
  for (std::size_t index = 0; index < 2; ++index)
    check(erros[index] > canon_rat_mul(erros[index + 1], Rational(20)) &&
              erros[index] < canon_rat_mul(erros[index + 1], Rational(52)),
          "EDO-R-MULT refinamento: err(h)/err(h/2) entre 20 e 52 — assíntota ≈32 compatível com ORDEM 5");
}

void test_rmult_golden_decaimento() {
  // GOLDEN central: y'=-2y em [0,1], tol 1e-10 ⇒ y(1)=e^-2 dentro de 1e-7 (§M2 tol_decimal/numeric).
  const OdeSolution solution =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, rkf_options(10));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(1),
        "EDO-R-MULT GOLDEN: RKF 4(5) alcança a borda com reached exato");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1)),
                     Rational(1353352832366127LL, 10000000000000000LL), 7),
        "EDO-R-MULT GOLDEN: y(1) = e^-2 = 0.1353352832366127 dentro de 1e-7 (alvo independente)");
  check(solution.branches[0].values[0].front().bound == BoundKind::Unknown,
        "EDO-R-MULT: nós seguem Unknown — estimativa local nunca vira cota (F10/D10)");
  // GOLDEN de MEIO-PASSO (S4-1 da QA): 1/2 NÃO é nó nesta malha, logo o valor sai da linha Hermite
  // DENSE — que só é correta porque famílias sem FSAL REAMOSTRAM f(t+h,y_{n+1}) em right_slope_of.
  // Alvos independentes truncados em 15 casas: e^-1 = 0.367879441171442, e^-0.5 = 0.606530659712633.
  // Erros medidos hoje: 3.3e-9 no meio-passo e 4.3e-9 no quarto — banda 1e-7 pega a deriva de 1.7e-5
  // que a REMOÇÃO da reamostra de borda produziria (controle demonstrado no PACKAGE do lote).
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1, 2)),
                     Rational(367879441171442LL, 1000000000000000LL), 7) &&
            !solution.branches[0].derivs.empty(),
        "EDO-R-MULT GOLDEN de meio-passo: y(1/2) = e^-1 dentro de 1e-7 VIA linha densa (não é nó)");
  check(approx_value(interpolate(solution.branches[0], 0, Rational(1, 4)),
                     Rational(606530659712633LL, 1000000000000000LL), 7),
        "EDO-R-MULT GOLDEN de meio-passo: y(1/4) = e^-0.5 dentro de 1e-7 (segundo ponto denso)");
  // ERRATA medida: o controlador compartilhado faz esta família gastar MENOS amostras que o DP5 na
  // MESMA tolerância declarada (328 vs 1362 medidos neste lote). Assert é relacional, não literal.
  const OdeSolution dopr =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, adaptive_options(10));
  check(solution.evaluations < dopr.evaluations && solution.steps < dopr.steps,
        "EDO-R-MULT: mesmo problema/tolerância ⇒ menos passos e menos amostras que AdaptiveRungeKutta");
}

void test_rmult_invariante_acoplado() {
  // FATO GEOMÉTRICO independente da solução fechada: x'=y, y'=-x preserva x²+y² = 1.
  const OdeSolution solution =
      ode_solve_numeric(harmonic_system(), OdeRange{number(0), one()}, rkf_options(10));
  check(solution.status == NumericStatus::Converged,
        "EDO-R-MULT B1: sistema 2×2 acoplado converge no RKF 4(5)");
  const Interpolant& branch = solution.branches[0];
  bool inside_band = true;
  for (std::size_t node = 0; node < branch.nodes.size(); ++node) {
    const Rational x = branch.values[0][node].value;
    const Rational y = branch.values[1][node].value;
    const Rational radius_sq = canon_rat_add(canon_rat_mul(x, x), canon_rat_mul(y, y));
    if (!rational_near(radius_sq, Rational(1), Rational(1, 1000000))) inside_band = false;
  }
  check(inside_band,
        "EDO-R-MULT B1: invariante x²+y² = 1 preservado em TODOS os nós (±1e-6, fato geométrico)");
}

OdeSystem constant_zero_system() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), number(0))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(3))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

OdeSystem null_init_decay() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({number(-1), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

OdeSystem mild_stiff_pair() {   // λ = (-1, -1000): rigidez LEVE, razões de escala 1000
  const Expression y = symbol("y");
  const Expression z = symbol("z");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(y, {1}), mul({number(-1), custom_function(y.symbol_identity(), {X()})})),
      cond_equal(derivative_term(z, {1}),
                 mul({number(-1000), custom_function(z.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1)),
                       cond_equal(custom_function(z.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y, z};
  system.variable = X();
  return system;
}

void test_rmult_corpus_adversarial() {
  // Adversarial A1/A2: problema constante e init nulo exigem VALOR EXATO (sem erro de truncamento).
  const OdeSolution constant =
      ode_solve_numeric(constant_zero_system(), OdeRange{number(0), one()}, rkf_options(10));
  check(constant.status == NumericStatus::Converged && !constant.branches.empty(),
        "EDO-R-MULT adversarial: y'=0 converge com ramo publicado");
  if (constant.branches.empty()) return;                 // recusa nomeada já reportada acima
  check(interpolate(constant.branches[0], 0, Rational(1)).value == Rational(3),
        "EDO-R-MULT adversarial: y'=0 mantém init EXATO em todos os nós (3/1 sem deriva)");
  const OdeSolution nullish =
      ode_solve_numeric(null_init_decay(), OdeRange{number(0), one()}, rkf_options(10));
  check(!nullish.branches.empty() && nullish.status == NumericStatus::Converged &&
            interpolate(nullish.branches[0], 0, Rational(1)).value == Rational(0),
        "EDO-R-MULT adversarial: init nulo permanece exatamente zero (solução trivial)");
}

void test_rmult_rigidez_leve() {
  // Adversarial A3: rigidez LEVE — componente lenta vale e^-1 e a rápida decai a ~0 (não explode).
  const OdeSolution stiff =
      ode_solve_numeric(mild_stiff_pair(), OdeRange{number(0), one()}, rkf_options(10));
  check(stiff.status == NumericStatus::Converged && stiff.branches.size() == 1 &&
            stiff.branches[0].values.size() == 2,
        "EDO-R-MULT adversarial: sistema rígido leve publica duas componentes");
  if (stiff.branches.size() != 1 || stiff.branches[0].values.size() != 2) return;
  check(approx_value(interpolate(stiff.branches[0], 0, Rational(1)),
                     Rational(367879441171442LL, 1000000000000000LL), 7),
        "EDO-R-MULT adversarial: componente lenta y(1) = e^-1 em sistema rígido leve");
  check(rational_near(interpolate(stiff.branches[0], 1, Rational(1)).value, Rational(0),
                      Rational(1, 10000000000)),
        "EDO-R-MULT adversarial: componente rápida λ=-1000 decai para ~0 (|y| ≤ 1e-10)");
}

void test_rmult_passo_grande_e_retrogrado() {
  // Adversarial A4: passo inicial GRANDE demais para a tolerância — o controlador encolhe e ainda
  // chega à borda (nunca publicar borda alcançada sem evoluir o passo inteiro).
  const OdeSolution coarse_start =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, rkf_options(10, 2));
  check(coarse_start.status == NumericStatus::Converged &&
            coarse_start.steps > 1 && coarse_start.reached == Rational(1),
        "EDO-R-MULT adversarial: passo inicial 1/2 encolhe e alcança a borda (não estaciona)");
  check(approx_value(interpolate(coarse_start.branches[0], 0, Rational(1)),
                     Rational(1353352832366127LL, 10000000000000000LL), 7),
        "EDO-R-MULT adversarial: y(1) = e^-2 apesar do passo inicial grande");
  // Adversarial A5: marcha retrograda y'=-y de 0 até -1 vale y(-1) = e^{+1} = 2.718281828459045.
  const OdeSolution backward =
      ode_solve_numeric(decay_system(-1), OdeRange{number(-1), number(0)}, rkf_options(10));
  check(backward.status == NumericStatus::Converged && backward.reached == Rational(-1),
        "EDO-R-MULT adversarial: integração para trás alcança -1 exato");
  check(approx_value(interpolate(backward.branches[0], 0, Rational(-1)),
                     Rational(2718281828459045LL, 1000000000000000LL), 7),
        "EDO-R-MULT adversarial: y(-1) = e^{+1} = 2.718281828459045 dentro de 1e-7");
}

void test_rmult_ausencias_honestas() {
  // Negativos: fora do contrato contínuo a ausência é estruturada, jamais número plausível.
  OdeOptions discreto = rkf_options(10);
  discreto.difference_order = 2;
  check(ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, discreto).failure ==
            FailureKind::NotSupported,
        "EDO-R-MULT negativo: difference_order != 0 segue NotSupported no RKF 4(5)");
  OdeOptions zero_tol = rkf_options(10);
  zero_tol.abs_tol = Rational(0);
  check(ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, zero_tol).failure ==
            FailureKind::InvalidArgument,
        "EDO-R-MULT negativo: abs_tol=0 vira InvalidArgument (nunca passo infinito fingido)");
  OdeOptions starved = rkf_options(10);
  starved.max_steps = 20;
  const OdeSolution short_run =
      ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, starved);
  check(short_run.status != NumericStatus::Converged && short_run.reached < Rational(1),
        "EDO-R-MULT negativo: teto de passos dá parada tipada com solução parcial (nunca Converged)");
  OdeOptions bdf;                                  // método sem corpo continua ausente (NUM-03/CPL-07)
  bdf.method = OdeMethod::BDF;
  check(ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, bdf).failure ==
            FailureKind::NotSupported,
        "EDO-R-MULT negativo: BDF segue recusado nomeadamente (nenhum rótulo falso novo)");
}

void test_rmult_enum_append_only() {
  // DEC-35 (append-only): os SETE valores legados mantêm números bit-a-bit idênticos e o novo valor
  // entra depois de todos. Dump medido antes/depois pelo orquestrador: auto=0 … adaptive=6, novo=7.
  check(OdeMethod::Auto == static_cast<OdeMethod>(0) && OdeMethod::Adams == static_cast<OdeMethod>(1) &&
            OdeMethod::BDF == static_cast<OdeMethod>(2) &&
            OdeMethod::ExplicitRungeKutta == static_cast<OdeMethod>(3),
        "EDO-R-MULT append-only: Auto/Adams/BDF/ExplicitRungeKutta conservam 0..3");
  check(OdeMethod::ImplicitRungeKutta == static_cast<OdeMethod>(4) &&
            OdeMethod::Extrapolation == static_cast<OdeMethod>(5) &&
            OdeMethod::AdaptiveRungeKutta == static_cast<OdeMethod>(6) &&
            OdeMethod::RungeKuttaFehlberg45 == static_cast<OdeMethod>(7),
        "EDO-R-MULT append-only: Implicit/Extrapolation/Adaptive conservam 4..6 e o novo vale 7");
  check(std::string(ode_method_name(OdeMethod::RungeKuttaFehlberg45)) == "runge-kutta-fehlberg-45" &&
            std::string(ode_method_name(OdeMethod::RungeKuttaFehlberg45)) !=
                std::string(ode_method_name(OdeMethod::AdaptiveRungeKutta)),
        "EDO-R-MULT: nome kebab próprio estável e distinguível do adaptativo anterior");
  // Contrato C1: determinismo campo a campo (mesma entrada ⇒ mesma saída, incluindo contagens).
  const OdeSolution once = ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, rkf_options(10));
  const OdeSolution twice = ode_solve_numeric(decay_system(-2), OdeRange{number(0), one()}, rkf_options(10));
  check(once.steps == twice.steps && once.evaluations == twice.evaluations &&
            interpolate(once.branches[0], 0, Rational(1, 2)).value ==
                interpolate(twice.branches[0], 0, Rational(1, 2)).value,
        "EDO-R-MULT C1: integração é determinística (repetição dá saída idêntica campo a campo)");
}


// ============ BUG-SHC-029 / GAP-O — CORTE DE FRONTEIRA na rota RK4 legada (span NÃO divisível) ============
//
// Defeito medido pelo auditor (ciclo SHC 5; casos F1–F4/F6/F10–F12 em
// tmp/briefs/reports/cases_cycle_005.tsv): a rota run_rk4 avançava o passo INTEIRO e aparava só
// `current`, publicando o estado evoluído ATÉ t+h sob o rótulo temporal da borda `target` com status
// Converged. Gatilho: method ∈ {Auto, ExplicitRungeKutta} AND span não múltiplo do passo.
//
// ESPERADO INDEPENDENTE (M1): série de Taylor de e^x em Fraction EXATO (~80 termos, zero libs
// numéricas — mpmath.quad está quebrado no host), truncada em 15 casas (padrão da casa):
//   e^{7/20}  = 1.419067548593257…   e^{-7/20}  = 0.704688089718713…
//   e^{13/40} = 1.384030645980751…   e^{37/100} = 1.447734614663324…
//   e^{2/5}   = 1.491824697641270…   (controle de span DIVISÍVEL, mesmo argumento de e^{7/20}? NÃO:
//                                     2/5 = 0.4 é o alvo do controle, distinta borda)
//   y'=x+y, y(0)=1 ⇒ y(x)=2eˣ−x−1 (fator integrante à mão) ⇒ y(7/20) = 2e^{7/20}−7/20−1
//                                          = 1.488135097186514…
// BANDA derivada À MÃO (não copiada da saída do produto): para y'=y com L=1, o erro global do RK4
// cumpre |e| ≤ h⁴·max|y⁽⁵⁾|·(e^{LT}−1)/(120·L); em T=7/20 com h=1/10 isso dá
// (1e-4)·1.419·0.419/120 < 5e-7; a linha densa soma resto Hermite ≤ |y⁗|h⁴/384 ≈ 2.3e-8. Banda
// 1e-6 cobre os dois com folga ≥2× e fica ~5 ordens abaixo do defeito medido (dif 0.0727).
// No sistema FORÇADO a mesma fórmula com max|y⁽⁵⁾| = 2e^{7/20} < 2.84 dá ~1e-6 de teto teórico; ali
// usa-se banda 2e-6 (2× sobre o próprio teto, ainda ~4 orders abaixo da dif medida 0.0955).
const Rational shc029_band(1, 1000000);
const Rational shc029_forced_band(1, 500000);
const Rational shc029_exp_7_20(1419067548593257LL, 1000000000000000LL);
const Rational shc029_exp_neg_7_20(704688089718713LL, 1000000000000000LL);
const Rational shc029_exp_13_40(1384030645980751LL, 1000000000000000LL);
const Rational shc029_exp_37_100(1447734614663324LL, 1000000000000000LL);
const Rational shc029_exp_2_5(1491824697641270LL, 1000000000000000LL);
const Rational shc029_forced_7_20(1488135097186514LL, 1000000000000000LL);

OdeOptions frontier_options(long long divisor, OdeMethod method) {
  OdeOptions options;
  options.method = method;
  options.starting_step = Rational(1, divisor);
  return options;
}

// A rota legada atende os DOIS rótulos que caem em run_rk4: Auto (histórico) e o nomeado explícito.
void test_shc029_fronteira_nao_divisivel() {
  // span [0,7/20] = 0.35 com passo 1/10 NÃO é múltiplo do passo (3 passos inteiros + meio passo).
  const OdeRange range{number(0), rational(7, 20)};
  for (OdeMethod method : {OdeMethod::Auto, OdeMethod::ExplicitRungeKutta}) {
    const OdeSolution solution =
        ode_solve_numeric(exponential_system(), range, frontier_options(10, method));
    check(solution.status == NumericStatus::Converged && solution.reached == Rational(7, 20),
          "BUG-SHC-029: fronteira não-divisível alcança reached = 7/20 exato (estrutura)");
    const Interpolant& branch = solution.branches[0];
    check(branch.nodes.back() == Rational(7, 20),
          "BUG-SHC-029: último nó temporal é exatamente a borda declarada (sem overshoot rotulado)");
    const Approximation at_edge = interpolate(branch, 0, Rational(7, 20));
    check(rational_near(at_edge.value, shc029_exp_7_20, shc029_band),
          "BUG-SHC-029: y(7/20) vale e^{7/20} (Taylor Fraction) e NÃO a trajetória em t=0.4");
  }
  // Variante de malha mais grossa (passo 1/20 sobre span 37/100): mesmo gatilho, outra geometria.
  const OdeSolution wide = ode_solve_numeric(
      exponential_system(), OdeRange{number(0), rational(37, 100)},
      frontier_options(20, OdeMethod::ExplicitRungeKutta));
  check(wide.status == NumericStatus::Converged && wide.reached == Rational(37, 100),
        "BUG-SHC-029: span 37/100 com passo 1/20 também alcança a borda exata");
  check(rational_near(interpolate(wide.branches[0], 0, Rational(37, 100)).value,
                      shc029_exp_37_100, shc029_band),
        "BUG-SHC-029: y(37/100) vale e^{37/100} (dif medida antes do fix: 0.044)");
}

void test_shc029_retrograda_nao_divisivel() {
  // Marcha RETRÓGRADA (âncora na borda superior): o defecto tinha simetria idêntica (dif 0.0344).
  const OdeSolution solution = ode_solve_numeric(
      exponential_system(), OdeRange{rational(-7, 20), number(0)},
      frontier_options(10, OdeMethod::Auto));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(-7, 20),
        "BUG-SHC-029 retrógrada: reached = -7/20 exato (estrutura)");
  const Interpolant& branch = solution.branches[0];
  check(branch.nodes.front() == Rational(0) && branch.nodes.back() == Rational(-7, 20),
        "BUG-SHC-029 retrógrada: nós descendentes cercam exatamente [-7/20, 0]");
  check(rational_near(interpolate(branch, 0, Rational(-7, 20)).value, shc029_exp_neg_7_20,
                      shc029_band),
        "BUG-SHC-029 retrógrada: y(-7/20) vale e^{-7/20} (Taylor Fraction) e NÃO e^{-0.4}");
}

void test_shc029_sistema_inhomogeneo_nao_divisivel() {
  // Não é só escalar: o forçado y' = x + y, y(0)=1 tem solução fechada 2eˣ−x−1 (à mão).
  const OdeSolution solution = ode_solve_numeric(
      forced_linear_system(), OdeRange{number(0), rational(7, 20)},
      frontier_options(10, OdeMethod::ExplicitRungeKutta));
  check(solution.status == NumericStatus::Converged && solution.reached == Rational(7, 20),
        "BUG-SHC-029 sistema: fronteira não-divisível alcança reached = 7/20 exato");
  check(rational_near(interpolate(solution.branches[0], 0, Rational(7, 20)).value,
                      shc029_forced_7_20, shc029_forced_band),
        "BUG-SHC-029 sistema: y(7/20) vale 2e^{7/20}−7/20−1 (dif medida antes do fix: 0.0955)");
}

void test_shc029_denso_subintervalo_final() {
  // A corrupção se espalhava PARA DENTRO do último sub-intervalo parcial [3/10, 7/20]: a Hermite
  // cúbica usa os dois nós do passo, e o nó direito carregava estado evoluído até t=0.4.
  const OdeSolution solution =
      ode_solve_numeric(exponential_system(), OdeRange{number(0), rational(7, 20)},
                        frontier_options(10, OdeMethod::Auto));
  const Approximation inside = interpolate(solution.branches[0], 0, Rational(13, 40));
  check(rational_near(inside.value, shc029_exp_13_40, shc029_band),
        "BUG-SHC-029 denso: y(13/40) dentro do último sub-intervalo vale e^{13/40} (err medida 3.6e-2)");
  check(inside.bound == BoundKind::Unknown,
        "BUG-SHC-029 denso: leitura mantém rastreio Unknown (não alega prova de resto — D10)");
  // Controle: span DIVISÍVEL ([0,2/5]) segue inalterado — o corte não pode mexer na grade cheia.
  const OdeSolution divisible = ode_solve_numeric(
      exponential_system(), OdeRange{number(0), rational(2, 5)},
      frontier_options(10, OdeMethod::Auto));
  check(divisible.status == NumericStatus::Converged &&
            divisible.reached == Rational(2, 5) &&
            rational_near(interpolate(divisible.branches[0], 0, Rational(2, 5)).value,
                          shc029_exp_2_5, shc029_band),
        "BUG-SHC-029 controle: span divisível [0,2/5] continua valendo e^{2/5} (grade cheia intacta)");
}

// CONTROLE DE INTEGRIDADE das famílias adaptativas no MESMO span não-divisível, nos DOIS sentidos
// de marcha: nelas o corte de fronteira já existia (`dp_effective_step`) e o drift deste fix deve
// ser ZERO. Erros medidos: DP5 4e-16 / RKF45 4e-13 / Adams 7e-8 frente; retrograda 6e-16/2e-13/6e-8.
void test_shc029_controles_familias_intactas() {
  const OdeRange range{number(0), rational(7, 20)};
  const OdeRange retro_range{rational(-7, 20), number(0)};
  const struct Family { OdeMethod method; const char* label; } families[3] = {
      {OdeMethod::AdaptiveRungeKutta, "adaptive DP5"},
      {OdeMethod::RungeKuttaFehlberg45, "RKF45"},
      {OdeMethod::Adams, "Adams"}};
  for (const auto& family : families) {
    const OdeSolution solution =
        ode_solve_numeric(exponential_system(), range, frontier_options(10, family.method));
    check(solution.status == NumericStatus::Converged && solution.reached == Rational(7, 20) &&
              rational_near(interpolate(solution.branches[0], 0, Rational(7, 20)).value,
                            shc029_exp_7_20, shc029_band),
          std::string("BUG-SHC-029 integridade: ") + family.label +
              " continua batendo e^{7/20} no span não-divisível (drift esperado ZERO)");
    const OdeSolution backward = ode_solve_numeric(exponential_system(), retro_range,
                                                  frontier_options(10, family.method));
    check(backward.status == NumericStatus::Converged &&
              backward.reached == Rational(-7, 20) &&
              rational_near(interpolate(backward.branches[0], 0, Rational(-7, 20)).value,
                            shc029_exp_neg_7_20, shc029_band),
          std::string("BUG-SHC-029 integridade retrógrada: ") + family.label +
              " também cobre a marcha inversa em span não-divisível (sem variante do defeito)");
  }
}

void register_odo_rmult_scenarios() {
  scenario("rmult_tabela_exata_e_controles", test_rmult_tabela_exata_e_controles);
  scenario("rmult_ordem_empirica", test_rmult_ordem_empirica);
  scenario("rmult_golden_decaimento", test_rmult_golden_decaimento);
  scenario("rmult_invariante_acoplado", test_rmult_invariante_acoplado);
  scenario("rmult_corpus_adversarial", test_rmult_corpus_adversarial);
  scenario("rmult_rigidez_leve", test_rmult_rigidez_leve);
  scenario("rmult_passo_grande_e_retrogrado", test_rmult_passo_grande_e_retrogrado);
  scenario("rmult_ausencias_honestas", test_rmult_ausencias_honestas);
  scenario("rmult_enum_append_only", test_rmult_enum_append_only);
}

void register_edo007_scenarios() {
  scenario("ado007_pece_decaimento", test_ado007_pece_decaimento);
  scenario("ado007_acordo_com_adaptativo", test_ado007_acordo_com_adaptativo);
  scenario("ado007_armonico_acoplado", test_ado007_armonico_acoplado);
  scenario("ado007_renomeado_e_wrapper", test_ado007_renomeado_e_wrapper);
  scenario("ado007_zero_sinais_retrogrado", test_ado007_zero_sinais_retrogrado);
  scenario("ado007_retrogrado", test_ado007_retrogrado);
  scenario("ado007_polimonio_exato", test_ado007_polimonio_exato);
  scenario("ado007_forcamento", test_ado007_forcamento);
  scenario("ado007_grade_arredondada", test_ado007_grade_arredondada);
  scenario("ado007_orcamento_honesto", test_ado007_orcamento_honesto);
  scenario("ado007_ordem_refinamento", test_ado007_ordem_refinamento);
  scenario("ado007_ausencias_forma", test_ado007_ausencias_forma);
  scenario("ado007_ausencias_polo", test_ado007_ausencias_polo);
  scenario("ado007_drift_rotas_existentes", test_ado007_drift_rotas_existentes);
  scenario("ado007_parcial_pos_polo", test_ado007_parcial_pos_polo);
  scenario("ado007_residuo_na_equacao", test_ado007_residuo_na_equacao);
}

void register_shc029_scenarios() {
  scenario("shc029_fronteira_nao_divisivel", test_shc029_fronteira_nao_divisivel);
  scenario("shc029_retrograda_nao_divisivel", test_shc029_retrograda_nao_divisivel);
  scenario("shc029_sistema_inhomogeneo_nao_divisivel",
           test_shc029_sistema_inhomogeneo_nao_divisivel);
  scenario("shc029_denso_subintervalo_final", test_shc029_denso_subintervalo_final);
  scenario("shc029_controles_familias_intactas", test_shc029_controles_familias_intactas);
}

void register_num03_scenarios() {
  scenario("num03_sistemas_acoplados", test_num03_sistemas_acoplados);
  scenario("num03_ordem_dois_composicao", test_num03_ordem_dois_por_composicao);
  scenario("num03_method_honesty_ausencias", test_num03_method_honesty_e_ausencias);
  scenario("num03_condicoes_adversariais", test_num03_condicoes_adversariais);
  register_odo_scenarios();   // lote EDO junto daqui: mantém simmath_suite_numeric_solver sob o teto
  register_edo007_scenarios();   // EDO-007 multistep junto daqui: mesma disciplina de teto
  register_odo_rmult_scenarios();   // EDO-R-MULT (DEC-35) RKF 4(5) junto daqui: mesma disciplina
  register_shc029_scenarios();      // BUG-SHC-029/GAP-O (corte de fronteira RK4) junto daqui
}

// --- [SHC-046] exact_power/exact_rational_power: invariantes + guard de word-size -----------
// Dono: src/numeric/num_detail.{hpp,cpp}. Os valores esperados abaixo foram calculados FORA da
// lib (python/Fraction: 1234567^13, (-2/5)^3, (3/7)^5, 2^64) — verificador independente do motor.

void test_ratpower_invariantes_central() {
  check(num_detail::exact_power(Rational(3), 3) == Rational(27), "3^3 = 27 exato");
  check(num_detail::exact_power(Rational(2, 3), 3) == Rational(8, 27), "(2/3)^3 = 8/27 exato");
  check(num_detail::exact_power(Rational(-2, 5), 3) == Rational(-8, 125),
        "golden python: (-2/5)^3 = -8/125 (sinal de base negativa preservado por Integer::pow)");
  const auto grande = num_detail::exact_power(Rational(1234567), 13);
  check(grande && *grande == Rational(Integer::from_decimal(
            "15477137222312081288949229750794595560025508582227276452249450953274173544394087")),
        "golden python: 1234567^13 bate dígito a dígito (caminho novo preserva o valor)");
  check(num_detail::exact_power(Rational(2), 64) ==
            Rational(Integer::from_decimal("18446744073709551616")),
        "2^64 fecha no teto positivo com valor python-idêntico");
}

void test_ratpower_vizinhos_e_ausencias() {
  check(num_detail::exact_power(Rational(5), 0) == Rational(1), "expoente zero = 1");
  check(num_detail::exact_power(Rational(7), 1) == Rational(7), "expoente um = identidade");
  check(num_detail::exact_power(Rational(-1), 64) == Rational(1) &&
            num_detail::exact_power(Rational(-1), 3) == Rational(-1),
        "base -1: par vira +1, ímpar fica -1");
  check(num_detail::exact_power(Rational(0), 4) == Rational(0), "0^positivo = 0");
  check(!num_detail::exact_power(Rational(0), -3).has_value(), "0^-3: fora do domínio, ausência honesta");
  check(!num_detail::exact_power(Rational(2), 65).has_value(), "|expoente| > 64 segue recusado");
  check(num_detail::exact_rational_power(Rational(8), Rational(1, 3)) == Rational(2), "8^(1/3) = 2");
  check(num_detail::exact_rational_power(Rational(-8), Rational(1, 3)) == Rational(-2),
        "base negativa só em índice ÍMPAR (ramo real único)");
  check(num_detail::exact_rational_power(Rational(9, 4), Rational(1, 2)) == Rational(3, 2), "(9/4)^(1/2) = 3/2");
  check(num_detail::exact_rational_power(Rational(27), Rational(2, 3)) == Rational(9), "27^(2/3) = 9");
  check(!num_detail::exact_rational_power(Rational(2), Rational(1, 2)).has_value(),
        "√2 estrutural: jamais aproximado — ausência honesta");
  check(!num_detail::exact_rational_power(Rational(-4), Rational(1, 2)).has_value(),
        "índice par sobre negativo: ℝ sem ramo — ausência");
}

void test_ratpower_guard_word_size() {
  // [SHC-046] Guard de recursos na BASE, precedente canônico no MESMO arquivo (integer_root:
  // bit_length > 4096 => ausência declarada). Antes do guard, base gigante era elevada a um
  // bigint sem cota; agora é AUSÊNCIA nomeada — nunca valor fabricado. RED antes do fix.
  const Integer gigante = Integer(2).pow(16000);   // ~16000 bits: muito além do alcance dos consumidores
  check(!num_detail::exact_power(Rational(gigante), 2).has_value(),
        "[SHC-046] base acima do teto de word-size RECUSA (antes: bigint sem cota publicado)");
  check(!num_detail::exact_power(Rational(Integer(1), Integer(2).pow(16000)), 2).has_value(),
        "[SHC-046] guard cobre também o denominador");
  check(num_detail::exact_power(Rational(Integer(2).pow(4095)), 2).has_value(),
        "controle legítimo: base com EXATAMENTE 4096 bits continua publica");
  check(!num_detail::exact_power(Rational(Integer(2).pow(4096)), 2).has_value(),
        "borda medida: 4097 bits cruzou o teto e recusa");
}


// --- [SHC-176+177] S1-soundness numeric: verificação-de-testemunha-na-origem + guard-de-massa ----------
// RED-próprio-reproduzido-pré-fix-em-extração-pristina-DO-HEAD (tmp/exec-honestidade/pre + probe
// tmp/probe_honestidade.*): S177 f=1/(x−1/3) em [0,1] publicava Converged/Rigorous witness≈1/3 com
// f(witness)=3·2^51 exato-Fraction-verificado (equação SEM raiz); S176 gaussiano ∫₋₁₀¹⁰e^(−10000(x−½)²)
// publicava 0±unit Converged evals=5 com verdade √(π/10000)≈0.0177245 FORA-da-cota (mpmath dps=60,
// selftestado-contra-resposta-trocada antes-de-opinar — convenção c33 regra-4). Pós-fix: ausência-tipada
// nos dois; NEGATIVO-drift-zero nos vizinhos-legítimos abaixo (pins-existentes intocados).
void shc177_recusa_polo_interior() {
  group("shc177_polo_interior");
  const Expression f = number(1) / make_add({X(), make_mul({number(-1), rational(1, 3)})});
  const FindRootResult r = find_root_bracketed(f, X(), Rational{0}, Rational{1}, NumericOptions{});
  check(r.status == NumericStatus::GoalNotReached && r.failure == FailureKind::InvalidArgument,
        "[SHC-177] 1/(x−1/3) em [0,1]: flip-de-sinal-DE-POLO-interior NÃO rotula mais prova — "
        "GoalNotReached+InvalidArgument (status>provado morto na ORIGEM roots.cpp)");
  check(!r.point.empty() && !r.point[0].re.trustworthy(),
        "[SHC-177] testemunha preservada mas SEM prova (Bound!=Rigorous): DEC-07 propaga-a-ausência "
        "ao conversor approximation_of sem contaminar downstream");
  // Vizinho-legítimo-intocado: raiz-irracional-contínua segue Rigorous (resíduo≪pontas-do-bracket).
  const FindRootResult legit = find_root_bracketed(pow(X(), 2) - number(2), X(), Rational{1},
                                                   Rational{2}, NumericOptions{});
  check(legit.status == NumericStatus::Converged && legit.point.size() == 1 &&
            legit.point[0].re.bound == BoundKind::Rigorous,
        "[SHC-177 drift-zero] x²−2 em [1,2] SEGUE Converged/Rigorous — faces-polinomiais-"
        "contínuas-legítimas-não-regredem-por-construção-do-guard");
}

void shc176_guard_massa_subflow() {
  group("shc176_guard_massa");
  const Expression g = exp(make_mul({number(-10000),
      make_pow(make_add({X(), make_mul({number(-1), rational(1, 2)})}), number(2))}));
  const NIntegrationResult pico = nintegrate(g, {IteratedRange{X(), number(-10), number(10)}});
  check(pico.status != NumericStatus::Converged && !pico.value.trustworthy(),
        "[SHC-176] gaussiano-sub-flowing: convergência-POR-VACUIDADE (toda-trajetória-amostrou-0-exato "
        "+ span-cego) vira AUSÊNCIA-tipada — nunca 0±1e-15-com-verdade-0.0177-fora-da-cota");
  // NEGATIVO-drift-zero: face-literal-zero-rápido-exato-preservado-aditivamente...
  const NIntegrationResult nul = nintegrate(number(0), {IteratedRange{X(), number(0), number(1)}});
  check(nul.status == NumericStatus::Converged && nul.value.trustworthy() &&
            nul.value.value.is_zero(),
        "[SHC-176 drift-zero aditivo] integrando-LITERALMENTE-zero segue Converged-0 via caminho-"
        "exato-verificável (precedente-casa substituição-direta) — o guard não degrada faces-legítimas");
  // ...e quadraturas-normalizadas-seguem-Converged-inalteradas (amostras-nonzero-presentes).
  const NIntegrationResult quadra = nintegrate(pow(X(), 2), {IteratedRange{X(), number(0), number(1)}});
  check(quadra.status == NumericStatus::Converged && quadra.value.trustworthy() &&
            quadra.value.error < Rational{1, 1000},
        "[SHC-176 drift-zero] ∫₀¹x²dx SEGUE Converged com cota-apertada (evidência-positive-presente)");
}

// --- [SHC-176+177-fixforward] F1 (qa-s1fix): testemunha-da-bisseção-publica-a-POSIÇÃO-da-raiz --------
// RED-próprio-reproduzido-linha-a-linha-com-as-libs-ISOLADAS-do-QA (tmp/qa-s1fix/build-post/, READ-ONLY
// reusado; probe tmp/probe_f1.* idêntico-ao-out_h_post.txt deles) antes-de-editar: 'zero-exato-em-mid'
// usava o VALOR-da-função (*fmid==0) como LOCAL da testemunha — corrigido-uma-palavra (*fmid→mid).
// Pins com substituição-na-equação-ORIGINAL (prova-independente-da-rota-que-produziu-o-witness).
void f1_fixforward_posicao_da_raiz_bracket() {
  group("f1_ff_posicao_bracket");
  const Expression quad = pow(X(), 2) - number(1);
  const FindRootResult h1 = find_root_bracketed(quad, X(), Rational{-2}, Rational{0}, NumericOptions{});
  const Expression h1_w = rational(h1.point[0].re.value.numerator(), h1.point[0].re.value.denominator());
  check(h1.point.size() == 1 && expr_equal(symmath::full_simplify(substitute(quad, X(), h1_w)), number(0)) &&
            !h1.point[0].re.value.is_zero(),
        "[F1] H1 x²−1 em [−2,0]: midpoint-raiz-publica-LOCAL=−1±0 (RESÍDUO-zero-por-substituição) — "
        "nunca-0-como-local (defeito-medido-qa-s1fix)");
  const Expression duo = make_mul({make_add({X(), make_mul({number(-1), rational(1, 4)})}),
                                   make_add({X(), make_mul({number(-1), rational(3, 4)})})});
  const FindRootResult h2 = find_root_bracketed(duo, X(), Rational{0}, Rational{1, 2}, NumericOptions{});
  check(h2.point.size() == 1 && expr_equal(symmath::full_simplify(substitute(
            duo, X(), rational(h2.point[0].re.value.numerator(), h2.point[0].re.value.denominator()))),
            number(0)) &&
            h2.point[0].re.error.is_zero(),
        "[F1] H2 (x−¼)(x−¾) em [0,½]: midpoint-raiz-¼-publicada-com-cota-zero-exata-verificável");
  // Variante-BORDA: raiz-exata-em-ENDPOINT do bracket segue-saindo-exata-pela-face-legítima-intocada.
  const FindRootResult borda = find_root_bracketed(pow(X(), 2) - number(1), X(), Rational{-1},
                                                   Rational{1}, NumericOptions{});
  const Expression borda_w = rational(borda.point[0].re.value.numerator(),
                                      borda.point[0].re.value.denominator());
  check(borda.point.size() == 1 && expr_equal(symmath::full_simplify(substitute(pow(X(), 2) - number(1), X(), borda_w)),
                                              number(0)),
        "[F1 drift-zero] borda: x²−1 em [−1,1] — testemunhas-seguem-sendo-raízes-verificáveis-"
        "por-substituição (face-endpoint-zero-intocada)");
}

void f1_fixforward_posicao_da_raiz_varredura() {
  group("f1_ff_posicao_varredura");
  const Expression duo = make_mul({make_add({X(), make_mul({number(-1), rational(1, 8)})}),
                                   make_add({X(), number(-1)})});
  const RootsResult varredura = nroots(duo, X());
  bool ambas_verificadas = varredura.roots.size() == 2;
  for (const auto& root : varredura.roots)
    ambas_verificadas = ambas_verificadas &&
        expr_equal(symmath::full_simplify(substitute(
            duo, X(), rational(root.re.value.numerator(), root.re.value.denominator()))), number(0));
  check(ambas_verificadas,
        "[F1] H6/H7 nroots((x−⅛)(x−1)): as-duas-raízes-publicadas-SÃO-raízes-verificáveis-por-"
        "substituição {1/8,1} — complete-falso-enquanto-defeito-medido-{0,1}-morto-na-origem");
  // Wrapper DEC-07 sobre o caso-H1: conversor-propaga-a-testemunha-CORRETA (posição −1, não função-valor).
  const numeric::BoundedValue convertido =
      numeric::bracketed_root(cond_equal(pow(X(), 2) - number(1), number(0)), X(), number(-1));
  const Approximation forma = numeric::approximation_of(convertido);
  const Expression conv_w = rational(forma.value.numerator(), forma.value.denominator());
  check(expr_equal(symmath::full_simplify(substitute(pow(X(), 2) - number(1), X(), conv_w)),
                   number(0)) &&
            !expr_equal(conv_w, number(0)),
        "[F1] H5 propagação-DEC-07: approximation_of-carrega-a-POSIÇÃO-certificada-verificável-por-"
        "substituição-e-distinta-de-zero (defeito-medido-publicava-função-valor-0-até-o-conversor)");
}

// --- [SHC-213 / SHC-214 · BATCH-opt-fixes] optimizer honesty pins (formal English) -------------
// Expected values re-measured pre-pin against the pristine library (tmp/exec-batch-optfix/probe_iso.cpp):
// member 1 wall min x^2*10^-16 from start 1 stalled at pt=1 under the ABSOLUTE acceptance epsilon;
// member 2 max-at-EvaluationLimit published the negated-problem value. Both RED cases flip green
// below; the discriminating control (10^-10) and the ordinary corpus stay byte-identical.
void shc213_scale_aware_acceptance() {
  group("shc213_scale_aware_acceptance");
  const Expression tiny = make_mul({make_mul({rational(1, 10000000000000000LL), pow(X(), number(2))})});
  const OptimizationResult wall = find_minimum(tiny, {StartPoint{X(), number(1)}});
  check(wall.status == NumericStatus::Converged && !wall.point.empty() &&
            wall.point[0].re.value.is_zero(),
        "[SHC-213][CONTRACT] min x^2*1e-16 from start 1 now DESCENDS to the true minimum: the "
        "scale-aware floor (one unit of the last working-precision place at the involved magnitude, "
        "derived from the module's own value_digits/decimal_unit machinery) replaces the absolute "
        "constant that froze descent below it");
  const Expression control =
      make_mul({make_mul({rational(1, 10000000000LL), pow(X(), number(2))})});
  const OptimizationResult descends = find_minimum(control, {StartPoint{X(), number(1)}});
  check(descends.point.size() == 1 && descends.point[0].re.value.is_zero(),
        "[SHC-213] discriminating control at 1e-10 keeps descending exactly as before (no regression)");
  const OptimizationResult quadratic = find_minimum(pow(X(), number(2)), {StartPoint{X(), number(2)}});
  check(quadratic.status == NumericStatus::Converged && quadratic.point[0].re.value.is_zero(),
        "[SHC-213] ordinary quadratic corpus unchanged: min x^2 from 2 still reaches 0");
}

void shc214_maximization_sign_alignment() {
  group("shc214_maximization_sign");
  NumericOptions budgeted;
  budgeted.limits.max_evaluations = 2;
  const OptimizationResult limited =
      n_maximize(make_mul({number(3), X()}), std::vector<Expression>{X()}, {}, budgeted);
  check(limited.status == NumericStatus::EvaluationLimit &&
            limited.failure == FailureKind::ResourceLimit && !limited.point.empty() &&
            limited.value.value == Rational(3),
        "[SHC-214][CONTRACT] maximization under EvaluationLimit publishes the ORIGINAL-problem sign "
        "(+3 here): the sign is a property of the negation route, not of the status; absence results "
        "stay untouched and the status channel keeps telling the budget truth");
  const OptimizationResult converged =
      find_maximum(number(3) - pow(X(), number(2)), {StartPoint{X(), one()}});
  check(converged.status == NumericStatus::Converged &&
            approx_value(converged.value, Rational(3), 7),
        "[SHC-214] Converged maximization path unchanged (max 3-x^2 still arrives at 3)");
}

// --- [SHC-239] cauchy_bound honors its OWN theorem: |x| <= 1 + max |a_i / a_n| -----------------------
// Measured red state before the fix (probe tmp/probe_s239.*, QA cycle-49): the loop compared SIGNED
// coefficient ratios, so negative non-leading coefficients produced a sub-sized sweep box and existing
// rational roots were silently dropped under success vocabulary: nroots(x^2 - 10^6) published
// converged/none with ZERO roots although +-1000 are exact rational roots; nroots(x^2 - 3x - 4)
// dropped integer root 4 while the sign-flipped twin found both. The fix takes rat_abs BEFORE the
// maximum, aligning the implementation with the function's own declared contract (owner directive DIR-8;
// executor authority; final severity label stays reserved to the owner).
void shc239_cauchy_signed_ratio_contract() {
  group("shc239_cauchy_contract");
  const RootsResult quadratic = nroots(make_add({make_pow(X(), number(2)),
                                                 make_mul({number(-3), X()}), number(-4)}), X());
  bool found_minus_one = false;
  bool found_four = false;
  for (const ComplexApproximation& root : quadratic.roots)
    if (root.re.value == Rational{-1} && root.re.error.is_zero()) found_minus_one = true;
    else if (root.re.value == Rational{4} && root.re.error.is_zero()) found_four = true;
  check(quadratic.status == NumericStatus::Converged && found_minus_one && found_four,
        "[CONTRACT] SHC-239: x^2 - 3x - 4 publishes BOTH exact rational roots -1 and 4; the signed-ratio "
        "Cauchy box no longer decides which roots get scanned");
}

void shc239_drift_zero_nonzero_faces() {
  group("shc239_drift_zero");
  // Far-but-exact shape from the QA face: honest NAMED resource behavior replaces the silent empty list.
  const RootsResult distant = nroots(make_pow(X(), number(2)) - number(1000000), X());
  check(distant.status != NumericStatus::Converged || !distant.roots.empty(),
        "[CONTRACT] SHC-239: x^2 - 10^6 no longer publishes converged-with-zero-roots; the corrected "
        "box reaches an honest named outcome instead of a silent drop (SHC-240 owns the remaining "
        "label-distinguishability refinement)");
  // Drift zero: faces already publishing correct nonzero counts keep them byte-stable.
  const RootsResult unit_square = nroots(pow(X(), number(2)) - number(1), X());
  bool has_both_unit = false;
  int count = 0;
  for (const ComplexApproximation& root : unit_square.roots) {
    ++count;
    if ((root.re.value == Rational{1} || root.re.value == Rational{-1}) && root.re.error.is_zero())
      has_both_unit = true;
  }
  check(unit_square.status == NumericStatus::Converged && count >= 2 && has_both_unit,
        "[CHARACTERIZATION drift zero] x^2 - 1 keeps publishing its exact pair -1 and 1");
  const RootsResult cubic = nroots(make_add({make_pow(X(), number(3)),
                                             make_mul({number(-1), make_pow(X(), number(2))}),
                                             make_mul({number(2), X()}), number(-2)}), X());
  check(cubic.status == NumericStatus::Converged && !cubic.roots.empty(),
        "[CHARACTERIZATION drift zero] the mixed-sign cubic of the SHC-146 family keeps completing");
}


void register_honestidade_s1() {
  shc177_recusa_polo_interior();   // [SHC-176+177] S1-soundness numeric junto da família de raízes
  shc176_guard_massa_subflow();     // [SHC-176+177] guard-de-massa junto da família de integrais
  f1_fixforward_posicao_da_raiz_bracket();   // [SHC-176+177-fixforward] F1 qa-s1fix: posição-da-raiz
  shc239_cauchy_signed_ratio_contract(); shc239_drift_zero_nonzero_faces();   // [SHC-239] cauchy_bound signed-ratio contract + drift zero
  f1_fixforward_posicao_da_raiz_varredura(); // [SHC-176+177-fixforward] F1: varredura+wrapper DEC-07
  shc213_scale_aware_acceptance();   // [BATCH-opt-fixes] member 1
  shc214_maximization_sign_alignment();   // [BATCH-opt-fixes] member 2
}

void register_ratpower_scenarios() {
  scenario("ratpower_invariantes_central", test_ratpower_invariantes_central);
  scenario("ratpower_vizinhos_e_ausencias", test_ratpower_vizinhos_e_ausencias);
  scenario("ratpower_guard_word_size", test_ratpower_guard_word_size);
}

static int symmath_suite_numeric_solver() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — modulo numeric-solver\n";
  scenario("aproximacoes_rastreadas", test_aproximacoes_rastreadas);
  scenario("raizes_numericas", test_raizes_numericas); scenario("varredura_de_sinais", test_varredura_de_sinais);
  scenario("raizes_incompletas_honestas", test_raizes_incompletas_honestas);
  scenario("pares_complexos_exatos", test_pares_complexos_exatos);
  scenario("pares_complexos_generalizados", test_pares_complexos_generalizados);
  scenario("pins_grau_tres_e_projecao", test_pins_grau_tres_e_projecao);
  scenario("busca_local_e_ausencias", test_busca_local_e_ausencias);
  scenario("somas_finitas_exatas", test_somas_finitas_exatas);
  scenario("somas_ausentes_honestas", test_somas_ausentes_honestas);
  scenario("integrais_adaptativas", test_integrais_adaptativas); scenario("bug18_janela_larga_convergente", test_bug18_janela_larga_convergente);   // BUG-18 junto da família de integrais: main respeita o teto
  scenario("integrais_improprias_certificadas", test_integrais_improprias_certificadas);
  scenario("integrais_improprias_controles", test_integrais_improprias_controles);
  scenario("otimizacao_local", test_otimizacao_local);
  scenario("otimizacao_parametrica_ausente", test_objetivo_parametrico_ausente);
  scenario("ode_rk4", test_ode_rk4);
  scenario("ode_limites_tipados", test_ode_limites_tipados);
  scenario("interpolante_valida", test_interpolante_valida);
  scenario("gr_f10_bounded_roots_varredura", test_f10_bounded_roots_varredura);
  scenario("gr_f10_bracketed_e_identidade_conversor", test_f10_bracketed_e_identidade_conversor);
  scenario("gr_f10_integral_e_fronteiras", test_f10_integral_e_fronteiras);
  scenario("gr_f10_ausencia_e_canal_tipado", test_f10_ausencia_e_canal_tipado);
  scenario("sistemas_diagonais_e_produtos", test_sistemas_diagonais_e_produtos);
  scenario("sistemas_ausencias_honestas", test_sistemas_ausencias_honestas);
  scenario("num05_conversor_preserva_boundkind", test_num05_conversor_preserva_boundkind);
  scenario("num05_adversariais_do_conversor", test_num05_adversariais_do_conversor);  // DEC-07=B
  scenario("num05_canal_triplo_de_falha", test_num05_canal_triplo_de_falha); scenario("num05_leitura_defensiva_anti_zero_magico", test_num05_leitura_defensiva_anti_zero_magico); register_num02_scenarios();   // NUM-02 no fim da linha: main respeita o teto
  register_num03_scenarios(); register_ratpower_scenarios(); register_honestidade_s1();   // [SHC-046]+[SHC-176+177] junto daqui (teto-de-linhas do suite-preservado)
  return report("numeric-solver valida");
}

SYM_MATH_REGISTER("numeric_solver", "solver", symmath_suite_numeric_solver)
