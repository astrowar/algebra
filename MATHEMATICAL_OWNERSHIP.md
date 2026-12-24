# Mathematical Ownership — Evidence-Based Inventory

Baseline: HEAD `ea43dac7`. "Owner" = the single implementation other code should
call. "Competitor" = a second implementation of the same mathematical decision.
"Justified exception" = a second implementation that is *not* duplication because
its domain, representation, or contract genuinely differs. Evidence standard:
call-site grep + header comment + (where noted) `docs/size_ledger.md` prior
measurement. Unverified items are marked **(unverified)**.

## 1. Ownership table

| Responsibility | Authoritative owner | Competitors | Consumers | Verdict |
|---|---|---|---|---|
| Integer GCD | `Integer::gcd` (`src/core/integer.cpp:534`) | `igcd` alias (`rational_value.cpp:64`) — trivial | `Rational` normalization, `poly_canon::rational_gcd` | **Single owner + alias.** Alias is fine; do not delete (public). |
| Rational normalization (gcd + sign) | `Rational` type (`src/core/rational_value.cpp`) | `canon_rat_*` wrappers (SC-02) | everywhere | **Single owner.** Wrappers are the redundancy. |
| `Rational` → `double` (sampling) | `num_detail::rational_to_double` (`src/numeric/num_detail.cpp:389`) | `numeric_core.cpp:76` static duplicate (weaker contract); `structural.cpp:311` `DoubleView` wrapper | `NumericValue::to_double`, `optimize`, `ode` | **Owner identified; duplicate confirmed.** Layering decision needed (SC-07). |
| Structural equality | `expr_equal` (`src/core/expression.cpp:294`, `operator==`) | `same_var` ×4 (SC-08); `canon_rat_functions_equal` (rational-function equality — different decision) | all engines | **Single owner.** Wrappers only. |
| Substitution | `substitute` overloads (`src/algebra/structural.cpp:217–272`) | none found | `solve`, `optimize`, `ui/adapter` | **Single owner.** Positive finding (SC-09). |
| Polynomial in one variable (dense rational) | `DensePoly` (`src/internal/dense_rat_poly.*`) | `solve_detail.hpp:25` redefines `DensePoly`; `integ_detail::ExprPoly`/`read_poly` | `integ_detail`, `solve_detail`, `solve` | **Split ownership.** Consolidate (SC-01, SC-14). |
| Multivariate polynomial (canonical) | `CanonPoly` (`src/internal/poly_canon.*`) | none for multivariate | `polynomial.cpp`, `groebner` (via `pv_*`) | **Single owner.** Do not merge with dense (different invariant). |
| Univariate divrem / GCD / content | **none** — split: `dense_rat_poly::poly_div`, `poly_canon::division_step`/`rational_gcd`, `polynomial.cpp::pv_divrem`/`pv_gcd` | each other | `integ_detail`, `polynomial`, `groebner`, `limit_detail` | **No owner.** Extract kernel (SC-01). |
| Polynomial degree / leading coefficient | Public `degree` (`src/algebra/polynomial.cpp:543`) | local readers in `integ_detail`, `integrate`, `cardano_detail`, `limit_detail` | all solvers | **Partial owner.** Decision helper needed (SC-10). |
| Affine-in-one-variable extraction | `linear_form` (`src/internal/linear_form.*`) | local extraction in `ode_exact`, `calc_detail`, `limit_detail`, `eigen`, `linalg/solve` | `inequalities`, `solve`, `solve_detail` | **Owner exists; under-adopted** (SC-05). `linalg` systems are a justified exception. |
| Rational-root enumeration | `solve_detail::divisor_candidates` / `poly_value` / `deflate_by_root` | **(unverified)** possible local copy in `solve.cpp` (SC-16) | `integ_detail` (confirmed via `size_ledger.md` §9.5), `solve` | **Owner identified.** Verify no second enumerator (SC-16). |
| Partial fractions / cover-up | `calc_integ::cover_up` (`src/calculus/integ_detail.cpp:230`) | none (confirmed in `size_ledger.md` §9.5) | `integrate.cpp` via `ProperPlan` | **Single owner.** Positive finding. |
| LIATE ordering | `liate_rank` (`src/calculus/integ_detail.cpp:1113`) | `pick_liate` (`src/calculus/integrate.cpp:1279`) | `row_parts` | **Split ownership** (SC-11). One ordering table. |
| Arctan / inverse-trig rows | `row_atan*` family (`src/calculus/integrate.cpp:640–876`) | each other (4 near-parallel variants) | `integrate_node` dispatch | **Family, not owner.** Unify on denominator shape (SC-11). |
| Pole / singularity scan | **none** — `integ_detail` pole audit + `integrate.cpp` bound checks + `limit_detail` | each other | definite integration, limits | **No owner** (SC-12). |
| Differentiation (symbolic) | `differentiate` / `diff_detail` (`src/calculus/differentiate.cpp`, `diff_detail.cpp`) | `catalog_derivative` (grep hit, unverified whether it is a table or a second engine) | `series`, `ode`, `integrate` verification | **Owner presumed; verify** `catalog_derivative` (SC-30 adjacent). |
| Integration dispatch | `integrate_node` / `row_*` (`src/calculus/integrate.cpp`) | `integ_closure`, `integ_radical`, `integ_trigpow` (sub-kernels, not competitors) | public `integrate` | **Single owner + sub-kernels.** Layering is correct (SC-11). |
| Limits | `limit_detail.cpp` (2,166 LOC) | polynomial/GCD machinery re-derived locally **(unverified)** (SC-15) | public `limit` | **Owner presumed.** Audit local GCD (SC-15). |
| Series / Taylor | `src/calculus/series.cpp` | `series_extensions.cpp`, Taylor rows in `limit_detail`/`integrate` **(unverified)** | `series`, `limit` | **Owner presumed** (SC-30). |
| `expand` | `src/algebra/expand.cpp` | `arith_fold` (folding, not distribution) | `simplify`, `integrate` fallback | **Single owner.** `arith_fold` is a different operation. |
| Arithmetic folding | `src/algebra/arith_fold.cpp` | `simplify_detail` folds **(unverified)** (SC-28) | `simplify`, `expand` | **Owner presumed** (SC-28). |
| `simplify` rewrite engine | `src/algebra/simplify.cpp` (functor registry, 4-pass cap) | `engine/rules.cpp` `rewrite`, `engine/patterns.cpp` `rewrite_to_stable`, `engine/composition.cpp` `fixed_point` (different contracts) | all public faces | **Four fixed-point loops, one per contract** (SC-20). Unify the *core*, keep the contracts. |
| Pattern matching | `engine/patterns.cpp` (`MatchQ`, `ReplaceAll`) | `internal/pattern_match.cpp` (unification, **disabled by default**) | `composition.cpp` only (for `pattern_match`) | **Split; one half dead-by-default** (SC-22). Owner decision required. |
| Equation-set parsing / normalization | **none** — per-family in `solve.cpp`, `algebraic.cpp`, `trig_solve.cpp`, `recurrence.cpp` | each other | `solve` dispatch | **No owner** (SC-17). |
| ODE classification | `src/solver/ode_classify.cpp` (807 LOC) | family solvers re-extract order/leading coefficient (SC-18) | `ode_families`, `ode_exact` | **Owner exists; under-adopted** (SC-18). |
| ODE family solvers | `src/solver/ode_families.cpp`, `ode_exact.cpp`, `ode_special.cpp` | each other only where they share reduction (Bernoulli/Clairaut/logistic all reduce via substitution — **(unverified)** whether shared) | public `dsolve` faces | **Presumed owners.** `ode_special` (Airy/Hermite) is a justified exception (recognition, not reduction). |
| Trig solving | `src/solver/trig_solve.cpp` (`trig_family_folder` — already unified in Round 2) | angle normalization in `notable_angles`, `trig_identities` | public trig solve | **Mostly owned.** Residual angle extractor (SC-19). |
| Exact Gaussian elimination (Rational) | `src/internal/rat_detail.cpp` (`normalize_pivot_row`, `eliminate_column`, `fill_solution_and_nullspace`) | `linalg/solve.cpp` `mat04_*` family; `eigen.cpp` elimination | `integ_detail::solve_linear_exact`, `linalg` | **Split ownership** (SC-29). `mat04_*` is the competitor. |
| Bareiss determinant (fraction-free) | `src/internal/rat_detail.cpp:183–249` | `rat_determinant` (Gaussian) — different algorithm, justified | `linalg`, `eigen` | **Two owners, justified.** Bareiss ≠ Gauss-Jordan; keep both. |
| Simplex (LP) | `src/linalg/lp_detail.cpp` | none | `linear_programming.cpp` | **Single owner.** No consolidation target. |
| Eigenvalues / characteristic polynomial | `src/linalg/eigen.cpp` | elimination re-derived locally (SC-29) | public `eigen` | **Owner presumed.** Route elimination through `rat_detail`. |
| Numeric integration | `src/numeric/integrate.cpp` (922 LOC) | `calc_detail` symbolic definite path (different domain: exact vs. approximate) | public `nintegrate` | **Single owner per domain.** Justified split. |
| Numeric ODE | `src/numeric/ode.cpp` (RK4 / adaptive RK / Adams PECE) | stage machinery shared; acceptance re-implemented per method (SC-24) | public `ndsolve` faces | **Single owner; partial internal sharing.** |
| Root finding | `src/numeric/roots.cpp` (bisection, Newton) | witness assembly duplicated **(unverified)** (SC-25) | public `find_root`/`nroots` faces | **Single owner.** |
| Transcendentals (numeric) | `src/numeric/transcendent.cpp` (854 LOC) | `num_detail` Taylor helpers (shared kernels?) **(unverified)** | `numv` faces | **Owner presumed.** |
| Inequality solving | `src/inequalities/inequality_solve.cpp` (945 LOC) | `inequalities/analysis.cpp`, `transformations.cpp` (layers, not competitors) | public inequality faces | **Single owner + layers.** Duplicate comparator only (SC-26). |
| Failure reasons / `FailureKind` mapping | `include/symmath/core/failure_matrix.hpp` (416 LOC, `inline constexpr`) + `failure_kind_name` | `inequality_solve.cpp:730` `failure_kind_for_reason` (local switch) | all untyped faces | **Single owner.** Local switch to delegate (SC-26). |
| Typed domain statuses | Per-domain enums (`SolveStatus`, `IntegrationStatus`, `LimitStatus`, `SeriesSumStatus`) + `*_status_name()` | none — explicitly forbidden by `failure_matrix.hpp` rule 4 | typed faces | **Single owner per domain; fragmentation justified** (SC-27). |
| `Trap` / `Result<T>` / `Status` | `core/trap.hpp`, `core/error.hpp`, `engine/status.hpp` | none equivalent | engine, core | **Distinct channels, justified** (SC-27). Do not merge. |
| Assumptions | `src/core/assumptions.cpp` (306 LOC) | sign predicates in `integrate.cpp:760`, `nonzero_canon` | `simplify`, `integrate`, `limit` | **Data owner: `Assumptions`. Decision owner: ambiguous** (SC-03). |
| Nonzero / sign decisions | `src/internal/nonzero_canon.*` | `assumptions` predicates, local checks | `simplify`, `integrate` | **No clear owner** (SC-03). |
| Atom interning | `AtomInterner::global()` (`poly_canon.cpp:1181–1203`) | `polynomial.cpp::atom_of`, `shared_atom_key` | `poly_canon`, `polynomial` | **Presumed single registry** (SC-04). Verify. |
| Complex (value) | `GaussianValue` (`src/core/gaussian_value.*`) | none at value layer | `numeric`, `algebra/complex` | **Single owner.** |
| Complex (expression) | `src/algebra/complex.cpp` + `internal/complex_rules.cpp` | **(unverified)** overlap between the two | `simplify` | **Layer distinction justified; overlap unverified** (SC-31). |
| Formatting | `src/core/format.cpp` (521 LOC) | `ui/` renderers (separate C layer, justified) | public `format` | **Single owner** (library). UI renderers are a different layer. |
| UI shell / REPL | `ui/src/*.c` | `esp32/repl_nolib/src/ui/src/*.c` (vendored copy, drifted) | host REPL, ESP32 stub | **Two owners for one shell** (SC-33). Generate, don't fork. |
| C↔C++ adapter | `ui/adapter/adapter_convert.cpp` | per-command adapters re-checking args **(unverified)** (SC-34) | host REPL | **Owner presumed; verify** (SC-34). |

## 2. Ownership conflicts (ranked by impact)

1. **Polynomial kernels (SC-01, SC-29):** five representations, three GCD/division
   families, two exact-Gauss implementations. Highest ROM + maintenance impact.
2. **Fixed-point loops (SC-20):** four loops, four reason vocabularies. Highest
   correctness risk if unified carelessly; highest payoff if done with characterization.
3. **Integration sub-decisions (SC-11/12):** LIATE, `row_atan`, pole scan split
   between two TUs that already cooperate — consolidation is about *decisions*,
   not file merges.
4. **ODE classify→solve (SC-18):** classifier exists but is under-adopted.
5. **Vendored UI (SC-33):** not mathematical, but the largest LOC reduction.

## 3. Justified exceptions — do not "consolidate" these

- `CanonPoly` (multivariate, budget-carrying) vs `DensePoly` (univariate) — different invariants.
- Bareiss determinant vs Gaussian elimination — different algorithms, both needed.
- Typed domain statuses vs `FailureKind` + reason strings — published honesty contract.
- `GaussianValue` (exact value) vs `algebra/complex.cpp` (expression layer).
- `ode_special` (Airy/Hermite recognition) vs `ode_families` (reduction).
- `linalg` matrix systems vs `linear_form` single-variable affine extraction.
- `pattern_match` (unification) vs `engine/patterns` (rewrite) — *if* `pattern_match`
  is retained; if it is dead, delete instead of unifying (SC-22).
- `numeric` (approximate) vs `calculus` (exact) integration — different domains.

## 4. Migration requirements (per conflict)

Every migration must preserve: (a) public headers additive-only — internal owners
(`src/internal/`) may be reorganized freely; (b) golden/corpus expectations
byte-identical (never regenerated to pass); (c) `FailureKind`/reason strings
unchanged (append-only, `failure_matrix.hpp`); (d) budget semantics (pre-pass +
on-adoption checks) unchanged; (e) absence-over-guess: a consolidated helper must
return `nullopt`/absence on every input a former implementation refused, and the
refusal *kind* must not be weakened.
