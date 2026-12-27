# TEST_STRATEGY — Property-Based / Oracle Testing for the Proposed Types

## Principles

1. **Test the invariant, not the example.** The five recent fixes
   each had a concrete counterexample (`(r-1)²(r²+1)(r-3)`,
   `r³-2r²+r-1` residual, `r⁴+1`). Each is a property in disguise:
   multiplicity is preserved under deflation; radical groups
   cancel under canonical keys; basis size equals degree.
   Property tests (X-01) find the next instance; examples only
   pin the last one.
2. **The runtime oracle is a test.** Integration already proves
   candidates by differentiation; `RootSet` can prove roots by
   substitution. Promote the runtime gate to a property test with
   generated inputs (X-02).
3. **Mutation-test the seams that fixed bugs live in.** If a
   mutant that re-introduces the `tried` lifetime bug survives,
   the test suite does not cover the property (X-03).
4. **Fuzz the untrusted-input boundaries.** Serialization depth
   and `LLONG_MIN` exponents are the two proven crash/UB classes
   (F-05, F-11) (X-04).

## X-01 — Property tests for pure kernels (per module)

| Kernel | Property | Generator | Catches |
|---|---|---|---|
| `DensePoly` deflation | `deflate(p, r)` then re-expand equals `p`; multiplicity = number of successive deflations by `r` | polynomials from a random root multiset | the `tried` lifetime class (T-07/S-01) |
| `RootSet` | `RootSet::expand()` has exactly `Σ multiplicity` entries; `by_key` size = distinct roots | root multisets over Q | occurrence-vs-distinct (T-02) |
| `CanonPoly` | `add`/`mul` commutative/associative; `gcd` divides both operands | random sparse polys over Q | canonical-form drift (C-01) |
| Radical key (C-02) | `radical_key(√207) == radical_key(3·√23)`; groups cancel iff keys equal | random rational radicands | the `cardano_residual_is_zero` class |
| `PowerClass` (T-09) | total: every (base-sign × exponent-sign) pair classifies; `0^k` matrix matches the F-06 table | sign × exponent matrix | F-06/F-07 class |
| `DistinctSet` (T-03) | `add(x); add(x)` yields one element, regardless of order | permutations of a multiset | unsorted-`unique` class (C-04) |
| `FnKind` registry (T-08) | serialize∘deserialize = identity for **all** kinds | enumerate registry | F-04 class (currently only 5 kinds tested) |
| `Node::depth` (S-04) | `depth(rebuild(node, shallow)) == 1 + max(child depths)` | random trees near the 512 ceiling | F-13 class |
| `sign_of` | sign flips preserve truth value for rational substitutions | rational samples | F-06 downstream |

Tooling: the repo has no property-testing framework yet; a
seeded pseudo-random generator + shrink-by-retry (report the
smallest failing input) is sufficient and dependency-free
(house rule: no third-party dependencies). Keep generators in
`tests/` beside the existing harness (`tests/harness.hpp`).

## X-02 — Coverage matrix: class × order × root type

Current coverage (from `docs/audit/TEST_GAPS.md` and the
mutation reports) is example-driven. Proposed matrix for the
solver/ODE families — every cell either has a property test or a
named refusal test:

| Family | Orders | Root types | Must assert |
|---|---|---|---|
| Rational roots | 2–6 | rational, multiple (×2, ×3), rational+irrational mix | multiplicity in `RootSet`; no Cardano fallback for a multiple rational root |
| Cardano | 3 | one real, three real, complex pair, multiple | residual gate closes; `partial` only when complex pair is genuinely absent (policy) |
| Ferrari / even quartic | 4 | rational, radical, complex `y`, `y` sign-unknown | `DistinctSet` dedup; `real_only` refusal when sign unknown |
| Binomial / cyclotomic | 4–7 | `rⁿ ± 1`, Φₚ | basis size == order; de Moivre gate per pair |
| Constcoef ODE | 2–6 | rational, complex pair, repeated, mixed | basis size == order; `residual_verified` per gate |
| Integration | — | elementary, `erfi`, `ProvenNonElementary`, PV | differentiate∘integrate == identity on proven domain; refusal kind (E-01) |
| Series / limits | — | radius, conditional, divergent | `NotProven` vs `BudgetExhausted` distinction |
| Inequalities | — | `0^k` matrix, Sturm critical roots | `Sign` proof gates; refusal qualifier precision (F-09) |

Empty cells are *explicit* refusals with a named kind, never
silence (house rule). The matrix should be generated from the
test harness, not maintained as prose.

## X-03 — Mutation testing of the solver

Existing mutation infrastructure: `tools/mutation/`,
`MUTATION_BASELINE.md`, `MUTATION_OPERATOR_CATALOG.md`. Target
the defect classes, not just line coverage:

- **Lifetime mutants:** move `tried` outside the deflation loop
  (the pre-fix shape); drop the `processed_roots` dedup in
  `characteristic_basis`; remove the `depth = 1` reset in
  `rebuild_node`. Each must be killed by a property test.
- **Dedup mutants:** replace `DistinctSet::add` with `std::unique`
  without sort; drop `small_sort` before `unique` in
  `polynomial.cpp:147` etc.
- **Key mutants:** drop the `radical_counts` squarefree step in
  `cardano_residual_is_zero`; drop `std::sort(others, format)`.
- **Taxonomy mutants:** change a `NotProven` site to
  `ResourceLimit`; change `NotSupported` defaults to `None`.
  These mutants are killed only if tests assert *kinds*, not
  just "refused". This is the strongest argument for E-01: today
  the mutation is undetectable.

Measure: kill rate per class, not overall. Keep the existing
`repl_results_*.json` mutation baselines untouched (pre-existing
untracked files).

## X-04 — Fuzzing seeds

Seed corpora from the proven failure classes:

| Boundary | Seed inputs | Expected |
|---|---|---|
| `deserialize_expression` | 600-deep nesting, truncated/unknown `f:` indices, `LLONG_MIN`/`LLONG_MAX` literals | `nullopt`, never abort (F-05) |
| `integrate` / `series` / `parity` | `x^LLONG_MIN`, `x^LLONG_MAX`, `series(…, LLONG_MAX)` | refusal, no UBSan report (F-11) |
| `RationalInterval::pow` | exponents 0, 1, 1023, 1024, 1025, 100000 | `nullopt` above cap, promptly (F-12) |
| `cardano_residual_is_zero` | cubics with `√207`-type radicands, mixed `u³`/`A` forms | residual proven iff true zero |
| `find_roots` | polynomials with root multiplicity ≥ 2, mixed rational/irrational | `RootSet` multiplicities correct |
| `solve` / `ode_solve_exact` | equations with parameter degeneracies (`x=0` division, singular solutions) | conditions travel with result; no silent loss |

Run under ASan+UBSan (`host-sanitize` preset, per
`FINAL_REVIEW.md`: full ctest 48/48 with no reports). Fuzzing
harnesses are new files under `tests/` (or `tools/`), never edits
to existing tests' expectations.

## X-05 — How each proposal changes testability

| Proposal | Testability effect |
|---|---|
| T-01 `ClosedFormRoot` | Root-form assertions become variant matches; no tree inspection in tests. |
| T-02 `RootSet` | Multiplicity is a field to assert (X-01) instead of inferred from list positions. |
| T-03 `CanonicalKey`/`DistinctSet` | Dedup properties are directly testable; order-independence is the property. |
| T-06 `GateReport` | Tests assert *which* gate failed, not just "refused" — the E-01 mutation killers. |
| T-07 `AttemptScope` | Lifetime mutants become killable (X-03). |
| T-08 FnKind registry | Compile-time `static_assert` + exhaustive round-trip property. |
| T-09 `PowerClass` | The `0^k` matrix is a table test, not 8 scattered cases. |
| S-03 strategy chain | "Which strategy ran and why did it stop?" is inspectable from the result. |
| S-04 fallible builder | Depth fuzzing returns `nullopt` instead of crashing the harness. |
| E-01 kinds | Tests assert `NotProven` vs `BudgetExhausted` (previously indistinguishable). |
| esp32 (S-05) | Conformance tests on the shared subset (6 byte-identical files as baseline); no shared property tests until the fork is reconciled. |

## Limitations

- Property testing needs a generator framework the repo does not
  have; X-01 is a build, not a config change (dependency-free,
  seeded PRNG + shrinking).
- The coverage matrix (X-02) is a target, not a measurement:
  current coverage was 81.2% line coverage in `src/` at the prior
  audit (`docs/audit/ARCHITECTURE_OVERVIEW.md`) and was not
  re-measured for this analysis.
- Numeric oracle tests (X-02 numeric row) need a high-precision
  reference; mpmath/SymPy are available as *test oracles* only,
  never as runtime dependencies.
