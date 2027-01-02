// calculus_pole_audit — family "calculus". First landed piece of the calculus family rewrite; the rest
// of that family stays queued behind docs/tests/calculus.md (CMakeLists.txt keeps its recipe).
//
// WHY THIS FILE EXISTS (regression pin, measured by AddressSanitizer under WSL/g++):
// `integrate_definite` walks a product face in `audit_polynomial_base_roots`
// (src/calculus/integrate.cpp) to decide whether the base of a NEGATIVE power has a root inside or on
// the closed interval, and publishes proven_pole / inconclusive from that verdict. The walk used to bind
// `const Expression& factor = node.args()[i]`, and `Expression::args()` returns std::vector<Expression>
// BY VALUE (include/symmath/core/expression.hpp), so the reference pointed into an already-destroyed
// temporary: a heap-use-after-free read inside Expression::type(). Symptom was not only a crash — the
// pole verdict, i.e. the soundness gate of CAL-001 (`∫₋₁¹ x⁻² dx` must be Divergent, never a published
// number), was computed from freed memory. Reproduced through demo_integral_quadrature and
// symmath_api_tour before the fix; both are clean now.
//
// House rules applied: expectations below are derived BY HAND (M1) — exact rationals for the closed
// cases, plain analysis for the divergent ones. Where the engine honestly refuses or declares absence,
// that is pinned AS absence (M3) and labelled a completeness gap, never softened into an aspirational
// value. Tolerances come only from harness.hpp (M2). One intent per assert.
#include "harness.hpp"
#include "symmath/engine/status.hpp"

#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/limit.hpp>
#include "calculus/calc_detail.hpp"      /* fold_exact: regressão dos gaps de fold (radicais) */
#include "calculus/integ_radical.hpp"   /* pin independente da linha sqrt-círculo (padrão c45) */
#include <cstring>

using namespace symmath;
using namespace symmath::testing;

namespace {

IntegrationResult definite(const Expression& f, const Expression& lo, const Expression& hi) {
  return integrate_definite(f, IteratedRange{X(), lo, hi});
}

bool status_is(const IntegrationResult& r, IntegrationStatus s) { return r.status == s; }

// Value of a Closed result compared as an EXACT RATIONAL: structural equality, no epsilon (house
// rule — rational/exact comparisons never go through a tolerance).
bool value_equals_rational(const IntegrationResult& r, long long num, long long den) {
  const Rational expected(num, den);
  const auto got = r.value.try_rational();
  return got.has_value() && *got == expected;
}

// --- Genuinely divergent: interior pole, the CAL-001 wall -----------------------------------------
// Hand derivation: x^-2 has a double pole at x = 0, which lies INSIDE [-1, 1]; the integral diverges.
// Publishing any number here is a soundness violation, which is exactly what the freed-memory read put
// at risk (the verdict came from garbage).
void test_polo_interno_diverge() {
  const IntegrationResult r = definite(pow(X(), -2), N(-1), N(1));
  check(status_is(r, IntegrationStatus::Divergent),
        "CAL-001: ∫₋₁¹ x⁻² dx é Divergent — polo duplo interno em x=0 (parede de sonoridade)");
  check(!r.resolved(),
        "CAL-001: nenhum valor publicado junto do status divergente — ausência afirmada, não número");
}

// --- Edge pole: still divergent -------------------------------------------------------------------
// Hand derivation: x^-2 has a pole at x = 0, which sits ON the lower limit of [0, 1]; the contract
// treats the closed interval inclusively, so this diverges as well (same reasoning as CAL-001, edge
// placement instead of interior).
void test_polo_na_borda_diverge() {
  const IntegrationResult r = definite(pow(X(), -2), N(0), N(1));
  check(status_is(r, IntegrationStatus::Divergent),
        "polo na borda: ∫₀¹ x⁻² dx é Divergent — intervalo fechado inclui x=0");
}

// --- Clean case on the SAME code path: no pole, closed form --------------------------------------
// Hand derivation: ∫₁² x⁻² dx = [-1/x]₁² = (-1/2) − (−1) = 1/2. This exercises the negative-power face
// where the dangling reference used to live, with a verdict that must come out CORRECT.
void test_sem_polo_fecha_exato() {
  const IntegrationResult r = definite(pow(X(), -2), N(1), N(2));
  check(status_is(r, IntegrationStatus::Closed),
        "∫₁² x⁻² dx é Closed — sem raiz da base em [1,2], convergência verificada");
  check(value_equals_rational(r, 1, 2),
        "∫₁² x⁻² dx = 1/2 EXATO (racional estrutural, sem epsilon) — medido no caminho do UAF corrigido");
}

// --- Product face: numerator built from the remaining factors ------------------------------------
// Hand derivation: (x+1)/x² = x⁻¹ + x⁻² near zero; the x⁻¹ term makes ∫₀¹ diverge (logarithmic blow-up).
// This is precisely the Mul face that builds `rest` = the other factors, i.e. the loop body that read
// freed memory. Expected: Divergent, and never a number.
void test_rostoproduto_com_polo_interno() {
  const IntegrationResult r = definite((add({X(), N(1)})) / pow(X(), 2), N(0), N(1));
  check(status_is(r, IntegrationStatus::Divergent),
        "rosto produto: ∫₀¹ (x+1)/x² dx é Divergent — termo x⁻¹ explode logaritmicamente em 0");
  check(!r.resolved(),
        "rosto produto: ausência afirmada — nenhum valor publicado sobre polo interno");
}

// --- Removable singularity: base divides the numerator, so there is NO real pole -----------------
// Hand derivation: x²·x⁻² = 1 identically; the apparent pole cancels, so ∫₀¹ of it is ∫₀¹ 1 dx = 1.
// Pinned because the audit must recognise cancellation and NOT declare divergence: a false Divergent
// would be a completeness defect on the same walk.
void test_singularidade_removivel_nao_e_polo() {
  const IntegrationResult r = definite(mul({pow(X(), 2), pow(X(), -2)}), N(0), N(1));
  const bool honest = status_is(r, IntegrationStatus::Closed) && value_equals_rational(r, 1, 1);
  // REVIEW(contract)[LIKELY]: removable singularity -> honest || !r.resolved() passes any unresolved status (except Divergent, caught next); expected Closed+value 1 or a named refusal status check.
  check(honest || !r.resolved(),
        "singularidade removível: x²·x⁻² ≡ 1 ⇒ ∫₀¹ = 1, ou AUSÊNCIA honesta — jamais Divergent falso");
  check(!status_is(r, IntegrationStatus::Divergent),
        "cancelamento detectado: o laço não pode declarar polo onde a base divide o numerador");
}

// ================================================================================================
// [SHC-248] ALGEBRAIC-IRRATIONAL INTERIOR POLES — severity-1 soundness wall (card original estava
// em docs/TODO.md, removido nas sanitizacoes; pins reaterrados a partir das auditorias cycle-50/51
// e do checkpoint de codigo d343369). The CAL-001 scan only walked RATIONAL roots (all_rational_roots,
// src/calculus/integ_detail.cpp) plus the trig-pi lattice, so algebraic poles such as ±sqrt(2)
// sailed through the gate while DEF-EVAL folded symmetric log terms over them and published
// Closed 0 for integrals that DIVERGE. The widening (audit_polynomial_base_roots + root_placement_
// verdict, src/calculus/integrate.cpp) decides placement EXACTLY with rational arithmetic: endpoint
// sign change (IVT) or full monic-completion quadratic decision proves INSIDE => Divergent/PV;
// degree >= 3 without proof stays Inconclusive => named NotSupported refusal. Never Closed by omission.
// ================================================================================================

// Twin T01 (hand derivation): x/(x^2-2) has simple poles at ±sqrt(2) ≈ ±1.414..., both strictly
// inside [-2,2]. Denominator signs f(-2) = -2/2 < 0 vs f(2) = 2/2 > 0 flip across the interval, so
// the IVT decides INSIDE. Must be Divergent, never Closed, never a number.
void test_shc248_gemeo_sqrt2_diverge() {
  const IntegrationResult r = definite(X() / (X()*X() - N(2)), N(-2), N(2));
  check(status_is(r, IntegrationStatus::Divergent),
        "SHC-248 T01: ∫₋₂² x/(x²−2) dx é Divergent — polos ±√2 internos, FTC exige continuidade no fechado");
  check(!r.resolved(),
        "SHC-248 T01: nenhum valor publicado — ausência afirmada sobre integral divergente");
}

// Twin T02 (same family, sqrt(5)): poles ±sqrt(5) ≈ ±2.236 strictly inside [-3,3]; denominator
// endpoint signs (-3)/(9-5) = -3/4 < 0 vs 3/4 > 0 decide INSIDE via IVT. Same soundness wall.
void test_shc248_gemeo_sqrt5_diverge() {
  const IntegrationResult r = definite(X() / (X()*X() - N(5)), N(-3), N(3));
  check(status_is(r, IntegrationStatus::Divergent),
        "SHC-248 T02: ∫₋₃³ x/(x²−5) dx é Divergent — gêmeo confirmado com polos ±√5 internos");
  check(!r.resolved(),
        "SHC-248 T02: nenhum valor publicado junto do veredicto divergente");
}

// Degree-4 fail-closed face — FLIPPED by DEC-FUT-01 (see docs/bugfix_shc248.md §GRAU GERAL
// LANDED): (x^2-2)(x^2-5) = x⁴−7x²+10 vanishes at ±√2 and ±√5, and BOTH irrational roots sit
// strictly inside [11/10, 23/10] while its endpoints share sign (f(11/10) = (−79/100)·(−379/100)
// > 0 and f(23/10) = (329/100)·(29/100) > 0). Before DEC-FUT-01 the gate stopped at "degree <= 2
// decided, degree >= 3 inconclusive" and this refused with the named NotSupported channel.
// After the widening, exact dyadic bisection over Rationals finds a SIGN CHANGE inside the
// interval (f turns negative between √2 and √5), and the intermediate value theorem PROVES a real
// root in there — so the honest verdict is now Divergent, the same treatment the rational poles and
// the degree <= 2 irrationals already receive (DEC-FUT-01 step 2: uniform treatment of algebraic
// poles, no degree special case, exactly like WL). Pinned as Divergent AND never-with-a-number:
// if the scan ever regresses, this pin breaks loudly instead of laundering divergence into Closed.
// [MEDICAO RED] as bordas fracionárias PRECISAM nascer pela fábrica rational(num, den): `N(11)/N(10)`
// constrói Mul(11, 10^-1), que try_rational() NÃO dobra — integrate_definite recusava em "limites
// simbólicos" ANTES de qualquer gate de polo. O pin antigo de SHC-248 passava por esse motivo,
// mascarando o veredicto real do grau>=3; a medição honesta exige frontiers RACIONAIS EXATOS.
void test_shc248_grau4_bissecao_polo_interno_diverge() {
  const Expression quartic = add({pow(X(), 4), mul({N(-7), pow(X(), 2)}), N(10)});
  const IntegrationResult r = definite(X() / quartic, rational(11, 10), rational(23, 10));
  check(!status_is(r, IntegrationStatus::Closed),
        "SHC-248 grau>=3: JAMAIS Closed atravessando polos ±√2,±√5 internos — regra de ouro da casa");
  check(status_is(r, IntegrationStatus::Divergent) && !r.resolved(),
        "DEC-FUT-01 grau4: bissecao dicotomica prova troca de sinal em [11/10,23/10] => Divergent "
        "(mesmo tratamento dos graos<=2 e dos polos racionais; valor nulo sempre)");
}

// Even-multiplicity frontier (DEC-FUT-01 registered boundary): the integrand is
// 1/((x^2-2)^2)^2 = 1/(x^2-2)^4 — a pole of ORDER 4 (even) at √2 ≈ 1.414 inside [1, 2].
// The denominator (x^4-4x^2+4)^2 touches zero without changing sign (denominator > 0 at both
// endpoints, 1 and 16, and everywhere else on [1,2]). A sign-change scan cannot see a tangency,
// and the residual quartic keeps no rational root to deflate — so the placement is genuinely
// undecidable within this budget and the gate MUST stay honest: the named NotSupported refusal
// (current behaviour, measured: Unevaluated/NotSupported) or a Divergent proof from some future
// strengthening. What is FORBIDDEN is a published number across a fourth-order pole.
void test_shc248_multiplicidade_par_recusa() {
  const Expression squared = add({pow(X(), 4), mul({N(-4), pow(X(), 2)}), N(4)});  // (x^2-2)^2
  const IntegrationResult r = definite(N(1) / mul({squared, squared}), N(1), N(2));  // 1/(x^2-2)^4
  check(!status_is(r, IntegrationStatus::Closed) &&
            status_is(r, IntegrationStatus::Unevaluated) &&
            r.failure == FailureKind::NotSupported && !r.resolved(),
        "DEC-FUT-01 fronteira: polo de ordem 4 (par) em sqrt2 — Unevaluated/NotSupported, jamais Closed");
  check(!r.resolved(),
        "DEC-FUT-01 fronteira: ausencia estruturada (recusa NotSupported nomeada ou Divergent futuro) "
        "— nunca numero sobre polo de ordem 4");
}

// Deflation face (DEC-FUT-01 route b): (x−1)(x²−2) = x³ − x² − 2x + 2 on [6/5, 8/5] carries the
// RATIONAL root x=1 OUTSIDE the interval and the irrational √2 ≈ 1.414 INSIDE it. Hand derivation:
// f(6/5) = (1/5)·(−14/25) < 0 and f(8/5) = (3/5)·(−14/25) < 0 — endpoints share sign, so neither the
// IVT nor anything else places √2 without work; the rational-root deflation removes the factor (x−1)
// exactly (Ruffini), the residual x²−2 falls back to the monic completion, and membership of √2 in
// [6/5,8/5] is decided by comparing 2 against (6/5)² and (8/5)² — integer arithmetic, no floats.
// Measured RED: NotSupported refusal before DEC-FUT-01; Divergent after. Never a number.
void test_shc248_deflacao_quadratica_residual_diverge() {
  const Expression cubic = add({pow(X(), 3), mul({N(-1), pow(X(), 2)}), mul({N(-2), X()}), N(2)});
  const IntegrationResult r = definite(N(1) / cubic, rational(6, 5), rational(8, 5));
  check(!status_is(r, IntegrationStatus::Closed),
        "DEC-FUT-01 deflacao: JAMAIS Closed atravessando o polo irracional sqrt2 em [6/5,8/5]");
  check(status_is(r, IntegrationStatus::Divergent) && !r.resolved(),
        "DEC-FUT-01 deflacao: raiz racional extraida por Ruffini + completação mônica do cofator "
        "provam o polo interno => Divergent com valor nulo");
}

// Mixed-degree sanity face: x⁴−3x²+2 = (x²−1)(x²−2) carries the rational pole x=1 alongside the
// irrational √2 inside [1/2, 3/2]. Two genuine poles ⇒ the integral DIVERGES; measured post-fix the
// gate proves it (rational scan + placement audit) instead of refusing for lack of a primitive. The
// INVARIANT pinned here is the soundness wall — never a published Closed value across a real pole —
// and the concrete verdict below documents today's deterministic outcome.
void test_shc248_misto_jamais_closed() {
  const Expression mixed = add({pow(X(), 4), mul({N(-3), pow(X(), 2)}), N(2)});
  const IntegrationResult r = definite(X() / mixed, rational(1, 2), rational(3, 2));
  check(!status_is(r, IntegrationStatus::Closed),
        "SHC-248 misto: polos racionais+irracionais em [1/2,3/2] — nenhuma publicação Closed permitida");
  check(!r.resolved(),
        "SHC-248 misto: saída é ausência estruturada (valor nulo), jamais número sobre polo genuíno");
  check(status_is(r, IntegrationStatus::Divergent),
        "DEC-FUT-01 misto: polos x=±1 e ±sqrt2 provados => Divergent medido (antes: recusa generica "
        "NotSupported mascarada pela falta de primitiva)");
}

// Completeness control (never over-refuse): x²+2 has NO real root, so ∫₀² x/(x²+2) dx converges
// and must stay Closed — the widening may not turn clean intervals into refusals.
void test_shc248_controle_completitude() {
  const IntegrationResult r = definite(X() / (X()*X() + N(2)), N(0), N(2));
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "SHC-248 completude: ∫₀² x/(x²+2) dx fecha Closed — sem raiz real na base, sem recusa indevida");
}

// ================================================================================================
// [DEC-FUT-01 etapa 3] CANAL PV OPT-IN (options.opts.principal_value = true) — abertura do valor
// principal de Cauchy para politicos internos PROVADOS. Precedente WL medido (docs/consulta_wolfram_decisoes.md
// apendice DEC-FUT-01): sem flag Integrate::idiv; com PrincipalValue->True forma EXATA.
//手 não é premissa da casa — medição live (evidence/verify_pv_measure.out) DESMENTIU isso — 1/(x−1)+2/(x+1) em [-2,2] CONVERGE para Log[3]
// (residuos 1 e 2, desiguais). O que quebra a PV é ORDEM >= 2 ou polo na BORDA (cancelamento
// local simetrico só mata o termo log). Os pins abaixo fixam o comportamento MEDIDO, nao o desejado.
// ================================================================================================

IntegrationResult definite_pv(const Expression& f, const Expression& lo, const Expression& hi) {
  IntegrateOptions opts;
  opts.principal_value = true;   // opt-in da rota larga pv_definite_route (default false intacto)
  return integrate_definite(f, IteratedRange{X(), lo, hi}, Assumptions{}, opts);
}

// (a) Familia FECHAVEL: polos +-1 racionais INTERNOS simples em [-3,3]. Parciais Q:
// 1/(x²−1) = (1/2)/(x−1) − (1/2)/(x+1); PV telescopeia em (1/2)·log(|hi−1|/|lo−1|) −
// (1/2)·log(|hi+1|/|lo+1|) = (1/2)log(1/2) − (1/2)log(2) ≡ −log 2 — EXATAMENTE o que o WL
// devolveu medido: Integrate[1/(x^2-1),{x,-3,3},PrincipalValue->True] = -Log[2] (saída A2).
// RED medido pre-codigo: Divergent (flag ignorada — evidence/probe_pv_pre.txt P01).
void test_decfut01_pv_polos_racionais_internos_fecha() {
  const IntegrationResult r = definite_pv(N(1) / (X()*X() - N(1)), N(-3), N(3));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "DEC-FUT-01(3): ∫₋₃³ 1/(x²−1) com PV opt-in => PrincipalValueOnly com valor EXATO "
        "(polos ±1 internos simples; parciais Q + cancelamento simetrico dos termos log)");
  check_dump(r.value, "add(mul(1/2,log(1/2)),mul(-1/2,log(2)))",
             "forma exata publicada: (1/2)·log(1/2) − (1/2)·log(2) ≡ −log 2 = WL medido (A2)");
}

// (c-corrigido) Residuos DESIGUAIS casam perfeitamente: PV de [1/(x−1) + 2/(x+1)] em [-2,2].
// Derivação à mão: 1·log(|2−1|/|−2−1|) + 2·log(|2+1|/|−2+1|) = log(1/3) + 2·log(3) ≡ log 3 —
// WL medido convergiu para Log[3] (saída C2), refutando a premissa de "pares de residuos opostos".
// O cancelamento é LOCAL por polo (±log(e) em volta de cada raiz), não global entre polos.
void test_decfut01_pv_residuos_desiguais_fecha() {
  const Expression two_poles = add({N(1) / (X() - N(1)), mul({N(2), N(1) / (X() + N(1))})});
  const IntegrationResult r = definite_pv(two_poles, N(-2), N(2));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "DEC-FUT-01(3): residuos 1 e 2 (desiguais) em polos internos simples => PV converge e fecha");
  check_dump(r.value, "add(log(1/3),mul(2,log(3)))",
             "forma exata: log(1/3) + 2·log(3) ≡ log 3 = WL medido (C2) — premissa 'residuos casam' FALSA");
}

// Integral imprópria + telescopia mista: x²/(x²−1) em [0,2] = parte inteira 1 (∫₀² 1 dx = 2) + própria
// (1/2)/(x−1) − (1/2)/(x+1); polo 1 INTERIOR contribui log(1)=0 (razão |=1 legítima), polo −1
// EXTERIOR contribui FTC direta −(1/2)·log(3/1). Valor 2 − (1/2)·log 3 (derivação à mão; dump
// medido evidence/probe_pv_values.out P07). Exercita split_improper DENTRO da rota PV.
void test_decfut01_pv_improper_parte_inteira_fecha() {
  const IntegrationResult r = definite_pv(pow(X(), 2) / (X()*X() - N(1)), N(0), N(2));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "DEC-FUT-01(3): integrando impróprio x²/(x²−1) em [0,2] com PV opt-in => PrincipalValueOnly");
  check_dump(r.value, "add(2,mul(-1/2,log(3)))",
             "parte inteira 2 + parcela exterior −(1/2)·log(3); polo interno com razão 1 contribui 0");
}

// Ordem >= 2 com raiz EXTERIOR fecha por FTC da potência (sem singularidade no intervalo):
// [1/(x−1) + 1/(x−3)²] em [0,2]: polo 1 interno simples contribute log(1)=0; polo 3 externo de
// ordem 2 contributes [−1/(x−3)]₀² = 1 − 1/3 = 2/3 EXATO (racional puro; derivação à mão).
void test_decfut01_pv_ordem_dois_exterior_fecha() {
  const Expression mixed = add({N(1) / (X() - N(1)), N(1) / pow(X() - N(3), 2)});
  const IntegrationResult r = definite_pv(mixed, N(0), N(2));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "DEC-FUT-01(3): parcela exterior de ordem 2 (FTC direta) + polo interno simples => PV fecha");
  check(value_equals_rational(r, 2, 3),
        "valor 2/3 EXATO (racional estrutural, sem epsilon) — aritmética Rational pura da rota");
}

// (b) GOLDEN WL: 1/(x²−x−1) em [-3,3] — polos (1±√5)/2 INTERNOS simples, mas a forma exata exige
// radiciais ((29−12√5)/11·Log[...] medido no kernel, saída B2). Cauda quadrática irredutível sobre
// Q fica FORA do alcance v1 => RECUSA TIPADA nomeada ('pv_exact_form_unsupported' nos docs; canal
// tipado calculus, regra 4 da matriz normativa — zero literais). JAMAIS Divergent aqui: o WL prova
// que a PV CONVERGE; publicar divergência sob pedido explícito seria mentira. RED medido pre-código:
// Divergent (evidence/probe_pv_pre.txt P02) — o flip é o próprio objetivo do card.
void test_decfut01_pv_golden_recusa_nomeada() {
  const Expression golden = add({X()*X(), mul({N(-1), X()}), N(-1)});
  const IntegrationResult r = definite_pv(N(1) / golden, N(-3), N(3));
  check(!status_is(r, IntegrationStatus::Divergent) && !status_is(r, IntegrationStatus::Closed),
        "DEC-FUT-01(3): caso golden sob PV opt-in NAO pode ser Divergent nem Closed — WL medido "
        "converge (Log[(29−12√5)/11]/√5); a casa ainda nao representa essa forma exata");
  check(r.status == IntegrationStatus::Unevaluated && r.failure == FailureKind::NotSupported
            && !r.resolved(),
        "recusa tipada honesta (Unevaluated + NotSupported; familia 'pv_exact_form_unsupported' "
        "documentada) — ausencia afirmada, jamais aproximacao numerica publicada como Closed");
}

// (c真) Polo INTERIOR de ordem >= 2: diverge MESMO com PV (o cancelamento simetrico mata só o
// termo log; potências explodem como e^(1−j)). WL medido: idiv (saída C3). Nunca numero.
void test_decfut01_pv_polo_duplo_interno_diverge() {
  const IntegrationResult r = definite_pv(pow(X(), -2), N(-1), N(1));
  check(status_is(r, IntegrationStatus::Divergent) && !r.resolved(),
        "DEC-FUT-01(3): ∫₋₁¹ x⁻² com PV opt-in => Divergent PROVADO mesmo-PV (ordem 2 explode) "
        "— WL medido idiv (C3); nunca publicação numérica");
}

// Polo na BORDA: fora da simetria local (a exclusão ε só existe em torno de polos INTERNOS).
// ∫₁² 1/(x−1) diverge logaritmicamente do lado direito sem par simétrico — WL: idiv.
void test_decfut01_pv_polo_na_borda_diverge() {
  const IntegrationResult r = definite_pv(N(1) / (X() - N(1)), N(1), N(2));
  check(status_is(r, IntegrationStatus::Divergent) && !r.resolved(),
        "DEC-FUT-01(3): polo NA borda [1,2] => Divergent mesmo com PV opt-in (simetria local "
        "nao existe em extremos do intervalo)");
}

// [OAD-101] Interior pole of ODD order >= 3 CONVERGES under the symmetric exclusion: for A·x^(-j)
// with j odd, 1−j is even and G(−e) − G(+e) cancels exactly, leaving the antiderivative difference
// G(hi) − G(lo). WL-measured golden: Integrate[1/x^3,{x,-1,2},PrincipalValue->True] = 3/8.
// Hand derivation: G(x) = −1/(2x²); [G(−e)−G(−1)] + [G(2)−G(e)] = 1/2 − 1/8 = 3/8 (e cancels).
void test_oad101_pv_odd_pole_interior_fecha() {
  const IntegrationResult r = definite_pv(pow(X(), -3), N(-1), N(2));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "OAD-101: PV-integral x^-3 em [-1,2] (polo IMPAR ordem 3 interno) => PrincipalValueOnly — "
        "a exclusao simetrica CANCELA o fragmento divergente (1-j par); jamais Divergent");
  check(value_equals_rational(r, 3, 8),
        "OAD-101: valor EXATO 3/8 (golden WL medido no kernel 12.3; aritmetica Rational pura)");
}

// [OAD-101] Odd-order interior pole on a symmetric interval: x^-5 in [-1,1] has an odd integrand,
// so the PV is exactly 0. WL-measured golden: Integrate[1/x^5,{x,-1,1},PrincipalValue->True] = 0.
void test_oad101_pv_odd_pole_simetrico_zero() {
  const IntegrationResult r = definite_pv(pow(X(), -5), N(-1), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "OAD-101: PV-integral x^-5 em [-1,1] (ordem 5 impar) => PrincipalValueOnly com valor 0");
  check(value_equals_rational(r, 0, 1),
        "OAD-101: valor EXATO 0 (integrando ímpar; golden WL medido)");
}

// (d) NAO-regressao FORTE: default SEM o flag continua EXATAMENTE como antes do card — gemeos
// SHC-248 seguem Divergent, golden segue Divergent e a fatia antiga c/(ax+b) segue publicando
// PrincipalValueOnly pela política C (byte-idêntico; pin CLM-ID04 do corpus cobre o valor 0).
void test_decfut01_pv_default_inalterado() {
  const IntegrationResult gemeos = definite(X() / (X()*X() - N(2)), N(-2), N(2));
  check(status_is(gemeos, IntegrationStatus::Divergent),
        "DEC-FUT-01(3): sem o flag, gemeo sqrt2 continua Divergent — caminho antigo byte-a-byte");
  const Expression golden = add({X()*X(), mul({N(-1), X()}), N(-1)});
  const IntegrationResult golden_default = definite(N(1) / golden, N(-3), N(3));
  check(status_is(golden_default, IntegrationStatus::Divergent),
        "DEC-FUT-01(3): sem o flag, golden segue Divergent (idem WL sem PrincipalValue) — "
        "nenhum upgrade silencioso do canal PV");
  const IntegrationResult fatia = definite(N(1) / X(), N(-1), N(1));
  check(status_is(fatia, IntegrationStatus::PrincipalValueOnly)
            && value_equals_rational(fatia, 0, 1),
        "DEC-FUT-01(3): política C intacta — slice 1/x em [-1,1] publica PrincipalValueOnly 0 "
        "com ou sem a existencia da rota nova");
}

// [OAD-103] Sibling accumulation + fail-closed budget: a FLAT face whose irrational-root pole sits
// behind many monomial siblings. Pre-fix the budget decayed by DEPTH only, so every sibling saw the
// full 64 and the pole stayed PROVEN (measured Divergent up to m=60 — RED evidence
// evidence/audit_ode/fix/wide_face_scan_pre.out). Post-fix visits accumulate GLOBALLY: past the cap the
// audit reports Inconclusive and the consumer refuses with the named NotSupported channel — the
// proof obligation is never dropped silently, and a Closed/Divergent publication never leaks.
void test_oad103_wide_face_sibling_accumulation() {
  const IteratedRange range{X(), N(1), N(2)};   // pole sqrt(2) interior
  auto wide_face = [&range](int monomials) {
    std::vector<Expression> terms;
    for (int i = 0; i < monomials; ++i)
      terms.push_back(mul({N(i % 5 + 1), X()}));
    terms.push_back(N(1) / (mul({X(), X()}) - N(2)));
    return integrate_definite(make_add(terms), range, Assumptions{}, IntegrateOptions{});
  };
  const IntegrationResult within_budget = wide_face(20);
  check(status_is(within_budget, IntegrationStatus::Divergent),
        "[OAD-103] m=20: polo irracional PROVADO dentro do orcamento cumulativo => Divergent "
        "publicado (fronteira de acumulação medida: flip entre m=20 e m=21)");
  const IntegrationResult over_budget = wide_face(21);
  check(over_budget.status == IntegrationStatus::Unevaluated
            && over_budget.failure == FailureKind::NotSupported && !over_budget.resolved(),
        "[OAD-103] m=21: estouro do orcamento => Inconclusive => recusa NOMEADA NotSupported "
        "(fail-closed; precedentes de avisos nomeados: NIntegrate slwcon/ncvb) — nunca silencio "
        "nem publicacao atraves do polo");
}

// [OAD-103] Frontier characterization on the auditor's deep-nesting witness (evidence/audit_ode/probes/
// budget_deep_nesting): dive-first descent still proves the pole at depth 68 and refuses from depth
// 69 onward — but post-fix the refusal is the NAMED Inconclusive channel, not an empty silent audit
// (the DEC-FUT-01 registered frontier is honored). Under no circumstance may this shape publish
// Closed or Divergent past the cut.
void test_oad103_frontier_profundidade_characterization() {
  auto buried = [](int shells) {
    Expression e = N(1) / (mul({X(), X()}) - N(2));   // pole at ±sqrt(2)
    for (int i = 0; i < shells; ++i)
      e = make_add({e, mul({N(i % 5 + 1), X()})});
    return e;
  };
  const IteratedRange range{X(), N(1), N(2)};
  const IntegrationResult proven = integrate_definite(buried(63), range, Assumptions{},
                                                      IntegrateOptions{});
  check(status_is(proven, IntegrationStatus::Divergent),
        "[OAD-103] profundidade 68 (k=63): polo ainda PROVADO antes do corte => Divergent");
  for (const int shells : {64, 100}) {
    const IntegrationResult cut = integrate_definite(buried(shells), range, Assumptions{},
                                                     IntegrateOptions{});
    check(cut.status == IntegrationStatus::Unevaluated
              && cut.failure == FailureKind::NotSupported && !cut.resolved(),
          "[OAD-103] profundidade >= 69 (k>=64): corte do orcamento => recusa nomeada NotSupported, "
          "JAMAIS Closed/Divergent apos o corte");
  }
}

// ------------------------------------------------------------------------------------------------
// [OAD-104 / owner ruling option C] CAPACITY channel separated from MATHEMATICAL DIVERGENCE channel.
//
// Measured independently in WolframScript kernel 12.3:
//   Integrate[Tan[x], {x, 0, 8/5}, PrincipalValue -> True]  = Log[-Sec[8/5]]  (converges)
//   Integrate[Tan[x]^2, {x, 0, 8/5}]                        = IntegralNonElemental/idiv (true divergence)
// [L-DEC-FUT-05] A single simple-pole catalog face now publishes PrincipalValueOnly in log|.| form:
// -log|cos(8/5)| = log|sec(8/5)| = Log[-Sec[8/5]] (sec(8/5) < 0, hence the absolute value).
// Publishing `Divergent` there would assert non-convergence that is false.
void test_dec_fut05_pv_tan_simple_pole() {
  const IntegrationResult r = definite_pv(tan(X()), N(0), rational(8, 5));   // 8/5 > pi/2: interior pole
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05] tan on [0,8/5] with principal_value=true publishes PrincipalValueOnly "
        "(odd Laurent order: log terms cancel under symmetric exclusion)");
  check_dump(r.value, "mul(-1,log(abs(cos(8/5))))",
             "[L-DEC-FUT-05] PV(tan) = -log|cos(8/5)| = log|sec(8/5)| = WL Log[-Sec[8/5]]");
  // Affine argument: PV of tan(2x) on [0,4/5] is the same pole, scaled by 1/2.
  const IntegrationResult scaled = definite_pv(tan(mul({N(2), X()})), N(0), rational(4, 5));
  check_dump(scaled.value, "mul(-1/2,log(abs(cos(8/5))))",
             "[L-DEC-FUT-05] PV(tan(2x)) on [0,4/5] = -(1/2)log|cos(8/5)|");
}

// Mirror pin, same integrand WITHOUT the flag: the default path keeps its proven `Divergent`
// publication byte-for-byte (improper integral at an interior integer-order pole diverges; the
// principal-value question was never raised). Nothing about the default channel changes.
void test_oad104_default_without_pv_stays_proven_divergent() {
  const IntegrationResult r = definite(tan(X()), N(0), rational(8, 5));
  check(status_is(r, IntegrationStatus::Divergent),
        "[OAD-104] default (no principal_value): tan on [0,8/5] stays PROVEN Divergent — the "
        "improper integral genuinely diverges at pi/2 (claim untouched by this card)");
}

// The distinction the ruling demands: an EVEN-order catalog pole diverges even under symmetric
// exclusion (the log term does not cancel; tan^2 ~ (x-pi/2)^-2). There the `Divergent` claim is
// TRUE and must survive the opt-in flag — a capacity refusal would hide a proved fact.
void test_oad104_pv_even_order_pole_stays_true_divergence() {
  const IntegrationResult r = definite_pv(pow(tan(X()), N(2)), N(0), rational(8, 5));
  check(status_is(r, IntegrationStatus::Divergent),
        "[OAD-104] tan^2 with principal_value=true stays Divergent: the order-2 pole at pi/2 makes "
        "the principal value itself diverge (WL: idiv) — true claim preserved, not a refusal");
}

// Reciprocal-family witness (cos^-1 = sec): same odd lattice pi/2+k*pi. PV form
// log|(1+sin(8/5))/cos(8/5)|: d/du log|(1+sin u)/cos u| = sec u, and (1+sin)/cos = (1+tan(u/2))/(1-tan(u/2))
// has absolute value equal to WL's Log[1 + 2/(-1 + Tan[4/5])] target (docs/consulta_wolfram_decisoes.md:192+).
void test_dec_fut05_pv_reciprocal_cos_family() {
  const Expression secant = N(1) / cos(X());
  const IntegrationResult pv = definite_pv(secant, N(0), rational(8, 5));
  check(status_is(pv, IntegrationStatus::PrincipalValueOnly) && pv.resolved(),
        "[L-DEC-FUT-05] 1/cos(x) on [0,8/5] with principal_value=true publishes PrincipalValueOnly");
  check_dump(pv.value, "log(abs(mul(add(1,sin(8/5)),pow(cos(8/5),-1))))",
             "[L-DEC-FUT-05] PV(sec) = log|(1+sin(8/5))/cos(8/5)| (WL secant form, absolute value)");
  const IntegrationResult divergent = definite(secant, N(0), rational(8, 5));
  check(status_is(divergent, IntegrationStatus::Divergent),
        "[OAD-104] 1/cos(x) without the flag keeps the proven Divergent publication (default intact)");
}

// csc/cot on {k*pi}: pole at pi inside [1/2,4]; endpoint poles (arg 0) stay Divergent even under PV.
void test_dec_fut05_pv_csc_cot_and_edge() {
  const IntegrationResult csc = definite_pv(N(1) / sin(X()), rational(1, 2), N(4));
  check(status_is(csc, IntegrationStatus::PrincipalValueOnly) && csc.resolved(),
        "[L-DEC-FUT-05] 1/sin(x) on [1/2,4] (pole at pi) publishes PrincipalValueOnly");
  check_dump(csc.value,
             "add(log(abs(mul(add(1,mul(-1,cos(4))),pow(sin(4),-1)))),mul(-1,log(abs(mul(add(1,mul(-1,cos(1/2))),pow(sin(1/2),-1))))))",
             "[L-DEC-FUT-05] PV(csc) = log|(1-cos 4)/sin 4| - log|(1-cos(1/2))/sin(1/2)|");
  const IntegrationResult cot = definite_pv(N(1) / tan(X()), rational(1, 2), N(4));
  check_dump(cot.value, "add(log(abs(sin(4))),mul(-1,log(abs(sin(1/2)))))",
             "[L-DEC-FUT-05] PV(cot) = log|sin 4| - log|sin(1/2)|");
  const IntegrationResult edge = definite_pv(N(1) / tan(X()), N(0), N(4));
  check(status_is(edge, IntegrationStatus::Divergent),
        "[L-DEC-FUT-05] cot on [0,4]: pole on the lower edge is one-sided log-divergent even under PV");
}

// [L-DEC-FUT-05 ordens >= 3] Odd-order >= 3 single faces publish the PV from the reduction
// recurrences (Laurent: face is odd in t at each pole, so the PV is F(hi)-F(lo)).
// tan^3: F(u) = tan^2(u)/2 + log|cos u| (d/du: tan*sec^2 - tan = tan^3); on [0,8/5]
// F(0)=0, so PV = tan^2(8/5)/2 + log|cos(8/5)|. sec^3: F = (1/2)sec(u)tan(u)
// + (1/2)log|(1+sin u)/cos u| (d/du: (1/2)(2sec^3 - sec) + (1/2)sec = sec^3).
void test_dec_fut05_pv_order3_tan_and_sec() {
  const IntegrationResult tan3 = definite_pv(pow(tan(X()), N(3)), N(0), rational(8, 5));
  check(status_is(tan3, IntegrationStatus::PrincipalValueOnly) && tan3.resolved(),
        "[L-DEC-FUT-05 ord.3] tan^3 on [0,8/5] with principal_value=true publishes PrincipalValueOnly");
  check_dump(tan3.value, "add(mul(1/2,pow(tan(8/5),2)),log(abs(cos(8/5))))",
             "[L-DEC-FUT-05 ord.3] PV(tan^3) = tan^2(8/5)/2 + log|cos(8/5)| (known antiderivative)");
  const IntegrationResult sec3 = definite_pv(pow(cos(X()), N(-3)), N(0), rational(8, 5));
  check(status_is(sec3, IntegrationStatus::PrincipalValueOnly) && sec3.resolved(),
        "[L-DEC-FUT-05 ord.3] sec^3 (cos^-3) on [0,8/5] with principal_value=true publishes PrincipalValueOnly");
  check_dump(sec3.value,
             "add(mul(1/2,pow(cos(8/5),-1),tan(8/5)),mul(1/2,log(abs(mul(add(1,sin(8/5)),pow(cos(8/5),-1))))))",
             "[L-DEC-FUT-05 ord.3] PV(sec^3) = (1/2)sec(8/5)tan(8/5) + (1/2)log|(1+sin(8/5))/cos(8/5)|");
  // Default channel untouched: improper tan^3 still diverges without the flag.
  check(status_is(definite(pow(tan(X()), N(3)), N(0), rational(8, 5)), IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 ord.3] tan^3 without principal_value stays PROVEN Divergent");
  // Affine argument, order 3: pole of tan(2x) at x=pi/4 inside [0,4/5], scale 1/2.
  check(status_is(definite_pv(pow(tan(mul({N(2), X()})), N(3)), N(0), rational(4, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 ord.3] tan^3(2x) on [0,4/5] (affine) publishes PrincipalValueOnly");
}

// csc^3 / cot^3 (even lattice {k*pi}, pole at pi inside [1/2,4]) and the remaining
// refusals: a {k*pi} endpoint pole stays Divergent at order 3. The former
// tan^2*sec product refusal is now published by the two-face product slice
// (see test_dec_fut05_pv_product_two_faces below).
void test_dec_fut05_pv_order3_reciprocals_and_refusals() {
  check(status_is(definite_pv(pow(sin(X()), N(-3)), rational(1, 2), N(4)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 ord.3] csc^3 (sin^-3) on [1/2,4] publishes PrincipalValueOnly");
  check(status_is(definite_pv(pow(tan(X()), N(-3)), rational(1, 2), N(4)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 ord.3] cot^3 (tan^-3) on [1/2,4] publishes PrincipalValueOnly");
  check(status_is(definite_pv(mul({pow(tan(X()), N(2)), pow(cos(X()), N(-1))}), N(0), rational(8, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 product] tan^2*sec on [0,8/5] now publishes PrincipalValueOnly");
  check(status_is(definite_pv(pow(tan(X()), N(-3)), N(0), N(4)), IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 ord.3] cot^3 on [0,4]: pole on the lower edge stays Divergent");
}

// [L-DEC-FUT-05 residual] Two-face products sharing the affine argument, reduced
// to sin^p*cos^q via Pythagorean identities and then the reduction recurrences.
// tan^2*sec = sin^2/cos^3 = sec^3 - sec (tan^2 = sec^2 - 1), so F = (1/2)sec*tan
// - (1/2)log|(1+sin)/cos| (d/du: (1/2)(2sec^3-sec) - (1/2)sec = sec^3 - sec).
// sin^2*sec: F(2,-1) = F(0,-1) - F(0,1) = log|(1+sin)/cos| - sin(u)
// (d/du: sec - cos = sin^2/cos). cot^2*csc (p=-3, q=2) reduces symmetrically.
void test_dec_fut05_pv_product_two_faces() {
  const IntegrationResult tan_sec = definite_pv(
      mul({pow(tan(X()), N(2)), pow(cos(X()), N(-1))}), N(0), rational(8, 5));
  check(status_is(tan_sec, IntegrationStatus::PrincipalValueOnly) && tan_sec.resolved(),
        "[L-DEC-FUT-05 product] tan^2*sec on [0,8/5] publishes PrincipalValueOnly");
  check_dump(tan_sec.value,
             "add(mul(1/2,pow(cos(8/5),-1),tan(8/5)),mul(-1/2,log(abs(mul(add(1,sin(8/5)),pow(cos(8/5),-1))))))",
             "[L-DEC-FUT-05 product] PV(tan^2*sec) = (1/2)sec(8/5)tan(8/5) - (1/2)log|(1+sin(8/5))/cos(8/5)|");
  check(status_is(definite(mul({pow(tan(X()), N(2)), pow(cos(X()), N(-1))}), N(0), rational(8, 5)),
                    IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 product] tan^2*sec without the flag stays PROVEN Divergent");
  const IntegrationResult sin_sec = definite_pv(
      mul({pow(sin(X()), N(2)), pow(cos(X()), N(-1))}), N(0), rational(8, 5));
  check(status_is(sin_sec, IntegrationStatus::PrincipalValueOnly) && sin_sec.resolved(),
        "[L-DEC-FUT-05 product] sin^2*sec on [0,8/5] publishes PrincipalValueOnly");
  check_dump(sin_sec.value,
             "add(log(abs(mul(add(1,sin(8/5)),pow(cos(8/5),-1)))),mul(-1,sin(8/5)))",
             "[L-DEC-FUT-05 product] PV(sin^2*sec) = log|(1+sin(8/5))/cos(8/5)| - sin(8/5)");
  check(status_is(definite_pv(mul({pow(tan(X()), N(2)), pow(tan(X()), N(-1))}),
                              rational(1, 2), N(4)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 product] tan^2*cot = tan on [1/2,4] publishes PrincipalValueOnly");
  check(status_is(definite_pv(mul({pow(tan(X()), N(-2)), pow(sin(X()), N(-1))}),
                              rational(1, 2), N(4)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 product] cot^2*csc (tan^-2*sin^-1) on [1/2,4] publishes PrincipalValueOnly");
  // Affine product: tan^2(2x)*sec(2x) on [0,4/5] is the same pole, scaled by 1/2.
  const IntegrationResult scaled = definite_pv(
      mul({pow(tan(mul({N(2), X()})), N(2)), pow(cos(mul({N(2), X()})), N(-1))}),
      N(0), rational(4, 5));
  check(status_is(scaled, IntegrationStatus::PrincipalValueOnly) && scaled.resolved(),
        "[L-DEC-FUT-05 product] tan^2(2x)*sec(2x) on [0,4/5] (affine) publishes PrincipalValueOnly");
  // Residuals kept as refusals / true divergences.
  const IntegrationResult mismatched = definite_pv(
      mul({pow(tan(X()), N(2)), pow(cos(mul({N(2), X()})), N(-1))}), N(0), rational(8, 5));
  check(mismatched.status == IntegrationStatus::Unevaluated &&
            mismatched.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 product] tan^2(x)*sec(2x): different arguments stay a named refusal");
  const IntegrationResult sum = definite_pv(
      make_add({pow(tan(X()), N(2)), pow(cos(X()), N(-1))}), N(0), rational(8, 5));
  check(sum.status == IntegrationStatus::Unevaluated &&
            sum.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 product] sum tan^2 + sec stays a named refusal (not a product)");
  check(status_is(definite_pv(mul({pow(tan(X()), N(2)), pow(cos(X()), N(-2))}), N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 product] tan^2*sec^2 (even total order) stays true Divergent");
  const IntegrationResult non_affine = definite_pv(
      mul({pow(tan(make_pow(X(), N(2))), N(2)), pow(cos(make_pow(X(), N(2))), N(-1))}),
      N(0), rational(8, 5));
  check(non_affine.status == IntegrationStatus::Unevaluated &&
            non_affine.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 product] tan^2(x^2)*sec(x^2): non-affine argument stays a named refusal");
}


// [L-DEC-FUT-05 residual] Both-lattice products: csc*sec = 1/(sin*cos) has a
// simple pole on EACH lattice (sin at k*pi, cos at pi/2+k*pi), so the global
// parity XOR used to call it even and publish Divergent. Per-lattice parity
// (odd on both) reaches the product machinery: F(u) = log|tan u| (d/du:
// (1/tan)*sec^2 = 1/(sin*cos)), even in t at both lattices, hence the PV is
// F(hi)-F(lo). csc*tan reduces to sec (p=0,q=-1) and was likewise blocked
// only by the global XOR. Differentiation of log|tan x| verifies the
// antiderivative independently of the PV route.
void test_dec_fut05_pv_product_both_lattices() {
  const Expression csc_sec = mul({pow(sin(X()), N(-1)), pow(cos(X()), N(-1))});
  const IntegrationResult both = definite_pv(csc_sec, rational(1, 2), N(4));
  check(status_is(both, IntegrationStatus::PrincipalValueOnly) && both.resolved(),
        "[L-DEC-FUT-05 both] csc*sec on [1/2,4] (poles pi/2 and pi) publishes PrincipalValueOnly");
  const auto log_abs_tan = [](const Expression& at) {
    return make_fn(FnKind::Log, {make_fn(FnKind::Abs, {tan(at)})});
  };
  check(equivalent(both.value,
                   make_add({log_abs_tan(N(4)), make_mul({N(-1), log_abs_tan(rational(1, 2))})})),
        "[L-DEC-FUT-05 both] PV(csc*sec) = log|tan 4| - log|tan(1/2)|");
  // Independent verification by differentiation of the antiderivative.
  check(equivalent(differentiate(log_abs_tan(X()), X()),
                   mul({pow(sin(X()), N(-1)), pow(cos(X()), N(-1))})),
        "[L-DEC-FUT-05 both] d/dx log|tan x| = csc*sec (primitiva verificada por derivacao)");
  // Interval hitting only the cos lattice (sin poles at 0, pi outside): same F.
  const IntegrationResult cos_only = definite_pv(csc_sec, N(1), N(2));
  check(status_is(cos_only, IntegrationStatus::PrincipalValueOnly) &&
            equivalent(cos_only.value,
                       make_add({log_abs_tan(N(2)), make_mul({N(-1), log_abs_tan(N(1))})})),
        "[L-DEC-FUT-05 both] csc*sec on [1,2] (cos pole only) = log|tan 2| - log|tan 1|");
  // Endpoint sin pole at 0 is one-sided: Divergent even under PV.
  check(status_is(definite_pv(csc_sec, N(0), N(4)), IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 both] csc*sec on [0,4]: polo na borda (sin) continua Divergent");
  // Default channel untouched.
  check(status_is(definite(csc_sec, rational(1, 2), N(4)), IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 both] csc*sec sem o flag continua PROVEN Divergent");
  // csc*tan = sec: parity fix unblocks the already-covered single-face form.
  const IntegrationResult csc_tan = definite_pv(mul({pow(sin(X()), N(-1)), tan(X())}),
                                                rational(1, 2), N(4));
  check(status_is(csc_tan, IntegrationStatus::PrincipalValueOnly) && csc_tan.resolved(),
        "[L-DEC-FUT-05 both] csc*tan on [1/2,4] publishes PrincipalValueOnly (= sec)");
  const auto sec_body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  check(equivalent(csc_tan.value,
                   make_add({make_fn(FnKind::Log, {make_fn(FnKind::Abs, {sec_body(N(4))})}),
                             make_mul({N(-1),
                                       make_fn(FnKind::Log,
                                                {make_fn(FnKind::Abs, {sec_body(rational(1, 2))})})})})),
        "[L-DEC-FUT-05 both] PV(csc*tan) = log|(1+sin 4)/cos 4| - log|(1+sin(1/2))/cos(1/2)|");
  // Higher both-lattice order, odd on both lattices: csc^3*sec.
  check(status_is(definite_pv(mul({pow(sin(X()), N(-3)), pow(cos(X()), N(-1))}),
                              rational(1, 2), N(4)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 both] csc^3*sec on [1/2,4] (ordens 3 e 1) publishes PrincipalValueOnly");
  // Even order on the sin lattice only: csc^2*sec on [1/2,4] stays true Divergent.
  check(status_is(definite_pv(mul({pow(sin(X()), N(-2)), pow(cos(X()), N(-1))}),
                              rational(1, 2), N(4)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 both] csc^2*sec on [1/2,4] (ordem par no polo pi) continua Divergent");
}

// [L-DEC-FUT-05 residual] Cap raised 31 -> 127 (documented kMaxPvTransOrder,
// with the memoised/budget-guarded product recursion). The reduction
// recurrences unroll by 2 from the order-1 log|.| bases, so order 33 must
// close exactly like order 3/31: tan^33 has leading term tan^32(8/5)/32
// (F(0)=0), sec^33 has leading term (1/32)sec^31(8/5)tan(8/5), and the
// both-lattice csc^33*sec (orders 33 and 1, odd on both lattices) closes
// through the sin^2+cos^2=1 lifting. Even orders stay true Divergent and
// non-affine arguments stay named refusals -- the cap lift must not turn
// either into a published value or a refusal.
void test_dec_fut05_pv_order33_cap_127() {
  const IntegrationResult tan33 = definite_pv(pow(tan(X()), N(33)), N(0), rational(8, 5));
  check(status_is(tan33, IntegrationStatus::PrincipalValueOnly) && tan33.resolved(),
        "[L-DEC-FUT-05 residual] tan^33 on [0,8/5] (above the old cap 31) publishes PrincipalValueOnly");
  check(tan33.resolved() && format(tan33.value).find("pow(tan(8/5),32)") != std::string::npos,
        "[L-DEC-FUT-05 residual] PV(tan^33) carries the leading tan^32(8/5)/32 recurrence term");
  const IntegrationResult sec33 = definite_pv(pow(cos(X()), N(-33)), N(0), rational(8, 5));
  check(status_is(sec33, IntegrationStatus::PrincipalValueOnly) && sec33.resolved(),
        "[L-DEC-FUT-05 residual] sec^33 (cos^-33) on [0,8/5] publishes PrincipalValueOnly");
  check(sec33.resolved() && format(sec33.value).find("pow(cos(8/5),-31)") != std::string::npos,
        "[L-DEC-FUT-05 residual] PV(sec^33) carries the leading sec^31(8/5)*tan(8/5)/32 term");
  // Regression: the former cap itself still publishes, unchanged in status.
  check(status_is(definite_pv(pow(tan(X()), N(31)), N(0), rational(8, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 residual] tan^31 on [0,8/5] still publishes PrincipalValueOnly");
  // Both-lattice product at order 33 on the sin lattice, order 1 on cos.
  check(status_is(definite_pv(mul({pow(sin(X()), N(-33)), pow(cos(X()), N(-1))}),
                              rational(1, 2), N(4)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 residual] csc^33*sec on [1/2,4] (orders 33 and 1) publishes PrincipalValueOnly");
  // Even order above the old cap: still a true divergence, not a refusal.
  check(status_is(definite_pv(pow(tan(X()), N(32)), N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 residual] tan^32 on [0,8/5] stays Divergent (even pole order)");
  // Non-affine argument at order 33: named refusal, never a value.
  const IntegrationResult non_affine = definite_pv(
      pow(tan(make_pow(X(), N(2))), N(33)), N(0), rational(8, 5));
  check(non_affine.status == IntegrationStatus::Unevaluated &&
            non_affine.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 residual] tan^33(x^2): non-affine argument stays a named refusal");
  // tan^129 is now within the raised cap 255 (pinned in
  // test_dec_fut05_pv_cap_255); the over-cap pin moves to 257.
  check(status_is(definite_pv(pow(tan(X()), N(129)), N(0), rational(8, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 cap 255] tan^129 on [0,8/5] publishes PrincipalValueOnly");
  const IntegrationResult over_cap = definite_pv(pow(tan(X()), N(257)), N(0), rational(8, 5));
  check(over_cap.status == IntegrationStatus::Unevaluated &&
            over_cap.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 cap 255] tan^257 above cap 255 stays a named refusal");
}

// [L-DEC-FUT-05 cap 255] Single-face cap raised 127 -> 255 (kMaxPvTransOrder;
// budgets kPvTransCallBudget/kPvTransWorkBudget/kPvTransMaxStateNodes and
// the intermediate exponent bound +/-2*255 unchanged). The reduction
// recurrences unroll by 2 from the order-1 log|.| bases, so order 129
// (and the cap edge 255) close exactly like order 3/33/127: tan^129's
// leading term is tan^128(8/5)/128, sec^129's is (1/128)sec^127(8/5)tan(8/5),
// and tan^127 keeps publishing. Even order 128 stays a true Divergent and
// 257 is a named refusal, not a value.
void test_dec_fut05_pv_cap_255() {
  const IntegrationResult tan129 = definite_pv(pow(tan(X()), N(129)), N(0), rational(8, 5));
  check(status_is(tan129, IntegrationStatus::PrincipalValueOnly) && tan129.resolved(),
        "[L-DEC-FUT-05 cap 255] tan^129 on [0,8/5] publishes PrincipalValueOnly");
  check(tan129.resolved() && format(tan129.value).find("pow(tan(8/5),128)") != std::string::npos,
        "[L-DEC-FUT-05 cap 255] PV(tan^129) carries the leading tan^128(8/5)/128 recurrence term");
  const IntegrationResult sec129 = definite_pv(pow(cos(X()), N(-129)), N(0), rational(8, 5));
  check(status_is(sec129, IntegrationStatus::PrincipalValueOnly) && sec129.resolved(),
        "[L-DEC-FUT-05 cap 255] sec^129 (cos^-129) on [0,8/5] publishes PrincipalValueOnly");
  check(sec129.resolved() && format(sec129.value).find("pow(cos(8/5),-127)") != std::string::npos,
        "[L-DEC-FUT-05 cap 255] PV(sec^129) carries the leading sec^127(8/5)*tan(8/5)/128 term");
  check(status_is(definite_pv(pow(tan(X()), N(127)), N(0), rational(8, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 cap 255] tan^127 on [0,8/5] still publishes PrincipalValueOnly");
  check(status_is(definite_pv(pow(tan(X()), N(255)), N(0), rational(8, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 cap 255] tan^255 (cap edge) on [0,8/5] publishes PrincipalValueOnly");
  check(status_is(definite_pv(pow(tan(X()), N(128)), N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 cap 255] tan^128 on [0,8/5] stays Divergent (even pole order)");
}

// [L-DEC-FUT-05 quadratic] Single faces on a pure quadratic argument
// a*x^2+b are attempted via u = a*x^2+b with Jacobian correction, but the
// substitution does not close: dx/du = 1/(2a*x) is (u-b)^(-1/2) in u, not
// a constant, and the face recurrences cannot absorb the (u-b)^(-3/2)
// terms that differentiating F(u)*(u-b)^(-1/2) introduces. Publishing
// F(hi)-F(lo) in x would therefore be unsound, so every such face stays a
// named NotSupported refusal -- including orders inside the cap (tan^129)
// and scaled faces. The default channel is unchanged (same refusal).
void test_dec_fut05_pv_quadratic_no_close() {
  const IntegrationResult tan3_x2 =
      definite_pv(pow(tan(make_pow(X(), N(2))), N(3)), N(0), rational(8, 5));
  check(tan3_x2.status == IntegrationStatus::Unevaluated &&
            tan3_x2.failure == FailureKind::NotSupported && !tan3_x2.resolved(),
        "[L-DEC-FUT-05 quadratic] tan^3(x^2) on [0,8/5]: substitution u=x^2 does not close "
        "(non-constant Jacobian) => named refusal, no value");
  const IntegrationResult tan129_x2 =
      definite_pv(pow(tan(make_pow(X(), N(2))), N(129)), N(0), rational(8, 5));
  check(tan129_x2.status == IntegrationStatus::Unevaluated &&
            tan129_x2.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quadratic] tan^129(x^2) within cap 255 still refuses: Jacobian does not close");
  const IntegrationResult sec3_x2 =
      definite_pv(pow(cos(make_pow(X(), N(2))), N(-3)), N(0), rational(8, 5));
  check(sec3_x2.status == IntegrationStatus::Unevaluated &&
            sec3_x2.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quadratic] sec^3(x^2) on [0,8/5] stays a named refusal");
  // Shifted quadratic 2x^2+1 (a=2, b=1): bare order-1 face, pole at u=pi/2
  // reached for x in [0,8/5]; still no closure.
  const Expression shifted = make_add({mul({N(2), make_pow(X(), N(2))}), N(1)});
  const IntegrationResult tan_shifted = definite_pv(tan(shifted), N(0), rational(8, 5));
  check(tan_shifted.status == IntegrationStatus::Unevaluated &&
            tan_shifted.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quadratic] tan(2x^2+1) on [0,8/5] stays a named refusal");
  // csc^3 on x^2+1 (even lattice, u reaches pi inside [1/2,4]).
  const Expression csc_arg = make_add({make_pow(X(), N(2)), N(1)});
  const IntegrationResult csc3 = definite_pv(pow(sin(csc_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quadratic] csc^3(x^2+1) on [1/2,4] stays a named refusal");
  // Rational-scaled quadratic face: scale does not absorb the Jacobian.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(make_pow(X(), N(2))), N(3))}), N(0), rational(8, 5));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quadratic] 2*tan^3(x^2) on [0,8/5] stays a named refusal");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3_x2 =
      definite(pow(tan(make_pow(X(), N(2))), N(3)), N(0), rational(8, 5));
  check(default_tan3_x2.status == IntegrationStatus::Unevaluated &&
            default_tan3_x2.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quadratic] tan^3(x^2) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 general quadratic] The a*x^2+b non-closure proof above
// extends to a*x^2+c*x+b by completing the square:
// u = a*(x+c/(2a))^2 + (b-c^2/(4a)). The shifted variable y=x+c/(2a)
// leaves du/dx = 2a*y, so dx/du = (1/(2a))*(u-const)^(-1/2) is still
// non-constant in u and the (u-const)^(-3/2) obstruction is unchanged:
// the linear term only moves the vertex. Hence every single face on a
// general quadratic -- including tan^3(x^2+x) and 2*x^2+3*x+1 -- stays a
// named NotSupported refusal under PV, and the default channel is
// untouched. (Contrast the x-factor case x*tan^3(x^2) below, where the
// prefactor x cancels the Jacobian exactly.)
void test_dec_fut05_pv_general_quadratic_no_close() {
  // tan^3(x^2+x): vertex at x=-1/2, u = (x+1/2)^2 - 1/4; u reaches
  // pi/2 inside [0,8/5], but the Jacobian is still (u+1/4)^(-1/2).
  const Expression lin = make_add({make_pow(X(), N(2)), X()});
  const IntegrationResult tan3_lin =
      definite_pv(pow(tan(lin), N(3)), N(0), rational(8, 5));
  check(tan3_lin.status == IntegrationStatus::Unevaluated &&
            tan3_lin.failure == FailureKind::NotSupported && !tan3_lin.resolved(),
        "[L-DEC-FUT-05 general quadratic] tan^3(x^2+x) on [0,8/5] stays a named refusal "
        "(completing the square: u=(x+1/2)^2-1/4, Jacobian still non-constant)");
  // Full general quadratic 2x^2+3x+1 (a=2, c=3, b=1): order 1, u in [1, ...]
  // on [0,8/5] crosses pi/2 in u; still no closure.
  const Expression general = make_add({mul({N(2), make_pow(X(), N(2))}), mul({N(3), X()}), N(1)});
  const IntegrationResult tan_general = definite_pv(tan(general), N(0), rational(8, 5));
  check(tan_general.status == IntegrationStatus::Unevaluated &&
            tan_general.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 general quadratic] tan(2x^2+3x+1) on [0,8/5] stays a named refusal");
  // sec^3 on a general quadratic with negative linear term, x^2-x+1.
  const Expression neg_lin =
      make_add({make_pow(X(), N(2)), mul({N(-1), X()}), N(1)});
  const IntegrationResult sec3_general =
      definite_pv(pow(cos(neg_lin), N(-3)), N(0), rational(8, 5));
  check(sec3_general.status == IntegrationStatus::Unevaluated &&
            sec3_general.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 general quadratic] sec^3(x^2-x+1) on [0,8/5] stays a named refusal");
  // csc^3 on x^2+x+1 over [1/2,4]: u reaches pi inside; same obstruction.
  const Expression csc_general =
      make_add({make_pow(X(), N(2)), X(), N(1)});
  const IntegrationResult csc3_general =
      definite_pv(pow(sin(csc_general), N(-3)), rational(1, 2), N(4));
  check(csc3_general.status == IntegrationStatus::Unevaluated &&
            csc3_general.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 general quadratic] csc^3(x^2+x+1) on [1/2,4] stays a named refusal");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(lin), N(3))}), N(0), rational(8, 5));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 general quadratic] 2*tan^3(x^2+x) stays a named refusal");
  // Default channel untouched: same refusal without the PV flag.
  const IntegrationResult default_tan3_lin =
      definite(pow(tan(lin), N(3)), N(0), rational(8, 5));
  check(default_tan3_lin.status == IntegrationStatus::Unevaluated &&
            default_tan3_lin.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 general quadratic] tan^3(x^2+x) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 x-factor cancellation] x*tan^3(x^2) closes where the bare
// quadratic face does not: du = 2x*dx cancels the Jacobian, so the integral
// is (1/2)*F(x^2) with F(u) = tan^2(u)/2 + log|cos u| the order-3 face
// antiderivative. On [0,1] (u in [0,1], no pole) the PV route publishes
// PrincipalValueOnly with value (1/2)F(1) = tan^2(1)/4 + (1/2)log|cos 1|;
// the antiderivative H(x) = tan^2(x^2)/4 + (1/2)log|cos(x^2)| is verified
// by differentiation below (dH/dx = x*tan(x^2)*sec^2(x^2) - x*tan(x^2)).
// On [0,2] the pole u=pi/2 is interior in u (x0=sqrt(pi/2) in x) and the
// same F-difference is the Cauchy PV. x*sec^3(x^2) is the sec analogue
// (F = (1/2)sec(u)tan(u) + (1/2)log|(1+sin u)/cos u|). A linear term
// (x*tan^3(x^2+x)) breaks the cancellation and stays a refusal; without
// the PV flag the shape stays Unevaluated/NotSupported.
void test_dec_fut05_pv_x_factor_cancellation() {
  const Expression x2 = make_pow(X(), N(2));
  const Expression integrand = mul({X(), pow(tan(x2), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 x-factor] x*tan^3(x^2) on [0,1] with PV publishes PrincipalValueOnly "
        "(Jacobian cancellation du=2x*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 4), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 2),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 x-factor] PV(x*tan^3(x^2)) on [0,1] = tan^2(1)/4 + (1/2)log|cos 1| "
        "(hand value (1/2)F(1)) ");
  // Independent verification by differentiation of H(x) = (1/2)F(x^2).
  const Expression h = make_add({
      make_mul({rational(1, 4), pow(tan(x2), N(2))}),
      make_mul({rational(1, 2),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x2)})})})});
  const Expression direct = make_add({
      mul({X(), tan(x2), pow(cos(x2), N(-2))}),
      mul({N(-1), X(), tan(x2)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 x-factor] d/dx[tan^2(x^2)/4 + (1/2)log|cos(x^2)|] "
        "= x*tan(x^2)*sec^2(x^2) - x*tan(x^2) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,4] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression expected_pole = make_add({
      make_mul({rational(1, 4), pow(tan(N(4)), N(2))}),
      make_mul({rational(1, 2),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(4))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, expected_pole),
        "[L-DEC-FUT-05 x-factor] x*tan^3(x^2) on [0,2] (pole pi/2 in u) publishes PV = (1/2)F(4)");
  // sec analogue on [0,1]: value (1/2)F_sec(1).
  const Expression sec_integrand = mul({X(), pow(cos(x2), N(-3))});
  const IntegrationResult sec_r = definite_pv(sec_integrand, N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 4), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 4),
                make_fn(FnKind::Log,
                        {make_fn(FnKind::Abs,
                                 {make_mul({make_add({N(1), sin(N(1))}),
                                            pow(cos(N(1)), N(-1))})})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 x-factor] x*sec^3(x^2) on [0,1] publishes PV = (1/2)F_sec(1) ");
  // Scaled and shifted pure quadratics: 2*x*tan^3(x^2) has total scale 1;
  // x*tan^3(2x^2+1) has total scale 1/(2a)=1/4, u in [1,3].
  const IntegrationResult scaled =
      definite_pv(mul({N(2), X(), pow(tan(x2), N(3))}), N(0), N(1));
  const Expression scaled_expected = make_add({
      make_mul({rational(1, 2), pow(tan(N(1)), N(2))}),
      make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})});
  check(status_is(scaled, IntegrationStatus::PrincipalValueOnly) && scaled.resolved() &&
            equivalent(scaled.value, scaled_expected),
        "[L-DEC-FUT-05 x-factor] 2*x*tan^3(x^2) on [0,1] publishes PV = F(1) (scale/(2a)=1)");
  const Expression shifted = make_add({mul({N(2), x2}), N(1)});
  check(status_is(definite_pv(mul({X(), pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 x-factor] x*tan^3(2x^2+1) on [0,1] publishes PV (a=2, b=1)");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({X(), pow(sin(x2), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 x-factor] x*csc^3(x^2) on [0,1]: pole at u=0 on the boundary "
        "stays Divergent");
  // Refusals / default channel.
  const Expression lin = make_add({x2, X()});
  const IntegrationResult lin_r = definite_pv(mul({X(), pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 x-factor] x*tan^3(x^2+x) stays a named refusal (linear term: "
        "du/dx=2x+1, x does not cancel the Jacobian)");
  const IntegrationResult even_r =
      definite_pv(mul({X(), pow(tan(x2), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 x-factor] x*tan^2(x^2) (even order) stays a named refusal");
  // Monotonic on the negative branch too: [-1,0] publishes, and a<0
  // (x*tan^3(-x^2), u in [0,-1]) closes with total scale 1/(2a)=-1/2.
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 x-factor] x*tan^3(x^2) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({X(), pow(tan(mul({N(-1), x2})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 x-factor] x*tan^3(-x^2) on [0,1] publishes PV (a=-1)");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 x-factor] x*tan^3(x^2) without the PV flag stays Unevaluated/"
        "NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 x-factor products] x * face1(a*x^2+b) * face2(a*x^2+b)
// (and >2 faces) closes by the SAME Jacobian cancellation as the single
// face: du = 2a*x*dx, so x*dx = du/(2a) and the remaining product is an
// ordinary >2-face / net-exponent problem in u (pv_transcendental_product),
// published only when that u-space reduction closes. Hand value for
// x*tan^2(x^2)*sec(x^2) on [0,1]: (1/2)*F(1) with F(u) = (1/2)sec(u)tan(u)
// - (1/2)log|(1+sin u)/cos u| the tan^2*sec antiderivative, i.e.
// (1/4)sec(1)tan(1) - (1/4)log|(1+sin 1)/cos 1|; H(x) = (1/2)F(x^2) is
// verified by differentiation below. Different arguments (sec(2x^2))
// do not share a u, so no cancellation delegates and the shape stays a
// named refusal; even net order keeps the true Divergent verdict.
void test_dec_fut05_pv_x_factor_product() {
  const Expression x2 = make_pow(X(), N(2));
  const Expression integrand =
      mul({X(), pow(tan(x2), N(2)), pow(cos(x2), N(-1))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2)*sec(x^2) on [0,1] with PV "
        "publishes PrincipalValueOnly (Jacobian cancellation, product in u)");
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const Expression expected = make_add({
      make_mul({rational(1, 4), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 4),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 x-factor product] PV(x*tan^2(x^2)*sec(x^2)) on [0,1] "
        "= (1/4)sec(1)tan(1) - (1/4)log|(1+sin 1)/cos 1| = (1/2)F(1)");
  // Independent verification by differentiation of the u-space
  // antiderivative F(u) = (1/2)sec(u)tan(u) - (1/2)log|body(u)|:
  // H(x) = (1/2)F(x^2), so dH/dx = x*F'(x^2) by the chain rule -- the
  // x factor is exactly the Jacobian cancellation. differentiate()
  // returns the raw sin/cos quotient form (sec' = sin*cos^-2,
  // body' = 1 + (1+sin)*sin*cos^-2), so the direct form below is
  // written in that raw style.
  const Expression f_u = make_add({
      make_mul({rational(1, 2), pow(cos(X()), N(-1)), tan(X())}),
      make_mul({rational(-1, 2),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(X())})})})});
  const Expression body_prime_u = make_add({
      N(1),
      make_mul({make_add({N(1), sin(X())}), sin(X()), pow(cos(X()), N(-2))})});
  const Expression direct_u = make_add({
      make_mul({rational(1, 2), sin(X()), pow(cos(X()), N(-2)), tan(X())}),
      make_mul({rational(1, 2), pow(cos(X()), N(-1)), pow(cos(X()), N(-2))}),
      make_mul({rational(-1, 2),
                make_mul({body_prime_u, pow(body(X()), N(-1))})})});
  check(equivalent(differentiate(f_u, X()), direct_u),
        "[L-DEC-FUT-05 x-factor product] d/du F(u) = (1/2)(sin*cos^-2*tan "
        "+ cos^-3) - (1/2)*body'/body (verified by differentiation; "
        "dH/dx = x*F'(x^2) gives x*tan^2*sec)");
  // Pole interior in u on [0,2]: u in [0,4] contains pi/2; same F-difference.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 4), pow(cos(N(4)), N(-1)), tan(N(4))}),
      make_mul({rational(-1, 4),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(4))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2)*sec(x^2) on [0,2] "
        "(pole pi/2 in u) publishes PV = (1/2)F(4)");
  // Rational scale: 2*x*tan^2*sec has total scale 2/(2a) = 1, value F(1).
  const IntegrationResult scaled =
      definite_pv(mul({N(2), X(), pow(tan(x2), N(2)), pow(cos(x2), N(-1))}), N(0), N(1));
  const Expression scaled_expected = make_add({
      make_mul({rational(1, 2), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 2),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(scaled, IntegrationStatus::PrincipalValueOnly) && scaled.resolved() &&
            equivalent(scaled.value, scaled_expected),
        "[L-DEC-FUT-05 x-factor product] 2*x*tan^2(x^2)*sec(x^2) on [0,1] "
        "publishes PV = F(1) (scale/(2a)=1)");
  // Shifted quadratic 2x^2+1: total scale 1/(2a)=1/4, u in [1,3].
  const Expression shifted = make_add({mul({N(2), x2}), N(1)});
  check(status_is(definite_pv(mul({X(), pow(tan(shifted), N(2)), pow(cos(shifted), N(-1))}),
                              N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(2x^2+1)*sec(2x^2+1) on [0,1] "
        "publishes PV (a=2, b=1)");
  // sin^2*sec net (2,-1) in u: (1/2)F(1) with F = log|body| - sin(u).
  const IntegrationResult sin_sec = definite_pv(
      mul({X(), pow(sin(x2), N(2)), pow(cos(x2), N(-1))}), N(0), N(1));
  const Expression sin_sec_expected = make_add({
      make_mul({rational(1, 2),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})}),
      make_mul({rational(-1, 2), sin(N(1))})});
  check(status_is(sin_sec, IntegrationStatus::PrincipalValueOnly) && sin_sec.resolved() &&
            equivalent(sin_sec.value, sin_sec_expected),
        "[L-DEC-FUT-05 x-factor product] x*sin^2(x^2)*sec(x^2) on [0,1] "
        "publishes PV = (1/2)log|body(1)| - (1/2)sin(1)");
  // >2 faces: net (1,-3) for tan^2*sec*csc in u.
  check(status_is(definite_pv(mul({X(), pow(tan(x2), N(2)), pow(cos(x2), N(-1)),
                                   pow(sin(x2), N(-1))}),
                              N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2)*sec(x^2)*csc(x^2) on [0,1] "
        "publishes PV (>2 faces, net sin*cos^-3 in u)");
  // Different arguments: no common u, so no delegation -- named refusal.
  const IntegrationResult mismatched = definite_pv(
      mul({X(), pow(tan(x2), N(2)), pow(cos(mul({N(2), x2})), N(-1))}), N(0), N(1));
  check(mismatched.status == IntegrationStatus::Unevaluated &&
            mismatched.failure == FailureKind::NotSupported && !mismatched.resolved(),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2)*sec(2x^2): different "
        "arguments stay a named refusal");
  // Even net order: falls through (no u-space delegation -- the net
  // parity gate only delegates odd nets) and stays a named refusal, not
  // a published value; the generic gate cannot prove the non-affine
  // lattice hit to claim Divergent, same as the bare-quadratic slices.
  const IntegrationResult even_net = definite_pv(
      mul({X(), pow(tan(x2), N(2)), pow(cos(x2), N(-2))}), N(0), N(2));
  check(even_net.status == IntegrationStatus::Unevaluated &&
            even_net.failure == FailureKind::NotSupported && !even_net.resolved(),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2)*sec^2(x^2) on [0,2] "
        "(even net order) stays a named refusal, no value published");
  // Linear term breaks du = 2a*x*dx: named refusal.
  const Expression lin = make_add({x2, X()});
  const IntegrationResult lin_r = definite_pv(
      mul({X(), pow(tan(lin), N(2)), pow(cos(lin), N(-1))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2+x)*sec(x^2+x) stays a "
        "named refusal (linear term: du/dx = 2x+1)");
  // Default channel untouched: no PV publication without the flag.
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 x-factor product] x*tan^2(x^2)*sec(x^2) without the PV "
        "flag stays Unevaluated/NotSupported");
}

// [L-DEC-FUT-05 cubic] Single faces on a cubic argument never close by
// the u-substitution. Completing the cube (shift y = x + c2/(3a), where
// c2 is the x^2 coefficient) depresses a*x^3+c2*x^2+c1*x+b to
// a*y^3 + p*y + q; the Jacobian du/dy = 3a*y^2 + p is non-constant for
// every a != 0 (for the pure a*x^3+b case p = 0 and dx/du is the
// fractional power (1/(3a))*((u-b)/a)^(-2/3)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (3a*y^2+p)^-2 terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a cubic argument
// stays a named NotSupported refusal under PV -- no F(hi)-F(lo) value
// in x is licensed. Even orders fall through the odd-only slice and
// stay a named refusal (the generic gate cannot prove the cubic lattice
// hit to claim Divergent).
void test_dec_fut05_pv_cubic_no_close() {
  const Expression x3 = make_pow(X(), N(3));
  const IntegrationResult tan3_x3 = definite_pv(pow(tan(x3), N(3)), N(0), N(1));
  check(tan3_x3.status == IntegrationStatus::Unevaluated &&
            tan3_x3.failure == FailureKind::NotSupported && !tan3_x3.resolved(),
        "[L-DEC-FUT-05 cubic] tan^3(x^3) on [0,1]: substitution u=x^3 does not "
        "close (dx/du = (1/3)*u^(-2/3), fractional power) => named refusal, no value");
  const IntegrationResult tan_x3 = definite_pv(tan(x3), N(0), N(2));
  check(tan_x3.status == IntegrationStatus::Unevaluated &&
            tan_x3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 cubic] tan(x^3) on [0,2] (pole pi/2 in u) stays a named refusal");
  const Expression shifted = make_add({mul({N(2), x3}), N(1)});
  check(definite_pv(pow(cos(shifted), N(-3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(cos(shifted), N(-3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 cubic] sec^3(2x^3+1) on [0,1] stays a named refusal");
  const Expression csc_arg = make_add({x3, N(1)});
  check(definite_pv(pow(sin(csc_arg), N(-3)), rational(1, 2), N(4)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(sin(csc_arg), N(-3)), rational(1, 2), N(4)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 cubic] csc^3(x^3+1) on [1/2,4] stays a named refusal");
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x3), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 cubic] 2*tan^3(x^3) on [0,1] stays a named refusal");
  // General cubic: completing the cube depresses x^3+x to x^3+x (p=1);
  // Jacobian 3x^2+1 is still non-constant, so no closure either.
  const Expression general = make_add({x3, X()});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 cubic] tan^3(x^3+x) on [0,1] stays a named refusal "
        "(completing the cube: Jacobian 3x^2+1, non-constant)");
  // Even order falls through the (odd-only) cubic slice and stays a
  // named refusal: the generic gate cannot prove the cubic lattice
  // hit to claim Divergent, same as the bare-quadratic slices.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x3), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 cubic] tan^2(x^3) on [0,2] stays a named refusal (even order)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 =
      definite(pow(tan(x3), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 cubic] tan^3(x^3) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 quartic] Single faces on an even quartic argument
// a*x^4+c*x^2+b never close by the u-substitution. Setting y=x^2 and
// completing the square in y gives u = a*z^2+b' with z = y+c/(2a);
// inverting the two square roots (z = ((u-b')/a)^(1/2), then
// x = (z-c/(2a))^(1/2)) leaves dx/du a nested fractional power of u
// -- (u-b)^(-3/4) for the pure a*x^4+b case -- not a rational
// function of u and not constant, so the face recurrences (rational
// in sin/cos of u) cannot absorb the (u-const)^(-3/2) terms that
// differentiating an F(u) candidate introduces. Hence every
// odd-order single face on such an argument stays a named
// NotSupported refusal under PV -- no F(hi)-F(lo) value in x is
// licensed. Even orders and products fall through the odd-only,
// single-face slice and stay named refusals (the generic gate
// cannot prove the quartic lattice hit to claim Divergent).
void test_dec_fut05_pv_quartic_no_close() {
  const Expression x4 = make_pow(X(), N(4));
  const IntegrationResult tan3_x4 = definite_pv(pow(tan(x4), N(3)), N(0), N(1));
  check(tan3_x4.status == IntegrationStatus::Unevaluated &&
            tan3_x4.failure == FailureKind::NotSupported && !tan3_x4.resolved(),
        "[L-DEC-FUT-05 quartic] tan^3(x^4) on [0,1] stays a named refusal "
        "(dx/du = (1/4)*((u)/1)^(-3/4) fractional power, substitution does not close)");
  // sec^3(x^4+1): u in [1,2] on [0,1] contains pi/2 in u.
  const Expression sec_arg = make_add({x4, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported && !sec3.resolved(),
        "[L-DEC-FUT-05 quartic] sec^3(x^4+1) on [0,1] stays a named refusal");
  // Shifted pure quartic 2x^4+1, bare order 1.
  const Expression shifted = make_add({mul({N(2), x4}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] tan(2x^4+1) on [0,1] stays a named refusal");
  // Biquadratic a*x^4+c*x^2+b: x^4+x^2 (c=1, b=0) and 2x^4+3x^2+1.
  const Expression biquad = make_add({x4, make_pow(X(), N(2))});
  check(definite_pv(pow(tan(biquad), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(biquad), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] tan^3(x^4+x^2) on [0,1] stays a named refusal "
        "(completing the square in y=x^2 still leaves a nested fractional power)");
  const Expression biquad_full =
      make_add({mul({N(2), x4}), mul({N(3), make_pow(X(), N(2))}), N(1)});
  check(definite_pv(pow(tan(biquad_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(biquad_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] tan^3(2x^4+3x^2+1) on [0,1] stays a named refusal");
  // csc^3 on x^4+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] csc^3(x^4+1) on [1/2,4] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x4), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] tan^129(x^4) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x4), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] 2*tan^3(x^4) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) quartic slice and stays a
  // named refusal: the generic gate cannot prove the quartic lattice
  // hit to claim Divergent, same as the cubic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x4), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 quartic] tan^2(x^4) on [0,2] stays a named refusal (even order)");
  // Products on a quartic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x4), N(2)), pow(cos(x4), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 quartic] tan^2(x^4)*sec(x^4) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x4), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic] tan^3(x^4) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 quintic] Single faces on a quintic argument never close
// by the u-substitution. Completing the fifth power (shift
// y = x + c/(5a), where c is the x^4 coefficient) depresses
// a*x^5+c*x^4+d*x^3+e*x^2+f*x+b to a*y^5+p*y^3+q*y^2+r*y+s; the
// Jacobian du/dy = 5a*y^4+3p*y^2+2q*y+r is non-constant for every
// a != 0 (for pure a*x^5+b, dx/du = (1/(5a))*((u-b)/a)^(-4/5)), so
// after substitution the integrand is face^n(u) times a
// non-rational function of u and the face recurrences (rational in
// sin/cos of u) cannot absorb the (u-b)^(-9/5) terms that
// differentiating an F(u)-candidate introduces. Hence every
// odd-order single face on a quintic argument stays a named
// NotSupported refusal under PV -- no F(hi)-F(lo) value in x is
// licensed. Even orders and products fall through the odd-only,
// single-face slice and stay named refusals (the generic gate
// cannot prove the quintic lattice hit to claim Divergent).
void test_dec_fut05_pv_quintic_no_close() {
  const Expression x5 = make_pow(X(), N(5));
  const IntegrationResult tan3_x5 = definite_pv(pow(tan(x5), N(3)), N(0), N(1));
  check(tan3_x5.status == IntegrationStatus::Unevaluated &&
            tan3_x5.failure == FailureKind::NotSupported && !tan3_x5.resolved(),
        "[L-DEC-FUT-05 quintic] tan^3(x^5) on [0,1] stays a named refusal "
        "(dx/du = (1/5)*u^(-4/5), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x5, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] tan^3(x^5+1) on [0,1] stays a named refusal");
  // Shifted pure quintic 2x^5+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x5}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] tan(2x^5+1) on [0,1] stays a named refusal");
  // sec^3 on x^5+1.
  const Expression sec_arg = make_add({x5, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] sec^3(x^5+1) on [0,1] stays a named refusal");
  // csc^3 on x^5+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] csc^3(x^5+1) on [1/2,4] stays a named refusal");
  // General quintic: completing the fifth power shifts x^5+x^4 by
  // y = x + 1/5, leaving Jacobian 5y^4+... still non-constant.
  const Expression general = make_add({x5, make_pow(X(), N(4))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] tan^3(x^5+x^4) on [0,1] stays a named refusal "
        "(completing the fifth power: shift y=x+1/5, Jacobian still non-constant)");
  const Expression general_full = make_add({x5, make_pow(X(), N(4)), make_pow(X(), N(2)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] tan^3(x^5+x^4+x^2+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x5), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] tan^129(x^5) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x5), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] 2*tan^3(x^5) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) quintic slice and stays a
  // named refusal: the generic gate cannot prove the quintic lattice
  // hit to claim Divergent, same as the quartic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x5), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 quintic] tan^2(x^5) on [0,2] stays a named refusal (even order)");
  // Products on a quintic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x5), N(2)), pow(cos(x5), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 quintic] tan^2(x^5)*sec(x^5) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x5), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic] tan^3(x^5) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 quartic x-factor] x*face(a*x^4+b) does NOT close,
// unlike x*face(a*x^2+b): du = 4a*x^3*dx, so the prefactor x leaves
// x/(4a*x^3) = (1/(4a))*((u-b)/a)^(-1/2) -- a non-constant
// fractional power of u, the same obstruction as the bare quadratic
// face. The naive u-substitution candidate H0(x) = F(x^4)/4
// (F(u) = tan^2(u)/2 + log|cos u|) is verified by differentiation
// below to differentiate to x^3*tan^3(x^4), NOT x*tan^3(x^4): the
// Jacobian leaves an extra x^2. Hence x*tan^3(x^4) on [0,1] stays a
// named refusal under PV (it does not publish). The biquadratic
// x*face(a*x^4+c*x^2+b) is worse (x*dx/du = 1/(4a*x^2+2c), a nested
// square root in u). The x^3 prefactor would cancel du for the pure
// case but is a different shape and stays outside this slice.
void test_dec_fut05_pv_quartic_x_factor_no_close() {
  const Expression x4 = make_pow(X(), N(4));
  const Expression integrand = mul({X(), pow(tan(x4), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(r.status == IntegrationStatus::Unevaluated &&
            r.failure == FailureKind::NotSupported && !r.resolved(),
        "[L-DEC-FUT-05 quartic x-factor] x*tan^3(x^4) on [0,1] stays a named refusal "
        "(du=4a*x^3*dx: x does not cancel the Jacobian, (u-b)^(-1/2) remains)");
  // Differentiation verification of the obstruction: H0(x) = F(x^4)/4
  // differentiates to x^3*tan(x^4)*sec^2(x^4) - x^3*tan(x^4), i.e. to
  // x^3*tan^3(x^4) in direct form -- an extra x^2 versus the integrand.
  const Expression h0 = make_add({
      make_mul({rational(1, 8), pow(tan(x4), N(2))}),
      make_mul({rational(1, 4),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x4)})})})});
  const Expression direct_x3 = make_add({
      mul({pow(X(), N(3)), tan(x4), pow(cos(x4), N(-2))}),
      mul({N(-1), pow(X(), N(3)), tan(x4)})});
  check(equivalent(differentiate(h0, X()), direct_x3),
        "[L-DEC-FUT-05 quartic x-factor] d/dx[F(x^4)/4] = "
        "x^3*tan(x^4)*sec^2(x^4) - x^3*tan(x^4) (verified by differentiation: "
        "naive candidate gives x^3, not x, so x*tan^3(x^4) does not close)");
  check(!equivalent(differentiate(h0, X()), integrand),
        "[L-DEC-FUT-05 quartic x-factor] d/dx[F(x^4)/4] is not x*tan^3(x^4) "
        "(Jacobian leaves an extra x^2)");
  // sec analogue on the pure quartic.
  const IntegrationResult sec_r = definite_pv(mul({X(), pow(cos(x4), N(-3))}), N(0), N(1));
  check(sec_r.status == IntegrationStatus::Unevaluated &&
            sec_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x-factor] x*sec^3(x^4) on [0,1] stays a named refusal");
  // Biquadratic argument: du/dx = x*(4x^2+2), x/(du/dx) = 1/(4x^2+2).
  const Expression biquad = make_add({x4, make_pow(X(), N(2))});
  const IntegrationResult biquad_r =
      definite_pv(mul({X(), pow(tan(biquad), N(3))}), N(0), N(1));
  check(biquad_r.status == IntegrationStatus::Unevaluated &&
            biquad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x-factor] x*tan^3(x^4+x^2) on [0,1] stays a "
        "named refusal (du/dx = x*(4x^2+2), x does not cancel the Jacobian)");
  // Product on the same quartic argument: odd net, still no closure.
  const IntegrationResult product_r = definite_pv(
      mul({X(), pow(tan(x4), N(2)), pow(cos(x4), N(-1))}), N(0), N(1));
  check(product_r.status == IntegrationStatus::Unevaluated &&
            product_r.failure == FailureKind::NotSupported && !product_r.resolved(),
        "[L-DEC-FUT-05 quartic x-factor] x*tan^2(x^4)*sec(x^4) on [0,1] "
        "stays a named refusal (odd net, but x leaves (u-b)^(-1/2))");
  // Shifted pure quartic 2x^4+1 and a rational scale: same obstruction.
  const Expression shifted = make_add({mul({N(2), x4}), N(1)});
  check(definite_pv(mul({X(), pow(tan(shifted), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({X(), pow(tan(shifted), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x-factor] x*tan^3(2x^4+1) on [0,1] stays a named refusal");
  const IntegrationResult scaled_r =
      definite_pv(mul({N(2), X(), pow(tan(x4), N(3))}), N(0), N(1));
  check(scaled_r.status == IntegrationStatus::Unevaluated &&
            scaled_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x-factor] 2*x*tan^3(x^4) on [0,1] stays a named refusal");
  // Pole interior in u on [0,2] (u in [0,16] contains pi/2): still refusal.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  check(pole_r.status == IntegrationStatus::Unevaluated &&
            pole_r.failure == FailureKind::NotSupported && !pole_r.resolved(),
        "[L-DEC-FUT-05 quartic x-factor] x*tan^3(x^4) on [0,2] (pole pi/2 in u) "
        "stays a named refusal");
  // Even order falls through the (odd-net-only) x-factor slice.
  const IntegrationResult even_r =
      definite_pv(mul({X(), pow(tan(x4), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x-factor] x*tan^2(x^4) (even order) stays a named refusal");
  // Default channel untouched: no PV publication without the flag.
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 quartic x-factor] x*tan^3(x^4) without the PV flag "
        "stays Unevaluated/NotSupported");
}

// [L-DEC-FUT-05 quartic x^3-factor cancellation] x^3*face(a*x^4+b)
// closes where x*face(a*x^4+b) does not: du = 4a*x^3*dx, so the
// prefactor x^3 cancels the Jacobian exactly (x^3*dx = du/(4a)) and
// the integral is (scale/(4a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^3*tan^3(x^4) on
// [0,1] (u in [0,1], no pole) the value is (1/4)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/8 + (1/4)log|cos 1|;
// the antiderivative H(x) = F(x^4)/4 is verified by differentiation
// below (dH/dx = x^3*tan(x^4)*sec^2(x^4) - x^3*tan(x^4), the
// x^3 analogue of the x*tan^3(x^2) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/4 scale. Even net
// order, straddling intervals, any lower-degree term in the quartic
// (du/dx != 4a*x^3), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_quartic_x3_factor_cancellation() {
  const Expression x4 = make_pow(X(), N(4));
  const Expression x3 = make_pow(X(), N(3));
  const Expression integrand = mul({x3, pow(tan(x4), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=4x^3*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 8), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 4),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 quartic x^3-factor] PV(x^3*tan^3(x^4)) on [0,1] = tan^2(1)/8 + "
        "(1/4)log|cos 1| (hand value (1/4)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^4)/4.
  const Expression h = make_add({
      make_mul({rational(1, 8), pow(tan(x4), N(2))}),
      make_mul({rational(1, 4),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x4)})})})});
  const Expression direct = make_add({
      mul({pow(X(), N(3)), tan(x4), pow(cos(x4), N(-2))}),
      mul({N(-1), pow(X(), N(3)), tan(x4)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 quartic x^3-factor] d/dx[F(x^4)/4] = "
        "x^3*tan(x^4)*sec^2(x^4) - x^3*tan(x^4) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,16] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 8), pow(tan(N(16)), N(2))}),
      make_mul({rational(1, 4),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(16))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/4)F(16)");
  // sec analogue on [0,1]: value (1/4)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x3, pow(cos(x4), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 8), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 8),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*sec^3(x^4) on [0,1] publishes PV = (1/4)F_sec(1)");
  // Product analogue: x^3*tan^2(x^4)*sec(x^4) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x3, pow(tan(x4), N(2)), pow(cos(x4), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 8), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 8),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^2(x^4)*sec(x^4) on [0,1] "
        "publishes PV = (1/4)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure quartics.
  check(status_is(definite_pv(mul({N(2), x3, pow(tan(x4), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quartic x^3-factor] 2*x^3*tan^3(x^4) on [0,1] publishes PV (scale/(4a)=1/2)");
  const Expression shifted = make_add({mul({N(2), x4}), N(1)});
  check(status_is(definite_pv(mul({x3, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(2x^4+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x3, pow(tan(mul({N(-1), x4})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(-x^4) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), pow(tan(x4), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quartic x^3-factor] x*x*x*tan^3(x^4) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x3, pow(tan(x4), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^129(x^4) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x3, pow(sin(x4), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*csc^3(x^4) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x3, pow(tan(x4), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^2(x^4) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x3, pow(tan(x4), N(2)), pow(cos(x4), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^2(x^4)*sec^2(x^4) (even net) "
        "stays a named refusal");
  const IntegrationResult x2_r =
      definite_pv(mul({make_pow(X(), N(2)), pow(tan(x4), N(3))}), N(0), N(1));
  check(x2_r.status == IntegrationStatus::Unevaluated &&
            x2_r.failure == FailureKind::NotSupported && !x2_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^2*tan^3(x^4) (prefactor != x^3) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x4, X()});
  const IntegrationResult lin_r = definite_pv(mul({x3, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4+x) stays a named refusal "
        "(linear term: du/dx=4x^3+1, x^3 does not cancel the Jacobian)");
  const Expression biquad = make_add({x4, make_pow(X(), N(2))});
  check(definite_pv(mul({x3, pow(tan(biquad), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x3, pow(tan(biquad), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4+x^2) stays a named refusal "
        "(x^2 term: du/dx=4x^3+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x3, pow(tan(x4), N(2)), pow(cos(mul({N(2), x4})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^2(x^4)*sec(2x^4): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x3, pow(tan(x4), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^257(x^4) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 quartic x^3-factor] x^3*tan^3(x^4) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 quintic x^4-factor cancellation] x^4*face(a*x^5+b)
// closes where the bare quintic face does not: du = 5a*x^4*dx, so the
// prefactor x^4 cancels the Jacobian exactly (x^4*dx = du/(5a)) and
// the integral is (scale/(5a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^4*tan^3(x^5) on
// [0,1] (u in [0,1], no pole) the value is (1/5)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/10 + (1/5)log|cos 1|;
// the antiderivative H(x) = F(x^5)/5 is verified by differentiation
// below (dH/dx = x^4*tan(x^5)*sec^2(x^5) - x^4*tan(x^5), the x^4
// analogue of the x^3*tan^3(x^4) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/5 scale. Even net
// order, straddling intervals, any lower-degree term in the quintic
// (du/dx != 5a*x^4), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_quintic_x4_factor_cancellation() {
  const Expression x5 = make_pow(X(), N(5));
  const Expression x4 = make_pow(X(), N(4));
  const Expression integrand = mul({x4, pow(tan(x5), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=5x^4*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 10), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 5),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 quintic x^4-factor] PV(x^4*tan^3(x^5)) on [0,1] = tan^2(1)/10 + "
        "(1/5)log|cos 1| (hand value (1/5)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^5)/5.
  const Expression h = make_add({
      make_mul({rational(1, 10), pow(tan(x5), N(2))}),
      make_mul({rational(1, 5),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x5)})})})});
  const Expression direct = make_add({
      mul({x4, tan(x5), pow(cos(x5), N(-2))}),
      mul({N(-1), x4, tan(x5)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 quintic x^4-factor] d/dx[F(x^5)/5] = "
        "x^4*tan(x^5)*sec^2(x^5) - x^4*tan(x^5) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,32] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 10), pow(tan(N(32)), N(2))}),
      make_mul({rational(1, 5),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(32))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/5)F(32)");
  // sec analogue on [0,1]: value (1/5)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x4, pow(cos(x5), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 10), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 10),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*sec^3(x^5) on [0,1] publishes PV = (1/5)F_sec(1)");
  // Product analogue: x^4*tan^2(x^5)*sec(x^5) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x4, pow(tan(x5), N(2)), pow(cos(x5), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 10), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 10),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^2(x^5)*sec(x^5) on [0,1] "
        "publishes PV = (1/5)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure quintics.
  check(status_is(definite_pv(mul({N(2), x4, pow(tan(x5), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quintic x^4-factor] 2*x^4*tan^3(x^5) on [0,1] publishes PV (scale/(5a)=2/5)");
  const Expression shifted = make_add({mul({N(2), x5}), N(1)});
  check(status_is(definite_pv(mul({x4, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(2x^5+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x4, pow(tan(mul({N(-1), x5})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(-x^5) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), pow(tan(x5), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quintic x^4-factor] x*x*x*x*tan^3(x^5) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x4, pow(tan(x5), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^129(x^5) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x4, pow(sin(x5), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*csc^3(x^5) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x4, pow(tan(x5), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^2(x^5) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x4, pow(tan(x5), N(2)), pow(cos(x5), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^2(x^5)*sec^2(x^5) (even net) "
        "stays a named refusal");
  const IntegrationResult x3_r =
      definite_pv(mul({make_pow(X(), N(3)), pow(tan(x5), N(3))}), N(0), N(1));
  check(x3_r.status == IntegrationStatus::Unevaluated &&
            x3_r.failure == FailureKind::NotSupported && !x3_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^3*tan^3(x^5) (prefactor != x^4) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x5, X()});
  const IntegrationResult lin_r = definite_pv(mul({x4, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5+x) stays a named refusal "
        "(linear term: du/dx=5x^4+1, x^4 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x5, make_pow(X(), N(2))});
  check(definite_pv(mul({x4, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x4, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5+x^2) stays a named refusal "
        "(x^2 term: du/dx=5x^4+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x4, pow(tan(x5), N(2)), pow(cos(mul({N(2), x5})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^2(x^5)*sec(2x^5): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x4, pow(tan(x5), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^257(x^5) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 quintic x^4-factor] x^4*tan^3(x^5) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 sextic] Single faces on a sextic argument never close
// by the u-substitution. Completing the sixth power (shift
// y = x + c/(6a), where c is the x^5 coefficient) depresses
// a*x^6+c*x^5+d*x^4+e*x^3+f*x^2+g*x+b to a*y^6+p*y^4+q*y^3+r*y^2+s*y+t;
// the Jacobian du/dy = 6a*y^5+4p*y^3+3q*y^2+2r*y+s is non-constant for
// every a != 0 (for pure a*x^6+b, dx/du = (1/(6a))*((u-b)/a)^(-5/6)),
// so after substitution the integrand is face^n(u) times a
// non-rational function of u and the face recurrences (rational in
// sin/cos of u) cannot absorb the (u-b)^(-11/6) terms that
// differentiating an F(u)-candidate introduces. Hence every odd-order
// single face on a sextic argument stays a named NotSupported refusal
// under PV -- no F(hi)-F(lo) value in x is licensed. Even orders and
// products fall through the odd-only, single-face slice and stay
// named refusals (the generic gate cannot prove the sextic lattice
// hit to claim Divergent).
void test_dec_fut05_pv_sextic_no_close() {
  const Expression x6 = make_pow(X(), N(6));
  const IntegrationResult tan3_x6 = definite_pv(pow(tan(x6), N(3)), N(0), N(1));
  check(tan3_x6.status == IntegrationStatus::Unevaluated &&
            tan3_x6.failure == FailureKind::NotSupported && !tan3_x6.resolved(),
        "[L-DEC-FUT-05 sextic] tan^3(x^6) on [0,1] stays a named refusal "
        "(dx/du = (1/6)*u^(-5/6), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x6, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] tan^3(x^6+1) on [0,1] stays a named refusal");
  // Shifted pure sextic 2x^6+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x6}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] tan(2x^6+1) on [0,1] stays a named refusal");
  // sec^3 on x^6+1.
  const Expression sec_arg = make_add({x6, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] sec^3(x^6+1) on [0,1] stays a named refusal");
  // csc^3 on x^6+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] csc^3(x^6+1) on [1/2,4] stays a named refusal");
  // General sextic: completing the sixth power shifts x^6+x^5 by
  // y = x + 1/6, leaving Jacobian 6y^5+... still non-constant.
  const Expression general = make_add({x6, make_pow(X(), N(5))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] tan^3(x^6+x^5) on [0,1] stays a named refusal "
        "(completing the sixth power: shift y=x+1/6, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x6, make_pow(X(), N(5)), make_pow(X(), N(4)), make_pow(X(), N(2)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] tan^3(x^6+x^5+x^4+x^2+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x6), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] tan^129(x^6) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x6), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] 2*tan^3(x^6) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) sextic slice and stays a
  // named refusal: the generic gate cannot prove the sextic lattice
  // hit to claim Divergent, same as the quintic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x6), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 sextic] tan^2(x^6) on [0,2] stays a named refusal (even order)");
  // Products on a sextic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x6), N(2)), pow(cos(x6), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 sextic] tan^2(x^6)*sec(x^6) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x6), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic] tan^3(x^6) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 sextic x^5-factor cancellation] x^5*face(a*x^6+b)
// closes where the bare sextic face does not: du = 6a*x^5*dx, so the
// prefactor x^5 cancels the Jacobian exactly (x^5*dx = du/(6a)) and
// the integral is (scale/(6a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^5*tan^3(x^6) on
// [0,1] (u in [0,1], no pole) the value is (1/6)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/12 + (1/6)log|cos 1|;
// the antiderivative H(x) = F(x^6)/6 is verified by differentiation
// below (dH/dx = x^5*tan(x^6)*sec^2(x^6) - x^5*tan(x^6), the x^5
// analogue of the x^4*tan^3(x^5) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/6 scale. Even net
// order, straddling intervals, any lower-degree term in the sextic
// (du/dx != 6a*x^5), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_sextic_x5_factor_cancellation() {
  const Expression x6 = make_pow(X(), N(6));
  const Expression x5 = make_pow(X(), N(5));
  const Expression integrand = mul({x5, pow(tan(x6), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=6x^5*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 12), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 6),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 sextic x^5-factor] PV(x^5*tan^3(x^6)) on [0,1] = tan^2(1)/12 + "
        "(1/6)log|cos 1| (hand value (1/6)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^6)/6.
  const Expression h = make_add({
      make_mul({rational(1, 12), pow(tan(x6), N(2))}),
      make_mul({rational(1, 6),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x6)})})})});
  const Expression direct = make_add({
      mul({x5, tan(x6), pow(cos(x6), N(-2))}),
      mul({N(-1), x5, tan(x6)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 sextic x^5-factor] d/dx[F(x^6)/6] = "
        "x^5*tan(x^6)*sec^2(x^6) - x^5*tan(x^6) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,64] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 12), pow(tan(N(64)), N(2))}),
      make_mul({rational(1, 6),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(64))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/6)F(64)");
  // sec analogue on [0,1]: value (1/6)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x5, pow(cos(x6), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 12), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 12),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*sec^3(x^6) on [0,1] publishes PV = (1/6)F_sec(1)");
  // Product analogue: x^5*tan^2(x^6)*sec(x^6) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x5, pow(tan(x6), N(2)), pow(cos(x6), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 12), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 12),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^2(x^6)*sec(x^6) on [0,1] "
        "publishes PV = (1/6)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure sextics.
  check(status_is(definite_pv(mul({N(2), x5, pow(tan(x6), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 sextic x^5-factor] 2*x^5*tan^3(x^6) on [0,1] publishes PV (scale/(6a)=1/3)");
  const Expression shifted = make_add({mul({N(2), x6}), N(1)});
  check(status_is(definite_pv(mul({x5, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(2x^6+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x5, pow(tan(mul({N(-1), x6})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(-x^6) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), pow(tan(x6), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 sextic x^5-factor] x*x*x*x*x*tan^3(x^6) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x5, pow(tan(x6), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^129(x^6) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x5, pow(sin(x6), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*csc^3(x^6) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x5, pow(tan(x6), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^2(x^6) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x5, pow(tan(x6), N(2)), pow(cos(x6), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^2(x^6)*sec^2(x^6) (even net) "
        "stays a named refusal");
  const IntegrationResult x4_r =
      definite_pv(mul({make_pow(X(), N(4)), pow(tan(x6), N(3))}), N(0), N(1));
  check(x4_r.status == IntegrationStatus::Unevaluated &&
            x4_r.failure == FailureKind::NotSupported && !x4_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^4*tan^3(x^6) (prefactor != x^5) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x6, X()});
  const IntegrationResult lin_r = definite_pv(mul({x5, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6+x) stays a named refusal "
        "(linear term: du/dx=6x^5+1, x^5 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x6, make_pow(X(), N(2))});
  check(definite_pv(mul({x5, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x5, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6+x^2) stays a named refusal "
        "(x^2 term: du/dx=6x^5+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x5, pow(tan(x6), N(2)), pow(cos(mul({N(2), x6})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^2(x^6)*sec(2x^6): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x5, pow(tan(x6), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^257(x^6) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 sextic x^5-factor] x^5*tan^3(x^6) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 septic] Single faces on a septic argument never close
// by the u-substitution. Completing the seventh power (shift
// y = x + c/(7a), where c is the x^6 coefficient) depresses
// a*x^7+c*x^6+d*x^5+e*x^4+f*x^3+g*x^2+h*x+b to
// a*y^7+p*y^5+q*y^4+r*y^3+s*y^2+t*y+v; the Jacobian
// du/dy = 7a*y^6+5p*y^4+4q*y^3+3r*y^2+2s*y+t is non-constant for
// every a != 0 (for pure a*x^7+b, dx/du = (1/(7a))*((u-b)/a)^(-6/7)),
// so after substitution the integrand is face^n(u) times a
// non-rational function of u and the face recurrences (rational in
// sin/cos of u) cannot absorb the (u-b)^(-13/7) terms that
// differentiating an F(u)-candidate introduces. Hence every odd-order
// single face on a septic argument stays a named NotSupported refusal
// under PV -- no F(hi)-F(lo) value in x is licensed. Even orders and
// products fall through the odd-only, single-face slice and stay
// named refusals (the generic gate cannot prove the septic lattice
// hit to claim Divergent).
void test_dec_fut05_pv_septic_no_close() {
  const Expression x7 = make_pow(X(), N(7));
  const IntegrationResult tan3_x7 = definite_pv(pow(tan(x7), N(3)), N(0), N(1));
  check(tan3_x7.status == IntegrationStatus::Unevaluated &&
            tan3_x7.failure == FailureKind::NotSupported && !tan3_x7.resolved(),
        "[L-DEC-FUT-05 septic] tan^3(x^7) on [0,1] stays a named refusal "
        "(dx/du = (1/7)*u^(-6/7), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x7, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] tan^3(x^7+1) on [0,1] stays a named refusal");
  // Shifted pure septic 2x^7+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x7}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] tan(2x^7+1) on [0,1] stays a named refusal");
  // sec^3 on x^7+1.
  const Expression sec_arg = make_add({x7, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] sec^3(x^7+1) on [0,1] stays a named refusal");
  // csc^3 on x^7+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] csc^3(x^7+1) on [1/2,4] stays a named refusal");
  // General septic: completing the seventh power shifts x^7+x^6 by
  // y = x + 1/7, leaving Jacobian 7y^6+... still non-constant.
  const Expression general = make_add({x7, make_pow(X(), N(6))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] tan^3(x^7+x^6) on [0,1] stays a named refusal "
        "(completing the seventh power: shift y=x+1/7, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x7, make_pow(X(), N(6)), make_pow(X(), N(5)), make_pow(X(), N(3)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] tan^3(x^7+x^6+x^5+x^3+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x7), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] tan^129(x^7) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x7), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] 2*tan^3(x^7) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) septic slice and stays a
  // named refusal: the generic gate cannot prove the septic lattice
  // hit to claim Divergent, same as the sextic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x7), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 septic] tan^2(x^7) on [0,2] stays a named refusal (even order)");
  // Products on a septic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x7), N(2)), pow(cos(x7), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 septic] tan^2(x^7)*sec(x^7) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x7), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic] tan^3(x^7) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 septic x^6-factor cancellation] x^6*face(a*x^7+b)
// closes where the bare septic face does not: du = 7a*x^6*dx, so the
// prefactor x^6 cancels the Jacobian exactly (x^6*dx = du/(7a)) and
// the integral is (scale/(7a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^6*tan^3(x^7) on
// [0,1] (u in [0,1], no pole) the value is (1/7)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/14 + (1/7)log|cos 1|;
// the antiderivative H(x) = F(x^7)/7 is verified by differentiation
// below (dH/dx = x^6*tan(x^7)*sec^2(x^7) - x^6*tan(x^7), the x^6
// analogue of the x^5*tan^3(x^6) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/7 scale. Even net
// order, straddling intervals, any lower-degree term in the septic
// (du/dx != 7a*x^6), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_septic_x6_factor_cancellation() {
  const Expression x7 = make_pow(X(), N(7));
  const Expression x6 = make_pow(X(), N(6));
  const Expression integrand = mul({x6, pow(tan(x7), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=7x^6*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 14), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 7),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 septic x^6-factor] PV(x^6*tan^3(x^7)) on [0,1] = tan^2(1)/14 + "
        "(1/7)log|cos 1| (hand value (1/7)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^7)/7.
  const Expression h = make_add({
      make_mul({rational(1, 14), pow(tan(x7), N(2))}),
      make_mul({rational(1, 7),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x7)})})})});
  const Expression direct = make_add({
      mul({x6, tan(x7), pow(cos(x7), N(-2))}),
      mul({N(-1), x6, tan(x7)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 septic x^6-factor] d/dx[F(x^7)/7] = "
        "x^6*tan(x^7)*sec^2(x^7) - x^6*tan(x^7) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,128] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 14), pow(tan(N(128)), N(2))}),
      make_mul({rational(1, 7),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(128))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/7)F(128)");
  // sec analogue on [0,1]: value (1/7)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x6, pow(cos(x7), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 14), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 14),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*sec^3(x^7) on [0,1] publishes PV = (1/7)F_sec(1)");
  // Product analogue: x^6*tan^2(x^7)*sec(x^7) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x6, pow(tan(x7), N(2)), pow(cos(x7), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 14), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 14),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^2(x^7)*sec(x^7) on [0,1] "
        "publishes PV = (1/7)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure septics.
  check(status_is(definite_pv(mul({N(2), x6, pow(tan(x7), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 septic x^6-factor] 2*x^6*tan^3(x^7) on [0,1] publishes PV (scale/(7a)=2/7)");
  const Expression shifted = make_add({mul({N(2), x7}), N(1)});
  check(status_is(definite_pv(mul({x6, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(2x^7+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x6, pow(tan(mul({N(-1), x7})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(-x^7) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), pow(tan(x7), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 septic x^6-factor] x*x*x*x*x*x*tan^3(x^7) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x6, pow(tan(x7), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^129(x^7) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x6, pow(sin(x7), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*csc^3(x^7) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x6, pow(tan(x7), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^2(x^7) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x6, pow(tan(x7), N(2)), pow(cos(x7), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^2(x^7)*sec^2(x^7) (even net) "
        "stays a named refusal");
  const IntegrationResult x5_r =
      definite_pv(mul({make_pow(X(), N(5)), pow(tan(x7), N(3))}), N(0), N(1));
  check(x5_r.status == IntegrationStatus::Unevaluated &&
            x5_r.failure == FailureKind::NotSupported && !x5_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^5*tan^3(x^7) (prefactor != x^6) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x7, X()});
  const IntegrationResult lin_r = definite_pv(mul({x6, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7+x) stays a named refusal "
        "(linear term: du/dx=7x^6+1, x^6 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x7, make_pow(X(), N(2))});
  check(definite_pv(mul({x6, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x6, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7+x^2) stays a named refusal "
        "(x^2 term: du/dx=7x^6+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x6, pow(tan(x7), N(2)), pow(cos(mul({N(2), x7})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^2(x^7)*sec(2x^7): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x6, pow(tan(x7), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^257(x^7) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 septic x^6-factor] x^6*tan^3(x^7) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 octic] Single faces on an octic argument never close
// by the u-substitution. Completing the eighth power (shift
// y = x + c/(8a), where c is the x^7 coefficient) depresses
// a*x^8+c*x^7+d*x^6+e*x^5+f*x^4+g*x^3+h*x^2+k*x+b to
// a*y^8+p*y^6+q*y^5+r*y^4+s*y^3+t*y^2+v*y+w; the Jacobian
// du/dy = 8a*y^7+6p*y^5+5q*y^4+4r*y^3+3s*y^2+2t*y+v is non-constant for
// every a != 0 (for pure a*x^8+b, dx/du = (1/(8a))*((u-b)/a)^(-7/8)),
// so after substitution the integrand is face^n(u) times a
// non-rational function of u and the face recurrences (rational in
// sin/cos of u) cannot absorb the (u-b)^(-15/8) terms that
// differentiating an F(u)-candidate introduces. Hence every odd-order
// single face on an octic argument stays a named NotSupported refusal
// under PV -- no F(hi)-F(lo) value in x is licensed. Even orders and
// products fall through the odd-only, single-face slice and stay
// named refusals (the generic gate cannot prove the octic lattice
// hit to claim Divergent).
void test_dec_fut05_pv_octic_no_close() {
  const Expression x8 = make_pow(X(), N(8));
  const IntegrationResult tan3_x8 = definite_pv(pow(tan(x8), N(3)), N(0), N(1));
  check(tan3_x8.status == IntegrationStatus::Unevaluated &&
            tan3_x8.failure == FailureKind::NotSupported && !tan3_x8.resolved(),
        "[L-DEC-FUT-05 octic] tan^3(x^8) on [0,1] stays a named refusal "
        "(dx/du = (1/8)*u^(-7/8), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x8, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] tan^3(x^8+1) on [0,1] stays a named refusal");
  // Shifted pure octic 2x^8+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x8}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] tan(2x^8+1) on [0,1] stays a named refusal");
  // sec^3 on x^8+1.
  const Expression sec_arg = make_add({x8, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] sec^3(x^8+1) on [0,1] stays a named refusal");
  // csc^3 on x^8+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] csc^3(x^8+1) on [1/2,4] stays a named refusal");
  // General octic: completing the eighth power shifts x^8+x^7 by
  // y = x + 1/8, leaving Jacobian 8y^7+... still non-constant.
  const Expression general = make_add({x8, make_pow(X(), N(7))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] tan^3(x^8+x^7) on [0,1] stays a named refusal "
        "(completing the eighth power: shift y=x+1/8, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x8, make_pow(X(), N(7)), make_pow(X(), N(6)), make_pow(X(), N(4)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] tan^3(x^8+x^7+x^6+x^4+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x8), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] tan^129(x^8) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x8), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] 2*tan^3(x^8) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) octic slice and stays a
  // named refusal: the generic gate cannot prove the octic lattice
  // hit to claim Divergent, same as the septic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x8), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 octic] tan^2(x^8) on [0,2] stays a named refusal (even order)");
  // Products on an octic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x8), N(2)), pow(cos(x8), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 octic] tan^2(x^8)*sec(x^8) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x8), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic] tan^3(x^8) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 octic x^7-factor cancellation] x^7*face(a*x^8+b)
// closes where the bare octic face does not: du = 8a*x^7*dx, so the
// prefactor x^7 cancels the Jacobian exactly (x^7*dx = du/(8a)) and
// the integral is (scale/(8a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^7*tan^3(x^8) on
// [0,1] (u in [0,1], no pole) the value is (1/8)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/16 + (1/8)log|cos 1|;
// the antiderivative H(x) = F(x^8)/8 is verified by differentiation
// below (dH/dx = x^7*tan(x^8)*sec^2(x^8) - x^7*tan(x^8), the x^7
// analogue of the x^6*tan^3(x^7) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/8 scale. Even net
// order, straddling intervals, any lower-degree term in the octic
// (du/dx != 8a*x^7), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_octic_x7_factor_cancellation() {
  const Expression x8 = make_pow(X(), N(8));
  const Expression x7 = make_pow(X(), N(7));
  const Expression integrand = mul({x7, pow(tan(x8), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=8x^7*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 16), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 8),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 octic x^7-factor] PV(x^7*tan^3(x^8)) on [0,1] = tan^2(1)/16 + "
        "(1/8)log|cos 1| (hand value (1/8)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^8)/8.
  const Expression h = make_add({
      make_mul({rational(1, 16), pow(tan(x8), N(2))}),
      make_mul({rational(1, 8),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x8)})})})});
  const Expression direct = make_add({
      mul({x7, tan(x8), pow(cos(x8), N(-2))}),
      mul({N(-1), x7, tan(x8)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 octic x^7-factor] d/dx[F(x^8)/8] = "
        "x^7*tan(x^8)*sec^2(x^8) - x^7*tan(x^8) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,256] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 16), pow(tan(N(256)), N(2))}),
      make_mul({rational(1, 8),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(256))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/8)F(256)");
  // sec analogue on [0,1]: value (1/8)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x7, pow(cos(x8), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 16), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 16),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*sec^3(x^8) on [0,1] publishes PV = (1/8)F_sec(1)");
  // Product analogue: x^7*tan^2(x^8)*sec(x^8) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x7, pow(tan(x8), N(2)), pow(cos(x8), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 16), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 16),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^2(x^8)*sec(x^8) on [0,1] "
        "publishes PV = (1/8)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure octics.
  check(status_is(definite_pv(mul({N(2), x7, pow(tan(x8), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octic x^7-factor] 2*x^7*tan^3(x^8) on [0,1] publishes PV (scale/(8a)=2/8)");
  const Expression shifted = make_add({mul({N(2), x8}), N(1)});
  check(status_is(definite_pv(mul({x7, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(2x^8+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x7, pow(tan(mul({N(-1), x8})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(-x^8) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), pow(tan(x8), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octic x^7-factor] x*x*x*x*x*x*x*tan^3(x^8) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x7, pow(tan(x8), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^129(x^8) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x7, pow(sin(x8), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*csc^3(x^8) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x7, pow(tan(x8), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^2(x^8) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x7, pow(tan(x8), N(2)), pow(cos(x8), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^2(x^8)*sec^2(x^8) (even net) "
        "stays a named refusal");
  const IntegrationResult x6_r =
      definite_pv(mul({make_pow(X(), N(6)), pow(tan(x8), N(3))}), N(0), N(1));
  check(x6_r.status == IntegrationStatus::Unevaluated &&
            x6_r.failure == FailureKind::NotSupported && !x6_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^6*tan^3(x^8) (prefactor != x^7) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x8, X()});
  const IntegrationResult lin_r = definite_pv(mul({x7, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8+x) stays a named refusal "
        "(linear term: du/dx=8x^7+1, x^7 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x8, make_pow(X(), N(2))});
  check(definite_pv(mul({x7, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x7, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8+x^2) stays a named refusal "
        "(x^2 term: du/dx=8x^7+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x7, pow(tan(x8), N(2)), pow(cos(mul({N(2), x8})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^2(x^8)*sec(2x^8): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x7, pow(tan(x8), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^257(x^8) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 octic x^7-factor] x^7*tan^3(x^8) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 nonic] Single faces on a nonic (degree-9) argument never
// close by the u-substitution. Completing the ninth power (shift
// y = x + c/(9a), where c is the x^8 coefficient) depresses
// a*x^9+c*x^8+d*x^7+e*x^6+f*x^5+g*x^4+h*x^3+k*x^2+m*x+b to
// a*y^9+p*y^7+q*y^6+r*y^5+s*y^4+t*y^3+v*y^2+w*y+z; the Jacobian
// du/dy = 9a*y^8+7p*y^6+6q*y^5+5r*y^4+4s*y^3+3t*y^2+2v*y+w is
// non-constant for every a != 0 (for pure a*x^9+b,
// dx/du = (1/(9a))*((u-b)/a)^(-8/9)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-17/9) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a nonic argument
// stays a named NotSupported refusal under PV -- no F(hi)-F(lo) value
// in x is licensed. Even orders and products fall through the
// odd-only, single-face slice and stay named refusals (the generic
// gate cannot prove the nonic lattice hit to claim Divergent).
void test_dec_fut05_pv_nonic_no_close() {
  const Expression x9 = make_pow(X(), N(9));
  const IntegrationResult tan3_x9 = definite_pv(pow(tan(x9), N(3)), N(0), N(1));
  check(tan3_x9.status == IntegrationStatus::Unevaluated &&
            tan3_x9.failure == FailureKind::NotSupported && !tan3_x9.resolved(),
        "[L-DEC-FUT-05 nonic] tan^3(x^9) on [0,1] stays a named refusal "
        "(dx/du = (1/9)*u^(-8/9), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x9, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] tan^3(x^9+1) on [0,1] stays a named refusal");
  // Shifted pure nonic 2x^9+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x9}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] tan(2x^9+1) on [0,1] stays a named refusal");
  // sec^3 on x^9+1.
  const Expression sec_arg = make_add({x9, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] sec^3(x^9+1) on [0,1] stays a named refusal");
  // csc^3 on x^9+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] csc^3(x^9+1) on [1/2,4] stays a named refusal");
  // General nonic: completing the ninth power shifts x^9+x^8 by
  // y = x + 1/9, leaving Jacobian 9y^8+... still non-constant.
  const Expression general = make_add({x9, make_pow(X(), N(8))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] tan^3(x^9+x^8) on [0,1] stays a named refusal "
        "(completing the ninth power: shift y=x+1/9, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x9, make_pow(X(), N(8)), make_pow(X(), N(6)), make_pow(X(), N(4)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] tan^3(x^9+x^8+x^6+x^4+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x9), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] tan^129(x^9) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x9), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] 2*tan^3(x^9) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) nonic slice and stays a
  // named refusal: the generic gate cannot prove the nonic lattice
  // hit to claim Divergent, same as the octic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x9), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 nonic] tan^2(x^9) on [0,2] stays a named refusal (even order)");
  // Products on a nonic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x9), N(2)), pow(cos(x9), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 nonic] tan^2(x^9)*sec(x^9) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x9), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic] tan^3(x^9) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 nonic x^8-factor cancellation] x^8*face(a*x^9+b)
// closes where the bare nonic face does not: du = 9a*x^8*dx, so the
// prefactor x^8 cancels the Jacobian exactly (x^8*dx = du/(9a)) and
// the integral is (scale/(9a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^8*tan^3(x^9) on
// [0,1] (u in [0,1], no pole) the value is (1/9)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/18 + (1/9)log|cos 1|;
// the antiderivative H(x) = F(x^9)/9 is verified by differentiation
// below (dH/dx = x^8*tan(x^9)*sec^2(x^9) - x^8*tan(x^9), the x^8
// analogue of the x^7*tan^3(x^8) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/9 scale. Even net
// order, straddling intervals, any lower-degree term in the nonic
// (du/dx != 9a*x^8), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_nonic_x8_factor_cancellation() {
  const Expression x9 = make_pow(X(), N(9));
  const Expression x8 = make_pow(X(), N(8));
  const Expression integrand = mul({x8, pow(tan(x9), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=9x^8*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 18), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 9),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 nonic x^8-factor] PV(x^8*tan^3(x^9)) on [0,1] = tan^2(1)/18 + "
        "(1/9)log|cos 1| (hand value (1/9)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^9)/9.
  const Expression h = make_add({
      make_mul({rational(1, 18), pow(tan(x9), N(2))}),
      make_mul({rational(1, 9),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x9)})})})});
  const Expression direct = make_add({
      mul({x8, tan(x9), pow(cos(x9), N(-2))}),
      mul({N(-1), x8, tan(x9)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 nonic x^8-factor] d/dx[F(x^9)/9] = "
        "x^8*tan(x^9)*sec^2(x^9) - x^8*tan(x^9) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,512] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 18), pow(tan(N(512)), N(2))}),
      make_mul({rational(1, 9),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(512))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/9)F(512)");
  // sec analogue on [0,1]: value (1/9)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x8, pow(cos(x9), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 18), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 18),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*sec^3(x^9) on [0,1] publishes PV = (1/9)F_sec(1)");
  // Product analogue: x^8*tan^2(x^9)*sec(x^9) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x8, pow(tan(x9), N(2)), pow(cos(x9), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 18), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 18),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^2(x^9)*sec(x^9) on [0,1] "
        "publishes PV = (1/9)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure nonics.
  check(status_is(definite_pv(mul({N(2), x8, pow(tan(x9), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 nonic x^8-factor] 2*x^8*tan^3(x^9) on [0,1] publishes PV (scale/(9a)=2/9)");
  const Expression shifted = make_add({mul({N(2), x9}), N(1)});
  check(status_is(definite_pv(mul({x8, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(2x^9+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x8, pow(tan(mul({N(-1), x9})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(-x^9) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x9), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 nonic x^8-factor] x*x*x*x*x*x*x*x*tan^3(x^9) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x8, pow(tan(x9), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^129(x^9) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x8, pow(sin(x9), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*csc^3(x^9) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x8, pow(tan(x9), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^2(x^9) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x8, pow(tan(x9), N(2)), pow(cos(x9), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^2(x^9)*sec^2(x^9) (even net) "
        "stays a named refusal");
  const IntegrationResult x7_r =
      definite_pv(mul({make_pow(X(), N(7)), pow(tan(x9), N(3))}), N(0), N(1));
  check(x7_r.status == IntegrationStatus::Unevaluated &&
            x7_r.failure == FailureKind::NotSupported && !x7_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^7*tan^3(x^9) (prefactor != x^8) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x9, X()});
  const IntegrationResult lin_r = definite_pv(mul({x8, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9+x) stays a named refusal "
        "(linear term: du/dx=9x^8+1, x^8 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x9, make_pow(X(), N(2))});
  check(definite_pv(mul({x8, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x8, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9+x^2) stays a named refusal "
        "(x^2 term: du/dx=9x^8+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x8, pow(tan(x9), N(2)), pow(cos(mul({N(2), x9})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^2(x^9)*sec(2x^9): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x8, pow(tan(x9), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^257(x^9) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 nonic x^8-factor] x^8*tan^3(x^9) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 decic] Single faces on a decic (degree-10) argument never
// close by the u-substitution. Completing the tenth power (shift
// y = x + c/(10a), where c is the x^9 coefficient) depresses
// a*x^10+c*x^9+d*x^8+e*x^7+f*x^6+g*x^5+h*x^4+k*x^3+m*x^2+n*x+b to
// a*y^10+p*y^8+q*y^7+r*y^6+s*y^5+t*y^4+v*y^3+w*y^2+z*y+d0; the Jacobian
// du/dy = 10a*y^9+8p*y^7+7q*y^6+6r*y^5+5s*y^4+4t*y^3+3v*y^2+2w*y+z is
// non-constant for every a != 0 (for pure a*x^10+b,
// dx/du = (1/(10a))*((u-b)/a)^(-9/10)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-19/10) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a decic argument
// stays a named NotSupported refusal under PV -- no F(hi)-F(lo) value
// in x is licensed. Even orders and products fall through the
// odd-only, single-face slice and stay named refusals (the generic
// gate cannot prove the decic lattice hit to claim Divergent).
void test_dec_fut05_pv_decic_no_close() {
  const Expression x10 = make_pow(X(), N(10));
  const IntegrationResult tan3_x10 = definite_pv(pow(tan(x10), N(3)), N(0), N(1));
  check(tan3_x10.status == IntegrationStatus::Unevaluated &&
            tan3_x10.failure == FailureKind::NotSupported && !tan3_x10.resolved(),
        "[L-DEC-FUT-05 decic] tan^3(x^10) on [0,1] stays a named refusal "
        "(dx/du = (1/10)*u^(-9/10), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x10, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] tan^3(x^10+1) on [0,1] stays a named refusal");
  // Shifted pure decic 2x^10+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x10}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] tan(2x^10+1) on [0,1] stays a named refusal");
  // sec^3 on x^10+1.
  const Expression sec_arg = make_add({x10, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] sec^3(x^10+1) on [0,1] stays a named refusal");
  // csc^3 on x^10+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] csc^3(x^10+1) on [1/2,4] stays a named refusal");
  // General decic: completing the tenth power shifts x^10+x^9 by
  // y = x + 1/10, leaving Jacobian 10y^9+... still non-constant.
  const Expression general = make_add({x10, make_pow(X(), N(9))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] tan^3(x^10+x^9) on [0,1] stays a named refusal "
        "(completing the tenth power: shift y=x+1/10, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x10, make_pow(X(), N(9)), make_pow(X(), N(7)), make_pow(X(), N(5)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] tan^3(x^10+x^9+x^7+x^5+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x10), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] tan^129(x^10) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x10), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] 2*tan^3(x^10) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) decic slice and stays a
  // named refusal: the generic gate cannot prove the decic lattice
  // hit to claim Divergent, same as the octic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x10), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 decic] tan^2(x^10) on [0,2] stays a named refusal (even order)");
  // Products on a decic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x10), N(2)), pow(cos(x10), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 decic] tan^2(x^10)*sec(x^10) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x10), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic] tan^3(x^10) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 undecic] Single faces on an undecic (degree-11) argument
// never close by the u-substitution. Completing the eleventh power
// (shift y = x + c/(11a), where c is the x^10 coefficient) depresses
// a*x^11+c*x^10+d*x^9+e*x^8+f*x^7+g*x^6+h*x^5+k*x^4+m*x^3+n*x^2+p*x+b
// to a*y^11+q*y^9+r*y^8+s*y^7+t*y^6+v*y^5+w*y^4+z*y^3+d0*y^2+e0*y+d1;
// the Jacobian du/dy = 11a*y^10+9q*y^8+8r*y^7+7s*y^6+6t*y^5+5v*y^4+
// 4w*y^3+3z*y^2+2d0*y+e0 is non-constant for every a != 0 (for pure
// a*x^11+b, dx/du = (1/(11a))*((u-b)/a)^(-10/11)), so after substitution
// the integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-21/11) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on an undecic
// argument stays a named NotSupported refusal under PV -- no F(hi)-F(lo)
// value in x is licensed. Even orders and products fall through the
// odd-only, single-face slice and stay named refusals (the generic
// gate cannot prove the undecic lattice hit to claim Divergent).
void test_dec_fut05_pv_undecic_no_close() {
  const Expression x11 = make_pow(X(), N(11));
  const IntegrationResult tan3_x11 = definite_pv(pow(tan(x11), N(3)), N(0), N(1));
  check(tan3_x11.status == IntegrationStatus::Unevaluated &&
            tan3_x11.failure == FailureKind::NotSupported && !tan3_x11.resolved(),
        "[L-DEC-FUT-05 undecic] tan^3(x^11) on [0,1] stays a named refusal "
        "(dx/du = (1/11)*u^(-10/11), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x11, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] tan^3(x^11+1) on [0,1] stays a named refusal");
  // Shifted pure undecic 2x^11+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x11}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] tan(2x^11+1) on [0,1] stays a named refusal");
  // sec^3 on x^11+1.
  const Expression sec_arg = make_add({x11, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] sec^3(x^11+1) on [0,1] stays a named refusal");
  // csc^3 on x^11+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] csc^3(x^11+1) on [1/2,4] stays a named refusal");
  // General undecic: completing the eleventh power shifts x^11+x^10 by
  // y = x + 1/11, leaving Jacobian 11y^10+... still non-constant.
  const Expression general = make_add({x11, make_pow(X(), N(10))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] tan^3(x^11+x^10) on [0,1] stays a named refusal "
        "(completing the eleventh power: shift y=x+1/11, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x11, make_pow(X(), N(10)), make_pow(X(), N(8)), make_pow(X(), N(6)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] tan^3(x^11+x^10+x^8+x^6+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x11), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] tan^129(x^11) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x11), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] 2*tan^3(x^11) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) undecic slice and stays a
  // named refusal: the generic gate cannot prove the undecic lattice
  // hit to claim Divergent, same as the decic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x11), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 undecic] tan^2(x^11) on [0,2] stays a named refusal (even order)");
  // Products on an undecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x11), N(2)), pow(cos(x11), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 undecic] tan^2(x^11)*sec(x^11) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x11), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic] tan^3(x^11) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 decic x^9-factor cancellation] x^9*face(a*x^10+b)
// closes where the bare decic face does not: du = 10a*x^9*dx, so the
// prefactor x^9 cancels the Jacobian exactly (x^9*dx = du/(10a)) and
// the integral is (scale/(10a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^9*tan^3(x^10) on
// [0,1] (u in [0,1], no pole) the value is (1/10)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/20 + (1/10)log|cos 1|;
// the antiderivative H(x) = F(x^10)/10 is verified by differentiation
// below (dH/dx = x^9*tan(x^10)*sec^2(x^10) - x^9*tan(x^10), the x^9
// analogue of the x^8*tan^3(x^9) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/10 scale. Even net
// order, straddling intervals, any lower-degree term in the decic
// (du/dx != 10a*x^9), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_decic_x9_factor_cancellation() {
  const Expression x10 = make_pow(X(), N(10));
  const Expression x9 = make_pow(X(), N(9));
  const Expression integrand = mul({x9, pow(tan(x10), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=10x^9*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 20), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 10),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 decic x^9-factor] PV(x^9*tan^3(x^10)) on [0,1] = tan^2(1)/20 + "
        "(1/10)log|cos 1| (hand value (1/10)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^10)/10.
  const Expression h = make_add({
      make_mul({rational(1, 20), pow(tan(x10), N(2))}),
      make_mul({rational(1, 10),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x10)})})})});
  const Expression direct = make_add({
      mul({x9, tan(x10), pow(cos(x10), N(-2))}),
      mul({N(-1), x9, tan(x10)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 decic x^9-factor] d/dx[F(x^10)/10] = "
        "x^9*tan(x^10)*sec^2(x^10) - x^9*tan(x^10) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,1024] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 20), pow(tan(N(1024)), N(2))}),
      make_mul({rational(1, 10),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1024))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/10)F(1024)");
  // sec analogue on [0,1]: value (1/10)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x9, pow(cos(x10), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 20), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 20),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*sec^3(x^10) on [0,1] publishes PV = (1/10)F_sec(1)");
  // Product analogue: x^9*tan^2(x^10)*sec(x^10) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x9, pow(tan(x10), N(2)), pow(cos(x10), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 20), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 20),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^2(x^10)*sec(x^10) on [0,1] "
        "publishes PV = (1/10)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure decics.
  check(status_is(definite_pv(mul({N(2), x9, pow(tan(x10), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 decic x^9-factor] 2*x^9*tan^3(x^10) on [0,1] publishes PV (scale/(10a)=2/10)");
  const Expression shifted = make_add({mul({N(2), x10}), N(1)});
  check(status_is(definite_pv(mul({x9, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(2x^10+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x9, pow(tan(mul({N(-1), x10})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(-x^10) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x10), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 decic x^9-factor] x*x*x*x*x*x*x*x*x*tan^3(x^10) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x9, pow(tan(x10), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^129(x^10) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x9, pow(sin(x10), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*csc^3(x^10) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x9, pow(tan(x10), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^2(x^10) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x9, pow(tan(x10), N(2)), pow(cos(x10), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^2(x^10)*sec^2(x^10) (even net) "
        "stays a named refusal");
  const IntegrationResult x8_r =
      definite_pv(mul({make_pow(X(), N(8)), pow(tan(x10), N(3))}), N(0), N(1));
  check(x8_r.status == IntegrationStatus::Unevaluated &&
            x8_r.failure == FailureKind::NotSupported && !x8_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^8*tan^3(x^10) (prefactor != x^9) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x10, X()});
  const IntegrationResult lin_r = definite_pv(mul({x9, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10+x) stays a named refusal "
        "(linear term: du/dx=10x^9+1, x^9 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x10, make_pow(X(), N(2))});
  check(definite_pv(mul({x9, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x9, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10+x^2) stays a named refusal "
        "(x^2 term: du/dx=10x^9+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x9, pow(tan(x10), N(2)), pow(cos(mul({N(2), x10})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^2(x^10)*sec(2x^10): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x9, pow(tan(x10), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^257(x^10) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 decic x^9-factor] x^9*tan^3(x^10) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 undecic x^10-factor cancellation] x^10*face(a*x^11+b)
// closes where the bare undecic face does not: du = 11a*x^10*dx, so the
// prefactor x^10 cancels the Jacobian exactly (x^10*dx = du/(11a)) and
// the integral is (scale/(11a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^10*tan^3(x^11) on
// [0,1] (u in [0,1], no pole) the value is (1/11)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/22 + (1/11)log|cos 1|;
// the antiderivative H(x) = F(x^11)/11 is verified by differentiation
// below (dH/dx = x^10*tan(x^11)*sec^2(x^11) - x^10*tan(x^11), the x^10
// analogue of the x^9*tan^3(x^10) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/11 scale. Even net
// order, straddling intervals, any lower-degree term in the undecic
// (du/dx != 11a*x^10), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_undecic_x10_factor_cancellation() {
  const Expression x11 = make_pow(X(), N(11));
  const Expression x10 = make_pow(X(), N(10));
  const Expression integrand = mul({x10, pow(tan(x11), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=11x^10*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 22), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 11),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 undecic x^10-factor] PV(x^10*tan^3(x^11)) on [0,1] = tan^2(1)/22 + "
        "(1/11)log|cos 1| (hand value (1/11)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^11)/11.
  const Expression h = make_add({
      make_mul({rational(1, 22), pow(tan(x11), N(2))}),
      make_mul({rational(1, 11),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x11)})})})});
  const Expression direct = make_add({
      mul({x10, tan(x11), pow(cos(x11), N(-2))}),
      mul({N(-1), x10, tan(x11)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 undecic x^10-factor] d/dx[F(x^11)/11] = "
        "x^10*tan(x^11)*sec^2(x^11) - x^10*tan(x^11) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,2048] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 22), pow(tan(N(2048)), N(2))}),
      make_mul({rational(1, 11),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(2048))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/11)F(2048)");
  // sec analogue on [0,1]: value (1/11)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x10, pow(cos(x11), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 22), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 22),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*sec^3(x^11) on [0,1] publishes PV = (1/11)F_sec(1)");
  // Product analogue: x^10*tan^2(x^11)*sec(x^11) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x10, pow(tan(x11), N(2)), pow(cos(x11), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 22), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 22),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^2(x^11)*sec(x^11) on [0,1] "
        "publishes PV = (1/11)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure undecics.
  check(status_is(definite_pv(mul({N(2), x10, pow(tan(x11), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 undecic x^10-factor] 2*x^10*tan^3(x^11) on [0,1] publishes PV (scale/(11a)=2/11)");
  const Expression shifted = make_add({mul({N(2), x11}), N(1)});
  check(status_is(definite_pv(mul({x10, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(2x^11+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x10, pow(tan(mul({N(-1), x11})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(-x^11) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x11), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 undecic x^10-factor] x*x*x*x*x*x*x*x*x*x*tan^3(x^11) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x10, pow(tan(x11), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^129(x^11) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x10, pow(sin(x11), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*csc^3(x^11) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x10, pow(tan(x11), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^2(x^11) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x10, pow(tan(x11), N(2)), pow(cos(x11), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^2(x^11)*sec^2(x^11) (even net) "
        "stays a named refusal");
  const IntegrationResult x9_r =
      definite_pv(mul({make_pow(X(), N(9)), pow(tan(x11), N(3))}), N(0), N(1));
  check(x9_r.status == IntegrationStatus::Unevaluated &&
            x9_r.failure == FailureKind::NotSupported && !x9_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^9*tan^3(x^11) (prefactor != x^10) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x11, X()});
  const IntegrationResult lin_r = definite_pv(mul({x10, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11+x) stays a named refusal "
        "(linear term: du/dx=11x^10+1, x^10 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x11, make_pow(X(), N(2))});
  check(definite_pv(mul({x10, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x10, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11+x^2) stays a named refusal "
        "(x^2 term: du/dx=11x^10+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x10, pow(tan(x11), N(2)), pow(cos(mul({N(2), x11})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^2(x^11)*sec(2x^11): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x10, pow(tan(x11), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^257(x^11) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 undecic x^10-factor] x^10*tan^3(x^11) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 dodecic] Single faces on a dodecic (degree-12) argument
// never close by the u-substitution. Completing the twelfth power
// (shift y = x + c/(12a), where c is the x^11 coefficient) depresses
// a*x^12+c*x^11+d*x^10+e*x^9+f*x^8+g*x^7+h*x^6+k*x^5+m*x^4+n*x^3+p*x^2+
// q0*x+b to a*y^12+q*y^10+r*y^9+s*y^8+t*y^7+v*y^6+w*y^5+z*y^4+d0*y^3+
// e0*y^2+f0*y+d1; the Jacobian du/dy = 12a*y^11+10q*y^9+9r*y^8+8s*y^7+
// 7t*y^6+6v*y^5+5w*y^4+4z*y^3+3d0*y^2+2e0*y+f0 is non-constant for
// every a != 0 (for pure a*x^12+b, dx/du = (1/(12a))*((u-b)/a)^(-11/12)),
// so after substitution the integrand is face^n(u) times a
// non-rational function of u and the face recurrences (rational in
// sin/cos of u) cannot absorb the (u-b)^(-23/12) terms that
// differentiating an F(u)-candidate introduces. Hence every
// odd-order single face on a dodecic argument stays a named
// NotSupported refusal under PV -- no F(hi)-F(lo) value in x is
// licensed. Even orders and products fall through the odd-only,
// single-face slice and stay named refusals (the generic gate cannot
// prove the dodecic lattice hit to claim Divergent).
void test_dec_fut05_pv_dodecic_no_close() {
  const Expression x12 = make_pow(X(), N(12));
  const IntegrationResult tan3_x12 = definite_pv(pow(tan(x12), N(3)), N(0), N(1));
  check(tan3_x12.status == IntegrationStatus::Unevaluated &&
            tan3_x12.failure == FailureKind::NotSupported && !tan3_x12.resolved(),
        "[L-DEC-FUT-05 dodecic] tan^3(x^12) on [0,1] stays a named refusal "
        "(dx/du = (1/12)*u^(-11/12), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x12, N(1)});
  check(definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] tan^3(x^12+1) on [0,1] stays a named refusal");
  // Shifted pure dodecic 2x^12+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x12}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] tan(2x^12+1) on [0,1] stays a named refusal");
  // sec^3 on x^12+1.
  const Expression sec_arg = make_add({x12, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] sec^3(x^12+1) on [0,1] stays a named refusal");
  // csc^3 on x^12+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] csc^3(x^12+1) on [1/2,4] stays a named refusal");
  // General dodecic: completing the twelfth power shifts x^12+x^11 by
  // y = x + 1/12, leaving Jacobian 12y^11+... still non-constant.
  const Expression general = make_add({x12, make_pow(X(), N(11))});
  check(definite_pv(pow(tan(general), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] tan^3(x^12+x^11) on [0,1] stays a named refusal "
        "(completing the twelfth power: shift y=x+1/12, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x12, make_pow(X(), N(11)), make_pow(X(), N(9)), make_pow(X(), N(7)), X(), N(1)});
  check(definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(pow(tan(general_full), N(3)), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] tan^3(x^12+x^11+x^9+x^7+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x12), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] tan^129(x^12) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x12), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] 2*tan^3(x^12) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) dodecic slice and stays a
  // named refusal: the generic gate cannot prove the dodecic lattice
  // hit to claim Divergent, same as the undecic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x12), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 dodecic] tan^2(x^12) on [0,2] stays a named refusal (even order)");
  // Products on a dodecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x12), N(2)), pow(cos(x12), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 dodecic] tan^2(x^12)*sec(x^12) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x12), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic] tan^3(x^12) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 dodecic x^11-factor cancellation] x^11*face(a*x^12+b)
// closes where the bare dodecic face does not: du = 12a*x^11*dx, so the
// prefactor x^11 cancels the Jacobian exactly (x^11*dx = du/(12a)) and
// the integral is (scale/(12a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^11*tan^3(x^12) on
// [0,1] (u in [0,1], no pole) the value is (1/12)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/24 + (1/12)log|cos 1|;
// the antiderivative H(x) = F(x^12)/12 is verified by differentiation
// below (dH/dx = x^11*tan(x^12)*sec^2(x^12) - x^11*tan(x^12), the x^11
// analogue of the x^10*tan^3(x^11) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/12 scale. Even net
// order, straddling intervals, any lower-degree term in the dodecic
// (du/dx != 12a*x^11), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_dodecic_x11_factor_cancellation() {
  const Expression x12 = make_pow(X(), N(12));
  const Expression x11 = make_pow(X(), N(11));
  const Expression integrand = mul({x11, pow(tan(x12), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=12x^11*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 24), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 12),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 dodecic x^11-factor] PV(x^11*tan^3(x^12)) on [0,1] = tan^2(1)/24 + "
        "(1/12)log|cos 1| (hand value (1/12)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^12)/12.
  const Expression h = make_add({
      make_mul({rational(1, 24), pow(tan(x12), N(2))}),
      make_mul({rational(1, 12),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x12)})})})});
  const Expression direct = make_add({
      mul({x11, tan(x12), pow(cos(x12), N(-2))}),
      mul({N(-1), x11, tan(x12)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 dodecic x^11-factor] d/dx[F(x^12)/12] = "
        "x^11*tan(x^12)*sec^2(x^12) - x^11*tan(x^12) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,4096] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 24), pow(tan(N(4096)), N(2))}),
      make_mul({rational(1, 12),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(4096))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/12)F(4096)");
  // sec analogue on [0,1]: value (1/12)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x11, pow(cos(x12), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 24), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 24),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*sec^3(x^12) on [0,1] publishes PV = (1/12)F_sec(1)");
  // Product analogue: x^11*tan^2(x^12)*sec(x^12) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x11, pow(tan(x12), N(2)), pow(cos(x12), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 24), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 24),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^2(x^12)*sec(x^12) on [0,1] "
        "publishes PV = (1/12)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure dodecics.
  check(status_is(definite_pv(mul({N(2), x11, pow(tan(x12), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 dodecic x^11-factor] 2*x^11*tan^3(x^12) on [0,1] publishes PV (scale/(12a)=2/12)");
  const Expression shifted = make_add({mul({N(2), x12}), N(1)});
  check(status_is(definite_pv(mul({x11, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(2x^12+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x11, pow(tan(mul({N(-1), x12})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(-x^12) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x12), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 dodecic x^11-factor] x*x*x*x*x*x*x*x*x*x*x*tan^3(x^12) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x11, pow(tan(x12), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^129(x^12) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x11, pow(sin(x12), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*csc^3(x^12) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x11, pow(tan(x12), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^2(x^12) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x11, pow(tan(x12), N(2)), pow(cos(x12), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^2(x^12)*sec^2(x^12) (even net) "
        "stays a named refusal");
  const IntegrationResult x10_r =
      definite_pv(mul({make_pow(X(), N(10)), pow(tan(x12), N(3))}), N(0), N(1));
  check(x10_r.status == IntegrationStatus::Unevaluated &&
            x10_r.failure == FailureKind::NotSupported && !x10_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^10*tan^3(x^12) (prefactor != x^11) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x12, X()});
  const IntegrationResult lin_r = definite_pv(mul({x11, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12+x) stays a named refusal "
        "(linear term: du/dx=12x^11+1, x^11 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x12, make_pow(X(), N(2))});
  check(definite_pv(mul({x11, pow(tan(quad_term), N(3))}), N(0), N(1)).status ==
            IntegrationStatus::Unevaluated &&
            definite_pv(mul({x11, pow(tan(quad_term), N(3))}), N(0), N(1)).failure ==
                FailureKind::NotSupported,
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12+x^2) stays a named refusal "
        "(x^2 term: du/dx=12x^11+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x11, pow(tan(x12), N(2)), pow(cos(mul({N(2), x12})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^2(x^12)*sec(2x^12): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x11, pow(tan(x12), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^257(x^12) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 dodecic x^11-factor] x^11*tan^3(x^12) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 tridecic] Single faces on a tridecic (degree-13) argument
// never close by the u-substitution. Completing the thirteenth power
// (shift y = x + c/(13a), where c is the x^12 coefficient) depresses
// a*x^13+c*x^12+d*x^11+e*x^10+f*x^9+g*x^8+h*x^7+k*x^6+m*x^5+n*x^4+p*x^3+
// q0*x^2+r0*x+b to a*y^13+q*y^11+r*y^10+s*y^9+t*y^8+v*y^7+w*y^6+z*y^5+
// d0*y^4+e0*y^3+f0*y^2+g0*y+d1; the Jacobian du/dy =
// 13a*y^12+11q*y^10+10r*y^9+9s*y^8+8t*y^7+7v*y^6+6w*y^5+5z*y^4+4d0*y^3+
// 3e0*y^2+2f0*y+g0 is non-constant for every a != 0 (for pure
// a*x^13+b, dx/du = (1/(13a))*((u-b)/a)^(-12/13)), so after substitution
// the integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-25/13) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a tridecic argument
// stays a named NotSupported refusal under PV -- no F(hi)-F(lo) value
// in x is licensed. Even orders and products fall through the odd-only,
// single-face slice and stay named refusals (the generic gate cannot
// prove the tridecic lattice hit to claim Divergent).
void test_dec_fut05_pv_tridecic_no_close() {
  const Expression x13 = make_pow(X(), N(13));
  const IntegrationResult tan3_x13 = definite_pv(pow(tan(x13), N(3)), N(0), N(1));
  check(tan3_x13.status == IntegrationStatus::Unevaluated &&
            tan3_x13.failure == FailureKind::NotSupported && !tan3_x13.resolved(),
        "[L-DEC-FUT-05 tridecic] tan^3(x^13) on [0,1] stays a named refusal "
        "(dx/du = (1/13)*u^(-12/13), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x13, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] tan^3(x^13+1) on [0,1] stays a named refusal");
  // Shifted pure tridecic 2x^13+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x13}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] tan(2x^13+1) on [0,1] stays a named refusal");
  // sec^3 on x^13+1.
  const Expression sec_arg = make_add({x13, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] sec^3(x^13+1) on [0,1] stays a named refusal");
  // csc^3 on x^13+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] csc^3(x^13+1) on [1/2,4] stays a named refusal");
  // General tridecic: completing the thirteenth power shifts x^13+x^12 by
  // y = x + 1/13, leaving Jacobian 13y^12+... still non-constant.
  const Expression general = make_add({x13, make_pow(X(), N(12))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] tan^3(x^13+x^12) on [0,1] stays a named refusal "
        "(completing the thirteenth power: shift y=x+1/13, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x13, make_pow(X(), N(12)), make_pow(X(), N(10)), make_pow(X(), N(8)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] tan^3(x^13+x^12+x^10+x^8+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x13), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] tan^129(x^13) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x13), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] 2*tan^3(x^13) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) tridecic slice and stays a
  // named refusal: the generic gate cannot prove the tridecic lattice
  // hit to claim Divergent, same as the dodecic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x13), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 tridecic] tan^2(x^13) on [0,2] stays a named refusal (even order)");
  // Products on a tridecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x13), N(2)), pow(cos(x13), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 tridecic] tan^2(x^13)*sec(x^13) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x13), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic] tan^3(x^13) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 tridecic x^12-factor cancellation] x^12*face(a*x^13+b)
// closes where the bare tridecic face does not: du = 13a*x^12*dx, so the
// prefactor x^12 cancels the Jacobian exactly (x^12*dx = du/(13a)) and
// the integral is (scale/(13a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^12*tan^3(x^13) on
// [0,1] (u in [0,1], no pole) the value is (1/13)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/26 + (1/13)log|cos 1|;
// the antiderivative H(x) = F(x^13)/13 is verified by differentiation
// below (dH/dx = x^12*tan(x^13)*sec^2(x^13) - x^12*tan(x^13), the x^12
// analogue of the x^11*tan^3(x^12) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/13 scale. Even net
// order, straddling intervals, any lower-degree term in the tridecic
// (du/dx != 13a*x^12), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_tridecic_x12_factor_cancellation() {
  const Expression x13 = make_pow(X(), N(13));
  const Expression x12 = make_pow(X(), N(12));
  const Expression integrand = mul({x12, pow(tan(x13), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=13x^12*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 26), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 13),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 tridecic x^12-factor] PV(x^12*tan^3(x^13)) on [0,1] = tan^2(1)/26 + "
        "(1/13)log|cos 1| (hand value (1/13)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^13)/13.
  const Expression h = make_add({
      make_mul({rational(1, 26), pow(tan(x13), N(2))}),
      make_mul({rational(1, 13),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x13)})})})});
  const Expression direct = make_add({
      mul({x12, tan(x13), pow(cos(x13), N(-2))}),
      mul({N(-1), x12, tan(x13)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 tridecic x^12-factor] d/dx[F(x^13)/13] = "
        "x^12*tan(x^13)*sec^2(x^13) - x^12*tan(x^13) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,8192] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 26), pow(tan(N(8192)), N(2))}),
      make_mul({rational(1, 13),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(8192))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/13)F(8192)");
  // sec analogue on [0,1]: value (1/13)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x12, pow(cos(x13), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 26), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 26),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*sec^3(x^13) on [0,1] publishes PV = (1/13)F_sec(1)");
  // Product analogue: x^12*tan^2(x^13)*sec(x^13) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x12, pow(tan(x13), N(2)), pow(cos(x13), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 26), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 26),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^2(x^13)*sec(x^13) on [0,1] "
        "publishes PV = (1/13)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure tridecics.
  check(status_is(definite_pv(mul({N(2), x12, pow(tan(x13), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tridecic x^12-factor] 2*x^12*tan^3(x^13) on [0,1] publishes PV (scale/(13a)=2/13)");
  const Expression shifted = make_add({mul({N(2), x13}), N(1)});
  check(status_is(definite_pv(mul({x12, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(2x^13+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13) on [-1,0] publishes PV (u monotone on [-1,0])");
  check(status_is(definite_pv(mul({x12, pow(tan(mul({N(-1), x13})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(-x^13) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor.
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x13), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tridecic x^12-factor] x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^13) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x12, pow(tan(x13), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^129(x^13) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x12, pow(sin(x13), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*csc^3(x^13) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x12, pow(tan(x13), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^2(x^13) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x12, pow(tan(x13), N(2)), pow(cos(x13), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^2(x^13)*sec^2(x^13) (even net) "
        "stays a named refusal");
  const IntegrationResult x11_r =
      definite_pv(mul({make_pow(X(), N(11)), pow(tan(x13), N(3))}), N(0), N(1));
  check(x11_r.status == IntegrationStatus::Unevaluated &&
            x11_r.failure == FailureKind::NotSupported && !x11_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^11*tan^3(x^13) (prefactor != x^12) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x13, X()});
  const IntegrationResult lin_r = definite_pv(mul({x12, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13+x) stays a named refusal "
        "(linear term: du/dx=13x^12+1, x^12 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x13, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x12, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13+x^2) stays a named refusal "
        "(x^2 term: du/dx=13x^12+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x12, pow(tan(x13), N(2)), pow(cos(mul({N(2), x13})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^2(x^13)*sec(2x^13): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x12, pow(tan(x13), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^257(x^13) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 tridecic x^12-factor] x^12*tan^3(x^13) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 tetradecic] Single faces on a tetradecic (degree-14) argument
// never close by the u-substitution. Completing the fourteenth power
// (shift y = x + c/(14a), where c is the x^13 coefficient) depresses
// a*x^14+c*x^13+d*x^12+e*x^11+f*x^10+g*x^9+h*x^8+k*x^7+m*x^6+n*x^5+p*x^4+
// q0*x^3+r0*x^2+s0*x+b to a*y^14+q*y^12+r*y^11+s*y^10+t*y^9+v*y^8+w*y^7+
// z*y^6+d0*y^5+e0*y^4+f0*y^3+g0*y^2+h0*y+d1; the Jacobian du/dy =
// 14a*y^13+12q*y^11+11r*y^10+10s*y^9+9t*y^8+8v*y^7+7w*y^6+6z*y^5+5d0*y^4+
// 4e0*y^3+3f0*y^2+2g0*y+h0 is non-constant for every a != 0 (for pure
// a*x^14+b, dx/du = (1/(14a))*((u-b)/a)^(-13/14)), so after substitution
// the integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-27/14) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a tetradecic argument
// stays a named NotSupported refusal under PV -- no F(hi)-F(lo) value
// in x is licensed. Even orders and products fall through the odd-only,
// single-face slice and stay named refusals (the generic gate cannot
// prove the tetradecic lattice hit to claim Divergent).
void test_dec_fut05_pv_tetradecic_no_close() {
  const Expression x14 = make_pow(X(), N(14));
  const IntegrationResult tan3_x14 = definite_pv(pow(tan(x14), N(3)), N(0), N(1));
  check(tan3_x14.status == IntegrationStatus::Unevaluated &&
            tan3_x14.failure == FailureKind::NotSupported && !tan3_x14.resolved(),
        "[L-DEC-FUT-05 tetradecic] tan^3(x^14) on [0,1] stays a named refusal "
        "(dx/du = (1/14)*u^(-13/14), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x14, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] tan^3(x^14+1) on [0,1] stays a named refusal");
  // Shifted pure tetradecic 2x^14+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x14}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] tan(2x^14+1) on [0,1] stays a named refusal");
  // sec^3 on x^14+1.
  const Expression sec_arg = make_add({x14, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] sec^3(x^14+1) on [0,1] stays a named refusal");
  // csc^3 on x^14+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] csc^3(x^14+1) on [1/2,4] stays a named refusal");
  // General tetradecic: completing the fourteenth power shifts x^14+x^13 by
  // y = x + 1/14, leaving Jacobian 14y^13+... still non-constant.
  const Expression general = make_add({x14, make_pow(X(), N(13))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] tan^3(x^14+x^13) on [0,1] stays a named refusal "
        "(completing the fourteenth power: shift y=x+1/14, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x14, make_pow(X(), N(13)), make_pow(X(), N(11)), make_pow(X(), N(9)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] tan^3(x^14+x^13+x^11+x^9+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x14), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] tan^129(x^14) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x14), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] 2*tan^3(x^14) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) tetradecic slice and stays a
  // named refusal: the generic gate cannot prove the tetradecic lattice
  // hit to claim Divergent, same as the tridecic even-order pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x14), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 tetradecic] tan^2(x^14) on [0,2] stays a named refusal (even order)");
  // Products on a tetradecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x14), N(2)), pow(cos(x14), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 tetradecic] tan^2(x^14)*sec(x^14) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x14), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic] tan^3(x^14) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 tetradecic x^13-factor cancellation] x^13*face(a*x^14+b)
// closes where the bare tetradecic face does not: du = 14a*x^13*dx, so the
// prefactor x^13 cancels the Jacobian exactly (x^13*dx = du/(14a)) and
// the integral is (scale/(14a))*F(u) with F the ordinary antiderivative
// of the face product in u, at u(lo), u(hi). For x^13*tan^3(x^14) on
// [0,1] (u in [0,1], no pole) the value is (1/14)F(1) with
// F(u) = tan^2(u)/2 + log|cos u|, i.e. tan^2(1)/28 + (1/14)log|cos 1|;
// the antiderivative H(x) = F(x^14)/14 is verified by differentiation
// below (dH/dx = x^13*tan(x^14)*sec^2(x^14) - x^13*tan(x^14), the x^13
// analogue of the x^12*tan^3(x^13) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/14 scale. Even net
// order, straddling intervals, any lower-degree term in the tetradecic
// (du/dx != 14a*x^13), and the no-PV-flag channel stay refusals.
void test_dec_fut05_pv_tetradecic_x13_factor_cancellation() {
  const Expression x14 = make_pow(X(), N(14));
  const Expression x13 = make_pow(X(), N(13));
  const Expression integrand = mul({x13, pow(tan(x14), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=14x^13*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 28), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 14),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 tetradecic x^13-factor] PV(x^13*tan^3(x^14)) on [0,1] = tan^2(1)/28 + "
        "(1/14)log|cos 1| (hand value (1/14)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^14)/14.
  const Expression h = make_add({
      make_mul({rational(1, 28), pow(tan(x14), N(2))}),
      make_mul({rational(1, 14),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x14)})})})});
  const Expression direct = make_add({
      mul({x13, tan(x14), pow(cos(x14), N(-2))}),
      mul({N(-1), x13, tan(x14)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 tetradecic x^13-factor] d/dx[F(x^14)/14] = "
        "x^13*tan(x^14)*sec^2(x^14) - x^13*tan(x^14) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,16384] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 28), pow(tan(N(16384)), N(2))}),
      make_mul({rational(1, 14),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(16384))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/14)F(16384)");
  // sec analogue on [0,1]: value (1/14)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x13, pow(cos(x14), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 28), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 28),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*sec^3(x^14) on [0,1] publishes PV = (1/14)F_sec(1)");
  // Product analogue: x^13*tan^2(x^14)*sec(x^14) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x13, pow(tan(x14), N(2)), pow(cos(x14), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 28), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 28),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^2(x^14)*sec(x^14) on [0,1] "
        "publishes PV = (1/14)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure tetradecics.
  check(status_is(definite_pv(mul({N(2), x13, pow(tan(x14), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetradecic x^13-factor] 2*x^13*tan^3(x^14) on [0,1] publishes PV (scale/(14a)=2/14)");
  const Expression shifted = make_add({mul({N(2), x14}), N(1)});
  check(status_is(definite_pv(mul({x13, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(2x^14+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x13, pow(tan(mul({N(-1), x14})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(-x^14) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (13 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x14), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^14) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x13, pow(tan(x14), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^129(x^14) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x13, pow(sin(x14), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*csc^3(x^14) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x13, pow(tan(x14), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^2(x^14) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x13, pow(tan(x14), N(2)), pow(cos(x14), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^2(x^14)*sec^2(x^14) (even net) "
        "stays a named refusal");
  const IntegrationResult x12_r =
      definite_pv(mul({make_pow(X(), N(12)), pow(tan(x14), N(3))}), N(0), N(1));
  check(x12_r.status == IntegrationStatus::Unevaluated &&
            x12_r.failure == FailureKind::NotSupported && !x12_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^12*tan^3(x^14) (prefactor != x^13) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x14, X()});
  const IntegrationResult lin_r = definite_pv(mul({x13, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14+x) stays a named refusal "
        "(linear term: du/dx=14x^13+1, x^13 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x14, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x13, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14+x^2) stays a named refusal "
        "(x^2 term: du/dx=14x^13+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x13, pow(tan(x14), N(2)), pow(cos(mul({N(2), x14})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^2(x^14)*sec(2x^14): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x13, pow(tan(x14), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^257(x^14) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 tetradecic x^13-factor] x^13*tan^3(x^14) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 pentadecic] Single faces on a pentadecic (degree-15)
// argument never close by the u-substitution. Completing the fifteenth
// power (shift y = x + c/(15a), where c is the x^14 coefficient)
// depresses a*x^15+c*x^14+d*x^13+e*x^12+f*x^11+g*x^10+h*x^9+k*x^8+m*x^7+
// n*x^6+p*x^5+q0*x^4+r0*x^3+s0*x^2+t0*x+b to a*y^15+q*y^13+r*y^12+
// s*y^11+t*y^10+v*y^9+w*y^8+z*y^7+d0*y^6+e0*y^5+f0*y^4+g0*y^3+h0*y^2+
// i0*y+d1; the Jacobian du/dy = 15a*y^14+13q*y^12+12r*y^11+11s*y^10+
// 10t*y^9+9v*y^8+8w*y^7+7z*y^6+6d0*y^5+5e0*y^4+4f0*y^3+3g0*y^2+2h0*y+i0
// is non-constant for every a != 0 (for pure a*x^15+b, dx/du =
// (1/(15a))*((u-b)/a)^(-14/15)), so after substitution the integrand
// is face^n(u) times a non-rational function of u and the face
// recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-29/15) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a pentadecic
// argument stays a named NotSupported refusal under PV -- no
// F(hi)-F(lo) value in x is licensed. Even orders and products fall
// through the odd-only, single-face slice and stay named refusals
// (the generic gate cannot prove the pentadecic lattice hit to claim
// Divergent).
void test_dec_fut05_pv_pentadecic_no_close() {
  const Expression x15 = make_pow(X(), N(15));
  const IntegrationResult tan3_x15 = definite_pv(pow(tan(x15), N(3)), N(0), N(1));
  check(tan3_x15.status == IntegrationStatus::Unevaluated &&
            tan3_x15.failure == FailureKind::NotSupported && !tan3_x15.resolved(),
        "[L-DEC-FUT-05 pentadecic] tan^3(x^15) on [0,1] stays a named refusal "
        "(dx/du = (1/15)*u^(-14/15), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x15, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] tan^3(x^15+1) on [0,1] stays a named refusal");
  // Shifted pure pentadecic 2x^15+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x15}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] tan(2x^15+1) on [0,1] stays a named refusal");
  // sec^3 on x^15+1.
  const Expression sec_arg = make_add({x15, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] sec^3(x^15+1) on [0,1] stays a named refusal");
  // csc^3 on x^15+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] csc^3(x^15+1) on [1/2,4] stays a named refusal");
  // General pentadecic: completing the fifteenth power shifts
  // x^15+x^14 by y = x + 1/15, leaving Jacobian 15y^14+... still
  // non-constant.
  const Expression general = make_add({x15, make_pow(X(), N(14))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] tan^3(x^15+x^14) on [0,1] stays a named refusal "
        "(completing the fifteenth power: shift y=x+1/15, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x15, make_pow(X(), N(14)), make_pow(X(), N(12)), make_pow(X(), N(10)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] tan^3(x^15+x^14+x^12+x^10+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x15), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] tan^129(x^15) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x15), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] 2*tan^3(x^15) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) pentadecic slice and stays
  // a named refusal: the generic gate cannot prove the pentadecic
  // lattice hit to claim Divergent, same as the tetradecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x15), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 pentadecic] tan^2(x^15) on [0,2] stays a named refusal (even order)");
  // Products on a pentadecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x15), N(2)), pow(cos(x15), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 pentadecic] tan^2(x^15)*sec(x^15) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x15), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic] tan^3(x^15) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 pentadecic x^14-factor cancellation] x^14*face(a*x^15+b)
// closes where the bare pentadecic face does not: du = 15a*x^14*dx, so
// the prefactor x^14 cancels the Jacobian exactly (x^14*dx = du/(15a))
// and the integral is (scale/(15a))*F(u) with F the ordinary
// antiderivative of the face product in u, at u(lo), u(hi). For
// x^14*tan^3(x^15) on [0,1] (u in [0,1], no pole) the value is
// (1/15)F(1) with F(u) = tan^2(u)/2 + log|cos u|, i.e.
// tan^2(1)/30 + (1/15)log|cos 1|; the antiderivative
// H(x) = F(x^15)/15 is verified by differentiation below
// (dH/dx = x^14*tan(x^15)*sec^2(x^15) - x^14*tan(x^15), the x^14
// analogue of the x^13*tan^3(x^14) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/15 scale. Even net
// order, straddling intervals, any lower-degree term in the
// pentadecic (du/dx != 15a*x^14), and the no-PV-flag channel stay
// refusals.
void test_dec_fut05_pv_pentadecic_x14_factor_cancellation() {
  const Expression x15 = make_pow(X(), N(15));
  const Expression x14 = make_pow(X(), N(14));
  const Expression integrand = mul({x14, pow(tan(x15), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=15x^14*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 30), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 15),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 pentadecic x^14-factor] PV(x^14*tan^3(x^15)) on [0,1] = tan^2(1)/30 + "
        "(1/15)log|cos 1| (hand value (1/15)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^15)/15.
  const Expression h = make_add({
      make_mul({rational(1, 30), pow(tan(x15), N(2))}),
      make_mul({rational(1, 15),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x15)})})})});
  const Expression direct = make_add({
      mul({x14, tan(x15), pow(cos(x15), N(-2))}),
      mul({N(-1), x14, tan(x15)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 pentadecic x^14-factor] d/dx[F(x^15)/15] = "
        "x^14*tan(x^15)*sec^2(x^15) - x^14*tan(x^15) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,32768] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 30), pow(tan(N(32768)), N(2))}),
      make_mul({rational(1, 15),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(32768))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/15)F(32768)");
  // sec analogue on [0,1]: value (1/15)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x14, pow(cos(x15), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 30), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 30),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*sec^3(x^15) on [0,1] publishes PV = (1/15)F_sec(1)");
  // Product analogue: x^14*tan^2(x^15)*sec(x^15) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x14, pow(tan(x15), N(2)), pow(cos(x15), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 30), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 30),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^2(x^15)*sec(x^15) on [0,1] "
        "publishes PV = (1/15)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure pentadecics.
  check(status_is(definite_pv(mul({N(2), x14, pow(tan(x15), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentadecic x^14-factor] 2*x^14*tan^3(x^15) on [0,1] publishes PV (scale/(15a)=2/15)");
  const Expression shifted = make_add({mul({N(2), x15}), N(1)});
  check(status_is(definite_pv(mul({x14, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(2x^15+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x14, pow(tan(mul({N(-1), x15})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(-x^15) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (14 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x15), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^15) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x14, pow(tan(x15), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^129(x^15) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x14, pow(sin(x15), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*csc^3(x^15) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x14, pow(tan(x15), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^2(x^15) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x14, pow(tan(x15), N(2)), pow(cos(x15), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^2(x^15)*sec^2(x^15) (even net) "
        "stays a named refusal");
  const IntegrationResult x13_r =
      definite_pv(mul({make_pow(X(), N(13)), pow(tan(x15), N(3))}), N(0), N(1));
  check(x13_r.status == IntegrationStatus::Unevaluated &&
            x13_r.failure == FailureKind::NotSupported && !x13_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^13*tan^3(x^15) (prefactor != x^14) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x15, X()});
  const IntegrationResult lin_r = definite_pv(mul({x14, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15+x) stays a named refusal "
        "(linear term: du/dx=15x^14+1, x^14 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x15, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x14, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15+x^2) stays a named refusal "
        "(x^2 term: du/dx=15x^14+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x14, pow(tan(x15), N(2)), pow(cos(mul({N(2), x15})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^2(x^15)*sec(2x^15): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x14, pow(tan(x15), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^257(x^15) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 pentadecic x^14-factor] x^14*tan^3(x^15) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 hexadecic] Single faces on a hexadecic (degree-16)
// argument never close by the u-substitution. Completing the sixteenth
// power (shift y = x + c/(16a), where c is the x^15 coefficient)
// depresses a*x^16+c*x^15+d*x^14+e*x^13+f*x^12+g*x^11+h*x^10+k*x^9+m*x^8+
// n*x^7+p*x^6+q0*x^5+r0*x^4+s0*x^3+t0*x^2+v0*x+b to a*y^16+p*y^14+
// q*y^13+r*y^12+s*y^11+t*y^10+v*y^9+w*y^8+z*y^7+d0*y^6+e0*y^5+f0*y^4+
// g0*y^3+h0*y^2+i0*y+j0; the Jacobian du/dy = 16a*y^15+14p*y^13+
// 13q*y^12+12r*y^11+11s*y^10+10t*y^9+9v*y^8+8w*y^7+7z*y^6+6d0*y^5+
// 5e0*y^4+4f0*y^3+3g0*y^2+2h0*y+i0 is non-constant for every a != 0
// (for pure a*x^16+b, dx/du = (1/(16a))*((u-b)/a)^(-15/16)), so after
// substitution the integrand is face^n(u) times a non-rational
// function of u and the face recurrences (rational in sin/cos of u)
// cannot absorb the (u-b)^(-31/16) terms that differentiating an
// F(u)-candidate introduces. Hence every odd-order single face on a
// hexadecic argument stays a named NotSupported refusal under PV -- no
// F(hi)-F(lo) value in x is licensed. Even orders and products fall
// through the odd-only, single-face slice and stay named refusals
// (the generic gate cannot prove the hexadecic lattice hit to claim
// Divergent).
void test_dec_fut05_pv_hexadecic_no_close() {
  const Expression x16 = make_pow(X(), N(16));
  const IntegrationResult tan3_x16 = definite_pv(pow(tan(x16), N(3)), N(0), N(1));
  check(tan3_x16.status == IntegrationStatus::Unevaluated &&
            tan3_x16.failure == FailureKind::NotSupported && !tan3_x16.resolved(),
        "[L-DEC-FUT-05 hexadecic] tan^3(x^16) on [0,1] stays a named refusal "
        "(dx/du = (1/16)*u^(-15/16), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x16, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] tan^3(x^16+1) on [0,1] stays a named refusal");
  // Shifted pure hexadecic 2x^16+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x16}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] tan(2x^16+1) on [0,1] stays a named refusal");
  // sec^3 on x^16+1.
  const Expression sec_arg = make_add({x16, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] sec^3(x^16+1) on [0,1] stays a named refusal");
  // csc^3 on x^16+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] csc^3(x^16+1) on [1/2,4] stays a named refusal");
  // General hexadecic: completing the sixteenth power shifts
  // x^16+x^15 by y = x + 1/16, leaving Jacobian 16y^15+... still
  // non-constant.
  const Expression general = make_add({x16, make_pow(X(), N(15))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] tan^3(x^16+x^15) on [0,1] stays a named refusal "
        "(completing the sixteenth power: shift y=x+1/16, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x16, make_pow(X(), N(15)), make_pow(X(), N(13)), make_pow(X(), N(11)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] tan^3(x^16+x^15+x^13+x^11+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x16), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] tan^129(x^16) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x16), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] 2*tan^3(x^16) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) hexadecic slice and stays
  // a named refusal: the generic gate cannot prove the hexadecic
  // lattice hit to claim Divergent, same as the pentadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x16), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 hexadecic] tan^2(x^16) on [0,2] stays a named refusal (even order)");
  // Products on a hexadecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x16), N(2)), pow(cos(x16), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 hexadecic] tan^2(x^16)*sec(x^16) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x16), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic] tan^3(x^16) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 heptadecic] Single faces on a heptadecic (degree-17)
// argument never close by the u-substitution. Completing the seventeenth
// power (shift y = x + c/(17a), where c is the x^16 coefficient)
// depresses a*x^17+c*x^16+d*x^15+e*x^14+f*x^13+g*x^12+h*x^11+k*x^10+
// m*x^9+n*x^8+p*x^7+q0*x^6+r0*x^5+s0*x^4+t0*x^3+v0*x^2+w0*x+b to
// a*y^17+p*y^15+q*y^14+r*y^13+s*y^12+t*y^11+v*y^10+w*y^9+z*y^8+
// d0*y^7+e0*y^6+f0*y^5+g0*y^4+h0*y^3+i0*y^2+j0*y+k0; the Jacobian
// du/dy = 17a*y^16+15p*y^14+14q*y^13+13r*y^12+12s*y^11+11t*y^10+
// 10v*y^9+9w*y^8+8z*y^7+7d0*y^6+6e0*y^5+5f0*y^4+4g0*y^3+3h0*y^2+
// 2i0*y+j0 is non-constant for every a != 0 (for pure a*x^17+b,
// dx/du = (1/(17a))*((u-b)/a)^(-16/17)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-33/17) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a heptadecic
// argument stays a named NotSupported refusal under PV -- no
// F(hi)-F(lo) value in x is licensed. Even orders and products fall
// through the odd-only, single-face slice and stay named refusals
// (the generic gate cannot prove the heptadecic lattice hit to claim
// Divergent).
void test_dec_fut05_pv_heptadecic_no_close() {
  const Expression x17 = make_pow(X(), N(17));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x17), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 heptadecic] tan^3(x^17) on [0,1] stays a named refusal "
        "(dx/du = (1/17)*u^(-16/17), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x17, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] tan^3(x^17+1) on [0,1] stays a named refusal");
  // Shifted pure heptadecic 2x^17+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x17}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] tan(2x^17+1) on [0,1] stays a named refusal");
  // sec^3 on x^17+1.
  const Expression sec_arg = make_add({x17, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] sec^3(x^17+1) on [0,1] stays a named refusal");
  // csc^3 on x^17+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] csc^3(x^17+1) on [1/2,4] stays a named refusal");
  // General heptadecic: completing the seventeenth power shifts
  // x^17+x^16 by y = x + 1/17, leaving Jacobian 17y^16+... still
  // non-constant.
  const Expression general = make_add({x17, make_pow(X(), N(16))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] tan^3(x^17+x^16) on [0,1] stays a named refusal "
        "(completing the seventeenth power: shift y=x+1/17, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x17, make_pow(X(), N(16)), make_pow(X(), N(14)), make_pow(X(), N(12)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] tan^3(x^17+x^16+x^14+x^12+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x17), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] tan^129(x^17) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x17), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] 2*tan^3(x^17) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) heptadecic slice and stays
  // a named refusal: the generic gate cannot prove the heptadecic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x17), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 heptadecic] tan^2(x^17) on [0,2] stays a named refusal (even order)");
  // Products on a heptadecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x17), N(2)), pow(cos(x17), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 heptadecic] tan^2(x^17)*sec(x^17) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x17), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic] tan^3(x^17) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 octodecic] Single faces on an octodecic (degree-18)
// argument never close by the u-substitution. Completing the
// eighteenth power (shift y = x + c/(18a), where c is the x^17
// coefficient) depresses a*x^18+c*x^17+d*x^16+e*x^15+f*x^14+g*x^13+
// h*x^12+k*x^11+m*x^10+n*x^9+p*x^8+q0*x^7+r0*x^6+s0*x^5+t0*x^4+
// v0*x^3+w0*x^2+z0*x+b to a*y^18+p*y^16+q*y^15+r*y^14+s*y^13+
// t*y^12+v*y^11+w*y^10+z*y^9+d0*y^8+e0*y^7+f0*y^6+g0*y^5+h0*y^4+
// i0*y^3+j0*y^2+k0*y+l0; the Jacobian du/dy = 18a*y^17+16p*y^15+
// 15q*y^14+14r*y^13+13s*y^12+12t*y^11+11v*y^10+10w*y^9+9z*y^8+
// 8d0*y^7+7e0*y^6+6f0*y^5+5g0*y^4+4h0*y^3+3i0*y^2+2j0*y+k0 is
// non-constant for every a != 0 (for pure a*x^18+b,
// dx/du = (1/(18a))*((u-b)/a)^(-17/18)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and the
// face recurrences (rational in sin/cos of u) cannot absorb the
// (u-b)^(-35/18) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on an octodecic
// argument stays a named NotSupported refusal under PV -- no
// F(hi)-F(lo) value in x is licensed. Even orders and products fall
// through the odd-only, single-face slice and stay named refusals
// (the generic gate cannot prove the octodecic lattice hit to claim
// Divergent).
void test_dec_fut05_pv_octodecic_no_close() {
  const Expression x18 = make_pow(X(), N(18));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x18), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 octodecic] tan^3(x^18) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-17/18), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x18, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] tan^3(x^18+1) on [0,1] stays a named refusal");
  // Shifted pure octodecic 2x^18+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x18}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] tan(2x^18+1) on [0,1] stays a named refusal");
  // sec^3 on x^18+1.
  const Expression sec_arg = make_add({x18, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] sec^3(x^18+1) on [0,1] stays a named refusal");
  // csc^3 on x^18+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] csc^3(x^18+1) on [1/2,4] stays a named refusal");
  // General octodecic: completing the eighteenth power shifts
  // x^18+x^17 by y = x + 1/18, leaving Jacobian 18y^17+... still
  // non-constant.
  const Expression general = make_add({x18, make_pow(X(), N(17))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] tan^3(x^18+x^17) on [0,1] stays a named refusal "
        "(completing the eighteenth power: shift y=x+1/18, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x18, make_pow(X(), N(17)), make_pow(X(), N(15)), make_pow(X(), N(13)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] tan^3(x^18+x^17+x^15+x^13+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x18), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] tan^129(x^18) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x18), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] 2*tan^3(x^18) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) octodecic slice and stays
  // a named refusal: the generic gate cannot prove the octodecic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x18), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 octodecic] tan^2(x^18) on [0,2] stays a named refusal (even order)");
  // Products on a octodecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x18), N(2)), pow(cos(x18), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 octodecic] tan^2(x^18)*sec(x^18) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x18), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic] tan^3(x^18) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 enneadecic] Single faces on an enneadecic (degree-19)
// argument never close by the u-substitution. Completing the
// nineteenth power (shift y = x + c/(19a), where c is the x^18
// coefficient) depresses a*x^19+c*x^18+d*x^17+e*x^16+f*x^15+g*x^14+
// h*x^13+k*x^12+m*x^11+n*x^10+p*x^9+q0*x^8+r0*x^7+s0*x^6+t0*x^5+
// v0*x^4+w0*x^3+z0*x^2+a0*x+b to a*y^19+p*y^17+q*y^16+r*y^15+
// s*y^14+t*y^13+v*y^12+w*y^11+z*y^10+d0*y^9+e0*y^8+f0*y^7+g0*y^6+
// h0*y^5+i0*y^4+j0*y^3+k0*y^2+l0*y+m0; the Jacobian du/dy =
// 19a*y^18+17p*y^16+16q*y^15+15r*y^14+14s*y^13+13t*y^12+12v*y^11+
// 11w*y^10+10z*y^9+9d0*y^8+8e0*y^7+7f0*y^6+6g0*y^5+5h0*y^4+
// 4i0*y^3+3j0*y^2+2k0*y+l0 is non-constant for every a != 0 (for pure
// a*x^19+b, dx/du = (1/(19a))*((u-b)/a)^(-18/19)), so after
// substitution the integrand is face^n(u) times a non-rational
// function of u and the face recurrences (rational in sin/cos of u)
// cannot absorb the (u-b)^(-37/19) terms that differentiating an
// F(u)-candidate introduces. Hence every odd-order single face on an
// enneadecic argument stays a named NotSupported refusal under PV --
// no F(hi)-F(lo) value in x is licensed. Even orders and products
// fall through the odd-only, single-face slice and stay named
// refusals (the generic gate cannot prove the enneadecic lattice hit
// to claim Divergent).
void test_dec_fut05_pv_enneadecic_no_close() {
  const Expression x19 = make_pow(X(), N(19));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x19), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 enneadecic] tan^3(x^19) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-18/19), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x19, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] tan^3(x^19+1) on [0,1] stays a named refusal");
  // Shifted pure enneadecic 2x^19+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x19}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] tan(2x^19+1) on [0,1] stays a named refusal");
  // sec^3 on x^19+1.
  const Expression sec_arg = make_add({x19, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] sec^3(x^19+1) on [0,1] stays a named refusal");
  // csc^3 on x^19+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] csc^3(x^19+1) on [1/2,4] stays a named refusal");
  // General enneadecic: completing the nineteenth power shifts
  // x^19+x^18 by y = x + 1/18, leaving Jacobian 19y^18+... still
  // non-constant.
  const Expression general = make_add({x19, make_pow(X(), N(18))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] tan^3(x^19+x^18) on [0,1] stays a named refusal "
        "(completing the nineteenth power: shift y=x+1/19, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x19, make_pow(X(), N(18)), make_pow(X(), N(16)), make_pow(X(), N(14)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] tan^3(x^19+x^18+x^16+x^14+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x19), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] tan^129(x^19) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x19), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] 2*tan^3(x^19) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) enneadecic slice and stays
  // a named refusal: the generic gate cannot prove the enneadecic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x19), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 enneadecic] tan^2(x^19) on [0,2] stays a named refusal (even order)");
  // Products on a enneadecic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x19), N(2)), pow(cos(x19), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 enneadecic] tan^2(x^19)*sec(x^19) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x19), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic] tan^3(x^19) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 icosaedic] Single faces on an icosaedic (degree-20)
// argument never close by the u-substitution. Completing the
// twentieth power (shift y = x + c/(20a), where c is the x^19
// coefficient) depresses a*x^20+c*x^19+d*x^18+e*x^17+f*x^16+g*x^15+
// h*x^14+k*x^13+m*x^12+n*x^11+p*x^10+q0*x^9+r0*x^8+s0*x^7+t0*x^6+
// v0*x^5+w0*x^4+z0*x^3+a0*x^2+b0*x+b to a*y^20+p*y^18+q*y^17+
// r*y^16+s*y^15+t*y^14+v*y^13+w*y^12+z*y^11+d0*y^10+e0*y^9+f0*y^8+
// g0*y^7+h0*y^6+i0*y^5+j0*y^4+k0*y^3+l0*y^2+m0*y+n0; the Jacobian
// du/dy = 20a*y^19+18p*y^17+17q*y^16+16r*y^15+15s*y^14+14t*y^13+
// 13v*y^12+12w*y^11+11z*y^10+10d0*y^9+9e0*y^8+8f0*y^7+7g0*y^6+
// 6h0*y^5+5i0*y^4+4j0*y^3+3k0*y^2+2l0*y+m0 is non-constant for
// every a != 0 (for pure a*x^20+b, dx/du =
// (1/(20a))*((u-b)/a)^(-19/20)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and
// the face recurrences (rational in sin/cos of u) cannot absorb
// the (u-b)^(-39/20) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on an icosaedic
// argument stays a named NotSupported refusal under PV -- no
// F(hi)-F(lo) value in x is licensed. Even orders and products
// fall through the odd-only, single-face slice and stay named
// refusals (the generic gate cannot prove the icosaedic lattice
// hit to claim Divergent).
void test_dec_fut05_pv_icosaedic_no_close() {
  const Expression x20 = make_pow(X(), N(20));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x20), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 icosaedic] tan^3(x^20) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-19/20), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x20, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] tan^3(x^20+1) on [0,1] stays a named refusal");
  // Shifted pure icosaedic 2x^20+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x20}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] tan(2x^20+1) on [0,1] stays a named refusal");
  // sec^3 on x^20+1.
  const Expression sec_arg = make_add({x20, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] sec^3(x^20+1) on [0,1] stays a named refusal");
  // csc^3 on x^20+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] csc^3(x^20+1) on [1/2,4] stays a named refusal");
  // General icosaedic: completing the twentieth power shifts
  // x^20+x^19 by y = x + 1/18, leaving Jacobian 20y^19+... still
  // non-constant.
  const Expression general = make_add({x20, make_pow(X(), N(19))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] tan^3(x^20+x^19) on [0,1] stays a named refusal "
        "(completing the twentieth power: shift y=x+1/20, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x20, make_pow(X(), N(19)), make_pow(X(), N(17)), make_pow(X(), N(15)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] tan^3(x^20+x^19+x^17+x^15+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x20), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] tan^129(x^20) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x20), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] 2*tan^3(x^20) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) icosaedic slice and stays
  // a named refusal: the generic gate cannot prove the icosaedic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x20), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 icosaedic] tan^2(x^20) on [0,2] stays a named refusal (even order)");
  // Products on a icosaedic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x20), N(2)), pow(cos(x20), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 icosaedic] tan^2(x^20)*sec(x^20) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x20), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic] tan^3(x^20) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 unicosaedic] Single faces on a unicosaedic
// (degree-21) argument never close by the u-substitution.
// Completing the twenty-first power (shift y = x + c/(21a), where
// c is the x^20 coefficient) depresses a*x^21+c*x^20+d*x^19+e*x^18+
// f*x^17+g*x^16+h*x^15+k*x^14+m*x^13+n*x^12+p*x^11+q0*x^10+r0*x^9+
// s0*x^8+t0*x^7+v0*x^6+w0*x^5+z0*x^4+a0*x^3+b0*x^2+c0*x+b to
// a*y^21+p*y^19+q*y^18+r*y^17+s*y^16+t*y^15+v*y^14+w*y^13+z*y^12+
// d0*y^11+e0*y^10+f0*y^9+g0*y^8+h0*y^7+i0*y^6+j0*y^5+k0*y^4+
// l0*y^3+m0*y^2+n0*y+p0; the Jacobian du/dy = 21a*y^20+19p*y^18+
// 18q*y^17+17r*y^16+16s*y^15+15t*y^14+14v*y^13+13w*y^12+12z*y^11+
// 11d0*y^10+10e0*y^9+9f0*y^8+8g0*y^7+7h0*y^6+6i0*y^5+5j0*y^4+
// 4k0*y^3+3l0*y^2+2m0*y+n0 is non-constant for every a != 0 (for
// pure a*x^21+b, dx/du = (1/(21a))*((u-b)/a)^(-20/21)), so after
// substitution the integrand is face^n(u) times a non-rational
// function of u and the face recurrences (rational in sin/cos of
// u) cannot absorb the (u-b)^(-41/21) terms that differentiating
// an F(u)-candidate introduces. Hence every odd-order single face
// on a unicosaedic argument stays a named NotSupported refusal
// under PV -- no F(hi)-F(lo) value in x is licensed. Even orders
// and products fall through the odd-only, single-face slice and
// stay named refusals (the generic gate cannot prove the
// unicosaedic lattice hit to claim Divergent).
void test_dec_fut05_pv_unicosaedic_no_close() {
  const Expression x21 = make_pow(X(), N(21));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x21), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 unicosaedic] tan^3(x^21) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-20/21), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x21, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] tan^3(x^21+1) on [0,1] stays a named refusal");
  // Shifted pure unicosaedic 2x^21+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x21}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] tan(2x^21+1) on [0,1] stays a named refusal");
  // sec^3 on x^21+1.
  const Expression sec_arg = make_add({x21, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] sec^3(x^21+1) on [0,1] stays a named refusal");
  // csc^3 on x^21+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] csc^3(x^21+1) on [1/2,4] stays a named refusal");
  // General unicosaedic: completing the twenty-first power shifts
  // x^21+x^20 by y = x + 1/18, leaving Jacobian 21y^20+... still
  // non-constant.
  const Expression general = make_add({x21, make_pow(X(), N(20))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] tan^3(x^21+x^20) on [0,1] stays a named refusal "
        "(completing the twenty-first power: shift y=x+1/21, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x21, make_pow(X(), N(20)), make_pow(X(), N(18)), make_pow(X(), N(16)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] tan^3(x^21+x^20+x^18+x^16+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x21), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] tan^129(x^21) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x21), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] 2*tan^3(x^21) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) unicosaedic slice and stays
  // a named refusal: the generic gate cannot prove the unicosaedic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x21), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 unicosaedic] tan^2(x^21) on [0,2] stays a named refusal (even order)");
  // Products on a unicosaedic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x21), N(2)), pow(cos(x21), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 unicosaedic] tan^2(x^21)*sec(x^21) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x21), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic] tan^3(x^21) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 vicosaedic] Single faces on a vicosaedic
// (degree-22) argument never close by the u-substitution.
// Completing the twenty-second power (shift y = x + c/(22a), where
// c is the x^21 coefficient) depresses a*x^22+c*x^21+d*x^20+e*x^19+
// f*x^18+g*x^17+h*x^16+k*x^15+m*x^14+n*x^13+p*x^12+q0*x^11+r0*x^10+
// s0*x^9+t0*x^8+v0*x^7+w0*x^6+z0*x^5+a0*x^4+b0*x^3+c0*x^2+d0*x+b to
// a*y^22+p*y^20+q*y^19+r*y^18+s*y^17+t*y^16+v*y^15+w*y^14+z*y^13+
// d1*y^12+e1*y^11+f1*y^10+g1*y^9+h1*y^8+i1*y^7+j1*y^6+k1*y^5+
// l1*y^4+m1*y^3+n1*y^2+p1*y+q1; the Jacobian du/dy = 22a*y^21+
// 20p*y^19+19q*y^18+18r*y^17+17s*y^16+16t*y^15+15v*y^14+14w*y^13+
// 13z*y^12+12d1*y^11+11e1*y^10+10f1*y^9+9g1*y^8+8h1*y^7+7i1*y^6+
// 6j1*y^5+5k1*y^4+4l1*y^3+3m1*y^2+2n1*y+p1 is non-constant for
// every a != 0 (for pure a*x^22+b, dx/du =
// (1/(22a))*((u-b)/a)^(-21/22)), so after substitution the
// integrand is face^n(u) times a non-rational function of u and
// the face recurrences (rational in sin/cos of u) cannot absorb
// the (u-b)^(-43/22) terms that differentiating an F(u)-candidate
// introduces. Hence every odd-order single face on a vicosaedic
// argument stays a named NotSupported refusal under PV -- no
// F(hi)-F(lo) value in x is licensed. Even orders and products
// fall through the odd-only, single-face slice and stay named
// refusals (the generic gate cannot prove the vicosaedic lattice
// hit to claim Divergent).
void test_dec_fut05_pv_vicosaedic_no_close() {
  const Expression x22 = make_pow(X(), N(22));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x22), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 vicosaedic] tan^3(x^22) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-21/22), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x22, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] tan^3(x^22+1) on [0,1] stays a named refusal");
  // Shifted pure vicosaedic 2x^22+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x22}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] tan(2x^22+1) on [0,1] stays a named refusal");
  // sec^3 on x^22+1.
  const Expression sec_arg = make_add({x22, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] sec^3(x^22+1) on [0,1] stays a named refusal");
  // csc^3 on x^22+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] csc^3(x^22+1) on [1/2,4] stays a named refusal");
  // General vicosaedic: completing the twenty-second power shifts
  // x^22+x^21 by y = x + 1/18, leaving Jacobian 22y^21+... still
  // non-constant.
  const Expression general = make_add({x22, make_pow(X(), N(21))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] tan^3(x^22+x^21) on [0,1] stays a named refusal "
        "(completing the twenty-second power: shift y=x+1/22, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x22, make_pow(X(), N(21)), make_pow(X(), N(19)), make_pow(X(), N(17)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] tan^3(x^22+x^21+x^19+x^17+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x22), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] tan^129(x^22) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x22), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] 2*tan^3(x^22) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) vicosaedic slice and stays
  // a named refusal: the generic gate cannot prove the vicosaedic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x22), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 vicosaedic] tan^2(x^22) on [0,2] stays a named refusal (even order)");
  // Products on a vicosaedic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x22), N(2)), pow(cos(x22), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 vicosaedic] tan^2(x^22)*sec(x^22) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x22), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic] tan^3(x^22) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 unvicosaedic] Single faces on an unvicosaedic
// (degree-23) argument never close by the u-substitution.
// Completing the twenty-third power (shift y = x + c/(23a), where
// c is the x^22 coefficient) depresses a*x^23+c*x^22+d*x^21+e*x^20+
// f*x^19+g*x^18+h*x^17+k*x^16+m*x^15+n*x^14+p*x^13+q0*x^12+r0*x^11+
// s0*x^10+t0*x^9+v0*x^8+w0*x^7+z0*x^6+a0*x^5+b0*x^4+c0*x^3+d0*x^2+
// e0*x+b to a*y^23+p*y^21+q*y^20+r*y^19+s*y^18+t*y^17+v*y^16+
// w*y^15+z*y^14+d1*y^13+e1*y^12+f1*y^11+g1*y^10+h1*y^9+i1*y^8+
// j1*y^7+k1*y^6+l1*y^5+m1*y^4+n1*y^3+p1*y^2+q1*y+r1; the Jacobian
// du/dy = 23a*y^22+21p*y^20+20q*y^19+19r*y^18+18s*y^17+17t*y^16+
// 16v*y^15+15w*y^14+14z*y^13+13d1*y^12+12e1*y^11+11f1*y^10+
// 10g1*y^9+9h1*y^8+8i1*y^7+7j1*y^6+6k1*y^5+5l1*y^4+4m1*y^3+
// 3n1*y^2+2p1*y+q1 is non-constant for every a != 0 (for pure
// a*x^23+b, dx/du = (1/(23a))*((u-b)/a)^(-22/23)), so after
// substitution the integrand is face^n(u) times a non-rational
// function of u and the face recurrences (rational in sin/cos of
// u) cannot absorb the (u-b)^(-45/23) terms that differentiating
// an F(u)-candidate introduces. Hence every odd-order single face
// on an unvicosaedic argument stays a named NotSupported refusal
// under PV -- no F(hi)-F(lo) value in x is licensed. Even orders
// and products fall through the odd-only, single-face slice and
// stay named refusals (the generic gate cannot prove the
// unvicosaedic lattice hit to claim Divergent).
void test_dec_fut05_pv_unvicosaedic_no_close() {
  const Expression x23 = make_pow(X(), N(23));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x23), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 unvicosaedic] tan^3(x^23) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-22/23), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x23, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] tan^3(x^23+1) on [0,1] stays a named refusal");
  // Shifted pure unvicosaedic 2x^23+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x23}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] tan(2x^23+1) on [0,1] stays a named refusal");
  // sec^3 on x^23+1.
  const Expression sec_arg = make_add({x23, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] sec^3(x^23+1) on [0,1] stays a named refusal");
  // csc^3 on x^23+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] csc^3(x^23+1) on [1/2,4] stays a named refusal");
  // General unvicosaedic: completing the twenty-third power shifts
  // x^23+x^22 by y = x + 1/18, leaving Jacobian 23y^22+... still
  // non-constant.
  const Expression general = make_add({x23, make_pow(X(), N(22))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] tan^3(x^23+x^22) on [0,1] stays a named refusal "
        "(completing the twenty-third power: shift y=x+1/23, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x23, make_pow(X(), N(22)), make_pow(X(), N(20)), make_pow(X(), N(18)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] tan^3(x^23+x^22+x^20+x^18+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x23), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] tan^129(x^23) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x23), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] 2*tan^3(x^23) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) unvicosaedic slice and stays
  // a named refusal: the generic gate cannot prove the unvicosaedic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x23), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 unvicosaedic] tan^2(x^23) on [0,2] stays a named refusal (even order)");
  // Products on a unvicosaedic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x23), N(2)), pow(cos(x23), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 unvicosaedic] tan^2(x^23)*sec(x^23) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x23), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic] tan^3(x^23) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 tetravicosaedic] Single faces on a
// tetravicosaedic (degree-24) argument never close by the
// u-substitution. Completing the twenty-fourth power (shift
// y = x + c/(24a), where c is the x^23 coefficient) depresses
// a*x^24+c*x^23+d*x^22+e*x^21+f*x^20+g*x^19+h*x^18+k*x^17+m*x^16+
// n*x^15+p*x^14+q0*x^13+r0*x^12+s0*x^11+t0*x^10+v0*x^9+w0*x^8+
// z0*x^7+a0*x^6+b0*x^5+c0*x^4+d0*x^3+e0*x^2+f0*x+b to
// a*y^24+p*y^22+q*y^21+r*y^20+s*y^19+t*y^18+v*y^17+w*y^16+
// z*y^15+d1*y^14+e1*y^13+f1*y^12+g1*y^11+h1*y^10+i1*y^9+j1*y^8+
// k1*y^7+l1*y^6+m1*y^5+n1*y^4+p1*y^3+q1*y^2+r1*y+s1; the Jacobian
// du/dy = 24a*y^23+22p*y^21+21q*y^20+20r*y^19+19s*y^18+18t*y^17+
// 17v*y^16+16w*y^15+15z*y^14+14d1*y^13+13e1*y^12+12f1*y^11+
// 11g1*y^10+10h1*y^9+9i1*y^8+8j1*y^7+7k1*y^6+6l1*y^5+5m1*y^4+
// 4n1*y^3+3p1*y^2+2q1*y+r1 is non-constant for every a != 0 (for
// pure a*x^24+b, dx/du = (1/(24a))*((u-b)/a)^(-23/24)), so after
// substitution the integrand is face^n(u) times a non-rational
// function of u and the face recurrences (rational in sin/cos of
// u) cannot absorb the (u-b)^(-47/24) terms that differentiating
// an F(u)-candidate introduces. Hence every odd-order single face
// on a tetravicosaedic argument stays a named NotSupported
// refusal under PV -- no F(hi)-F(lo) value in x is licensed.
// Even orders and products fall through the odd-only, single-face
// slice and stay named refusals (the generic gate cannot prove
// the tetravicosaedic lattice hit to claim Divergent).
void test_dec_fut05_pv_tetravicosaedic_no_close() {
  const Expression x24 = make_pow(X(), N(24));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x24), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic] tan^3(x^24) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-23/24), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x24, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] tan^3(x^24+1) on [0,1] stays a named refusal");
  // Shifted pure tetravicosaedic 2x^24+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x24}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] tan(2x^24+1) on [0,1] stays a named refusal");
  // sec^3 on x^24+1.
  const Expression sec_arg = make_add({x24, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] sec^3(x^24+1) on [0,1] stays a named refusal");
  // csc^3 on x^24+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] csc^3(x^24+1) on [1/2,4] stays a named refusal");
  // General tetravicosaedic: completing the twenty-fourth power shifts
  // x^24+x^23 by y = x + 1/18, leaving Jacobian 24y^23+... still
  // non-constant.
  const Expression general = make_add({x24, make_pow(X(), N(23))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] tan^3(x^24+x^23) on [0,1] stays a named refusal "
        "(completing the twenty-fourth power: shift y=x+1/24, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x24, make_pow(X(), N(23)), make_pow(X(), N(21)), make_pow(X(), N(19)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] tan^3(x^24+x^23+x^21+x^19+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x24), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] tan^129(x^24) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x24), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] 2*tan^3(x^24) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) tetravicosaedic slice and stays
  // a named refusal: the generic gate cannot prove the tetravicosaedic
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x24), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic] tan^2(x^24) on [0,2] stays a named refusal (even order)");
  // Products on a tetravicosaedic argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x24), N(2)), pow(cos(x24), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic] tan^2(x^24)*sec(x^24) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x24), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic] tan^3(x^24) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 pentavigesimal] Single faces on a
// pentavigesimal (degree-25) argument never close by the
// u-substitution. Completing the twenty-fifth power (shift
// y = x + c/(25a), where c is the x^24 coefficient) depresses
// a*x^25+c*x^24+d*x^23+e*x^22+f*x^21+g*x^20+h*x^19+k*x^18+m*x^17+
// n*x^16+p*x^15+q0*x^14+r0*x^13+s0*x^12+t0*x^11+v0*x^10+w0*x^9+
// z0*x^8+a0*x^7+b0*x^6+c0*x^5+d0*x^4+e0*x^3+f0*x^2+g0*x+b to
// a*y^25+p*y^23+q*y^22+r*y^21+s*y^20+t*y^19+v*y^18+w*y^17+
// z*y^16+d1*y^15+e1*y^14+f1*y^13+g1*y^12+h1*y^11+i1*y^10+
// j1*y^9+k1*y^8+l1*y^7+m1*y^6+n1*y^5+p1*y^4+q1*y^3+r1*y^2+
// s1*y+t1; the Jacobian du/dy = 25a*y^24+23p*y^22+22q*y^21+
// 21r*y^20+20s*y^19+19t*y^18+18v*y^17+17w*y^16+16z*y^15+
// 15d1*y^14+14e1*y^13+13f1*y^12+12g1*y^11+11h1*y^10+10i1*y^9+
// 9j1*y^8+8k1*y^7+7l1*y^6+6m1*y^5+5n1*y^4+4p1*y^3+3q1*y^2+
// 2r1*y+s1 is non-constant for every a != 0 (for pure
// a*x^25+b, dx/du = (1/(25a))*((u-b)/a)^(-24/25)), so after
// substitution the integrand is face^n(u) times a non-rational
// function of u and the face recurrences (rational in sin/cos
// of u) cannot absorb the (u-b)^(-49/25) terms that
// differentiating an F(u)-candidate introduces. Hence every
// odd-order single face on a pentavigesimal argument stays a
// named NotSupported refusal under PV -- no F(hi)-F(lo) value
// in x is licensed. Even orders and products fall through the
// odd-only, single-face slice and stay named refusals (the
// generic gate cannot prove the pentavigesimal lattice hit to
// claim Divergent).
void test_dec_fut05_pv_pentavigesimal_no_close() {
  const Expression x25 = make_pow(X(), N(25));
  const IntegrationResult tan3_x17 = definite_pv(pow(tan(x25), N(3)), N(0), N(1));
  check(tan3_x17.status == IntegrationStatus::Unevaluated &&
            tan3_x17.failure == FailureKind::NotSupported && !tan3_x17.resolved(),
        "[L-DEC-FUT-05 pentavigesimal] tan^3(x^25) on [0,1] stays a named refusal "
        "(dx/du = (1/18)*u^(-24/25), fractional power: substitution does not close)");
  const Expression shifted_tan = make_add({x25, N(1)});
  const IntegrationResult shifted_r = definite_pv(pow(tan(shifted_tan), N(3)), N(0), N(1));
  check(shifted_r.status == IntegrationStatus::Unevaluated &&
            shifted_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] tan^3(x^25+1) on [0,1] stays a named refusal");
  // Shifted pure pentavigesimal 2x^25+1, bare order 1; u reaches pi/2 in [0,1] (u in [1,3]).
  const Expression shifted = make_add({mul({N(2), x25}), N(1)});
  check(definite_pv(tan(shifted), N(0), N(1)).status == IntegrationStatus::Unevaluated &&
            definite_pv(tan(shifted), N(0), N(1)).failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] tan(2x^25+1) on [0,1] stays a named refusal");
  // sec^3 on x^25+1.
  const Expression sec_arg = make_add({x25, N(1)});
  const IntegrationResult sec3 = definite_pv(pow(cos(sec_arg), N(-3)), N(0), N(1));
  check(sec3.status == IntegrationStatus::Unevaluated &&
            sec3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] sec^3(x^25+1) on [0,1] stays a named refusal");
  // csc^3 on x^25+1 over [1/2,4]: u reaches pi (and beyond) inside.
  const IntegrationResult csc3 = definite_pv(pow(sin(sec_arg), N(-3)), rational(1, 2), N(4));
  check(csc3.status == IntegrationStatus::Unevaluated &&
            csc3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] csc^3(x^25+1) on [1/2,4] stays a named refusal");
  // General pentavigesimal: completing the twenty-fifth power shifts
  // x^25+x^24 by y = x + 1/18, leaving Jacobian 25y^24+... still
  // non-constant.
  const Expression general = make_add({x25, make_pow(X(), N(24))});
  const IntegrationResult general_r = definite_pv(pow(tan(general), N(3)), N(0), N(1));
  check(general_r.status == IntegrationStatus::Unevaluated &&
            general_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] tan^3(x^25+x^24) on [0,1] stays a named refusal "
        "(completing the twenty-fifth power: shift y=x+1/25, Jacobian still non-constant)");
  const Expression general_full = make_add(
      {x25, make_pow(X(), N(24)), make_pow(X(), N(22)), make_pow(X(), N(20)), X(), N(1)});
  const IntegrationResult general_full_r = definite_pv(pow(tan(general_full), N(3)), N(0), N(1));
  check(general_full_r.status == IntegrationStatus::Unevaluated &&
            general_full_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] tan^3(x^25+x^24+x^22+x^20+x+1) on [0,1] stays a named refusal");
  // Cap does not rescue: order 129 is within cap 255, Jacobian still open.
  const IntegrationResult tan129 = definite_pv(pow(tan(x25), N(129)), N(0), N(1));
  check(tan129.status == IntegrationStatus::Unevaluated &&
            tan129.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] tan^129(x^25) within cap 255 still refuses: Jacobian does not close");
  // Rational scale does not absorb the Jacobian either.
  const IntegrationResult scaled =
      definite_pv(mul({N(2), pow(tan(x25), N(3))}), N(0), N(1));
  check(scaled.status == IntegrationStatus::Unevaluated &&
            scaled.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] 2*tan^3(x^25) on [0,1] stays a named refusal");
  // Even order falls through the (odd-only) pentavigesimal slice and stays
  // a named refusal: the generic gate cannot prove the pentavigesimal
  // lattice hit to claim Divergent, same as the hexadecic pin.
  const IntegrationResult even_tan2 = definite_pv(pow(tan(x25), N(2)), N(0), N(2));
  check(even_tan2.status == IntegrationStatus::Unevaluated &&
            even_tan2.failure == FailureKind::NotSupported && !even_tan2.resolved(),
        "[L-DEC-FUT-05 pentavigesimal] tan^2(x^25) on [0,2] stays a named refusal (even order)");
  // Products on a pentavigesimal argument are outside the single-face slice.
  const IntegrationResult product = definite_pv(
      mul({pow(tan(x25), N(2)), pow(cos(x25), N(-1))}), N(0), N(1));
  check(product.status == IntegrationStatus::Unevaluated &&
            product.failure == FailureKind::NotSupported && !product.resolved(),
        "[L-DEC-FUT-05 pentavigesimal] tan^2(x^25)*sec(x^25) on [0,1] stays a named refusal "
        "(product on a non-affine argument)");
  // Default channel untouched: same named refusal without the PV flag.
  const IntegrationResult default_tan3 = definite(pow(tan(x25), N(3)), N(0), N(1));
  check(default_tan3.status == IntegrationStatus::Unevaluated &&
            default_tan3.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal] tan^3(x^25) without the flag keeps the named refusal");
}

// [L-DEC-FUT-05 hexadecic x^15-factor cancellation] x^15*face(a*x^16+b)
// closes where the bare hexadecic face does not: du = 16a*x^15*dx, so
// the prefactor x^15 cancels the Jacobian exactly (x^15*dx = du/(16a))
// and the integral is (scale/(16a))*F(u) with F the ordinary
// antiderivative of the face product in u, at u(lo), u(hi). For
// x^15*tan^3(x^16) on [0,1] (u in [0,1], no pole) the value is
// (1/16)F(1) with F(u) = tan^2(u)/2 + log|cos u|, i.e.
// tan^2(1)/32 + (1/16)log|cos 1|; the antiderivative
// H(x) = F(x^16)/16 is verified by differentiation below
// (dH/dx = x^15*tan(x^16)*sec^2(x^16) - x^15*tan(x^16), the x^15
// analogue of the x^14*tan^3(x^15) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/16 scale. Even net
// order, straddling intervals, any lower-degree term in the
// hexadecic (du/dx != 16a*x^15), and the no-PV-flag channel stay
// refusals.
void test_dec_fut05_pv_hexadecic_x15_factor_cancellation() {
  const Expression x16 = make_pow(X(), N(16));
  const Expression x15 = make_pow(X(), N(15));
  const Expression integrand = mul({x15, pow(tan(x16), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=16x^15*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 32), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 16),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 hexadecic x^15-factor] PV(x^15*tan^3(x^16)) on [0,1] = tan^2(1)/32 + "
        "(1/16)log|cos 1| (hand value (1/16)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^16)/16.
  const Expression h = make_add({
      make_mul({rational(1, 32), pow(tan(x16), N(2))}),
      make_mul({rational(1, 16),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x16)})})})});
  const Expression direct = make_add({
      mul({x15, tan(x16), pow(cos(x16), N(-2))}),
      mul({N(-1), x15, tan(x16)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 hexadecic x^15-factor] d/dx[F(x^16)/16] = "
        "x^15*tan(x^16)*sec^2(x^16) - x^15*tan(x^16) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,65536] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 32), pow(tan(N(65536)), N(2))}),
      make_mul({rational(1, 16),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(65536))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/16)F(65536)");
  // sec analogue on [0,1]: value (1/16)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x15, pow(cos(x16), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 32), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 32),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*sec^3(x^16) on [0,1] publishes PV = (1/16)F_sec(1)");
  // Product analogue: x^15*tan^2(x^16)*sec(x^16) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x15, pow(tan(x16), N(2)), pow(cos(x16), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 32), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 32),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^2(x^16)*sec(x^16) on [0,1] "
        "publishes PV = (1/16)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure hexadecics.
  check(status_is(definite_pv(mul({N(2), x15, pow(tan(x16), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 hexadecic x^15-factor] 2*x^15*tan^3(x^16) on [0,1] publishes PV (scale/(16a)=2/16)");
  const Expression shifted = make_add({mul({N(2), x16}), N(1)});
  check(status_is(definite_pv(mul({x15, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(2x^16+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x15, pow(tan(mul({N(-1), x16})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(-x^16) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (15 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x16), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^16) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x15, pow(tan(x16), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^129(x^16) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x15, pow(sin(x16), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*csc^3(x^16) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x15, pow(tan(x16), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^2(x^16) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x15, pow(tan(x16), N(2)), pow(cos(x16), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^2(x^16)*sec^2(x^16) (even net) "
        "stays a named refusal");
  const IntegrationResult x14_r =
      definite_pv(mul({make_pow(X(), N(14)), pow(tan(x16), N(3))}), N(0), N(1));
  check(x14_r.status == IntegrationStatus::Unevaluated &&
            x14_r.failure == FailureKind::NotSupported && !x14_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^14*tan^3(x^16) (prefactor != x^15) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x16, X()});
  const IntegrationResult lin_r = definite_pv(mul({x15, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16+x) stays a named refusal "
        "(linear term: du/dx=16x^15+1, x^15 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x16, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x15, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16+x^2) stays a named refusal "
        "(x^2 term: du/dx=16x^15+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x15, pow(tan(x16), N(2)), pow(cos(mul({N(2), x16})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^2(x^16)*sec(2x^16): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x15, pow(tan(x16), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^257(x^16) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 hexadecic x^15-factor] x^15*tan^3(x^16) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 heptadecic x^16-factor cancellation] x^16*face(a*x^17+b)
// closes where the bare heptadecic face does not: du = 17a*x^16*dx, so
// the prefactor x^16 cancels the Jacobian exactly (x^16*dx = du/(17a))
// and the integral is (scale/(17a))*F(u) with F the ordinary
// antiderivative of the face product in u, at u(lo), u(hi). For
// x^16*tan^3(x^17) on [0,1] (u in [0,1], no pole) the value is
// (1/17)F(1) with F(u) = tan^2(u)/2 + log|cos u|, i.e.
// tan^2(1)/34 + (1/17)log|cos 1|; the antiderivative
// H(x) = F(x^17)/17 is verified by differentiation below
// (dH/dx = x^16*tan(x^17)*sec^2(x^17) - x^16*tan(x^17), the x^16
// analogue of the x^15*tan^3(x^16) differentiation check). The sec
// and tan^2*sec product analogues use the same 1/17 scale. Even net
// order, straddling intervals, any lower-degree term in the
// heptadecic (du/dx != 17a*x^16), and the no-PV-flag channel stay
// refusals.
void test_dec_fut05_pv_heptadecic_x16_factor_cancellation() {
  const Expression x17 = make_pow(X(), N(17));
  const Expression x16 = make_pow(X(), N(16));
  const Expression integrand = mul({x16, pow(tan(x17), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=17x^16*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 34), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 17),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 heptadecic x^16-factor] PV(x^16*tan^3(x^17)) on [0,1] = tan^2(1)/34 + "
        "(1/17)log|cos 1| (hand value (1/17)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^17)/17.
  const Expression h = make_add({
      make_mul({rational(1, 34), pow(tan(x17), N(2))}),
      make_mul({rational(1, 17),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x17)})})})});
  const Expression direct = make_add({
      mul({x16, tan(x17), pow(cos(x17), N(-2))}),
      mul({N(-1), x16, tan(x17)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 heptadecic x^16-factor] d/dx[F(x^17)/17] = "
        "x^16*tan(x^17)*sec^2(x^17) - x^16*tan(x^17) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,131072] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 34), pow(tan(N(131072)), N(2))}),
      make_mul({rational(1, 17),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(131072))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/17)F(131072)");
  // sec analogue on [0,1]: value (1/17)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x16, pow(cos(x17), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 34), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 34),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*sec^3(x^17) on [0,1] publishes PV = (1/17)F_sec(1)");
  // Product analogue: x^16*tan^2(x^17)*sec(x^17) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x16, pow(tan(x17), N(2)), pow(cos(x17), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 34), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 34),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^2(x^17)*sec(x^17) on [0,1] "
        "publishes PV = (1/17)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure heptadecics.
  check(status_is(definite_pv(mul({N(2), x16, pow(tan(x17), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 heptadecic x^16-factor] 2*x^16*tan^3(x^17) on [0,1] publishes PV (scale/(17a)=2/17)");
  const Expression shifted = make_add({mul({N(2), x17}), N(1)});
  check(status_is(definite_pv(mul({x16, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(2x^17+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x16, pow(tan(mul({N(-1), x17})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(-x^17) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x17), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^17) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x16, pow(tan(x17), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^129(x^17) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x16, pow(sin(x17), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*csc^3(x^17) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x16, pow(tan(x17), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^2(x^17) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x16, pow(tan(x17), N(2)), pow(cos(x17), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^2(x^17)*sec^2(x^17) (even net) "
        "stays a named refusal");
  const IntegrationResult x15_r =
      definite_pv(mul({make_pow(X(), N(15)), pow(tan(x17), N(3))}), N(0), N(1));
  check(x15_r.status == IntegrationStatus::Unevaluated &&
            x15_r.failure == FailureKind::NotSupported && !x15_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^15*tan^3(x^17) (prefactor != x^16) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x17, X()});
  const IntegrationResult lin_r = definite_pv(mul({x16, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17+x) stays a named refusal "
        "(linear term: du/dx=17x^16+1, x^16 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x17, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x16, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17+x^2) stays a named refusal "
        "(x^2 term: du/dx=17x^16+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x16, pow(tan(x17), N(2)), pow(cos(mul({N(2), x17})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^2(x^17)*sec(2x^17): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x16, pow(tan(x17), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^257(x^17) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 heptadecic x^16-factor] x^16*tan^3(x^17) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_octodecic_x17_factor_cancellation() {
  const Expression x18 = make_pow(X(), N(18));
  const Expression x17 = make_pow(X(), N(17));
  const Expression integrand = mul({x17, pow(tan(x18), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=18x^17*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 36), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 18),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 octodecic x^17-factor] PV(x^17*tan^3(x^18)) on [0,1] = tan^2(1)/36 + "
        "(1/18)log|cos 1| (hand value (1/18)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^18)/18.
  const Expression h = make_add({
      make_mul({rational(1, 36), pow(tan(x18), N(2))}),
      make_mul({rational(1, 18),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x18)})})})});
  const Expression direct = make_add({
      mul({x17, tan(x18), pow(cos(x18), N(-2))}),
      mul({N(-1), x17, tan(x18)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 octodecic x^17-factor] d/dx[F(x^18)/18] = "
        "x^17*tan(x^18)*sec^2(x^18) - x^17*tan(x^18) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,262144] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 36), pow(tan(N(262144)), N(2))}),
      make_mul({rational(1, 18),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(262144))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/18)F(262144)");
  // sec analogue on [0,1]: value (1/18)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x17, pow(cos(x18), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 36), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 36),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*sec^3(x^18) on [0,1] publishes PV = (1/18)F_sec(1)");
  // Product analogue: x^17*tan^2(x^18)*sec(x^18) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x17, pow(tan(x18), N(2)), pow(cos(x18), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 36), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 36),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^2(x^18)*sec(x^18) on [0,1] "
        "publishes PV = (1/18)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure octodecics.
  check(status_is(definite_pv(mul({N(2), x17, pow(tan(x18), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octodecic x^17-factor] 2*x^17*tan^3(x^18) on [0,1] publishes PV (scale/(18a)=2/18)");
  const Expression shifted = make_add({mul({N(2), x18}), N(1)});
  check(status_is(definite_pv(mul({x17, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(2x^18+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x17, pow(tan(mul({N(-1), x18})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(-x^18) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x18), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octodecic x^17-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^18) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x17, pow(tan(x18), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^129(x^18) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x17, pow(sin(x18), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*csc^3(x^18) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x17, pow(tan(x18), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^2(x^18) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x17, pow(tan(x18), N(2)), pow(cos(x18), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^2(x^18)*sec^2(x^18) (even net) "
        "stays a named refusal");
  const IntegrationResult x16_r =
      definite_pv(mul({make_pow(X(), N(16)), pow(tan(x18), N(3))}), N(0), N(1));
  check(x16_r.status == IntegrationStatus::Unevaluated &&
            x16_r.failure == FailureKind::NotSupported && !x16_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^16*tan^3(x^18) (prefactor != x^17) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x18, X()});
  const IntegrationResult lin_r = definite_pv(mul({x17, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18+x) stays a named refusal "
        "(linear term: du/dx=18x^17+1, x^17 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x18, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x17, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18+x^2) stays a named refusal "
        "(x^2 term: du/dx=18x^17+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x17, pow(tan(x18), N(2)), pow(cos(mul({N(2), x18})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^2(x^18)*sec(2x^18): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x17, pow(tan(x18), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^257(x^18) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 octodecic x^17-factor] x^17*tan^3(x^18) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_enneadecic_x18_factor_cancellation() {
  const Expression x19 = make_pow(X(), N(19));
  const Expression x18 = make_pow(X(), N(18));
  const Expression integrand = mul({x18, pow(tan(x19), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=19x^18*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 38), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 19),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 enneadecic x^18-factor] PV(x^18*tan^3(x^19)) on [0,1] = tan^2(1)/38 + "
        "(1/19)log|cos 1| (hand value (1/19)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^19)/19.
  const Expression h = make_add({
      make_mul({rational(1, 38), pow(tan(x19), N(2))}),
      make_mul({rational(1, 19),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x19)})})})});
  const Expression direct = make_add({
      mul({x18, tan(x19), pow(cos(x19), N(-2))}),
      mul({N(-1), x18, tan(x19)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 enneadecic x^18-factor] d/dx[F(x^19)/19] = "
        "x^18*tan(x^19)*sec^2(x^19) - x^18*tan(x^19) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,524288] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 38), pow(tan(N(524288)), N(2))}),
      make_mul({rational(1, 19),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(524288))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/19)F(524288)");
  // sec analogue on [0,1]: value (1/19)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x18, pow(cos(x19), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 38), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 38),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*sec^3(x^19) on [0,1] publishes PV = (1/19)F_sec(1)");
  // Product analogue: x^18*tan^2(x^19)*sec(x^19) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x18, pow(tan(x19), N(2)), pow(cos(x19), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 38), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 38),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^2(x^19)*sec(x^19) on [0,1] "
        "publishes PV = (1/19)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure enneadecics.
  check(status_is(definite_pv(mul({N(2), x18, pow(tan(x19), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 enneadecic x^18-factor] 2*x^18*tan^3(x^19) on [0,1] publishes PV (scale/(19a)=2/19)");
  const Expression shifted = make_add({mul({N(2), x19}), N(1)});
  check(status_is(definite_pv(mul({x18, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(2x^19+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x18, pow(tan(mul({N(-1), x19})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(-x^19) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x19), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^19) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x18, pow(tan(x19), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^129(x^19) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x18, pow(sin(x19), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*csc^3(x^19) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x18, pow(tan(x19), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^2(x^19) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x18, pow(tan(x19), N(2)), pow(cos(x19), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^2(x^19)*sec^2(x^19) (even net) "
        "stays a named refusal");
  const IntegrationResult x17_r =
      definite_pv(mul({make_pow(X(), N(17)), pow(tan(x19), N(3))}), N(0), N(1));
  check(x17_r.status == IntegrationStatus::Unevaluated &&
            x17_r.failure == FailureKind::NotSupported && !x17_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^17*tan^3(x^19) (prefactor != x^18) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x19, X()});
  const IntegrationResult lin_r = definite_pv(mul({x18, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19+x) stays a named refusal "
        "(linear term: du/dx=19x^18+1, x^18 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x19, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x18, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19+x^2) stays a named refusal "
        "(x^2 term: du/dx=19x^18+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x18, pow(tan(x19), N(2)), pow(cos(mul({N(2), x19})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^2(x^19)*sec(2x^19): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x18, pow(tan(x19), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^257(x^19) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 enneadecic x^18-factor] x^18*tan^3(x^19) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_icosaedic_x19_factor_cancellation() {
  const Expression x20 = make_pow(X(), N(20));
  const Expression x19 = make_pow(X(), N(19));
  const Expression integrand = mul({x19, pow(tan(x20), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=20x^19*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 40), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 20),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 icosaedic x^19-factor] PV(x^19*tan^3(x^20)) on [0,1] = tan^2(1)/40 + "
        "(1/20)log|cos 1| (hand value (1/20)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^20)/20.
  const Expression h = make_add({
      make_mul({rational(1, 40), pow(tan(x20), N(2))}),
      make_mul({rational(1, 20),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x20)})})})});
  const Expression direct = make_add({
      mul({x19, tan(x20), pow(cos(x20), N(-2))}),
      mul({N(-1), x19, tan(x20)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 icosaedic x^19-factor] d/dx[F(x^20)/20] = "
        "x^19*tan(x^20)*sec^2(x^20) - x^19*tan(x^20) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,1048576] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 40), pow(tan(N(1048576)), N(2))}),
      make_mul({rational(1, 20),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1048576))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/20)F(1048576)");
  // sec analogue on [0,1]: value (1/20)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x19, pow(cos(x20), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 40), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 40),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*sec^3(x^20) on [0,1] publishes PV = (1/20)F_sec(1)");
  // Product analogue: x^19*tan^2(x^20)*sec(x^20) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x19, pow(tan(x20), N(2)), pow(cos(x20), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 40), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 40),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^2(x^20)*sec(x^20) on [0,1] "
        "publishes PV = (1/20)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure icosaedics.
  check(status_is(definite_pv(mul({N(2), x19, pow(tan(x20), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 icosaedic x^19-factor] 2*x^19*tan^3(x^20) on [0,1] publishes PV (scale/(20a)=2/20)");
  const Expression shifted = make_add({mul({N(2), x20}), N(1)});
  check(status_is(definite_pv(mul({x19, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(2x^20+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x19, pow(tan(mul({N(-1), x20})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(-x^20) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x20), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^20) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x19, pow(tan(x20), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^129(x^20) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x19, pow(sin(x20), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*csc^3(x^20) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x19, pow(tan(x20), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^2(x^20) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x19, pow(tan(x20), N(2)), pow(cos(x20), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^2(x^20)*sec^2(x^20) (even net) "
        "stays a named refusal");
  const IntegrationResult x18_r =
      definite_pv(mul({make_pow(X(), N(18)), pow(tan(x20), N(3))}), N(0), N(1));
  check(x18_r.status == IntegrationStatus::Unevaluated &&
            x18_r.failure == FailureKind::NotSupported && !x18_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^18*tan^3(x^20) (prefactor != x^19) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x20, X()});
  const IntegrationResult lin_r = definite_pv(mul({x19, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20+x) stays a named refusal "
        "(linear term: du/dx=20x^19+1, x^19 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x20, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x19, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20+x^2) stays a named refusal "
        "(x^2 term: du/dx=20x^19+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x19, pow(tan(x20), N(2)), pow(cos(mul({N(2), x20})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^2(x^20)*sec(2x^20): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x19, pow(tan(x20), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^257(x^20) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 icosaedic x^19-factor] x^19*tan^3(x^20) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_unicosaedic_x20_factor_cancellation() {
  const Expression x21 = make_pow(X(), N(21));
  const Expression x20 = make_pow(X(), N(20));
  const Expression integrand = mul({x20, pow(tan(x21), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=21x^20*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 42), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 21),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] PV(x^20*tan^3(x^21)) on [0,1] = tan^2(1)/42 + "
        "(1/21)log|cos 1| (hand value (1/21)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^21)/21.
  const Expression h = make_add({
      make_mul({rational(1, 42), pow(tan(x21), N(2))}),
      make_mul({rational(1, 21),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x21)})})})});
  const Expression direct = make_add({
      mul({x20, tan(x21), pow(cos(x21), N(-2))}),
      mul({N(-1), x20, tan(x21)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] d/dx[F(x^21)/21] = "
        "x^20*tan(x^21)*sec^2(x^21) - x^20*tan(x^21) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,2097152] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 42), pow(tan(N(2097152)), N(2))}),
      make_mul({rational(1, 21),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(2097152))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/21)F(2097152)");
  // sec analogue on [0,1]: value (1/21)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x20, pow(cos(x21), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 42), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 42),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*sec^3(x^21) on [0,1] publishes PV = (1/21)F_sec(1)");
  // Product analogue: x^20*tan^2(x^21)*sec(x^21) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x20, pow(tan(x21), N(2)), pow(cos(x21), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 42), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 42),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^2(x^21)*sec(x^21) on [0,1] "
        "publishes PV = (1/21)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure unicosaedics.
  check(status_is(definite_pv(mul({N(2), x20, pow(tan(x21), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] 2*x^20*tan^3(x^21) on [0,1] publishes PV (scale/(21a)=2/21)");
  const Expression shifted = make_add({mul({N(2), x21}), N(1)});
  check(status_is(definite_pv(mul({x20, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(2x^21+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x20, pow(tan(mul({N(-1), x21})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(-x^21) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x21), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^21) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x20, pow(tan(x21), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^129(x^21) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x20, pow(sin(x21), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*csc^3(x^21) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x20, pow(tan(x21), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^2(x^21) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x20, pow(tan(x21), N(2)), pow(cos(x21), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^2(x^21)*sec^2(x^21) (even net) "
        "stays a named refusal");
  const IntegrationResult x19_r =
      definite_pv(mul({make_pow(X(), N(19)), pow(tan(x21), N(3))}), N(0), N(1));
  check(x19_r.status == IntegrationStatus::Unevaluated &&
            x19_r.failure == FailureKind::NotSupported && !x19_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^19*tan^3(x^21) (prefactor != x^20) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x21, X()});
  const IntegrationResult lin_r = definite_pv(mul({x20, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21+x) stays a named refusal "
        "(linear term: du/dx=21x^20+1, x^20 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x21, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x20, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21+x^2) stays a named refusal "
        "(x^2 term: du/dx=21x^20+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x20, pow(tan(x21), N(2)), pow(cos(mul({N(2), x21})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^2(x^21)*sec(2x^21): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x20, pow(tan(x21), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^257(x^21) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 unicosaedic x^20-factor] x^20*tan^3(x^21) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_vicosaedic_x21_factor_cancellation() {
  const Expression x22 = make_pow(X(), N(22));
  const Expression x21 = make_pow(X(), N(21));
  const Expression integrand = mul({x21, pow(tan(x22), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=22x^21*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 44), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 22),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] PV(x^21*tan^3(x^22)) on [0,1] = tan^2(1)/44 + "
        "(1/22)log|cos 1| (hand value (1/22)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^22)/22.
  const Expression h = make_add({
      make_mul({rational(1, 44), pow(tan(x22), N(2))}),
      make_mul({rational(1, 22),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x22)})})})});
  const Expression direct = make_add({
      mul({x21, tan(x22), pow(cos(x22), N(-2))}),
      mul({N(-1), x21, tan(x22)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] d/dx[F(x^22)/22] = "
        "x^21*tan(x^22)*sec^2(x^22) - x^21*tan(x^22) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,4194304] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 44), pow(tan(N(4194304)), N(2))}),
      make_mul({rational(1, 22),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(4194304))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/22)F(4194304)");
  // sec analogue on [0,1]: value (1/22)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x21, pow(cos(x22), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 44), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 44),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*sec^3(x^22) on [0,1] publishes PV = (1/22)F_sec(1)");
  // Product analogue: x^21*tan^2(x^22)*sec(x^22) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x21, pow(tan(x22), N(2)), pow(cos(x22), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 44), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 44),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^2(x^22)*sec(x^22) on [0,1] "
        "publishes PV = (1/22)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure vicosaedics.
  check(status_is(definite_pv(mul({N(2), x21, pow(tan(x22), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] 2*x^21*tan^3(x^22) on [0,1] publishes PV (scale/(22a)=2/22)");
  const Expression shifted = make_add({mul({N(2), x22}), N(1)});
  check(status_is(definite_pv(mul({x21, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(2x^22+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x21, pow(tan(mul({N(-1), x22})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(-x^22) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x22), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^22) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x21, pow(tan(x22), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^129(x^22) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x21, pow(sin(x22), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*csc^3(x^22) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x21, pow(tan(x22), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^2(x^22) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x21, pow(tan(x22), N(2)), pow(cos(x22), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^2(x^22)*sec^2(x^22) (even net) "
        "stays a named refusal");
  const IntegrationResult x20_r =
      definite_pv(mul({make_pow(X(), N(20)), pow(tan(x22), N(3))}), N(0), N(1));
  check(x20_r.status == IntegrationStatus::Unevaluated &&
            x20_r.failure == FailureKind::NotSupported && !x20_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^20*tan^3(x^22) (prefactor != x^21) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x22, X()});
  const IntegrationResult lin_r = definite_pv(mul({x21, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22+x) stays a named refusal "
        "(linear term: du/dx=22x^21+1, x^21 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x22, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x21, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22+x^2) stays a named refusal "
        "(x^2 term: du/dx=22x^21+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x21, pow(tan(x22), N(2)), pow(cos(mul({N(2), x22})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^2(x^22)*sec(2x^22): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x21, pow(tan(x22), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^257(x^22) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 vicosaedic x^21-factor] x^21*tan^3(x^22) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_unvicosaedic_x22_factor_cancellation() {
  const Expression x23 = make_pow(X(), N(23));
  const Expression x22 = make_pow(X(), N(22));
  const Expression integrand = mul({x22, pow(tan(x23), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=23x^22*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 46), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 23),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] PV(x^22*tan^3(x^23)) on [0,1] = tan^2(1)/46 + "
        "(1/23)log|cos 1| (hand value (1/23)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^23)/23.
  const Expression h = make_add({
      make_mul({rational(1, 46), pow(tan(x23), N(2))}),
      make_mul({rational(1, 23),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x23)})})})});
  const Expression direct = make_add({
      mul({x22, tan(x23), pow(cos(x23), N(-2))}),
      mul({N(-1), x22, tan(x23)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] d/dx[F(x^23)/23] = "
        "x^22*tan(x^23)*sec^2(x^23) - x^22*tan(x^23) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,8388608] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 46), pow(tan(N(8388608)), N(2))}),
      make_mul({rational(1, 23),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(8388608))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/23)F(8388608)");
  // sec analogue on [0,1]: value (1/23)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x22, pow(cos(x23), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 46), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 46),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*sec^3(x^23) on [0,1] publishes PV = (1/23)F_sec(1)");
  // Product analogue: x^22*tan^2(x^23)*sec(x^23) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x22, pow(tan(x23), N(2)), pow(cos(x23), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 46), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 46),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^2(x^23)*sec(x^23) on [0,1] "
        "publishes PV = (1/23)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure unvicosaedics.
  check(status_is(definite_pv(mul({N(2), x22, pow(tan(x23), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] 2*x^22*tan^3(x^23) on [0,1] publishes PV (scale/(23a)=2/23)");
  const Expression shifted = make_add({mul({N(2), x23}), N(1)});
  check(status_is(definite_pv(mul({x22, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(2x^23+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x22, pow(tan(mul({N(-1), x23})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(-x^23) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x23), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^23) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x22, pow(tan(x23), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^129(x^23) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x22, pow(sin(x23), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*csc^3(x^23) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x22, pow(tan(x23), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^2(x^23) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x22, pow(tan(x23), N(2)), pow(cos(x23), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^2(x^23)*sec^2(x^23) (even net) "
        "stays a named refusal");
  const IntegrationResult x21_r =
      definite_pv(mul({make_pow(X(), N(21)), pow(tan(x23), N(3))}), N(0), N(1));
  check(x21_r.status == IntegrationStatus::Unevaluated &&
            x21_r.failure == FailureKind::NotSupported && !x21_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^21*tan^3(x^23) (prefactor != x^22) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x23, X()});
  const IntegrationResult lin_r = definite_pv(mul({x22, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23+x) stays a named refusal "
        "(linear term: du/dx=23x^22+1, x^22 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x23, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x22, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23+x^2) stays a named refusal "
        "(x^2 term: du/dx=23x^22+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x22, pow(tan(x23), N(2)), pow(cos(mul({N(2), x23})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^2(x^23)*sec(2x^23): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x22, pow(tan(x23), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^257(x^23) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 unvicosaedic x^22-factor] x^22*tan^3(x^23) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_tetravicosaedic_x23_factor_cancellation() {
  const Expression x24 = make_pow(X(), N(24));
  const Expression x23 = make_pow(X(), N(23));
  const Expression integrand = mul({x23, pow(tan(x24), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=24x^23*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 48), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 24),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] PV(x^23*tan^3(x^24)) on [0,1] = tan^2(1)/48 + "
        "(1/24)log|cos 1| (hand value (1/24)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^24)/24.
  const Expression h = make_add({
      make_mul({rational(1, 48), pow(tan(x24), N(2))}),
      make_mul({rational(1, 24),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x24)})})})});
  const Expression direct = make_add({
      mul({x23, tan(x24), pow(cos(x24), N(-2))}),
      mul({N(-1), x23, tan(x24)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] d/dx[F(x^24)/24] = "
        "x^23*tan(x^24)*sec^2(x^24) - x^23*tan(x^24) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,16777216] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 48), pow(tan(N(16777216)), N(2))}),
      make_mul({rational(1, 24),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(16777216))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/24)F(16777216)");
  // sec analogue on [0,1]: value (1/24)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x23, pow(cos(x24), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 48), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 48),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*sec^3(x^24) on [0,1] publishes PV = (1/24)F_sec(1)");
  // Product analogue: x^23*tan^2(x^24)*sec(x^24) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x23, pow(tan(x24), N(2)), pow(cos(x24), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 48), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 48),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^2(x^24)*sec(x^24) on [0,1] "
        "publishes PV = (1/24)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure tetravicosaedics.
  check(status_is(definite_pv(mul({N(2), x23, pow(tan(x24), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] 2*x^23*tan^3(x^24) on [0,1] publishes PV (scale/(24a)=2/24)");
  const Expression shifted = make_add({mul({N(2), x24}), N(1)});
  check(status_is(definite_pv(mul({x23, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(2x^24+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x23, pow(tan(mul({N(-1), x24})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(-x^24) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x24), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^24) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x23, pow(tan(x24), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^129(x^24) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x23, pow(sin(x24), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*csc^3(x^24) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x23, pow(tan(x24), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^2(x^24) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x23, pow(tan(x24), N(2)), pow(cos(x24), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^2(x^24)*sec^2(x^24) (even net) "
        "stays a named refusal");
  const IntegrationResult x22_r =
      definite_pv(mul({make_pow(X(), N(22)), pow(tan(x24), N(3))}), N(0), N(1));
  check(x22_r.status == IntegrationStatus::Unevaluated &&
            x22_r.failure == FailureKind::NotSupported && !x22_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^22*tan^3(x^24) (prefactor != x^23) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x24, X()});
  const IntegrationResult lin_r = definite_pv(mul({x23, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24+x) stays a named refusal "
        "(linear term: du/dx=24x^23+1, x^23 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x24, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x23, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24+x^2) stays a named refusal "
        "(x^2 term: du/dx=24x^23+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x23, pow(tan(x24), N(2)), pow(cos(mul({N(2), x24})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^2(x^24)*sec(2x^24): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x23, pow(tan(x24), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^257(x^24) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 tetravicosaedic x^23-factor] x^23*tan^3(x^24) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

void test_dec_fut05_pv_pentavigesimal_x24_factor_cancellation() {
  const Expression x25 = make_pow(X(), N(25));
  const Expression x24 = make_pow(X(), N(24));
  const Expression integrand = mul({x24, pow(tan(x25), N(3))});
  const IntegrationResult r = definite_pv(integrand, N(0), N(1));
  check(status_is(r, IntegrationStatus::PrincipalValueOnly) && r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25) on [0,1] with PV publishes "
        "PrincipalValueOnly (Jacobian cancellation du=25x^24*dx)");
  const Expression expected = make_add({
      make_mul({rational(1, 50), pow(tan(N(1)), N(2))}),
      make_mul({rational(1, 25),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(1))})})})});
  check(r.resolved() && equivalent(r.value, expected),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] PV(x^24*tan^3(x^25)) on [0,1] = tan^2(1)/50 + "
        "(1/25)log|cos 1| (hand value (1/25)F(1)) ");
  // Independent verification by differentiation of H(x) = F(x^25)/25.
  const Expression h = make_add({
      make_mul({rational(1, 50), pow(tan(x25), N(2))}),
      make_mul({rational(1, 25),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(x25)})})})});
  const Expression direct = make_add({
      mul({x24, tan(x25), pow(cos(x25), N(-2))}),
      mul({N(-1), x24, tan(x25)})});
  check(equivalent(differentiate(h, X()), direct),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] d/dx[F(x^25)/25] = "
        "x^24*tan(x^25)*sec^2(x^25) - x^24*tan(x^25) (verified by differentiation)");
  // Pole interior in u on [0,2]: u in [0,33554432] contains pi/2.
  const IntegrationResult pole_r = definite_pv(integrand, N(0), N(2));
  const Expression pole_expected = make_add({
      make_mul({rational(1, 50), pow(tan(N(33554432)), N(2))}),
      make_mul({rational(1, 25),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(N(33554432))})})})});
  check(status_is(pole_r, IntegrationStatus::PrincipalValueOnly) && pole_r.resolved() &&
            equivalent(pole_r.value, pole_expected),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25) on [0,2] (pole pi/2 in u) "
        "publishes PV = (1/25)F(33554432)");
  // sec analogue on [0,1]: value (1/25)F_sec(1).
  const auto body = [](const Expression& at) {
    return make_mul({make_add({N(1), sin(at)}), pow(cos(at), N(-1))});
  };
  const IntegrationResult sec_r =
      definite_pv(mul({x24, pow(cos(x25), N(-3))}), N(0), N(1));
  const Expression sec_expected = make_add({
      make_mul({rational(1, 50), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(1, 50),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(sec_r, IntegrationStatus::PrincipalValueOnly) && sec_r.resolved() &&
            equivalent(sec_r.value, sec_expected),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*sec^3(x^25) on [0,1] publishes PV = (1/25)F_sec(1)");
  // Product analogue: x^24*tan^2(x^25)*sec(x^25) has u-space
  // F(u) = (1/2)sec(u)tan(u) - (1/2)log|(1+sin u)/cos u|.
  const IntegrationResult product_r =
      definite_pv(mul({x24, pow(tan(x25), N(2)), pow(cos(x25), N(-1))}), N(0), N(1));
  const Expression product_expected = make_add({
      make_mul({rational(1, 50), pow(cos(N(1)), N(-1)), tan(N(1))}),
      make_mul({rational(-1, 50),
                make_fn(FnKind::Log, {make_fn(FnKind::Abs, {body(N(1))})})})});
  check(status_is(product_r, IntegrationStatus::PrincipalValueOnly) && product_r.resolved() &&
            equivalent(product_r.value, product_expected),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^2(x^25)*sec(x^25) on [0,1] "
        "publishes PV = (1/25)F(1) (product in u)");
  // Scaled, shifted, negative-branch and a<0 pure pentavigesimals.
  check(status_is(definite_pv(mul({N(2), x24, pow(tan(x25), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] 2*x^24*tan^3(x^25) on [0,1] publishes PV (scale/(25a)=2/25)");
  const Expression shifted = make_add({mul({N(2), x25}), N(1)});
  check(status_is(definite_pv(mul({x24, pow(tan(shifted), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(2x^25+1) on [0,1] publishes PV (a=2, b=1)");
  check(status_is(definite_pv(integrand, N(-1), N(0)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25) on [-1,0] publishes PV (u: 1 to 0)");
  check(status_is(definite_pv(mul({x24, pow(tan(mul({N(-1), x25})), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(-x^25) on [0,1] publishes PV (a=-1)");
  // Repeated-x spelling of the same prefactor (16 factors).
  check(status_is(definite_pv(mul({X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), X(), pow(tan(x25), N(3))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*x*tan^3(x^25) on [0,1] publishes PV");
  // Cap 255 in u-space: order 129 is within cap.
  check(status_is(definite_pv(mul({x24, pow(tan(x25), N(129))}), N(0), N(1)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^129(x^25) within cap 255 publishes PV");
  // csc endpoint: u_lo=0 is a {k*pi} pole on the boundary -> Divergent.
  check(status_is(definite_pv(mul({x24, pow(sin(x25), N(-3))}), N(0), N(1)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*csc^3(x^25) on [0,1]: pole at u=0 on the "
        "boundary stays Divergent");
  // Refusals.
  const IntegrationResult even_r = definite_pv(mul({x24, pow(tan(x25), N(2))}), N(0), N(1));
  check(even_r.status == IntegrationStatus::Unevaluated &&
            even_r.failure == FailureKind::NotSupported && !even_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^2(x^25) (even order) stays a named refusal");
  const IntegrationResult even_product_r = definite_pv(
      mul({x24, pow(tan(x25), N(2)), pow(cos(x25), N(-2))}), N(0), N(2));
  check(even_product_r.status == IntegrationStatus::Unevaluated &&
            even_product_r.failure == FailureKind::NotSupported && !even_product_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^2(x^25)*sec^2(x^25) (even net) "
        "stays a named refusal");
  const IntegrationResult x23_r =
      definite_pv(mul({make_pow(X(), N(23)), pow(tan(x25), N(3))}), N(0), N(1));
  check(x23_r.status == IntegrationStatus::Unevaluated &&
            x23_r.failure == FailureKind::NotSupported && !x23_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^23*tan^3(x^25) (prefactor != x^24) stays a named refusal");
  const IntegrationResult straddle_r = definite_pv(integrand, N(-1), N(1));
  check(straddle_r.status == IntegrationStatus::Unevaluated &&
            straddle_r.failure == FailureKind::NotSupported && !straddle_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25) on [-1,1] (straddling 0) "
        "stays a named refusal");
  const Expression lin = make_add({x25, X()});
  const IntegrationResult lin_r = definite_pv(mul({x24, pow(tan(lin), N(3))}), N(0), N(1));
  check(lin_r.status == IntegrationStatus::Unevaluated &&
            lin_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25+x) stays a named refusal "
        "(linear term: du/dx=25x^24+1, x^24 does not cancel the Jacobian)");
  const Expression quad_term = make_add({x25, make_pow(X(), N(2))});
  const IntegrationResult quad_r = definite_pv(mul({x24, pow(tan(quad_term), N(3))}), N(0), N(1));
  check(quad_r.status == IntegrationStatus::Unevaluated &&
            quad_r.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25+x^2) stays a named refusal "
        "(x^2 term: du/dx=25x^24+2x)");
  const IntegrationResult mismatched_r = definite_pv(
      mul({x24, pow(tan(x25), N(2)), pow(cos(mul({N(2), x25})), N(-1))}), N(0), N(1));
  check(mismatched_r.status == IntegrationStatus::Unevaluated &&
            mismatched_r.failure == FailureKind::NotSupported && !mismatched_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^2(x^25)*sec(2x^25): different "
        "arguments stay a named refusal");
  const IntegrationResult over_cap_r = definite_pv(mul({x24, pow(tan(x25), N(257))}), N(0), N(1));
  check(over_cap_r.status == IntegrationStatus::Unevaluated &&
            over_cap_r.failure == FailureKind::NotSupported && !over_cap_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^257(x^25) above cap 255 stays a named refusal");
  const IntegrationResult default_r = definite(integrand, N(0), N(1));
  check(default_r.status == IntegrationStatus::Unevaluated &&
            default_r.failure == FailureKind::NotSupported && !default_r.resolved(),
        "[L-DEC-FUT-05 pentavigesimal x^24-factor] x^24*tan^3(x^25) without the PV flag stays "
        "Unevaluated/NotSupported (no PV publication without the flag)");
}

// [L-DEC-FUT-05 explosive both-lattice products] sin^p*cos^-p collapses
// EXACTLY to tan^p (sin^p/cos^p), and cos^p*sin^-p to cot^p: the generic
// sin^p*cos^q lifting doubled the antiderivative size per step, so
// sin^33*cos^-33 hit the work budget (~6 s, refused) instead of publishing.
// The closed-form rewrite delegates to the single-face tan/cot machinery;
// the published value must equal the tan^33 PV on the same interval, and
// the analogue antiderivative for tan^3 is verified by differentiation.
void test_dec_fut05_pv_sin_pow_cos_minus_pow() {
  const IntegrationResult sin33_cos_m33 = definite_pv(
      mul({pow(sin(X()), N(33)), pow(cos(X()), N(-33))}), N(0), rational(8, 5));
  check(status_is(sin33_cos_m33, IntegrationStatus::PrincipalValueOnly) && sin33_cos_m33.resolved(),
        "[L-DEC-FUT-05 explosive] sin^33*cos^-33 on [0,8/5] publishes PrincipalValueOnly "
        "(closed form tan^33, not budget refusal)");
  const IntegrationResult tan33 = definite_pv(pow(tan(X()), N(33)), N(0), rational(8, 5));
  check(sin33_cos_m33.resolved() && tan33.resolved() && equivalent(sin33_cos_m33.value, tan33.value),
        "[L-DEC-FUT-05 explosive] PV(sin^33*cos^-33) == PV(tan^33) on [0,8/5]");
  check(sin33_cos_m33.resolved() &&
            format(sin33_cos_m33.value).find("pow(tan(8/5),32)") != std::string::npos,
        "[L-DEC-FUT-05 explosive] PV(sin^33*cos^-33) carries the tan^32(8/5)/32 leading term");
  // Differentiation verification of the antiderivative shape (tan^3 analogue):
  // d/du [tan^2(u)/2 + log|cos u|] = tan^3(u) = sin^3(u)*cos^-3(u).
  const Expression tan3_antideriv = make_add(
      {mul({rational(1, 2), pow(tan(X()), N(2))}),
       make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(X())})})});
  // d/du tan^2/2 = tan*sec^2 and d/du log|cos| = -tan; together tan*sec^2 - tan
  // = tan^3 = sin^3*cos^-3 (sec^2-1 = tan^2), checked in the direct form
  // differentiate produces (equivalent() does not prove sec^2-1 = tan^2).
  check(equivalent(differentiate(tan3_antideriv, X()),
                   make_add({make_mul({tan(X()), pow(cos(X()), N(-2))}),
                             make_mul({N(-1), tan(X())})})),
        "[L-DEC-FUT-05 explosive] d/dx [tan^2/2 + log|cos x|] = tan*sec^2 - tan "
        "(verified by differentiation)");
  // Mirror: cos^33*sin^-33 = cot^33 on the {k*pi} lattice.
  const IntegrationResult cos33_sin_m33 = definite_pv(
      mul({pow(cos(X()), N(33)), pow(sin(X()), N(-33))}), rational(1, 2), N(4));
  const IntegrationResult cot33 = definite_pv(pow(tan(X()), N(-33)), rational(1, 2), N(4));
  check(status_is(cos33_sin_m33, IntegrationStatus::PrincipalValueOnly) &&
            cos33_sin_m33.resolved() && cot33.resolved() &&
            equivalent(cos33_sin_m33.value, cot33.value),
        "[L-DEC-FUT-05 explosive] cos^33*sin^-33 == PV(cot^33) on [1/2,4]");
  // Affine argument: same collapse, scaled by 1/2 (argument 2x).
  check(status_is(definite_pv(mul({pow(sin(mul({N(2), X()})), N(33)),
                                   pow(cos(mul({N(2), X()})), N(-33))}),
                              N(0), rational(4, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 explosive] sin^33(2x)*cos^-33(2x) on [0,4/5] publishes (affine)");
  // >2 faces now publish via the net sin^p*cos^q reduction: net (33,-31)
  // is the sin^33*cos^-31 case, odd on the cos lattice. Non-affine
  // arguments stay named refusals.
  const IntegrationResult three_faces = definite_pv(
      mul({pow(sin(X()), N(33)), pow(cos(X()), N(-33)), pow(cos(X()), N(2))}), N(0), rational(8, 5));
  check(status_is(three_faces, IntegrationStatus::PrincipalValueOnly) && three_faces.resolved(),
        "[L-DEC-FUT-05 explosive] three faces sin^33*cos^-33*cos^2 publish (net 33,-31)");
  const IntegrationResult two_face_same_net = definite_pv(
      mul({pow(sin(X()), N(33)), pow(cos(X()), N(-31))}), N(0), rational(8, 5));
  check(three_faces.resolved() && two_face_same_net.resolved() &&
            equivalent(three_faces.value, two_face_same_net.value),
        "[L-DEC-FUT-05 explosive] PV(three faces) == PV(sin^33*cos^-31) (same net)");
  const IntegrationResult non_affine = definite_pv(
      mul({pow(sin(make_pow(X(), N(2))), N(33)), pow(cos(make_pow(X(), N(2))), N(-33))}),
      N(0), rational(8, 5));
  check(non_affine.status == IntegrationStatus::Unevaluated &&
            non_affine.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 explosive] sin^33(x^2)*cos^-33(x^2): non-affine stays a named refusal");
  // Default channel untouched: sin^33*cos^-33 without the flag stays PROVEN Divergent.
  check(status_is(definite(mul({pow(sin(X()), N(33)), pow(cos(X()), N(-33))}), N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 explosive] sin^33*cos^-33 without the flag stays PROVEN Divergent");
}

// [L-DEC-FUT-05 residual p != -q] sin^p*cos^-q (p,q>0, q odd) and the mirror
// cos^q*sin^-p, reduced LINEARLY by 2 in one exponent (see lattice_f in
// integrate.cpp): each step adds one boundary term instead of branching,
// so sin^33*cos^-31 publishes where the lifting recursion hit the work
// budget. Hand values: F(sin^3/cos) = -log|cos| - sin^2/2 (d/dx: tan - sin*cos
// = sin^3/cos); F(cos^3/sin) = log|sin| + cos^2/2. The 33/31 leading terms
// come from the tan^31 / cot^31 single-face bases at the intermediate step.
void test_dec_fut05_pv_sin_pow_cos_minus_q() {
  const IntegrationResult sin3_cos_m1 = definite_pv(
      mul({pow(sin(X()), N(3)), pow(cos(X()), N(-1))}), N(0), rational(8, 5));
  const Expression f_sin3_hi = make_add({
      make_mul({N(-1), make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(rational(8, 5))})})}),
      make_mul({rational(-1, 2), pow(sin(rational(8, 5)), N(2))})});
  check(status_is(sin3_cos_m1, IntegrationStatus::PrincipalValueOnly) &&
            sin3_cos_m1.resolved() && equivalent(sin3_cos_m1.value, f_sin3_hi),
        "[L-DEC-FUT-05 p!=-q] PV(sin^3*cos^-1) = -log|cos(8/5)| - sin^2(8/5)/2 (hand antiderivative)");
  const Expression f_sin3 = make_add({
      make_mul({N(-1), make_fn(FnKind::Log, {make_fn(FnKind::Abs, {cos(X())})})}),
      make_mul({rational(-1, 2), pow(sin(X()), N(2))})});
  check(equivalent(differentiate(f_sin3, X()),
                   make_add({tan(X()), make_mul({N(-1), mul({sin(X()), cos(X())})})})),
        "[L-DEC-FUT-05 p!=-q] d/dx[-log|cos x| - sin^2(x)/2] = tan(x) - sin(x)cos(x) (= sin^3/cos)");
  const IntegrationResult cos3_sin_m1 = definite_pv(
      mul({pow(cos(X()), N(3)), pow(sin(X()), N(-1))}), rational(1, 2), N(4));
  const auto cos3_f = [](const Expression& at) {
    return make_add({make_fn(FnKind::Log, {make_fn(FnKind::Abs, {sin(at)})}),
                     make_mul({rational(1, 2), pow(cos(at), N(2))})});
  };
  check(status_is(cos3_sin_m1, IntegrationStatus::PrincipalValueOnly) && cos3_sin_m1.resolved() &&
            equivalent(cos3_sin_m1.value,
                       make_add({cos3_f(N(4)), make_mul({N(-1), cos3_f(rational(1, 2))})})),
        "[L-DEC-FUT-05 p!=-q] PV(cos^3*sin^-1) = [log|sin| + cos^2/2]_{1/2}^4 (hand antiderivative)");
  const IntegrationResult sin33_cos_m31 = definite_pv(
      mul({pow(sin(X()), N(33)), pow(cos(X()), N(-31))}), N(0), rational(8, 5));
  check(status_is(sin33_cos_m31, IntegrationStatus::PrincipalValueOnly) && sin33_cos_m31.resolved(),
        "[L-DEC-FUT-05 p!=-q] sin^33*cos^-31 on [0,8/5] publishes PrincipalValueOnly (linear reduction)");
  check(sin33_cos_m31.resolved() &&
            format(sin33_cos_m31.value).find("pow(tan(8/5),30)") != std::string::npos,
        "[L-DEC-FUT-05 p!=-q] PV(sin^33*cos^-31) carries the tan^30(8/5) term from the tan^31 base");
  check(status_is(definite_pv(mul({pow(sin(mul({N(2), X()})), N(33)),
                                   pow(cos(mul({N(2), X()})), N(-31))}),
                              N(0), rational(4, 5)),
                  IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 p!=-q] sin^33(2x)*cos^-31(2x) on [0,4/5] publishes (affine)");
  const IntegrationResult cos33_sin_m31 = definite_pv(
      mul({pow(cos(X()), N(33)), pow(sin(X()), N(-31))}), rational(1, 2), N(4));
  check(status_is(cos33_sin_m31, IntegrationStatus::PrincipalValueOnly) && cos33_sin_m31.resolved(),
        "[L-DEC-FUT-05 p!=-q] cos^33*sin^-31 on [1/2,4] publishes PrincipalValueOnly (mirror)");
  check(cos33_sin_m31.resolved() &&
            format(cos33_sin_m31.value).find("pow(tan(4),-30)") != std::string::npos,
        "[L-DEC-FUT-05 p!=-q] PV(cos^33*sin^-31) carries the cot^30(4) term from the cot^31 base");
  // Refusals / true divergences kept.
  check(status_is(definite_pv(mul({pow(sin(X()), N(33)), pow(cos(X()), N(-32))}), N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 p!=-q] sin^33*cos^-32 (even cos order) stays true Divergent");
  const IntegrationResult non_affine = definite_pv(
      mul({pow(sin(make_pow(X(), N(2))), N(33)), pow(cos(make_pow(X(), N(2))), N(-31))}),
      N(0), rational(8, 5));
  check(non_affine.status == IntegrationStatus::Unevaluated &&
            non_affine.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 p!=-q] sin^33(x^2)*cos^-31(x^2): non-affine stays a named refusal");
  const IntegrationResult three_faces = definite_pv(
      mul({pow(sin(X()), N(33)), pow(cos(X()), N(-31)), pow(sin(X()), N(2))}), N(0), rational(8, 5));
  check(status_is(three_faces, IntegrationStatus::PrincipalValueOnly) && three_faces.resolved(),
        "[L-DEC-FUT-05 p!=-q] three faces sin^33*cos^-31*sin^2 publish (net 35,-31)");
  check(status_is(definite(mul({pow(sin(X()), N(33)), pow(cos(X()), N(-31))}), N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 p!=-q] sin^33*cos^-31 without the flag stays PROVEN Divergent");
}

// [L-DEC-FUT-05 residual >2 faces] tan^2*sec*csc factors to the net
// sin*cos^-3 (tan^2 -> (2,-2), sec -> (0,-1), csc -> (-1,0)), with
// F(u) = (1/2)sec^2(u) (d/du: sin*cos^-3). On [1/2,4] both pole lattices
// are present (pi/2 and pi interior); the sin lattice cancels in the net
// form, leaving the odd cos-lattice order. The antiderivative is verified
// independently by differentiation. >2-face products that cannot reduce
// (different arguments, non-affine) stay named refusals.
void test_dec_fut05_pv_product_more_than_two_faces() {
  group("dec_fut05_pv_product_more_than_two_faces");
  const Expression integrand = mul({pow(tan(X()), N(2)), pow(cos(X()), N(-1)), pow(sin(X()), N(-1))});
  const IntegrationResult both = definite_pv(integrand, rational(1, 2), N(4));
  check(status_is(both, IntegrationStatus::PrincipalValueOnly) && both.resolved(),
        "[L-DEC-FUT-05 >2] tan^2*sec*csc on [1/2,4] (both lattices) publishes PrincipalValueOnly");
  check(both.resolved() && equivalent(both.value,
                                      make_add({make_mul({rational(1, 2), pow(cos(N(4)), N(-2))}),
                                                make_mul({rational(-1, 2), pow(cos(rational(1, 2)), N(-2))})})),
        "[L-DEC-FUT-05 >2] PV(tan^2*sec*csc) = (1/2)[sec^2(4) - sec^2(1/2)]");
  check(equivalent(differentiate(make_mul({rational(1, 2), pow(cos(X()), N(-2))}), X()),
                   mul({sin(X()), pow(cos(X()), N(-3))})),
        "[L-DEC-FUT-05 >2] d/dx[(1/2)cos^-2 x] = sin(x)*cos^-3(x) (net form, by differentiation)");
  check(status_is(definite_pv(integrand, N(0), rational(8, 5)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 >2] tan^2*sec*csc on [0,8/5] publishes PrincipalValueOnly");
  check(status_is(definite(integrand, rational(1, 2), N(4)), IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 >2] tan^2*sec*csc without the flag stays PROVEN Divergent");
  // Entire net (p,q >= 0, e.g. sin^2*cos^2*tan = sin^3*cos) has no pole,
  // so the PV gate never engages; it stays on the normal route (residual).
  check(status_is(definite_pv(mul({pow(sin(X()), N(2)), pow(cos(X()), N(2)), tan(X())}), N(0), rational(8, 5)),
                  IntegrationStatus::Unevaluated),
        "[L-DEC-FUT-05 >2] sin^2*cos^2*tan (entire net) stays Unevaluated (no PV gate)");
  // Affine argument: same net, scaled by 1/2.
  const Expression affine = mul({pow(tan(mul({N(2), X()})), N(2)), pow(cos(mul({N(2), X()})), N(-1)),
                                 pow(sin(mul({N(2), X()})), N(-1))});
  check(status_is(definite_pv(affine, N(0), rational(4, 5)), IntegrationStatus::PrincipalValueOnly),
        "[L-DEC-FUT-05 >2] tan^2(2x)*sec(2x)*csc(2x) on [0,4/5] publishes (affine)");
  // Even net order on the cos lattice: true divergence, not a refusal.
  check(status_is(definite_pv(mul({pow(tan(X()), N(2)), pow(cos(X()), N(-2)), pow(sin(X()), N(-1))}),
                              N(0), rational(8, 5)),
                  IntegrationStatus::Divergent),
        "[L-DEC-FUT-05 >2] tan^2*sec^2*csc (net cos order 4) stays true Divergent");
  // Cannot reduce: faces on different arguments stay a named refusal.
  const IntegrationResult mismatched = definite_pv(
      mul({pow(tan(X()), N(2)), pow(cos(mul({N(2), X()})), N(-1)), pow(sin(X()), N(-1))}), N(0), rational(8, 5));
  check(mismatched.status == IntegrationStatus::Unevaluated && mismatched.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 >2] tan^2(x)*sec(2x)*csc(x): different arguments stay a named refusal");
  const IntegrationResult non_affine = definite_pv(
      mul({pow(tan(make_pow(X(), N(2))), N(2)), pow(cos(make_pow(X(), N(2))), N(-1)),
           pow(sin(make_pow(X(), N(2))), N(-1))}), N(0), rational(8, 5));
  check(non_affine.status == IntegrationStatus::Unevaluated && non_affine.failure == FailureKind::NotSupported,
        "[L-DEC-FUT-05 >2] tan^2(x^2)*sec(x^2)*csc(x^2): non-affine stays a named refusal");
}

// --- integrate_call: ponto de entrada unificado (despacho 0/1/N faixas) -----------------------
// Paridade byte-a-byte com as faces que ele despacha: o roteamento mora na
// biblioteca (adaptador/REPL monta o pedido, nao decide a face).
void test_integrate_call_despacha_faces() {
  const Expression integrand = make_fn(FnKind::Sin, {X()});
  const IntegrationResult via_call = integrate_call(IntegrateCall{integrand, X(), {}, {}, {}});
  const IntegrationResult direct = integrate(integrand, X());
  check(via_call.status == direct.status && expr_equal(via_call.value, direct.value),
        "integrate_call sem faixas == integrate() (indefinida)");

  const IntegrationResult def_call =
      integrate_call(IntegrateCall{X(), {}, {IteratedRange{X(), N(1), N(2)}}, {}, {}});
  const IntegrationResult def_direct = integrate_definite(X(), IteratedRange{X(), N(1), N(2)});
  check(def_call.status == def_direct.status && expr_equal(def_call.value, def_direct.value) &&
            value_equals_rational(def_call, 3, 2),
        "integrate_call com 1 faixa == integrate_definite() (∫₁² x dx = 3/2)");

  const IntegrationResult it_call = integrate_call(
      IntegrateCall{mul({X(), symbol("y")}), {},
                    {IteratedRange{X(), N(0), N(1)}, IteratedRange{symbol("y"), N(0), N(1)}}, {}, {}});
  const IntegrationResult it_direct = integrate_iterated(
      mul({X(), symbol("y")}),
      {IteratedRange{X(), N(0), N(1)}, IteratedRange{symbol("y"), N(0), N(1)}});
  check(it_call.status == it_direct.status && expr_equal(it_call.value, it_direct.value) &&
            value_equals_rational(it_call, 1, 4),
        "integrate_call com 2 faixas == integrate_iterated() (∫₀¹∫₀¹ xy = 1/4)");
}


}  // namespace

// --- [DEFNAMED] CAUSA nomeada da recusa DEFINIDA -------------------------------------------------
// Medição que motivou o canal: na tela do dono, intg(log(x^2-a^2),x,0,2) devolvia apenas "operacao nao
// suportada", identico ao de outros sitios de recusa. Cada causa abaixo tem literal proprio e o pin
// verifica o LITERAL, não só a classe: ausência de nome era o defeito, e trocar um motivo por outro sem
// notar seria exatamente a deriva que este arquivo existe para impedir.
// Derivações à mao:
//   * exp(x^2) em [0,1]: sem primitiva elementar verificada pelo oraculo -> no_verified_primitive.
//   * log(x^2-a^2) com 'a' simbolico em [0,2]: dominio real depende do sinal de a; nenhuma forma pode
//     ser certificada -> closed_form_not_certified.
void test_defnamed_causas_distintas() {
  const Expression a = symmath::symbol("a");
  const Expression b = symmath::symbol("b");

  // ATUALIZADO: exp(x^2) agora fecha via erfi (G&R 2.15x, row_erf_gauss
  // generalizada); o definido [0,1] sai pela FTC com primitiva confirmada.
  const IntegrationResult r_no_primitive = definite(exp(pow(X(), 2)), N(0), N(1));
  check(r_no_primitive.resolved(),
        "exp(x^2) em [0,1]: Closed via erfi (G&R 2.15x)");

  /* [FTC-PARAM/ORDEM-DO-DONO] Este golden MUDOU por ordem direta do dono: antes a FTC paramétrica
   * não existia e bordas 'a','b' em log(x) caiam em symbolic_bounds_not_rational SEM tentar a forma.
   * Agora: primitiva de oráculo verificada ⇒ F(b)−F(a) é PUBLICADA como expressão paramétrica
   * (ConditionalUnchecked + formal_substitution para integrando fora do gate de continuidade em ℝ).
   * A recusa SymbolicBounds PERMANECE nos caminhos sem prova (polo de catálogo, colisão de borda,
   * sem primitiva) — o que mudou é exatamente a capacidade ordenada. Testemunha WL: Integrate[Log[u],
   * {u,a,b}] = b Log[b] − a Log[a] − b + a (Mathematica 12.3 medido). */
  const IntegrationResult r_symbolic = definite(log(X()), a, b);
  check(r_symbolic.status == IntegrationStatus::ConditionalUnchecked && r_symbolic.resolved() &&
            r_symbolic.refusal == DefiniteRefusal::FormalSubstitutionUnverified &&
            std::string(definite_refusal_name(r_symbolic.refusal)) == "formal_substitution",
        "bordas simbolicas 'a','b' em log: F(b)-F(a) publicada como condicional-não-verificada "
        "(ordem do dono substituiu a recusa SymbolicBounds nesta fatia)");

  /* [FORMAL] Parametro livre presente => a substituicao F(b)-F(a) e PUBLICADA como expressao
   * condicional (decisao do dono: escrever a forma nao exige hipotese; o que se recusa érotulá-la de
   * valor exato). O pin agora fixa status ConditionalUnchecked + causa tipada + valor presente. */
  const IntegrationResult r_formal =
      definite(log(add({pow(X(), 2), mul({N(-1), pow(a, 2)})})), N(0), N(2));
  check(r_formal.status == IntegrationStatus::ConditionalUnchecked && r_formal.resolved() &&
            r_formal.refusal == DefiniteRefusal::FormalSubstitutionUnverified &&
            std::string(definite_refusal_name(r_formal.refusal)) == "formal_substitution",
        "log(x^2-a^2) em [0,2] com 'a' simbolico: expressao formal publicada como condicional "
        "(nao '[exato]', nem ausencia)");
  check(r_formal.failure == FailureKind::None,
        "publicacao formal nao e recusa: FailureKind permanece None");

  /* Tudo numerico e ainda assim fora do dominio real => nao ha parametro para conditionar; a recusa
   * nomeada continua sendo a resposta correta (integrando complexo em toda a faixa). */
  const IntegrationResult r_nonreal = definite(log(add({pow(X(), 2), N(-9)})), N(0), N(2));
  check(r_nonreal.refusal == DefiniteRefusal::ClosedFormNotCertified &&
            std::string(definite_refusal_name(r_nonreal.refusal)) == "closed_form_not_certified",
        "log(x^2-9) em [0,2] (numerico, integrando complexo): recusa NOMEADA "
        "closed_form_not_certified");

  /* Nome total: todo valor do enum tem literal, inclusive None — presentation nunca recebe nulo. */
  check(std::string(definite_refusal_name(DefiniteRefusal::None)) == "none",
        "definite_refusal_name(None) == \"none\": ausencia de causa tem literal, nao string nula");

  /* O literal precisa CABER no canal de apresentacao (SYM_UI_MAX_QUAL = 32 bytes da interface). Um
   * nome mais longo que o canal volta truncado na tela — medido antes desta regra:
   * "<closed_form_not_certified_over_>". Este pin impede a reintroducao. */
  check(std::strlen(definite_refusal_name(DefiniteRefusal::ClosedFormNotCertified)) <= 32u,
        "nome da causa cabe no canal de qualifier (<= 32 bytes): sem truncamento na tela");
}

// Borda negativa chega CANONICAMENTE como neg(literal); antes do fold no gate, try_rational() nao
// dobrava essa forma e a recusa saía com nome errado (symbolic_bounds) apesar de bordas racionais.
// Derivacao: integral de x dx de -1 a 1 = [x^2/2] = 1/2 - 1/2 = 0 EXATO.
void test_defnamed_borda_negativa_dobra() {
  const IntegrationResult r = definite(X(), N(-1), N(1));
  check(status_is(r, IntegrationStatus::Closed),
        "integral de x dx em [-1,1] e Closed: borda negativa dobra em racional apos fold do gate");
  check(value_equals_rational(r, 0, 1), "integral de x dx em [-1,1] = 0 EXATO (racional estrutural)");
}

// =================================================================================================
// [DI-INTEG] bateria do dono (docs/bugfix_di_integ.md): tres familias de defeitos medidas com probe
// independente + testemunha WolframScript local. Cada pin abaixo era RED antes do fix correspondente.
// =================================================================================================

// BUG-A (root placement): o intervalo [3,4] vive INTEGRAMENTE A DIREITA das duas raizes de x^2-4
// (+-2): f(3)=5>0 e f(4)=12>0, nenhum polo no fechado, a integral CONVERGE para (1/4)·log(5/3)
// (WL medido: Integrate[1/(x^2-4),{x,3,4}] = Log[5/3]/4). O veredicto antigo comparava 's vs
// vertex-lo' com a condensicao invertida e publicava Divergent FALSO — afirmao sobre convergencia
// que a aritmetica refuta. Jamais Divergent onde nao ha polo provado.
void test_diint_intervalo_a_direita_das_raizes_nao_diverge() {
  const IntegrationResult r = definite(N(1) / (X()*X() - N(4)), N(3), N(4));
  check(!status_is(r, IntegrationStatus::Divergent),
        "DI-INTEG A: ∫₃⁴ 1/(x²−4) dx NÃO pode ser Divergent — raízes ±2 estão FORA de [3,4]");
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "DI-INTEG A: o mesmo intervalo fecha Closed (valor (1/4)·log(5/3) = WL medido) — "
        "completude restaurada sem abrir somidade");
  /* Sob o opt-in PV o mesmo fato vale: sem polo PROVADO nao existe nada principalizar — o rotulo
   * PrincipalValueOnly aqui seria mentira (medido antes do fix: valor certo sob rotulo errado). */
  IntegrateOptions pv;
  pv.principal_value = true;
  const IntegrationResult r_pv =
      integrate_definite(N(1) / (X()*X() - N(4)), IteratedRange{X(), N(3), N(4)}, Assumptions{}, pv);
  check(status_is(r_pv, IntegrationStatus::Closed),
        "DI-INTEG A: sob PV opt-in sem polo provado o rotulo continua Closed, nao PrincipalValueOnly");
}

// BUG-A familia deslocada: x^2-4x+3 = (x-1)(x-3), vertex 2; [4,5] fica a direita de ambas as
// raizes (f(4)=5>0, f(5)=8>0). WL medido: Log[3/2]/2. Mesma parede de sonoridade ao contrario:
// Divergent falso e uma AFIRMACAO falsa sobre a integral.
void test_diint_quadratica_deslocada_a_direita_nao_diverge() {
  const Expression shifted = add({X()*X(), mul({N(-4), X()}), N(3)});
  const IntegrationResult r = definite(N(1) / shifted, N(4), N(5));
  check(!status_is(r, IntegrationStatus::Divergent),
        "DI-INTEG A': (x-1)(x-3) em [4,5] nao tem polo no fechado — Divergent falso proibido");
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "DI-INTEG A': a mesma integral fecha Closed (convergencia prova-se pela continuidade)");
}

// Guardas de correlacao: o conserto do BUG-A nao pode achatar os polos GENUINOS vizinhos.
// Mao: [2,3] poe na borda x=2 (diverge); [-3,-1/2] troca de sinal entre extremidades (polo -2
// interno via TVI, diverge).
void test_diint_polos_genuinos_vizinhos_continuam_divergentes() {
  const IntegrationResult edge = definite(N(1) / (X()*X() - N(4)), N(2), N(3));
  check(status_is(edge, IntegrationStatus::Divergent),
        "DI-INTEG guard: polo NA borda x=2 em [2,3] continua Divergent");
  const IntegrationResult flip = definite(N(1) / (X()*X() - N(4)), N(-3), rational(-1, 2));
  check(status_is(flip, IntegrationStatus::Divergent),
        "DI-INTEG guard: troca de sinal (polo -2 interno) em [-3,-1/2] continua Divergent");
}

// BUG-B (rota imprópria morta): ∫₁^∞ x⁻² dx = 1 por telescopia ([−1/x]₁^∞ = 0+1) e ∫₀^∞ e^(−x) dx
// = 1 — ambos EXATos a mao e confirmados pela testemunha WL (Integrate devolve 1 nos dois). A rota
// DEF-INF (improper_upper_limit via limit público) existe desde 9bb5c24 mas ficou INALCANÇÁVEL
// quando a reordenacao DEC-FUT-01 colocou o gate de bordas racionais ANTES dela: toda semi-reta
// morreu em symbolic_bounds_not_rational. capability removida nao é decisão da casa — restaure.
void test_diint_improper_semi_reta_fecha_exato() {
  const IntegrationResult sq =
      integrate_definite(pow(X(), -2), IteratedRange{X(), N(1), positive_infinity()});
  check(status_is(sq, IntegrationStatus::Closed),
        "DI-INTEG B: ∫₁^∞ x⁻² dx é Closed — DEF-INF alcançavel de novo (borda +inf)");
  check(value_equals_rational(sq, 1, 1),
        "DI-INTEG B: ∫₁^∞ x⁻² dx = 1 EXATO (racional estrutural; WL witness medido)");
  const IntegrationResult decay =
      integrate_definite(exp(mul({N(-1), X()})), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(decay, IntegrationStatus::Closed) && value_equals_rational(decay, 1, 1),
        "DI-INTEG B: ∫₀^∞ e^(−x) dx = 1 EXATO (cauda lim F(R)->0 via limit público)");
}

// BUG-B lado divergente: ∫₁^∞ dx/x. Medido na rodada de inventário: com a regra log_tail o motor
// de limites PROVA log(x)→+∞, então improper_upper_limit publica Divergent — ausência honesta foi
// upgradeada a fato provado sem fabricar valor algum.
void test_diint_improper_semi_reta_divergente() {
  const IntegrationResult r =
      integrate_definite(N(1) / X(), IteratedRange{X(), N(1), positive_infinity()});
  check(status_is(r, IntegrationStatus::Divergent) && !r.resolved(),
        "DI-INTEG B': ∫₁^∞ dx/x é Divergent PROVADO (log_tail) sem valor publicado");
}

// Impróprias clássicas do cap. 3 da tabela (Gradshteyn & Ryzhik, transcrição pagina_0296+):
// ∫₀^∞ e^{−x²} dx = √π/2 (cauda via limit(erf) → 1) e ∫₀^∞ dx/(x²+1) = π/2 (limit(arctan) → π/2)
// fecham como Closed; ∫₀^∞ x² dx diverge (limit(x³/3) → +∞ provado pelo motor de limites).
void test_improper_classicas_cap3() {
  const IntegrationResult gauss = integrate_definite(
      exp(mul({N(-1), pow(X(), 2)})), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(gauss, IntegrationStatus::Closed),
        "IMPROPER-CAP3: ∫₀^∞ e^{−x²} dx fecha como Closed (cauda erf → 1 via limit público)");
  check_dump(gauss.value, "mul(1/2,pow(pi,1/2))",
             "IMPROPER-CAP3: ∫₀^∞ e^{−x²} dx = √π/2 EXATO");
  const IntegrationResult atan = integrate_definite(
      N(1) / (pow(X(), 2) + N(1)), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(atan, IntegrationStatus::Closed),
        "IMPROPER-CAP3: ∫₀^∞ dx/(x²+1) fecha como Closed (cauda arctan → π/2)");
  check_dump(atan.value, "mul(1/2,pi)",
             "IMPROPER-CAP3: ∫₀^∞ dx/(x²+1) = π/2 EXATO");
  const IntegrationResult poly = integrate_definite(
      pow(X(), 2), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(poly, IntegrationStatus::Divergent) && !poly.resolved(),
        "IMPROPER-CAP3: ∫₀^∞ x² dx é Divergent PROVADO (x³/3 → +∞; nenhum valor publicado)");
}

// Split de |·| por aditividade (3.011): abs(u) com u afim racional divide o intervalo nas
// raízes e fecha por pedaços reescritos. ∫_{-1}^{2} |x| = 1/2 + 2 = 5/2; ∫₀¹ |2x−1| = 1/2.
void test_abs_split_aditividade() {
  const IntegrationResult r = integrate_definite(abs(X()), IteratedRange{X(), N(-1), N(2)});
  check(status_is(r, IntegrationStatus::Closed) && value_equals_rational(r, 5, 2),
        "ABS-SPLIT: ∫_{−1}^{2} |x| dx = 5/2 EXATO (split em 0: −x em [−1,0] + x em [0,2])");
  const IntegrationResult affine = integrate_definite(
      abs(mul({N(2), X()}) - N(1)), IteratedRange{X(), N(0), N(1)});
  check(status_is(affine, IntegrationStatus::Closed) && value_equals_rational(affine, 1, 2),
        "ABS-SPLIT: ∫₀¹ |2x−1| dx = 1/2 EXATO (split em x=1/2)");
  const IntegrationResult odd = integrate_definite(
      mul({X(), abs(X())}), IteratedRange{X(), N(-1), N(1)});
  check(status_is(odd, IntegrationStatus::Closed) && value_equals_rational(odd, 0, 1),
        "ABS-SPLIT: ∫_{−1}^{1} x·|x| dx = 0 EXATO (ímpar; split em 0)");
}

// Duas semi-retas por aditividade em 0: ∫_{−∞}^{∞} dx/(1+x²) = π/2 + π/2 = π.
void test_improper_duas_semiretas() {
  const IntegrationResult r = integrate_definite(
      N(1) / (pow(X(), 2) + N(1)),
      IteratedRange{X(), negative_infinity(), positive_infinity()});
  check(status_is(r, IntegrationStatus::Closed),
        "DUAS-SEMIRETAS: ∫_{−∞}^{∞} dx/(1+x²) fecha como Closed (aditividade em 0)");
  check_dump(r.value, "pi", "DUAS-SEMIRETAS: valor = π EXATO");
}

// Bordas múltiplas racionais de π (Wallis/trigonométricas sobre [0, π/2]) e momentos gaussianos
// G&R 3.331 (recorrência por partes em row_gauss_moment + cauda exponencial polinomial em limit).
void test_pi_frac_bounds_e_momentos_gaussianos() {
  const IntegrationResult wallis = integrate_definite(
      pow(sin(X()), 2), IteratedRange{X(), N(0), constant("pi") / N(2)});
  check(status_is(wallis, IntegrationStatus::Closed),
        "PI-FRAC: ∫₀^{π/2} sen² dx fecha como Closed (borda π/2 = múltiplo racional de π)");
  check_dump(wallis.value, "mul(1/4,pi)",
             "PI-FRAC: ∫₀^{π/2} sen² dx = π/4 EXATO (Wallis)");
  const IntegrationResult moment2 = integrate_definite(
      pow(X(), 2) * exp(mul({N(-1), pow(X(), 2)})),
      IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(moment2, IntegrationStatus::Closed),
        "GAUSS-MOM: ∫₀^∞ x²·e^{−x²} dx fecha (recorrência por partes + cauda e^{−x²})");
  check_dump(moment2.value, "mul(1/4,pow(pi,1/2))",
             "GAUSS-MOM: ∫₀^∞ x²·e^{−x²} dx = √π/4 EXATO (G&R 3.331.1)");
  const IntegrationResult moment4 = integrate_definite(
      pow(X(), 4) * exp(mul({N(-1), pow(X(), 2)})),
      IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(moment4, IntegrationStatus::Closed),
        "GAUSS-MOM: ∫₀^∞ x⁴·e^{−x²} dx fecha como Closed");
  check_dump(moment4.value, "mul(3/8,pow(pi,1/2))",
             "GAUSS-MOM: ∫₀^∞ x⁴·e^{−x²} dx = 3√π/8 EXATO (G&R 3.331)");
}

// Itens G&R cap. 3 da rodada de cobertura (itens 1–9): dominância log/x, Dirichlet (Si),
// Euler–Mascheroni (Ei/γ), quártica por simetria, Beta simbólica e momentos ímpares.
void test_gr_cap3_itens_1_9() {
  const IntegrationResult log_tail = integrate_definite(
      log(X()) / pow(X(), 2), IteratedRange{X(), N(1), positive_infinity()});
  check(status_is(log_tail, IntegrationStatus::Closed) &&
            value_equals_rational(log_tail, 1, 1),
        "GR-1: ∫₁^∞ log(x)/x² dx = 1 EXATO (dominância log/x no motor de limites)");
  const IntegrationResult dirichlet = integrate_definite(
      sin(X()) / X(), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(dirichlet, IntegrationStatus::Closed),
        "GR-3: ∫₀^∞ sin(x)/x dx fecha via primitiva Si + si_tail");
  check_dump(dirichlet.value, "mul(1/2,pi)", "GR-3: ∫₀^∞ sin(x)/x dx = π/2 EXATO (Dirichlet)");
  const IntegrationResult gamma_result = integrate_definite(
      log(X()) * exp(mul({N(-1), X()})), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(gamma_result, IntegrationStatus::Closed),
        "GR-2: ∫₀^∞ log(x)·e^{−x} dx fecha (Γ'(1) = −γ)");
  check_dump(gamma_result.value, "mul(-1,gamma)", "GR-2: valor = −γ EXATO");
  const IntegrationResult quartic = integrate_definite(
      N(1) / (N(1) + pow(X(), 4)), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(quartic, IntegrationStatus::Closed),
        "GR-4: ∫₀^∞ dx/(1+x⁴) fecha (simetria x→1/x)");
  check_dump(quartic.value, "mul(1/2,pi,pow(2,-1/2))",
             "GR-4: valor = π/(2√2) EXATO (G&R 3.253.4)");
  const IntegrationResult cubic = integrate_definite(
      N(1) / (N(1) + pow(X(), 3)), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(cubic, IntegrationStatus::Closed),
        "GR-5: ∫₀^∞ dx/(1+x³) fecha (cancelamento de logs na cauda)");
  const IntegrationResult beta_result = integrate_definite(
      pow(X(), symbol("a") - N(1)) * pow(N(1) - X(), symbol("b") - N(1)),
      IteratedRange{X(), N(0), N(1)});
  check(beta_result.status == IntegrationStatus::Conditional &&
            beta_result.value == beta(symbol("a"), symbol("b")),
        "GR-9: ∫₀¹ x^{a−1}(1−x)^{b−1} dx = Beta(a, b) sob a, b > 0 (condições viajam)");
  const IntegrationResult odd_moment = integrate_definite(
      pow(X(), 3) * exp(mul({N(-1), pow(X(), 2)})),
      IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(odd_moment, IntegrationStatus::Closed) &&
            value_equals_rational(odd_moment, 1, 2),
        "GR-7: ∫₀^∞ x³·e^{−x²} dx = 1/2 EXATO (momento ímpar)");
}

// Alvos simbólicos de limite (symbolic_finite_limit): número real exato (√2, π, e),
// variável/parâmetro, forma-equação e 0/0 por divisão sintética por (var − target).
void test_lim_alvos_simbolicos() {
  const Expression x = X();
  const Expression sqrt2 = pow(N(2), rational(1, 2));
  const auto lim = [&](const Expression& f, const Expression& target) {
    return limit(f, limit_point(x, target));
  };
  const LimitResult r1 = lim(x * x + N(1), sqrt2);
  check(r1.status == LimitStatus::Exists && expr_equal(r1.value, N(3)),
        "LIM-SIMB: lim(x²+1, x→√2) = 3 EXATO (continuidade simbólica + torre (√2)²)");
  const LimitResult r2 = lim(x * x, pi());
  check(r2.status == LimitStatus::Exists && expr_equal(r2.value, pow(pi(), 2)),
        "LIM-SIMB: lim(x², x→π) = π² EXATO (constante)");
  const LimitResult r3 = lim(x, euler());
  check(r3.status == LimitStatus::Exists && expr_equal(r3.value, euler()),
        "LIM-SIMB: lim(x, x→e) = e EXATO (constante)");
  const LimitResult r4 = lim(sin(x), pi());
  check(r4.status == LimitStatus::Exists && expr_equal(r4.value, N(0)),
        "LIM-SIMB: lim(sin(x), x→π) = 0 EXATO (ângulo múltiplo de π)");
  const LimitResult r5 = lim(x * x, symbol("a"));
  check(r5.status == LimitStatus::Exists && expr_equal(r5.value, pow(symbol("a"), 2)),
        "LIM-SIMB: lim(x², x→a) = a² (parâmetro livre)");
  const LimitResult r6 = lim(make_mul({make_add({pow(x, 2), N(-2)}), make_pow(make_add({x, mul({N(-1), sqrt2})}), N(-1))}), sqrt2);
  check(r6.status == LimitStatus::Exists && expr_equal(r6.value, mul({N(2), sqrt2})),
        "LIM-SIMB: lim((x²−2)/(x−√2), x→√2) = 2√2 EXATO (divisão sintética por (x−√2))")
        ;
  const LimitResult r7 = lim(make_mul({make_add({pow(x, 2), mul({N(-1), pow(symbol("a"), 2)})}), make_pow(make_add({x, mul({N(-1), symbol("a")})}), N(-1))}), symbol("a"));
  check(r7.status == LimitStatus::Exists && expr_equal(r7.value, mul({N(2), symbol("a")})),
        "LIM-SIMB: lim((x²−a²)/(x−a), x→a) = 2a EXATO (divisão sintética por (x−a))")
        ;
  const LimitResult r8 = lim(x * x, cond_equal(x, symbol("a")));
  check(r8.status == LimitStatus::Exists && expr_equal(r8.value, pow(symbol("a"), 2)),
        "LIM-SIMB: alvo em forma de equação (x == a) ≡ alvo a");
  const LimitResult r9 = lim(N(1) / x, symbol("a"));
  check(r9.status == LimitStatus::Unknown,
        "LIM-SIMB: lim(1/x, x→a) = Unknown honesto (1/a exige a≠0, não provado)");
  const LimitResult r10 = lim(x * x, make_add({x, N(1)}));
  check(r10.status == LimitStatus::Unknown,
        "LIM-SIMB: alvo auto-referente (x→x+1) = Unknown honesto");
}

// [C-F01] Polo ímpar two-sided: laterais ±∞ opostos => complex_infinity() (zoo).
void test_lim_polo_impar_twosided_complex_infinity() {
  const Expression x = X();
  const LimitResult simple = limit(N(1) / x, limit_point(x, N(0)));
  check(simple.status == LimitStatus::Exists && expr_equal(simple.value, complex_infinity()),
        "C-F01: lim(1/x, x->0) two-sided = complex_infinity() (zoo)");
  const LimitResult shifted = limit(N(1) / (x - N(1)), limit_point(x, N(1)));
  check(shifted.status == LimitStatus::Exists && expr_equal(shifted.value, complex_infinity()),
        "C-F01: lim(1/(x-1), x->1) two-sided = complex_infinity()");
  // Laterais continuam em ±∞ e polo par two-sided fecha em ±∞ (inalterados).
  Direction above; above.kind = DirectionKind::FromAbove;
  const LimitResult from_above = limit(N(1) / x, LimitPoint{x, N(0), above});
  check(from_above.status == LimitStatus::Exists && expr_equal(from_above.value, positive_infinity()),
        "C-F01: lim(1/x, x->0+) = +inf (lateral preservada)");
  const LimitResult even = limit(pow(x, N(-2)), limit_point(x, N(0)));
  check(even.status == LimitStatus::Exists && expr_equal(even.value, positive_infinity()),
        "C-F01: lim(1/x^2, x->0) two-sided = +inf (polo par preservado)");
}

// L'Hôpital (num'/den' pelo motor de derivação; teto de 3; sem Abs/Floor/Sign).
void test_lim_lhopital() {
  const Expression x = X();
  const auto lim0 = [&](const Expression& f) { return limit(f, limit_point(x, N(0))); };
  const LimitResult l1 = lim0(make_mul({make_add({sin(x), mul({N(-1), x})}), pow(x, N(-3))}));
  check(l1.status == LimitStatus::Exists && expr_equal(l1.value, rational(-1, 6)),
        "LHOPITAL: lim((sin x − x)/x³, x→0) = −1/6 EXATO (dupla aplicação)");
  const LimitResult l2 = lim0(make_mul({make_add({cos(x), N(-1)}), pow(x, N(-2))}));
  check(l2.status == LimitStatus::Exists && expr_equal(l2.value, rational(-1, 2)),
        "LHOPITAL: lim((cos x − 1)/x², x→0) = −1/2 EXATO");
  const LimitResult l3 = limit(make_mul({make_add({sin(x), mul({N(-1), sin(N(2))})}), make_pow(make_add({x, N(-2)}), N(-1))}), limit_point(x, N(2)));
  check(l3.status == LimitStatus::Exists && expr_equal(l3.value, cos(N(2))),
        "LHOPITAL: lim((sin x − sin 2)/(x−2), x→2) = cos(2) (ponto não-notável)");
  const LimitResult l4 = limit(make_mul({make_add({sin(x), mul({N(-1), sin(symbol("a"))})}), make_pow(make_add({x, mul({N(-1), symbol("a")})}), N(-1))}), limit_point(x, symbol("a")));
  check(l4.status == LimitStatus::Exists && expr_equal(l4.value, cos(symbol("a"))),
        "LHOPITAL: lim((sin x − sin a)/(x−a), x→a) = cos(a) EXATO (alvo simbólico)");
  const LimitResult l5 = lim0(make_mul({symmath::abs(x), pow(x, N(-1))}));
  check(l5.status == LimitStatus::Unknown,
        "LHOPITAL: lim(|x|/x, x→0) = Unknown honesto (Abs fora da suavidade estrutural)");
}

// Regressão dos gaps de fold achados via limites simbólicos: o caminho legacy do fold_sum
// não extraía coeficiente racional (√2 + (−1)·√2 não cancelava) e merge_same_base_powers
// devolvia pow(2,1) sem dobrar. fold_exact é a aritmética básica compartilhada.
void test_fold_exact_radicais() {
  const Expression sqrt2 = pow(N(2), rational(1, 2));
  check(expr_equal(calc_detail::fold_exact(make_add({sqrt2, make_mul({N(-1), sqrt2})})), N(0)),
        "FOLD: √2 + (−1)·√2 = 0 EXATO (coeficiente legacy extraído)");
  check(expr_equal(calc_detail::fold_exact(make_mul({sqrt2, sqrt2})), N(2)),
        "FOLD: √2·√2 = 2 EXATO (expoentes somados e dobrados)");
  check(expr_equal(calc_detail::fold_exact(make_pow(sqrt2, N(2))), N(2)),
        "FOLD: (√2)² = 2 EXATO (torre (b^e)^m, m inteiro)");
  check(expr_equal(calc_detail::fold_exact(make_pow(pow(X(), rational(1, 2)), N(2))), X()),
        "FOLD: (x^(1/2))² = x EXATO (torre com base simbólica)");
}

// Beta tem polos quando QUALQUER argumento e inteiro nao-positivo: is_closed_form
// deve recusar o polo no PRIMEIRO argumento (nao so no segundo).
void test_is_closed_form_beta_polos() {
  check(!calc_detail::is_closed_form(beta(N(-1), N(2))),
        "CLOSED-FORM: beta(-1,2) nao e forma fechada real (polo no 1o argumento)");
  check(!calc_detail::is_closed_form(beta(N(2), N(0))),
        "CLOSED-FORM: beta(2,0) nao e forma fechada real (polo no 2o argumento)");
  check(calc_detail::is_closed_form(beta(N(2), N(3))),
        "CLOSED-FORM: beta(2,3) e forma fechada real (sem polo)");
}

// BUG-C (rotulo de recusa contradiz a hipotese): com 'assume b != 0' o sinal de b esta INDETERMINADO
// — nem positivo nem negativo declarado. A causa antiga caía em NegativeParameterBranch por
// !has_positive, nomeando um sinal negativo que ninguem declarou (literal mente contra a tabela de
// ui/docs/grammar.md). O nome honesto e quadratic_sign_undetermined: declarar o sinal é a acao.
void test_diint_nonzero_declared_names_sign_undetermined() {
  const Expression b = symbol("b");
  const IntegrationResult r =
      integrate(N(1) / (X()*X() + b), X(), Assumptions{nonzero(b)});
  check(r.refusal == DefiniteRefusal::QuadraticSignUndetermined &&
            std::string(integration_refusal_name(r.refusal)) == "quadratic_sign_undetermined",
        "DI-INTEG C: b!=0 nao declara sinal — a recusa diz sign_undetermined, jamais "
        "negative_parameter_branch (que afirmaria uma declaracao inexistente)");
  /* Contraste: a declaracao explicita NEGATIVA continua ganhando o nome proprio — OU FECHA:
   * [A3] com sinal de b provado negativo, a linha 1/(C+a·x²) publica a forma logaritmica
   * (antes: recusa da familia). Fechamento com primitiva e o desfecho correto; o que segue
   * proibido e o diagnostico sign_undetermined (sinal declarado nao e indeterminado). */
  const IntegrationResult neg =
      integrate(N(1) / (X()*X() + b), X(), Assumptions{less(b, N(0))},
                IntegrateOptions{});
  check(neg.resolved() || neg.refusal == DefiniteRefusal::NegativeParameterBranch ||
            neg.refusal == DefiniteRefusal::QuadraticRuleAbsent,
        "DI-INTEG C': b<0 declarado fecha (A3 log) ou mantem diagnostico da propria familia");
}

// BUG-D (UAF no detector QUAD-PARAM): quadratic_reciprocal_with_parameter empilhava ponteiros para
// os filhos de node.args() — vector POR VALOR destruido no fim da iteracao. Medido na bateria: o
// veredicto oscilava entre execucoes e o processo abortava de vez em quando (length_error em
// vector::reserve). O pin chama a mesma consulta muitas vezes e exige o MESMO nome toda vez:
// corruption de heap nao tem permissão para passar por determinística.
void test_diint_detector_parametrico_estavel() {
  const Expression q = symbol("q");
  const Expression integrand = N(1) / (X()*X() - q);
  const Assumptions hyp{positive(q)};
  bool stable = true;
  for (int i = 0; i < 64; ++i) {
    const IntegrationResult r = integrate(integrand, X(), hyp);
    stable = stable && r.refusal == DefiniteRefusal::QuadraticRuleAbsent;
  }
  check(stable,
        "DI-INTEG D: 64 chamadas consecutivas com positive(q) devolvem SEMPRE "
        "quadratic_rule_absent — varredura do detector sem ponteiros pendurados (UAF corrigido)");
}
// [DI-INTEG/E] Decisao do dono: "em caso de duvida, veja como o Mathematica resolve". Onde a casa
// recusava (log de argumento negativo nas bordas) e o WL publica valor real exato via logs
// abs-conscientes, a FTC fecha por ln|g| — valida porque o gate de polos ja PROVOU que nenhum zero
// da base vive no fechado (integrandi continuo la; F e a primitiva ln|.-based diferem por constante
// local). Testemunhas WL medidas: Integrate[1/(x-2),{x,0,1}]=-Log[2];
// Integrate[1/(x^2-4),{x,-1,1}]=-ArcTanh[1/2]=-ln(3)/2; Integrate[x/(x^2-4),{x,0,1}]=-(1/2)Log[4/3];
// Integrate[1/(x^2-9),{x,1,2}]=-(1/6)Log[5/2].
void test_diint_wl_tiebreak_log_abs_fecha() {
  const IntegrationResult a06 = definite(N(1) / (X() - N(2)), N(0), N(1));
  check(status_is(a06, IntegrationStatus::Closed) && a06.resolved(),
        "DI-INTEG E: ∫₀¹ 1/(x−2) dx fecha Closed como o WL (−Log 2) — polo x=2 fora do fechado");
  const IntegrationResult i11 = definite(N(1) / (X()*X() - N(4)), N(-1), N(1));
  check(status_is(i11, IntegrationStatus::Closed) && i11.resolved(),
        "DI-INTEG E: ∫₋₁¹ 1/(x²−4) dx fecha (WL −ArcTanh[1/2] ≡ −ln3/2) — polos ±2 fora de [−1,1]");
  const IntegrationResult i14 = definite(N(1) / (X()*X() - N(9)), N(1), N(2));
  check(status_is(i14, IntegrationStatus::Closed) && i14.resolved(),
        "DI-INTEG E: ∫₁² 1/(x²−9) dx fecha (WL −(1/6)Log[5/2]) — polos ±3 fora de [1,2]");
}

// Guardas da regra E: (i) integrando NÃO-recíproco (log(x²−9)) continua recusado — o WL ali devolve
// valor COMPLEXO (−4+2iπ+…), logo publicar por abs seria fabricar realidade; (ii) paredes de
// divergência intactas.
void test_diint_wl_tiebreak_guardas() {
  const IntegrationResult f05 = definite(log(add({X()*X(), mul({N(-1), N(9)})})), N(0), N(2));
  check(!f05.resolved() && f05.refusal == DefiniteRefusal::ClosedFormNotCertified,
        "DI-INTEG E guarda: log(x^2-9) em [0,2] segue recusa nomeada — integrando complexo na faixa "
        "(WL medido: valor com parte imaginária) nao vira Closed via abs");
  const IntegrationResult wall = definite(N(1) / (X()*X() - N(4)), N(-3), N(3));
  check(status_is(wall, IntegrationStatus::Divergent) && !wall.resolved(),
        "DI-INTEG E guarda: polo interno genuíno em [−3,3] continua Divergent — abs nao abre a parede");
}

// =================================================================================================
// [SQ-CIRCLE] linha ∫√(1−x²)dx = (x·√(1−x²)+arcsin x)/2 — quarto-de-círculo clássico.
// MEDIDO antes de escrever a linha: o provador de radicais PROVA d/dx[F]=√(1−x²) raw (evidence/di_integ/
// probe5: SIM para p=1; a forma generalizada p-arbitrary NÃO é provável hoje — bases radicais
// distintas — logo a fatia é MÔNICA e fail-closed; escalares vivem em row_scaled pré-existente).
// Testemunha WL: Integrate[Sqrt[1-x^2],{x,0,1}] = Pi/4 ≡ arcsin(1)/2 (mesmo número, átomo不同 nome —
// precedents da casa mantêm constantes irreduzidas: cos(1), sin(1)...).
// =================================================================================================
void test_sqcircle_indefinida_real_fecha() {
  IntegrateOptions opts;
  opts.domain = AntiderivativeDomain::Real;
  const Expression circle = sqrt(add({N(1), mul({N(-1), pow(X(), 2)})}));   // √(1−x²)
  const IntegrationResult r = integrate(circle, X(), Assumptions{}, opts);
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "SQ-CIRCLE: ∫√(1−x²) dx fecha Closed sob domínio Real (família área-de-círculo)");
  /* Prova INDEPENDENTE da publicação: derivar o valor devolve o integrando pelo provador de
   * radicais (mesmo padrão do pin c45 — não depende do oráculo que confirmou a linha). */
  if (r.resolved()) {
    const Expression derived = differentiate(r.value, X());   // +C morre sob derivação
    CanonBudget budget{4096};
    check(!derived.is_null() && calc_integ::radical_forms_equal(derived, circle, X(), budget),
          "SQ-CIRCLE: d/dx da primitiva publicada ≡ √(1−x²) prova pelo provador de radicais");
  } else {
    check(false, "SQ-CIRCLE: sem valor para provar — RED esperado antes da linha");
  }
}

// Diferença F(b)−F(a) em [0,1]: x·√(1−x²) dobra a zero nas duas bordas e arcsin(0)=0; sobra
// arcsin(1)/2 ≡ π/4 (WL medido: Pi/4 — mesmo valor exato com átomo de nome diferente).
void test_sqcircle_definida_quarto_de_circulo() {
  IntegrateOptions opts;
  opts.domain = AntiderivativeDomain::Real;
  const IntegrationResult r = integrate_definite(
      sqrt(add({N(1), mul({N(-1), pow(X(), 2)})})), IteratedRange{X(), N(0), N(1)},
      Assumptions{}, opts);
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "SQ-CIRCLE: ∫₀¹√(1−x²) dx fecha Closed — quarto de círculo, WL witness Pi/4");
  check_dump(r.value, "mul(1/4,pi)",
             "forma exata publicada: arcsin(1)/2 dobra a pi/4 na camada canônica — IDÊNTICO ao WL "
             "witness Pi/4 (quarto-de-círculo)");
}

// Guardas: fora da fatia monica nada muda (ausência honesta permanece; Complex default também).
void test_sqcircle_guardas_fora_da_fatia() {
  const Expression hyperbolic = sqrt(add({N(1), pow(X(), 2)}));            // √(1+x²): outra família
  IntegrateOptions real_opts;
  real_opts.domain = AntiderivativeDomain::Real;
  const IntegrationResult rh = integrate(hyperbolic, X(), Assumptions{}, real_opts);
  check(!rh.resolved(),
        "SQ-CIRCLE guard: √(1+x²) segue AUSÊNCIA honesta — a linha mônica não vaza para vizinhas");
  const IntegrationResult rc = integrate(sqrt(add({N(1), mul({N(-1), pow(X(), 2)})})), X());
  check(!rc.resolved(),
        "SQ-CIRCLE guard: domínio Complex default continua recusando (gate Real é design declarado)");
}

// [L-ROWS] Characterization pins: the five remaining row_* shortcuts were stub-tested one by one
// (2026-12-27): stubbing any of them loses a case or changes the published form, so NONE is
// byte-identical after fusion and all stay. These pins lock the load-bearing forms.
void test_lrows_five_rows_are_load_bearing() {
  IntegrateOptions real;
  real.domain = AntiderivativeDomain::Real;
  const Expression b = symbol("b");
  const Expression a = symbol("a");
  const auto by_nonzero = integrate(N(1) / (pow(X(), 2) + pow(b, 2)), X(),
                                    Assumptions{nonzero(b)}, real);
  check_dump(by_nonzero.value, "add(mul(arctan(mul(pow(b,-1),x)),pow(b,-1)),C)",
             "[L-ROWS] row_atan_symbolic: 1/(x^2+b^2) sob nonzero(b) apenas (stub perde o caso)");
  const auto radical = integrate(N(1) / (pow(X(), 2) + a), X(), Assumptions{positive(a)}, real);
  check_dump(radical.value, "add(mul(arctan(mul(pow(a,-1/2),x)),pow(a,-1/2)),C)",
             "[L-ROWS] row_atan_radical: forma (atan(x/√a))/√a (stub muda a forma)");
  const auto log_diff = integrate(N(1) / (pow(X(), 2) - a), X(), Assumptions{positive(a)}, real);
  check_dump(log_diff.value,
             "add(mul(1/2,pow(a,-1/2),add(log(abs(add(x,mul(-1,pow(a,1/2))))),mul(-1,log(abs(add(x,pow(a,1/2))))))),C)",
             "[L-ROWS] row_log_difference: 1/(x^2-a) sob positive(a) (stub perde o caso; log|·| do livro)");
  const auto transcendental = integrate(N(1) / (constant("pi") + mul({N(2), pow(X(), 2)})), X());
  check_dump(transcendental.value,
             "add(mul(pow(mul(2,pi),-1/2),arctan(mul(2,pow(mul(2,pi),-1/2),x))),C)",
             "[L-ROWS] row_atan_transcendental_coeff: 1/(π+2x^2) via radical único (stub perde o caso)");
  // row_sqrt_circle is pinned above (test_sqcircle_*); its stub fails 4 checks in math_calculus.
}

// =================================================================================================
// [GAMMA-TAIL] cauda exponencial dominante no motor de limites: poly(x)·e^(−k·x), k>0 racional,
// em +∞ vale 0 (dominância: n aplicações de l'Hôpital reduzem o grau até constante/e^{kx}).
// Isso destrava as integrais Γ clássicas na semi-reta: ∫₀^∞ x·e^(−x)=1, ∫₀^∞ x²·e^(−x)=2 —
// a PRIMITIVA por partes já existia (LIATE); o bloqueio era só o limite da cauda (medido:
// lim x·e^(−x)@+∞ = unknown pre-fix). Testemunhas WL: Integrate[x E^-x,{x,0,Infinity}]=1 etc.
// =================================================================================================
void test_gammatail_limite_domancia() {
  const Expression x = X();
  const LimitResult l1 = limit(mul({x, exp(mul({N(-1), x}))}),
                               limit_point(x, positive_infinity()));
  check(l1.status == LimitStatus::Exists && l1.resolved() &&
            expr_equal(l1.value, number(0)),
        "GAMMA-TAIL: lim x·e^(−x)@+∞ = 0 — dominância exponencial provada (não palpite)");
}

// =================================================================================================
// [ERF] gaussiana clássica: ∫e^(−x²)dx = (√π/2)·erf(x). O catálogo canônico (fn_catalog) é a porta
// da função especial — entrada única ativa d/dx erf, dobra erf(0)=0 e o consumidor numérico.
// Testemunhas WL medidas: Integrate[Exp[-x^2],{x,0,Infinity}] = Sqrt[Pi]/2; Integrate[...,x] com
// Erf[x]. Slice MÔNICO (expoente exatamente −x²): e^{−a·x²} não-mônico segue ausência honesta
// (escalares puros já fluem por row_scaled pré-existente). Confirmada pelo oráculo no topo —
// a cancelação π^(1/2)·π^(−1/2)=1 é medida na camada canônica (probe foldchk: 1).
// =================================================================================================
void test_erf_indefinida_gaussiana() {
  const Expression gaussian = exp(mul({N(-1), pow(X(), 2)}));          // e^(−x²)
  const IntegrationResult r = integrate(gaussian, X());
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "ERF: ∫e^(−x²) dx fecha Closed via linha erf (catálogo canônico + oráculo)");
}

// Meia-reta clássica: ∫₀^∞ e^(−x²)dx = √π/2. Requer a cauda de limites c·erf(a·x+b) em ±∞ com
// escala contendo constantes positivas conhecidas (pi>0 é fato matemático, dado único aqui —
// nenhuma regra PRÉ-EXISTENTE de cauda é tocada).
void test_erf_meia_reta_gaussiana() {
  const IntegrationResult r = integrate_definite(
      exp(mul({N(-1), pow(X(), 2)})), IteratedRange{X(), N(0), positive_infinity()});
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "ERF: ∫₀^∞ e^(−x²) dx fecha Closed — gaussiana, WL witness Sqrt[Pi]/2");
  const auto got = r.resolved() ? r.value.try_rational() : std::nullopt;
  check(!got.has_value(),
        "ERF: o valor NÃO é racional (envolve sqrt(pi)) — estrutura exata, nunca aproximação");
  check_dump(r.value, "mul(1/2,pow(pi,1/2))",
             "forma exata √π/2 — IDÊNTICA à testemunha WL Sqrt[Pi]/2 (0.8862269254527580...)");
}

// Intervalo finito via FTC: ∫₀¹ e^(−x²)dx = (√π/2)(erf(1)−erf(0)) com erf(0) dobrando a 0 pela
// entrada do catálogo (NotableAtZero::Zero) — mensuração antes do pin de forma.
void test_erf_intervalo_finito() {
  const IntegrationResult r = integrate_definite(
      exp(mul({N(-1), pow(X(), 2)})), IteratedRange{X(), N(0), N(1)});
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "ERF: ∫₀¹ e^(−x²) dx fecha Closed (DEF-EVAL com erf(1); erf(0) dobra a 0)");
  check_dump(r.value, "mul(1/2,pow(pi,1/2),erf(1))",
             "forma exata (√π/2)·erf(1) — numericamente 0.74682413281242702... idêntico ao WL "
             "N[Integrate[Exp[-x^2],{x,0,1}],17] medido");
}

// Guardas: expoente POSITIVO e coeficiente não-mônico seguem AUSÊNCIA honesta (fatia mônica
// fail-closed; nada de palpite sobreradical nesta linha).
void test_erf_guardas_fora_da_fatia() {
  // ATUALIZADO: row_erf_gauss generalizada (quadrado completo, G&R 2.15x)
  // fecha e^(+x²) via erfi e e^(−2x²) via erf — os guards antigos viraram
  // fechamentos; o que segue ausente é expoente não-quadrático (e^{x³}).
  const IntegrationResult pos = integrate(exp(pow(X(), 2)), X());
  check(pos.resolved() && pos.status == IntegrationStatus::Closed,
        "ERF: e^(+x²) => Closed via erfi (2.15x)");
  const IntegrationResult nonic = integrate(exp(mul({N(-2), pow(X(), 2)})), X());
  check(nonic.resolved() && nonic.status == IntegrationStatus::Closed,
        "ERF: e^(−2x²) => Closed via erf (quadrado completo)");
  const IntegrationResult cubic = integrate(exp(pow(X(), 3)), X());
  check(!cubic.resolved(), "ERF guard: e^(x³) continua AUSÊNCIA honesta (fora da família quadrática)");
}

// =================================================================================================
// [SYM-BOUND] Bordas simbólicas CONSTANTES (pi, e): a classe FTC-formal já demonstrada na etapa
// iterada (XDO-03) chega à face definida única. Decisão fail-closed registrada: a auditoria de
// intervalo exige RACIONAIS EXATOS (comparar raízes contra e/pi sem fatos de ordem não existe aqui)
// — então a forma F(b)−F(a) sai como ConditionalUnchecked + formal_substitution (convergência
// ASSUMIDA, nunca '[exato]'), sob primitiva confirmada pelo oráculo e guarda de colisão de borda.
// Borda símbolo-livre ('a','b') segue recusa SymbolicBounds intacta; -inf/+inf inalterados.
// Testemunha WL medida: Integrate[Log[x],{x,1,E}] = 1 exato.
// =================================================================================================
void test_symbound_borda_constante_formal() {
  const IntegrationResult r = integrate_definite(
      log(X()), IteratedRange{X(), N(1), constant("e")});
  check(r.status == IntegrationStatus::ConditionalUnchecked && r.resolved() &&
            r.refusal == DefiniteRefusal::FormalSubstitutionUnverified,
        "SYM-BOUND: ∫₁^e ln x dx publica a forma F(e)−F(1) como condicional-não-verificada — "
        "nunca rotulada '[exato]' (auditoria de intervalo exige racionais)");
  /* Valor numericamente certo: medição manual F(x)=x·ln x−x dá F(e)−F(1)=(e−e)−(0−1)=1 — e a dobra
   * canônica reduz a forma a EXATAMENTE 1, idêntico ao WL Integrate[Log[x],{x,1,E}]=1. */
  check_dump(r.value, "1",
             "forma publicada = 1 EXATO (log(e) dobra a 1 na camada canônica; WL witness idêntico)");
}

void test_symbound_pi_borda_sin() {
  const IntegrationResult r = integrate_definite(
      sin(X()), IteratedRange{X(), N(0), constant("pi")});
  // Continuidade em ℝ PROVADA estruturalmente (sen é contínua em todo ℝ) + primitiva de oráculo:
  // a FTC vale em qualquer intervalo real — π é constante, não parâmetro — e a substituição
  // fecha como Closed (mesmo ramo do FTC-PARAM; GT WL: Integrate[Sin[x],{x,0,Pi}]=2).
  check(r.status == IntegrationStatus::Closed && r.resolved() &&
            r.refusal == DefiniteRefusal::None,
        "SYM-BOUND: ∫₀^π sen dx fecha como Closed (continuidade em ℝ + primitiva de oráculo)");
  check_dump(r.value, "2",
             "forma publicada = 2 EXATO (cos(pi) dobra a −1; WL witness idêntico)");
}

// Guardas: borda símbolo-livre passa pela classe FTC-PARAM (ordem do dono) — 1/x em [1,a] tem
// primitiva de oráculo verificada e sem colisão de borda, então publica log(a) como condicional;
// borda −inf segue fora da fatia; autorreferência à variável segue recusa nomeada; polo POTENCIAL
// sob borda constante NÃO vira Closed nem Divergent — só a forma condicional.
void test_symbound_guardas() {
  const Expression a = symbol("a");
  /* [FTC-PARAM/ORDEM-DO-DONO] Golden MUDOU por ordem direta: antes, 1/x em [1,a] caía em
   * symbolic_bounds_not_rational sem tentar a forma. Derivação à mão: F(u)=log u dá F(a)−F(1)=log a
   * EXATO (log 1 dobra a 0 na camada canônica); testemunha WL medida: Integrate[1/x,{x,1,a}]=Log[a].
   * O rótulo ConditionalUnchecked + formal_substitution carrega exatamente a pendencia honestya:
   * validade depende de a>0 (convergência ASSUMIDA, nunca '[exato]'). DEC-55 preservado: malhas de
   * catálogo (tan, 1/sin, 1/cos, cot) seguem VETADAS a publicação simbólica.
   * Testemunha tan medido: Integrate[Tan[u],{u,0,x}] NÃO publica nesta casa (recusa mantida). */
  const IntegrationResult sym = integrate_definite(N(1) / X(), IteratedRange{X(), N(1), a});
  check(sym.status == IntegrationStatus::ConditionalUnchecked && sym.resolved() &&
            sym.refusal == DefiniteRefusal::FormalSubstitutionUnverified,
        "SYM-BOUND guard: borda símbolo-livre ('a') em 1/x publica log(a) como condicional não-verificada "
        "(ordem do dono; WL witness Log[a]) — recusa SymbolicBounds reservada aos caminhos sem prova");
  check_dump(sym.value, "add(log(abs(a)),mul(-1,log(abs(1))))",
             "forma publicada = log(|a|) − log(|1|) — primitiva log|·| do livro (WL witness Log[a] a menos do termo log|1|)");
  // Autorreferência (borda NA variável de integração) permanece fora da fatia paramétrica:
  const IntegrationResult self_ref =
      integrate_definite(make_mul({X(), X()}), IteratedRange{X(), N(0), X()});
  check(self_ref.refusal == DefiniteRefusal::SymbolicBounds && !self_ref.resolved(),
        "FTC-PARAM guard: borda igual à variável de integração segue symbolic_bounds_not_rational "
        "(caso patológico fora da classe; ausência ≠ palpite)");
  // Porta −∞ (DEF-INF espelhada): ∫_{−∞}^{0} dx/(x²+1) = π/2 fecha via F(0) − lim_{x→−∞} arctan(x)
  // (cauda arctan → −π/2); a ausência histórica era da porta, não da matemática.
  const IntegrationResult neginf =
      integrate_definite(N(1) / (X()*X() + N(1)), IteratedRange{X(), negative_infinity(), N(0)});
  check(neginf.status == IntegrationStatus::Closed && neginf.resolved(),
        "SYM-BOUND: borda −inf fecha via improper_lower_limit (cauda arctan em −π/2)");
  check_dump(neginf.value, "mul(1/2,pi)",
             "forma publicada = π/2 EXATO (WL witness: Integrate[1/(1+x^2),{x,-oo,0}] = Pi/2)");
  const IntegrationResult potential = integrate_definite(
      N(1) / (X() - N(3)), IteratedRange{X(), N(1), constant("e")});
  check(potential.status != IntegrationStatus::Closed &&
            potential.status != IntegrationStatus::Divergent,
        "SYM-BOUND guard: 1/(x−3) em [1,e] (polo potencial não-decidível sem fatos de ordem sobre e) "
        "nunca publica Closed nem Divergent — apenas a forma condicional honesta");
}

// =================================================================================================
// [FTC-PARAM] Integral definida com limites SIMBÓLICOS LIVRES ('a','b','x'): a classe FTC-formal da
// etapa iterada (XDO-03) chega à face única. Primitiva confirmada pelo oráculo ⇒ F(b)−F(a) publicada
// como Expressão paramétrica, com status honesto segundo o gate estrutural de continuidade:
//   * integrando contínuo em toda R (só aritmética + sin/cos/exp, sem potências negativas/raízes):
//     status Closed — a FTC vale em qualquer intervalo real, nada a assumir;
//   * caso contrário (domínio dependente de parâmetro, ex.: log): ConditionalUnchecked +
//     formal_substitution — mesma semântica da borda π/e vigente (convergência ASSUMIDA).
// Sem prova (sem primitiva, polo de catálogo DEC-55, colisão de borda) ⇒ recusa SymbolicBounds ATUAL
// preservada byte-a-byte: ausência ≠ palpite.
// Testemunhas WL medidas (Mathematica 12.3): Integrate[u^2,{u,0,x}]→x³/3;
// Solve[Integrate[u^2,{u,0,x}]==9,x]→{x→3}; f[x_]:=Integrate[Sin[u],{u,0,x}]→1−Cos[x];
// D[f[x],x]→Sin[x]; Integrate[Log[u],{u,a,b}]→b Log[b]−a Log[a]−b+a.
// =================================================================================================
void test_ftc_param_quadrado_closed() {
  const Expression u = symbol("u");
  const Expression x = symbol("x");
  const Expression u2 = make_mul({u, u});
  const IntegrationResult r = integrate_definite(u2, IteratedRange{u, number(0), x});
  check(status_is(r, IntegrationStatus::Closed) && r.resolved() &&
            r.refusal == DefiniteRefusal::None,
        "FTC-PARAM: ∫₀ˣ u² du fecha Closed — primitiva de oráculo + integrando contínuo em ℝ "
        "(GT WL: x³/3); refusal permanece None (recusa só onde há ausência)");
  check_dump(r.value, "mul(1/3,pow(x,3))",
             "forma paramétrica x³/3 — IDÊNTICA ao witness WL x^3/3");
}

void test_ftc_param_seno_composicao_solve_e_derivada() {
  const Expression u = symbol("u");
  const Expression x = symbol("x");
  const IntegrationResult r =
      integrate_definite(make_fn(FnKind::Sin, {u}), IteratedRange{u, number(0), x});
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "FTC-PARAM: ∫₀ˣ sen u du fecha Closed — sen é contínua em toda R (gate de continuidade)");
  if (!r.resolved()) return;
  /* Composição ORDENADA (item 3 da diretriz): a Expressão publicada flui para solve() e fecha a
   * raiz EXATA x=3 de x³/3=9 — mesma witnessed pelo WL Solve. Usa a forma do quadrado. */
  const IntegrationResult q =
      integrate_definite(make_mul({u, u}), IteratedRange{u, number(0), x});
  if (q.resolved()) {
    const SolutionSet sol = solve({cond_equal(q.value, number(9))}, {x});
    bool achou_tres = false;
    for (const auto& ligacoes : sol.solutions)
      for (const auto& rep : ligacoes)
        if (expr_equal(rep.from, x) && expr_equal(rep.to, number(3))) achou_tres = true;
    check(achou_tres,
          "FTC-PARAM composicao: solve(forma==9, x) fecha x→3 EXATO (GT WL Solve{x→3}) — a forma "
          "paramétrica é Expressão de primeira classe");
  } else {
    check(false, "FTC-PARAM composicao: sem valor para compor — RED esperado antes da linha");
  }
  /* Derivada da forma publicada volta ao integrando (GT WL: D[1-Cos[x],x]=Sin[x]): derivação NOVA
   * sobre a resposta, independente do oráculo que confirmou a primitiva. */
  const Expression d = differentiate(r.value, x);
  check(!d.is_null() && format(simplify(d)) == "sin(x)",
        "FTC-PARAM: d/dx da forma publicada simplifica de volta a sen(x) — invertibilidade FTC "
        "observável na superfície pública");
}

void test_ftc_param_log_formal_condicional() {
  const Expression u = symbol("u");
  const Expression x = symbol("x");
  /* log NÃO está no gate de continuidade-em-ℝ (dominio positivo depende do ponto) ⇒ publicação
   * ConditionalUnchecked + formal_substitution, mesma semântica da borda π/e — nunca '[exato]'. */
  const IntegrationResult r =
      integrate_definite(make_fn(FnKind::Log, {u}), IteratedRange{u, number(1), x});
  check(r.status == IntegrationStatus::ConditionalUnchecked && r.resolved() &&
            r.refusal == DefiniteRefusal::FormalSubstitutionUnverified &&
            r.failure == FailureKind::None,
        "FTC-PARAM: ∫₁ˣ ln u du publica F(x)−F(1) como condicional-não-verificada (dominio do log "
        "depende do limite superior — convergência assumida, rótulo CU honesto)");
  /* Valor numericamente certo por derivação à mão: F(u)=u ln u−u dá F(x)−F(1)=x ln x−x−(0−1)=x ln x−x+1. */
  check_dump(r.value, "add(1,mul(log(x),x),mul(-1,x))",
             "forma publicada x·log(x)−x+1 — idêntica a F(x)−F(1) por derivação à mão "
             "(F(u)=u ln u−u; ln 1 dobra a 0; −1·(0−1)=+1 dobra na camada canônica)");
}

void test_ftc_param_iterada_unica_delega_para_definida() {
  const Expression u = symbol("u");
  const Expression x = symbol("x");
  /* ranges.size()==1: a iterada delega à definida pública; com borda símbolo-livre resolvida pela
   * nova classe FTC-PARAM o status passa de conditional-unchecked para Closed (mesma verdade,
   * agora COM prova de continuidade — não é mudança de forma, é upgrade de rótulo merecido). */
  const IntegrationResult r =
      integrate_iterated(make_mul({u, u}), {IteratedRange{u, number(0), x}});
  check(status_is(r, IntegrationStatus::Closed) && r.resolved(),
        "FTC-PARAM iterada: faixa única com borda símbolo-livre herda o tratamento da definida "
        "(Closed sob primitiva verificada + gate de continuidade)");
  check_dump(r.value, "mul(1/3,pow(x,3))", "forma inalterada x³/3 — composição consistente");
}

static int symmath_suite_calculus_pole_audit() {
  std::cout << "SymMath " << symmath_version() << " — auditoria de polos em integral definida\n";
  scenario("polo_interno_diverge", test_polo_interno_diverge);
  scenario("polo_na_borda_diverge", test_polo_na_borda_diverge);
  scenario("sem_polo_fecha_exato", test_sem_polo_fecha_exato);
  scenario("rostoproduct_com_polo_interno", test_rostoproduto_com_polo_interno);
  scenario("singularidade_removivel_nao_e_polo", test_singularidade_removivel_nao_e_polo);
  scenario("shc248_gemeo_sqrt2_diverge", test_shc248_gemeo_sqrt2_diverge);
  scenario("shc248_gemeo_sqrt5_diverge", test_shc248_gemeo_sqrt5_diverge);
  scenario("shc248_grau4_bissecao_polo_interno_diverge", test_shc248_grau4_bissecao_polo_interno_diverge);
  scenario("shc248_deflacao_quadratica_residual_diverge", test_shc248_deflacao_quadratica_residual_diverge);
  scenario("shc248_multiplicidade_par_recusa", test_shc248_multiplicidade_par_recusa);
  scenario("shc248_misto_jamais_closed", test_shc248_misto_jamais_closed);
  scenario("shc248_controle_completitude", test_shc248_controle_completitude);
  scenario("decfut01_pv_polos_racionais_internos_fecha", test_decfut01_pv_polos_racionais_internos_fecha);
  scenario("decfut01_pv_residuos_desiguais_fecha", test_decfut01_pv_residuos_desiguais_fecha);
  scenario("decfut01_pv_improper_parte_inteira_fecha", test_decfut01_pv_improper_parte_inteira_fecha);
  scenario("decfut01_pv_ordem_dois_exterior_fecha", test_decfut01_pv_ordem_dois_exterior_fecha);
  scenario("decfut01_pv_golden_recusa_nomeada", test_decfut01_pv_golden_recusa_nomeada);
  scenario("decfut01_pv_polo_duplo_interno_diverge", test_decfut01_pv_polo_duplo_interno_diverge);
  scenario("decfut01_pv_polo_na_borda_diverge", test_decfut01_pv_polo_na_borda_diverge);
  scenario("decfut01_pv_default_inalterado", test_decfut01_pv_default_inalterado);
  scenario("oad101_pv_odd_pole_interior_fecha", test_oad101_pv_odd_pole_interior_fecha);
  scenario("oad101_pv_odd_pole_simetrico_zero", test_oad101_pv_odd_pole_simetrico_zero);
  scenario("oad103_wide_face_sibling_accumulation", test_oad103_wide_face_sibling_accumulation);
  scenario("oad103_frontier_profundidade_characterization",
           test_oad103_frontier_profundidade_characterization);
  scenario("dec_fut05_pv_tan_simple_pole", test_dec_fut05_pv_tan_simple_pole);
  scenario("oad104_default_without_pv_stays_proven_divergent",
           test_oad104_default_without_pv_stays_proven_divergent);
  scenario("oad104_pv_even_order_pole_stays_true_divergence",
           test_oad104_pv_even_order_pole_stays_true_divergence);
  scenario("dec_fut05_pv_reciprocal_cos_family", test_dec_fut05_pv_reciprocal_cos_family);
  scenario("dec_fut05_pv_csc_cot_and_edge", test_dec_fut05_pv_csc_cot_and_edge);
  scenario("dec_fut05_pv_order3_tan_and_sec", test_dec_fut05_pv_order3_tan_and_sec);
  scenario("dec_fut05_pv_order3_reciprocals_and_refusals",
           test_dec_fut05_pv_order3_reciprocals_and_refusals);
  scenario("dec_fut05_pv_product_two_faces", test_dec_fut05_pv_product_two_faces);
  scenario("dec_fut05_pv_product_both_lattices", test_dec_fut05_pv_product_both_lattices);
  scenario("dec_fut05_pv_order33_cap_127", test_dec_fut05_pv_order33_cap_127);
  scenario("dec_fut05_pv_cap_255", test_dec_fut05_pv_cap_255);
  scenario("dec_fut05_pv_quadratic_no_close", test_dec_fut05_pv_quadratic_no_close);
  scenario("dec_fut05_pv_general_quadratic_no_close",
           test_dec_fut05_pv_general_quadratic_no_close);
  scenario("dec_fut05_pv_x_factor_cancellation", test_dec_fut05_pv_x_factor_cancellation);
  scenario("dec_fut05_pv_x_factor_product", test_dec_fut05_pv_x_factor_product);
  scenario("dec_fut05_pv_cubic_no_close", test_dec_fut05_pv_cubic_no_close);
  scenario("dec_fut05_pv_quartic_no_close", test_dec_fut05_pv_quartic_no_close);
  scenario("dec_fut05_pv_quintic_no_close", test_dec_fut05_pv_quintic_no_close);
  scenario("dec_fut05_pv_quartic_x_factor_no_close",
           test_dec_fut05_pv_quartic_x_factor_no_close);
  scenario("dec_fut05_pv_quartic_x3_factor_cancellation",
           test_dec_fut05_pv_quartic_x3_factor_cancellation);
  scenario("dec_fut05_pv_quintic_x4_factor_cancellation",
           test_dec_fut05_pv_quintic_x4_factor_cancellation);
  scenario("dec_fut05_pv_sextic_no_close", test_dec_fut05_pv_sextic_no_close);
  scenario("dec_fut05_pv_sextic_x5_factor_cancellation",
           test_dec_fut05_pv_sextic_x5_factor_cancellation);
  scenario("dec_fut05_pv_septic_no_close", test_dec_fut05_pv_septic_no_close);
  scenario("dec_fut05_pv_septic_x6_factor_cancellation",
           test_dec_fut05_pv_septic_x6_factor_cancellation);
  scenario("dec_fut05_pv_octic_no_close", test_dec_fut05_pv_octic_no_close);
  scenario("dec_fut05_pv_octic_x7_factor_cancellation",
           test_dec_fut05_pv_octic_x7_factor_cancellation);
  scenario("dec_fut05_pv_nonic_no_close", test_dec_fut05_pv_nonic_no_close);
  scenario("dec_fut05_pv_nonic_x8_factor_cancellation",
           test_dec_fut05_pv_nonic_x8_factor_cancellation);
  scenario("dec_fut05_pv_decic_no_close", test_dec_fut05_pv_decic_no_close);
  scenario("dec_fut05_pv_undecic_no_close", test_dec_fut05_pv_undecic_no_close);
  scenario("dec_fut05_pv_decic_x9_factor_cancellation",
           test_dec_fut05_pv_decic_x9_factor_cancellation);
  scenario("dec_fut05_pv_undecic_x10_factor_cancellation",
           test_dec_fut05_pv_undecic_x10_factor_cancellation);
  scenario("dec_fut05_pv_dodecic_no_close", test_dec_fut05_pv_dodecic_no_close);
  scenario("dec_fut05_pv_dodecic_x11_factor_cancellation",
           test_dec_fut05_pv_dodecic_x11_factor_cancellation);
  scenario("dec_fut05_pv_tridecic_no_close", test_dec_fut05_pv_tridecic_no_close);
  scenario("dec_fut05_pv_tridecic_x12_factor_cancellation",
           test_dec_fut05_pv_tridecic_x12_factor_cancellation);
  scenario("dec_fut05_pv_tetradecic_no_close", test_dec_fut05_pv_tetradecic_no_close);
  scenario("dec_fut05_pv_tetradecic_x13_factor_cancellation",
           test_dec_fut05_pv_tetradecic_x13_factor_cancellation);
  scenario("dec_fut05_pv_pentadecic_no_close", test_dec_fut05_pv_pentadecic_no_close);
  scenario("dec_fut05_pv_pentadecic_x14_factor_cancellation",
           test_dec_fut05_pv_pentadecic_x14_factor_cancellation);
  scenario("dec_fut05_pv_hexadecic_no_close", test_dec_fut05_pv_hexadecic_no_close);
  scenario("dec_fut05_pv_heptadecic_no_close", test_dec_fut05_pv_heptadecic_no_close);
  scenario("dec_fut05_pv_hexadecic_x15_factor_cancellation",
           test_dec_fut05_pv_hexadecic_x15_factor_cancellation);
  scenario("dec_fut05_pv_heptadecic_x16_factor_cancellation",
           test_dec_fut05_pv_heptadecic_x16_factor_cancellation);
  scenario("dec_fut05_pv_octodecic_no_close", test_dec_fut05_pv_octodecic_no_close);
  scenario("dec_fut05_pv_octodecic_x17_factor_cancellation",
           test_dec_fut05_pv_octodecic_x17_factor_cancellation);
  scenario("dec_fut05_pv_enneadecic_no_close", test_dec_fut05_pv_enneadecic_no_close);
  scenario("dec_fut05_pv_enneadecic_x18_factor_cancellation",
           test_dec_fut05_pv_enneadecic_x18_factor_cancellation);
  scenario("dec_fut05_pv_icosaedic_no_close", test_dec_fut05_pv_icosaedic_no_close);
  scenario("dec_fut05_pv_icosaedic_x19_factor_cancellation",
           test_dec_fut05_pv_icosaedic_x19_factor_cancellation);
  scenario("dec_fut05_pv_unicosaedic_no_close", test_dec_fut05_pv_unicosaedic_no_close);
  scenario("dec_fut05_pv_unicosaedic_x20_factor_cancellation",
           test_dec_fut05_pv_unicosaedic_x20_factor_cancellation);
  scenario("dec_fut05_pv_vicosaedic_no_close", test_dec_fut05_pv_vicosaedic_no_close);
  scenario("dec_fut05_pv_vicosaedic_x21_factor_cancellation",
           test_dec_fut05_pv_vicosaedic_x21_factor_cancellation);
  scenario("dec_fut05_pv_unvicosaedic_no_close", test_dec_fut05_pv_unvicosaedic_no_close);
  scenario("dec_fut05_pv_unvicosaedic_x22_factor_cancellation",
           test_dec_fut05_pv_unvicosaedic_x22_factor_cancellation);
  scenario("dec_fut05_pv_tetravicosaedic_no_close", test_dec_fut05_pv_tetravicosaedic_no_close);
  scenario("dec_fut05_pv_tetravicosaedic_x23_factor_cancellation",
           test_dec_fut05_pv_tetravicosaedic_x23_factor_cancellation);
  scenario("dec_fut05_pv_pentavigesimal_no_close", test_dec_fut05_pv_pentavigesimal_no_close);
  scenario("dec_fut05_pv_pentavigesimal_x24_factor_cancellation",
           test_dec_fut05_pv_pentavigesimal_x24_factor_cancellation);
  scenario("dec_fut05_pv_sin_pow_cos_minus_pow", test_dec_fut05_pv_sin_pow_cos_minus_pow);
  scenario("dec_fut05_pv_sin_pow_cos_minus_q", test_dec_fut05_pv_sin_pow_cos_minus_q);
  scenario("dec_fut05_pv_product_more_than_two_faces", test_dec_fut05_pv_product_more_than_two_faces);
    scenario("defnamed_causas_distintas", test_defnamed_causas_distintas);
    scenario("defnamed_borda_negativa_dobra", test_defnamed_borda_negativa_dobra);
  scenario("diint_intervalo_a_direita_das_raizes_nao_diverge",
           test_diint_intervalo_a_direita_das_raizes_nao_diverge);
  scenario("diint_quadratica_deslocada_a_direita_nao_diverge",
           test_diint_quadratica_deslocada_a_direita_nao_diverge);
  scenario("diint_polos_genuinos_vizinhos_continuam_divergentes",
           test_diint_polos_genuinos_vizinhos_continuam_divergentes);
  scenario("diint_improper_semi_reta_fecha_exato", test_diint_improper_semi_reta_fecha_exato);
  scenario("diint_improper_semi_reta_divergente", test_diint_improper_semi_reta_divergente);
  scenario("improper_classicas_cap3", test_improper_classicas_cap3);
  scenario("abs_split_aditividade", test_abs_split_aditividade);
  scenario("improper_duas_semiretas", test_improper_duas_semiretas);
  scenario("pi_frac_bounds_e_momentos_gaussianos", test_pi_frac_bounds_e_momentos_gaussianos);
  scenario("gr_cap3_itens_1_9", test_gr_cap3_itens_1_9);
  scenario("lim_alvos_simbolicos", test_lim_alvos_simbolicos);
  scenario("lim_lhopital", test_lim_lhopital);
  scenario("lim_polo_impar_twosided_complex_infinity", test_lim_polo_impar_twosided_complex_infinity);
  scenario("fold_exact_radicais", test_fold_exact_radicais);
  scenario("is_closed_form_beta_polos", test_is_closed_form_beta_polos);
  scenario("diint_nonzero_declared_names_sign_undetermined",
           test_diint_nonzero_declared_names_sign_undetermined);
  scenario("diint_detector_parametrico_estavel", test_diint_detector_parametrico_estavel);
  scenario("diint_wl_tiebreak_log_abs_fecha", test_diint_wl_tiebreak_log_abs_fecha);
  scenario("diint_wl_tiebreak_guardas", test_diint_wl_tiebreak_guardas);
  scenario("sqcircle_indefinida_real_fecha", test_sqcircle_indefinida_real_fecha);
  scenario("sqcircle_definida_quarto_de_circulo", test_sqcircle_definida_quarto_de_circulo);
  scenario("sqcircle_guardas_fora_da_fatia", test_sqcircle_guardas_fora_da_fatia);
  scenario("lrows_five_rows_are_load_bearing", test_lrows_five_rows_are_load_bearing);
  scenario("gammatail_limite_domancia", test_gammatail_limite_domancia);
  scenario("erf_indefinida_gaussiana", test_erf_indefinida_gaussiana);
  scenario("erf_meia_reta_gaussiana", test_erf_meia_reta_gaussiana);
  scenario("erf_intervalo_finito", test_erf_intervalo_finito);
  scenario("erf_guardas_fora_da_fatia", test_erf_guardas_fora_da_fatia);
  scenario("symbound_borda_constante_formal", test_symbound_borda_constante_formal);
  scenario("symbound_pi_borda_sin", test_symbound_pi_borda_sin);
  scenario("symbound_guardas", test_symbound_guardas);
  scenario("ftc_param_quadrado_closed", test_ftc_param_quadrado_closed);
  scenario("ftc_param_seno_composicao_solve_e_derivada", test_ftc_param_seno_composicao_solve_e_derivada);
  scenario("ftc_param_log_formal_condicional", test_ftc_param_log_formal_condicional);
  scenario("ftc_param_iterada_unica_delega_para_definida", test_ftc_param_iterada_unica_delega_para_definida);
  scenario("integrate_call_despacha_faces", test_integrate_call_despacha_faces);
  return report("auditoria de polos em integral definida valida");
}

SYM_MATH_REGISTER("calculus_pole_audit", "calculus", symmath_suite_calculus_pole_audit)