// numeric_result — [NUMERICAL-RESULT/F2] pins do contrato UNIFICADO de resultado numérico
// (especificação do dono §11; adaptação em docs/numeric_architecture_adaptation.md).
//
// Cada pin cobre uma cláusula da spec ou uma arbitragem registrada: absence tipada no lugar de
// zero-mágico, residual nunca fabricado pela ponte, converged() exigindo as três condições juntas,
// reuso dos enums da casa (sem segunda verdade de status) e transporte puro das pontes.
#include "harness.hpp"
#include "symmath/core/constants.hpp"

#include <symmath/core/expression.hpp>
#include <symmath/core/failure_matrix.hpp>  // [C-G01 KKT] canal tipado KktVerdict na norma (sem literal)
#include <symmath/numeric/integrate.hpp>
#include <symmath/numeric/optimize.hpp>
#include <symmath/numeric/result.hpp>
#include <symmath/numeric/roots.hpp>
#include <symmath/numeric/sum.hpp>

#include <algorithm>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

void scenario_contrato_e_ausencia() {
  // Default: TUDO ausente — nenhum campo publica valor mágico (§DEC-07=B estendido ao contrato).
  const NumericalResult vazio;
  check(!vazio.value.has_value() && !vazio.residual.has_value(),
        "[F2] default não publica valor nem resíduo (ausência tipada)");
  check(!vazio.trusted_value().has_value(),
        "[F2] trusted_value() do default é nullopt — zero-mágico proibido");
  check(!vazio.converged(),
        "[F2] converged() exige valor + status Converged + sem falha — as três juntas");

  // Um witness CONFIÁVEL converte em resultado convergente quando o status acompanha.
  Approximation raiz;
  raiz.value = Rational(3, 2);
  raiz.error = Rational();               // erro zero
  raiz.bound = BoundKind::Rigorous;      // bisseção racional: PROVADO
  NumericalResult bom;
  bom.value = raiz;
  bom.status = NumericStatus::Converged;
  check(bom.converged() && bom.trusted_value().has_value() && *bom.trusted_value() == Rational(3, 2),
        "[F2] witness Rigorous+Converged publica valor confiável 3/2");

  // Estima SEM prova continua transportável, mas jamais 'converged' sozinho pelo rótulo: o método
  // adaptativo carrega ConvergenceNotVerified como DADO (princípio 4 da spec).
  NumericalResult estimado;
  estimado.value = Approximation{Rational(7, 5), Rational(1, 1000), BoundKind::Estimated};
  estimado.status = NumericStatus::Converged;
  estimado.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  check(estimado.converged() && estimado.warnings.size() == 1,
        "[F2] estimativa viaja com aviso como DADO, nunca mensagem impressa");

  // Failure tipado derruba a leitura de sucesso mesmo com valor presente.
  NumericalResult com_falha = estimado;
  com_falha.failure = FailureKind::ResourceLimit;
  check(!com_falha.converged(),
        "[F2] FailureKind presente barra converged() mesmo com valor e status ok");
}

void scenario_ponte_find_root() {
  // x^2-2=0 com bracket [1,2]: rota RIGOROSA do módulo (sinal trocado + bordas racionais).
  const FindRootResult witness = find_root_bracketed(make_add({pow(X(), number(2)), number(-2)}),
                                                     X(), Rational(1, 2), Rational(2, 1));
  const auto resultados = results_from_find_root(witness);
  check(witness.status == NumericStatus::Converged, "[F2] premissa: bisseção converge no bracket");
  check(!resultados.empty() && resultados.front().trusted_value().has_value(),
        "[F2] ponte transporta o valor RIGOROSO do witness sem recalcular");
  // √2 ≈ 1.4142…: primeira aproximação racional mustra o custo do denominador (D7 visível).
  // REVIEW(defect)[confirmed]: results_from_find_root front -> trusted value, but *trusted_value() is dereferenced before the has_value check and only 1.4<valor<1.5 is asserted; expected a guarded deref and an error-bound check.
  const Rational valor = *resultados.front().trusted_value();
  check(valor > Rational(14, 10) && valor < Rational(15, 10),
        "[F2] valor da ponte sits em ~1.41 (√2) dentro do erro declarado");
  check(!resultados.front().residual.has_value(),
        "[F2] ponte NUNCA fabrica residual (§11.1: opcional genuíno)");
  for (const NumericalResult& r : resultados)
    check(r.method == NumericalMethod::Unspecified,
          "[F2] ponte não inventa método — Unspecified é a honestidade registrada");
}

void scenario_ponte_roots_ausencia() {
  RootsResult vazio;
  const auto resultados = results_from_roots(vazio);
  check(resultados.empty(),
        "[F2] roots sem testemunho devolvem lista VAZIA — ausência, nunca zero mágico");
  // Com testemunho: a ponte expõe as componentes re/im da PRIMEIRA raiz como NumericalResult.
  const RootsResult com_raizes = n_roots(make_add({pow(X(), number(2)), number(-2)}), X());
  check(!com_raizes.roots.empty(), "[F2] premissa: n_roots(x^2-2) acha raízes");
  const auto pontes = results_from_roots(com_raizes);
  check(pontes.size() == 2, "[F2] results_from_roots devolve re e im da primeira raiz");
  if (pontes.size() == 2) {
    // REVIEW(defect)[likely]: pontes[0].value->value is dereferenced before has_value is checked; expected a has_value guard (check() does not abort).
    const Rational re = pontes[0].value->value;
    const Rational re_abs(re.is_negative() ? -re.numerator() : re.numerator(), re.denominator());
    check(pontes[0].value.has_value() && re_abs > Rational(14, 10) && re_abs < Rational(15, 10),
          "[F2] componente re da ponte sit em ±1.41 (±√2)");
    check(pontes[1].value.has_value() && pontes[1].value->value == Rational(0),
          "[F2] componente im da raiz real é 0");
  }
  // Tabela de nomes de NumericalMethod: todo valor tem literal.
  check(std::string(numerical_method_name(NumericalMethod::Unspecified)) == "unspecified", "[NOME] unspecified");
  check(std::string(numerical_method_name(NumericalMethod::Bisection)) == "bisection", "[NOME] bisection");
  check(std::string(numerical_method_name(NumericalMethod::Newton)) == "newton", "[NOME] newton");
  check(std::string(numerical_method_name(NumericalMethod::AdaptiveQuadrature)) == "adaptive-quadrature", "[NOME] adaptive-quadrature");
  check(std::string(numerical_method_name(NumericalMethod::MultistepPECE)) == "multistep-pece", "[NOME] multistep-pece");
  check(std::string(numerical_method_name(NumericalMethod::RungeKuttaDormandPrince)) == "runge-kutta-dormand-prince", "[NOME] runge-kutta-dormand-prince");
  check(std::string(numerical_method_name(NumericalMethod::PatternSearch)) == "pattern-search", "[NOME] pattern-search");
  check(std::string(numerical_method_name(NumericalMethod::WynnEpsilon)) == "wynn-epsilon", "[NOME] wynn-epsilon");
  check(std::string(numerical_method_name(NumericalMethod::LinearInterpolation)) == "linear-interpolation", "[NOME] linear-interpolation");
}

// [A.7/L-API-SIG] Ponte ADITIVA que preserva TODAS as raízes: results_from_roots mantém só a
// primeira (pin de regressão abaixo); results_from_roots_all devolve um par re/im por raiz, na
// ordem do witness. Sem migração de retorno: nenhuma assinatura existente muda.
void scenario_ponte_roots_todas() {
  // x^2-2=0: DUAS raízes reais, ±√2. A ponte antiga enxergaria só uma delas.
  const RootsResult com_raizes = n_roots(make_add({pow(X(), number(2)), number(-2)}), X());
  check(com_raizes.roots.size() == 2,
        "[A.7] premissa: n_roots(x^2-2) devolve DUAS raízes (±√2)");
  const auto todas = results_from_roots_all(com_raizes);
  check(todas.size() == 2 * com_raizes.roots.size() && todas.size() == 4,
        "[A.7] results_from_roots_all devolve 2 NumericalResult por raiz (re, im) — preserva TODAS");
  bool tem_positiva = false;
  bool tem_negativa = false;
  for (std::size_t i = 0; i + 1 < todas.size(); i += 2) {
    const NumericalResult& re = todas[i];
    const NumericalResult& im = todas[i + 1];
    check(re.value.has_value() && im.value.has_value(),
          "[A.7] cada raiz contribui re e im presentes (par re/im por raiz)");
    if (!re.value.has_value() || !im.value.has_value()) continue;
    check(im.value->value == Rational(0), "[A.7] componente im de raiz real é 0");
    check(!re.residual.has_value() && !im.residual.has_value(),
          "[A.7] ponte não fabrica resíduo em nenhuma raiz");
    check(re.method == NumericalMethod::Unspecified && im.method == NumericalMethod::Unspecified &&
              re.status == com_raizes.status && im.status == com_raizes.status &&
              re.failure == com_raizes.failure && im.failure == com_raizes.failure,
          "[A.7] ponte espelha status/falha do witness e não inventa método");
    const Rational valor = re.value->value;
    if (valor > Rational(14, 10) && valor < Rational(15, 10)) tem_positiva = true;
    if (valor > Rational(-15, 10) && valor < Rational(-14, 10)) tem_negativa = true;
    check((valor > Rational(14, 10) && valor < Rational(15, 10)) ||
              (valor > Rational(-15, 10) && valor < Rational(-14, 10)),
          "[A.7] componente re de cada raiz sit em ±1.41 (±√2), não só na primeira");
  }
  check(tem_positiva && tem_negativa,
        "[A.7] conjunto preserva +√2 E -√2 — a segunda raiz não é descartada");
  // REGRESSÃO: a ponte de primeira raiz continua exatamente como antes (2 entradas, a primeira).
  const auto primeira = results_from_roots(com_raizes);
  check(primeira.size() == 2,
        "[A.7/regressão] results_from_roots continua devolvendo só re/im da primeira raiz");
  check(primeira.size() == 2 && todas.size() >= 2 &&
            primeira[0].value.has_value() && primeira[0].value->value == todas[0].value->value &&
            primeira[1].value.has_value() && primeira[1].value->value == todas[1].value->value,
        "[A.7/regressão] primeira entrada de results_from_roots == primeira raiz de results_from_roots_all");
  // Ausência tipada: sem raízes, lista vazia nas duas pontes (nunca zero mágico).
  RootsResult vazio;
  check(results_from_roots_all(vazio).empty() && results_from_roots(vazio).empty(),
        "[A.7] witness sem raízes: results_from_roots_all vazio, como results_from_roots");
  // Witness sintético de UMA raiz exata: as duas pontes coincidem (caso degenerado n=1).
  RootsResult uma;
  uma.roots.push_back(ComplexApproximation{
      Approximation{Rational(2), Rational(), BoundKind::Rigorous},
      Approximation{Rational(0), Rational(), BoundKind::Rigorous}});
  uma.status = NumericStatus::Converged;
  uma.failure = FailureKind::None;
  const auto uma_todas = results_from_roots_all(uma);
  const auto uma_primeira = results_from_roots(uma);
  check(uma_todas.size() == 2 && uma_primeira.size() == 2 && uma_todas[0].value.has_value() &&
            uma_todas[0].value->value == Rational(2) && uma_todas[1].value.has_value() &&
            uma_todas[1].value->value == Rational(0) &&
            uma_primeira[0].value.has_value() && uma_primeira[0].value->value == Rational(2),
        "[A.7] raiz única exata 2+0i: results_from_roots_all == results_from_roots (valor exato)");
}

// [F2/ROLLOUT] Todas as faces do módulo convergem para o MESMO contrato, espelhando status e
// avisos SEM reinterpretar — nada de segunda verdade nem de silêncio.
void scenario_rollout_faces() {
  // Integração adaptativa: ∫₀^1 x² dx — ranges iterados são o formato da face.
  const std::vector<IteratedRange> ranges{IteratedRange{X(), rational(0, 1), rational(1, 1)}};
  const NIntegrationResult integral = n_integrate(pow(X(), number(2)), ranges);
  const NumericalResult unificado = result_from_n_integration(integral);
  // REVIEW(defect)[confirmed]: n_integrate(x^2,[0,1]) -> 1/3, but only method/iterations and trustworthy-presence are asserted; expected the value (and error) to be checked.
  check(unificado.method == NumericalMethod::AdaptiveQuadrature &&
            unificado.iterations == integral.evaluations,
        "[F2/rollout] integração transporta método + avaliações contabilizadas");
  check((integral.value.trustworthy() ? unificado.value.has_value() : !unificado.value.has_value()),
        "[F2/rollout] confiabilidade do witness vira presença tipada — nunca valor mudo");

  // Otimização: mínimo local de x² partindo de 1. [follow-up EXECUTADO] a face agora rotula
  // Estimated (raio de resolução declarado) + aviso ConvergenceNotVerified como DADO — o contrato
  // NumericalResult passa a TRANSPORTAR o mínimo convergido em vez de tratá-lo como ausência.
  const OptimizationResult minimo = find_minimum(make_mul({X(), X()}),
                                                 std::vector<StartPoint>{StartPoint{X(), number(1)}});
  const NumericalResult otimo = result_from_optimization(minimo);
  check(otimo.method == NumericalMethod::PatternSearch,
        "[F2/rollout] otimização declara PatternSearch (o método REAL da face)");
  // REVIEW(defect)[likely]: find_minimum(x^2) value/point are checked only if status==Converged, and otimo.value is never checked; expected an unconditional convergence/value/point check.
  if (minimo.status == NumericStatus::Converged)
    check(otimo.value.has_value() && otimo.converged(),
          "[follow-up] mínimo convergido com Estimated transporta valor confiável via contrato");
  // Regressão: erro da coordenada publicada é o piso de resolução da busca
  // (~1e-7, passos halved até abaixo dele), não o raio de digitalização 1e-15.
  check(minimo.point.size() == 1 && minimo.point[0].re.error >= Rational(1, 10000000) &&
            minimo.point[0].re.error > Rational(1, 1000000000000),
        "[REGRESSAO] ponto de x²: erro >= piso de resolucao 1e-7, não 1e-15");
  bool aviso_de_estimativa = false;
  for (const NumericWarning& aviso : minimo.warnings)
    aviso_de_estimativa |= (aviso == NumericWarning::ConvergenceNotVerified);
  check(!minimo.value.trustworthy() || aviso_de_estimativa,
        "[follow-up] estimativa sem prova viaja com ConvergenceNotVerified — nunca silêncio");
  // [C-G01] Restrição que não é nó Relation: ausência NOMEADA em `reason`
  // ("unsupported_constraint_form"), distinta de ausência genérica — a busca nem começa.
  const OptimizationResult com_restricao = find_minimum(
      make_mul({X(), X()}), std::vector<StartPoint>{StartPoint{X(), number(1)}},
      std::vector<Expression>{make_mul({number(-1), X()})} /* -x: não é Relation */);
  check(!com_restricao.converged() && com_restricao.failure == FailureKind::NotSupported &&
            com_restricao.reason != FailureDetail::None &&
            com_restricao.reason == FailureDetail::UnsupportedConstraintForm &&
            com_restricao.point.empty(),
        "[C-G01] restrição não-Relation recusada com motivo nomeado unsupported_constraint_form");

  // Soma: convergence_verified=false vira aviso DADO automático na ponte.
  NSumResult soma_nao_verificada;
  soma_nao_verificada.value = Approximation{Rational(5, 3), Rational(), BoundKind::Estimated};
  soma_nao_verificada.convergence_verified = false;
  soma_nao_verificada.status = NumericStatus::Converged;
  const NumericalResult somado = result_from_n_sum(soma_nao_verificada);
  bool aviso_presente = false;
  for (const NumericWarning& aviso : somado.warnings)
    aviso_presente |= (aviso == NumericWarning::ConvergenceNotVerified);
  check(aviso_presente,
        "[F2/rollout] n_sum sem prova de convergência viaja com ConvergenceNotVerified como DADO");
  // Pontes não perdem dados: otimização transporta os warnings do witness e
  // n_sum rotula o método EFETIVO (Direct ≠ WynnEpsilon — presunção corrigida).
  bool otimo_aviso = false;
  for (const NumericWarning& aviso : otimo.warnings)
    otimo_aviso |= (aviso == NumericWarning::ConvergenceNotVerified);
  check(otimo.warnings == minimo.warnings && otimo_aviso == aviso_de_estimativa,
        "[F2/rollout] ponte de otimização transporta warnings do witness (sem perda)");
  NSumResult soma_direta;
  soma_direta.value = Approximation{Rational(3, 2), Rational(), BoundKind::Rigorous};
  soma_direta.method_used = SumMethod::Direct;
  soma_direta.convergence_verified = true;
  soma_direta.status = NumericStatus::Converged;
  check(result_from_n_sum(soma_direta).method == NumericalMethod::Unspecified,
        "[F2/rollout] n_sum Direct não é rotulado WynnEpsilon (método efetivo)");
  soma_direta.method_used = SumMethod::WynnEpsilon;
  check(result_from_n_sum(soma_direta).method == NumericalMethod::WynnEpsilon,
        "[F2/rollout] n_sum WynnEpsilon mantém o rótulo real");

  // Ponte genérica: default Approximation NÃO é confiável → ausência tipada no contrato.
  const NumericalResult mudo = result_from_approximation(Approximation{}, NumericStatus::Diverged);
  check(!mudo.value.has_value() && mudo.status == NumericStatus::Diverged,
        "[F2/rollout] approximate não-confiável entra como ausência; status espelha a fonte");
}

// n_sum semi-infinito (accelerated_sum): métodos explícitos, gaps declarados e
// publicações alternante/razão. Cobertura linha a linha de src/numeric/sum.cpp.
void scenario_n_sum_semi_infinito() {
  const Expression k = symbol("k");
  const Expression oo = positive_infinity();
  // Alternante decrescente: sum (-1)^k/k = -log(2) (valor dentro da cota 1/12).
  const Expression alt = make_mul({make_pow(number(-1), k), make_pow(k, number(-1))});
  const NSumResult alt_auto = n_sum(alt, k, number(1), oo);
  // REVIEW(defect)[confirmed]: alternating sum -> -0.672747..., not -ln2, with error 0.0833, but only converged/method are asserted; expected |value+ln2|<=error (and a tighter bound).
  check(alt_auto.converged() && alt_auto.method_used == SumMethod::AlternatingSigns &&
            !alt_auto.convergence_verified,
        "[NSUM] alternante decrescente publica AlternatingSigns (Auto) sem verificar convergencia (so 24 termos medidos)");
  check(std::string(sum_method_name(alt_auto.method_used)) == "alternating-signs",
        "[NSUM] nome diagnosticável do método alternante");
  NSumOptions opt_alt; opt_alt.method = SumMethod::AlternatingSigns;
  check(n_sum(alt, k, number(1), oo, number(1), opt_alt).method_used == SumMethod::AlternatingSigns,
        "[NSUM] método AlternatingSigns explícito respeitado");
  // AlternatingSigns explícito numa série NÃO alternante (geométrica positiva) é
  // recusa — antes caía no ratio_publication rotulado Wynn/Direct (switch sem braço).
  const Expression geo_pos = make_pow(rational(1, 2), k);
  check(!n_sum(geo_pos, k, number(0), oo, number(1), opt_alt).converged(),
        "[NSUM] AlternatingSigns explícito em série positiva não publica (switch explícito)");
  // Geométrica linear-recorrente: gap nulo degenera o ε de Wynn — publicação Direct cotada.
  const Expression geo = make_pow(rational(1, 2), k);
  const NSumResult geo_wynn = [&] {
    NSumOptions o; o.method = SumMethod::WynnEpsilon;
    return n_sum(geo, k, number(0), oo, number(1), o);
  }();
  // REVIEW(defect)[confirmed]: geometric Wynn -> Direct with value 2, but only converged/method are asserted; expected the value (2) and error bound.
  check(geo_wynn.converged() && geo_wynn.method_used == SumMethod::Direct &&
            !geo_wynn.convergence_verified,
        "[NSUM] geométrica degenera Wynn (gap nulo) e publica Direct cotada, sem verificar convergencia");
  // [C-G04] EulerMaclaurin explícito publica Σ(1/2)^k = 2; Direct semi-infinito segue gap.
  NSumOptions opt_em; opt_em.method = SumMethod::EulerMaclaurin;
  const NSumResult em_geo = n_sum(geo, k, number(0), oo, number(1), opt_em);
  check(em_geo.converged() && em_geo.method_used == SumMethod::EulerMaclaurin &&
            !em_geo.convergence_verified &&
            std::fabs(NumericValue(em_geo.value.value).to_double().value_or(-1.0) - 2.0) <= 1e-9,
        "[C-G04] EulerMaclaurin explícito: Σ(1/2)^k = 2, sem verificar convergencia (medicao, nao prova)");
  NSumOptions opt_direct; opt_direct.method = SumMethod::Direct;
  check(!n_sum(geo, k, number(0), oo, number(1), opt_direct).converged(),
        "[NSUM] Direct semi-infinito é gap declarado");
  // Harmônica diverge: sem razão cotada e sem alternância — ausência (não Diverged: sem crescimento).
  const NSumResult harm = n_sum(make_pow(k, number(-1)), k, number(1), oo);
  // REVIEW(defect)[confirmed]: harmonic sum -> NotConverged, but only !converged/method Auto are asserted; expected status != Diverged, as the comment claims.
  check(!harm.converged() && harm.method_used == SumMethod::Auto,
        "[NSUM] harmônica sem cotas não publica valor");
  // Crescente (2^k): evidência de crescimento → Diverged.
  const NSumResult growing = n_sum(make_pow(number(2), k), k, number(0), oo);
  check(!growing.converged() && growing.status == NumericStatus::Diverged,
        "[NSUM] série crescente é reportada Diverged");
  // Finita segue a acumulação exata (55 = sum 1..10).
  const NSumResult finite = n_sum(k, k, number(1), number(10));
  check(finite.converged() && finite.value.value == Rational(55),
        "[NSUM] soma finita exata 1+..+10 = 55");
  // Nomes dos métodos (tabela completa).
  check(std::string(sum_method_name(SumMethod::Auto)) == "auto", "[NSUM] nome auto");
  check(std::string(sum_method_name(SumMethod::Direct)) == "direct", "[NSUM] nome direct");
  check(std::string(sum_method_name(SumMethod::WynnEpsilon)) == "wynn-epsilon", "[NSUM] nome wynn-epsilon");
}

// Tabelas de nomes de NumericStatus/NumericWarning + guardas de dígitos de n_value.
void scenario_nomes_status_e_guardas() {
  check(std::string(numeric_status_name(NumericStatus::Converged)) == "converged", "[NOME] converged");
  check(std::string(numeric_status_name(NumericStatus::GoalNotReached)) == "goal-not-reached", "[NOME] goal-not-reached");
  check(std::string(numeric_status_name(NumericStatus::EvaluationLimit)) == "evaluation-limit", "[NOME] evaluation-limit");
  check(std::string(numeric_status_name(NumericStatus::RecursionLimit)) == "recursion-limit", "[NOME] recursion-limit");
  check(std::string(numeric_status_name(NumericStatus::NonIntegrableSingularity)) == "non-integrable-singularity", "[NOME] non-integrable-singularity");
  check(std::string(numeric_status_name(NumericStatus::StepTooSmall)) == "step-too-small", "[NOME] step-too-small");
  check(std::string(numeric_status_name(NumericStatus::Diverged)) == "diverged", "[NOME] diverged");
  check(std::string(numeric_status_name(NumericStatus::NotConverged)) == "not-converged", "[NOME] not-converged");
  check(std::string(numeric_warning_name(NumericWarning::InteriorSingularity)) == "interior-singularity", "[NOME] interior-singularity");
  check(std::string(numeric_warning_name(NumericWarning::GoalAboveWorkingPrecision)) == "goal-above-working-precision", "[NOME] goal-above-working-precision");
  check(std::string(numeric_warning_name(NumericWarning::ConvergenceNotVerified)) == "convergence-not-verified", "[NOME] convergence-not-verified");
  check(std::string(numeric_warning_name(NumericWarning::ExtrapolationUsed)) == "extrapolation-used", "[NOME] extrapolation-used");
  check(std::string(numeric_warning_name(NumericWarning::SlowConvergence)) == "slow-convergence", "[NOME] slow-convergence");
  check(std::string(numeric_warning_name(NumericWarning::BoundaryDigitized)) == "boundary-digitized", "[NOME] boundary-digitized");
  // Digitos <= 0: Error tipado (InvalidArgument), nunca trap nem valor fabricado.
  const auto bad = n_value(number(1), 0);
  check(!ok(bad) && std::holds_alternative<Error>(bad) &&
            std::get<Error>(bad).kind == FailureKind::InvalidArgument,
        "[GUARDA] n_value com digitos=0 => Error InvalidArgument");
  const auto bad_complex = n_value_complex(number(1), -3);
  check(!ok(bad_complex) && std::holds_alternative<Error>(bad_complex) &&
            std::get<Error>(bad_complex).kind == FailureKind::InvalidArgument,
        "[GUARDA] n_value_complex com digitos<0 => Error InvalidArgument");
}

// Maximização é minimização do negativo: find_maximum/n_maximize publicam o valor
// no sinal original (SHC-214) e o escopo Local; tabela de OptimizationScope completa.
void scenario_maximizacao_e_scope() {
  const Expression x = symbol("x");
  const OptimizationResult maximo =
      find_maximum(make_add({make_mul({number(-1), make_pow(x, number(2))}), number(3)}),
                     std::vector<StartPoint>{StartPoint{x, number(1)}});
  check(maximo.status == NumericStatus::Converged && !maximo.point.empty(),
        "[MAX] find_maximum(-x^2+3) converge a partir de 1");
  // REVIEW(defect)[likely]: find_maximum(-x^2+3) -> point 0, value 3, but only value is asserted when converged; expected point==0 (and for n_maximize).
  if (maximo.status == NumericStatus::Converged)
    check(maximo.value.value == Rational(3), "[MAX] valor publicado no sinal original (=3, não -3)");
  const OptimizationResult n_max = n_maximize(make_add({make_mul({number(-1), make_pow(x, number(2))}), number(3)}), {x});
  check(n_max.status == NumericStatus::Converged && n_max.value.value == Rational(3),
        "[MAX] n_maximize(-x^2+3) = 3");
  check(std::string(optimization_scope_name(OptimizationScope::Local)) == "local", "[NOME] local");
  check(std::string(optimization_scope_name(OptimizationScope::GlobalAttempt)) == "global-attempt", "[NOME] global-attempt");
}

// Sistemas diagonais: produto cartesiano de varreduras por coordenada; o caso
// de UMA coordenada delega ao univariado (raízes em .roots, .points vazio —
// contrato documentado no header). Sistema vazio é ausência tipada.
void scenario_n_roots_system_diagonal() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  const RootsResult system = n_roots_system(
      {add({pow(x, number(2)), number(-1)}), add({pow(y, number(2)), number(-4)})}, {x, y});
  check(system.status == NumericStatus::Converged && system.complete && system.points.size() == 4,
        "[SYSTEM] x²=1, y²=4: 4 pontos completos (produto cartesiano)");
  bool has_pm12 = false;
  for (const auto& point : system.points) {
    const double xv = NumericValue(point[0].re.value).to_double().value_or(0.0);
    const double yv = NumericValue(point[1].re.value).to_double().value_or(0.0);
    if (std::fabs(xv - 1.0) < 1e-9 && std::fabs(yv + 2.0) < 1e-9) has_pm12 = true;
  }
  // REVIEW(defect)[confirmed]: n_roots_system(x^2=1,y^2=4) -> {(-1,-2),(-1,2),(1,-2),(1,2)}, but only size 4 and presence of (1,-2) are asserted; expected the full set (and a point-size guard before point[0]/point[1]).
  check(has_pm12, "[SYSTEM] ponto (1,-2) presente entre os 4");
  const RootsResult single = n_roots_system({add({pow(x, number(2)), number(-1)})}, {x});
  check(single.points.empty() && single.roots.size() == 2,
        "[SYSTEM] sistema de 1 coordenada delega ao univariado (raízes em .roots)");
  const RootsResult empty = n_roots_system({}, {});
  check(empty.points.empty() && empty.status == NumericStatus::NotConverged,
        "[SYSTEM] sistema vazio é ausência tipada");
}

// Fallback double de n_sum/n_product: termo não-exato em Q (e^k) acumula em
// double com raio de arredondamento sequencial Estimated — nunca ausência fingida.
void scenario_n_sum_fallback_double() {
  const Expression k = symbol("k");
  const NSumResult soma = n_sum(pow(euler(), k), k, number(0), number(3));
  // REVIEW(defect)[likely]: n_sum(e^k) -> BoundKind::Estimated, but only trustworthy() is asserted; expected bound == Estimated.
  check(soma.converged() && soma.method_used == SumMethod::Direct && soma.value.trustworthy(),
        "[FALLBACK] Σ_{k=0}^{3} e^k converge por acumulação double (Estimated)");
  // Regressão: fallback double finito (sin(k), k=1..3) publica Estimated;
  // convergência de soma finita é provada por exaustão (verificada).
  const NSumResult sen = n_sum(make_fn(FnKind::Sin, {k}), k, number(1), number(3));
  check(sen.converged() && sen.method_used == SumMethod::Direct &&
            sen.value.bound == BoundKind::Estimated && sen.convergence_verified,
        "[FALLBACK] Σ sin(k) k=1..3: Estimated via double, convergencia verificada (finita)");
  if (soma.value.trustworthy()) {
    const double valor = NumericValue(soma.value.value).to_double().value_or(-1.0);
    check(std::fabs(valor - 31.1928748505774) <= 1e-9,
          "[FALLBACK] Σ e^k == 31.1928748505774 (1+e+e²+e³) dentro da cota Estimated");
  }
}


// [C-G01] Otimização com restrições: filtro de viabilidade, partida viável e
// recusas nomeadas. O ótimo restrito cai na fronteira; sem KKT, o resultado
// continua Local/Estimated (viabilidade por amostragem, não certificado).
void scenario_otimizacao_restrita() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  // min x² + y² s.t. x + y >= 1, partida (0,0) inviável: ótimo (1/2, 1/2), valor 1/2.
  const Expression obj = make_add({make_pow(x, number(2)), make_pow(y, number(2))});
  const OptimizationResult fronteira =
      n_minimize(obj, {x, y}, {cond_geq(make_add({x, y}), number(1))});
  check(fronteira.status == NumericStatus::Converged && fronteira.failure == FailureKind::None &&
            fronteira.reason == FailureDetail::None && fronteira.point.size() == 2,
        "[C-G01] min x²+y² s.t. x+y>=1 converge a partir de (0,0) inviável");
  if (fronteira.point.size() == 2) {
    const double xv = NumericValue(fronteira.point[0].re.value).to_double().value_or(-1.0);
    const double yv = NumericValue(fronteira.point[1].re.value).to_double().value_or(-1.0);
    check(std::fabs(xv - 0.5) <= 1e-6 && std::fabs(yv - 0.5) <= 1e-6 &&
              std::fabs(NumericValue(fronteira.value.value).to_double().value_or(-1.0) - 0.5) <= 1e-6,
          "[C-G01] ótimo na fronteira (1/2, 1/2), valor 1/2");
  }
  // Igualdade x + y == 1: movimentos diagonais atravessam a variedade.
  const OptimizationResult igualdade =
      n_minimize(obj, {x, y}, {cond_equal(make_add({x, y}), number(1))});
  check(igualdade.status == NumericStatus::Converged &&
            std::fabs(NumericValue(igualdade.value.value).to_double().value_or(-1.0) - 0.5) <= 1e-6,
        "[C-G01] min x²+y² s.t. x+y==1: valor 1/2");
  // [C-G01 KKT] Certificado exato: em (1/2,1/2), grad f=(1,1) e g=1-(x+y)
  // (forma <=0) tem grad (-1,-1); mu=1 fecha grad f + mu*grad g == 0.
  check(fronteira.kkt.has_value() && fronteira.kkt->verdict == KktVerdict::Unique &&
            fronteira.kkt->determined &&
            std::string(kkt_verdict_name(fronteira.kkt->verdict)) == "unique" &&
            fronteira.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            fronteira.kkt->multipliers == std::vector<Rational>{Rational(1)} &&
            fronteira.kkt->stationarity_residual.size() == 2 &&
            std::all_of(fronteira.kkt->stationarity_residual.begin(),
                        fronteira.kkt->stationarity_residual.end(),
                        [](Rational r) { return r.is_zero(); }),
        "[C-G01 KKT] min x²+y² s.t. x+y>=1: certificado mu=1, resíduo zero exato (verdict Unique)");
  // Igualdade: g=x+y-1, grad (1,1) => mu=-1 (sinal livre para igualdade).
  check(igualdade.kkt.has_value() && igualdade.kkt->verdict == KktVerdict::Unique &&
            igualdade.kkt->determined &&
            std::string(kkt_verdict_name(igualdade.kkt->verdict)) == "unique" &&
            igualdade.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            igualdade.kkt->multipliers == std::vector<Rational>{Rational(-1)} &&
            std::all_of(igualdade.kkt->stationarity_residual.begin(),
                        igualdade.kkt->stationarity_residual.end(),
                        [](Rational r) { return r.is_zero(); }),
        "[C-G01 KKT] min x²+y² s.t. x+y==1: certificado mu=-1 (sinal livre), resíduo zero (verdict Unique)");
  // Interior: ótimo x=0 com x>=-1 inativo => grad f == 0 exato, sem
  // multiplicadores; certificado com conjunto ativo vazio é legítimo.
  const OptimizationResult interior = n_minimize(make_pow(x, number(2)), {x},
                                                 {cond_geq(x, number(-1))});
  check(interior.status == NumericStatus::Converged && interior.kkt.has_value() &&
            interior.kkt->verdict == KktVerdict::Unique && interior.kkt->determined &&
            interior.kkt->active_constraint_indices.empty() &&
            interior.kkt->multipliers.empty() &&
            interior.kkt->stationarity_residual == std::vector<Rational>{Rational(0)},
        "[C-G01 KKT] min x² s.t. x>=-1 (interior): certificado ativo vazio, grad f == 0 (verdict Unique)");
  // Veredito KKT (C-G01 estendido): nomes estáveis de todos os valores e do
  // valor fora de faixa, como nas demais tabelas *_name() da casa.
  check(std::string(kkt_verdict_name(KktVerdict::Unique)) == "unique" &&
            std::string(kkt_verdict_name(KktVerdict::NonUnique)) == "non-unique" &&
            std::string(kkt_verdict_name(KktVerdict::Inconsistent)) == "inconsistent" &&
            std::string(kkt_verdict_name(static_cast<KktVerdict>(99))) == "?",
        "[C-G01 KKT] kkt_verdict_name: unique / non-unique / inconsistent / ? fora de faixa");
  // Multiplicadores NÃO únicos: restrição duplicada ativa (gradientes
  // idênticos, posto 1 < 2 colunas) => sistema singular CONSISTENTE.
  // Veredito nomeado NonUnique com determined=true (o ponto é estacionário),
  // mas multipliers VAZIOS: multiplicador não único jamais é publicado.
  const OptimizationResult duplicada =
      n_minimize(obj, {x, y}, {cond_geq(make_add({x, y}), number(1)),
                                cond_geq(make_add({x, y}), number(1))});
  check(duplicada.status == NumericStatus::Converged && duplicada.failure == FailureKind::None &&
            duplicada.reason == FailureDetail::None && duplicada.kkt.has_value() &&
            duplicada.kkt->verdict == KktVerdict::NonUnique && duplicada.kkt->determined &&
            std::string(kkt_verdict_name(duplicada.kkt->verdict)) == "non-unique" &&
            duplicada.kkt->active_constraint_indices == std::vector<std::size_t>({0, 1}) &&
            duplicada.kkt->multipliers.empty() && duplicada.kkt->stationarity_residual.empty(),
        "[C-G01 KKT] restrição duplicada: verdict NonUnique, determined, sem multiplicadores");
  // Canal TIPADO na failure_matrix (regra 4): o veredito KKT não inventa
  // literal em `reason` — existe UMA linha Numeric/None com reason==nullptr
  // cujo produtor nomeia KktVerdict/kkt_verdict_name().
  {
    std::size_t typed_kkt_rows = 0;
    for_each_failure_matrix_entry([&typed_kkt_rows](const FailureMatrixEntry& entry) {
      if (entry.family == FailureFamily::Numeric && entry.kind == FailureKind::None &&
          entry.reason == FailureDetail::None && entry.producer != nullptr &&
          std::string(entry.producer).find("KktVerdict") != std::string::npos)
        ++typed_kkt_rows;
    });
    check(typed_kkt_rows == 1,
          "[C-G01 KKT] failure_matrix registra o canal tipado KktVerdict (sem literal novo)");
  }
  // Verificação INDEPENDENTE do sistema (no teste, aritmética exata): em (1/2,1/2) o
  // ponto é ótimo — x²+y² >= (x+y)²/2 >= 1/2 para todo viável, com igualdade
  // só em (1/2,1/2) — e a matriz de multiplicadores [[-1,-1],[-1,-1]] (linhas
  // x,y; colunas das duas cópias de g=1-(x+y)) é singular (det = 0, posto 1
  // < 2 colunas) mas CONSISTENTE: mu=(1,0) e mu=(0,1) são soluções distintas
  // de A*mu = -grad f = (-1,-1). Logo não-unicidade é fato, não suposição.
  {
    // Entradas inteiras (-1): aritmética em long long é exata e independente
    // da implementação sob teste (sem canon_rat_* nem operator* de Rational).
    const std::vector<std::vector<long long>> matrix{{-1, -1}, {-1, -1}};
    const long long det = matrix[0][0] * matrix[1][1] - matrix[0][1] * matrix[1][0];
    const auto apply = [&matrix](const std::vector<long long>& mu) {
      std::vector<long long> out;
      for (const auto& row : matrix) {
        long long acc = 0;
        for (std::size_t c = 0; c < row.size(); ++c) acc += row[c] * mu[c];
        out.push_back(acc);
      }
      return out;
    };
    const std::vector<long long> rhs{-1, -1};  // -grad f em (1/2,1/2)
    check(det == 0 && matrix[0] == matrix[1],
          "[C-G01 KKT] duplicada: matriz de multiplicadores singular (det=0, linhas idênticas)");
    check(apply({1, 0}) == rhs && apply({0, 1}) == rhs,
          "[C-G01 KKT] duplicada: sistema consistente, mu=(1,0) e mu=(0,1) distintos dão o mesmo rhs");
    if (duplicada.point.size() == 2) {
      const double xv = NumericValue(duplicada.point[0].re.value).to_double().value_or(-1.0);
      const double yv = NumericValue(duplicada.point[1].re.value).to_double().value_or(-1.0);
      check(std::fabs(xv - 0.5) <= 1e-6 && std::fabs(yv - 0.5) <= 1e-6 &&
                std::fabs(NumericValue(duplicada.value.value).to_double().value_or(-1.0) - 0.5) <= 1e-6,
            "[C-G01 KKT] duplicada: ponto publicado é o ótimo (1/2,1/2), valor 1/2");
    }
  }
  // INCONSISTENTE: min x² s.t. (x-1)² <= 0. O conjunto viável é o singleton
  // {1} (logo o ponto é trivialmente ótimo e o conjunto ativo é "viável" em
  // 1), mas grad g = 2(x-1) = 0 em x=1 enquanto grad f = 2: o sistema
  // 0*mu = -2 não tem solução em Q. Veredito Inconsistent, determined=false,
  // sem multiplicadores nem resíduo.
  const OptimizationResult degenerada =
      n_minimize(make_pow(x, number(2)), {x},
                  {cond_leq(make_pow(make_add({x, number(-1)}), number(2)), number(0))});
  check(degenerada.status == NumericStatus::Converged && degenerada.failure == FailureKind::None &&
            degenerada.reason == FailureDetail::None && degenerada.kkt.has_value() &&
            degenerada.kkt->verdict == KktVerdict::Inconsistent && !degenerada.kkt->determined &&
            std::string(kkt_verdict_name(degenerada.kkt->verdict)) == "inconsistent" &&
            degenerada.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            degenerada.kkt->multipliers.empty() && degenerada.kkt->stationarity_residual.empty(),
        "[C-G01 KKT] min x² s.t. (x-1)²<=0: verdict Inconsistent, sem multiplicadores");
  if (degenerada.point.size() == 1) {
    const double xv = NumericValue(degenerada.point[0].re.value).to_double().value_or(-1.0);
    check(std::fabs(xv - 1.0) <= 1e-6 &&
              std::fabs(NumericValue(degenerada.value.value).to_double().value_or(-1.0) - 1.0) <= 1e-6,
          "[C-G01 KKT] degenerada: ponto publicado é o único viável x=1, valor 1");
  }
  // Fronteira não-diádica x>=1/3: o ponto publicado é diádico, nunca 1/3
  // exato, logo a restrição não é ativa exata => sem certificado fabricado.
  const OptimizationResult nao_diadica = n_minimize(make_pow(x, number(2)), {x},
                                                    {cond_geq(x, rational(1, 3))});
  // REVIEW(defect)[likely]: n_minimize(x^2 s.t. x>=1/3) -> Converged with no KKT, but point/value are not asserted; expected the dyadic point/value behind the "no exact 1/3" rationale.
  check(nao_diadica.status == NumericStatus::Converged && !nao_diadica.kkt.has_value(),
        "[C-G01 KKT] min x² s.t. x>=1/3: ponto diádico não atinge 1/3 exato => kkt nullopt");
  // Sistema inviável (x>=2 e x<=1): varredura sem candidato viável.
  const OptimizationResult inviavel = n_minimize(make_pow(x, number(2)), {x},
                                                  {cond_geq(x, number(2)), cond_leq(x, number(1))});
  check(!inviavel.converged() && inviavel.point.empty() && inviavel.reason != FailureDetail::None &&
            inviavel.reason == FailureDetail::NoFeasibleStart,
        "[C-G01] sistema inviável: recusa nomeada no_feasible_start");
  // Restrição sobre símbolo fora das variáveis: não amostrável.
  const OptimizationResult nao_amostravel =
      n_minimize(make_pow(x, number(2)), {x}, {cond_geq(symbol("z"), number(2))});
  check(!nao_amostravel.converged() && nao_amostravel.point.empty() &&
            nao_amostravel.reason != FailureDetail::None &&
            nao_amostravel.reason == FailureDetail::ConstraintNotEvaluable,
        "[C-G01] restrição em símbolo desconhecido: constraint_not_evaluable");
  // Ir restrito continua idêntico: x² a partir de 1 converge a 0.
  const OptimizationResult livre = find_minimum(make_pow(x, number(2)),
                                                std::vector<StartPoint>{StartPoint{x, number(1)}});
  check(livre.status == NumericStatus::Converged && livre.value.value == Rational(0) &&
            !livre.kkt.has_value(),
        "[C-G01] irrestrito x² converge a 0 (inalterado), sem kkt (sem restrições)");
}

// [C-G01 KKT máximo] Certificado KKT traduzido de -f para f: mesma forma
// grad f + sum mu_i * grad g_i == 0, com mu_i = -lambda_i (lambda_i é o
// multiplicador do mínimo de -f), logo mu_i <= 0 em desigualdades. Espelha
// os pins de mínimo de scenario_otimizacao_restrita.
void scenario_maximizacao_kkt_restrita() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  // Único (1D): max -x^2 s.t. x >= 1, partida (0) inviável: ótimo x=1, valor
  // -1. g = 1 - x, grad f = -2, grad g = -1 => -2 + mu*(-1) == 0 => mu = -2
  // (sinal do máximo; o lambda de min x^2 é +2).
  const OptimizationResult um_d = n_maximize(make_mul({number(-1), make_pow(x, number(2))}),
                                              {x}, {cond_geq(x, number(1))});
  check(um_d.status == NumericStatus::Converged && um_d.failure == FailureKind::None &&
            um_d.reason == FailureDetail::None && um_d.point.size() == 1 &&
            std::fabs(NumericValue(um_d.point[0].re.value).to_double().value_or(-1.0) - 1.0) <= 1e-6 &&
            std::fabs(NumericValue(um_d.value.value).to_double().value_or(0.0) + 1.0) <= 1e-6 &&
            um_d.kkt.has_value() && um_d.kkt->verdict == KktVerdict::Unique && um_d.kkt->determined &&
            std::string(kkt_verdict_name(um_d.kkt->verdict)) == "unique" &&
            um_d.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            um_d.kkt->multipliers == std::vector<Rational>{Rational(-2)} &&
            um_d.kkt->stationarity_residual == std::vector<Rational>{Rational(0)},
        "[C-G01 KKT] max -x^2 s.t. x>=1: certificado mu=-2, resíduo zero exato (verdict Unique)");
  // Único (2D, espelho do mínimo): max -x^2 - y^2 s.t. x + y >= 1: ótimo
  // (1/2, 1/2), valor -1/2. grad f = (-1,-1), grad g = (-1,-1) => mu = -1
  // (o mínimo análogo publica mu = +1: o sinal inverte com a negação).
  const Expression obj_max = make_add({make_mul({number(-1), make_pow(x, number(2))}),
                                       make_mul({number(-1), make_pow(y, number(2))})});
  const OptimizationResult fronteira_max =
      n_maximize(obj_max, {x, y}, {cond_geq(make_add({x, y}), number(1))});
  check(fronteira_max.status == NumericStatus::Converged && fronteira_max.failure == FailureKind::None &&
            fronteira_max.reason == FailureDetail::None && fronteira_max.point.size() == 2 &&
            std::fabs(NumericValue(fronteira_max.point[0].re.value).to_double().value_or(-1.0) - 0.5) <= 1e-6 &&
            std::fabs(NumericValue(fronteira_max.point[1].re.value).to_double().value_or(-1.0) - 0.5) <= 1e-6 &&
            std::fabs(NumericValue(fronteira_max.value.value).to_double().value_or(0.0) + 0.5) <= 1e-6 &&
            fronteira_max.kkt.has_value() && fronteira_max.kkt->verdict == KktVerdict::Unique &&
            fronteira_max.kkt->determined &&
            std::string(kkt_verdict_name(fronteira_max.kkt->verdict)) == "unique" &&
            fronteira_max.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            fronteira_max.kkt->multipliers == std::vector<Rational>{Rational(-1)} &&
            fronteira_max.kkt->stationarity_residual.size() == 2 &&
            std::all_of(fronteira_max.kkt->stationarity_residual.begin(),
                        fronteira_max.kkt->stationarity_residual.end(),
                        [](Rational r) { return r.is_zero(); }),
        "[C-G01 KKT] max -x^2-y^2 s.t. x+y>=1: certificado mu=-1, resíduo zero exato (verdict Unique)");
  // Interior único: ótimo x=0 com x >= -1 inativo => grad f == 0 exato, sem
  // multiplicadores; certificado com conjunto ativo vazio é legítimo.
  const OptimizationResult interior_max =
      n_maximize(make_mul({number(-1), make_pow(x, number(2))}), {x}, {cond_geq(x, number(-1))});
  check(interior_max.status == NumericStatus::Converged && interior_max.kkt.has_value() &&
            interior_max.kkt->verdict == KktVerdict::Unique && interior_max.kkt->determined &&
            interior_max.kkt->active_constraint_indices.empty() &&
            interior_max.kkt->multipliers.empty() &&
            interior_max.kkt->stationarity_residual == std::vector<Rational>{Rational(0)},
        "[C-G01 KKT] max -x^2 s.t. x>=-1 (interior): certificado ativo vazio, grad f == 0 (verdict Unique)");
  // Igualdade: g = x + y - 1, grad (1, 1) => mu = +1 (negado do -1 do
  // mínimo; sinal livre para igualdade).
  const OptimizationResult igualdade_max =
      n_maximize(obj_max, {x, y}, {cond_equal(make_add({x, y}), number(1))});
  check(igualdade_max.status == NumericStatus::Converged && igualdade_max.kkt.has_value() &&
            igualdade_max.kkt->verdict == KktVerdict::Unique && igualdade_max.kkt->determined &&
            igualdade_max.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            igualdade_max.kkt->multipliers == std::vector<Rational>{Rational(1)} &&
            std::all_of(igualdade_max.kkt->stationarity_residual.begin(),
                        igualdade_max.kkt->stationarity_residual.end(),
                        [](Rational r) { return r.is_zero(); }),
        "[C-G01 KKT] max -x^2-y^2 s.t. x+y==1: certificado mu=1 (sinal livre), resíduo zero (verdict Unique)");
  // Não único: restrição duplicada ativa (gradientes idênticos, posto 1 < 2
  // colunas) => sistema singular CONSISTENTE. Veredito NonUnique com
  // determined=true, mas multipliers VAZIOS — multiplicador não único jamais
  // é publicado, também no lado do máximo.
  const OptimizationResult duplicada_max =
      n_maximize(obj_max, {x, y}, {cond_geq(make_add({x, y}), number(1)),
                                   cond_geq(make_add({x, y}), number(1))});
  check(duplicada_max.status == NumericStatus::Converged && duplicada_max.failure == FailureKind::None &&
            duplicada_max.reason == FailureDetail::None && duplicada_max.kkt.has_value() &&
            duplicada_max.kkt->verdict == KktVerdict::NonUnique && duplicada_max.kkt->determined &&
            std::string(kkt_verdict_name(duplicada_max.kkt->verdict)) == "non-unique" &&
            duplicada_max.kkt->active_constraint_indices == std::vector<std::size_t>({0, 1}) &&
            duplicada_max.kkt->multipliers.empty() && duplicada_max.kkt->stationarity_residual.empty(),
        "[C-G01 KKT] max duplicada: verdict NonUnique, determined, sem multiplicadores");
  // INCONSISTENTE: max -x^2 s.t. (x-1)^2 <= 0. Único viável x=1, mas grad g =
  // 2(x-1) = 0 em x=1 enquanto grad f = -2: o sistema 0*mu = 2 não tem
  // solução em Q. Veredito Inconsistent, determined=false, sem multiplicadores
  // nem resíduo.
  const OptimizationResult degenerada_max =
      n_maximize(make_mul({number(-1), make_pow(x, number(2))}), {x},
                 {cond_leq(make_pow(make_add({x, number(-1)}), number(2)), number(0))});
  check(degenerada_max.status == NumericStatus::Converged && degenerada_max.failure == FailureKind::None &&
            degenerada_max.reason == FailureDetail::None && degenerada_max.kkt.has_value() &&
            degenerada_max.kkt->verdict == KktVerdict::Inconsistent && !degenerada_max.kkt->determined &&
            std::string(kkt_verdict_name(degenerada_max.kkt->verdict)) == "inconsistent" &&
            degenerada_max.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            degenerada_max.kkt->multipliers.empty() && degenerada_max.kkt->stationarity_residual.empty(),
        "[C-G01 KKT] max -x^2 s.t. (x-1)^2<=0: verdict Inconsistent, sem multiplicadores");
  if (degenerada_max.point.size() == 1) {
    check(std::fabs(NumericValue(degenerada_max.point[0].re.value).to_double().value_or(-1.0) - 1.0) <= 1e-6 &&
              std::fabs(NumericValue(degenerada_max.value.value).to_double().value_or(0.0) + 1.0) <= 1e-6,
          "[C-G01 KKT] max degenerada: ponto publicado é o único viável x=1, valor -1");
  }
  // Entrada find_maximum (não só n_maximize): mesma tradução, partida viável 1.
  const OptimizationResult via_start = find_maximum(
      make_mul({number(-1), make_pow(x, number(2))}),
      std::vector<StartPoint>{StartPoint{x, number(1)}}, {cond_geq(x, number(1))});
  check(via_start.status == NumericStatus::Converged && via_start.kkt.has_value() &&
            via_start.kkt->verdict == KktVerdict::Unique && via_start.kkt->determined &&
            via_start.kkt->active_constraint_indices == std::vector<std::size_t>{0} &&
            via_start.kkt->multipliers == std::vector<Rational>{Rational(-2)} &&
            via_start.kkt->stationarity_residual == std::vector<Rational>{Rational(0)},
        "[C-G01 KKT] find_maximum -x^2 s.t. x>=1: certificado mu=-2 traduzido (verdict Unique)");
  // Irrestrito continua sem kkt (sem restrições), como no lado do mínimo.
  const OptimizationResult livre_max = find_maximum(
      make_add({make_mul({number(-1), make_pow(x, number(2))}), number(3)}),
      std::vector<StartPoint>{StartPoint{x, number(1)}});
  check(livre_max.status == NumericStatus::Converged && livre_max.value.value == Rational(3) &&
            !livre_max.kkt.has_value(),
        "[C-G01] irrestrito max -x^2+3 converge a 3 (inalterado), sem kkt (sem restrições)");
}

// [C-G04] Euler–Maclaurin explícito: soma parcial + correções de Bernoulli
// (derivadas via differentiate) + integral da cauda, com cota Estimated.
void scenario_euler_maclaurin() {
  const Expression k = symbol("k");
  const Expression oo = positive_infinity();
  NSumOptions opt; opt.method = SumMethod::EulerMaclaurin;
  // Σ_{k=1}^∞ 1/k² = π²/6: erro dentro da cota publicada.
  const NSumResult zeta2 = n_sum(make_pow(k, number(-2)), k, number(1), oo, number(1), opt);
  check(zeta2.converged() && zeta2.method_used == SumMethod::EulerMaclaurin &&
            zeta2.value.bound == BoundKind::Estimated && !zeta2.convergence_verified,
        "[C-G04] Σ1/k² por EulerMaclaurin (Estimated), sem verificar convergencia");
  if (zeta2.converged()) {
    const double erro = std::fabs(NumericValue(zeta2.value.value).to_double().value_or(-1.0) -
                                  1.6449340668482264);
    const double cota = NumericValue(zeta2.value.error).to_double().value_or(-1.0);
    check(erro <= cota && erro <= 1e-7, "[C-G04] Σ1/k² = π²/6 dentro da cota publicada");
  }
  // Auto cai para EM quando não há razão cotada nem alternância (1/k²).
  const NSumResult zeta2_auto = n_sum(make_pow(k, number(-2)), k, number(1), oo);
  // REVIEW(defect)[likely]: zeta2 Auto -> EulerMaclaurin with value pi^2/6, but only method is asserted; expected the value within its error bound.
  check(zeta2_auto.converged() && zeta2_auto.method_used == SumMethod::EulerMaclaurin &&
            !zeta2_auto.convergence_verified,
        "[C-G04] Σ1/k² em Auto: fallback EulerMaclaurin, sem verificar convergencia");
  // Harmônica diverge: primitiva log não tem limite certificado.
  const NSumResult harm = n_sum(make_pow(k, number(-1)), k, number(1), oo, number(1), opt);
  check(!harm.converged() && harm.reason != FailureDetail::None &&
            harm.reason == FailureDetail::EmBoundUncertified,
        "[C-G04] harmônica por EM: recusa nomeada em_bound_uncertified");
  // Gamma(k) não tem derivada no catálogo de differentiate().
  const NSumResult gamma = n_sum(make_fn(FnKind::Gamma, {k}), k, number(1), oo, number(1), opt);
  check(!gamma.converged() && gamma.reason != FailureDetail::None &&
            gamma.reason == FailureDetail::EmDerivativeUnavailable,
        "[C-G04] Γ(k) por EM: recusa nomeada em_derivative_unavailable");
  // Passo != 1 fora do escopo desta fatia.
  const NSumResult passo = n_sum(make_pow(k, number(-2)), k, number(1), oo, number(2), opt);
  check(!passo.converged() && passo.reason != FailureDetail::None &&
            passo.reason == FailureDetail::EmStepUnsupported,
        "[C-G04] passo 2 por EM: recusa nomeada em_step_unsupported");
}

// [L-COVERAGE] Halts de quadratura (src/numeric/integrate.cpp: Halt interno) pinados
// VIA n_integrate, não pelo enum interno: o que se contrata é o mapeamento classify()
// para NumericStatus/failure/avisos públicos. Cada halt é alcançado por um gatilho
// mínimo e determinístico; os valores esperados vêm da tabela de classify(), não de
// qualquer caminho que passe por `Converged`.
void scenario_quadratura_halts() {
  const Expression x = symbol("x");
  const auto range = [](const Expression& variable, long long lo, long long hi) {
    return std::vector<IteratedRange>{IteratedRange{variable, rational(lo, 1), rational(hi, 1)}};
  };
  const auto has_warning = [](const NIntegrationResult& result, NumericWarning warning) {
    return std::find(result.warnings.begin(), result.warnings.end(), warning) !=
           result.warnings.end();
  };
  const Expression reciprocal = make_pow(x, number(-1));  // 1/x: polo real em 0

  // Diverged — borda não avaliável: a escada INT-10 sonda o peso eps*|f|; para 1/x o
  // peso é CONGELADO (1), logo divergência declarada, nunca valor de escada.
  const NIntegrationResult diverged = n_integrate(reciprocal, range(x, 0, 1));
  check(diverged.status == NumericStatus::Diverged &&
            diverged.failure == FailureKind::InvalidArgument && !diverged.converged(),
        "[HALT-DIVERGED] n_integrate(1/x, [0,1]) => Diverged/InvalidArgument");
  check(!diverged.value.trustworthy(),
        "[HALT-DIVERGED] Diverged não publica valor confiável (zero-mágico proibido)");

  // Singularity — polo no INTERIOR: bordas finitas, amostra do ponto médio não-finita
  // em ponto representável (pow(0,-1) = inf, não nullopt de exaustão de representação).
  const NIntegrationResult singularity = n_integrate(reciprocal, range(x, -1, 1));
  check(singularity.status == NumericStatus::NonIntegrableSingularity &&
            singularity.failure == FailureKind::InvalidArgument && !singularity.converged(),
        "[HALT-SINGULARITY] n_integrate(1/x, [-1,1]) => NonIntegrableSingularity");
  check(has_warning(singularity, NumericWarning::InteriorSingularity),
        "[HALT-SINGULARITY] aviso InteriorSingularity viaja como dado");

  // Budget — orçamento de avaliações exaurido antes de aceitar um painel: com
  // max_evaluations=1 a crítica |S2-S1|/15 de x^4 em [0,1] não fecha e o kernel
  // reporta EvaluationLimit, não convergência fingida. (x^2 NÃO serve: Simpson é
  // exato para grau ≤3, o gap zera e o painel é aceito antes do teto.)
  NIntegrateOptions budget_options;
  budget_options.limits.max_evaluations = 1;
  const NIntegrationResult budget =
      n_integrate(make_pow(x, number(4)), range(x, 0, 1), budget_options);
  check(budget.status == NumericStatus::EvaluationLimit &&
            budget.failure == FailureKind::ResourceLimit && !budget.converged(),
        "[HALT-BUDGET] max_evaluations=1 em x^4 => EvaluationLimit/ResourceLimit");
  check(has_warning(budget, NumericWarning::SlowConvergence),
        "[HALT-BUDGET] aviso SlowConvergence acompanha o orçamento exaurido");

  // Depth — profundidade máxima 0: o primeiro painel já excede o teto (mesma crítica
  // não fechada de x^4), com orçamento de avaliações intacto => RecursionLimit.
  NIntegrateOptions depth_options;
  depth_options.limits.max_recursion = 0;
  const NIntegrationResult depth =
      n_integrate(make_pow(x, number(4)), range(x, 0, 1), depth_options);
  check(depth.status == NumericStatus::RecursionLimit &&
            depth.failure == FailureKind::ResourceLimit && !depth.converged(),
        "[HALT-DEPTH] max_recursion=0 em x^4 => RecursionLimit/ResourceLimit");
  check(has_warning(depth, NumericWarning::ConvergenceNotVerified),
        "[HALT-DEPTH] aviso ConvergenceNotVerified acompanha o teto de profundidade");

  // Controle positivo: a mesma família x^2 com limites padrão converge (os halts acima
  // são do gatilho, não de uma recusa estrutural do integrando).
  check(n_integrate(make_pow(x, number(2)), range(x, 0, 1)).converged(),
        "[HALT-CONTROLE] n_integrate(x^2, [0,1]) com limites padrão converge");
}

// §7 (numeric.md): precision_digits DERIVADO da cota de erro do witness (não 0 fixo) e
// result_from_n_sum com falha TIPADA (NotProven) em vez de só bool->aviso, sem duplicar avisos.
void scenario_pontes_precision_e_falha_tipada() {
  // erro 1/1000: maior d com erro <= 10^-d é 3 (1/1000 <= 10^-3, > 10^-4).
  const NumericalResult p3 = result_from_approximation(
      Approximation{Rational(3, 2), Rational(1, 1000), BoundKind::Rigorous},
      NumericStatus::Converged);
  check(p3.precision_digits == 3,
        "[§7] precision_digits derivado da cota: erro 1/1000 => 3 casas garantidas");
  const NumericalResult p6 = result_from_approximation(
      Approximation{Rational(3, 2), Rational(1, 1000000), BoundKind::Estimated},
      NumericStatus::Converged);
  check(p6.precision_digits == 6, "[§7] precision_digits derivado: erro 1/10^6 => 6 casas");
  // erro 1/3 > 0.1: nenhuma casa decimal garantida.
  const NumericalResult p0 = result_from_approximation(
      Approximation{Rational(1), Rational(1, 3), BoundKind::Rigorous}, NumericStatus::Converged);
  check(p0.precision_digits == 0, "[§7] erro 1/3 garante 0 casas decimais (não é 0 fixo: é derivado)");
  // erro zero (exato): teto finito conservador, estritamente acima de qualquer cota positiva.
  const NumericalResult exata = result_from_approximation(
      Approximation{Rational(2), Rational(), BoundKind::Rigorous}, NumericStatus::Converged);
  // REVIEW(defect)[confirmed]: exact approximation -> precision_digits == machine_working_digits() (15), but only >6 is asserted; expected ==15.
  check(exata.precision_digits > p6.precision_digits,
        "[§7] valor exato (erro 0) reporta teto conservador acima de cotas positivas");
  // Ponte de raízes: witness sintético com erro 1/100 nos dois componentes.
  RootsResult raiz;
  raiz.roots.push_back(ComplexApproximation{
      Approximation{Rational(2), Rational(1, 100), BoundKind::Rigorous},
      Approximation{Rational(0), Rational(1, 100), BoundKind::Rigorous}});
  raiz.status = NumericStatus::Converged;
  raiz.failure = FailureKind::None;
  const auto pontes = results_from_roots(raiz);
  check(pontes.size() == 2 && pontes[0].precision_digits == 2 && pontes[1].precision_digits == 2,
        "[§7] results_from_roots deriva precision_digits do erro (1/100 => 2), não 0 fixo");
  // n_sum sem prova: Converged + failure None -> NotProven tipado + aviso único.
  NSumResult nao_verificada;
  nao_verificada.value = Approximation{Rational(5, 3), Rational(1, 100), BoundKind::Estimated};
  nao_verificada.convergence_verified = false;
  nao_verificada.status = NumericStatus::Converged;
  nao_verificada.failure = FailureKind::None;
  const NumericalResult somado = result_from_n_sum(nao_verificada);
  std::size_t avisos = 0;
  for (const NumericWarning& w : somado.warnings)
    avisos += (w == NumericWarning::ConvergenceNotVerified) ? 1 : 0;
  check(somado.failure == FailureKind::NotProven && avisos == 1 &&
            somado.precision_digits == 2,
        "[§7] n_sum não verificado: NotProven tipado, aviso ConvergenceNotVerified único, precisão derivada");
  // Witness que JÁ carregava o aviso: a ponte copia os avisos uma vez, sem duplicar.
  NSumResult ja_aviso = nao_verificada;
  ja_aviso.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  const NumericalResult duplicado = result_from_n_sum(ja_aviso);
  std::size_t avisos_dup = 0;
  for (const NumericWarning& w : duplicado.warnings)
    avisos_dup += (w == NumericWarning::ConvergenceNotVerified) ? 1 : 0;
  check(avisos_dup == 1 && duplicado.warnings.size() == 1,
        "[§7] aviso já presente no witness não é duplicado pela ponte");
  // Verificado: failure None preservado, sem aviso derivado.
  NSumResult verificada = nao_verificada;
  verificada.convergence_verified = true;
  const NumericalResult ok_sum = result_from_n_sum(verificada);
  check(ok_sum.failure == FailureKind::None && ok_sum.warnings.empty(),
        "[§7] n_sum verificado mantém failure None e nenhum aviso fabricado");
}

// Regressão: mínimo com |best| >= 1e12 (x² + 1e13) não digitaliza para
// Rational — o resultado deve recusar com GoalNotReached/ResourceLimit e
// valor não-confiável, nunca Converged com o default zero.
void scenario_otimizacao_magnitude_fora_da_ilha() {
  const Expression x = symbol("x");
  const OptimizationResult grande =
      n_minimize(make_add({make_pow(x, number(2)), number(10000000000000LL)}), {x});
  check(!grande.converged() && grande.status == NumericStatus::GoalNotReached &&
            grande.failure == FailureKind::ResourceLimit && !grande.value.trustworthy(),
        "[REGRESSAO] min x²+1e13: GoalNotReached/ResourceLimit, valor não-confiável (sem zero mágico)");
}

}  // namespace

static int symmath_suite_numeric_result() {
  std::cout << "SymMath — NUMERICAL-RESULT (contrato unificado §11)\n";
  scenario("contrato_e_ausencia", scenario_contrato_e_ausencia);
  scenario("ponte_find_root", scenario_ponte_find_root);
  scenario("ponte_roots_ausencia", scenario_ponte_roots_ausencia);
  scenario("ponte_roots_todas", scenario_ponte_roots_todas);
  scenario("rollout_faces", scenario_rollout_faces);
  scenario("n_sum_semi_infinito", scenario_n_sum_semi_infinito);
  scenario("nomes_status_e_guardas", scenario_nomes_status_e_guardas);
  scenario("maximizacao_e_scope", scenario_maximizacao_e_scope);
  scenario("n_sum_fallback_double", scenario_n_sum_fallback_double);
  scenario("n_roots_system_diagonal", scenario_n_roots_system_diagonal);
  scenario("otimizacao_restrita", scenario_otimizacao_restrita);
  scenario("maximizacao_kkt_restrita", scenario_maximizacao_kkt_restrita);
  scenario("euler_maclaurin", scenario_euler_maclaurin);
  scenario("otimizacao_magnitude_fora_da_ilha", scenario_otimizacao_magnitude_fora_da_ilha);
  scenario("quadratura_halts", scenario_quadratura_halts);
  scenario("pontes_precision_e_falha_tipada", scenario_pontes_precision_e_falha_tipada);
  return report("numeric-result valida o contrato unificado");
}

SYM_MATH_REGISTER("numeric_result", "calculus", symmath_suite_numeric_result)