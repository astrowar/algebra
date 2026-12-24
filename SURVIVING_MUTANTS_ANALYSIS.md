# Surviving Mutants Analysis (Phase 6)

Campaigns run: hand-authored catalog (25 mutants, `tools/mutation/mutate.py`)
and generated conventional mutants on `src/internal/rat_detail.cpp` (20
generated, 17 valid, 1 invalid). All results in `tools/mutation/*_results.json`.
Baseline: see `MUTATION_BASELINE.md`. A mutant is reported here only if it
survived its targeted suite *and* the wider internal oracle
(`math_calculus|math_solver|math_linalg|consolidation_characterization`).

## Summary

| Mutant | Verdict | Classification |
|---|---|---|
| RD06 `integer_lcm` without gcd | SURVIVED | **Proven equivalent** |
| G09 bareiss `replacement <= 0` | SURVIVED | **Proven equivalent** |
| G13 bareiss `sign >= 0` | SURVIVED | **Proven equivalent** |
| G15 `multiply_by_linear_factor` `poly.size()+2` | SURVIVED | **Proven equivalent** |
| G04 `try_rational_entry` `||`→`&&` | SURVIVED → KILLED after pin | Uncovered (null path) |
| G07 `rat_gauss_solve` `||`→`&&` | SURVIVED → KILLED after pin | Uncovered (empty grid) |
| G08 bareiss pivot search `k+1`→`k+2` | SURVIVED → KILLED after pin | Uncovered (row-swap path) |
| G14 `rat_determinant({})` → 0 | SURVIVED → KILLED after pin | Uncovered (empty matrix) |
| G16 `multiply_by_linear_factor` `index+1`→`index+2` | SURVIVED → KILLED after pin | Uncovered (Lagrange) |
| G17 Lagrange `basis{Rational{0}}` | SURVIVED → KILLED after pin | Uncovered (Lagrange) |
| G18 Lagrange weight `Rational{1}`→`Rational{0}` | SURVIVED → KILLED after pin | Uncovered (Lagrange) |
| G05 generated (build break) | INVALID | Syntax/compile break — excluded from scores |

Final scores after oracle strengthening: catalog 24 killed / 1 proven-equivalent
(adjusted score 24/24 = 100% on non-equivalent); generated rat_detail: 14 killed /
3 proven-equivalent / 1 invalid (adjusted 14/14 = 100%).

## Proven-equivalent mutants

### RD06 — `integer_lcm` without gcd reduction (`src/internal/rat_detail.cpp`)
- **Mutation:** `result = (result / igcd(result, value)) * value` → `result = result * value`.
- **Why equivalent:** the only consumers (`rat_determinant`, `cardano_detail`)
  need a *common multiple* of the denominators: the scaled integer matrix is
  `entry * (scale / den)` and the determinant is divided by `scale^n`. The
  product of denominators is a common multiple, so every published result is
  identical; only intermediate integer sizes grow. Verified by reading both
  call sites.
- **Action:** none. **Verification:** re-run RD06 after any change to
  `rat_determinant`/`cardano_detail` scaling.

### G09 — bareiss pivot search `replacement <= 0` (`bareiss_step`)
- **Mutation:** `if (replacement < 0) return false;` → `<= 0`.
- **Why equivalent:** `replacement` is initialized to `-1` and only ever set to
  a row index `>= k + 1 >= 1`. The value 0 is unreachable, so `< 0` and
  `<= 0` coincide on every reachable state.
- **Action:** none.

### G13 — bareiss determinant sign `>= 0` (`bareiss_determinant`)
- **Mutation:** `return sign > 0 ? ... : -...` → `sign >= 0`.
- **Why equivalent:** `sign` starts at 1 and flips on each row swap; the
  invariant `sign ∈ {+1, −1}` holds throughout, so `>= 0` ⟺ `> 0`.
- **Action:** none.

### G15 — `multiply_by_linear_factor` size `poly.size() + 2`
- **Mutation:** product vector gets one extra trailing slot.
- **Why equivalent:** the extra slot is never written (loop writes indices
  `index` and `index+1` for `index < poly.size()`) and stays `Rational{}` (zero);
  callers (`lagrange_coefficients`) sum it into `total`, adding zero. Trailing
  zeros do not change the coefficient vector's meaning.
- **Action:** none.

## Uncovered mutants (fixed by oracle strengthening, Phase 8)

All seven were killed by pins added to
`tests/consolidation_characterization_test.cpp::test_mutation_guided_pins`
after the first campaign. No production code was changed for any of them —
the defect was in the test oracle, not the implementation.

| Mutant | Uncovered path | Pin added |
|---|---|---|
| G04 | `try_rational_entry(null)` (short-circuit trap) | `try_rational_entry(Expression()) == nullopt` |
| G07 | `rat_gauss_solve` with empty / zero-column grid | `rat_gauss_solve({})` and `rat_gauss_solve({{}})` decided + consistent |
| G08 | Bareiss pivot search skipping row `k+1` | `determinant([[0,1],[1,0]]) == -1` (forces a row swap); 3×3 determinant pin |
| G14 | `rat_determinant({})` convention | `rat_determinant({}) == 1` |
| G16 | `multiply_by_linear_factor` coefficient shift | `lagrange_coefficients(0,1,2; 1,4,9) == [1,2,1]` |
| G17 | Lagrange basis initial value | same pin |
| G18 | Lagrange weight numerator | same pin |

Root cause (common): **no internal test exercised exact Gauss / determinant /
Lagrange** — `math_linalg` covers only vector geometry, and `gaussian` covers
`GaussianValue`. The paths were exercised only indirectly via the REPL corpus.
The characterization suite now pins them directly.

## Factor campaign (Phase 10 iteration, `src/algebra/factor.cpp`)

12 valid generated mutants: 5 killed initially, 7 survived. Root cause: the
only `factor` test suite (`tests/algebra_expand_factor_test.cpp`, 91 checks)
was **orphaned — not referenced in `CMakeLists.txt` at all**, so it never
built or ran. Wiring it in exposed 3 stale expectations, fixed as follows:

- `polynomial_resultant`/`polynomial_discriminant` now return
  `std::optional<Expression>` — test updated to the optional API.
- **Production defect fixed:** `polynomial_discriminant` returned a null
  `Expression` inside an `optional` instead of `nullopt` for degree < 2
  (`src/algebra/polynomial.cpp:917`).
- One `expand` expectation updated to the deliberate FIXED-BUG-DAS-01
  behavior (`base^0 → 1` in `combine_powers`; DEC-09=A lives in
  `poly_canon`). One form comparison made canonical (operand order).

After wiring + oracle strengthening (form pins for `factor_terms`, null and
non-polynomializable pins for `factor_list`/`factor_content_and_primitive`):
11 killed, 1 proven-equivalent (G06: `minimum < 0 ? 0 : minimum` → `<= 0` —
identical for `minimum == 0`, which returns 0 in both branches).

## Invalid mutants

- **G05** (generated, `rat_detail.cpp` line 127): build break — excluded from
  all scores per mutation.md §25. Generated operators produce some
  uncompilable mutants by construction; the INVALID rate on this file was
  1/20 (5%), acceptable for a first-generation operator set.
- **E10 / R04** (ported catalog): initially INVALID because their exact-text
  anchors had rotted against current source. Anchors refreshed; both now kill.

## Remaining uncertainty

- Generated-operator coverage of `rat_detail.cpp` was capped at 20 mutants
  (first 20 unique lines). Deeper operators (loop-bound, assignment, return
  value) are not yet implemented — see `MUTATION_OPERATOR_CATALOG.md`.
- Equivalent-mutant proofs above are by manual range/invariant analysis, not
  by a solver; they are recorded here for re-verification if the surrounding
  code changes.
