// core_domain_contracts — family "core".
// Structural mirror of docs/tests/core.md §tests/core_domain_contracts_test.cpp, PLUS the domain-hole
// contract D01/D04/N1 that used to live in the EXTERNAL gate `tools/audit/verify_net_cases.py`
// (`judge_equivalence` + `domain_holes` + `SAMPLE_SEEDS`). That verifier and its JSON Lines emit
// path were retired by owner decision (the project uses no JSON anywhere); everything mathematically
// relevant there is ported into this suite and judged IN-PROCESS through the public API only:
// `equivalent(...)` overloads and `expr_equal(...)` from include/symmath/core/equivalence.hpp.
//
// What was ported (and what was NOT):
//   * DOMAIN-HOLE discrimination (D01/D04/N1): two expressions that agree on their common domain but
//     carry DIFFERENT hole sets are DISTINCT functions. Hole families: `zero-of:<base>` (a symbolic
//     base raised to exponent 0 — N1: 0^0 is outside the contract) and `pole-of:<base>` (negative
//     exponent whose base is POLYNOMIAL). The rest of the old verifier (SymPy limits, sp.diff,
//     pole-in-interval checks) is an ORACLE, i.e. exactly what house rule M5 forbids inside tests:
//     it stays out and only its portable mathematics is reproduced here.
//   * WITNESS SAMPLING: the three deterministic rational seed assignments of the retired verifier's
//     SAMPLE_SEEDS (x = -4/9, 7/13, 5/7), a distinction threshold, and the rule that one side being
//     DEFINED where the other is not also proves distinction. Values below are computed independently
//     by the HOST standard library (M1), never read back from the engine.
//
// Dedup against existing pins (recorded so this file is not fake coverage): core_integrity already
// pins the BOOL refusals of D01–D04, sqrt(x²) without hypotheses and DEC-09=A for pow(x,0); this
// file pins the DOMAIN-HOLE reading of the same contracts, the hypothesis-enabled counterparts and
// the sampled witness evidence. Language: new prose is English per docs/INDEX.md ("Language policy").
#include "harness.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/engine/status.hpp"

#include <cmath>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Distinction threshold ported VERBATIM from the retired verifier's witness rule
// (`abs(diff) > mp.mpf("1e-30")`). Justification for naming a tolerance stricter than the canonical
// one (M2 allows it with a named constant): a double cannot resolve absolute differences near 1e-30,
// so this acts as "structurally different values", while agreement is still judged with the canonical
// tol_decimal below. Both constants come from this block / harness.hpp — no loose literals.
constexpr double kPortedWitnessSeparation = 1e-30;

// The three x-seeds of the retired SAMPLE_SEEDS table (exact rationals -4/9, 7/13, 5/7 carried as
// double points for host evaluation). Ported unchanged: sampling must stay deterministic and
// reproducible across runs, which is the whole reason those fractions were chosen.
constexpr double kSampleSeeds[] = {-4.0 / 9.0, 7.0 / 13.0, 5.0 / 7.0};

const Expression kOne = number(1);
const Expression kZero = number(0);
const Expression kTwo = number(2);

// --- D01: x/x vs 1 — equal on the common domain, DIFFERENT domains => distinct functions --------
// Hand derivation: x/x is undefined at x=0 (hole `pole-of:x`, polynomial base ⇒ counts), while the
// constant 1 is defined everywhere. The retired verifier therefore returned DISTINCT, and the BOOL
// door of equivalent() has to keep answering false: publishing 1 would erase the hole.
void test_dominio_hole_x_sobre_x() {
  check(!equivalent(X() / X(), kOne),
        "D01/D02: x/x is NOT proven equal to 1 — the pair carries different domain holes (x != 0)");
  check(!equivalent(mul({X(), pow(X(), -1LL)}), kOne),
        "D01 neighbour x*x^-1 vs 1 keeps the same refusal (reciprocal shape, same hole)");
  // DEC-01=B: declaring Nonzero(x) removes the hole for the GUARDED channel, but the strict BOOL
  // door stays closed — measured, and pinned here rather than adjusted to pass (hard rule 5).
  check(!equivalent(X() / X(), kOne, assumptions({nonzero(X())})),
        "DEC-01=B: x/x vs 1 stays unproven on the BOOL door even under Nonzero(x)");
  check(!expr_equal(X() / X(), kOne),
        "structural identity is absent too: x/x is not literally the tree of 1");
}

// --- N1 / DEC-09=A: pow(base,0) publishes the hole `zero-of:base` unless nonzero(base) is declared --
// Hand derivation: for x = 0 the left side is 0^0, which the contract places OUTSIDE the theory;
// the right side is 1. So `pow(x,0) = 1` is a conditional identity, valid only under x != 0.
void test_zero_pow_base_simbolica_n1() {
  check(!equivalent(pow(X(), 0), kOne),
        "N1/DEC-09=A: pow(x,0) is refused against 1 — 0^0 is outside the contract (hole zero-of:x)");
  check(equivalent(pow(X(), 0), kOne, assumptions({nonzero(X())})),
        "N1 positive control: with Nonzero(x) declared the hole is closed and the identity is PROVEN");
  check(!equivalent(pow(add({X(), Y()}), 0), kOne),
        "N1 neighbour pow(x+y,0) is also refused — the declaration is per-base, nothing is inferred");
  check(!equivalent(pow(kZero, 0), kOne),
        "literal 0^0 stays indeterminate (controls F6e/F6f): absence, never 1 in disguise");
}

// --- Real-domain sign: sqrt(x^2) = |x| ----------------------------------------------------------
// Hand derivation: sqrt returns the PRINCIPAL root, so sqrt(x²)=|x| on ℝ; |x| = x only for x >= 0.
// Measured: the engine proves neither direction toward the opaque abs atom, and proves sqrt(x²)=x
// only once Positive(x) is declared. The first two are COMPLETENESS gaps, recorded as such — they
// are not aspirational values and must never be softened into expectations.
void test_signo_dominio_real_raiz_quadrada() {
  check(!equivalent(sqrt(pow(X(), 2)), abs(X())),
        "GAP: sqrt(x^2) = |x| is NOT proven — abs is an opaque atom for the canonicalizer");
  check(!equivalent(abs(X()), X()),
        "GAP: |x| = x is NOT proven unconditionally (false for x < 0) — honest absence");
  check(!equivalent(sqrt(pow(X(), 2)), X()),
        "classic radix control: sqrt(x^2) vs x is unproven without a sign hypothesis");
  check(equivalent(sqrt(pow(X(), 2)), X(), assumptions({positive(X())})),
        "with Positive(x) the safe rule fires and sqrt(x^2) = x IS proven");
}

// --- Branch/domain: log(x^2) vs 2*log(x) --------------------------------------------------------
// Hand derivation: log(x²)=2·log|x| for every x != 0, while 2·log(x) needs x > 0 to mean anything
// (for x < 0 the right side leaves the real branch). So the unconditional pair is FALSE by maths,
// not merely unproven; under Positive(x) the identity is true and the engine proves it.
void test_ramo_dominio_log_do_quadrado() {
  check(!equivalent(log(pow(X(), 2)), mul({kTwo, log(X())})),
        "D03-style branch control: log(x^2) = 2*log(x) is FALSE without x > 0 (breaks for x < 0)");
  check(equivalent(log(pow(X(), 2)), mul({kTwo, log(X())}), assumptions({positive(X())})),
        "Positive(x) declares the branch and the identity IS proven");
  check(!equivalent(log(pow(X(), 2)), mul({kTwo, log(abs(X()))})),
        "GAP: log(x^2) = 2*log(|x|) (true for every x != 0 on the reals) is NOT proven — abs atom opaque");
}

// --- Transcendental-pole carve-out: why tan and sin/cos are NOT falsely distinct ---------------
// Carve-out preserved from the retired verifier (verify_net_cases.py:152-167): `pole-of:` holes are
// counted ONLY for POLYNOMIAL bases. A transcendental pole such as cos(x) inside sin(x)/cos(x) must
// NOT count, because tan(x) already carries exactly those poles inside its own atom. Without the
// carve-out the two sides would report different hole sets ({pole-of:cos(x)} vs {}) and the pair
// tan ≡ sin/cos would be judged DISTINCT — a false verdict, since both are undefined at exactly the
// same points (odd multiples of pi/2). Polynomial bases such as x DO count (that is D01 above).
void test_carveout_polo_transcendental() {
  check(equivalent(tan(X()), sin(X()) / cos(X())),
        "carve-out control: tan = sin/cos IS proven — shared transcendental poles are not holes");
  check(equivalent(sin(X()) / cos(X()), tan(X())),
        "symmetry of the proof: the same identity holds with the operands swapped");
  bool host_agrees_everywhere = true;
  for (const double point : kSampleSeeds) {
    const double tangent = std::tan(point);
    const double quotient = std::sin(point) / std::cos(point);
    if (std::fabs(tangent - quotient) >= tol_decimal) host_agrees_everywhere = false;
  }
  check(host_agrees_everywhere,
        "host witness: tan(p) and sin(p)/cos(p) agree at all three sampled rationals (tol_decimal)");
}

// --- 1/cos^2 vs tan*tan: the carve-out does NOT make these equal -------------------------------
// Hand derivation (independent of any engine output): sec^2 - tan^2 = 1, so at x = 0 the left side
// is 1 while tan(0)^2 is 0 — the two ARE different functions, with a value witness, not just a hole.
// Expected result is therefore FALSE, and the mathematically correct partner (sec^2 = tan^2 + 1) is
// currently NOT proven by the engine: that is the documented DEC-06 completeness gap (same gap the
// algebra family pins for tan^2 = sec^2 - 1), recorded as absence, never as an aspirational value.
void test_inverso_cos_quadrado_distinto_de_tan_ao_quadrado() {
  const Expression inverse_cos_squared = pow(cos(X()), number(-2));
  const Expression tangent_squared = mul({tan(X()), tan(X())});
  check(!equivalent(inverse_cos_squared, tangent_squared),
        "sec^2 vs tan^2 are genuinely distinct (differ by 1; witness x=0 gives 1 vs 0) — decided false");
  check(!equivalent(inverse_cos_squared, add({tangent_squared, kOne})),
        "GAP DEC-06: the TRUE identity sec^2 = tan^2 + 1 is NOT proven — reciprocal forms unproved");
  check(std::fabs(std::cos(0.0)) == 1.0 && std::fabs(std::tan(0.0)) < kPortedWitnessSeparation,
        "host witness for that difference: cos(0)=1 and tan(0)=0, i.e. 1 vs 0 at x=0");
}

// --- Witness sampling: value-based distinction at the ported rational seeds --------------------
// Retired rule, ported: if some sampled point separates the two sides beyond the threshold, they are
// DISTINCT functions. Independent evidence is host arithmetic; the engine's answer is asserted to
// AGREE with it (here the engine answers false, i.e. no proof of equality — the distinction stands).
void test_amostragem_testemunha_separa_tan_de_sen() {
  bool separated_everywhere = true;
  for (const double point : kSampleSeeds) {
    // tan(p)/sin(p) = 1/cos(p), which equals 1 only at cos(p) = ±1; none of the seeds is such a
    // point, so the separation is structurally expected to be far above the threshold.
    if (std::fabs(std::tan(point) - std::sin(point)) <= kPortedWitnessSeparation) {
      separated_everywhere = false;
    }
  }
  check(separated_everywhere,
        "witness rule: tan and sin differ at all three sampled rationals — DISTINCT by sampling");
  check(!equivalent(tan(X()), sin(X())),
        "engine agrees with the witness: tan = sin is not published (no proof of equality)");
}

// --- Definedness mismatch: (x^2-1)/(x-1) vs x+1 ----------------------------------------------
// Hand derivation: the quotient has the hole `pole-of:x-1` (POLYNOMIAL base ⇒ counted), the sum does
// not; at x = 1 the left side is undefined and the right side is 2. Per D01/D04 the pair is DISTINCT
// as functions even though the values coincide wherever both are defined (checked numerically at
// sample seed x=-4/9: both sides are 5/9). The engine publishes NO proof — the correct answer, since
// any unconditional proof would silently erase the hole. Recorded as absence (M3), not as a defect.
void test_definicao_um_lado_ausente() {
  const Expression quotient = (pow(X(), 2) - kOne) / (X() - kOne);
  const Expression sum = X() + kOne;
  check(!equivalent(quotient, sum),
        "D01/D04: (x^2-1)/(x-1) vs x+1 keeps no proof — the hole at x=1 makes them different functions");
  check(!equivalent(quotient, sum, assumptions({nonzero(X() - kOne)})),
        "measured ceiling: Nonzero(x-1) does NOT unlock the strict BOOL door for a division pair");
  const double point = kSampleSeeds[0];
  check(std::fabs((point * point - 1.0) / (point - 1.0) - (point + 1.0)) < tol_decimal,
        "host witness: at x=-4/9 both sides are 5/9 — the distinction rests on definedness alone");
}

// Dobras de potências principais de base negativa (equivalence.cpp: half_pi_cos_sin):
// (-1)^(1/2)=i, (-4)^(1/2)=2i, (-1)^(3/2)=-i — grade de π/2, ramo principal.
// Controle negativo: expoente fora da grade (1/4) não dobra para valor complexo.
void test_raizes_principais_base_negativa() {
  check(equivalent(make_pow(number(-1), rational(1, 2)), imaginary_unit()),
        "[PRINCIPAL] (-1)^(1/2) == i");
  check(equivalent(make_pow(number(-4), rational(1, 2)), make_mul({number(2), imaginary_unit()})),
        "[PRINCIPAL] (-4)^(1/2) == 2i");
  check(equivalent(make_pow(number(-1), rational(3, 2)), make_mul({number(-1), imaginary_unit()})),
        "[PRINCIPAL] (-1)^(3/2) == -i");
  check(!equivalent(make_pow(number(-1), rational(1, 4)), imaginary_unit()),
        "[PRINCIPAL] (-1)^(1/4) fora da grade π/2: não dobra para i");
  check(!equivalent(make_pow(number(-1), rational(1, 2)), number(1)),
        "[PRINCIPAL] (-1)^(1/2) != 1 (controle negativo)");
}

}  // namespace

static int symmath_suite_core_domain_contracts() {
  std::cout << "SymMath " << symmath_version() << " — domain-hole contracts D01/D04/N1\n";
  scenario("dominio_hole_x_sobre_x", test_dominio_hole_x_sobre_x);
  scenario("zero_pow_base_simbolica_n1", test_zero_pow_base_simbolica_n1);
  scenario("signo_dominio_real_raiz_quadrada", test_signo_dominio_real_raiz_quadrada);
  scenario("ramo_dominio_log_do_quadrado", test_ramo_dominio_log_do_quadrado);
  scenario("carveout_polo_transcendental", test_carveout_polo_transcendental);
  scenario("inverso_cos_quadrado_distinto_de_tan_ao_quadrado",
           test_inverso_cos_quadrado_distinto_de_tan_ao_quadrado);
  scenario("amostragem_testemunha_separa_tan_de_sen", test_amostragem_testemunha_separa_tan_de_sen);
  scenario("definicao_um_lado_ausente", test_definicao_um_lado_ausente);
  scenario("raizes_principais_base_negativa", test_raizes_principais_base_negativa);
  return report("domain-hole contracts D01/D04/N1 validos");
}

SYM_MATH_REGISTER("core_domain_contracts", "core", symmath_suite_core_domain_contracts)