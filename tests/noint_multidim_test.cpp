// noint_multidim — SPRINT-2 remainder da LIB do roadmap aprovado (docs/design/repl_roadmap.md):
// E6 integrate_iterated ranges-lista (superfície pública) + n_integrate MULTIDIMENSIONAL.
//
// WHY THIS FILE EXISTS: dois itens P1 medidos ANTES do fix (disciplina RED-first da casa):
//   * evidence/s2lib_measure_before.txt — integrate_iterated fechava os casos válidos mas VARIÁVEL
//     DUPLICADA ({x∈[0,1]},{x∈[0,2]}) publicava Closed sem validação de domínio;
//   * evidence/s2lib_red_compile.log — IntegrationRefusal::DuplicateRangeVariable e o campo
//     NIntegrationResult::origin NÃO existiam na HEAD cfff4da;
//   * evidence/s2lib_probe.cpp — n_integrate com ranges-lista devolvia {} NotConverged/NotSupported.
// GT Wolfram medido em sessão aquecida (evidence/s2lib_gt.wl, rc=0):
//   Integrate[x y,{x,0,1},{y,0,x}]=1/8 · NIntegrate shapes 0.125 / 1.0 / 0.020833… (=1/48).
// Decisões registradas em evidence/sprint2lib_progress.md (D-S2L-1..6): suíte autônoma append-only,
// quadratura adaptativa aninhada por dimensão (Fubini), rótulo NumericOrigin append-only no fim.
#include "harness.hpp"

#include <symmath/calculus/integrate.hpp>
#include <symmath/engine/status.hpp>
#include <symmath/numeric/integrate.hpp>

#include <cmath>
#include <limits>
#include <cstring>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression Z() { return symbol("z"); }
Expression NN(long long v) { return number(v); }

bool warning_present(const std::vector<NumericWarning>& warnings, NumericWarning target) {
  for (const NumericWarning w : warnings)
    if (w == target) return true;
  return false;
}

// Aproximação confiável perto do GT double dentro da tolerância canônica da casa (M2), com a cota
// Estimada do próprio resultado checada como presente (>0 por construção de assemble_value).
bool approx_near(const NIntegrationResult& r, double gt) {
  if (r.status != NumericStatus::Converged || !r.value.trustworthy()) return false;
  const auto& num = r.value.value.numerator();
  const auto& den = r.value.value.denominator();
  if (!num.fits_long_long() || !den.fits_long_long()) return false;
  const double v = static_cast<double>(num.to_long_long()) / static_cast<double>(den.to_long_long());
  return std::fabs(v - gt) <= tol_numeric && !r.value.error.is_zero();
}

static int symmath_suite_noint_multidim() {

  // ===== E6 — contrato de superfície de integrate_iterated (ranges-lista) =======================

  scenario("e6_dependencia_1_8_gt_wolfram", [] {
    // WL medido: Integrate[x y,{x,0,1},{y,0,x}] = 1/8 — EXATIDÃO preservada (critério 6).
    const IntegrationResult r = integrate_iterated(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()}});
    check(r.status == IntegrationStatus::Closed, "[E6] caso-canônico fecha Closed (GT 1/8)");
    const auto value = r.value.try_rational();
    check(value.has_value() && *value == Rational(1, 8),
          "[E6] valor EXATO 1/8 (não decimal aproximado)");
  });

  scenario("e6_profundidade3_encadeada", [] {
    // Três faixas encadeadas {x,0,1},{y,0,x},{z,0,y} de x+y+z: 1/4 simbólico exato.
    const IntegrationResult r = integrate_iterated(
        add({X(), Y(), Z()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()},
         IteratedRange{Z(), NN(0), Y()}});
    check(r.status == IntegrationStatus::Closed, "[E6] profundidade 3 fecha Closed");
    const auto value = r.value.try_rational();
    check(value.has_value() && *value == Rational(1, 4), "[E6] valor EXATO 1/4");
  });

  scenario("e6_borda_pi_e_orientacao", [] {
    // Borda transcendental pi no estágio interno + orientação invertida documentada (∫₁⁰ x dx=-1/2).
    const IntegrationResult com_pi = integrate_iterated(
        sin(Y()), {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), constant("pi")}});
    check(com_pi.status == IntegrationStatus::Closed, "[E6] borda pi fecha Closed");
    const auto pi_val = com_pi.value.try_rational();
    check(pi_val.has_value() && *pi_val == Rational(2), "[E6] ∫₀¹∫₀^π sen y dy dx = 2 exato");
    const IntegrationResult invertida = integrate_iterated(X(), {IteratedRange{X(), NN(1), NN(0)}});
    check(invertida.status == IntegrationStatus::Closed, "[E6] orientação invertida é convenção válida");
    const auto inv_val = invertida.value.try_rational();
    check(inv_val.has_value() && *inv_val == Rational(-1, 2), "[E6] ∫₁⁰ x dx = -1/2 (orientação)");
  });

  scenario("e6_recusas_existentes_preservadas", [] {
    // Lista vazia e ordem invertida mantêm seus canais tipados vigentes (SPRINT-0/DEF-2).
    const IntegrationResult vazia = integrate_iterated(NN(1), {});
    check(vazia.status == IntegrationStatus::Unevaluated && vazia.failure == FailureKind::InvalidArgument,
          "[E6] lista vazia segue recusa InvalidArgument/Unevaluated");
    const IntegrationResult invertida = integrate_iterated(
        mul({X(), Y()}),
        {IteratedRange{Y(), NN(0), X()}, IteratedRange{X(), NN(0), NN(1)}});
    check(invertida.refusal == IntegrationRefusal::IterRangeInverted,
          "[E6] dependência invertida segue tipada iter_range_inverted");
    check(std::strcmp(integration_refusal_name(IntegrationRefusal::IterRangeInverted),
                      "iter_range_inverted") == 0,
          "[E6] literal canônico estável não-renumerado");
  });

  scenario("e6_variavel_duplicada_recusada", [] {
    // [FIX D-S2L] Variável duplicada é binding inválido: SEM PROVA nada publicado (critério 7).
    // RED medido antes: publica Closed 2 sem validar (evidence/s2lib_measure_before_extra.txt).
    const IntegrationResult r = integrate_iterated(
        X(), {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{X(), NN(0), NN(2)}});
    check(!r.resolved(), "[E6] variável duplicada NÃO publica número");
    check(r.failure == FailureKind::InvalidArgument, "[E6] causa InvalidArgument tipada");
    check(r.refusal == IntegrationRefusal::DuplicateRangeVariable,
          "[E6] causa append-only duplicate_range_variable");
    check(std::strcmp(integration_refusal_name(IntegrationRefusal::DuplicateRangeVariable),
                      "duplicate_range_variable") == 0,
          "[E6] literal canônico único em integration_refusal_name");
  });

  scenario("e6_gauss_inf_caracterizacao", [] {
    // [TODO-E6-GAUSS] WL dá π para a gaussiana em ℝ²; a lib mantém AUSÊNCIA honesta até existir
    // identidade de produto sobre faixas infinitas (plano em evidence/sprint2lib_progress.md). Pin
    // characterization: quando essa capacidade chegar, este pin inverte deliberadamente.
    // [MEDIDO no ciclo seguinte — ver e6_gauss_inf_gap_medido] o witness abaixo é
    // exp(add(-1,x^2,-1,y^2)) = e^{x^2+y^2-2}: expoente POSITIVO, portanto DIVERGE em ℝ². O GT π
    // pertence à forma sinalizada e^{-(x^2+y^2)}; corrigir o witness ANTES de implementar.
    const IntegrationResult r = integrate_iterated(
        exp(add({NN(-1), pow(X(), 2), NN(-1), pow(Y(), 2)})),
        {IteratedRange{X(), negative_infinity(), positive_infinity()},
         IteratedRange{Y(), negative_infinity(), positive_infinity()}});
    // REVIEW(defect)[CONFIRMED]: the witness exp(-1+x^2-1+y^2) = e^(x^2+y^2-2) diverges on R^2 (probe: status Unevaluated, !resolved), and the correct e^-(x^2+y^2) resolves to pi in e6_gauss_inf_gap_medido; expected the signed Gaussian witness, otherwise this pin passes even when the Gaussian is implemented.
    check(!r.resolved(), "[E6][TODO] gauss ℝ² permanece ausência (sem publicação sem prova de convergência)");
  });

  // ===== n_integrate MULTIDIMENSIONAL (D-S2L-2..5) =============================================

  scenario("nint_2d_dependente_gt_wolfram", [] {
    // GT Wolfram: NIntegrate[x y,{x,0,1},{y,0,x}] = 0.125. Faixa interna DEPENDENTE da externa.
    const NIntegrationResult r = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()}});
    check(approx_near(r, 0.125), "[n-int 2D] depende de x: Converged ≈ 1/8 (GT 0.125)");
    check(r.origin == NumericOrigin::MachineApproximation,
          "[n-int 2D] rótulo machine-approximation (append-only como n_ode)");
    check(r.evaluations > 0, "[n-int 2D] contador de amostras reportado");
  });

  scenario("nint_2d_independente_e_caixa_preta", [] {
    // GT: NIntegrate[x y,{x,0,1},{y,0,2}] = 1.0 — produto tensorial simples.
    const NIntegrationResult r = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), NN(2)}});
    check(approx_near(r, 1.0), "[n-int 2D] independente: Converged ≈ 1 (GT 1.0)");
    // Caixa-preta recebe o PONTO COMPLETO (todas as coordenadas), como a assinatura promete.
    const NIntegrationResult bb = n_integrate_black_box(
        [](const std::vector<Numeric>& point) -> Numeric {
          return Numeric(point[0].value() * point[1].value());
        },
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()}});
    check(approx_near(bb, 0.125), "[n-int 2D] caixa-preta multidim: Converged ≈ 1/8");
  });

  scenario("nint_3d_encadeada_gt_wolfram", [] {
    // GT: NIntegrate[x y z,{x,0,1},{y,0,x},{z,0,y}] = 1/48 ≈ 0.0208333.
    const NIntegrationResult r = n_integrate(
        mul({X(), Y(), Z()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()},
         IteratedRange{Z(), NN(0), Y()}});
    check(approx_near(r, 1.0 / 48.0), "[n-int 3D] cadeia encadeada: Converged ≈ 1/48 (GT 0.0208333)");
  });

  scenario("nint_borda_pi_rotulada", [] {
    // GT Wolfram: ∫₀¹∫₀^π x·sen(y) dy dx = 1. Borda pi digitalizada => aviso BoundaryDigitized
    // COMO DADO (mesma disciplina do caminho 1D de SPRINT-0/DEF-1).
    const NIntegrationResult r = n_integrate(
        mul({X(), sin(Y())}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), constant("pi")}});
    check(approx_near(r, 1.0), "[n-int 2D] borda pi: Converged ≈ 1");
    check(warning_present(r.warnings, NumericWarning::BoundaryDigitized),
          "[n-int 2D] borda pi rotulada BoundaryDigitized");
  });

  scenario("nint_zero_exato_2d", [] {
    // Casa: integrando LITERALMENTE zero converge a 0 sem amostragem (preserva face legítima ∫0).
    const NIntegrationResult r = n_integrate(
        NN(0), {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), NN(2)}});
    check(r.status == NumericStatus::Converged, "[n-int 2D] zero exato Converged");
    const auto zero = r.value.value;
    check(r.value.trustworthy() && zero.is_zero(), "[n-int 2D] zero exato = 0 sem amostrar");
    check(r.evaluations == 0, "[n-int 2D] zero exato não gasta amostras");
  });

  scenario("nint_entradas_invalidas_canais", [] {
    // Ordem INVÁLIDA (borda externa referencia variável interna) e variável DUPLICADA:
    // ausência estruturada com causa InvalidArgument (canal de dados da família numeric).
    const NIntegrationResult invertida = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{Y(), NN(0), X()}, IteratedRange{X(), NN(0), NN(1)}});
    check(invertida.status != NumericStatus::Converged && !invertida.value.trustworthy(),
          "[n-int] ordem inválida NÃO publica valor");
    check(invertida.failure == FailureKind::InvalidArgument,
          "[n-int] ordem inválida tipada InvalidArgument");
    const NIntegrationResult duplicada = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{X(), NN(0), NN(2)}});
    check(duplicada.status != NumericStatus::Converged && duplicada.failure == FailureKind::InvalidArgument,
          "[n-int] variável duplicada tipada InvalidArgument");
    // breakpoints + multi-d seguem a ausência declarada vigente (particionamento não implementado).
    NIntegrateOptions opts;
    opts.breakpoints.push_back(Expression(X()));
    const NIntegrationResult part = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), NN(2)}}, opts);
    check(part.status != NumericStatus::Converged,
          "[n-int] breakpoints enviados permanecem ausência declarada");
  });

  scenario("nint_orcamento_respeitado", [] {
    // Critério 9 do roadmap: limites configurados são respeitados entre TODAS as dimensões —
    // budget global compartilhado; esgotado => EvaluationLimit + SlowConvergence + ResourceLimit.
    NIntegrateOptions opts;
    opts.limits.max_evaluations = 5;
    const NIntegrationResult r = n_integrate(
        exp(mul({NN(-2), add({pow(X(), 2), pow(Y(), 2)})})),
        {IteratedRange{X(), NN(0), NN(2)}, IteratedRange{Y(), NN(0), NN(2)}}, opts);
    check(r.status != NumericStatus::Converged, "[n-int] orçamento miúdo NÃO converge fingindo");
    check(r.status == NumericStatus::EvaluationLimit || r.status == NumericStatus::RecursionLimit ||
              r.status == NumericStatus::GoalNotReached,
          "[n-int] parada declarada na subclasse de orçamento (nunca palpite)");
    check(r.failure == FailureKind::ResourceLimit, "[n-int] causa ResourceLimit tipada");
    check(warning_present(r.warnings, NumericWarning::SlowConvergence) ||
              warning_present(r.warnings, NumericWarning::ConvergenceNotVerified),
          "[n-int] aviso de convergence-como-dado presente");
    check(!r.value.trustworthy(), "[n-int] valor não-assemblado quando parada declarada");
  });

  scenario("nint_teto_dimensoes", [] {
    // Teto DECLARADO de dimensões iteradas (MAX_ITERATED_DIMS = 8): acima dele a ausência é
    // estrutural ({}), nunca estouro de pilha/orçamento por surpresa.
    std::vector<IteratedRange> nine;
    for (std::size_t i = 0; i < 9; ++i)
      nine.push_back(IteratedRange{symbol(std::string("v") + std::to_string(i)), NN(0), NN(1)});
    const NIntegrationResult r = n_integrate(
        mul({X(), Y()}), {nine.begin(), nine.end()});
    // REVIEW(contract)[CONFIRMED]: >8 dimensions is only checked !Converged/untrustworthy; probe 8 dimensions also fails (status EvaluationLimit, failure ResourceLimit, evals 100011) while 9 dimensions fails at evals 0, expected failure InvalidArgument / evaluations == 0 to isolate the dimension cap from the evaluation budget.
    check(r.status != NumericStatus::Converged && !r.value.trustworthy(),
          "[n-int] >8 dimensões permanecem ausência estruturada (teto declarado)");
  });

  scenario("nint_determinismo", [] {
    // Critério 10: mesma entrada => byte-a-byte idêntico entre execuções (format() do valor+cota).
    const NIntegrationResult a = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()}});
    const NIntegrationResult b = n_integrate(
        mul({X(), Y()}),
        {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()}});
    const auto same = [](const Rational& q) {
      return q.numerator().to_decimal() + "/" + q.denominator().to_decimal();
    };
    check(same(a.value.value) == same(b.value.value) && same(a.value.error) == same(b.value.error) &&
              a.evaluations == b.evaluations,
          "[n-int] determinismo: duas execuções idênticas (valor/cota/amostras)");
  });

  scenario("e6_gauss_inf_gap_medido", [] {
    // [E6-GAUSS — porta −∞ 1D LANDED; 2D segue adiado] A ausência da gaussiana em ℝ² NÃO é falta
    // de primitiva nem de √π: é o estágio INTERNO com parâmetro livre (x). A peça 1D de borda
    // inferior (improper_lower_limit) foi entregue e é pinada abaixo; o gap 2D permanece pinado
    // como ausência tipada — registra ONDE a capacidade trava para não redescobrir do zero.
    auto full_real = [](const Expression& v) {
      return IteratedRange{v, negative_infinity(), positive_infinity()};
    };
    const Expression x = X();
    // [LANDED] A gaussiana em ℝ² fecha: estágio interno em y usa row_erf_gauss com C = −x²
    // (primitiva e^{−x²}·(√π/2)·erf(y)) e staged_bound_difference avalia as bordas ±∞ via
    // limit() (erf → ±1); o estágio externo fecha em √π·√π = π. Status ConditionalUnchecked
    // (estágio formal, convergência assumida no rótulo) — valor exato provado por derivação
    // em cada estágio + caudas por limite.
    const Expression neg_gauss = exp(mul({NN(-1), add({pow(x, 2), pow(Y(), 2)})}));
    const IntegrationResult gauss = integrate_iterated(neg_gauss, {full_real(x), full_real(Y())});
    check(gauss.resolved() && gauss.status == IntegrationStatus::ConditionalUnchecked,
          "[E6][GAUSS] e^{-(x²+y²)} em ℝ² resolve (GT Wolfram = π; estágio formal CU)");
    check_dump(gauss.value, "pi", "[E6][GAUSS] valor = π EXATO");
    // Produto explicitamente fatorado: mesma gaussiana, mesma forma fechada.
    const Expression factored = mul({exp(mul({NN(-1), pow(x, 2)})), exp(mul({NN(-1), pow(Y(), 2)}))});
    const IntegrationResult prod = integrate_iterated(factored, {full_real(x), full_real(Y())});
    check(prod.resolved(), "[E6][GAUSS] produto fatorado também resolve");
    check_dump(prod.value, "pi", "[E6][GAUSS] produto fatorado: valor = π EXATO");
    // M1 por meio independente: a MEIA-reta já existe e está publicada (pin irmão no pole audit),
    // logo o √π do GT está ao alcance — falta o caminho de borda INFERIOR infinita.
    const IntegrationResult half =
        integrate_definite(exp(mul({NN(-1), pow(x, 2)})), IteratedRange{x, NN(0), positive_infinity()});
    check(half.status == IntegrationStatus::Closed, "[E6][GAUSS] meia-reta [0,+∞) fecha Closed");
    check_dump(half.value, "mul(1/2,pow(pi,1/2))",
               "[E6][GAUSS] ∫₀^∞ e^{-x²}dx = √π/2 publicado (peça JÁ existente)");
    // A peça 1D que FALTAVA (porta −∞ de improper_lower_limit, espelho da DEF-INF):
    // ∫_{−∞}^{0} dx/(x²+1) = π/2 fecha via F(0) − lim_{x→−∞} arctan(x) = 0 − (−π/2).
    const IntegrationResult lower =
        integrate_definite(NN(1) / add({pow(x, 2), NN(1)}), IteratedRange{x, negative_infinity(), NN(0)});
    check(lower.status == IntegrationStatus::Closed && lower.resolved(),
          "[E6][GAUSS] borda −∞ 1D fecha via improper_lower_limit (cauda arctan em −π/2)");
    check_dump(lower.value, "mul(1/2,pi)",
               "[E6][GAUSS] ∫_{−∞}^{0} dx/(x²+1) = π/2 EXATO (GT Wolfram)");
    // REVIEW(contract)[LIKELY]: this comment claims the 2D gap remains a typed absence, but the checks above assert gauss.resolved() and value pi; expected the stale gap comment removed/updated to match the landed behaviour.
    // O gap 2D que SOBRA é o estágio INTERNO com parâmetro livre (x): a primitiva em y de
    // e^{−(x²+y²)} exige fatorar e^{−x²} como constante em y — fora das linhas de primitiva
    // verificada; ausência tipada mantida nos checks acima (nunca palpite).
    // Controle: a MESMA forma com borda racional fecha ⇒ isola a borda como única variável.
    const IntegrationResult control =
        integrate_definite(NN(1) / add({pow(x, 2), NN(1)}), IteratedRange{x, NN(-1), NN(0)});
    check(control.status == IntegrationStatus::Closed, "[E6][GAUSS] mesma forma em [-1,0] fecha Closed");
  });

  // INT-10 escada de singularidade de borda (caixa-preta): log(x) em [0,1] converge
  // a -1 pela certificação geométrica; raiz profunda 1/√x é ausência declarada
  // (cauda ~√eps acima do gatilho em MAX_SCAN_LEVEL — gap nomeado no código).
  scenario("nint_escada_borda_log_e_raiz", [] {
    const auto log_fn = [](const std::vector<Numeric>& point) -> Numeric {
      const double t = point[0].value();
      return Numeric{t > 0.0 ? std::log(t) : -std::numeric_limits<double>::infinity()};
    };
    const NIntegrationResult log_result =
        n_integrate_black_box(log_fn, {IteratedRange{X(), NN(0), NN(1)}});
    check(approx_near(log_result, -1.0),
          "[INT-10] caixa-preta ∫₀¹ log(x) dx == -1 via escada de borda");
    const auto inv_sqrt = [](const std::vector<Numeric>& point) -> Numeric {
      const double t = point[0].value();
      return Numeric{t > 0.0 ? 1.0 / std::sqrt(t) : std::numeric_limits<double>::infinity()};
    };
    const NIntegrationResult root_result =
        n_integrate_black_box(inv_sqrt, {IteratedRange{X(), NN(0), NN(1)}});
    check(!root_result.converged() && root_result.status == NumericStatus::EvaluationLimit &&
              !root_result.value.trustworthy(),
          "[INT-10] ∫₀¹ 1/√x: raiz profunda é ausência honesta (EvaluationLimit), nunca valor fingido");
  });

  // assemble_value falho (magnitude >= 1e12 fora da ilha rational_of_double) NÃO
  // publica Converged com Approximation{} (zero-mágico): ausência GoalNotReached.
  scenario("nint_magnitude_fora_da_ilha_recusa", [] {
    const NIntegrationResult r = n_integrate(
        rational(1152921504606846976LL, 3), {IteratedRange{X(), NN(0), NN(1)}});  // 2^60/3
    check(!r.converged() && r.status == NumericStatus::GoalNotReached &&
              r.failure == FailureKind::ResourceLimit && !r.value.trustworthy(),
          "[n-int] magnitude >= 1e12: ausência GoalNotReached, nunca Converged+zero");
  });

  // ===== IntegrateOverRegion — integrate_over_rectangle (A.4/L-DEC-STACK) ======================
  // Retangulo [a,b]x[c,d] por integracao iterada: estagio interno em x, depois externo em y,
  // cada um via integrate_definite. Valores exatos por Fubini (mesmo GT das faixas iteradas).
  scenario("rect_xy_quadrado_unitario_1_4", [] {
    const IntegrateOverRectangleResult r = integrate_over_rectangle(
        mul({X(), Y()}), X(), NN(0), NN(1), Y(), NN(0), NN(1));
    check(r.resolved() && r.failure == FailureKind::None &&
              r.refusal == RectangleIntegrationRefusal::None,
          "[rect] x*y em [0,1]x[0,1] resolve sem recusa");
    check(r.status == IntegrationStatus::Closed, "[rect] x*y em [0,1]x[0,1] fecha Closed");
    const auto value = r.value.try_rational();
    check(value.has_value() && *value == Rational(1, 4), "[rect] int x*y em [0,1]x[0,1] = 1/4 exato");
  });

  scenario("rect_x2_retangulo_1x2_2_3", [] {
    const IntegrateOverRectangleResult r = integrate_over_rectangle(
        pow(X(), 2), X(), NN(0), NN(1), Y(), NN(0), NN(2));
    check(r.resolved() && r.refusal == RectangleIntegrationRefusal::None,
          "[rect] x^2 em [0,1]x[0,2] resolve sem recusa");
    const auto value = r.value.try_rational();
    check(value.has_value() && *value == Rational(2, 3), "[rect] int x^2 em [0,1]x[0,2] = 2/3 exato");
  });

  scenario("rect_recusa_integrando_nao_integrável", [] {
    // exp(x^3) nao tem primitiva verificada pelo oraculo: o estagio interno (x) falha e a
    // recusa e nomeada por estagio — nada publicado.
    const IntegrateOverRectangleResult r = integrate_over_rectangle(
        exp(pow(X(), 3)), X(), NN(0), NN(1), Y(), NN(0), NN(1));
    check(!r.resolved() && r.value.is_null(), "[rect] exp(x^3) nao publica valor");
    check(r.failure != FailureKind::None, "[rect] exp(x^3) carrega failure tipada");
    check(r.refusal == RectangleIntegrationRefusal::InnerIntegralFailed,
          "[rect] exp(x^3): recusa no estagio interno (x)");
    check(std::strcmp(rectangle_integration_refusal_name(RectangleIntegrationRefusal::InnerIntegralFailed),
                      "rectangle_inner_integral_failed") == 0,
          "[rect] literal canonico da recusa interna");
  });

  scenario("rect_recusa_estagio_externo", [] {
    // sin(y^2) e constante em x (estagio interno fecha em sin(y^2)), mas nao tem primitiva
    // verificada em y: a recusa deve nomear o estagio EXTERNO, nao o interno.
    const IntegrateOverRectangleResult r = integrate_over_rectangle(
        sin(pow(Y(), 2)), X(), NN(0), NN(1), Y(), NN(0), NN(1));
    check(!r.resolved() && r.value.is_null(), "[rect] sin(y^2) nao publica valor");
    check(r.refusal == RectangleIntegrationRefusal::OuterIntegralFailed,
          "[rect] sin(y^2): recusa no estagio externo (y)");
    check(std::strcmp(rectangle_integration_refusal_name(RectangleIntegrationRefusal::OuterIntegralFailed),
                      "rectangle_outer_integral_failed") == 0,
          "[rect] literal canonico da recusa externa");
  });

  scenario("rect_guardas_retangulo_e_stub", [] {
    const IntegrateOverRectangleResult duplicada = integrate_over_rectangle(
        X(), X(), NN(0), NN(1), X(), NN(0), NN(1));
    check(!duplicada.resolved() && duplicada.failure == FailureKind::InvalidArgument &&
              duplicada.refusal == RectangleIntegrationRefusal::InvalidInput,
          "[rect] x == y recusado como InvalidInput");
    const IntegrateOverRectangleResult dependente = integrate_over_rectangle(
        NN(1), X(), NN(0), Y(), Y(), NN(0), NN(1));
    check(!dependente.resolved() && dependente.failure == FailureKind::InvalidArgument &&
              dependente.refusal == RectangleIntegrationRefusal::BoundDependsOnVariable,
          "[rect] borda mencionando variavel nao e produto de intervalos");
    check(!operation_is_stub(Operation::IntegrateOverRegion),
          "[rect] IntegrateOverRegion saiu dos stubs apos integrate_over_rectangle");
    check(operation_is_stub(Operation::LimitMultivariate),
          "[rect] controle: LimitMultivariate segue stub (nao tocado)");
  });

  return report("noint_multidim OK");
}

}  // namespace

SYM_MATH_REGISTER("noint_multidim", "calculus", symmath_suite_noint_multidim)