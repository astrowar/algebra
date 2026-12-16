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

// Degree-4 fail-closed face: (x^2-2)(x^2-5) = x⁴−7x²+10 vanishes at ±√2 and ±√5; the interval
// [11/10, 23/10] contains BOTH irrational roots while its endpoints share sign (f(11/10) =
// (−79/100)·(−379/100) > 0 and f(23/10) = (329/100)·(29/100) > 0), so neither the IVT flip nor the
// quadratic completion (degree <= 2 only) can place them exactly. Registered limitation of the
// widening: this case MUST refuse with the named NotSupported channel — publishing any number here
// would be exactly the SHC-248 hole returning by another door.
void test_shc248_grau4_indecidivel_recusa() {
  const Expression quartic = add({pow(X(), 4), mul({N(-7), pow(X(), 2)}), N(10)});
  const IntegrationResult r = definite(X() / quartic, N(11) / N(10), N(23) / N(10));
  check(!status_is(r, IntegrationStatus::Closed),
        "SHC-248 grau>=3 indecidível: JAMAIS Closed por omissão — recusa nomeada no lugar de publicação");
  check(!r.resolved() && r.failure == FailureKind::NotSupported,
        "SHC-248 grau>=3 indecidível: ausência ESTRUTURADA failure=NotSupported (polos ±√2,±√5 nao provados exatamente)");
}

// Mixed-degree sanity face: x⁴−3x²+2 = (x²−1)(x²−2) carries the rational pole x=1 alongside the
// irrational √2 inside [1/2, 3/2]. Whatever route fires (rational scan carry-over, IVT, or honest
// refusal when the primitive itself refuses), the ONLY acceptable outcome is structured absence:
// never a published Closed value across a genuine pole.
void test_shc248_misto_jamais_closed() {
  const Expression mixed = add({pow(X(), 4), mul({N(-3), pow(X(), 2)}), N(2)});
  const IntegrationResult r = definite(X() / mixed, N(1) / N(2), N(3) / N(2));
  check(!status_is(r, IntegrationStatus::Closed),
        "SHC-248 misto: polos racionais+irracionais em [1/2,3/2] — nenhuma publicação Closed permitida");
  check(!r.resolved(),
        "SHC-248 misto: saída é ausência estruturada (valor nulo), jamais número sobre polo genuíno");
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
  scenario("shc248_grau4_indecidivel_recusa", test_shc248_grau4_indecidivel_recusa);
  scenario("shc248_misto_jamais_closed", test_shc248_misto_jamais_closed);
  scenario("shc248_controle_completitude", test_shc248_controle_completitude);
  return report("auditoria de polos em integral definida valida");
}

SYM_MATH_REGISTER("calculus_pole_audit", "calculus", symmath_suite_calculus_pole_audit)