# Mathematical Ownership — Evidence-Based Inventory

Baseline: HEAD `32b52bad` (2026-12-25). **Reconciliação 2026-12-25:** a tabela §1 reflete o estado pós-campanha `TODO_CONSOLIDATION.md` (T0–T11, SC-01…SC-37 resolvidos como DONE/NO-ACTION — ver banners no `SEMANTIC_CONSOLIDATION_AUDIT.md`); as linhas marcadas "re-verificado" foram reconfirmadas por leitura + grep na re-execução (baseline `d4fb3b4a`). Os achados SC-40…SC-46 (§2) foram executados nos lotes R1–R6 (2026-12-25), exceto SC-45 (decision-gated).
"Owner" = the single implementation other code should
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
| `Rational` → `double` (sampling) | `num_detail::rational_to_double` (`src/numeric/num_detail.cpp:885`) | `structural.cpp` `DoubleView` wrapper (delega ao dono); `numeric_core.cpp:74` delega a `num_detail` | `NumericValue::to_double`, `optimize`, `ode` | **Single owner + wrappers.** SC-07 resolvido (T9.1/T9.2). |
| Structural equality | `expr_equal` (`src/core/expression.cpp:294`, `operator==`) | `same_var` ×4 (SC-08); `canon_rat_functions_equal` (rational-function equality — different decision) | all engines | **Single owner.** Wrappers only. |
| Substitution | `substitute` overloads (`src/algebra/structural.cpp:217–272`) | none found | `solve`, `optimize`, `ui/adapter` | **Single owner.** Positive finding (SC-09). |
| Polynomial in one variable (dense rational) | `DensePoly` (`src/internal/dense_rat_poly.*`) | `solve_detail.hpp` — **é apenas `using DensePoly = densepoly::Dense;`** (alias, não redefinição); `integ_detail::ExprPoly`/`read_poly` | `integ_detail`, `solve_detail`, `solve` | **Single owner + alias (T6.1).** `ExprPoly` mantido (invariantes distintos). |
| Multivariate polynomial (canonical) | `CanonPoly` (`src/internal/poly_canon.*`) | none for multivariate | `polynomial.cpp`, `groebner` (via `pv_*`) | **Single owner.** Do not merge with dense (different invariant). |
| Univariate divrem / GCD / content | `src/internal/poly_divrem.hpp` (único loop Euclidean, T6.1) usado por `dense_rat_poly::poly_div` e `polynomial.cpp::pv_divrem` | GCDs: `dense_rat_poly` (redução por resto) vs `pv_gcd` (via divrem) — estruturas distintas, não fundidos por desenho | `integ_detail`, `polynomial`, `groebner`, `limit_detail` | **Dono único para divrem (SC-01 núcleo); GCDs mantidos separados.** |
| Polynomial degree / leading coefficient | Public `degree` (`src/algebra/polynomial.cpp:543`) | local readers in `integ_detail`, `integrate`, `cardano_detail`, `limit_detail` | all solvers | **Partial owner.** Decision helper needed (SC-10). |
| Affine-in-one-variable extraction | `linear_form` (`src/internal/linear_form.*`) + `calc_detail::affine_shape` (racional-only, dono único próprio) | `ode_exact` (decomposição multivariada, não afim); `trig_solve::read_affine` (simbólico) | `inequalities`, `solve`, `solve_detail` | **NO-ACTION (T3.1/T8.2):** contratos distintos (simbólico vs racional); fundir enfraqueceria recusas. |
| Rational-root enumeration | `solve_detail::divisor_candidates` / `poly_value` / `deflate_by_root` | **(unverified)** possible local copy in `solve.cpp` (SC-16) | `integ_detail` (confirmed via `size_ledger.md` §9.5), `solve` | **Owner identified.** Verify no second enumerator (SC-16). |
| Partial fractions / cover-up | `calc_integ::cover_up` (`src/calculus/integ_detail.cpp:230`) | none (confirmed in `size_ledger.md` §9.5) | `integrate.cpp` via `ProperPlan` | **Single owner.** Positive finding. |
| LIATE ordering | `liate_rank` (`src/calculus/integ_detail.cpp`) | `pick_liate` (`src/calculus/integrate.cpp`) — **re-verificado: delega a `liate_rank`** | `row_parts` | **Dono único (T7.1).** |
| Arctan / inverse-trig rows | `row_atan*` family (`src/calculus/integrate.cpp:640–876`) | each other (4 near-parallel variants) | `integrate_node` dispatch | **Family, not owner.** Unify on denominator shape (SC-11). |
| Pole / singularity scan | `calc_integ::pole_conditions`/`has_interior_pole` (`integ_detail`) | guards locais `carries_*` (checagens de átomo, decisão distinta) | definite integration, limits | **Dono único (T7.2).** |
| Differentiation (symbolic) | `differentiate` / `diff_detail` (`src/calculus/differentiate.cpp`, `diff_detail.cpp`) | `catalog_derivative` (grep hit, unverified whether it is a table or a second engine) | `series`, `ode`, `integrate` verification | **Owner presumed; verify** `catalog_derivative` (SC-30 adjacent). |
| Integration dispatch | `integrate_node` / `row_*` (`src/calculus/integrate.cpp`) | `integ_closure`, `integ_radical`, `integ_trigpow` (sub-kernels, not competitors) | public `integrate` | **Single owner + sub-kernels.** Layering is correct (SC-11). |
| Limits | `limit_detail.cpp` (2,166 LOC) | polynomial/GCD machinery re-derived locally **(unverified)** (SC-15) | public `limit` | **Owner presumed.** Audit local GCD (SC-15). |
| Series / Taylor | `src/calculus/series.cpp` | `series_extensions.cpp`, Taylor rows in `limit_detail`/`integrate` **(unverified)** | `series`, `limit` | **Owner presumed** (SC-30). |
| `expand` | `src/algebra/expand.cpp` | `arith_fold` (folding, not distribution) | `simplify`, `integrate` fallback | **Single owner.** `arith_fold` is a different operation. |
| Arithmetic folding | `src/algebra/arith_fold.cpp` | `simplify_detail` folds **(unverified)** (SC-28) | `simplify`, `expand` | **Owner presumed** (SC-28). |
| `simplify` rewrite engine | `src/algebra/simplify.cpp` (functor registry, 4-pass cap) | `engine/rules.cpp` `rewrite`, `engine/patterns.cpp` `rewrite_to_stable`, `engine/composition.cpp` `fixed_point` (different contracts) | all public faces | **Núcleo compartilhado (T5.1):** `src/internal/iterate.hpp` (`iterate_until_stable`) usado por `patterns`/`composition`; `rules`/`simplify` fora por desenho (orçamentos distintos). |
| Pattern matching | `engine/patterns.cpp` (`MatchQ`, `ReplaceAll`) | `internal/pattern_match.cpp` — **removido (T2.1)**; opção `SYMMATH_PATTERN_MATCH_ENABLED` mantida inerte | `composition.cpp` | **Single owner (SC-22 resolvido).** |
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
| UI shell / REPL | `ui/src/*.c` | `esp32/repl_nolib/src/ui/src/*.c` — **gerado por `esp32/sync_nolib_ui.sh` (T10.2), byte-idêntico; nunca editar à mão** | host REPL, ESP32 stub | **Single owner (SC-33 resolvido).** |
| C↔C++ adapter | `ui/adapter/adapter_convert.cpp` | per-command adapters re-checking args (T10.3: checks de aridade por-op sem ganho em helper) | host REPL | **NO-ACTION (T10.3).** |

## 2. Achados da re-execução (baseline `d4fb3b4a`, 2026-12-25)

Passes automatizados sobre a árvore atual: censo de 3.140 definições de
função (heurística col-0), censo de nomes definidos em >1 arquivo, censo de
API pública (**762 nomes únicos** com `SYMMATH_API` — o "618" da primeira
passada contava outra coisa; ver `REACHABILITY_ANALYSIS.md`), cobertura
medida em `build-cov` (41/41 verde; **81,2% linhas / 63,0% branches** em
`src/` com o método corrigido do `CODE_COVERAGE_BASELINE.md` — o 86,5%
anterior era artefato de soma de `.gcda` entre builds). Leituras profundas
amostrais dos pares abaixo.

| Responsabilidade | Dono atual | Competidor | Veredicto |
|---|---|---|---|
| Raiz n-ésima inteira exata (busca binária) | `detail::integer_nth_root` (`src/internal/rat_detail.cpp`, com budget) | — | **Dono único (SC-40, R2 executado).** `vector_geometry` delega com budget derivado de `bit_length`. |
| Raiz n-ésima racional exata | `detail::rational_nth_root` (`src/internal/rat_detail.cpp`, delegada a `integer_nth_root`) | — | **Dono único (SC-40, R2 executado).** `algebraic` delega preservando seus guards (índice<2, negativo, zero). |
| `literal_rational_of` (Add/Mul de literais racionais) | `detail::literal_rational_of` (`src/internal/rat_detail.cpp`) | — | **Dono único (SC-41, R1 executado).** `arith_fold` e `equivalence` delegam. |
| `covered_kind` (pertinência a `kIdentitySurface`) | `internal::covered_kind` (`src/internal/fn_catalog.cpp`) | — | **Dono único (SC-42, R1 executado).** `trig_identities` e `simplify_candidate` delegam. |
| `horner` (avaliação polinomial racional) | `densepoly::horner` (`src/internal/dense_rat_poly.cpp`, sobre `Dense`) | `src/linalg/eigen.cpp` `horner_tree` (sobre `Expression` — domínio distinto, mantido) | **Dono único (SC-43, R1 executado).** `expand_factor_detail` e `rational_shape` delegam a `densepoly::horner`. |
| `collect_symbols` (coleta deduplicada) | `collect_symbol_nodes` template (`src/internal/ast_args.hpp`, callback) | — | **Travessia única (SC-44, R1 executado).** `num_detail` (saída `Identifier`, dedupe por identidade) e `solve_detail` (saída `Expression`, dedupe por igualdade) são adaptadores sobre o template. |
| Positividade provável | `src/core/format.cpp:69` (exige expoente > 0 no Pow) | `src/calculus/limit_detail.cpp:926` (qualquer expoente racional de base positiva) | **Contratos divergentes (SC-45).** Não fundir sem decidir a semântica: o de `limit_detail` é matematicamente mais forte; o de `format` é conservador por design de impressão. Decisão de dono. |
| Raiz racional exata (quadrado) | `detail::exact_sqrt` (`src/internal/sqrt_detail.cpp:23`) | `integrate.cpp:578` e `ode_special.cpp:161` — **re-verificado: delegações finas** (R2) | **Single owner.** Sem ação. |
| Cota de Cauchy | `densepoly::cauchy_bound` (`src/internal/dense_rat_poly.cpp:17`) | `numeric/roots.cpp:168` — **re-verificado: delega** (converte mapa esparso → `Dense`, R7) | **Single owner.** Sem ação. |
| `fold_pow` | três contratos distintos: exato (`arith_fold.cpp:537`), literal de potência inteira (`complex.cpp:154`), aproximação double (`structural.cpp:385`) | — | **Exceções justificadas.** Domínios e canais de ausência diferentes; não fundir. |
| `collect_denominators` | `src/algebra/simplify_detail.cpp` (via `walk_denominators`) | `src/solver/trig_solve.cpp` `collect_negative_power_bases` (potência negativa de símbolo livre) | **Renomeado (SC-46, R4 executado); não fundir.** |
| `subst_node`, `scale_by`, `eval_at`, `exact_power` | donos únicos por contrato (substituição simples vs bindings; escala exata vs plain; avaliador `EvVal` vs `fold_exact`) | — | **Exceções justificadas.** |
| Integral indefinida não avaliada `intg(f, x)` | `FnKind::IndefiniteIntegral` — fallback em `src/solver/ode_exact.cpp` (`ode_unevaluated_primitive`); derivada FTC em `diff_fn` (`src/calculus/diff_detail.cpp`) | — | **Dono único (novo).** Porta de expressão barrada via `is_expression_op_name`; nó só nasce no solver. |
| Apresentação de `nonzero(P)` como desigualdade | `try_format_nonzero_inequality` / `collect_nonzero_roots` (`src/core/format.cpp`) | — | **Dono único (novo).** Apresentação apenas; `Assumption` interno intocado. |
| Detecção de primeira ordem (fallback) | `ode_classify_try_first_order`/`_exact` (`src/solver/ode_classify.cpp`) | classificador linear histórico (intacto, prioridade) | **Camada de detecção única; faces de solução já provadas.** |
| Restauração de funções declaradas no dsolve | `deq_restore_declared` (`ui/adapter/adapter_dsolve.cpp`) | — | **Dono único (novo).** Caminho de rebuild por tipo espelha `deq_drop_zero_terms` — candidato a helper genérico de rebuild (R5). |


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
