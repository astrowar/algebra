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

}  // namespace

static int symmath_suite_calculus_pole_audit() {
  std::cout << "SymMath " << symmath_version() << " — auditoria de polos em integral definida\n";
  scenario("polo_interno_diverge", test_polo_interno_diverge);
  scenario("polo_na_borda_diverge", test_polo_na_borda_diverge);
  scenario("sem_polo_fecha_exato", test_sem_polo_fecha_exato);
  scenario("rostoproduct_com_polo_interno", test_rostoproduto_com_polo_interno);
  scenario("singularidade_removivel_nao_e_polo", test_singularidade_removivel_nao_e_polo);
  return report("auditoria de polos em integral definida valida");
}

SYM_MATH_REGISTER("calculus_pole_audit", "calculus", symmath_suite_calculus_pole_audit)