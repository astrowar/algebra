# Semantic Consolidation Audit — reconciliação (2026-12-25)

**Status atual (HEAD `32b52bad`):** esta auditoria é o registro da campanha
original (baseline `ea43dac7`). Todos os achados **SC-01…SC-37** foram
resolvidos na campanha `TODO_CONSOLIDATION.md` (T0–T11) como **DONE** ou
**NO-ACTION com evidência** — o status de cada um está no banner inserido
logo abaixo de seu título (e resumido em `CONSOLIDATION_ROADMAP.md`,
"Reconciliação dos lotes 0–11"). Os achados **SC-40…SC-46** nasceram da
re-execução (baseline `d4fb3b4a`) e foram executados nos lotes R1–R6
(2026-12-25), exceto SC-45 (decision-gated).
Não re-despachar SC-01…SC-37 sem re-verificação individual.

# Semantic Consolidation Audit — Repository-Wide

Baseline: HEAD `ea43dac7` (campanha original). **Re-execução 2026-12-25**
(baseline `d4fb3b4a`): a §0 abaixo registra o inventário e os passes
automáticos desta passada; as seções Group 1–7 são o registro da campanha
original, mantidas como histórico — achados re-verificados nesta passada
são marcados em `MATHEMATICAL_OWNERSHIP.md` §2. Production code was **not
modified**. All ROM figures are *expected/unmeasured* unless explicitly
cited from `docs/size_ledger.md`.
Confidence: **High** = code read + call-site grep confirms both implementations and
their contracts; **Medium** = grep/structural evidence, full read of one side pending;
**Low** = hypothesis requiring characterization before any action.


## 0. Re-execução 2026-12-25 — inventário e passes automatizados

Inventário medido (baseline `d4fb3b4a`, 2026-12-25):

| Área | Arquivos | LOC | Cobertura (build-cov, 41/41) |
|---|---|---|---|
| `include/` + `src/` | 252 | 69.678 | **81,2% linhas / 63,0% branches** (gcovr sobre `src/`, método corrigido — o 86,5% original era artefato de soma de `.gcda`; ver `CODE_COVERAGE_BASELINE.md`) |
| `ui/` (C/C++, sem build dirs) | 49 | 20.066 | não medida nesta passada (ver AUDIT_COVERAGE_MATRIX.md) |
| `tests/` | 97 | 25.118 | — |
| Definições de função (heurística col-0) | — | 3.140 | — |
| Declarações `SYMMATH_API` | — | 618 | zero sem uso fora de `include/` |

Piores arquivos de cobertura em `src/` (linhas): `linalg/linear_programming.cpp`
51%, `inequalities/analysis.cpp` 69%, `calculus/differentiate.cpp` 70%,
`linalg/matrix.cpp` 70%, `linalg/solve.cpp` 75%, `linalg/eigen.cpp` 76%,
`calculus/series.cpp` 78%, `solver/solve.cpp` 79%, `solver/ode_special.cpp`
61%. `src/core/trap.cpp` 0% é defensivo por design (só dispara em entrada
inválida); `src/internal/input_guards.cpp` 40% é gate de entrada.

Passes executados nesta passada: **A** (censo de nomes definidos em >1
arquivo + leitura de pares), **B/C** (leitura de pares por responsabilidade:
raízes, `horner`, `collect_*`, `fold_pow`, `provably_positive`, `eval_at`,
`subst_node`, `scale_by`, `exact_power`), **F** (`operation_is_stub`:
5 stubs honestos restantes — `ExpToTrig`, `FunctionExpand`,
`ComplexExpand`, `LimitMultivariate`, `IntegrateOverRegion`), **G**
(`canon_rat_*` dono único confirmado; tiers de prova de resíduo
documentados), **H** (`ui/adapter` dividido; `eval_expression_op` convertida em tabela de handlers — R6 executado), **I** (censo de API pública sem uso: zero; citações a `docs/TODO.md` removidas — R5 executado).

### Achados novos (SC-40…SC-46)

| ID | Pass | Achado | Confiança | Prioridade |
|---|---|---|---|---|
| SC-40 | C | `integer_nth_root` e `rational_nth_root` duplicados (`solve.cpp` vs `vector_geometry.cpp`/`algebraic.cpp`); o dono já tem budget, os competidores não | Alta (corpos lidos) | P1 |
| SC-41 | A | `literal_rational_of` byte-idêntico em `arith_fold.cpp` e `equivalence.cpp` (25 linhas, diff vazio) | Alta (diff) | P0 |
| SC-42 | A | `covered_kind` one-liner idêntico em `simplify_candidate.cpp` e `trig_identities.cpp` | Alta | P0 |
| SC-43 | B | `horner` duplicado sobre containers distintos (`vector<Rational>` vs `densepoly::Dense`) | Alta | P1 |
| SC-44 | B | `collect_symbols` mesma travessia, saídas distintas (`vector<Identifier>` vs `vector<Expression>*`) | Alta | P1 |
| SC-45 | C | `provably_positive` com contratos divergentes (expoente > 0 em `format` vs qualquer expoente em `limit_detail`) | Alta (corpos lidos) | DECISION-GATED |
| SC-46 | H | `collect_denominators` de `trig_solve` é responsabilidade distinta com o mesmo nome | Alta | P2 |

Re-verificações sem achado novo: delegações R2 (`exact_sqrt`) e R7
(`cauchy_bound`) são finas e documentadas; `fold_pow` ×3 e
`subst_node`/`scale_by`/`eval_at`/`exact_power` são exceções justificadas
por contrato. Batch R5 (citações a `docs/TODO.md` removidas) e R6 (`eval_expression_op` em tabela de handlers) executados em 2026-12-25. ROM: nenhum número novo medido nesta passada —
todas as estimativas seguem *expected/unmeasured*.

## 0. Inventory summary

| Area | Files | LOC (approx.) | Role |
|---|---|---|---|
| `src/core` + `include/symmath/core` | ~45 | ~5,900 | `Expression`/`Node`, `Integer`, `Rational`, `GaussianValue`, assumptions, failure/trap channels, format |
| `src/algebra` | ~25 | ~9,500 | expand, factor, simplify, rational reduce, polynomial, Groebner, trigonometric, parity |
| `src/calculus` | ~25 | ~14,500 | differentiate, integrate (4,038 LOC), limits (2,166), series (1,212), sum/product, vector ops |
| `src/solver` | ~20 | ~9,000 | solve (1,772), ODE exact/families/special/classify, Cardano, trig solve, Groebner use |
| `src/linalg` | ~10 | ~3,600 | matrix, Gaussian solve, eigen, LP, vector geometry |
| `src/numeric` | ~10 | ~5,000 | numeric integrate/roots/sum/ode, transcendents, machine precision |
| `src/inequalities` | ~5 | ~2,700 | inequality solve, analysis, transformations |
| `src/engine` + `src/internal` | ~45 | ~9,500 | rules, patterns, composition, traversal; `poly_canon` (1,217), `dense_rat_poly`, `rat_detail`, `linear_form`, `pattern_match` (disabled by default) |
| `ui/` + `esp32/` | — | ~19,300 C/C++ | REPL shell (C) + adapter (C++); `esp32/repl_nolib` is a divergent vendored copy |

Automated Pass A result: 1,804 function definitions parsed; **exactly one** near-verbatim
duplicate body (a 4-line comparator lambda, SC-26). The codebase is already heavily
de-duplicated at textual level (see `docs/size_ledger.md` Round 2, §9.5: "Zero verbatim
duplicated function bodies"). Therefore remaining redundancy is **semantic/structural**,
not textual. Findings below are grouped by consolidation opportunity, not by file.

House rules that constrain every proposal (from `agents.txt`): **additive-only** public
headers, **absence over guess**, golden/corpus data never edited to make a test pass,
pending decisions not taken by executors, measure before claiming. Several findings
below are therefore *internal-only* by construction; any public-API unification is
flagged BLOCKED-on-decision.

---

## Group 1 — Polynomial / rational kernels (the largest single opportunity)

### SC-01 — Five polynomial representations, three GCD/division families

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE (núcleo) — T6.1: `DensePoly` alias de `densepoly::Dense`; `poly_divrem.hpp` único loop Euclidean. GCDs não fundidos por desenho.
- **Pass:** C, D, G, H. **Granularity:** module / algorithm. **Confidence:** High.
- **Locations:** `src/internal/poly_canon.cpp` (`CanonPoly`, `canon_poly_mul`, `division_step`,
  `rational_gcd`, `poly_constant_content`); `src/internal/dense_rat_poly.cpp`
  (`DensePoly`, `poly_div`, `poly_exact_quotient`, `horner`); `src/algebra/polynomial.cpp`
  (`PVoly`, `pv_gcd`, `pv_divrem`, `KFrac`, `kf_add/sub/mul/div`); `src/solver/solve_detail.hpp`
  (`DensePoly` — a *second* definition of the same name); `src/algebra/groebner.cpp`
  (its own `Coeff` with `is_zero`/`is_one` and field/modular arithmetic); `src/algebra/rational.cpp`
  + `rational_reduce.cpp`.
- **Redundancy:** Univariate polynomial division-with-remainder, GCD, content, Horner
  evaluation, and rational-function addition/multiplication are implemented independently
  over at least three coefficient domains (Rational, Integer, modular field) and at
  least four container types. `solve_detail.hpp:25` redefines `DensePoly` instead of
  including `dense_rat_poly.hpp`. `poly_canon::rational_gcd` and `poly_canon::poly_constant_content`
  duplicate the content/GCD logic that `polynomial.cpp::pv_gcd`/`kf_*` also encode.
- **Contract differences:** `CanonPoly` is multivariate with `AtomId` monomial keys and
  `CanonBudget` accounting; `DensePoly` is univariate, budget-free; `PVoly` is univariate
  but built on `CanonPoly` via `pv_split`; Groebner coefficients are field-generic
  (Rational or GF(p)). Unification is therefore **not** a rename — it requires a
  coefficient-trait kernel with budget as a parameter, not a global.
- **Proposed simplification:** Extract a single internal univariate kernel
  (`poly_divrem`, `poly_gcd`, `poly_content`, `horner`) parameterized on coefficient
  type (Rational / Integer / field) and on an optional budget sink; make
  `solve_detail::DensePoly` an alias of the shared `Dense` type; route `pv_*` through
  it. Keep `CanonPoly` (multivariate) as the sole multivariate representation.
- **Eliminable:** duplicate division/GCD bodies in `dense_rat_poly.cpp`,
  `polynomial.cpp` (`pv_divrem`/`pv_gcd`), and the `solve_detail` redefinition.
  Estimated source saving: 300–600 LOC (unmeasured).
- **ROM:** Expected negative-to-neutral in the embed profile (gc-sections already drops
  unused instantiations; risk is template bloat — see §15 caution). **Must be measured**
  via `wsl-embed` map attribution; do not claim a saving from source lines alone.
- **Validation:** differential tests on shared inputs across the three former
  implementations (polynomials with rational, integer, and modular coefficients;
  zero/constant/leading-zero edge cases); full `ctest` in both presets; Groebner
  golden corpus unchanged.
- **Risk:** High (central kernel; `polynomial.cpp` is on the `simplify`/`factor` hot
  path). **Priority:** P1, but only after SC-02 (coefficient helpers) so the kernel
  does not re-encode `rat_*` wrappers.

### SC-02 — `rat_*` arithmetic wrappers re-implemented per TU

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE (parcial) — T1.4: `abs_ratio`/`pv_abs` delegam a `detail::rat_abs`; `canon_rat_*` já era dono único.
- **Pass:** A, C, G. **Granularity:** function. **Confidence:** High.
- **Locations:** `src/internal/poly_canon.cpp:34–68` (`rat_one`, `rat_neg`, `rat_add`,
  `rat_mul`, `rat_div`, `canon_rat_add/sub/neg/mul/div` — the latter six are thin
  aliases of the former); `src/internal/rat_detail.cpp:108–110,273` (`rat_sub` →
  `canon_rat_sub`, `rat_half`, `rat_abs`); `src/calculus/integ_detail.cpp:1324,1391`
  (`abs_ratio` and `pv_abs` — the comment at `pv_abs` admits "mesma convenção de
  `abs_ratio` acima"); `src/numeric/roots.cpp:46` and `src/numeric/ode.cpp:282`
  already delegate to `detail::rat_abs` (the correct pattern).
- **Redundancy:** `Rational` already provides `operator+,-,*,/` and `is_zero/is_one`.
  The wrappers exist to (a) avoid throwing constructors, (b) normalize sign, (c)
  provide `std::optional` failure. Three TUs re-encode (c)/(b) independently.
- **Proposed simplification:** One internal header (`internal/rat_detail.hpp` is the
  natural owner, already imported by `roots.cpp`/`ode.cpp`) owning `rat_add/sub/mul/div`
  returning `std::optional<Rational>` (div by zero → `nullopt`), `rat_abs`, `rat_neg`,
  `rat_half`; delete `canon_rat_*` aliases and `abs_ratio`/`pv_abs`.
- **Eliminable:** ~60–90 LOC of wrappers. **ROM:** small expected saving (aliases
  inline away; main win is `abs_ratio`/`pv_abs` bodies).
- **Validation:** existing suites; add a characterization test pinning div-by-zero →
  `nullopt` and sign normalization before deleting aliases. **Risk:** Low. **Priority:** P0
  (prerequisite for SC-01).

### SC-03 — Nonzero / sign canonicalization split across three owners

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: Parcial — T11.1: `Assumptions::has_negative` adicionado e `assumption_declares_negative` removido; `nonzero_canon` segue dono da prova de não-nulo. Auditoria completa de autoridade de sinal não executada.
- **Pass:** C, G. **Granularity:** function. **Confidence:** Medium.
- **Locations:** `src/internal/nonzero_canon.{cpp,hpp}`; `src/internal/poly_canon.cpp:1135`
  (`is_zero_term`); `src/core/assumptions.cpp` (`has_even`, sign predicates);
  `src/calculus/integrate.cpp:760` (`assumption_declares_negative`).
- **Redundancy:** "Is this expression provably nonzero / positive / negative under the
  current assumptions?" is answered in `nonzero_canon`, in `assumptions`, and locally
  in `integrate.cpp`/`limit_detail.cpp`. Sign decisions drive `sqrt`, `log`, `pow`
  folding in `simplify`, so divergent answers produce divergent results.
- **Proposed simplification:** Audit which predicate is authoritative for *expression*
  sign (as opposed to *assumption* sign); make `integrate.cpp`/`limit_detail.cpp`
  call it; keep `Assumptions` as the data owner, `nonzero_canon` as the decision owner.
  Do not merge `Assumptions` storage into `nonzero_canon`.
- **Validation:** differential sign queries over the assumption test corpus; corpus
  REPL cases 47, 362, 409. **Risk:** Medium. **Priority:** P2. **Confidence note:**
  requires a full read of `nonzero_canon.cpp` (55 LOC) and `assumptions.cpp` (306 LOC)
  before implementation — not completed line-by-line in this audit.

### SC-04 — Atom interning / key construction duplicated in `poly_canon`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `atom_of` já internava via registro global.
- **Pass:** A, C. **Granularity:** function. **Confidence:** Medium.
- **Locations:** `src/internal/poly_canon.cpp:99–217` (`append_numeric_bits`,
  `append_args_key`, `append_leaf_key`, `append_node_key`, `derive_atom_id`);
  `src/internal/atom_intern.hpp` (82 LOC); `src/internal/canon_flat_map.hpp`.
- **Redundancy:** `append_args_key` is defined twice (lines 110 and 173 — overloads
  differing in a `depth`/`budget` parameter, not a duplicate per se, but the second
  re-derives the first's traversal). `atom_id_of`/`atom_key_less`/`atom_key_before`
  wrap a global `AtomInterner` singleton — a hidden global state that other modules
  (`polynomial.cpp::atom_of`, `shared_atom_key`) re-implement locally.
- **Proposed simplification:** Collapse the two `append_args_key` overloads into one
  with the budget/depth threaded; verify whether `AtomInterner::global()` is the sole
  registry (if so, delete `polynomial.cpp::atom_of`'s local path).
- **Validation:** `math_algebra` + `math_calculus` suites; atom-order determinism
  tests. **Risk:** Medium (ordering affects `MonoKey` comparisons everywhere).
  **Priority:** P2.

---

## Group 2 — Numeric conversion & sampling

### SC-05 — Linear-form extraction re-implemented outside `linear_form`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T3.1: `affine_shape` é racional-only por desenho; migração enfraqueceria recusas.
- **Pass:** C, D. **Granularity:** algorithm. **Confidence:** High.
- **Locations:** Owner: `src/internal/linear_form.{cpp,hpp}` (`linear_form`, `decompose`).
  Consumers confirmed: `src/inequalities/transformations.cpp`, `src/solver/solve_detail.cpp`,
  `src/solver/solve.cpp`. Non-consumers with local linear extraction:
  `src/solver/ode_exact.cpp:154` (local `Monomial` struct + degree-1 checks),
  `src/calculus/calc_detail.cpp`, `src/calculus/limit_detail.cpp`, `src/linalg/eigen.cpp`,
  `src/linalg/solve.cpp`.
- **Redundancy:** "Collect coefficients of `expr` as affine in `var`" (constant +
  coefficient, with refusal when degree > 1 or `var` occurs in a denominator/exponent)
  is the same mathematical decision in ≥6 places, with different refusal encodings
  (`std::nullopt`, `LinearForm` with flag, local bool).
- **Proposed simplification:** Route all affine-in-one-variable extraction through
  `linear_form()`; keep `ode_exact`'s local `Monomial` only if it encodes
  *multivariate* monomials (verify — if univariate, delete). Do not force
  `eigen`/`linalg::solve` (matrix linear systems) through it: those are systems,
  not single-variable affine forms — that distinction is justified and must be preserved.
- **Validation:** characterization tests per former local implementation before
  migration; `math_solver`, `math_linalg`, `math_calculus` suites. **Risk:** Medium.
  **Priority:** P1.

### SC-06 — `try_rational` / rational-entry extraction (already partially unified)

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `try_rational()` é a própria API pública.
- **Pass:** C. **Granularity:** function. **Confidence:** High (mostly *good* news).
- **Locations:** `src/internal/rat_detail.cpp:63–107` (`try_rational_entry`,
  `try_rational_vector`, `try_rational_grid`); name census shows `try_rational` ×3.
- **Assessment:** This family is already consolidated around `rat_detail`. The
  remaining finding is that `src/algebra/structural.cpp` and `src/calculus/*` still
  hand-roll `try_rational` checks on `Expression` nodes in a few places (grep-level
  evidence). **Action:** verify by call-site grep; if ≤3 sites, migrate; otherwise
  close as no-action. **Priority:** P3 / close-out check.

### SC-07 — Three `rational_to_double` implementations, one already superseded

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE — T9.1/T9.2: duplicata estática removida; dono único `num_detail::rational_to_double`.
- **Pass:** C, G. **Granularity:** function. **Confidence:** High.
- **Locations:** (1) `src/numeric/num_detail.cpp:389` — delegates to `rational_double`,
  `nullopt` when non-finite (owner, correct); (2) `src/core/numeric_core.cpp:76` —
  **static duplicate** with *weaker* contract: only handles `fits_long_long` on both
  sides, else `to_decimal` + `strtod`; comment in (3) states it "não falha como a
  cópia local anterior" — i.e. the codebase already knows (2) is superseded;
  (3) `src/algebra/structural.cpp:311` — `DoubleView` wrapper delegating to (1).
- **Redundancy:** (2) duplicates (1) with different failure semantics; (3) is a
  legitimate typed wrapper (different return type) and should stay.
- **Proposed simplification:** Delete (2); `NumericValue::to_double()` calls
  `num_detail::rational_to_double` (requires breaking the `core → numeric` include
  direction — check whether `num_detail.hpp` can be promoted to `internal/` or whether
  `rational_double` itself is the shared primitive; do **not** create a circular
  dependency). This is the one finding where the "correct" owner is ambiguous on
  layering grounds — record as a decision, not an executor action.
- **Validation:** differential tests on magnitudes beyond `long long` (the exact
  case (2) mishandles). **Risk:** Medium (layering). **Priority:** P1, decision-gated.

### SC-08 — `same_var` / variable-identity predicate duplicated 4+ times

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE — T1.1: wrappers `same_var` puros removidos (→ `expr_equal`); `num_detail` retido por guardar nulls/simbolo.
- **Pass:** A, C. **Granularity:** function. **Confidence:** High.
- **Locations:** `src/calculus/diff_detail.cpp:20`, `src/calculus/limit_detail.cpp:21`
  (both `return expr_equal(a, b);`), `src/numeric/num_detail.cpp:138`,
  `src/calculus/series_extensions.cpp:142` (inline `expr_equal(arg, index)`).
- **Redundancy:** Trivial one-liner wrappers over `expr_equal`. Harmless in ROM
  (inlined) but they obscure that `expr_equal` is the single authority and invite
  divergent "same variable" definitions (e.g. structural vs. semantic equality).
- **Proposed simplification:** Delete the wrappers; call `expr_equal` directly.
  Confirm no site uses a *semantic* notion (substitution-equivalent) — grep evidence
  says all four are structural. **Risk:** Low. **Priority:** P0 (mechanical, zero-risk).

---

## Group 3 — Integration (largest TU family; do not merge blindly)

### SC-09 — `substitute` is already single-owner (positive finding, verify only)

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `substitute` já é dono único (`structural.cpp`).
- **Pass:** C, H. **Granularity:** module. **Confidence:** High.
- **Assessment:** `src/algebra/structural.cpp:217–272` owns all `substitute`
  overloads (vector, single, `GuardedExpression`); `src/numeric/optimize.cpp:45`
  delegates. No second implementation found. **Action:** none. Recorded so future
  audits do not re-investigate; the `DoubleView`/`as_double` helpers in the same file
  belong to SC-07.

### SC-10 — `degree` / leading-term / content queries split between `polynomial.cpp`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE (núcleo) — T6.1 (divrem compartilhado); queries de grau/conteúdo não fundidas (representações distintas).
### and local readers
- **Pass:** C, G. **Granularity:** function. **Confidence:** Medium.
- **Locations:** Public `degree` only in `src/algebra/polynomial.cpp:543`
  (`DegreeResult`); local degree/leading readers: `src/calculus/integ_detail.cpp`
  (`read_poly`, `dense_coeff_at`, `at_coeff`), `src/calculus/integrate.cpp`
  (`row_power`, `quadratic_term_shape`), `src/solver/cardano_detail.cpp`
  (`depress_quartic`, `quartic_reciprocal_definite`), `src/algebra/groebner.cpp`.
- **Redundancy:** "Degree in `var` and leading coefficient, refusing non-polynomial
  input" is re-derived per caller. Some callers need *dense* coefficients (integ),
  others *canonical* (polynomial). Unifying the *decision* (is it a polynomial in
  `var`?) is safe; unifying the *representation* is SC-01.
- **Proposed simplification:** One internal `poly_degree_in(var)` decision helper
  returning `std::optional<long long>`; callers keep their own coefficient extraction.
  **Risk:** Low. **Priority:** P2. **Confidence:** Medium — requires per-caller read
  to confirm refusal semantics match.

### SC-11 — `integrate.cpp` (4,038 LOC) vs `integ_detail.cpp` (2,150 LOC) vs

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T7.1: `pick_liate` já delega a `liate_rank`; `row_atan*` são leitores distintos.
### `integ_closure` / `integ_radical` / `integ_trigpow` / `calc_detail`
- **Pass:** B, C, D, E, H. **Granularity:** module / pipeline. **Confidence:** High.
- **Locations:** `src/calculus/integrate.cpp` (row dispatch: `row_*` functions,
  `integrate_node`, `pick_liate`, `row_parts`, `row_rational`, `row_composite`);
  `src/calculus/integ_detail.cpp` (`calc_integ` namespace: `ProperPlan`,
  `cover_up`, `quadratic_antiderivative`, pole audit, principal value);
  `src/calculus/integ_closure.{cpp,hpp}`, `integ_radical.*`, `integ_trigpow.*`,
  `src/calculus/calc_detail.*`.
- **Redundancy:** The two TUs already cooperate (`proper_primitive` in
  `integrate.cpp:1232` consumes `calc_integ::ProperPlan`), so this is *layering*,
  not duplication. The genuine redundancy is inside `integrate.cpp`: the `row_*`
  dispatch re-checks shape predicates (is it a sum? a scaled term? a power? a
  rational?) that `calc_detail`/`integ_detail` also test, and `row_atan_*` has four
  near-parallel variants (`row_atan`, `row_atan_symbolic`, `row_atan_radical`,
  `row_atan_declared_square` — lines 640/721/855/876, with `row_atan_declared_square`
  *declared twice*). `pick_liate` (integrate) and `liate_rank` (integ_detail:1113)
  encode the same LIATE ordering decision.
- **Proposed simplification:** (1) Unify the four `row_atan_*` into one function
  parameterized by the denominator shape (`Rational` root / radical / declared
  square); (2) make `pick_liate` call `liate_rank` (single LIATE order table);
  (3) do **not** merge the two TUs — `integ_detail` is the rational/partial-fraction
  kernel, `integrate.cpp` is dispatch + transcendental rows; merging would destroy
  the one clean boundary that exists. Verify the double declaration of
  `row_atan_declared_square` is a forward-declaration artifact, not a duplicate body.
- **Validation:** integration campaign suite (`integration_campaign` ctest),
  REPL corpus cases 64–84, 335–349. **Risk:** Medium. **Priority:** P1.

### SC-12 — Pole / interior-singularity detection in three places

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T7.2: detecção de polos já é dono único (`pole_conditions`/`has_interior_pole`).
- **Pass:** C, F. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/calculus/integ_detail.cpp:775–1289` (`collect_poles`,
  `node_collect_poles`, `node_has_interior_pole`, `has_interior_pole`,
  `pole_conditions`, `residue_is_blown_up`, `pv_audit_eligible`);
  `src/calculus/integrate.cpp:227,235–302` (`pole_collides_with_bound`,
  `carries_div_zero_atom`, `has_zero_value_after_folding`);
  `src/calculus/limit_detail.cpp` (pole handling for limits).
- **Redundancy:** "Does this expression have a pole in the open interval / at the
  bound?" is decided with three different traversals and three different budget
  disciplines. A pole missed by one route and caught by another is exactly the
  class of inconsistency the corpus cases 340–342, 436 pin down.
- **Proposed simplification:** One `pole_scan` traversal returning a structured
  result (pole locations + budget outcome); `integ_detail` and `integrate` become
  consumers. Preserve the `principal_value` audit gate (`pv_audit_eligible`) as a
  separate, stricter decision — it is a safety check, not a duplicate.
- **Validation:** corpus 340–342, 436; `math_calculus`. **Risk:** Medium.
  **Priority:** P2.

### SC-13 — Definite-integral folding re-checks the primitive

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T7.3: verificação definitiva é oráculo único (`verified_primitive`).
- **Pass:** E, F. **Granularity:** pipeline. **Confidence:** Medium.
- **Locations:** `src/calculus/integrate.cpp` definite path (`improper_primitive`,
  `proper_primitive`, `row_rational`) + `src/calculus/calc_detail.cpp`.
- **Redundancy (hypothesis):** The definite path computes an indefinite primitive,
  then re-verifies it by differentiation (`quadratic_derivative` in
  `integ_detail.cpp:1014` exists for this). Verification by differentiation is a
  *safety* property; the question is whether the *same* verification runs twice
  (once in `calc_detail`, once in `integrate.cpp`). Grep evidence suggests both
  call sites exist but their gating differs.
- **Proposed simplification:** Confirm by read; if duplicated, keep exactly one
  verification at the `proper_primitive` boundary and delete the other. Do not
  remove verification entirely. **Priority:** P2 (investigate first).

### SC-14 — `read_poly` / `ExprPoly` vs `DensePoly` vs `CanonPoly` in `integ_detail`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE (núcleo) — T6.1: `DensePoly` alias; `ExprPoly`/`CanonPoly` mantidos (invariantes distintos).
- **Pass:** G, D. **Granularity:** representation. **Confidence:** High.
- **Locations:** `src/calculus/integ_detail.cpp:665–734` (`ExprPoly`, `read_poly`,
  `at_coeff`, `tally_product`); `dense_rat_poly` (`DensePoly`); `poly_canon`
  (`CanonPoly`).
- **Redundancy:** Three polynomial-in-one-variable representations inside the
  calculus layer alone, chosen per sub-algorithm (partial fractions want dense
  rationals; square-root extraction wants expression coefficients; canonical
  equality wants `CanonPoly`).
- **Proposed simplification:** This is a *justified* distinction **only if** each
  representation's invariant is documented and conversion is one-way
  (`Expression → DensePoly` via `read_poly`; never back except through renderers).
  If `ExprPoly` is used only as a transient in `read_poly`, inline it into
  `DensePoly` with expression coefficients. **Risk:** Medium. **Priority:** P2.
  **Confidence:** High that the three exist; Medium that `ExprPoly` is transient.

---

## Group 4 — Solver / ODE

### SC-15 — `limit_detail.cpp` (2,166 LOC) re-implements polynomial/root machinery

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T7.3: `limit_detail` já usa `cancel()` + `canon_poly_div`.
- **Pass:** C, D. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/calculus/limit_detail.cpp` (uses `gcd` — grep hit at file
  level); `src/calculus/limit.cpp` (52 LOC public shell).
- **Redundancy (hypothesis):** Limit computation for rational functions re-derives
  numerator/denominator GCD cancellation and root isolation that
  `dense_rat_poly`/`poly_canon` already own. The file is the second-largest calculus
  TU and the dated coverage table puts `limit.cpp` at 61.7% (the detail TU was not
  separately itemized there).
- **Proposed simplification:** Investigate; route GCD cancellation through the
  SC-01 kernel. **Priority:** P2, investigate-first.

### SC-16 — `solve.cpp` (1,772 LOC) vs `solve_detail.cpp` (878 LOC): one kernel,

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: layering `solve`/`solve_detail` verificado bom.
### two layers (verify, mostly good)
- **Pass:** B, C, D. **Granularity:** module. **Confidence:** High.
- **Assessment:** `solve.cpp` header comment states the design: ready-made
  `substitute()` bindings, other header faces are thin projections of one nucleus.
  `solve_detail` owns `DensePoly` machinery (`divisor_candidates`, `poly_value`,
  `deflate_by_root` — already shared with `integ_detail` per `size_ledger.md` §9.5).
  **Action:** none structural. The remaining risk is *local* rational-root
  re-implementation in `solve.cpp` (grep: `gcd` hit). Verify no second rational-root
  enumerator exists; if found, migrate to `solve_detail`. **Priority:** P3 close-out.

### SC-17 — `solve` dispatch: equation-set extraction repeated per family

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.2: `normalize_equation` já é a única entrada de normalização.
- **Pass:** F, C. **Granularity:** control flow. **Confidence:** Medium.
- **Locations:** `src/solver/solve.cpp` (`normalize_equation`, `collect_equality_system`,
  `extract_one_equation`, `solve_without_rows`, `sld05_*` helpers),
  `src/solver/algebraic.cpp`, `src/solver/trig_solve.cpp`, `src/solver/recurrence.cpp`.
- **Redundancy:** Each family re-validates "is this an equation set / single
  equation / inequality?" and re-normalizes sides before dispatch. The `sld05_*`
  prefix suggests a historical family that was never renamed after consolidation.
- **Proposed simplification:** Single `parse_equation_set` at the `solve` entry
  point returning a normalized structure; families consume it. Rename `sld05_*`
  only if the rename is internal (public headers are additive-only; internal
  renames are free). **Risk:** Medium. **Priority:** P2.

### SC-18 — ODE families: classification → solver dispatch with per-family

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T8.1: classificadores já consomem `spec.coeffs` pré-extraídos.
### re-derivation of order/leading-coefficient
- **Pass:** C, D, F. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/solver/ode_classify.cpp` (807 LOC), `ode_families.cpp` (772),
  `ode_exact.cpp` (2,306), `ode_special.cpp` (1,265), `src/internal/linear_form.cpp`
  (consumed by some, not all).
- **Redundancy:** Each family solver (`solve_bernoulli`, `solve_clairaut`,
  `solve_logistic`, `solve_riccati`, `solve_homogeneous`, `solve_constant_coefficients`,
  `solve_nonhomogeneous`, `solve_exact_differential`, `solve_power_series`,
  `solve_initial_value_problem`…) re-derives order, leading coefficient, and
  separability. `ode_classify` exists precisely to make this decision once, but
  grep shows family solvers still call `linear_form`-style extraction locally.
- **Proposed simplification:** Make `ode_classify` return a structured `OdeClass`
  carrying order, leading coefficient, separability flag, and the already-extracted
  linear forms; family solvers consume the structure instead of re-extracting.
  Preserve `ode_special` (Airy/Hermite) as a separate registry — special-function
  ODEs are a genuinely different decision (recognition, not reduction).
- **Validation:** `math_ode_*` suites (5 executables), REPL corpus 34–47, 62, 91–99.
  **Risk:** Medium. **Priority:** P1 (after SC-05).

### SC-19 — Trig solve: mono-folder vs affine-folder twin (already partly fixed)

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T8.2: `read_affine` (simbólico) ≠ `affine_shape` (racional).
- **Pass:** B, D. **Granularity:** algorithm. **Confidence:** High.
- **Evidence:** `docs/size_ledger.md` §9 (Round 2, R2-TRG-4) already merged the
  mono/affine twin skeletons into `trig_family_folder(..., bool affine_argument, ...)`.
  **Residual finding:** `src/solver/trig_solve.cpp` (737 LOC) still carries
  `trig_harmonic_zeros_folder`, `angle_coefficient`, `angle_residue`,
  `scaled_circular_angle` — angle normalization (`a·x + b`) re-derived in
  `src/internal/notable_angles.cpp` and `src/internal/trig_identities.cpp`.
- **Proposed simplification:** Single `affine_angle` extractor (coefficient + phase)
  in `internal/`; `trig_solve` and `notable_angles` consume it. **Risk:** Low.
  **Priority:** P2.

### SC-20 — Four independent fixed-point / rewrite loops

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE (parcial por desenho) — T5.1: `src/internal/iterate.hpp` (`iterate_until_stable`) usado por `patterns`/`composition`; `rules`/`simplify` fora (orçamentos distintos).
- **Pass:** B, F. **Granularity:** control flow. **Confidence:** High.
- **Locations:** `src/algebra/simplify.cpp:601` (hardcoded `for (int pass = 0; pass < 4; ++pass)`,
  termination by "cost non-negative + pass ceiling"); `src/engine/rules.cpp:341–472`
  (`run_pass` + `rewrite` loop, `StopReason::FixedPoint`); `src/engine/patterns.cpp:493–545`
  (`rewrite_to_stable`, `rewrite_pass`); `src/engine/composition.cpp:91–129`
  (`fixed_point_core`, `nest_while` core).
- **Redundancy:** Four loops implement the same contract — iterate a rewrite until
  a pass produces no change (structural equality), subject to iteration + memory
  budgets, with pre-pass and on-adoption budget checks — with four different
  stopping-reason vocabularies (`StopReason`, `CompositionOutcome.reason` strings,
  `rewrite_to_stable`'s ad-hoc message, simplify's silent 4-pass cap).
- **Contract differences (must be preserved):** `simplify`'s 4-pass cap is a
  *measured* termination device (comment: 2 passes do not fuse
  `pow(pow(k,1/3),2)`); `rules::rewrite` reports `FailureKind::ResourceLimit`
  through the `*_report` channel while `patterns::rewrite_to_stable` reports the
  same limit as a plain `Expression` with an embedded message (grep at
  `patterns.cpp:523`); `composition::fixed_point` is a generic `ExprFunction`
  iteration, not a rule rewrite.
- **Proposed simplification:** One internal `iterate_until_stable` core parameterized
  on (step function, equality test, budget check, max passes, stop-reason sink);
  each public face keeps its own reason encoding and budget semantics. Do **not**
  unify the reason vocabularies — they are published contracts (`failure_matrix`).
  The simplify 4-pass cap becomes an explicit parameter, not a magic number.
- **Validation:** `math_algebra` (simplify), `math_algebra_engine_patterns`,
  `math_algebra_rational_reduce`, alloc_stress. **Risk:** High (hot path, subtle
  termination). **Priority:** P1, with characterization tests *before* touching
  `simplify.cpp`.

### SC-21 — `rules.cpp::is_zero` and the `integer_literal` predicate family

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T1.2: `integer_literal` já é dono único em `rules.cpp`.
- **Pass:** C. **Granularity:** function. **Confidence:** High.
- **Locations:** `src/engine/rules.cpp:112` (`is_zero` → `integer_literal(e, 0)`);
  `src/internal/ast_args.cpp:22` (`expr_equal(expr, number(value))`); `src/core/*`.
- **Redundancy:** "Is this expression the integer literal `n`?" is re-implemented
  as `integer_literal`, `expr_equal(e, number(n))`, and direct `try_integer`
  comparisons in several TUs.
- **Proposed simplification:** One internal `is_integer_literal(e, value)` helper
  (owner: `internal/ast_args.hpp`); `is_zero`/`is_one` in `rules.cpp` become
  one-line calls. **Risk:** Low. **Priority:** P0 (fold into SC-08 batch).

---

## Group 5 — Failure / status channels

### SC-22 — `pattern_match` is disabled by default and partially duplicated by `engine/patterns`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE — T2.1: `pattern_match` removido (módulo, teste e `add_test`); opção mantida inerte.
- **Pass:** H, I. **Granularity:** module. **Confidence:** High.
- **Locations:** `CMakeLists.txt:25` (`SYMMATH_PATTERN_MATCH_ENABLED` default
  **OFF**); `src/internal/pattern_match.{cpp,hpp}` (624 + 151 LOC);
  `src/engine/patterns.cpp` (631 LOC, `MatchQ`/`ReplaceAll`/`Cases`).
- **Redundancy:** Two pattern-matching implementations: a unification matcher
  (`pattern_match`, gated off, only `composition.cpp` references it) and the
  engine's rewrite-based matcher. No CI preset enables the flag (verified:
  `CMakePresets.json` has three presets, none sets it).
- **Proposed simplification:** Either (a) delete `pattern_match` if no preset/test
  exercises it (check `tests/` for `pattern_match` — one `add_test` exists,
  `math_algebra_pattern_match`, gated behind the flag), or (b) decide its fate
  explicitly. Deleting 775 LOC of dead-by-default code is the highest-confidence
  ROM win in this audit *if* the gate confirms zero consumers in all presets.
  **This requires an owner decision** (it may be reserved for a planned feature).
  **Priority:** P0 decision, then P1 deletion. **Confidence:** High on the facts,
  Low on intent.

### SC-23 — `trace` subsystem: compiled out by default, string-heavy when on

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `trace` medido e recusado (`docs/size_ledger.md` §8.4).
- **Pass:** F, H. **Granularity:** module. **Confidence:** Medium.
- **Locations:** `src/internal/trace.{cpp,hpp}` (52 + 68 LOC) + `TRACE_STEP` /
  `TRACE_*` macros scattered through `roots.cpp`, `ode.cpp`, `limit_detail.cpp`.
- **Assessment:** `docs/size_ledger.md` §8.4 item 1 already measured this lever as
  < 5 KiB ceiling, ~1 KiB realistic, and REFUSED it. **Action:** none. Recorded to
  prevent re-investigation. **Priority:** none.

### SC-24 — Numeric ODE: RK4 / adaptive RK / Adams share stage machinery but

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.4: `advance_stepper` já é o helper compartilhado de aceitação RK.
### not step acceptance
- **Pass:** D, E. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/numeric/ode.cpp` (1,049 LOC): `rk4_stages` (235),
  `advance_stepper` (312), `run_rk4` (409), `dp_effective_step` (526), Adams PECE
  (776+), `abam_predict`/`abam_correct` (grep hits).
- **Redundancy:** Stage evaluation (`rk4_stages`) and state combination are shared
  (good). Step acceptance, error estimation, and non-finite-sample handling are
  re-implemented per method; the comment at line 312 notes the legacy RK4 path was
  made to *reuse* `dp_effective_step` — evidence this consolidation was done
  piecemeal and may be incomplete for Adams (which has no local error estimate by
  design — that distinction is justified).
- **Proposed simplification:** Audit Adams/RK acceptance paths for a shared
  "sample or shrink" helper; do not unify error estimation (Adams has none).
  **Priority:** P2, investigate-first.

### SC-25 — `roots.cpp`: bisection and Newton share sampling but not bracket/witness logic

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.4: uma família `witness_result`/`BracketWitness` cobre bisseção e Newton.
- **Pass:** D, E. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/numeric/roots.cpp` (760 LOC): bisection (86–140),
  `newton_once` (470), `newton_component` (619), `witness_result`.
- **Redundancy (hypothesis):** Both methods produce a `witness` with bounds and a
  budget-hit flag; the witness assembly is duplicated. **Priority:** P3.
  Investigate only if SC-24's acceptance helper is extracted first (shared
  sampling helper is the prerequisite).

### SC-26 — `inequality_solve.cpp`: verbatim duplicate comparator + local failure mapping

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE — T1.3: comparadores `CriticalBoundary` unificados em `boundary_less()` file-static.
- **Pass:** A, F. **Granularity:** function. **Confidence:** High.
- **Locations:** `src/inequalities/inequality_solve.cpp:311` and `:598` — the
  *only* near-verbatim duplicate body in the whole codebase (normalized-hash
  collision, 161 chars): the `CriticalBoundary` comparator lambda.
  Also `inequality_solve.cpp:730` (`failure_kind_for_reason`) maps reason strings
  back to `FailureKind` locally.
- **Proposed simplification:** (1) Hoist the comparator to a file-static function.
  (2) `failure_kind_for_reason` should delegate to the `failure_matrix` lookup
  (`failure_matrix_lookup`) instead of a local switch — the matrix exists precisely
  to be the single authority on reason→kind mapping (`failure_matrix.hpp` rule 5
  says the matrix is a mirror, not a gate; verify whether lookup-by-reason is an
  intended use before relying on it).
- **Validation:** `math_algebra_inequalities_reduce`, inequalities suite.
  **Risk:** Low. **Priority:** P0 (item 1), P2 (item 2, decision-gated).

### SC-27 — Four failure vocabularies: `FailureKind` / `Status` / `Trap` / `Result` / domain statuses

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: unificar vocabulários de falha violaria o contrato de honestidade publicado.
- **Pass:** F, H. **Granularity:** architecture. **Confidence:** High (facts),
  Medium (remedy).
- **Locations:** `include/symmath/core/failure.hpp` (`FailureKind`, `FrontierReport`);
  `include/symmath/engine/status.hpp` (`Operation`, `StopReason`); `include/symmath/core/trap.hpp`
  (`Trap`); `include/symmath/core/error.hpp` (`Error`, `Result<T> = variant<T, Error>`);
  `include/symmath/numeric/result.hpp` (`NumericalResult`); domain enums
  (`SolveStatus`, `IntegrationStatus`, `LimitStatus`, `SeriesSumStatus`).
- **Assessment:** This is **largely justified fragmentation**: `failure_matrix.hpp`
  rule 4 explicitly documents that typed families (solver/calculus) use enums +
  `*_status_name()` and must *not* invent literals, while untyped faces use
  `FailureKind` + canonical reason strings. The matrix (416 LOC header, 65 LOC
  `.cpp`) is the single authority and is already in place. The residual finding is
  narrow: `src/core/failure_matrix.cpp` has **zero** `FailureKind::` references
  (grep count 0) — the `.cpp` only renders text; the mapping knowledge lives in the
  header table alone. That is fine. **Action:** no unification. Recorded to close
  this pass explicitly: merging these channels would violate the published
  honesty contract (absence over guess) and the additive-only rule.
- **Priority:** none. **Confidence:** High that unification here is harmful.

---

## Group 6 — Representation / canonicalization

### SC-28 — `expand` / `arith_fold` / `simplify_detail`: three fold/expand engines

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.3: `arith_fold` é o motor de folds; `simplify_detail` é a camada CanonPoly — não são duplicatas.
- **Pass:** B, C, D. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/algebra/expand.cpp` (481), `src/algebra/arith_fold.cpp` (588),
  `src/algebra/simplify_detail.cpp` (353), `src/algebra/expand_factor_detail.cpp` (585),
  `src/algebra/simplify.cpp` (733, rewrite-functor registry).
- **Redundancy:** Arithmetic folding (constant `+ - * / ^` evaluation), expansion,
  and simplification each traverse the tree and each re-implements "flatten
  associative head, fold numeric leaves, re-assemble sorted". `arith_fold` and
  `simplify_detail` in particular both own `fold_*` helpers (name census: `fold_*`
  ×10 across the tree).
- **Proposed simplification:** Investigate whether `arith_fold` is the arithmetic
  kernel and `simplify_detail`/`expand` are consumers; if `simplify_detail` still
  folds arithmetic itself, route it through `arith_fold`. Do not merge `expand`
  (distribution) with `simplify` (rewrite) — different mathematical operations.
- **Validation:** `math_algebra`, `expand_simplify_family` corpus (421), alloc_stress.
  **Risk:** Medium. **Priority:** P2, investigate-first.

### SC-29 — Linear algebra: `rat_detail` (exact Gauss) vs `linalg/solve.cpp` vs

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T4.2/T4.3: `mat04_*` é eliminação paramétrica; `eigen` já reusa `rat_detail`.
### `eigen.cpp` vs `lp_detail` (simplex)
- **Pass:** C, D, H. **Granularity:** algorithm. **Confidence:** High.
- **Locations:** `src/internal/rat_detail.cpp:16–249` (`normalize_pivot_row`,
  `eliminate_column`, `fill_solution_and_nullspace`, `bareiss_step`,
  `bareiss_determinant`, `rat_determinant`, `lagrange_coefficients`);
  `src/linalg/solve.cpp` (1,077 LOC, `mat04_*` family — `mat04_augmented_rref`,
  `mat04_doolittle_sweep`, `mat04_lu_proven`, `mat04_publish_lu`, `mat04_render_lu`);
  `src/linalg/eigen.cpp` (921, `symbolic_charpoly`, `parametric_*`);
  `src/linalg/lp_detail.cpp` (198, simplex `choose_entering`/`choose_leaving`).
- **Redundancy:** Exact Gaussian elimination over `Rational` exists twice:
  `rat_detail` (used by `integ_detail::solve_linear_exact` and `linalg`) and the
  `mat04_*` family in `linalg/solve.cpp`, which re-implements RREF, LU, nullspace,
  and particular solution with its own naming (`mat04_*` — a historical prefix,
  never consolidated). `eigen.cpp` additionally re-derives charpoly via its own
  elimination. `lp_detail` simplex is a genuinely different algorithm (no
  consolidation target) but reuses `RatGrid` pivoting decisions.
- **Proposed simplification:** Make `rat_detail` the sole exact-Gauss owner;
  `mat04_*` becomes a thin rendering/publication layer over `rat_detail` results
  (the `mat04_render_lu`/`mat04_publish_lu` split suggests this was half-done).
  Route `eigen` charpoly through the same elimination. Preserve `bareiss_determinant`
  (integer, fraction-free) as a separate primitive — it is not Gauss-Jordan.
- **Validation:** `math_linalg` (dated coverage doc *excluded* linalg — this batch
  must add coverage evidence first). **Risk:** Medium. **Priority:** P1.

### SC-30 — Series: `series.cpp` (1,212) vs `series_extensions.cpp` (248) vs

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `series.cpp` dona das tabelas; `series_extensions` é extensão aditiva.
### Taylor rows inside `integrate.cpp`/`limit_detail.cpp`
- **Pass:** D, E. **Granularity:** algorithm. **Confidence:** Medium.
- **Locations:** `src/calculus/series.cpp`, `src/calculus/series_extensions.cpp`
  (`series_e`?), `src/calculus/integrate.cpp` (`row_expand_fallback` uses series?).
- **Redundancy (hypothesis):** Taylor coefficients for elementary functions
  (exp, sin, cos, log) are likely table-driven in `series.cpp` and re-derived
  ad hoc in `limit_detail`/`integrate` fallbacks. **Priority:** P3,
  investigate-first. Do not touch until SC-11 lands.

### SC-31 — Complex numbers: `GaussianValue` vs `algebra/complex.cpp` vs

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `GaussianValue` (valor) vs `algebra/complex.cpp` (expressão) — divisão justificada.
### `internal/complex_rules.cpp`
- **Pass:** C, G. **Granularity:** representation. **Confidence:** Medium.
- **Locations:** `include/symmath/core/gaussian_value.hpp` + `src/core/gaussian_value.cpp`
  (78 LOC); `src/algebra/complex.cpp` (329); `src/internal/complex_rules.{cpp,hpp}`;
  `src/core/numeric_value.cpp` (17 LOC, `NumericValue` variant).
- **Redundancy:** `GaussianValue` (exact `a+bi`, `Rational` components) vs
  `algebra/complex.cpp` (expression-level complex arithmetic on `Expression`).
  These operate on different layers (value vs. expression), which is a justified
  distinction — but `complex_rules` may re-implement value-level arithmetic at
  expression level. **Priority:** P3, investigate-first. Recorded so the
  distinction is explicit rather than assumed.

### SC-32 — Small utilities: `small_sort`, `flat_hash_map`, `canon_flat_map`,

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `canon_flat_map` (ordenado) vs `flat_hash_map` (não ordenado) — contratos distintos.
### `text`, `walk`, `ast_args`
- **Pass:** A, B. **Granularity:** function. **Confidence:** Medium.
- **Assessment:** `src/internal/small_sort.hpp` (25 LOC) and the two map types
  (`flat_hash_map` 71 LOC, `canon_flat_map` 232 LOC) are small and specialized;
  `ast_args.{cpp,hpp}` (155+88 LOC) is the shared arg-accessor layer and is
  healthy (99 include hits). No duplicate found by hash pass. **Action:** verify
  `canon_flat_map` is not a second `flat_hash_map` with ordering added (if it is,
  derive it from the first). **Priority:** P3 close-out check.

---

## Group 7 — UI / adapter / esp32

### SC-33 — `esp32/repl_nolib` is a divergent vendored copy of `ui/`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: DONE — T10.1/T10.2: `esp32/sync_nolib_ui.sh` regenera a UI de `ui/` (byte-idêntico); divergências eram drift.
- **Pass:** A, H, I. **Granularity:** module. **Confidence:** High.
- **Locations:** `ui/src/*.c` (6,264 LOC C) vs `esp32/repl_nolib/src/ui/src/*.c`
  (12,689 LOC incl. copies); `ui/include/sym/*` vs `esp32/repl_nolib/src/ui/inc/sym/*`.
- **Evidence:** `diff -qr` shows **all 5 shared C files differ** (`parser.c` 55 diff
  lines, `render_pretty.c` 486, `session.c` 1,275, `render_linear.c` 5,
  `render_result.c` 1) and all 4 shared headers differ. `ui/src` has three files
  the copy lacks (`session_cmds.c`, `session_expand.c`, `session_internal.h`).
  `esp32/README.md` states the copy is intentional ("Mesma casca UI mas engine
  stub"), but nothing in the tree enforces sync — every `ui/` fix must be manually
  re-applied, and the 1,275-line `session.c` divergence proves it already has drifted.
- **Proposed simplification:** Generate the ESP32 UI from `ui/` at build time
  (copy + `-DSYMMATH_ESP32_STUB` compile definition selecting `engine_stub.cpp`
  instead of the adapter), deleting the vendored copy. If the ESP32 target needs
  real source changes (not just stubbing), express them as preprocessor branches
  in `ui/`, not as a fork. This is the **largest single LOC reduction available**
  (~12,689 LOC of duplicated C, minus the stub itself).
- **Validation:** `ui/tests` suite (390/390 in the dated doc) + ESP32 stub build
  via `esp32/repl_nolib` build script; byte-compare REPL corpus expectations
  (goldens must not be edited). **Risk:** Medium (build-system change).
  **Priority:** P1. **Owner decision required** if any divergence in `session.c`
  is intentional ESP32-specific behavior rather than drift — diff review first.

### SC-34 — Adapter layer: `adapter_ops.cpp` (2,433 LOC) vs `adapter_expr_ops.cpp`

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T10.3: checks de aridade por-op sem ganho em helper.
### (1,424) vs `adapter_dsolve.cpp` (877) — conversion duplication
- **Pass:** C, H. **Granularity:** module. **Confidence:** Medium.
- **Locations:** `ui/adapter/*.cpp` (5,500+ LOC total); `adapter_common.h` (217).
- **Redundancy (hypothesis):** C-string ↔ `Expression` conversion (`adapter_convert.cpp`,
  806 LOC) is shared, but per-command adapters re-implement argument-count checks,
  head-name dispatch, and result formatting. `adapter_groebner.cpp` (29 LOC) and
  `adapter_ineq.cpp` (32 LOC) are near-stubs — evidence the pattern is "one thin
  file per command" for new commands but monolithic for old ones.
- **Proposed simplification:** Audit; if arg-count/head dispatch is duplicated,
  route through `adapter_common.h` helpers. **Priority:** P2, investigate-first.
  **ROM note:** the adapter is host-only (not in the embed profile); ROM impact is
  nil — this is a maintainability finding only. Do not prioritize it over library
  findings on ROM grounds.

---

## Cross-cutting findings

### SC-35 — Budget / resource accounting re-implemented per engine

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `over_memory_estimate` é o único helper de budget (14 call sites).
- **Pass:** E, F. **Granularity:** control flow. **Confidence:** Medium.
- **Locations:** `CanonBudget` (poly_canon), `ResourceLimits` (engine), `stack_budget`
  (44 LOC), `over_memory_estimate` (rules/composition/patterns), per-TU
  `budget_remaining` parameters (`integrate.cpp:278`, `integ_detail`).
- **Redundancy:** Every engine implements "check budget before pass, check again on
  adoption" (the same comment appears in `rules.cpp:462,472` and
  `composition.cpp:151`). The *policy* (pre-pass + on-adoption) is duplicated as
  text even where the budget type differs.
- **Proposed simplification:** Document the two-check discipline once (already
  partially done in comments); extract a shared `check_budget` helper only where
  the budget type is identical (`ResourceLimits`). Do not unify `CanonBudget`
  (node/atom accounting) with `ResourceLimits` (time/memory) — different resources.
  **Priority:** P3.

### SC-36 — `expr_equal` vs structural equality vs `simplify`-then-compare

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: `canon_rat_functions_equal` é o dono da igualdade racional (17 call sites).
- **Pass:** C, F. **Granularity:** decision. **Confidence:** Medium.
- **Locations:** `src/core/expression.cpp:294` (`operator==` → `expr_equal`),
  `src/internal/poly_canon.cpp:1099` (`canon_rat_functions_equal`),
  `src/calculus/integ_detail.cpp:1733` (`expr_equal(squared, norm)` as a proof),
  `src/algebra/equivalence.cpp` (201 LOC).
- **Redundancy (hypothesis):** Callers sometimes `simplify` both sides before
  comparing where `canon_rat_functions_equal` already decides rational-function
  equality. **Priority:** P3, investigate-first. Do not replace `expr_equal` —
  it is the single structural-equality authority (good).

### SC-37 — Dead / unreachable code: none confirmed

> **Status (reconciliação 2026-12-25, HEAD `32b52bad`)**: NO-ACTION — T11.5: nenhum código morto confirmado (só helpers file-static de uso único).
- **Pass:** I. **Granularity:** function. **Confidence:** Medium.
- **Evidence:** The unused-definition census (grep-count ≤ 2 across all source
  trees) returned ~450 names, but nearly all are file-static helpers called once
  in their own TU (grep-count 2 = definition + call). Only a handful had count 1
  (`cbegin`, `cend`, `size_is_zero`) — these are likely template/macro artifacts,
  not dead code. No `#if 0` blocks exist. No `TODO`/`FIXME`/`XXX` in `src/`/`include/`
  (the grep hits were Portuguese prose containing "método"/"defecto", not markers).
- **Assessment:** The codebase has **no confirmed dead code**. This is a genuine
  positive result, not an omission: Pass I was run and the raw output inspected.
  Any future claim of dead code must show a count-1 definition *and* a
  template-instantiation check.

---

## Summary table

| ID | Group | Priority | Confidence | ROM expectation |
|---|---|---|---|---|
| SC-01 | poly kernels | P1 | High | unmeasured; template-bloat risk |
| SC-02 | `rat_*` wrappers | P0 | High | small saving |
| SC-03 | nonzero/sign | P2 | Medium | neutral |
| SC-04 | atom interning | P2 | Medium | neutral |
| SC-05 | linear form | P1 | High | small saving |
| SC-06 | `try_rational` | P3 | High | none (close-out) |
| SC-07 | `rational_to_double` | P1 (decision-gated) | High | small saving |
| SC-08 | `same_var` | P0 | High | none (inlined) |
| SC-09 | `substitute` | — | High | none (positive) |
| SC-10 | degree/leading | P2 | Medium | small saving |
| SC-11 | integrate/integ_detail | P1 | High | moderate, unmeasured |
| SC-12 | pole detection | P2 | Medium | small saving |
| SC-13 | definite verification | P2 | Medium | none (safety) |
| SC-14 | `ExprPoly`/`DensePoly` | P2 | High/Med | small saving |
| SC-15 | limit polynomial | P2 | Medium | small saving |
| SC-16 | solve/solve_detail | — | High | none (positive, verify) |
| SC-17 | equation-set parse | P2 | Medium | small saving |
| SC-18 | ODE classify→solve | P1 | Medium | moderate, unmeasured |
| SC-19 | trig angle | P2 | High | small saving |
| SC-20 | fixed-point loops | P1 | High | moderate, unmeasured |
| SC-21 | integer-literal predicates | P0 | High | none (inlined) |
| SC-22 | `pattern_match` OFF | P0 decision | High (facts) | up to 775 LOC if deleted |
| SC-23 | trace | — | Medium | none (measured, refused) |
| SC-24 | numeric ODE acceptance | P2 | Medium | small saving |
| SC-25 | roots witness | P3 | Medium | small saving |
| SC-26 | inequality duplicate | P0/P2 | High | negligible |
| SC-27 | failure vocabularies | — | High | none (unification harmful) |
| SC-28 | expand/arith_fold/simplify | P2 | Medium | moderate, unmeasured |
| SC-29 | exact Gauss | P1 | High | moderate, unmeasured |
| SC-30 | series/Taylor | P3 | Medium | small saving |
| SC-31 | complex layers | P3 | Medium | none |
| SC-32 | small utilities | P3 | Medium | negligible |
| SC-33 | esp32 vendored copy | P1 | High | N/A (host/ESP32 C) |
| SC-34 | adapter dispatch | P2 | Medium | nil (host-only) |
| SC-35 | budget discipline | P3 | Medium | negligible |
| SC-36 | equality decisions | P3 | Medium | small saving |
| SC-37 | dead code | — | Medium | none (none confirmed) |

**Honest bottom line:** this codebase is already unusually consolidated at the
textual and single-owner level (`substitute`, `try_rational`, `rat_abs`,
`cover_up`/`LIATE` in one place each — confirmed by `size_ledger.md` §9.5 and
re-confirmed here). The remaining wins are concentrated in: (1) the polynomial/
rational kernel family (SC-01/02/05/29), (2) the four fixed-point loops (SC-20),
(3) the `esp32` vendored copy (SC-33), and (4) the disabled `pattern_match`
module (SC-22, decision-gated). Everything else is small or investigate-first.
No finding in this audit was validated by differential testing, because no
production code was changed — that validation is the job of the roadmap batches.
