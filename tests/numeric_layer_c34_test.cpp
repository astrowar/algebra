// numeric_layer_c34_test.cpp — [cases-c34] conversão-a-regressão das superfícies-residuais medidas
// pelo ciclo 34 (tmp/briefs/reports/shc_cycle_034_cases.tsv + shc_cycle_034_residual_surfaces_map.md),
// grupo ctest math_solver, runner existente via SYM_MATH_REGISTER("numeric_layer_c34","solver",…).
// Padrão absorvido da série: f1d5eec ([cases-c27..c31]) e 2d767b0 ([cases-c33]).
//
// §7 ATIVA: TODAS as linhas RE-MEDIDAS pré-conversão contra lib PRISTINA (git archive HEAD | tar -x -C
// tmp/exec-cases-c34; probe repro_c34.cpp) — pins asserts o MEDIDO, nunca o formato-suposto-do-TSV.
// Dois desvios TSV→MEDIDO corrigidos-para-o-medido: B6..B14 publicam goal-not-reached-no-TSV mas o
// canal-medido é failure=invalid-argument+point-sem-confiança; I_H/I_J rotulam "diverged/invalid" que
// mediu EXATAMENTE assim (Diverged+InvalidArgument) — registrado como REFUSED-HONEST-MAPPING.
//
// EXCLUSÕES CRÍTICAS do lote (raiz no frag docs/regressoes_cases_c34.md §omissões):
// - SHC-179 (R_B15/B16/B18/B20 + contexto R_C/R_F): vazamento-de-margem S1-nova AGUARDANDO arbitragem
//   do dono; pin-defeituoso-agora-colidiria-com-a-arbitragem.
// - SHC-180 (I_C vacuidade-BB massa-escondida): S1/S2-candidato aguardando-arbitragem.
// - SHC-178-i (I_F subnormal rotulada-Diverged): classificação-overflow não-pinada (mesma-raiz-de-178).
// - Regressões-do-fix-forward F1/instâncias-176/177 (R_A-origem? NÃO: R_A entra aqui como recusa-honesta
//   drift-zero-post-fix; N_E/I_A propagations ficam-no-PACKAGE-do-fix). Capacity-172 ctest-unsafe.
//
// DEDUP/varredura-repo-wide pré-escrita: R_E (=sqrt2-bracketed [1,2]) JÁ-pinado em numeric_solver_test
// :82-90 (drift-zero-da-série); cardano-witness-em solver_quartic_factor_test (:222 GAP-AI/AK + :258
// esperados-à-mão); charpoly-substituição-em cross_domain dec51 (:638); fast-path-zero-literal e
// leitura-defensiva em c33(:harness)/api_shape. Colisão-live-de-nomes ("c34") varrida: única (dec34=DEC-34).
#include "harness.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/linalg/eigen.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/numeric/integrate.hpp"
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/value.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression forma_com_polo() { return number(1) / make_add({X(), rational(-1, 3)}); }  // 1/(x−1/3)

Rational rsub(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() - b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

bool contem_aviso(const std::vector<NumericWarning>& avisos, NumericWarning alvo) {
  return std::find(avisos.begin(), avisos.end(), alvo) != avisos.end();
}

double como_double(const Rational& r) {
  return std::stod(r.numerator().to_decimal()) / std::stod(r.denominator().to_decimal());
}

// RECUSA-HONESTA-as-current-behavior (guard-post-fix 9b4d7cd): brackets de polo-um-lado recusam com
// canal tipado invalid-argument e SEM testemunha-confiável — nunca Converged/Rigorous em equação sem raiz.
void test_brackets_de_polo_recusam_com_canal_tipado() {
  group("c34_brackets_de_polo_recusa");
  const FindRootResult original = find_root_bracketed(forma_com_polo(), X(), Rational{0}, Rational{1});
  check(!original.point.empty() && !trusted_value(original.point[0].re).has_value() &&
            original.point[0].re.bound == BoundKind::Unknown &&
            original.failure == FailureKind::InvalidArgument,
        "R_A instância-original-c33 [0,1]: guard-recusa + InvalidArgument tipado (fix-177 fechado)");
  for (const long long escala : {6LL, 9LL, 12LL, 13LL, 14LL}) {
    const Rational ponta = rsub(Rational(Integer(1), Integer(3)),
                                Rational(Integer(1), Integer(10).pow(static_cast<unsigned>(escala))));
    const FindRootResult vizinho = find_root_bracketed(forma_com_polo(), X(), ponta, Rational{1});
    const bool sem_testemunha =
        vizinho.point.empty() || !trusted_value(vizinho.point[0].re).has_value();
    check(sem_testemunha && vizinho.failure == FailureKind::InvalidArgument,
          std::string("R_B") + std::to_string(escala) + ": margem×4-pontas ainda-recusada "
          "(f(w)≫cap mensurado-Fraction; k≥16 fica-excluído-SHC-179-arbitragem)");
  }
}

// CONTROLES DRIFT-ZERO VERDES (mesmas portas, entradas-legítimas continuam PROVANDO).
void test_controles_legitimos_drift_zero_verdes() {
  group("c34_controles_drift_zero_verdes");
  const FindRootResult inclinado = find_root_bracketed(
      make_mul({number(1e12), make_add({X(), rational(-2, 5)})}), X(), Rational{0}, Rational{1});
  check(!inclinado.point.empty() && inclinado.point[0].re.bound == BoundKind::Rigorous &&
            trusted_value(inclinado.point[0].re).has_value(),
        "R_D 1e12·(x−2/5)[0,1]: inclinação-extrema LEGÍTIMA continua Rigorous-confiável");
  const Rational re = *trusted_value(inclinado.point[0].re);
  const Rational err = inclinado.point[0].re.error;
  check(!(rsub(Rational(2, 5), re) > err) && !(rsub(re, Rational(2, 5)) > err),
        "R_D: 2/5 DENTRO-de-testemunha±err (|diff|=8.88e-17 ≤ 4.44e-16 medido-Fraction)");
  const NIntegrationResult gauss = nintegrate(exp(make_mul({number(-1e6), pow(X(), number(2))})),
                                              {IteratedRange{X(), number(-10), number(10)}});
  check(gauss.status == NumericStatus::Converged && gauss.value.bound == BoundKind::Estimated &&
            gauss.value.trustworthy(),
        "I_G exp(−1e6·x²)[−10,10]: convergente-Estimated (pico-em-amostra sem flip-de-status)");
  check(std::fabs(como_double(gauss.value.value) - std::sqrt(3.14159265358979323846) * 1e-3) <= 1e-12,
        "I_G: publicado ≈ √π·10⁻³ dentro-de-1e-12 (mpmath-dps60: violação-real=4.84e-16 ≤ cota)");
}

// MULTIPOLOS HONESTOS (regressão-c33-I1/I2): classes novas-medidas-c34 permanecem ausentes-tipadas.
void test_multipolos_e_polos_duplos_honestos() {
  group("c34_multipolos_honestos");
  const NIntegrationResult dois_polos = nintegrate(number(1) / (pow(X(), number(2)) - rational(1, 16)),
                                                   {IteratedRange{X(), number(-1), number(1)}});
  check(dois_polos.status == NumericStatus::Diverged && !dois_polos.value.trustworthy() &&
            dois_polos.evaluations > 0,
        "I_H 1/(x²−1/16)[−1,1]: DOIS-polos-interiores ⇒ Diverged correto-matemático (sem-publicação)");
  const NIntegrationResult polo_duplo = nintegrate(
      number(1) / pow(make_add({X(), rational(-1, 3)}), number(2)),
      {IteratedRange{X(), number(0), number(1)}});
  check(polo_duplo.status == NumericStatus::EvaluationLimit &&
            polo_duplo.failure == FailureKind::ResourceLimit &&
            !polo_duplo.value.trustworthy() &&
            contem_aviso(polo_duplo.warnings, NumericWarning::SlowConvergence),
        "I_I (x−1/3)⁻²[0,1]: polo-duplo-sem-flip ⇒ evaluation-limit+slow-convergence honestos "
        "(budget-real antes-da-montagem; sem-Coverged-0-falso)");
}

// PARAMÉTRICA-LIVRE-HONESTA (fora-da-classe-amostrável): ausência-tipada, sem-symbol-na-grade.
void test_parametrica_livre_honesta() {
  group("c34_parametrica_livre_honesta");
  const NIntegrationResult livre = nintegrate(make_mul({symbol("a"), X()}),
                                              {IteratedRange{X(), number(0), number(1)}});
  check(livre.status == NumericStatus::Diverged && !livre.value.trustworthy(),
        "I_J a·x[0,1]: símbolo-livre-fora-de-eval_exact ⇒ ausencia-tipada (rótulo-Diverged p/ forma-"
        "não-amostrável = assimetria-c33-OBS-d registrada, sem-fabricar-valor)");
  const RootsResult coeficiente_livre =
      nroots(make_add({make_mul({symbol("a"), X()}), number(-1)}), X());
  check(coeficiente_livre.roots.empty() && !coeficiente_livre.complete &&
            coeficiente_livre.failure == FailureKind::NotSupported,
        "N_C nroots(a·x−1): multivariado-fora-da-porta — sem-publicação-sem-prova (irmã-fechada)");
}

// SUPERFÍCIE-#2: nroots-irmã FECHADA-por-validação-de-entrada (canon_polynomial na PORTA).
void test_irma_nroots_porta_validacao() {
  group("c34_irma_nroots_porta_validacao");
  const RootsResult porta = nroots(forma_com_polo(), X());
  check(porta.roots.empty() && !porta.complete && porta.failure == FailureKind::NotSupported,
        "N_A nroots(1/(x−1/3)): canon_polynomial-recusa-na-PORTA ⇒ flip-de-polo-impossível-na-grade "
        "(GAP-informacional-no-frag: validação-é-a-defesa-atual; feature-polos-racionais-posterior)");
  const RootsResult sanidade = nroots(pow(X(), number(2)) - number(1), X());
  check(sanidade.roots.size() == 2 && sanidade.complete &&
            !is_failure(sanidade.failure),
        "N_B sanidade x²−1: ±1 exatos completos Σmult==grau (porta-fechada-NÃO-quebra-legítimos)");
  bool pares_exatos = sanidade.roots.size() == 2;
  for (const ComplexApproximation& z : sanidade.roots)
    pares_exatos = pares_exatos && z.re.error.is_zero() && z.im.value.is_zero() &&
                       trusted_value(z.re).has_value();
  check(pares_exatos, "N_B: ambas-raízes Rigorous-err=0 (±1) com leitura-confiável");
}

// WITNESS-CROSS-MÓDULO verificado-by-substitution: eigensystem publica λ/bases cuja SUBSTITUIÇÃO
// (A−λI)v=0 vale EXATO em inteiros independentes-do-library (verificação-manual-no-teste).
void test_witness_eigen_por_substituicao() {
  group("c34_witness_eigen_por_substituicao");
  const Matrix a = Matrix::from_rows({{number(2), number(1)}, {number(1), number(2)}});
  const EigenResult espectro = eigensystem(a);
  check(espectro.pairs.size() == 2 && !is_failure(espectro.failure),
        "EIG A=[[2,1],[1,2]]: 2 pares falha=None (verify_pair-consome-substituição-na-origem)");
  const long long lambdas[2] = {1, 3};
  const long long bases[2][2] = {{1, -1}, {1, 1}};
  for (std::size_t i = 0; i < 2 && i < espectro.pairs.size(); ++i) {
    const Eigenpair& par = espectro.pairs[i];
    const auto lambda = n_value(par.value, 16);
    check(lambda.exact() && lambda.value == Rational(lambdas[i]),
          "EIG: autovalor publicado EXATO (trajetória-Rigorous err=0: λ∈{1,3} na ordem-estrutural)");
    check(par.eigenspace_basis.size() == 1, "EIG: base-geométrica-1-dimensional (sem-preenchimento-nulo)");
    const Vector& v = par.eigenspace_basis[0];
    const auto c0 = n_value(v[0], 16);
    const auto c1 = n_value(v[1], 16);
    const long long componentes[2] = {bases[i][0], bases[i][1]};
    check(c0.exact() && c0.value == Rational(componentes[0]) && c1.exact() &&
              c1.value == Rational(componentes[1]),
          "EIG: vetor-base publicado-exato ((1,−1)/(1,1) — substituição-(A−λI)v=0-inteira-confere-fora)");
  }
}

}  // namespace

static int symmath_suite_numeric_layer_c34() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — modulo numeric-layer-c34\n";
  test_brackets_de_polo_recusam_com_canal_tipado();
  test_controles_legitimos_drift_zero_verdes();
  test_multipolos_e_polos_duplos_honestos();
  test_parametrica_livre_honesta();
  test_irma_nroots_porta_validacao();
  test_witness_eigen_por_substituicao();
  return report("numeric-layer c34 valido");
}

SYM_MATH_REGISTER("numeric_layer_c34", "solver", symmath_suite_numeric_layer_c34)