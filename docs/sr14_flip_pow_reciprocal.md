# Fragment — [SR-14/INT-11] Generic Pow(base, −k) routing in split_reciprocal · owner-authorized flip

Batch commit: see the dispatcher PACKAGE. Binding record: `docs/decisoes_dono_2026-12-16.md` §Bonus-SR-14
(:75) plus card INT-11 (`docs/TODO.md`:233, conditionally released). Card context: G&R 2.173 family.

## Mathematical justification (owner-stated condition; this is not a metric target)
Pow(b, −k) = 1/b^k for b ≠ 0 — the exponent identity over Q implies that, inside a Mul factorization, a
factor Pow(b, −k) with integer k ≥ 2 is a legitimate reciprocal structure whose denominator is b^k. Without
b ≠ 0 the identity fails (0^(−k) is undefined), hence an EXPLICIT base ≠ 0 hypothesis is mandatory through
the existing Assumptions(nonzero) channel, DEC-S2 style (house precedent: the int-PAR(c) gate with
`nonzero(a)` and row_atan_symbolic; no new channel was invented). In addition, every Closed publication
already passes through the house derivation oracle (`confirms_antiderivative`, integrate.cpp:5-8), and the
pinned values were cross-checked against sympy INDEPENDENTLY during this batch.

## Implementation (additive at the boundary only; zero public signatures touched)
- `src/calculus/integrate.cpp`: new helper `generic_reciprocal_denominator` (identity plus justification
  header in code) and `split_reciprocal(e, const Assumptions* hypotheses=nullptr)`; hypothesis plumbing in
  `row_log_ratio`/`row_rational` (internal callers; the public signature stays intact). Chosen denominator
  representation: repeated product of b (the canonical inv form) for k ≤ 32; pow form above the defensive
  ceiling or for billion-digit exponents (fits_long_long guard). Body ≤ 30 lines (gate).
- **k = 1 byte-identical** (legacy contract D01/D04/2.173 untouched); negative fractional exponents are OUT
  of scope (a later generalization is its own mission; see gaps). Two poles: the unified refusal counting is
  preserved.

## Directive-2 labelling — FIRST USE in the repo (registered here as ordered)
Every pin in the new TU `tests/sr14_pow_reciprocal_flip_test.cpp` is labelled **[CONTRACT]** (promise to the
user: shape parity of the 2.173 class in POW form, the hypothesis gate, and the affine log form) or
**[CHARACTERIZATION]** (portrait of the measured state before/after the flip: legacy k=1 pins, anti-SOLV-003
neighbors with negative/radical/fractional bases, and permanent honest absences — droppable by a soundness
correction accompanied by justification). The new convention is registered in the file header for successors.

## Evidence (§7 active; measured RED-to-green transitions plus isolated drift-zero proof)
Probes probe..probe6 against the PRISTINE library and the ISOLATED patch (`git archive | tar -x -C
tmp/exec-sr14/{...}`; build-base vs pm-build; controlled comparison after attributing one false conditions
delta to foreign WIP in integ_detail.cpp on the live tree — updated house lesson: always compare the isolated
patch against pristine):
- **New gains** (status 7 absent → Closed under an explicit nonzero hypothesis; primitives verified by sympy):
  ∫dx/(x²+1)² in POW form (byte-identical to the inv-control port) and ∫(x²+3)/(x²+1)² = 2·[2.173 class] +
  arctan(x); log form ∫(x+a)/(a+x)² = ½·log((a+x)²). Measured equivalent re-routing: ∫(2x+1)^(−3) under the
  hypothesis publishes −1/(16(x+½)²) ≡ the legacy −1/(4(2x+1)²) (exact equivalence confirmed by sympy).
- **Total drift-zero** on the legacy paths without hypotheses: corpora p3/p6 byte-identical to baseline
  (including the anti-SOLV-003 neighbors: (−x)^(−2/−3), (√x)^(−3/−4), (x+1)^(−3/2) — all resolved by the
  intact legacy routes).
- The hypothesis gate is non-vacuous: the same input WITHOUT nonzero remains an absence (contract pin — promoted from characterization per SR-14 finding N-2, qa-batchsmall1 note N3 reconciliation).

## Deduplication / read-only localization first (as ordered)
Instance 2.173-1 is ALREADY asserted in `tests/calculus_integral_series_test.cpp:2546-2566` (∫dx/(x²+4x+5)²
via the INT-03 family, derivation oracle plus pinned canonical form) — NOT duplicated: this batch covers the
generic POW FORM (a different code path). D01/D04 are refusal pins in `tests/equivalence_100_test.cpp:232-233`
(intact: full ctest green). Live name-collision scan ("sr14") performed pre-write: unique. Coordination:
the src/calculus/integrate.cpp zone was clean before editing (foreign WIP was integ_detail.cpp plus
agents.txt — untouched and never staged; internal/text and core_format from fix SHC-186 had already landed
before this batch).

## Registered omissions (no silent omission)
- Negative fractional exponents (k ∉ ℤ): outside the flip (the identity would still hold, but the partial
  fraction consumers assume integers; the generalization is its own mission — gap 2 below).
- Non-affine bases requiring full atom-less partial fractions ((x³+1)², (a−x)/(a+x)², x/(a+x)²): they remain
  honest absences (partial fractions over Q(free atoms) is a distinct generalization; drift-visible
  characterization pin).
- k > 32: the pow form preserves the identity without an expanded product (defensive anti-bloat ceiling).

## Measured gates
Own declared build directory `tmp/exec-sr14/build-tests` (plus `head/build`, `head/build-exc`; isolated
pristine library with the patch in `pm-build`) · **full ctest on the pristine extraction with the isolated
patch: 31/31 green** · math_calculus green in BOTH profiles · function_length RC=0 (split_reciprocal
refactored to exactly 30 lines; baseline violations intact) · **module budget delta recorded (directive 6):
artifact = libsymmath.a, target = symmath, toolchain = MinGW-UCRT/g++16.2, flags = Release+DEV_OPT=ON,
Δ = +1,928 B (3,865,796 → 3,867,724; +0.05%); LTO row N/A (gate builds without SYMMATH_LTO)** · explicit
staging of this batch's paths only.

## Gaps to feature (later missions once arbitrated; drift-visible pins return the trigger)
1. Negative fractional k in the split (partial-fraction consumers first).
2. Full partial fractions over Q(free atoms)[x] for cubic/parametric non-affine bases (closes the three
   characterization cases).
3. Hypothesis echo into result.conditions for the new route (precedent limitation of int-PAR(c) is recorded
   there; owner decision whether to propagate or not).