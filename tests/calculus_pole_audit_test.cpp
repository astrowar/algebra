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

#include <symmath/calculus/integrate.hpp>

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

// Even-multiplicity frontier (DEC-FUT-01 registered boundary): (x^2-2)^2 TOUCHES zero at √2 ≈ 1.414
// inside [1, 2] without changing sign (f(1) = 1 > 0, f(2) = 4 > 0, and f > 0 everywhere else). A
// sign-change scan cannot see a tangency, and the residual quartic keeps no rational root to
// deflate — so the placement is genuinely undecidable within this budget and the gate MUST stay
// honest: either the named NotSupported refusal (current behaviour, measured) or a Divergent proof
// from some future strengthening. What is FORBIDDEN is a published number across a double pole.
void test_shc248_multiplicidade_par_recusa() {
  const Expression squared = add({pow(X(), 4), mul({N(-4), pow(X(), 2)}), N(4)});
  const IntegrationResult r = definite(N(1) / mul({squared, squared}), N(1), N(2));
  check(!status_is(r, IntegrationStatus::Closed),
        "DEC-FUT-01 fronteira: tangencia de multiplicidade par em sqrt2 — jamais publicação Closed");
  check(!r.resolved(),
        "DEC-FUT-01 fronteira: ausencia estruturada (recusa NotSupported nomeada ou Divergent futuro) "
        "— nunca numero sobre polo duplo");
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

}  // namespace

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
  return report("auditoria de polos em integral definida valida");
}

SYM_MATH_REGISTER("calculus_pole_audit", "calculus", symmath_suite_calculus_pole_audit)