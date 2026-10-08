# Equality Engine — Phase 4: Rational Function Equality

**Project:** `algebra` (C++20 symbolic algebra library)  
**Status:** Implemented 2026-10-08 (`rational.hpp` + rational tier in `equality_detail.hpp`; 113 equality checks pass, including the RF-01…RF-20 and RP-01…RP-08 acceptance tests)  
**Prerequisites:** Phase 1 — Context and Policies; Phase 2 — Domain Analysis; Phase 3 — Polynomial Equality  
**Out of scope:** Trigonometric identities, general rewrite-rule derivation, proof search, e-graphs, and symbolic equation solving.

## 1. Goal

Extend `check_equality(A, B, context, options)` to determine whether two **rational expressions** are equal under the selected domain policy. A rational expression is a quotient of multivariate polynomials, potentially represented by nested arithmetic in the expression tree.

Examples:

- `(x^2-1)/(x-1)` and `x+1` have the same values wherever the first expression is defined, but do not have the same original real domain.
- `x/x` and `1` agree for `x != 0`, but differ as partial functions on the unrestricted real universe.
- `1/x + 1/y` and `(x+y)/(x*y)` agree for `x != 0` and `y != 0`.

The aim is to **prove** equality where justified, provide **verified counterexamples** where possible, and otherwise return `Unknown`. Failure to prove equality must never be treated as proof of inequality.

## 2. Existing Architecture to Reuse

The current acceptance tests describe these working tiers:

1. **Structural:** identical trees can be proven equal (subject to valid context).
2. **Canonical:** deterministic normalization proves straightforward equivalent forms under exact arithmetic.
3. **Polynomial:** exact coefficient maps prove polynomial identities; verified valuations disprove them when appropriate.

Existing infrastructure to reuse:

- `Expr<N>` and `parse<N>()`;
- `check_equality()`, `EqualityResult<N>`, `EqualityContext`, `EqualityOptions`;
- `EqualityStatus::{Equal, NotEqual, Unknown}`;
- `DomainPolicy::{SameDomain, CommonDomain}`;
- `ArithmeticSemantics`, `ProofTier`, and `ProofMethod`;
- domain guards and assumptions, including `NonZero`;
- exact `Rational` arithmetic, polynomial coefficient maps, and counterexample validation.

> **Compatibility:** Phase 4 should add a new proof tier and method without changing the meaning of existing Phase 1–3 results. The tests shown for the current codebase are specifications of intended behavior, not evidence from a fresh run of the implementation.

## 3. Mathematical Semantics

Let the context define an admissible universe of assignments **U**. Let `Dom(A)` and `Dom(B)` be the **original** domains of the two expression trees, intersected with U.

### 3.1 SameDomain (default)

`Equal` requires both:

1. `Dom(A) = Dom(B)` within U; and
2. `A(v) = B(v)` for every assignment v in that domain.

A verified assignment at which exactly one side is defined is sufficient for `NotEqual` under this policy. If the domains cannot be proven equal and no counterexample is found, the result is `Unknown`, even when the rational values are provably equal wherever both are defined.

### 3.2 CommonDomain

Compare values only on `Dom(A) ∩ Dom(B)` within U. Proving an identity on that common domain may return `Equal` even when original domains differ.

**Required policy decision:** Define the behavior for an *empty* common domain explicitly. Recommended default: `Unknown` with a diagnostic such as `empty or unproven nonempty common domain`, rather than reporting a potentially misleading vacuous `Equal`. If an explicitly formal vacuous-truth mode is supported later, make it a separate documented option.

### 3.3 The original-domain rule

**Never discard guards introduced by the original syntax.** For example:

- `(x^2-1)/(x-1)` carries `x-1 != 0` even if its rational normal form becomes `x+1`.
- `(x/x)*0` carries `x != 0` even though its value is zero wherever defined.
- `1/(1/x)` carries `x != 0`; an algebraically equivalent flattened fraction must not silently extend its domain to `x=0`.

A value identity and a domain identity are different proof obligations.

## 4. Rational Representation

Introduce a conceptual intermediate representation:

```text
RationalForm:
    numerator: Polynomial
    denominator: Polynomial
    original_guards: DomainConditions
    proof_trace: optional transformations / provenance
```

The numerator and denominator are exact polynomial maps, not floating-point samples.

The invariant is:

```text
On every assignment satisfying original_guards:
    original_expression = numerator / denominator
    denominator != 0
```

The denominator must also be known nonzero wherever the original expression is defined. Normalization may reduce common factors **only while preserving the original guards**.

### 4.1 Extraction rules (conceptual)

For rational forms `a/b` and `c/d`:

| Expression | Candidate rational form | Additional concerns |
|---|---|---|
| polynomial `p` | `p/1` | Keep any guards from original syntax |
| `(a/b) + (c/d)` | `(ad + cb)/(bd)` | Combine guard sets |
| `(a/b) - (c/d)` | `(ad - cb)/(bd)` | Combine guard sets |
| `(a/b) * (c/d)` | `(ac)/(bd)` | Combine guard sets |
| `(a/b) / (c/d)` | `(ad)/(bc)` | Record that the **divisor expression** is defined and nonzero |
| `(a/b)^n`, integer `n > 0` | `a^n/b^n` | Check resource limits |
| `(a/b)^n`, integer `n < 0` | `b^{-n}/a^{-n}` | Record nonzero base, including original guards |
| power zero | `1/1`, when permitted | Follow existing `x^0`, `0^0`, and domain conventions |

Unregistered function applications such as `f(x)`, `sin(x)`, or `sqrt(x)` are **not** automatically polynomial indeterminates for this tier. Such expressions must fall back to `Unknown` unless handled by a separately justified extension.

### 4.2 Exact numeric types

- Prefer exact coefficients (`Rational` or checked integer arithmetic).
- Preserve exact literal interpretation for `Real` only when the existing exact-arithmetic policy actually guarantees it.
- Under `ArithmeticSemantics::IEEE754`, do not use algebraic reassociation, cross multiplication, or cancellation as a universal equality proof unless a separate sound floating-point proof has been established.
- On coefficient overflow, unsupported exponents, or a resource limit, return `Unknown`; do not silently approximate.

## 5. Core Equality Test

If the extracted rational forms are:

\[
A = \frac{P_1}{Q_1},\qquad B = \frac{P_2}{Q_2},
\]

then, **where both denominators are nonzero**:

\[
A=B\quad\Longleftrightarrow\quad P_1Q_2-P_2Q_1=0.
\]

Define the cross-product difference:

\[
\Delta=P_1Q_2-P_2Q_1.
\]

Use Phase 3's exact polynomial normal form to determine whether `Delta` is identically zero.

**Important distinction:** If `Delta` is a nonzero polynomial, it does **not** follow that the expressions are unequal under every constrained context. For instance, `x` and `1` are equal under the assumption `x=1`. A `NotEqual` result requires a verified assignment in the admissible common domain where their values differ, or another sound argument that such an assignment exists.

## 6. Conceptual Algorithm

```text
FUNCTION RationalEquality(A, B, Context, Options):

    IF Context is inconsistent or unsupported:
        RETURN Unknown("invalid context")

    IF arithmetic semantics are not sound for exact rational rewriting:
        RETURN Unknown("arithmetic policy disallows rational proof")

    DA = AnalyzeOriginalDomain(A, Context)
    DB = AnalyzeOriginalDomain(B, Context)

    # Reuse Phase 2: a domain mismatch is decisive only under SameDomain.
    IF Options.domain_policy == SameDomain:
        witness = FindVerifiedDomainDifference(DA, DB, Context)
        IF witness exists:
            RETURN NotEqual(method=DomainWitness, witness=witness)

    RA = ExtractRationalForm(A, with_original_guards=true)
    RB = ExtractRationalForm(B, with_original_guards=true)

    IF extraction fails or exceeds limits:
        RETURN Unknown("not a supported rational expression")

    delta = ExactPolynomialSubtract(
        ExactPolynomialMultiply(RA.numerator, RB.denominator),
        ExactPolynomialMultiply(RB.numerator, RA.denominator)
    )

    IF arithmetic fails or exceeds limits:
        RETURN Unknown("exact rational comparison exceeded limits")

    IF delta is the zero polynomial:
        IF Options.domain_policy == SameDomain:
            IF ProveEquivalentOriginalDomains(DA, DB, Context):
                RETURN Equal(method=Rational, domain_evidence=...)
            RETURN Unknown("value equality proved; same domain unresolved")

        IF Options.domain_policy == CommonDomain:
            IF CommonDomainIsAcceptable(DA, DB, Context, Options):
                RETURN Equal(method=Rational, conditions=DA AND DB)
            RETURN Unknown("common domain empty or unresolved")

    # Different coefficient maps do not suffice for NotEqual under assumptions.
    witness = FindAndVerifyValueCounterexample(
        A, B, Context, DA AND DB, delta
    )
    IF witness exists:
        RETURN NotEqual(method=Rational, witness=witness)

    RETURN Unknown("could not prove equality or inequality")
```

The pseudocode intentionally keeps original domain analysis separate from rational-form normalization.

## 7. Integration with Proof Tiers

Recommended order within `check_equality()`:

```text
validate context
  -> inspect original domains
  -> structural tier
  -> canonical tier
  -> polynomial tier
  -> rational tier (NEW)
  -> Unknown
```

Keep existing domain-witness checks in their logically correct place. For example, a `SameDomain` mismatch may be detected before the rational tier; the resulting `ProofMethod` should remain `DomainWitness`, not be relabeled `Rational`.

Add a rational value-proof method and upper-bound tier. `max_tier` must remain an **upper bound**: stopping before Phase 4 should produce `Unknown` for cases whose value equivalence requires the rational tier.

## 8. Verified Counterexamples

A value counterexample must satisfy all of the following:

1. The assignment obeys every supported context assumption.
2. **Both** original expressions are defined at the assignment.
3. Both expressions can be evaluated without numeric ambiguity.
4. Their exact values are unequal.

A domain counterexample is different: one original expression must be defined while the other is undefined. Such a counterexample disproves `SameDomain` equality but **not** `CommonDomain` value equality.

An unsuccessful bounded witness search leads to `Unknown`, not `Equal`. With infinitely many variables or constraints, witness search is generally incomplete.

## 9. Acceptance Tests

These tests extend the current Phase 1–3 suite. `Rational` below is a **proposed proof method**; exact naming can follow the existing enums.

### 9.1 Value identities

| ID | A | B | Policy / context | Expected |
|---|---|---|---|---|
| RF-01 | `(x^2-1)/(x-1)` | `x+1` | CommonDomain | Equal (Rational) |
| RF-02 | `x/x` | `1` | CommonDomain | Equal (Rational) |
| RF-03 | `x/x` | `1` | SameDomain, `x != 0` | Equal (Rational) |
| RF-04 | `1/x+1/y` | `(x+y)/(x*y)` | SameDomain | Equal (Rational), if domain equivalence is proved |
| RF-05 | `(x+1)/x` | `1+1/x` | SameDomain | Equal (Rational), if domain equivalence is proved |
| RF-06 | `1/(1/x)` | `x` | CommonDomain | Equal (Rational) |
| RF-07 | `(x^2-1)/(x-1)` | `x+1` | SameDomain, `x != 1` | Equal (Rational) |
| RF-08 | `(x^2-1)/(x-1)` | `x+1` | SameDomain | NotEqual (DomainWitness, `x=1`) |
| RF-09 | `x/x` | `1` | SameDomain | NotEqual (DomainWitness, `x=0`) |
| RF-10 | `(x/x)*0` | `0` | SameDomain | NotEqual (DomainWitness, `x=0`) |
| RF-11 | `1/(1/x)` | `x` | SameDomain | NotEqual (DomainWitness, `x=0`) |
| RF-12 | `1/x` | `1/y` | SameDomain | NotEqual (verified domain or value witness) |

### 9.2 Non-identities and context sensitivity

| ID | A | B | Policy / context | Expected |
|---|---|---|---|---|
| RF-13 | `1/x` | `2/x` | SameDomain | NotEqual with common-domain value witness, e.g. `x=1` |
| RF-14 | `(x+1)/x` | `1/x` | CommonDomain | NotEqual with value witness, e.g. `x=1` |
| RF-15 | `x/x` | `1` | SameDomain, `x > 0` | Equal (Rational) |
| RF-16 | `1/x` | `1` | SameDomain, `x=1` | Equal, **if equality assumptions are expressible and proven** |
| RF-17 | `1/x^2` | `x^-2` | SameDomain | Equal, **if** `NonZero(x^2) iff NonZero(x)` can be proved; otherwise Unknown |
| RF-18 | `f(x)/f(x)` | `1` | CommonDomain, unregistered `f` | Unknown |
| RF-19 | `sqrt(x)/sqrt(x)` | `1` | CommonDomain | Unknown until function and nonzero-domain semantics are supported |
| RF-20 | `x^100000/x` | `x^99999` | CommonDomain, bounded polynomial degree | Unknown on resource exhaustion |

### 9.3 Policy and regression checks

| ID | Case | Expected |
|---|---|---|
| RP-01 | RF-01 with `max_tier=Polynomial` | Unknown |
| RP-02 | RF-01 with `max_tier=Rational` | Equal |
| RP-03 | RF-01 under IEEE 754 semantics | Unknown unless a sound IEEE proof exists |
| RP-04 | RF-01 with contradictory context | Unknown / rejected before proof |
| RP-05 | RF-08 domain witness | Must identify which side is undefined |
| RP-06 | Re-running RF-01 | Same status, proof method, and context ID |
| RP-07 | Coefficient arithmetic overflow | Unknown, never a false proof |
| RP-08 | Unknown because domain equivalence is not proved | Diagnostic explains unresolved domain obligation |

**Test maturity note:** Some `Equal` expectations above depend on strengthening the Phase 2 domain implication prover. Track those dependencies explicitly; do not loosen soundness criteria merely to make the rational test pass.

## 10. Important Edge Cases

### 10.1 Zero denominators

- `1/0` is undefined everywhere under ordinary real/rational semantics.
- Dividing by an expression that is zero on some assignments must retain those exclusions.
- An everywhere-undefined rational expression must not automatically compare `Equal` to a defined expression.

### 10.2 Guard equivalence

Examples such as `NonZero(x^2)` versus `NonZero(x)` require algebraic reasoning in the guard prover. If the equivalence cannot be established, return `Unknown` for `SameDomain` even if the cross-product identity is proven.

### 10.3 Special context assumptions

A nonzero cross-product polynomial can vanish on a constrained universe. For example, assuming `x=1` makes `1/x` and `1` equivalent within that context. Phase 4 must never conclude `NotEqual` solely by comparing polynomial maps under such assumptions.

### 10.4 Resource bounds

Guard against exponential expansion, enormous exponents, huge multivariate coefficient maps, and arithmetic overflow. Record a clear diagnostic and return `Unknown` when limits are reached.

### 10.5 Floating-point semantics

Algebraic rational identities hold over exact fields, but not automatically under finite-precision evaluation with intermediate rounding, infinities, signed zeros, or NaNs. Preserve the existing IEEE 754 gate.

## 11. Implementation Milestones

**4A — Extraction:** Convert supported arithmetic expression trees into exact `(numerator, denominator)` polynomial pairs, retaining original guards. Validate extraction separately from equality.

**4B — Identity proof:** Compare rational forms using exact cross products and Phase 3's polynomial coefficient maps. Return `Equal` only after the chosen domain obligation is discharged.

**4C — Counterexamples:** Reuse context-aware valuation generation and exact evaluation to disprove rational value equality or `SameDomain` equivalence.

**4D — Integration:** Add the new `ProofTier` / `ProofMethod`, diagnostics, and budget handling to `check_equality()`.

**4E — Regression:** Run the existing acceptance suite unchanged, then add the RF/RP cases above.

## 12. Definition of Done

Phase 4 is complete when:

- [x] Supported rational expressions are extracted into exact polynomial numerator/denominator pairs. — `try_to_rational_form` (§4.1, `rational.hpp`); `Apply`, symbolic/non-integer exponents, and limit overruns fail to `Unknown`.
- [x] Original expression-domain guards survive all transformations and cancellations. — Guards are read from the original trees via `analyze_domain`; extraction never touches them (RF-01/02/10/11 conditions and witnesses prove it).
- [x] Cross-product equality is checked using exact polynomial operations. — `Δ = P1·Q2 − P2·Q1` via overflow-checked `mul_map`/`sub_map`.
- [x] `SameDomain` and `CommonDomain` have distinct, documented semantics. — SameDomain requires guard-set equivalence (RF-04/16/17 → Unknown when unproven); CommonDomain requires a nonempty common-domain witness and reports unimplied guards as `conditions`.
- [x] Domain mismatches and value mismatches produce different certified witnesses. — DomainWitness (phase 2, unchanged) vs verified value witnesses (`find_rational_value_witness`, RF-13/14/16, CT-11).
- [x] Constrained contexts cannot cause incorrect `NotEqual` conclusions. — Every witness re-verifies universe + all guards + `try_eval` on both sides (RF-16, RP-04; §10.3 honored: Δ ≠ 0 alone never disproves).
- [x] Unsupported syntax, IEEE 754 restrictions, and resource failures safely return `Unknown`. — RP-03 (IEEE gate), RP-07 (overflow), RF-19 (Apply), RF-20 (degree bound), RF-08 (symbolic exponent).
- [x] `max_tier` correctly gates access to the rational tier. — RP-01/RP-02: capping at `Polynomial` leaves RF-01 `Unknown`; `Rational` proves it.
- [x] Existing Phase 1–3 regression tests continue to pass. — 8 expected flips updated (rational tier now decides them); all other checks green.
- [x] New Phase 4 acceptance tests pass, except clearly labeled dependencies on later domain-reasoning improvements. — Labeled `Unknown` dependencies (deferred to §13): RF-04, RF-16 (domain equivalence), RF-17 (guard implication `x² ≠ 0 → x ≠ 0`).

## 13. After Phase 4

Potential next steps include stronger symbolic guard implication, symbolic analysis of root and logarithm domains, and eventually a declarative identity-rule engine. These are **not required for Phase 4**. The central deliverable is a sound, explainable rational equality tier built on the polynomial infrastructure already present.
