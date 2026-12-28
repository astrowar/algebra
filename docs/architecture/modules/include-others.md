# Per-file architectural analysis — `include/symmath/*` except `core/`

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, branch `v2`, versão 0.5.0).**
> Baseline original: 27/dez/2026, HEAD `0587f932`/`0b1b0750`. Desde então, 92 commits
> `0b1b0750..bb67dd42` (19 lotes de implementação + 17 de arbitragem, conforme a
> consigna). Método desta segunda passada: leitura dos headers atuais, `grep` por cada
> tipo/símbolo proposto e `git log --oneline 0b1b0750..HEAD -- <file>` por arquivo.
> DOCUMENTATION ONLY: apenas este arquivo foi editado — sem código, sem testes, sem
> build, sem commit/push. A análise original não foi reescrita; este aviso, a seção
> de vereditos abaixo e o marcador `> **Revalidação 28/dez/2026:**` anexado sob cada
> `##` são os únicos acréscimos (mais o refresh do inventário acima).
> **Resultado: 51 propostas de seção (§§1–51): 0 IMPLEMENTED como especificado,
> 51 STILL OPEN (núcleo), 0 SUPERSEDED em nível de seção.** Os tipos-gating do
> Before/After nunca aterrissaram — `GateReport`, `QueryResult`, `ComponentwiseResult`,
> `ProvenParity`, `assumptions_consulted`, `ExpansionCompleteness` têm **0 hits** em
> `include/symmath/` e não há tipo branded `Variable`, e `FailureKind` continua com 4 valores
> (`core/failure.hpp:38-43`: `None`/`NotSupported`/`InvalidArgument`/`ResourceLimit` —
> sem `BudgetExhausted`/`NotProven`). Faces novas adjacentes (`finite_sum`,
> `integrate_over_rectangle`, `linear_solve_rectangular`, `series_convergence`,
> `fix_constants`, `results_from_roots_all`, `simplify_with_domain`, `match_q`
> deprecated, D-06/Q-05) não fecham os Before/After centrais; sub-itens
> implementados/superseded estão listados na seção de vereditos.

Scope (self-contained): every file from

```sh
find include/symmath -type f -not -path '*/core/*' | sort
```

— **52 files, 11,304 LOC** (revalidated 28/dez/2026, HEAD `bb67dd42`: was 51 files / 8,411 LOC at baseline): `algebra` (10), `calculus` (9, incl. new `finite_sum.hpp` 60 LOC), `engine` (7),
`inequalities` (4), `linalg` (5), `numeric` (9), `solver` (7) and the
umbrella `symmath.hpp` (1). `core/` is analysed separately; this document
does not re-litigate it, but headers here constantly depend on its
`FailureKind`, `FrontierReport`, `ProofOrigin`, `Expression`, `Assumptions`
and `ResourceLimits` shapes, and most findings are about how this layer
*misuses or under-uses* those core contracts.

Method: every file was read completely (200-line chunks for files over
200 lines). `grep -n` scans were used only to anchor `file:line` evidence
after reading, never as a substitute. Documentation only: no production
or test code was modified, and no file other than this module document
and `docs/architecture/trackers/include-others.md` was written.
`git status --short` was run first; at the time of writing it showed
only pre-existing untracked `docs/architecture/*` and tool-output paths
— those were preserved untouched, nothing was committed, reformatted or
reverted. `FILE_TRACKER.md` and all other architecture documents were
left alone.

## Revalidação 28/dez/2026 — vereditos por proposta (HEAD `bb67dd42`)

Veredito por proposta. `IMPLEMENTED` = o Before/After já está no header; `STILL OPEN`
= o defeito citado permanece nas linhas indicadas (HEAD `bb67dd42`); `SUPERSEDED/OBSOLETE`
= a afirmação original deixou de ser verdadeira (motivo indicado). Faces novas
adjacentes são citadas como *adjacentes*, não como implementação da proposta, quando
não mudam o tipo/predicado em questão. Linhas citadas são do HEAD `bb67dd42`.

### Registro de IDs (cross-cutting)

| ID | Veredito | Evidência (HEAD) |
|---|---|---|
| **T-27** `Variable` | STILL OPEN | 0 hits de `class Variable`/branded variable em `include/symmath/`; `IteratedRange.variable` segue `Expression` (`calculus/integrate.hpp:102-107`), `LimitPoint.variable` idem (`calculus/limit.hpp:45-61`). |
| **T-28** `QueryResult<T>` | STILL OPEN | 0 hits. `polynomial.hpp:106-110` (`DegreeResult`), `structural.hpp:24,30` (null `Expression`), `matrix.hpp` `try_at` `std::optional` (`:104-110`) intactos. |
| **T-29** `Pattern` factory-only | STILL OPEN | `Pattern` segue agregado público (`engine/patterns.hpp:63-74`, 11 campos); só `match_q` foi deprecated (`:331`, `b636fb5d`/`77c5feac` — sub-item, não T-29). |
| **T-30** one callback type | STILL OPEN | `std::function` ainda em `composition.hpp:31-40`, `rules.hpp:56`, `definitions.hpp:62,380`, `patterns.hpp:54`; `simplify.hpp:53-60` `RewriteFunctor` continua isolado. |
| **T-31** `ComponentwiseResult<T>` | STILL OPEN | 0 hits. `DerivativeVectorResult` (`differentiate.hpp:120-130`), `LimitVectorResult` (`limit.hpp:161-172`), `GradientResult`/`JacobianResult` (`vector_ops.hpp:56-118`) seguem hand-copied. |
| **S-12** honest compatibility overloads | STILL OPEN (uma exceção) | `structural.hpp:153-160` `n_evaluate(Assumptions)` ainda "aceitas por compatibilidade"; `limit.hpp:125-129` idem. Exceção SUPERSEDED: `complex_expand(Assumptions)` agora consulta hipóteses (`algebra/complex.hpp:22-31`, `77c5feac`/`b30b1897`). Nenhum `assumptions_consulted` em nenhum header. |
| **S-13** umbrella completeness | STILL OPEN | `symmath.hpp` (84 LOC) ainda omite **15** headers: `algebra/parity.hpp`, `calculus/{continuity,finite_sum,rational_shape,vector_ops}.hpp`, `inequalities/*` (4), `linalg/vector_geometry.hpp`, `numeric/result.hpp`, `solver/{algebraic,ode_exact,recurrence,root_isolation}.hpp`. `finite_sum.hpp` (novo, `14f44a3f`) também ficou de fora. |
| **C-10** `*_name()` discipline | STILL OPEN | Sem tabela/família única: docs ainda divergem — `status.hpp:139` (`operation_name`, "?" no impl), `inequality.hpp:67,75` (out-of-enum → `Equal`), `analysis.hpp:71` (`Undecided`), `finite_sum.hpp:26` ("?"). Sem `OperationFamily`. |
| **E-08** trap/`reject()` vs `Result` | STILL OPEN | `vector_ops.hpp:280` (`classify_critical_point` `reject()` nomeado), `structural.hpp:4` (trap policy), `differentiate.hpp:12` (comment `std::domain_error`), `total_order` segue `long long` (`:200`). |
| **X-09** header contract tests | STILL OPEN | Sem tipo/predicado novo a asserir (`GateReport`/`QueryResult` inexistentes) e §51 continua omissa (15 headers); nenhum marcador de contract test nos headers. |

### Padrões cross-cutting (§ "Cross-cutting patterns")

1. **Proof as bare bool** — STILL OPEN: `residual_verified` (`solver/ode_exact.hpp:178`), `verified` (`algebra/parity.hpp:42`), `rule_verified` (`solver/recurrence.hpp:109`), `recurrence_verified` (`solver/ode_families.hpp:254`), `convergence_verified` (`numeric/sum.hpp:37`), `complete` (`numeric/roots.hpp:35`, `solver/root_isolation.hpp:84` via `refusal` only). Sem `GateReport`.
2. **`NotSupported` as default** — STILL OPEN e piorou: `grep FailureKind::NotSupported` em headers fora de `core/` retorna **36 linhas** (baseline citava 21 sítios): ex. `linalg/solve.hpp:58,78,90,101,128,219,236`, `calculus/sum_product.hpp:400,440,470`, `numeric/ode_advanced.hpp:99,151,180,204`, `algebra/factor.hpp:60`, `algebra/polynomial.hpp:207`, `calculus/finite_sum.hpp:38` (novo).
3. **`resolved()` = 3 coisas** — STILL OPEN: value-only (`calculus/integrate.hpp:190`, `calculus/limit.hpp:93`, `solver/solve.hpp:127`), value+failure (`calculus/series.hpp:33,161`), status-only (`inequalities/inequality_solve.hpp:53` `failure==None`; `solver/root_isolation.hpp:84` só `refusal`).
4. **Absence in 4 ways in `polynomial.hpp`** — STILL OPEN: `polynomial.hpp:106-110` `DegreeResult` 3-field, `:207` `SquareFreeResult` default `NotSupported`, `resolved()` `:216` exige `!parts.empty()` (zero provado continua unresolved).
5. **`_report` uneven** — STILL OPEN: `linalg/solve.hpp` continua sem report channel; `numeric/*` idem (exceto bridges de `result.hpp`, não `*_report`); `differentiate_with_reason` segue `const char**` (`differentiate.hpp:82-84`). D-06 (`factor_list_report`, `e8d45e75`, pré-baseline) e acréscimos `simplify_with_domain`/`results_from_roots_all` são adjacentes, não fecham o padrão.
6. **Compat params unconsulted** — STILL OPEN (exceto `complex.hpp`, ver S-12): `structural.hpp:153-160`, `limit.hpp:125-129`, `trigonometric.hpp:88-96` `power_expand(bool allow_conditional)` segue com ambos os ramos iguais.
7. **`Expression` as universal currency** — STILL OPEN: nenhum `Variable`/`ProvenParity`/`GuardedExpression`-class (0 hits de `class GuardedExpression`; segue agregado em `algebra/rational.hpp:57-62`).
8. **Global mutable config** — STILL OPEN: `default_limits()`/`set_default_limits()` intactos (`engine/limits.hpp:83-90`); `ResourceLimits` segue `0` = sem teto (`:37-46`).

### Sub-itens implementados / superseded (não fecham a seção)

- **IMPLEMENTED (sub-item):** §1 — `complex_expand(Assumptions)` consulta hipóteses (`complex.hpp:22-31`). §22 — `match_q` deprecated (`patterns.hpp:331`). §2 — `expand_report(expr, Modulus)` (`expand.hpp:73`, `98c082c7`). §39 — `results_from_roots_all` (`numeric/result.hpp:102`, `77c5feac` A.7). §41 — `NSumResult.reason` (`numeric/sum.hpp:43`, `91abda0d`).
- **SUPERSEDED (sub-afirmação):** §1(a) — overload `Assumptions` de `complex_expand` não é mais "compatibilidade sem efeito". §35 — `n_integrate_contour` não é mais "sempre vazio": fatia racional Q(i) (`numeric/integrate.hpp:75-77`, `68da6676`); o `NContourResult` proposto continua aberto. §33 — contagem de defaults `NotSupported` subiu de 6 para 7 com `RectangularLinearSolution` (`linalg/solve.hpp:128`); a face `linear_solve_rectangular` (`:149`) e `least_squares` (`:176`) são novas, não a neutralização de defaults. §51 — a omissão subiu de 14 para 15 headers com `finite_sum.hpp`.
- **Adjacentes (faces novas, propostas intactas):** `finite_sum` (`calculus/finite_sum.hpp`, `14f44a3f`); `integrate_over_rectangle` com `RectangleIntegrationRefusal` (`calculus/integrate.hpp:440-453`); `series_convergence`/`ConvergenceReport` (`calculus/series.hpp:231-263`); `fix_constants` (`solver/ode_exact.hpp:428`); `simplify_with_domain`/`full_simplify_with_domain` (`algebra/simplify.hpp:201-227`, D-06/C-F02); `fu`/`fu_with_domain` (`algebra/rational.hpp:66-95`); `DiagonalizationReport` (`linalg/eigen.hpp:50`); `singularities`/`residue` (`calculus/continuity.hpp:73-113`); `KktVerdict`/`OptimizationResult` expandido (`numeric/optimize.hpp:81-86`); Q-05 (documentação de headers, `f281dddb`/`e2716d7f`/`33fd008d`/`a6758fd6`) — nenhum mudou `GateReport`/`QueryResult`/defaults/`resolved()`.

### Vereditos por seção

| § | Veredito | Evidência atual (HEAD `bb67dd42`) |
|---|---|---|
| 1 | STILL OPEN | `complex_expand_report` ausente; `complex_conjugate` puro `nullopt` (`complex.hpp:38`) vs report (`:44`); sem `assumptions_consulted`. Sub-item (a) superseded — ver acima. |
| 2 | STILL OPEN | `piecewise_expand` sem report (`expand.hpp:120`); budget-descent doc (`:12-14`); sem `ExpansionCompleteness`. `expand_report(Modulus)` (`:73`) é sub-item. |
| 3 | STILL OPEN | 0 commits desde baseline. `FactorListReport.failure=NotSupported` (`factor.hpp:60`); `FactorEntry` agregado (`:40-43`). |
| 4 | STILL OPEN | 0 commits. `GroebnerDomain` agregado (`groebner.hpp:46-49`, primalidade só no cálculo); `GroebnerResult.status=InternalError` (`:104`); `GroebnerLimits` `-1` (`:68-79`). |
| 5 | STILL OPEN | 0 commits. `ParityReport.verified` bool (`parity.hpp:42`); `parity_assumption` `std::optional` (`:60-63`). |
| 6 | STILL OPEN | 0 commits. `DegreeResult` (`polynomial.hpp:106-110`); `SquareFreeResult` default `NotSupported` (`:207`) e `resolved()` exige parts (`:216`). |
| 7 | STILL OPEN | Só `fu`/`fu_with_domain` (`rational.hpp:66-95`, `a6758fd6`). `GuardedExpression` segue agregado; `cancel_with_domain` default (`:58-62`). |
| 8 | STILL OPEN | `RewriteFunctor` (`simplify.hpp:53-60`) e `SimplifyOptions` agregado (`:81`) intactos; `default_transformations` (`:79`). `simplify_with_domain` (`:201`) é adjacente. |
| 9 | STILL OPEN | `Replacement` agregado (`structural.hpp:68`); `numerator`/`denominator` `Expression` (`:24,30`) vs `part` `Result` (`:38`); `n_evaluate` compat (`:153-160`). |
| 10 | STILL OPEN | `power_expand(bool allow_conditional)` intacto (`trigonometric.hpp:96`, docs `:88-93`); sem `power_expand_report`. |
| 11 | STILL OPEN | `classify_from_sides` raw `Expression` (`continuity.hpp:43-45`); `ContinuityReport` 3 canais (`:47-55`). `singularities`/`residue` (`:73-113`) adjacentes. |
| 12 | STILL OPEN | 0 commits. `differentiate_with_reason` `const char**` (`differentiate.hpp:82-84`); `DerivativeVectorResult` (`:120-130`); `total_order` `long long` (`:200`). |
| 13 | STILL OPEN | `IntegrationResult::resolved()` value-only (`integrate.hpp:190`); `IteratedRange.variable` `Expression` (`:102-107`); `principal_value` bool (`:94`). `integrate_over_rectangle` (`:453`) adjacente. |
| 14 | STILL OPEN | `LimitResult::resolved()` value-only (`limit.hpp:93`); `assumptions` compat (`:125-129`); `LimitVectorResult` (`:161-172`). |
| 15 | STILL OPEN | 0 commits. `RationalShapeReport.verdict` default `NotARationalRatio` (`rational_shape.hpp:100`); `resolved()` só verdict (`:126`). |
| 16 | STILL OPEN | `SeriesSumOutcome.failure=NotSupported` (`series.hpp:156`); `resolved()` (`:161`); `SeriesSumStatus` sem `Undecided`. `series_convergence` (`:259`) adjacente. |
| 17 | STILL OPEN | `SumOutcome`/`ProductOutcome`/`ConvergenceOutcome` defaults `NotSupported` (`sum_product.hpp:400,440,470`); `proven()` só verdict+failure (`:475`); `value` 3 meanings (`:396-407`). |
| 18 | STILL OPEN | `GradientResult`/`JacobianResult` prefix+blocked (`vector_ops.hpp:56-118`); `classify_critical_point` `reject()` (`:280`); `CriticalPointReport.reason` nullptr (`:274-278`). |
| 19 | STILL OPEN | 0 commits. `std::function` aliases (`composition.hpp:31-40`); `CompositionOutcome.failed()` (`:174`). |
| 20 | STILL OPEN | 0 commits. `RewriteOptions` literals 32/1024 (`definitions.hpp:146-154`); `RewriteOutcome.expression` bare (`:159-164`). |
| 21 | STILL OPEN | 0 commits. `ResourceLimits` `0`=off (`limits.hpp:37-46`); global `default_limits`/`set_default_limits` (`:83-90`). |
| 22 | STILL OPEN | `Pattern` agregado (`patterns.hpp:63-74`); `pattern_equal` intacto; `MatchResult` bindings vector (`:270-295`). Só `match_q` deprecated (`:331`). |
| 23 | STILL OPEN | 0 commits. `RuleFunction` `std::function` (`rules.hpp:56`); `TransformOptions` 32/1024 (`:158-166`); `TransformResult` D14 comment (`:189-197`). |
| 24 | STILL OPEN | 0 commits. `Operation`/`operation_name` (`status.hpp:139`); sem `OperationFamily`/provenance. |
| 25 | STILL OPEN | 0 commits. `LevelSpec.depth=-1` (`traversal.hpp:13-17`); `level_spec_equal` intacto. |
| 26 | STILL OPEN | `RelationWitness` `exact`+`double lhs/rhs` (`analysis.hpp:70-78`); `sign_of` bare `Sign` (`:46`). Novos `decide_*` adjacentes. |
| 27 | STILL OPEN | 0 commits. `relation_reverse`/`_negate` out-of-enum → `Equal` (`inequality.hpp:67,75`); `make_constraint` sem validação (`:138-142`). |
| 28 | STILL OPEN | 0 commits. `resolved()` só `failure==None` (`inequality_solve.hpp:53`); `empty_proven` bool (`:45`). |
| 29 | STILL OPEN | 0 commits. `RuleOutcome` string literals (`transformations.hpp:18-28`); `ok()` só failure (`:35`). |
| 30 | STILL OPEN | `EigenResult.failure=NotSupported` (`eigen.hpp:32`); `eigenspace_basis` vazio ambíguo (`:25`). `DiagonalizationReport` (`:50`) adjacente. |
| 31 | STILL OPEN | 0 commits. `LinearProgram` agregado (`linear_programming.hpp:40-50`); `LpResult.failure=NotSupported` (`:55`). |
| 32 | STILL OPEN | 0 commits. `try_at` `std::optional` conflando (`matrix.hpp:104-110`); `try_matrix` vs `try_matrix_report` (`:145-176`). |
| 33 | STILL OPEN | 7 defaults `NotSupported` (`solve.hpp:58,78,90,101,128,219,236`); `LinalgOptions` sem contrato de consumo. `linear_solve_rectangular` (`:149`) adjacente. |
| 34 | STILL OPEN | `angle_cos` sem `LinalgOptions` (`vector_geometry.hpp:65`) vs `project_onto` com (`:86-87`); `AngleCosResult` reason string (`:54-62`). |
| 35 | STILL OPEN | `NIntegrationResult.failure=NotSupported` (`numeric/integrate.hpp:33`); `n_integrate_contour` segue bare `ComplexApproximation` (`:77`). Sub-item "sempre vazio" superseded — ver acima. |
| 36 | STILL OPEN | 4 defaults `NotSupported` (`numeric/ode_advanced.hpp:99,151,180,204`); `resolved()`/`complete()` bool+count intactos. |
| 37 | STILL OPEN | `OdeSolution.failure=NotSupported` (`numeric/ode.hpp:164`); `error_witness` double `0.0=NÃO MEDIDO` (`:175`); `Interpolant` agregado (`:148`). |
| 38 | STILL OPEN | `OptimizationResult.scope=Local` (`numeric/optimize.hpp:84`), `failure=NotSupported` (`:86`); constraints sem kind tipado. |
| 39 | STILL OPEN | `NumericalResult.failure=None` default (`numeric/result.hpp:63`); `result_from_n_sum` bool→warning (`:119`). `results_from_roots_all` (`:102`) sub-item. |
| 40 | STILL OPEN | 0 commits. `RootsResult.complete` bool (`numeric/roots.hpp:35`); defaults `NotSupported` (`:37,69`). |
| 41 | STILL OPEN | `convergence_verified` bool (`numeric/sum.hpp:37`); `failure=NotSupported` (`:40`); `verify_convergence` bool (`:28`). Só `reason` (`:43`) adjacente. |
| 42 | STILL OPEN | 0 commits. `TranscendentDigits`/`NumvEvaluated` agregados; `is_complex` split (`transcendent.hpp:130`); `method`/`rounding` `const char*` (`:51-52`). |
| 43 | STILL OPEN | 0 commits. `Approximation` agregado (`value.hpp:78-92`); `NumericLimits.max_recursion` alinhado à mão (`:111-126`). |
| 44 | STILL OPEN | 0 commits. `AlgebraicNumber() = default` witness-less (`algebraic.hpp:48-49`); `AlgebraicFromExpression.refusal=NaoRadicalPuro` (`:105`). |
| 45 | STILL OPEN | 0 commits. `BoundedValue` agregado (`solver/numeric.hpp:28-38`); defaults `NotSupported` (`:36,81`). |
| 46 | STILL OPEN | `SymbolicOdeResult.residual_verified` bool (`ode_exact.hpp:178`); `SymbolicIvResult.determined` bool (`:197`); `OdeSpec` agregado (`:74`). `fix_constants` (`:428`) adjacente. |
| 47 | STILL OPEN | `OdeFamily` + `ode_family_of_class` (`ode_families.hpp:42,149`); `recurrence_verified` bool (`:254`). |
| 48 | STILL OPEN | `rule_verified` bool (`recurrence.hpp:109`); `RecurrenceSpec.initial_values` sem validação em construção (`:73-76`); `period` `optional` (`:115`). |
| 49 | STILL OPEN | 0 commits. `ok()` só `refusal` (`root_isolation.hpp:84`); `point_exact` bool duplicando `lo==hi` (`:52-58`). |
| 50 | STILL OPEN | `ReductionResult.resolved()` value-only (`solve.hpp:127`); `SolutionSet.empty()` lossy (`:183`); `solve_values`/`find_instance` lossy com `*_report` out-param (`:301,340`) — report é out-param, não retorno. |
| 51 | STILL OPEN | `symmath.hpp` omite 15 headers (incl. novo `finite_sum.hpp`); ordem append-only pós-`status.hpp` (`:72-84`) intacta. |
| 52 (novo) | NEW — sem proposta original | `calculus/finite_sum.hpp` (60 LOC, `14f44a3f`): `FiniteSumOutcome.failure=NotSupported` (`:38`) e `verified` bool (`:32`) repetem E-05/proof-as-bool; ausente do umbrella. Não contado nos 51. |

---
## Proposal registry

Reused IDs (definitions in the catalogue docs; do not re-read their
full text here):

| Prefix | Reused IDs used in this document |
|---|---|
| T- (types) | T-03 `CanonicalKey`/`DistinctSet`, T-04 invariant wrapper, T-05 `PublishResult`, T-06 `GateReport`/`ProofReport`, T-09 `PowerClass`, T-10 branded types, T-12 `ResourceBudget` |
| S- (state) | S-02 publish pipeline, S-03 strategy chain, S-04 fallible builder |
| C- (canonical) | C-01 single canonical entry, C-03 zero-policy parameter, C-04 sort-before-`unique` |
| P- (proof) | P-01 proof as derived report, P-02 constructive completeness, P-03 sign/parity proof report |
| E- (errors) | E-01 split `ResourceLimit`, E-02 typed refusal enums, E-03 one attempt-failure shape, E-04 numeric stop reasons, E-05 `NotSupported` defaults |
| X- (tests) | X-01 pure-kernel property tests, X-02 coverage matrix, X-03 mutation testing, X-04 fuzzing seeds |

New IDs assigned here — only for shapes that no catalogue entry covers.
Registered in this document and in `docs/architecture/trackers/include-others.md`.
The highest IDs already allocated by sibling analyses are
T-26, S-11, C-09, P-06, E-07, X-08 (with, unfortunately, some duplicate
numbers used for different meanings in parallel work); this document
therefore starts at T-27 / S-12 / C-10 / E-08 / X-09 and does not reuse
T-24…T-26, C-09, S-11, P-06, E-07 or X-08 for its own proposals.

| New ID | Proposal (one line) | Sections |
|---|---|---|
| **T-27** | `Variable` branded type: a variable is a symbol (or a declared function head), never a bare `Expression` that callers must re-check for atom-ness. | §12, §13, §14, §16, §33, §35, §40, §50 |
| **T-28** | `QueryResult<T>`: one tri-state lookup result (`Found` / `Absent` / `NotInDomain`) replacing null-`Expression`, empty-vector and bool-plus-out-param absence in query faces. | §6, §9, §22, §44 |
| **T-29** | `Pattern` as a factory-only, kind-variant value: fields private, one variant per `PatternKind`, no publicly constructible nonsense patterns. | §22 |
| **T-30** | One callback value type (function pointer + opaque context, generalising `RewriteFunctor`) for `std::function` callbacks in `composition`/`rules`/`patterns`/`definitions`. | §19, §20, §22, §23 |
| **T-31** | `ComponentwiseResult<T>`: one prefix + `blocked_at` + failure + typed-cause type for the five hand-copied vectorised faces. | §12, §14, §18 |
| **S-12** | Honesty for compatibility overloads: a face that accepts `Assumptions` (or `allow_conditional`) but does not consult it must say so in its result, not in a comment. | §1, §9, §10, §12, §14 |
| **S-13** | Umbrella completeness: `symmath.hpp` must include every public header (it currently omits 14) or be replaced by an explicit module manifest. | §51 |
| **C-10** | One diagnostic-name discipline for every `*_name()` function: total over the enum, one agreed out-of-range literal, no fall-through to a real value. | §24, §25, §27, §44 |
| **E-08** | `trap`/`reject()` vs `FailureKind::InvalidArgument`: header faces taking untrusted coordinates/orders must return `Result`/`FailureKind`, not abort. | §9, §12, §18 |
| **X-09** | Header contract tests: default-constructed results are never "success", every `*_name()` is total, every `*_report` mirrors its pure face on success, the umbrella is complete. | §51 and cross-cutting; referenced per file |

## Cross-cutting patterns (evidence used repeatedly below)

1. **Proof as a bare bool, asserted not derived.** `residual_verified`
   (`solver/ode_exact.hpp:172`), `verified` (`algebra/parity.hpp:42`),
   `rule_verified` (`solver/recurrence.hpp:79`), `recurrence_verified`
   (`solver/ode_families.hpp:254`), `convergence_verified`
   (`numeric/sum.hpp:35`), `complete` (`numeric/roots.hpp:35`,
   `solver/root_isolation.hpp:74`) and `determined`
   (`solver/ode_exact.hpp:191`) all collapse *which* gate proved
   *what* into one flag. → T-06 / P-01 / P-02.
2. **`FailureKind::NotSupported` as a default-constructed value** —
   i.e. "nothing was tried yet" and "not implemented" are the same
   object. 21 sites in this set: `algebra/factor.hpp:60`,
   `algebra/polynomial.hpp:207`, `calculus/series.hpp:136,190`,
   `calculus/sum_product.hpp:160,200,230`, `linalg/eigen.hpp:31`,
   `linalg/linear_programming.hpp:55`, `linalg/solve.hpp:58,78,90,101,158,175`,
   `numeric/integrate.hpp:33`, `numeric/ode.hpp:95`,
   `numeric/optimize.hpp:31`, `numeric/roots.hpp:37,69`,
   `numeric/sum.hpp:40`, `numeric/ode_advanced.hpp:99,151,180,204`,
   `solver/numeric.hpp:36,81`. → E-05 (plus E-01 once the vocabulary exists).
3. **`resolved()` means three different things.** Sometimes "value is
   non-null" (`calculus/integrate.hpp:190`, `calculus/limit.hpp:83`,
   `solver/solve.hpp:121`), sometimes "value non-null *and* no failure"
   (`calculus/series.hpp:33,141`, `numeric/result.hpp` via `converged()`),
   sometimes "status is the good one" (`inequalities/inequality_solve.hpp:53`
   ignores `reason`; `solver/root_isolation.hpp:84` ignores `failure`
   entirely — it checks only `refusal`). A caller cannot compare two
   results from different headers. → T-05 / T-06.
4. **Absence is encoded four ways in one file.** `algebra/polynomial.hpp`:
   `std::optional<Expression>` for `coefficient`/`exponent` (:77-88),
   empty `std::vector` for lists (:90-109), null `Expression` for
   `polynomial_quotient`/`_remainder`/`_gcd` (:164-179), and a
   tri-state `DegreeResult` (:193-198). → T-28.
5. **The `*_report` channel is the good pattern — and it is applied
   unevenly.** `algebra/expand.hpp`, `algebra/rational.hpp`,
   `engine/composition.hpp` and `solver/solve.hpp` have disciplined
   `*_report` siblings; `calculus/differentiate.hpp:83-87` smuggles a
   reason through a `const char**` out-param, `linalg/solve.hpp` has no
   report channel at all, and `numeric/*` has none. → E-02 / E-03.
6. **Compatibility parameters that are not consulted.** `Assumptions`
   accepted "por compatibilidade" in `algebra/complex.hpp:22-25`,
   `calculus/limit.hpp:110-115`, `algebra/structural.hpp:145-148`;
   `bool allow_conditional` in `algebra/trigonometric.hpp:78-83`
   documented as doing nothing in either branch. → S-12.
7. **`Expression` is the universal currency** — variable, result,
   condition, value, witness. There is no type that says "this
   `Expression` is a variable", "this one is a proven family", or
   "this one is a condition". → T-10 / T-27.
8. **Global mutable configuration in one header.** `engine/limits.hpp:83-90`
   (`default_limits()` / `set_default_limits()`) is the only global
   state in the set; everything else is advertised as pure (C1).
   → T-12 / S-12-adjacent (threaded `ResourceLimits` only).

Every per-file section below states what the file does, gives
`file:line` concerns, and gives a concrete proposal with a before
snippet, a before/after sketch, short- and long-term impact,
alternatives, risk, and priority/effort. Where a proposal reuses a
catalogue ID, the file-specific sketch is still spelled out — the
catalogue entry is not a substitute for the per-file analysis.

---

## 1. algebra/complex.hpp (52 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `complex_expand_report` ausente e `complex_conjugate` puro `nullopt` (`complex.hpp:38` vs report `:44`); sem `assumptions_consulted`. Sub-item (a) SUPERSEDED: `complex_expand(Assumptions)` agora consulta hipóteses (`:22-31`).

**What it does.** Declares exact complex arithmetic over `Q(i)`:
`complex_expand` (with and without `Assumptions`), `complex_conjugate`
and `complex_abs`, each in a pure form returning `Expression` /
`std::optional<Expression>` and a `*_report` form returning
`FrontierReport`. The header promises exactness and says ordering
refuses complex values (top comment, lines 1-3).

**Concerns.** (a) `complex.hpp:22-25`: the `Assumptions` overload is
documented as accepted for signature compatibility and as *not
changing the result* — the caller pays for a parameter the callee
ignores, with no machine-readable signal. (b) `complex.hpp:39-44`:
`complex_conjugate` returns `nullopt` for "out of scope" and
`complex_conjugate_report` distinguishes `InvalidArgument
"null_expression"` from `NotSupported`; the pure face therefore
conflates the two, and the header offers no way to tell them apart
without calling both. (c) `complex.hpp:4-6`: the only type discipline
is the comment "confiança no par informado por construção" — there is
no `Q(i)` value type, so a complex literal is just an `Expression`
whose shape every consumer re-inspects.

**Proposal — S-12 (new) + E-02 / T-27 (reused).** Make the
compatibility overload honest and give the pure face a typed absence.

```cpp
// BEFORE — include/symmath/algebra/complex.hpp:22-25
SYMMATH_API Expression complex_expand(const Expression& expression, const Assumptions& assumptions);
// (doc: "as hipóteses hoje não alteram o resultado")
```

```cpp
// AFTER (sketch) — additive: keep the overload, add the honest channel
SYMMATH_API Expression complex_expand(const Expression& expression,
                                      const Assumptions& assumptions);  // retained
SYMMATH_API FrontierReport complex_expand_report(
    const Expression& expression, const Assumptions& assumptions);
// FrontierReport gains (additively) `bool assumptions_consulted = false;`
//   complex_expand_report(...).assumptions_consulted == false  // machine-readable
// std::optional<Expression> complex_conjugate(...)  stays, but new:
//   SYMMATH_API QueryResult<Expression> complex_conjugate_query(const Expression&); // T-28
```

**Short-term impact.** One new `_report` overload and one field on
`FrontierReport`; existing callers unchanged. **Long-term impact.**
"S-12" becomes a checkable property (X-09 asserts
`assumptions_consulted == false` only where documented); the
`nullopt`-vs-`InvalidArgument` conflation disappears for new code.
**Alternatives.** Delete the overload — rejected: breaks the
`Assumptions`-positional convention (A3) used by `expand`/`factor`.
Keep the comment — rejected: comments are exactly what S-12 is about.
**Risk.** Low; additive. **Priority / effort:** P1 / S.

## 2. algebra/expand.hpp (87 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `piecewise_expand` sem report (`expand.hpp:120`); budget-descent segue `failure==None` (doc `:12-14`); sem `ExpansionCompleteness`. `expand_report(Modulus)` (`:73`) é sub-item.

**What it does.** Declares top-level and recursive expansion
(`expand`, `expand_all`, `piecewise_expand`) over the internal
`poly_canon` kernel, plus `*_report` siblings that mirror the pure
faces exactly except for the single `null_expression` refusal. The
header's contract is unusually explicit: expansion never returns a
null `Expression` for "I don't know" — out-of-domain subtrees stay
intact as honest atoms.

**Concerns.** (a) `expand.hpp:45-49`: four `Assumptions` overloads
whose effect is described only as "podem habilitar regras" — unlike
`complex.hpp` the header does not say whether they are consulted;
the implementation's decision is invisible from the header. (b)
`expand.hpp:24-33`: budget exhaustion "cai em descenso estrutural"
and is reported as `failure == None` — a truncation that publishes
a *different* (partially expanded) result while looking like full
success. This is exactly the E-01 "incomplete" job being hidden
inside `None`. (c) `expand.hpp:64-87`: `piecewise_expand` has no
`*_report` sibling, so the family is not uniform: three functions
have named refusals, one does not.

**Proposal — E-01 + T-05 (reused), S-12 (new).** Surface truncation
as a status, not as `None`.

```cpp
// BEFORE — include/symmath/algebra/expand.hpp:55-62 (expand_report, doc)
/// @return FrontierReport cuja expressão coincide com expand() em sucesso;
///         entrada nula é a única recusa, InvalidArgument "null_expression".
```

```cpp
// AFTER (sketch)
// FrontierReport gains:  ExpansionCompleteness completeness;
// enum class ExpansionCompleteness { Full, StructuralDescent /* budget */, Identity };
// expand_report(...).completeness == StructuralDescent  =>  not "fully expanded"
// piecewise_expand_report(const Expression&) added, mirroring the other three.
```

**Short-term impact.** Additive field/enum; pure `expand()` unchanged.
**Long-term impact.** Callers (notably `simplify` and `limit_detail`)
can stop treating a descended result as a proof input; E-01's
`Incomplete` gets a header-level carrier. **Alternatives.** Return
`std::nullopt` on truncation — rejected: breaks the documented
"identity, never absence" contract and every caller that relies on
it. **Risk.** Medium: some callers may have learned to *expect*
descent under `None`; the field only makes it visible.
**Priority / effort:** P1 / S.

## 3. algebra/factor.hpp (116 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits desde o baseline. `FactorListReport.failure=NotSupported` (`factor.hpp:60`); `FactorEntry` agregado (`:40-43`).

**What it does.** Declares real factorisation over `Q` (content,
trinomial, difference of squares): `factor`, `factor_terms`,
`factor_list`/`factor_list_report`, `factor_complete`,
`factor_content_and_primitive`, and `factor_report`. Non-polynomial
or irreducible input returns the input unchanged; the header is
explicit that distinguishing "irreducible" from "refused" requires
the report channel.

**Concerns.** (a) `factor.hpp:60-61`: `FactorListReport` defaults
`failure` to `NotSupported` — a default-constructed report is
indistinguishable from a genuine "outside polynomial domain"
refusal, and `factor_list()`'s pure face returns an empty vector
for both. (b) `factor.hpp:40-45`: `FactorEntry{Expression base;
long long exponent}` carries no invariant (e.g. `exponent >= 1`,
`base` non-constant) — a caller can build a meaningless entry and
the header offers no `try_make` guard. (c) `factor.hpp:108-116`:
`factor_report`'s doc says budget interruption is `ResourceLimit`,
but the header does not say whether a *partial* factorisation is
published alongside it; `FrontierReport.expression` semantics under
failure are left to the implementation.

**Proposal — E-05 + T-04 (reused), E-01 (new vocabulary).** Fix the
default, validate the entry, and pin `FrontierReport` failure
semantics.

```cpp
// BEFORE — include/symmath/algebra/factor.hpp:58-61
struct FactorListReport {
  std::vector<FactorEntry> entries;
  FailureKind failure = FailureKind::NotSupported;   // None em sucesso; recusa: ver reason
  const char* reason = nullptr;
};
// BEFORE — include/symmath/algebra/factor.hpp:38-41
struct FactorEntry { Expression base; long long exponent = 1; };
```

```cpp
// AFTER (sketch)
//   FailureKind failure = FailureKind::None;   // E-05: default = "not yet decided", not "not implemented"
//   class FactorEntry { static std::optional<FactorEntry> try_make(Expression, long long);
//                       const Expression& base() const; long long exponent() const; };
//   factor_report doc gains: "on failure, .expression echoes the input (never a partial factorisation)".
```

**Short-term impact.** One default change (callers that relied on
`NotSupported` meaning "empty" must check `reason`/`entries`
instead — they already must, since `None` also yields empty on
irreducible input). **Long-term impact.** `FactorEntry` invariants
are enforced at construction (T-04 pattern), so `factor_list`
consumers stop re-validating exponents. **Alternatives.** Keep
`NotSupported` default — rejected: it is E-05's canonical example.
**Risk.** Low-medium: the default change is observable; do it with
E-01 in the same batch. **Priority / effort:** P1 / S.

## 4. algebra/groebner.hpp (382 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `GroebnerDomain` agregado (`groebner.hpp:46-49`); `GroebnerResult.status=InternalError` (`:104`); `GroebnerLimits` `-1` (`:68-79`).

**What it does.** Declares the exact Gröbner-basis surface over
`Q[x1..xn]` and `GF(p)[x1..xn]`: monomial orders, coefficient
domains, `GroebnerLimits`, `groebner()`/`eliminate()`/
`polynomial_reduce()`/`is_groebner()`/`ideal_contains()`,
`groebner_solve_system()`, monomial helpers, and an independent
`groebner_verify()` certificate. Its contract is strong: reduced
monic basis unique up to list order, `[]` = zero ideal, `[1]` =
unitary ideal, budget exhaustion = empty basis with `ResourceLimit`,
never a partial basis presented as a result.

**Concerns.** (a) `groebner.hpp:53-56`: `GroebnerDomain{kind, prime}`
is a public aggregate whose invariant (`prime` valid only when
`kind == GF`, and primality only checked at computation time) lives
in comments — `groebner_gf(6)` silently builds a non-prime domain
and only fails later, in the wrong place. (b) `groebner.hpp:68-80`:
`GroebnerLimits` uses `-1` for "no cap" and `0` for "real zero cap"
— a magic sentinel in a public struct, with `product_criterion`
as a test-only escape hatch exposed in production API. (c)
`groebner.hpp:102-113` and `:133-143`: three result structs
(`GroebnerResult`, `GroebnerReductionResult`,
`GroebnerExpressionResult`) all default `status` to
`InternalError` — the *worst* possible zero value: a
default-constructed result looks like an internal failure, which
callers then have to special-case. (d) `groebner.hpp:233`:
`GroebnerSolveResult.ok()` is `failure == None`, but its own doc
(`:221-228`) says `None` covers *both* "solutions found" and
"`proven_empty`" — one predicate, two meanings, and `proven_empty`
is a separate bool that must be checked by hand. (e)
`groebner.hpp:349-362`: `GroebnerVerification` has 11 verdicts but
`GroebnerVerificationResult.valid()` collapses everything except
`Valid` to false, discarding *why* (e.g. `SPolynomialNonzero` vs
`ResourceLimit`) at exactly the point where a certificate should
say why it failed.

**Proposal — T-04 + T-05 / P-01 (reused), E-01.** Validate the
domain, type the limits, and make the three result structs carry
a `GateReport` instead of a bare status.

```cpp
// BEFORE — include/symmath/algebra/groebner.hpp:53-56, 102-113
struct GroebnerDomain { GroebnerDomainKind kind = GroebnerDomainKind::QQ; long long prime = 0; };
struct GroebnerResult {
  GroebnerStatus status = GroebnerStatus::InternalError;   // default = internal failure!
  std::vector<Expression> basis;  GroebnerStats stats;  const char* reason = nullptr;
  bool ok() const { return status == GroebnerStatus::Ok; }
};
// BEFORE — include/symmath/algebra/groebner.hpp:68-79
struct GroebnerLimits { long long max_pairs_processed = -1; /* ... */ bool product_criterion = true; };
```

```cpp
// AFTER (sketch)
class GroebnerDomain { static GroebnerDomain qq();  // T-04
                       static std::optional<GroebnerDomain> try_gf(long long prime); };
struct GroebnerLimits { std::optional<long long> max_pairs_processed; /* nullopt = uncapped */
                        /* product_criterion moves to an internal/test-only option */ };
struct GroebnerResult {
  std::optional<std::vector<Expression>> basis;   // present iff status == Ok (T-05)
  GateReport proof;                                // T-06: which gates (monic, reduced, NF==0) ran
  GroebnerStatus status = GroebnerStatus::Ok;      // ??? no: see note
};
// NOTE: do NOT default status to Ok. Default = a dedicated Undecided value
// appended to GroebnerStatus (additive), so default-constructed != success.
```

**Short-term impact.** `groebner_gf` becomes `try_gf` (additive
companion; keep the old factory as a trap-guarded shim only if
needed). **Long-term impact.** The certificate in `groebner_verify`
becomes a `GateReport` that `groebner()` itself can reuse, closing
the gap between "computed" and "verified". **Alternatives.**
Keep `-1` sentinel + comment — rejected: it is the same class of
magic number as `LevelSpec.depth == -1` (§25). Keep `InternalError`
default — rejected: it inverts the safety property. **Risk.**
Medium: `GroebnerStatus` is used in pinned goldens; append-only
discipline is required. **Priority / effort:** P1 / M.

## 5. algebra/parity.hpp (63 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `ParityReport.verified` bool (`parity.hpp:42`); `parity_assumption` `std::optional` (`:60-63`).

**What it does.** Declares parity classification: `Parity`
(`Even`/`Odd`/`Neither`/`Unknown`), `ParityReport`, `parity()`,
and `parity_assumption()` converting a proven parity into an
`Assumption`. The header's proof sketch is exemplary: substitute
`f(-x)`, expand, cross-multiply for quotients, prove via the
polynomial canonicaliser, and reserve `Neither` until decidability
exists.

**Concerns.** (a) `parity.hpp:41-45`: `ParityReport.verified` is a
bare bool — it says *that* the identity was proved, not *how*
(substitute + expand + cross-multiplication, or a hypothesis),
and `failure` defaults to `None` while `kind == Unknown`, so a
default-constructed report reads as "not proven, no failure" —
exactly the ambiguity T-06 exists to remove. (b) `parity.hpp:47-53`:
`parity_assumption` takes a `ParityReport` by value and returns
`std::optional<Assumption>` — the caller must remember to check
`verified` first; the type does not enforce it (compare
`VerifiedExpression` in T-10). (c) `parity.hpp:60-63`:
`parity_assumption` returns `nullopt` for "concrete subject" *and*
for "parity not proven" — two different refusals, one absence.

**Proposal — P-03 + T-06 / T-10 (reused).** Make `verified` a
`GateReport` and brand the proven report.

```cpp
// BEFORE — include/symmath/algebra/parity.hpp:41-45
struct ParityReport {
  Parity kind = Parity::Unknown;
  bool verified = false;             // true ⇔ a identidade f(±x) foi PROVADA por canonização
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
```

```cpp
// AFTER (sketch)
// struct ParityReport { Parity kind; GateReport proof; FailureKind failure; const char* reason; };
//   bool verified() const { return proof.all_proven(); }   // derived, not stored
// class ProvenParity { static ProvenParity from_report(ParityReport); Parity kind() const; };
// SYMMATH_API std::optional<Assumption> parity_assumption(const ProvenParity&, const Expression&);
//   // T-10: an unproven report cannot even be passed — the type enforces the gate.
```

**Short-term impact.** Additive `GateReport` field; `verified` becomes
a derived method (keep a field only during migration, then remove).
**Long-term impact.** Parity joins sign (P-03) as a proof-carrying
verdict; `inequalities/transformations.hpp` (§29) can consume
`ProvenParity` instead of re-deriving truth from a bool.
**Alternatives.** Add a `ProofMethod` enum only — rejected: loses
the per-gate failure kind (E-02). **Risk.** Low.
**Priority / effort:** P1 / S.

## 6. algebra/polynomial.hpp (228 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `DegreeResult` (`polynomial.hpp:106-110`); `SquareFreeResult` default `NotSupported` (`:207`), `resolved()` exige `!parts.empty()` (`:216`).

**What it does.** Declares the polynomial surface over `Q[v]`:
`collect`, `coefficient`/`coefficient_list`/`coefficient_rules`,
`monomial_list`/`terms_list`, `exponent`, `degree`,
`polynomial_quotient`/`_remainder`/`_gcd`, `polynomial_resultant`/
`_discriminant`, and `square_free_decomposition`. The header
documents four different absence channels as a deliberate norm
(B1): queries → null `Expression`, lists → empty vector, degree →
tri-state struct, gcd → silent pure face + named report.

**Concerns.** (a) Absence is encoded four ways in one file
(cross-cutting §4 above): `polynomial.hpp:77-88` (`optional`),
`:90-109` (empty vector), `:164-179` (null `Expression`),
`:193-198` (`DegreeResult` tri-state). A caller writing a client
for this header needs four different "not found" idioms, and two
of them (empty vector, null `Expression`) cannot distinguish
"not a polynomial" from "polynomial with no such coefficient".
(b) `polynomial.hpp:193-198`: `DegreeResult{bool is_polynomial;
bool is_zero; long long degree}` is a 4-state encoding in 3 fields
(`is_polynomial && is_zero && degree != -1` is representable but
meaningless) — a variant would make the invariant structural.
(c) `polynomial.hpp:207-216`: `SquareFreeResult` defaults `failure`
to `NotSupported` (E-05) and its `resolved()` requires
`!parts.empty()`, so a *proven* decomposition of the zero
polynomial (empty parts, `failure == None`) reads as unresolved.
(d) `polynomial.hpp:164-179`: `polynomial_quotient`/`_remainder`
return null `Expression` "fora do domínio" — including division
by the zero polynomial, which is not "outside domain" but a
refusal the caller must invent a kind for.

**Proposal — T-28 (new) + E-05 (reused).** One lookup result type
for the whole file.

```cpp
// BEFORE — include/symmath/algebra/polynomial.hpp:77-88, 164-179, 193-198
SYMMATH_API std::optional<Expression> coefficient(const Expression&, const Expression& variable);
SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);   // null = "fora do domínio"
struct DegreeResult { bool is_polynomial = false; bool is_zero = false; long long degree = -1; };
```

```cpp
// AFTER (sketch)
// template <class T> struct QueryResult {
//   std::variant<std::monostate /*Absent*/, NotInDomain, T> value;  // T-28
//   FailureKind failure = FailureKind::None; const char* reason = nullptr;
//   bool found() const; bool absent() const; bool not_in_domain() const; };
// QueryResult<Expression> coefficient(...);
// QueryResult<Expression> polynomial_quotient(...);   // zero divisor -> NotInDomain + InvalidArgument
// struct DegreeResult { std::variant<NotPolynomial, ZeroPolynomial, long long> value; };
// SquareFreeResult.failure default -> None (E-05); resolved() -> failure==None (parts may be empty for 0).
```

**Short-term impact.** Additive `QueryResult` wrapper; pure faces
keep their signatures during migration (the wrapper is built from
them, not vice versa). **Long-term impact.** Every query face in
the library can share T-28, ending the null/empty/optional/bool
patchwork. **Alternatives.** Keep `DegreeResult` as-is —
rejected: the 4-state encoding is a latent bug, not a style issue.
**Risk.** Medium: `polynomial_quotient`'s null return is used by
`groebner`/`factor` internals; migrate those first.
**Priority / effort:** P1 / M.

## 7. algebra/rational.hpp (134 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `GuardedExpression` segue agregado (`rational.hpp:57-62`). Só `fu`/`fu_with_domain` (`:66-95`, `a6758fd6`) aterrissaram — adjacente.

**What it does.** Declares rational-function operations — `together`, `apart`, `cancel`, `cancel_with_domain`, `rational_reduce`, and `rational_equivalent` — plus the `DomainRestriction` and `GuardedExpression` types that carry domain conditions with the value. It is one of the best-designed headers in the set: `cancel` alone can widen the domain, and the header refuses to let a caller drop the conditions without dropping the struct.

**Concerns.** (a) `rational.hpp:57-62`: `GuardedExpression` is a plain aggregate `{Expression expression; Assumptions conditions;}` — nothing prevents a caller from constructing a `GuardedExpression` with conditions that do not belong to the expression, or from re-wrapping a plain `Expression` with empty conditions and calling it guarded. (b) `rational.hpp:70-73`: `cancel_with_domain` returns `GuardedExpression` default on null input — the default is a value with empty expression and empty conditions, indistinguishable from a guarded result whose conditions happen to be empty. (c) `rational.hpp:108-131`: `rational_reduce` returns a null `Expression` for out-of-domain *or* budget refusal, with `rational_reduce_report` as the only named channel; the pure face conflates the two, and the header's own note pins local caps (`|k| ≤ 64`, `≤ 64` distributed leaves, `≤ 8` distinct bases) as if they were mathematics rather than `ResourceLimits` policy. (d) `rational.hpp:95-106`: `rational_equivalent` returns `std::optional<GuardedExpression>` for "no proof" — including budget exhaustion — so a caller cannot retry with a larger budget versus accept a distinct function.

**Proposal — T-04 + E-01 / T-12 (reused).** Brand `GuardedExpression`, name the budget, split the refusal.

```cpp
// BEFORE — include/symmath/algebra/rational.hpp:57-62, 70-73
struct GuardedExpression { Expression expression; Assumptions conditions; };
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression);
// (doc: entrada nula devolve GuardedExpression default)
```

```cpp
// AFTER (sketch)
class GuardedExpression {   // T-04: constructed only by the guarded factories
 public:
  static GuardedExpression make(Expression, Assumptions);  // validates: every Nonzero premise is a denominator term
  const Expression& expression() const; const Assumptions& conditions() const;
 private: Expression expression_; Assumptions conditions_;
};
// cancel_with_domain / rational_equivalent return std::optional<GuardedExpression>
//   with the refusal carried in a FrontierReport sibling (BudgetExhausted vs NotProven, E-01).
// rational_reduce caps become ResourceLimits fields, not a comment.
```

**Short-term impact.** `GuardedExpression` becomes a class with two accessors; aggregate initialisation in tests must migrate once. **Long-term impact.** The "domain travels with the value" invariant becomes structural, and `simplify(GuardedExpression)` (§8) can trust its input. **Alternatives.** Keep the aggregate, document "do not hand-build" — rejected: that is today's state and `cancel_with_domain`'s default already violates it. **Risk.** Medium: `GuardedExpression` is used across `simplify`/`structural`. **Priority / effort:** P1 / M.

## 8. algebra/simplify.hpp (185 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `RewriteFunctor` (`simplify.hpp:53-60`) e `SimplifyOptions` agregado (`:81`) intactos. `simplify_with_domain` (`:201`) é adjacente, não T-30/E-01.

**What it does.** Declares `Simplify`/`FullSimplify`/`Refine` and the audit surface: `candidate_forms`, `best_candidate`, plus `SimplifyOptions` (cost function, rewrite functors, `ResourceLimits`, transformation scope). The header's central design decision is that `simplify` vs `full_simplify` differ only in transformation scope, and that the candidate list is exposed so the choice is auditable.

**Concerns.** (a) `simplify.hpp:53-60`: `RewriteFunctor` is a function pointer plus `void* context` — a deliberate ROM/PAS replacement for `std::function` — while `default_transformations` (:66-70) still returns the legacy `ExprFunction` (`std::function`) representation. Two callback models coexist in one header, and `SimplifyOptions` uses the new one while the *other* engine headers (§19, §22, §23) still use the old. (b) `simplify.hpp:120-124`: `simplify()` on budget exhaustion "pode devolver ausência muda" — the pure face returns a null `Expression` with no kind, while `simplify_report` (:168-175) names `candidate_search_truncated`. A caller of the pure face must guess. (c) `simplify.hpp:100-110`: `SimplifyOptions` is a public aggregate whose fields interact (`transformations` empty ⇒ use `default_rewrite_functors(scope)`) — the fallback rule lives in a comment, so a caller can set both `scope` and `transformations` and get a scope that is silently ignored. (d) `simplify.hpp:146-152`: `simplify(const GuardedExpression&)` is a different overload with different semantics (conditions consumed as premises) sharing the name `simplify` — overload resolution, not intent, decides which runs.

**Proposal — T-30 (new) + E-01 / T-05 (reused).** Unify the callback model, make the fallback a constructor decision, and split the truncation refusal.

```cpp
// BEFORE — include/symmath/algebra/simplify.hpp:53-60, 100-110
struct RewriteFunctor { Expression (*call)(const Expression&, void* context) = nullptr; void* context = nullptr; };
struct SimplifyOptions {
  SYMMATH_API ComplexityFunction cost = node_count_cost();
  std::vector<RewriteFunctor> transformations;  // vazio => default_rewrite_functors(scope)
  ResourceLimits limits;  TransformationScope scope = TransformationScope::Automatic;
};
```

```cpp
// AFTER (sketch)
// T-30: Callback<Expression> = { Expression (*)(const Expression&, void*), void* }  (generalises RewriteFunctor)
// class SimplifyOptions { static SimplifyOptions with_scope(TransformationScope);
//                         static SimplifyOptions with_transformations(std::vector<Callback<Expression>>);
//                         // scope and explicit transformations are mutually exclusive at construction
//                         bool uses_default_transformations() const; };
// simplify() pure face: on truncation return the best-so-far candidate and let
// simplify_report() carry BudgetExhausted (E-01) — never a bare null.
```

**Short-term impact.** `SimplifyOptions` becomes a small class; `default_transformations` can be removed in favour of `default_rewrite_functors` (keep as a deprecated alias for one release). **Long-term impact.** The callback model is one (T-30) across the engine; the scope/fallback interaction is unrepresentable. **Alternatives.** Keep both callback models — rejected: §19's `ExprFunction` is exactly the allocation-heavy type this header already rejected. **Risk.** Medium: `SimplifyOptions` is used by many tests. **Priority / effort:** P1 / M.

## 9. algebra/structural.hpp (150 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `Replacement` agregado (`structural.hpp:68`); `numerator`/`denominator` `Expression` (`:24,30`); `n_evaluate(Assumptions)` compat (`:153-160`).

**What it does.** Declares structural extraction and substitution: `numerator`/`denominator`, `part`/`first`/`last`/`part_path`/`length`, `substitute` (scalar, vector, guarded, and per-replacement `evaluate_at_replacements`), and `n_evaluate`. It is the workhorse that `calculus` and `solver` build on, and it is explicit that extraction outside scope returns a null `Expression`, never a magic zero.

**Concerns.** (a) `structural.hpp:29-49`: `part()` returns `Result<Expression>` for out-of-range coordinates, but `numerator`/`denominator`/`length` return null `Expression` / `long long` — three absence idioms in 20 lines. (b) `structural.hpp:62-66`: `Replacement{Expression from; Expression to;}` defaults both fields to null — a null `from` is a legal-looking value that substitutes nothing (or everything, depending on the implementation), and there is no `try_make`. (c) `structural.hpp:145-148`: `n_evaluate(..., const Assumptions&)` is documented as "Hipóteses aceitas por compatibilidade" — the parameter is not consulted. (d) `structural.hpp:91-105`: `evaluate_at_replacements` returns a `std::vector<Expression>` with null entries in place of failures — positionally aligned but with no kind, so a caller cannot tell "not substitutable" from "substituted to null". (e) `structural.hpp:1-6`: invalid coordinates "por construção" follow the `reject()` trap policy, yet `part()` itself returns `Result` — the header contradicts its own contract in the same file.

**Proposal — T-28 + E-08 / S-12 (new).** One query result, validated replacements, and no trap for invalid coordinates.

```cpp
// BEFORE — include/symmath/algebra/structural.hpp:29-37, 62-66, 145-148
SYMMATH_API Result<Expression> part(const Expression& expression, const Index& index);
struct Replacement { Expression from = Expression(); Expression to = Expression(); };
SYMMATH_API Expression n_evaluate(const Expression& expression, const Assumptions& assumptions);
// (doc: "Hipóteses aceitas por compatibilidade")
```

```cpp
// AFTER (sketch)
// T-28: QueryResult<Expression> numerator/denominator/length_query(...) — Absent vs NotInDomain
// class Replacement { static std::optional<Replacement> try_make(Expression from, Expression to); };
// evaluate_at_replacements returns std::vector<QueryResult<Expression>> (kind per position).
// n_evaluate_report(...) carries `assumptions_consulted == false` (S-12) — or drop the overload.
// E-08: part() stays Result<Expression> (good); numerator/denominator stop trapping on malformed input.
```

**Short-term impact.** `Replacement` aggregate initialisation in tests migrates to `try_make`; `n_evaluate` gains a `_report` sibling. **Long-term impact.** `substitute`'s callers (every calculus/solver gate) get validated replacements and per-position kinds instead of silent nulls. **Alternatives.** Keep null `Expression` for `numerator` — rejected: it is the T-28 problem in its purest form. **Risk.** Medium: `Replacement` is the most-used type in the solver. **Priority / effort:** P1 / M.

## 10. algebra/trigonometric.hpp (88 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `power_expand(bool allow_conditional)` intacto (`trigonometric.hpp:96`, docs `:88-93`); sem `power_expand_report`.

**What it does.** Declares trigonometric and power transformations — `trig_expand`, `trig_factor`/`trig_factor_report`, `trig_reduce`, `trig_to_exp`, `exp_to_trig`, `function_expand`, and two `power_expand` overloads. Out-of-family input returns the input unchanged (honest identity), and the header documents why only `trig_factor` gets a `_report` sibling.

**Concerns.** (a) `trigonometric.hpp:78-83`: the `power_expand(expression, bool allow_conditional = false)` overload documents that *both* branches do the same guards and that `allow_conditional` enables no conditional expansion — a parameter whose only effect is to lie about the caller's intent. (b) `trigonometric.hpp:17-19`: `power_expand(..., const Assumptions&)` and the bool overload coexist, so "with hypotheses" and "with a flag that does nothing" are two ways to ask for the same thing. (c) `trigonometric.hpp:28-33`: `trig_factor` returns the input unchanged when outside the family, but `trig_factor_report` names `InvalidArgument`/`ResourceLimit` — the pure face cannot distinguish "not factored" from "budget cut".

**Proposal — S-12 (new) + E-01 (reused).** Delete the lying flag from the new API surface and name the truncation.

```cpp
// BEFORE — include/symmath/algebra/trigonometric.hpp:74-83
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions);
SYMMATH_API Expression power_expand(const Expression& expression, bool allow_conditional = false);
// (doc: "Em ambos os casos as guardas são as mesmas ... allow_conditional não habilita expansão condicional alguma.")
```

```cpp
// AFTER (sketch)
// Keep only the Assumptions overload as the new API; the bool overload becomes a
// deprecated shim for one release, then is removed (it never meant anything).
// power_expand_report(...) returns FrontierReport with completeness (StructuralDescent on budget cut, E-01).
// trig_factor_report already does this — reuse its shape for power_expand_report.
```

**Short-term impact.** One overload deprecated; no behaviour change in the `Assumptions` face. **Long-term impact.** The header stops teaching callers that a flag can gate a conditional rule; S-12 gains a second worked example. **Alternatives.** Keep the flag "for Wolfram compatibility" — rejected: the header itself says it does nothing. **Risk.** Low. **Priority / effort:** P2 / S.

## 11. calculus/continuity.hpp (62 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `classify_from_sides` raw `Expression` (`continuity.hpp:43-45`); `ContinuityReport` 3 canais (`:47-55`). `singularities`/`residue` (`:73-113`) adjacentes.

**What it does.** Declares continuity classification at a point: `classify_from_sides` (a pure decision function over already-measured one-sided limits) and `classify_continuity_at` (measures both sides via `limit` plus `f(a)` via substitute + `n_evaluate`). The header's honesty rules are explicit: `Oscillatory` is reserved (append-only), `sin(1/x)` at 0 lands in `Undetermined` by design, and a null `value_at_point` means absent, never guessed.

**Concerns.** (a) `continuity.hpp:43-53`: `ContinuityReport` carries `LimitResult from_below` and `from_above` plus a top-level `failure` and `reason` — three overlapping failure channels, and the doc says `failure` "propaga verbatim" from the engine while `reason` is "quando houver recusa struct", so a caller must know which channel the implementation chose. (b) `continuity.hpp:28-35`: `classify_from_sides` takes raw `Expression`s for the two sides and the point value, with null meaning "sem medição" — the function cannot distinguish "limit does not exist" from "limit was not measured", which is exactly the distinction the classification needs. (c) `continuity.hpp:40-42`: `limit_value` is documented as "quando os laterais concordam com Exists (nulo caso contrário)" — but the header never says whether a `Jump` with both sides present publishes `limit_value` as null or as one side's value.

**Proposal — T-31 + T-06 (reused).** Type the three inputs as measured limit results and derive the report's failure from them.

```cpp
// BEFORE — include/symmath/calculus/continuity.hpp:28-35, 43-53
SYMMATH_API ContinuityClass classify_from_sides(const Expression& from_below_value,
                                                const Expression& from_above_value,
                                                const Expression& value_at_point);
struct ContinuityReport { ContinuityClass kind = ContinuityClass::Undetermined;
  /* ... */ FailureKind failure = FailureKind::None; const char* reason = nullptr; };
```

```cpp
// AFTER (sketch)
// enum class SideMeasurement { Measured, NotMeasured, NoLimit, Bounded };
// classify_from_sides(const LimitResult& below, const LimitResult& above, const LimitResult& at_point);
//   // null Expression no longer means two things: LimitResult.status says which.
// ContinuityReport gains GateReport proof (T-06): gates "sides agree", "f(a) exists", "values coincide".
// failure/reason are derived from the first failed gate, not chosen by the implementation.
```

**Short-term impact.** One signature change to an internal-quality pure function (it is already testable in isolation — the header says so). **Long-term impact.** The `limit`-based faces share a measurement type, and `Undetermined` becomes a derived verdict rather than a default. **Alternatives.** Keep raw `Expression` inputs — rejected: the header's own comment admits null is ambiguous. **Risk.** Low. **Priority / effort:** P1 / S.

## 12. calculus/differentiate.hpp (225 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `differentiate_with_reason` `const char**` (`differentiate.hpp:82-84`); `DerivativeVectorResult` (`:120-130`); `total_order` `long long` (`:200`).

**What it does.** Declares formal differentiation: `differentiate` (expression form, `Result` order form, mixed partials via `DiffVar`, user `RewriteTable`), `derivative_of`, `is_derivative_operator`, `derivative_orders`/`try_derivative_orders`, and the componentwise `derive_vector`/`DerivativeVectorResult` channel. It distinguishes derivative-as-expression from derivative-as-operator and records that user rules arrive as a value, never as global state.

**Concerns.** (a) `differentiate.hpp:83-87`: `differentiate_with_reason` takes a `const char** reason` out-param — the only header in the set to smuggle a refusal through a raw string pointer instead of a result struct or `FailureKind`. (b) `differentiate.hpp:107-130`: `DerivativeVectorResult` re-implements prefix + `blocked_at` + `failure` + `complete()` — the fifth copy of this shape (see §18). (c) `differentiate.hpp:186-198`: `derivative_orders` silently takes the numerator of non-`Rational` elements, and `try_derivative_orders` (:200-211) exists precisely to name what the legacy face hides — the header keeps both, so callers must know which is safe. (d) `differentiate.hpp:213-225`: `total_order` is documented to follow the trap policy for a non-`Derivative` node, while the sibling faces return `Result` — E-08. (e) `differentiate.hpp:28-35`: the header comment still says negative order "lança std::domain_error", while the `Result` overload (:92-96) returns `Error` — the comment and the code disagree.

**Proposal — T-31 + E-08 / E-02 (new/reused).** One componentwise result, one named-refusal channel, no trap.

```cpp
// BEFORE — include/symmath/calculus/differentiate.hpp:83-87, 107-130
SYMMATH_API Expression differentiate_with_reason(const Expression& expression,
                         const Expression& variable, const Assumptions& assumptions = {},
                         const char** reason = nullptr);
struct DerivativeVectorResult {
  std::vector<Expression> derivatives; std::optional<std::size_t> blocked_at;
  FailureKind failure = FailureKind::None;
  bool complete() const { return !blocked_at.has_value() && failure == FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// T-31: template <class T> struct ComponentwiseResult { std::vector<T> prefix;
//   std::optional<std::size_t> blocked_at; FailureKind failure; ComponentBlockCause cause; };
//   DerivativeVectorResult becomes a using-alias for ComponentwiseResult<Expression>.
// differentiate_with_reason -> DifferentiateResult { Expression value; FailureKind failure; const char* reason; }
//   (E-02: the const char** out-param is removed; the named refusal moves into the result.)
// total_order returns Result<long long>; the domain_error comment is deleted (E-08).
```

**Short-term impact.** `differentiate_with_reason` and `total_order` change shape; `derive_vector` keeps its name and semantics. **Long-term impact.** All five vectorised faces share one completeness definition, so a test for one tests all (X-01). **Alternatives.** Keep the out-param — rejected: it is the only `const char**` refusal channel in the set. **Risk.** Medium: `differentiate_with_reason` is called from `vector_ops` (§18). **Priority / effort:** P1 / M.

## 13. calculus/integrate.hpp (272 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `resolved()` value-only (`integrate.hpp:190`); `IteratedRange.variable` `Expression` (`:102-107`); `principal_value` bool (`:94`). `integrate_over_rectangle` (`:453`) adjacente.

**What it does.** Declares the integration surface: `integrate`, `integrate_definite`, `integrate_iterated`, the `IntegrationStatus` (9 values), `IntegrationRefusal` (typed definite-refusal causes), `IntegrateOptions`, `IteratedRange`, and `IntegrationResult`. It is the template the other calculus headers should follow: conditions are a positional `Assumptions` parameter (A3), the refusal is a typed enum with a single canonical name function, and the result carries a `ProofOrigin`.

**Concerns.** (a) `integrate.hpp:190`: `IntegrationResult::resolved()` is `!value.is_null()` — it ignores `status`, `failure` and `refusal`, so an `Unevaluated` result with a non-null value (the header's own comment at :188-190 admits this) reads as resolved. (b) `integrate.hpp:64-88`: `IntegrationStatus` has both `Unresolved` and `Unevaluated`, and both `Conditional` and `ConditionalUnchecked` — four near-synonyms whose distinction (`Conditional` = conditions generated; `ConditionalUnchecked` = convergence assumed) is only in comments. (c) `integrate.hpp:122-130`: `IntegrateOptions::principal_value` is an opt-in that changes `Divergent` to `PrincipalValueOnly` for some poles and to `Unevaluated` for transcendental lattice poles — three outcomes for one flag, documented only in a comment block. (d) `integrate.hpp:180-190`: `IntegrationResult` declares special members out of line (ROM-PAS-6) while `limit.hpp` and `solve.hpp` do the same — a good pattern, but the header gives no guidance on whether `IntegrationResult` is still an aggregate, so callers cannot know if brace-initialisation is safe.

**Proposal — T-06 + T-27 (reused/new).** Derive `resolved()` from the gates, and type the iterated range's variable.

```cpp
// BEFORE — include/symmath/calculus/integrate.hpp:185-192
SYMMATH_API bool resolved() const { return !value.is_null(); }
SYMMATH_API bool needs_conditions() const { return !conditions.empty(); }
SYMMATH_API bool unverified() const { return status == IntegrationStatus::ConditionalUnchecked; }
```

```cpp
// AFTER (sketch)
// struct IntegrationResult { /* ... */ GateReport proof;  // T-06: derivative-of-antiderivative gate, FTC gate, pole gate
//   bool resolved() const { return status == IntegrationStatus::Closed ||
//                           status == IntegrationStatus::Conditional; }  // derived, not value-only
//   bool has_value() const { return !value.is_null(); }  // the old semantics, renamed honestly
// struct IteratedRange { Variable variable; Expression lower, upper; };  // T-27
// principal_value opt-in moves into a typed enum PrincipalValuePolicy { Off, RationalPolesOnly }
//   instead of a bare bool whose three outcomes live in a comment.
```

**Short-term impact.** `resolved()` semantics change — callers relying on the old value-only reading must switch to `has_value()` (they are exactly the callers that were misled). **Long-term impact.** `IntegrationResult` becomes the reference implementation of T-06 for the rest of the calculus headers. **Alternatives.** Keep `resolved()` as-is and document — rejected: the header's own comment already documents the trap. **Risk.** Medium: `resolved()` is called from presentation code. **Priority / effort:** P1 / M.

## 14. calculus/limit.hpp (171 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `resolved()` value-only (`limit.hpp:93`); `assumptions` compat (`:125-129`); `LimitVectorResult` (`:161-172`).

**What it does.** Declares limits: `limit`, `limit_nested`, `limit_multivariate`, and the componentwise `limit_vector` / `LimitVectorResult`, with `DirectionKind`, `Direction`, `LimitPoint`, `LimitStatus`, `LimitResult`, and `LimitOptions`. The header records the known DEC-10 limitation (no lateral domain check) and that `assumptions` is accepted but not consulted by the scalar routes.

**Concerns.** (a) `limit.hpp:110-115`: `assumptions` is "aceito por compatibilidade de assinatura ... mas hoje as regras escalares de `limit()` não o consultam" — S-12, stated in the header itself. (b) `limit.hpp:83`: `LimitResult::resolved()` is `!value.is_null()`, so a `DoesNotExist` result that publishes an `Extended` value (the header comment at :73-75 says `value` may be `±∞`) reads as resolved while `status` says it does not exist. (c) `limit.hpp:148-161`: `LimitVectorResult` is the second hand-copied prefix + `blocked_at` shape. (d) `limit.hpp:130-135`: `limit_nested` takes a `std::vector<LimitPoint>` whose order matters, but `LimitPoint.variable` is a bare `Expression` — nothing in the type says the variable must be a symbol, and nothing prevents two points using the same variable (the `DuplicateRangeVariable` analogue that `integrate` learned to refuse, §13).

**Proposal — S-12 + T-31 / T-27 (new/reused).** Consult or say so; one componentwise type; a validated point list.

```cpp
// BEFORE — include/symmath/calculus/limit.hpp:79-85, 107-115
struct LimitResult { Expression value; LimitStatus status = LimitStatus::Unknown;
  /* ... */ SYMMATH_API bool resolved() const { return !value.is_null(); } };
SYMMATH_API LimitResult limit(const Expression& expression, const LimitPoint& point,
                  const Assumptions& assumptions = {}, const LimitOptions& options = {});
// (doc: "assumptions ... não o consultam")
```

```cpp
// AFTER (sketch)
// LimitResult gains GateReport proof (T-06); resolved() becomes
//   status == LimitStatus::Exists && proof.all_proven(); has_value() carries the old reading.
// LimitPoint { Variable variable; Expression target; Direction direction; } (T-27)
// limit_nested / limit_multivariate validate the point list once (duplicate variable ->
//   InvalidArgument + LimitRefusal::DuplicateVariable, E-02) instead of trusting the caller.
// assumptions_consulted flag on the _report sibling, or the parameter is dropped from the scalar face (S-12).
```

**Short-term impact.** `resolved()` and `LimitPoint` change; the DEC-10 limitation remains (it is an engine bug, not a header one) but is now visible in the proof report. **Long-term impact.** Nested/multivariate limits get the same duplicate-binding protection `integrate` already has. **Alternatives.** Keep the comment about ignored assumptions — rejected: S-12. **Risk.** Medium: `resolved()` is used by `continuity` (§11). **Priority / effort:** P1 / M.

## 15. calculus/rational_shape.hpp (143 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `verdict` default `NotARationalRatio` (`rational_shape.hpp:100`); `resolved()` só verdict (`:126`).

**What it does.** Declares `analyze_rational` (numerator/denominator and single-expression faces): horizontal/vertical asymptotes, holes, crossings, and a `RealRootCompleteness` verdict over a `RationalShapeReport`. The header's honesty discipline is strong — `m > n` is an answer ("no horizontal asymptote"), irrational roots are named as not-enumerated rather than guessed, and `RealRootCompleteness` distinguishes proven-no-roots from out-of-scope.

**Concerns.** (a) `rational_shape.hpp:55-75`: four enums (`RationalShapeVerdict`, `HorizontalAsymptoteCase`, `RealRootCompleteness`) each carry an `Unmeasured`/`Unknown` default, but `RationalShapeReport::resolved()` (:126) checks only `verdict == Analyzed` — so a report can be "resolved" while `horizontal_case == Unmeasured` and `real_root_completeness == Unknown`, i.e. resolved does not mean complete. (b) `rational_shape.hpp:90-108`: `Hole` and `RationalSingularity` are plain aggregates with no invariant (`side_above`/`side_below` may be null "se não medido" — unmeasured vs. no-side are indistinguishable, the same ambiguity as §11). (c) `rational_shape.hpp:110-126`: `RationalShapeReport` defaults `verdict` to `NotARationalRatio` — a default-constructed report claims the input was *not* a ratio, which is a positive claim, not "nothing tried yet" (E-05 in verdict form). (d) `rational_shape.hpp:137-143`: the two `analyze_rational` overloads (given numerator/denominator vs. single ratio) have no `_report` sibling, so budget exhaustion is only visible as `OutOfBudget` in the verdict — no kind, no retry hint.

**Proposal — T-06 + E-05 / E-01 (reused).** One completeness gate per field, a neutral default, a named refusal.

```cpp
// BEFORE — include/symmath/calculus/rational_shape.hpp:110-126
struct RationalShapeReport {
  RationalShapeVerdict verdict = RationalShapeVerdict::NotARationalRatio;
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;
  /* ... */
  SYMMATH_API bool resolved() const { return verdict == RationalShapeVerdict::Analyzed; }
};
```

```cpp
// AFTER (sketch)
// verdict default -> Undecided (new append-only value); OutOfBudget -> FailureKind::BudgetExhausted (E-01).
// RationalShapeReport gains GateReport proof: gates "reduced ratio", "poles enumerated",
//   "horizontal case decided", "completeness decided". resolved() requires all gates, not just verdict.
// Hole / RationalSingularity become validated constructions (T-04): side_above/below are
//   std::optional<Expression> with an explicit Unmeasured vs NoSide distinction.
```

**Short-term impact.** `resolved()` gains gates; a default-constructed report no longer claims a verdict. **Long-term impact.** The asymptote report becomes the second worked example of "resolved means complete" (with §13). **Alternatives.** Keep `NotARationalRatio` default — rejected: a default that asserts a mathematical fact is worse than `NotSupported`. **Risk.** Low. **Priority / effort:** P1 / S.

## 16. calculus/series.hpp (210 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `SeriesSumOutcome.failure=NotSupported` (`series.hpp:156`), sem `Undecided`. `series_convergence` (`:259`) adjacente.

**What it does.** Declares the series surface: `SeriesData`, `series`/`taylor`, `normal_series`, `compose_series`, `truncate_to_order`/`big_o`, `integrate_series`/`differentiate_series`, `series_coefficient`, geometric `series_sum`, `asymptotic_series`, `multivariate_series`, and `radius_of_convergence`. The header pins the exclusive-order convention (`O[x]^n` retains exponents strictly below `n`) and the DEC-32 honesty rule for infinite geometric sums.

**Concerns.** (a) `series.hpp:30-35`: `SeriesData::resolved()` requires `!expression.is_null() && failure == None`, but `SeriesData` has no `status` — a series truncated at order 0 (legitimate, failure `None`, empty) is indistinguishable from a refusal that also left `expression` null. (b) `series.hpp:136,190`: `SeriesSumOutcome` and `RadiusOfConvergenceResult` default `failure` to `NotSupported` (E-05), and `SeriesSumOutcome::resolved()` (:141) therefore requires a caller to have *already* supplied the `|r| < 1` hypothesis — a default that reads as "not implemented" when it means "hypothesis not yet supplied". (c) `series.hpp:120-131`: `integrate_series`/`differentiate_series` take `SeriesData` by value and publish absence as a null `expression` with a named `failure` — but the header does not say whether `SeriesData` on failure is a usable partial series or must be discarded. (d) `series.hpp:160-170`: `series_sum`'s doc admits a mapping where insufficient hypotheses yield `status == ConvergedConditional` *plus* `NotSupported` — a "converged" status with a failure kind, which `resolved()` then has to special-case.

**Proposal — E-05 + T-06 / E-01 (reused), T-27.** Split the status from the proof, and neutralise the defaults.

```cpp
// BEFORE — include/symmath/calculus/series.hpp:128-142
struct SeriesSumOutcome {
  Expression value;
  SeriesSumStatus status = SeriesSumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;   // motivo nominal da recusa/ausência
  Assumptions conditions;
  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// failure default -> None (E-05); SeriesSumStatus gains an explicit Undecided default.
// SeriesSumOutcome gains GateReport proof: gates "ratio decided", "hypothesis supplied or literal".
//   ConvergedConditional + NotSupported is unrepresentable: insufficient hypothesis -> status Undecided
//   + BudgetExhausted/NotProven kind (E-01), never a converged status with a failure.
// SeriesData::resolved() requires proof.all_proven() (T-06); order-0 legitimacy is a gate, not a null check.
// series() takes Variable (T-27) instead of a bare Expression.
```

**Short-term impact.** Two defaults and one `resolved()` change; `series_sum`'s insufficient-hypothesis mapping is restated. **Long-term impact.** The DEC-32 honesty rule becomes a gate, not a doc convention. **Alternatives.** Keep `NotSupported` default — rejected: it is the E-05 canonical example. **Risk.** Medium: `resolved()` is used by `sum_product`'s infinite geometric route (§17). **Priority / effort:** P1 / M.

## 17. calculus/sum_product.hpp (263 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — defaults `NotSupported` (`sum_product.hpp:400,440,470`); `proven()` só verdict+failure; `SumOutcome.value` 3 meanings (`:396-407`).

**What it does.** Declares symbolic summation and products: node constructors (`sum_node`, `product_node`, `binomial`, `harmonic_number`, `zeta`, `polygamma`), structural accessors, `evaluate_sum`/`evaluate_sum_multi`, `evaluate_product`, and `convergence_analysis`. Its contract is that an unprovable sum is *preserved* as a `Calculus::Sum` node with status `UnevaluatedPreserved`, never approximated or silently dropped.

**Concerns.** (a) `sum_product.hpp:160,200,230`: `SumOutcome`, `ProductOutcome` and `ConvergenceOutcome` all default `failure` to `NotSupported` (E-05) — and `SumOutcome::resolved()` (:167) requires `status == Evaluated`, so a default-constructed outcome is simultaneously "refused out of family" and "not supported", two different claims. (b) `sum_product.hpp:155-168`: `SumOutcome.value` is the closed form for `Evaluated`, the *node* for `UnevaluatedPreserved`, and null otherwise — one field, three meanings, and `preserved()` (:173) is the only way to tell them apart. (c) `sum_product.hpp:210-240`: `ConvergenceOutcome` carries `verdict` and `test` but no proof that the test applies; `proven()` (:237) checks only `verdict != Unknown && failure == None`, so a verdict produced by a test whose hypotheses were not supplied reads as proven. (d) `sum_product.hpp:95-130`: the accessors (`sum_term`, `sum_index`, ...) return null `Expression` for a malformed node — T-28 again, in a second file.

**Proposal — T-05 + T-06 / E-05 (reused).** Make the value a variant and the verdict a gate report.

```cpp
// BEFORE — include/symmath/calculus/sum_product.hpp:155-175
struct SumOutcome {
  Expression value;        // Evaluated: forma fechada; UnevaluatedPreserved: nó Sum; senão nulo
  SumStatus status = SumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;
  Assumptions conditions;
  SYMMATH_API bool resolved() const { return status == SumStatus::Evaluated && failure == FailureKind::None && !value.is_null(); }
  SYMMATH_API bool preserved() const { return status == SumStatus::UnevaluatedPreserved && !value.is_null(); }
};
```

```cpp
// AFTER (sketch)
// struct SumOutcome { std::variant<ClosedForm, PreservedNode, std::monostate> value;  // T-05
//   SumStatus status; GateReport proof; FailureKind failure = FailureKind::None; };  // E-05
// ConvergenceOutcome gains GateReport proof naming the test and its hypotheses (T-06 / P-03);
//   proven() becomes proof.all_proven(), so a verdict without its test's premises is not "proven".
// Accessors return QueryResult<Expression> (T-28) instead of null.
```

**Short-term impact.** `SumOutcome.value` becomes a variant; callers that read it as a bare `Expression` migrate to `closed_form()` / `preserved_node()`. **Long-term impact.** "Preserved" stops being a value that looks like a result — the T-05 publish pipeline applies to sums. **Alternatives.** Keep the overloaded `value` field — rejected: it is the exact shape that produced the `preserved()` workaround. **Risk.** Medium: `evaluate_sum` is called from `series` and `solver`. **Priority / effort:** P1 / M.

## 18. calculus/vector_ops.hpp (295 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `GradientResult`/`JacobianResult` prefix+blocked (`vector_ops.hpp:56-118`); `classify_critical_point` `reject()` (`:280`); `reason` sempre nullptr (`:274-278`).

**What it does.** Declares multivariable calculus over `linalg`'s `Matrix`/`Vector`: `gradient`, `jacobian`, `hessian` (with `HessianCertainty`), `divergence`, `curl`, `scalar_curl_2d`, and `classify_critical_point` (with `CriticalPointClass`). The header records the Schwarz-symmetry discipline: `hessian` publishes `VerifiedSymmetric` only under proof, otherwise `ReportedUnverified` with the mixed partials presented, never silently symmetrised.

**Concerns.** (a) `vector_ops.hpp:56-84, 96-118, 148-168, 190-205`: `GradientResult`, `JacobianResult`, `HessianResult` and `VectorFieldOutcome` each hand-copy prefix + `blocked_at`/`blocked_row` + `FailureKind` + `const char* reason` + `ComponentBlockCause` — the fifth copy of the componentwise shape (§12). (b) `vector_ops.hpp:78,115,202`: each `complete()`/`ok()` definition differs slightly (`JacobianResult` checks `blocked_row`, `VectorFieldOutcome` checks `!value.empty()`), so "complete" is not a shared concept. (c) `vector_ops.hpp:266-295`: `classify_critical_point` is documented to call `reject()` for a dimension mismatch — E-08 — while every sibling returns a result struct with a named refusal. (d) `vector_ops.hpp:236-247`: `CriticalPointReport.reason` is documented as "canal TIPADO (regra 4 da matriz): permanece nullptr" — a typed channel that is permanently null, so the report has no named refusal at all.

**Proposal — T-31 + E-08 / T-06 (new/reused).** One componentwise result, a real refusal channel, and a gate report for the critical-point decision.

```cpp
// BEFORE — include/symmath/calculus/vector_ops.hpp:56-84, 266-295
struct GradientResult {
  std::vector<Expression> components; std::optional<std::size_t> blocked_at;
  FailureKind failure = FailureKind::None; const char* reason = nullptr;
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;
  SYMMATH_API bool complete() const { return !blocked_at.has_value() && failure == FailureKind::None; }
};
SYMMATH_API CriticalPointReport classify_critical_point(const Expression& f, const Vector& point,
                                                        const std::initializer_list<DiffVar>& vars);
// (doc: divergência é entrada inválida (reject() nomeado, política dot/matmul — sem literal))
```

```cpp
// AFTER (sketch)
// GradientResult / JacobianResult / HessianResult / VectorFieldOutcome become aliases over
//   ComponentwiseResult<Expression> (T-31) with one shared complete() definition.
// classify_critical_point returns CriticalPointReport (it already does) and stops calling
//   reject(): dimension mismatch -> FailureKind::InvalidArgument + CriticalPointRefusal::DimensionMismatch (E-02, E-08).
// CriticalPointReport gains GateReport proof (T-06): gates "gradient zero proven", "leading minors decided".
//   reason is replaced by the typed refusal; `klass == Unverified` is then derived from the proof.
```

**Short-term impact.** Three result structs become aliases; `classify_critical_point` stops aborting on a bad dimension. **Long-term impact.** The componentwise completeness definition is tested once (X-01) and reused by §12/§14. **Alternatives.** Keep per-face `complete()` definitions — rejected: they already disagree. **Risk.** Medium: `GradientResult`/`JacobianResult` are used by `ode_families`. **Priority / effort:** P1 / M.

## 19. engine/composition.hpp (353 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `std::function` aliases (`composition.hpp:31-40`); `CompositionOutcome.failed()` (`:174`).

**What it does.** Declares functional composition over the AST: `ExprFunction`/`ExpressionPredicate`/`ExprBinary`/`ExprMultiFunction` aliases, `map_terms`/`map_at_levels`, `compose`/`compose_functions`, `nest`/`nest_list`/`nest_while`, `fold_left`, `fixed_point`, `select_subexpressions`, `map_thread`, `map_list`/`map_term`/`apply_fn`, and the `CompositionOutcome` report channel for the iterative routes. Pure faces keep their historical trap/absence behaviour; `_report` siblings name the stopping reason.

**Concerns.** (a) `composition.hpp:31-39`: all four callback types are `std::function<...>` aliases — the allocation-heavy model that `algebra/simplify.hpp` (:53-60) deliberately replaced with a function-pointer + context. The engine, which is the heaviest user of callbacks, still uses the model this header's neighbour rejected. (b) `composition.hpp:160-175`: `CompositionOutcome` carries `converged` *and* `failure`, with `failed() = !converged || is_failure(failure)` — the header's own comment (:156-159) explains that `None` does not mean success here, unlike `FrontierReport`. Two outcome conventions in one header, and callers must remember which one they are reading. (c) `composition.hpp:90-100`: `nest_while` is documented as having "Sem teto próprio além do orçamento padrão" — the cap is implicit, so a runaway predicate has no header-visible budget (T-12). (d) `composition.hpp:200-353`: the `_report` half of the header uses `bool` + out-params (`try_map_thread`, `try_map_list`, `try_apply_fn` — :200-260) while the iterative half uses `CompositionOutcome` — two report shapes for one module.

**Proposal — T-30 + T-12 (new/reused), E-03.** One callback model, one budget, one outcome.

```cpp
// BEFORE — include/symmath/engine/composition.hpp:31-39, 160-175
SYMMATH_API using ExprFunction = std::function<Expression(const Expression&)>;
SYMMATH_API using ExpressionPredicate = std::function<bool(const Expression&)>;
struct CompositionOutcome {
  Expression expression; bool converged = false; long long steps_used = 0;
  FailureKind failure = FailureKind::None; const char* reason = nullptr;
  SYMMATH_API bool failed() const { return !converged || is_failure(failure); }
};
```

```cpp
// AFTER (sketch)
// T-30: template <class Sig> struct Callback { Ret (*)(Args..., void*) fn; void* ctx; };  // generalises RewriteFunctor
//   ExprFunction / ExpressionPredicate / ExprBinary / ExprMultiFunction become Callback aliases;
//   std::function adapters remain only at the boundary for user lambdas.
// CompositionOutcome gains ResourceBudget budget (T-12) and a single success predicate:
//   bool succeeded() const { return converged && failure == FailureKind::None; }  // failed() stays for compatibility
// The try_* bool + out-param faces become CompositionOutcome / AttemptResult (E-03) siblings.
```

**Short-term impact.** Callback types change representation; `std::function` adapters keep lambdas working. **Long-term impact.** The engine's callback cost is the same as `simplify`'s, and "did it stop because it converged, because of the budget, or because of a failure" is one question with one answer. **Alternatives.** Keep `std::function` — rejected: `simplify.hpp` already measured the cost and replaced it. **Risk.** Medium: user lambdas need the adapter; embedded builds benefit most. **Priority / effort:** P2 / L.

## 20. engine/definitions.hpp (201 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `RewriteOptions` 32/1024 (`definitions.hpp:146-154`); `RewriteOutcome.expression` bare (`:159-164`).

**What it does.** Declares definition tables and directed rewriting: `rule_immediate`/`rule_delayed`, the immutable `RewriteTable` (`with_rule`, `rules_for`), `RewriteOptions`, `RewriteOutcome`, and `rewrite` (three overloads). The header documents the origin-sensitive dispatch contract (User vs Generated identifiers never cross) and the shared namespace for symbols and functions.

**Concerns.** (a) `definitions.hpp:60-77`: `RewriteTable` is a class with private `entries_` — the one genuinely invariant-guarded type in the engine — but `with_rule` takes a `RewriteRule` whose `right` is a raw `std::function<Expression(const MatchResult&)>` (:60-77 of `patterns.hpp`), so a rule can be built with a null builder and only fail at rewrite time. (b) `definitions.hpp:144-157`: `RewriteOptions` uses `max_iterations = 32` and `max_nodes = 1024` as bare literals, duplicating `ResourceLimits` defaults (§21) without referencing them — two budget dialects for the same engine. (c) `definitions.hpp:160-170`: `RewriteOutcome` carries `applied` (RuleIds) plus `stabilized` and `failure`, with the D14 precedence rule ("quando failed(), apenas failure é significativo") in a comment — a caller who reads `expression` first gets the echo of the input, by design, with no type-level protection. (d) `definitions.hpp:30-37`: `EvaluationStrategy` has no `*_name()` function, unlike every other enum in the engine — the diagnostic-name discipline is not uniform (C-10).

**Proposal — T-04 + T-12 / T-30 (reused/new).** Validate rules at table construction; one budget type.

```cpp
// BEFORE — include/symmath/engine/definitions.hpp:144-170
struct RewriteOptions {
  EvaluationStrategy strategy = EvaluationStrategy::Sequential;
  long long max_iterations = 32; std::size_t max_nodes = 1024;
  bool stop_on_first_match = false; std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;
};
struct RewriteOutcome {
  Expression expression; std::vector<RuleId> applied; long long iterations = 0;
  bool stabilized = false; FailureKind failure = FailureKind::None;
  SYMMATH_API bool failed() const { return is_failure(failure); }
};
```

```cpp
// AFTER (sketch)
// RewriteTable::with_rule validates the rule (non-null builder, non-empty pattern) and returns
//   std::optional<RewriteTable> — an invalid rule is a refusal at construction, not at rewrite time (T-04).
// RewriteOptions embeds ResourceLimits (T-12) instead of re-declaring max_iterations/max_nodes.
// RewriteOutcome.expression becomes std::optional<Expression> (present iff !failed()) — the D14
//   echo rule becomes structural (T-05). evaluation_strategy_name() added (C-10).
```

**Short-term impact.** `with_rule` and `RewriteOutcome.expression` change shape; `rewrite` overloads stay. **Long-term impact.** Definition tables become the second validated-table example (with §22's `Pattern`). **Alternatives.** Keep `RewriteOutcome.expression` as a bare `Expression` — rejected: the D14 echo is a documented trap. **Risk.** Medium: `rewrite` is used by `differentiate` and `patterns`. **Priority / effort:** P1 / M.

## 21. engine/limits.hpp (92 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `ResourceLimits` `0`=off (`limits.hpp:37-46`); global `default_limits`/`set_default_limits` (`:83-90`).

**What it does.** Declares `ResourceLimits` (recursion depth, iterations, node cap, time budget, memory budget), the `LimitExceeded` enum with its name function, `over_memory_estimate`, and the global `default_limits()` / `set_default_limits()` accessors. It is the one header that centralises budgets, and it documents the memory-budget rationale (256 KB default, footprint safety factor 2) in detail.

**Concerns.** (a) `limits.hpp:83-90`: `default_limits()` / `set_default_limits()` are global mutable configuration in an otherwise pure library — the header admits the single-thread contract, but no other header's `ResourceLimits` default refers to this global, so "the default" is a fiction that only `default_limits()` itself honours. (b) `limits.hpp:31-46`: `ResourceLimits` uses `0` for "no time budget" and for "no memory budget" ("desligamento EXPLÍCITO") — the same sentinel meaning two different things in one struct, and `iterations`/`recursion_depth` have no "off" value at all. (c) `limits.hpp:55-70`: `exceeds()` / `exceeds_memory()` / `exceeds_memory_estimate()` are three predicates with three different units; a caller must know which one the engine under it uses. (d) `limits.hpp:72-80`: `LimitExceeded` has five values but no `FailureKind` mapping in the header — the caller must translate `NodeBudget` → `ResourceLimit` by hand, and nothing says whether it should be `BudgetExhausted` (E-01) once that exists.

**Proposal — T-12 (reused) + S-12.** Threaded budgets only, one sentinel discipline, one mapping.

```cpp
// BEFORE — include/symmath/engine/limits.hpp:31-46, 83-90
struct ResourceLimits {
  long long recursion_depth = 256; long long iterations = 32;
  std::size_t max_nodes = 1024; std::chrono::milliseconds time_budget{0};  // 0 => sem limite temporal
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;
};
SYMMATH_API ResourceLimits default_limits();
SYMMATH_API void set_default_limits(const ResourceLimits& limits);
```

```cpp
// AFTER (sketch)
// ResourceLimits uses std::optional<...> for every cap: nullopt = uncapped, value = cap.
//   The "0 means off" convention is deleted; exceeds() becomes one method over a BudgetCheck result.
// default_limits()/set_default_limits() are deprecated in favour of threading ResourceLimits
//   through options structs (the A3 convention already used by solve/integrate/limit).
// LimitExceeded gains FailureKind limit_exceeded_kind(LimitExceeded) -> BudgetExhausted (E-01), one mapping.
```

**Short-term impact.** `ResourceLimits` becomes optional-cap based; every options struct that embeds it is affected but none changes semantics. **Long-term impact.** The global mutable state (the set's only one) is removed, and every budget in the library speaks one language. **Alternatives.** Keep the global — rejected: it is the only global in the set and no other header uses it. **Risk.** Medium: `ResourceLimits` is embedded everywhere. **Priority / effort:** P1 / M.

## 22. engine/patterns.hpp (378 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `Pattern` agregado (`patterns.hpp:63-74`). Só `match_q` deprecated (`:331`) — sub-item, não T-29.

**What it does.** Declares patterns and matching: `PatternKind` (12 kinds), `Pattern` (a public aggregate), the pattern factories (`any`, `of_type`, `variable`, `conditional`, `alternative`, `optional`, `sequence*`, `literal`, `named`, `except`, `repeated`), `pattern_equal`/`pattern_equality`, `MatchResult`, `match`/`match_with_bindings`/`match_q`, and the rewriting faces `replace_all`/`replace_part`/`replace_at_levels`/`apply_at_levels`.

**Concerns.** (a) `patterns.hpp:44-60`: `Pattern` is a public aggregate with 11 fields, of which any given kind uses only 2-3 (`target` for `OfType`, `name` for `Variable`, `parts` for `Alternative`, `test` for `Conditional`...). Nothing prevents `Pattern{PatternKind::Any, target=..., name=..., test=...}` — a nonsense pattern whose meaning is "whatever the matcher happens to read first". The factories are the only safe constructors, but the struct does not enforce that. (b) `patterns.hpp:201-225`: `pattern_equal` ignores predicates and is documented as *not* suitable for cache keys, while `pattern_equality` returns a tri-state — the header keeps both, so callers must know which one is safe for deduplication. (c) `patterns.hpp:270-290`: `MatchResult` stores bindings as `std::vector<std::pair<Identifier, Expression>>` and `bound()` returns `std::optional<Expression>` — a duplicate binding name returns the first match, with no detection of the duplicate. (d) `patterns.hpp:320-345`: `replace_all` returns a bare `Expression` (last observed form) with no stopping reason, while `replace_part` returns `Result` — the rewriting faces are inconsistent about whether they can refuse.

**Proposal — T-29 (new) + T-28 / T-30 (reused).** Make `Pattern` a factory-only kind-variant value.

```cpp
// BEFORE — include/symmath/engine/patterns.hpp:44-60
struct Pattern {
  PatternKind kind = PatternKind::Any;
  NodeIdentity target = identity_of(NumericNodeType::Rational);
  Identifier name; std::vector<Pattern> parts; PatternTest test;
  Identifier predicate_id; Expression fallback;
  long long min_count = 0; long long max_count = -1; bool longest = true;
};
```

```cpp
// AFTER (sketch)
// T-29: class Pattern { private: struct Any {}; struct OfType { NodeIdentity target; };
//     struct Variable { Identifier name; } /* ... one variant per PatternKind ... */;
//     std::variant<Any, OfType, Variable, Conditional, ...> data_; };
//   Only the factories construct Patterns; fields are private accessors (kind(), target(), ...).
// pattern_equal is removed in favour of pattern_equality() (tri-state, T-28 for the verdict).
// MatchResult::bind detects a duplicate name and reports it instead of silently keeping the first.
// replace_all gains a _report sibling returning CompositionOutcome (E-03).
```

**Short-term impact.** Every direct aggregate construction of `Pattern` migrates to a factory (the header already recommends factories). **Long-term impact.** Nonsense patterns are unrepresentable, and `pattern_equality` is the single comparison. **Alternatives.** Keep the aggregate, document the fields — rejected: the aggregate *is* the bug; the factories already exist. **Risk.** High: `Pattern` is the engine's core type. **Priority / effort:** P1 / L.

## 23. engine/rules.hpp (240 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `RuleFunction` `std::function` (`rules.hpp:56`); `TransformOptions` 32/1024 (`:158-166`).

**What it does.** Declares the rule engine: `TransformContext`, `RuleResult`, `RuleFunction`, `Rule`, the immutable `RuleSet` (`with_rule`, `operator|`/`union_of`, `transformation_rules`), preset rule sets (`algebraic_rules`, `polynomial_rules`, ...), `TransformOptions`, `StopReason`, `TransformResult`, and `transform` (three overloads). The header's key distinction is "not applied" vs "applied with identical result" — `RuleResult.applied` — which drives cycle detection and fixed-point detection.

**Concerns.** (a) `rules.hpp:55-60`: `RuleFunction` is a `std::function<RuleResult(const Expression&, const TransformContext&)>` — the third callback model in the engine (after `ExprFunction` §19 and `RewriteFunctor` §8). (b) `rules.hpp:160-185`: `TransformOptions` re-declares `max_iterations = 32` and `max_nodes = 1024`, duplicating `RewriteOptions` (§20) and `ResourceLimits` (§21) — three budget dialects for one engine. (c) `rules.hpp:190-210`: `TransformResult` carries `stop_reason` and `failure` with the D14 precedence rule ("quando `failure != None`, apenas ele é significativo") in a comment; `converged()` (:203) checks both, but `failed()` (:208) checks only `failure` — so a `CycleDetected` stop with `failure == None` reads as "not failed" and "not converged", with the reason in a field callers must know to read. (d) `rules.hpp:70-85`: `Rule` is a public aggregate `{RuleId id; RuleFunction apply;}` — a rule with a null `apply` is constructible and only fails at transform time.

**Proposal — T-30 + T-12 (new/reused), T-05.** One callback, one budget, one outcome.

```cpp
// BEFORE — include/symmath/engine/rules.hpp:55-60, 160-185, 190-210
SYMMATH_API using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;
struct TransformOptions { long long max_iterations = 32; std::size_t max_nodes = 1024;
  bool cycle_detection = true; std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes; };
struct TransformResult {
  Expression expression; long long iterations = 0; std::size_t nodes = 0;
  StopReason stop_reason = StopReason::NoRules; FailureKind failure = FailureKind::None;
  std::vector<RuleId> applied;
  SYMMATH_API bool converged() const { return !is_failure(failure) && stop_reason == StopReason::FixedPoint; }
  SYMMATH_API bool failed() const { return is_failure(failure); }
};
```

```cpp
// AFTER (sketch)
// T-30: RuleFunction becomes Callback<RuleResult, const Expression&, const TransformContext&>.
// TransformOptions embeds ResourceLimits (T-12) — max_iterations/max_nodes stop being literals.
// TransformResult.expression becomes std::optional<Expression> (present iff stop_reason is a success
//   kind and failure == None) — the D14 precedence becomes structural (T-05).
// Rule gains a factory: static std::optional<Rule> try_make(RuleId, Callback) — null apply refused at construction.
```

**Short-term impact.** `Rule`/`TransformOptions`/`TransformResult` change shape; `transform` overloads stay. **Long-term impact.** The rule engine shares the callback and budget types with `definitions` (§20) and `composition` (§19). **Alternatives.** Keep `std::function` — rejected: same argument as §19. **Risk.** Medium: `RuleSet` is used by `differentiate`'s user-rule route. **Priority / effort:** P1 / M.

## 24. engine/status.hpp (148 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `operation_name` (`status.hpp:139`); sem `OperationFamily`/provenance.

**What it does.** Declares the build-diagnostic catalogue: the `Operation` enum (about 80 public operations), `symmath_version()`, `is_debug_stub_build()`, `declared_operations()`, `operation_name()`, and `operation_is_stub()`. The header's claim is that the catalogue is the single source of truth for "what operations exist" and whether each is a real implementation or a stub.

**Concerns.** (a) `status.hpp:10-137`: `Operation` is a hand-maintained enum of ~80 values with no completeness check against the headers — §51 shows the umbrella omits 14 headers, and nothing in this file would notice. `declared_operations()` returning "all operations" is an assertion, not a measurement. (b) `status.hpp:140-148`: `operation_name()` returns `"?"` for an out-of-range value — the C-10 inconsistency: other headers return `"unknown"`, `"undetermined"` or a real value on fall-through. (c) `status.hpp:25-137`: the enum groups operations by family in comments, but the grouping is presentational only — there is no `OperationFamily` type, so a caller cannot ask "all algebra operations" without duplicating the list. (d) `status.hpp:145-148`: `operation_is_stub()` is documented as "true somente para operações medidas sem resolução real" — measured *when*? The header gives no provenance or date, so a stub that became real is a stale fact with no invalidation path.

**Proposal — S-13 + C-10 (new).** Make the catalogue measurable.

```cpp
// BEFORE — include/symmath/engine/status.hpp:140-148
SYMMATH_API std::vector<Operation> declared_operations();
SYMMATH_API const char* operation_name(Operation operation);  // diagnostico / relatorio
SYMMATH_API bool operation_is_stub(Operation operation);
```

```cpp
// AFTER (sketch)
// S-13: Operation gains a compile-time count check — static_assert(declared_operations().size() == kOperationCount)
//   in a contract test (X-09) that enumerates the headers, so adding a public face without a catalogue
//   entry fails the build. operation_name() uses the C-10 out-of-range literal ("unknown_operation").
// OperationFamily enum added; Operation gains family() — the comment grouping becomes a type.
// operation_is_stub() gains a provenance field (OperationStatus { Implemented, Stub, Unmeasured }) instead of a bool.
```

**Short-term impact.** One contract test plus a `family()` accessor. **Long-term impact.** The catalogue becomes a checkable manifest (S-13) instead of a claim. **Alternatives.** Keep the enum, trust the maintainer — rejected: §51 is evidence it already drifted. **Risk.** Low. **Priority / effort:** P2 / S.

## 25. engine/traversal.hpp (47 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `LevelSpec.depth=-1` (`traversal.hpp:13-17`); `level_spec_equal` intacto.

**What it does.** Declares `LevelSpec` — the shared "where to apply" value used by `map_at_levels`, `replace_at_levels`, `apply_at_levels` and `rewrite` — plus the `every_level()` / `including_root()` / `at_depth()` / `first_level()` factories and `level_spec_equal`. The header's point is that the level notion is one shared value, not per-module.

**Concerns.** (a) `traversal.hpp:13-17`: `LevelSpec{long long depth = -1; bool include_self = false;}` uses `-1` as the "all levels" sentinel (the Wolfram `Infinity`), and `include_self` is redundant for `depth == 0` (the `at_depth` factory sets it to `depth == 0`). A `LevelSpec{-1, true}` and a `LevelSpec{0, true}` are different values with overlapping meaning, and a caller can construct `LevelSpec{-2, ...}` with no validation. (b) `traversal.hpp:36-45`: `level_spec_equal` exists because `LevelSpec` has no `operator==` — a small but telling sign that the type is a data bag, not a value with an identity. (c) `traversal.hpp:1-12`: the header is the only one in the set with no `FailureKind`/`Result` import — correct for a pure value, but it also means there is no `try_at_depth` for a negative depth, so the sentinel's legality is enforced only by convention.

**Proposal — T-04 (reused) + C-10.** Make `LevelSpec` a validated value.

```cpp
// BEFORE — include/symmath/engine/traversal.hpp:13-17, 36-45
struct LevelSpec {
  long long depth = -1;          // -1 representa "todos os niveis" (Infinity do Wolfram)
  bool include_self = false;     // nivel 0 (o proprio no)
};
SYMMATH_API bool level_spec_equal(const LevelSpec& left, const LevelSpec& right);
```

```cpp
// AFTER (sketch)
// class LevelSpec { enum class Scope { All, Exact }; Scope scope; long long depth; bool include_self;
//   static LevelSpec all(bool include_root); static std::optional<LevelSpec> try_exact(long long depth);
//   // depth < 0 rejected at construction; include_self derived for Exact(0) — the factories remain.
//   bool operator==(const LevelSpec&) const; bool operator<(const LevelSpec&) const; };  // level_spec_equal removed
// The -1 sentinel is deleted; `all()` is the only way to say "every level".
```

**Short-term impact.** `LevelSpec` becomes a class with two factories; `level_spec_equal` callers switch to `==`. **Long-term impact.** The level notion is a value with an identity, usable as a map key (T-03). **Alternatives.** Keep the aggregate — rejected: the `-1` sentinel and the redundant flag are exactly the shape T-04 exists to remove. **Risk.** Low: 47 LOC, four factories. **Priority / effort:** P2 / S.

## 26. inequalities/analysis.hpp (97 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `RelationWitness` `exact`+`double` (`analysis.hpp:70-78`); `sign_of` bare `Sign` (`:46`).

**What it does.** Declares sign analysis and instantiation verification: the `Sign` lattice (`Negative` … `Unknown`), `sign_implies`, `sign_of`, the tri-state `RelationVerdict`, `RelationWitness`, `verify_relation`, and `verify_constraint`. The header's central rule is that `Unknown` means "the system could not determine the sign", never that the expression is mathematically indeterminate.

**Concerns.** (a) `analysis.hpp:55-78`: `RelationWitness` carries `verdict`, `exact`, `lhs`/`rhs` (doubles) and a `const char* reason` — a mixed exact/approximate decision record where `lhs`/`rhs` are "só significativos quando !exact" and the `exact` flag is the only thing separating a rational proof from a `double` sample. A caller that reads `lhs`/`rhs` without checking `exact` gets a plausible-looking number with no proof. (b) `analysis.hpp:30-45`: `sign_of` returns a bare `Sign`, so a caller that needs to know *why* a sign is `Unknown` (budget, complex domain, missing hypothesis) must re-run the analysis or guess. (c) `analysis.hpp:22-29`: `sign_implies` is documented as a lattice relation, but `Sign` is a bare enum with no `operator<` or partial-order type — the lattice lives in a comment and a function.

**Proposal — P-03 + T-06 (reused).** Make the witness proof-carrying and the sign lattice a type.

```cpp
// BEFORE — include/symmath/inequalities/analysis.hpp:55-78
struct RelationWitness {
  RelationVerdict verdict = RelationVerdict::Undecided;
  bool exact = false;
  double lhs = 0.0; double rhs = 0.0;
  const char* reason = nullptr;
};
SYMMATH_API Sign sign_of(const Expression& expression, const Assumptions& hypotheses = {});
```

```cpp
// AFTER (sketch)
// struct RelationWitness { RelationVerdict verdict; std::variant<Rational, Approx> lhs, rhs; GateReport proof; };
//   // `exact` is derived from the variant, not a separate bool; a double witness carries its error bound.
// class SignVerdict { Sign sign; GateReport proof; };  // P-03: sign_of returns SignVerdict; sign_of() stays as a projection.
// Sign gains a partial-order type: struct SignOrder { bool implies(Sign, Sign) const; }  (sign_implies becomes a method).
```

**Short-term impact.** `RelationWitness` and `sign_of` change shape; the bare-`Sign` projection keeps existing callers working. **Long-term impact.** Sign proofs become consumable by `transformations.hpp` (§29) without re-derivation. **Alternatives.** Keep the `exact` bool — rejected: it is the proof-as-bool pattern in miniature. **Risk.** Low. **Priority / effort:** P1 / S.

## 27. inequalities/inequality.hpp (159 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `relation_reverse`/`_negate` out-of-enum → `Equal` (`inequality.hpp:67,75`); `make_constraint` sem validação (`:138-142`).

**What it does.** Declares the typed inequality face: the closed `Relation` enum (six relations), `relation_symbol`/`relation_to_expression`/`relation_from_expression`, `relation_is_strict`/`relation_reverse`/`relation_negate`, `InequalityConstraint`, `InequalitySystem` (a flat list under one `LogicalOperator`), and the AST conversions `system_from_expression`/`system_to_expression`. The header records the decision that the AST relational node is the single truth and `Relation` is only the typed face over it.

**Concerns.** (a) `inequality.hpp:95-112`: `relation_reverse` and `relation_negate` document "Valor fora do enumerador devolve Equal" — an out-of-enum value silently becomes `Equal`, the most dangerous possible default (it asserts a mathematical fact). `relation_symbol` returns `"?"` and `relation_to_expression` returns `nullopt` for the same input — three different out-of-range behaviours in one header (C-10). (b) `inequality.hpp:125-142`: `InequalityConstraint` is a public aggregate whose validity is checked by a separate `is_valid_constraint` function, and `make_constraint` (:138-142) is documented as "Não valida os lados: quem consome deve checar". (c) `inequality.hpp:145-159`: `InequalitySystem` represents only one operator level — a single constraint is forced to `And` — and `system_to_expression` returns `nullopt` for an empty system or any invalid constraint, with no way to tell which.

**Proposal — T-04 + C-10 (new).** Validate the constraint at construction and make the relation tables total.

```cpp
// BEFORE — include/symmath/inequalities/inequality.hpp:95-112, 125-142
SYMMATH_API Relation relation_reverse(Relation relation);   // doc: "Valor fora do enumerador devolve Equal."
SYMMATH_API Relation relation_negate(Relation relation);    // doc: "Valor fora do enumerador devolve Equal."
struct InequalityConstraint { Expression lhs; Relation relation = Relation::Equal; Expression rhs; };
SYMMATH_API InequalityConstraint make_constraint(const Expression& lhs, Relation relation, const Expression& rhs);
// (doc: "Não valida os lados: quem consome deve checar is_valid_constraint.")
```

```cpp
// AFTER (sketch)
// class InequalityConstraint { static std::optional<InequalityConstraint> try_make(Expression, Relation, Expression);
//                              const Expression& lhs() const; /* ... */ };  // T-04: null sides refused at construction
// relation_reverse / relation_negate return std::optional<Relation> (nullopt = out of enum) — or take a
//   std::span<Relation> table indexed by enum value with a static_assert on completeness (C-10).
// InequalitySystem gains a validated factory; system_to_expression returns QueryResult (T-28) naming which constraint is invalid.
```

**Short-term impact.** `make_constraint` becomes `try_make`; `relation_reverse`/`relation_negate` gain an absence channel. **Long-term impact.** The typed face is a real face — callers stop re-validating constraints in every transformation (§29). **Alternatives.** Keep the `Equal` fall-through — rejected: it is a proof forgery by default branch (P-01). **Risk.** Low. **Priority / effort:** P1 / S.

## 28. inequalities/inequality_solve.hpp (76 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `resolved()` só `failure==None` (`inequality_solve.hpp:53`); `empty_proven` bool (`:45`).

**What it does.** Declares exact univariate inequality solving: `reduce_inequality` (one atomic relation) and `reduce_inequality_system` (conjunction by intersection), returning `InequalityReductionResult` with disjunctive `pieces`, a `proven_empty` flag, `FailureKind` and a `reason` literal. The header documents the method (rational form via `together` without simplify, exact critical boundaries via `solve` + rootness proof, Sturm isolation for irrationals, exact sampling from certificates).

**Concerns.** (a) `inequality_solve.hpp:40-53`: `InequalityReductionResult.resolved()` is `failure == None` — it ignores `reason` and `pieces`, so a successful result with empty `pieces` and `proven_empty == false` (a partial partition) reads as resolved. (b) `inequality_solve.hpp:45-48`: `empty_proven` is a bare bool alongside `pieces` and `failure` — three fields that must be read together, with no type-level distinction between "proven empty" and "no pieces because the partition was incomplete". (c) `inequality_solve.hpp:55-76`: `reduce_inequality` refuses `==` and `!=` by contract, but the header does not say whether those refusals are `InvalidArgument` or `NotSupported` — the caller must invent the kind (E-01/E-02). (d) `inequality_solve.hpp:1-20`: the header is only 76 lines and documents a substantial engine; the absence taxonomy ("frontier not certifiable" vs "out of family" vs "budget") lives entirely in `reason` literals.

**Proposal — T-05 + E-02 / E-01 (reused).** Make the result a publish-or-refuse value with a typed refusal.

```cpp
// BEFORE — include/symmath/inequalities/inequality_solve.hpp:40-53
struct InequalityReductionResult {
  std::vector<Expression> pieces;
  bool empty_proven = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  SYMMATH_API bool resolved() const { return failure == FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// enum class InequalityRefusal { None, RelationNotAnInequality, OutsideRationalFamily,
//                                FrontierNotCertifiable, BudgetExhausted };
// struct InequalityReductionResult {
//   std::variant<std::vector<Expression>, ProvenEmpty> outcome;   // T-05: empty-proof is a value, not a bool
//   InequalityRefusal refusal = InequalityRefusal::None; FailureKind failure; GateReport proof; };
// resolved() requires outcome present && proof.all_proven(); == / != refusals are InvalidArgument with a typed refusal.
```

**Short-term impact.** `empty_proven` becomes a variant case; `reason` is replaced by the typed refusal. **Long-term impact.** "Proven empty" stops being a bool that can be set independently of the partition. **Alternatives.** Keep the bool — rejected: §28's own doc distinguishes "proved empty" from "not decided", which a bool cannot. **Risk.** Low. **Priority / effort:** P1 / S.

## 29. inequalities/transformations.hpp (172 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `RuleOutcome` string literals (`transformations.hpp:18-28`); `ok()` só failure (`:35`).

**What it does.** Declares inequality transformation rules with verifiable preconditions: `transitive_chain`, `add_both_sides`, `multiply_both_sides`/`divide_both_sides`, `combine_additive`/`combine_multiplicative`, `normalize_linear`, `power_odd_exponent`/`power_even_exponent`, `reciprocal_transform`, `exp_monotone`, and `absolute_value_expansion`, all returning `RuleOutcome` (result system, sufficient conditions, rule literal, sign basis, failure).

**Concerns.** (a) `transformations.hpp:14-35`: `RuleOutcome` carries `result`, `conditions`, `rule`, `sign_basis`, `failure`, `reason` — three `const char*` diagnostic strings (`rule`, `sign_basis`, `reason`) whose values are presentation literals, and a `result` that "ecoa a entrada RECEBIDA" on failure (the D14 echo, in a comment). (b) `transformations.hpp:85-95`: `combine_multiplicative` requires `NonNegative` on the smaller extremes and refuses with `"sign_premise_missing"` — but the header does not say whether the refusal also publishes a *partial* condition set, so a caller cannot retry with a hypothesis. (c) `transformations.hpp:127-138`: `reciprocal_transform` requires `Positive` on both sides for non-equality relations but only non-zero for equality — a precondition split that lives in a comment, not in the type. (d) `transformations.hpp:21-28`: `sign_basis` is a `const char*` whose values ("divisor_positivo", "divisor_negativo_inverteu", ...) are presentation literals — the proof of *why* a sense flipped is a string.

**Proposal — P-03 + T-06 (reused), E-02.** Make the sign basis a proof gate.

```cpp
// BEFORE — include/symmath/inequalities/transformations.hpp:14-35
struct RuleOutcome {
  InequalitySystem result; Assumptions conditions;
  const char* rule = nullptr;
  const char* sign_basis = nullptr;   // literal de APRESENTAÇÃO (não é recusa)
  FailureKind failure = FailureKind::None; const char* reason = nullptr;
  SYMMATH_API bool ok() const { return !is_failure(failure); }
};
```

```cpp
// AFTER (sketch)
// struct RuleOutcome { std::optional<InequalitySystem> result; Assumptions conditions;
//   RuleId rule; GateReport proof;  // gates: "multiplier sign proven", "nonnegative premises established"
//   SignVerdict sign_basis;         // P-03: the sign that legitimised the flip, as a proof, not a literal
//   FailureKind failure; InequalityRefusal refusal; };
// multiply/divide_both_sides publish the *missing* premise in `conditions` (as a goal) so the caller
//   can retry with a hypothesis — the refusal becomes actionable (E-02).
```

**Short-term impact.** `RuleOutcome` gains a `GateReport` and an optional result; `sign_basis` becomes a `SignVerdict`. **Long-term impact.** Every transformation's justification is inspectable, and `sign_of` (§26) feeds it directly. **Alternatives.** Keep the string literals — rejected: they are exactly the presentation-only proof the header claims not to have. **Risk.** Medium: `RuleOutcome` is the transformations' only output. **Priority / effort:** P1 / M.

## 30. linalg/eigen.hpp (57 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `EigenResult.failure=NotSupported` (`eigen.hpp:32`); `eigenspace_basis` vazio ambíguo (`:25`). `DiagonalizationReport` (`:50`) adjacente.

**What it does.** Declares exact eigensystems: `Eigenpair` (value, algebraic multiplicity, eigenspace basis) and `EigenResult`, plus `eigensystem` and `characteristic_polynomial`. The header records the deliberate divergence from Wolfram: missing eigenvectors are *absent* (empty basis), never filled with null vectors.

**Concerns.** (a) `eigen.hpp:31`: `EigenResult.failure` defaults to `NotSupported` (E-05) — a default-constructed result claims "not implemented" when nothing was tried. (b) `eigen.hpp:29-35`: `EigenResult` carries `ProofOrigin origin` appended (SPRINT-2/F1) but no gate information — `origin` is asserted from `failure == None` in the implementation, not derived from a proof that the characteristic polynomial and the deflation closed. (c) `eigen.hpp:21-25`: `Eigenpair.eigenspace_basis` "pode ser vazia: ausência geométrica" — an empty basis is simultaneously "geometric multiplicity 0" (a mathematical fact) and "not computed" (an absence), with no field to distinguish them.

**Proposal — E-05 + T-06 / P-01 (reused).** Neutralise the default and derive the origin.

```cpp
// BEFORE — include/symmath/linalg/eigen.hpp:29-35
struct EigenResult {
  std::vector<Eigenpair> pairs;
  FailureKind failure = FailureKind::NotSupported;
  ProofOrigin origin = ProofOrigin::Unverified;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// FailureKind failure = FailureKind::None;   // E-05: default = "not yet decided"
// GateReport proof;  // T-06: gates "charpoly computed", "deflation closed", "basis dimension == geometric multiplicity"
// ProofOrigin origin is derived from proof (P-01): ExactComputation only if all gates are proven.
// Eigenpair gains std::optional<std::vector<Vector>> basis: nullopt = not computed, empty = proven zero-dimensional.
```

**Short-term impact.** One default change plus a `GateReport` field. **Long-term impact.** The eigensystem result stops asserting provenance from a failure check. **Alternatives.** Keep `NotSupported` default — rejected: E-05. **Risk.** Low. **Priority / effort:** P1 / S.

## 31. linalg/linear_programming.hpp (72 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `LinearProgram` agregado (`linear_programming.hpp:40-50`); `LpResult.failure=NotSupported` (`:55`).

**What it does.** Declares exact linear programming over rationals: `ConstraintSense`, `VariableBounds`, `LinearProgram` (cost, constraints, rhs, senses, bounds, `assume_nonnegative`), `LpStatus`, `LpResult`, and `linear_programming(program, options)`. The header records that the Wolfram numeric placement is wrong for rational data — a rational simplex gives exact answers — and that the lower-bound default is declared in the type, not implicit in the function.

**Concerns.** (a) `linear_programming.hpp:55`: `LpResult.failure` defaults to `NotSupported` (E-05). (b) `linear_programming.hpp:40-50`: `LinearProgram` is a public aggregate whose fields must satisfy `constraints.rows() == senses.size()`, `rhs.size() == constraints.rows()`, and `bounds` indices in range — none of it is checked at construction, so `linear_programming` must re-validate (or guess) on every call. (c) `linear_programming.hpp:70-72`: `linear_programming` takes a `LinalgOptions` but the header does not say whether `zero_test` or `limits` are consulted — the same unnamed-options pattern as §33. (d) `linear_programming.hpp:28-32`: `VariableBounds.variable_index` is documented as 1-based, consistent with `Index` and `Matrix::at`, but the header gives no `try_make` guard for an out-of-range index.

**Proposal — T-04 + E-05 (reused).** Validate the program at construction; neutralise the default.

```cpp
// BEFORE — include/symmath/linalg/linear_programming.hpp:40-56
struct LinearProgram {
  Vector cost; Matrix constraints; Vector rhs;
  std::vector<ConstraintSense> senses; std::vector<VariableBounds> bounds;
  bool assume_nonnegative = true;
};
struct LpResult { Vector solution; Expression objective; LpStatus status = LpStatus::Unknown;
  FailureKind failure = FailureKind::NotSupported; };
```

```cpp
// AFTER (sketch)
// class LinearProgram { static std::optional<LinearProgram> try_make(Vector, Matrix, Vector,
//     std::vector<ConstraintSense>, std::vector<VariableBounds>, bool assume_nonnegative = true);
//   // T-04: row/sense/rhs arity and bounds indices validated once, here.
//   const Matrix& constraints() const; /* ... */ };
// LpResult.failure default -> None (E-05). LpStatus gains Undecided as the neutral default.
// linear_programming's LinalgOptions gains a documented consumption contract (S-12): zero_test used for
//   the parametric branch only, limits for the simplex iteration cap — or the parameter is dropped.
```

**Short-term impact.** `LinearProgram` becomes a factory-built class; `LpResult` default changes. **Long-term impact.** The simplex implementation stops re-validating arity on every call. **Alternatives.** Keep the aggregate — rejected: the arity invariants are the whole point of the type. **Risk.** Low. **Priority / effort:** P1 / S.

## 32. linalg/matrix.hpp (247 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `try_at` `std::optional` conflando (`matrix.hpp:104-110`); `try_matrix` vs `try_matrix_report` (`:145-176`).

**What it does.** Declares the immutable `Matrix` value type (rectangularity checked at construction, 1-based indexing), the `Vector` alias, factories `from_rows`/`from_function`/`identity`/`diagonal`, `at`/`try_at`/`with_entry`/`block`/`transpose`, the `to_expression`/`try_matrix`/`try_matrix_report` AST bridge, and the arithmetic faces `matmul`/`matvec`/`dot`/`trace`/`matrix_power`/`matrix_add`/`matrix_sub`/`matrix_scale`/`matrix_negate`/`commutator`.

**Concerns.** (a) `matrix.hpp:82-99`: `Matrix` is a class with private `data_`, `rows_`, `cols_` — a good invariant guard — but `diagonal(const Vector&)` (:69-73) is a non-`Result` factory that cannot signal a bad input, and `transpose()` (:118-120) is non-const in the sense that it always succeeds even for a 0x0 matrix. (b) `matrix.hpp:100-112`: `at()` returns `Result<Expression>` and `try_at()` returns `std::optional<Expression>` — two faces for the same lookup, and `try_at` conflates out-of-range with a null entry (both `nullopt`). (c) `matrix.hpp:160-168`: `MatrixReadReport` is a good named-refusal channel, but `try_matrix` (:145-148) still returns a bare `std::optional<Matrix>` for the same job — two faces, one with reasons, one without. (d) `matrix.hpp:240-247`: `extern template class std::vector<symmath::Vector>` and `std::vector<std::vector<Rational>>` — a ROM discipline note that exists only in a comment; a header-only consumer must supply them itself.

**Proposal — T-28 + T-04 (reused).** One lookup result; one read channel.

```cpp
// BEFORE — include/symmath/linalg/matrix.hpp:100-112, 145-148
SYMMATH_API Result<Expression> at(long long row, long long column) const;
SYMMATH_API std::optional<Expression> try_at(long long row, long long column) const;  // nullopt = fora de alcance OU entrada nula
SYMMATH_API std::optional<Matrix> try_matrix(const Expression& value);
```

```cpp
// AFTER (sketch)
// T-28: QueryResult<Expression> try_at(...) — OutOfRange vs NullEntry are distinct cases; at() becomes a
//   thin Result adapter over try_at(). diagonal() returns Result<Matrix> (empty vector -> 0x0 is a decision, not a default).
// try_matrix is removed in favour of try_matrix_report (the named channel) — one read face, with reasons.
// The extern-template discipline becomes a documented requirement in the header, not a trailing comment.
```

**Short-term impact.** `try_at`/`try_matrix` change shape; `at()` keeps its `Result` contract. **Long-term impact.** `Matrix` becomes the reference invariant-guarded value type for the linalg headers. **Alternatives.** Keep both `at`/`try_at` — rejected: they already disagree about null entries. **Risk.** Medium: `Matrix` is used everywhere. **Priority / effort:** P1 / M.

## 33. linalg/solve.hpp (246 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 7 defaults `NotSupported` (`solve.hpp:58,78,90,101,128,219,236`). `linear_solve_rectangular` (`:149`) adjacente.

**What it does.** Declares exact linear solving: the injectable `ZeroTest`/`ZeroKind`, `LinalgOptions` (zero test + `ResourceLimits`), `LinearSolution`, `LUFactors`, `RowReduceResult`, `LinearSystem`, `InverseResult`, `DetResult`, and `linear_solve`/`lu_factor`/`lu_solve`/`row_reduce`/`coefficient_arrays`/`inverse`/`determinant`/`rank`/`minor`/`cofactor`/`adjugate`/`permanent`/`nullspace`/`columnspace`/`rowspace`. The header's point is that pivot choice is undecidable in general, so the result carries *conditions* (pivot != 0) rather than guessing.

**Concerns.** (a) `solve.hpp:58,78,90,101,158,175`: six result structs default `failure` to `NotSupported` (E-05) — the largest concentration of the default in the set. (b) `solve.hpp:44-48`: `LinalgOptions` is a public aggregate with a `ZeroTest` `std::function` defaulting to `default_zero_test` — every face takes `const LinalgOptions& options = {}` but the header never says which faces consult `zero_test` and which consult `limits`; the implementation decides, invisibly. (c) `solve.hpp:52-60`: `LinearSolution` carries `particular`, `null_space`, `rank`, `consistency`, `conditions` and `failure` — `unique()` (:64-70) checks all four, but a caller reading only `particular` cannot tell whether the solution is unique, conditional, or inconsistent. (d) `solve.hpp:90-102`: `RowReduceResult` defaults `failure` to `NotSupported` and has no `reason` field, so a failed reduction is indistinguishable from "not implemented".

**Proposal — E-05 + T-06 (reused), S-12.** Neutralise the defaults; thread the options honestly; gate the uniqueness claim.

```cpp
// BEFORE — include/symmath/linalg/solve.hpp:44-60
struct LinalgOptions { ZeroTest zero_test = default_zero_test; ResourceLimits limits; };
struct LinearSolution {
  Vector particular; std::vector<Vector> null_space; long long rank = 0;
  Consistency consistency = Consistency::Unknown; Expression conditions;
  FailureKind failure = FailureKind::NotSupported;
  SYMMATH_API bool unique() const;   // checks failure, consistency, null_space, conditions
};
```

```cpp
// AFTER (sketch)
// All six failure defaults -> None (E-05). LinearSolution gains GateReport proof (T-06): gates
//   "pivot decisions proven", "residual zero", "null-space basis complete". unique() becomes proof.all_proven().
// LinalgOptions gains a consumption contract per face (S-12): a face that does not consult zero_test/limits
//   takes no options parameter at all; faces that do, document which field they use.
// RowReduceResult / LUFactors gain `const char* reason` (E-02) — the named channel the other linalg faces have.
```

**Short-term impact.** Six defaults change; `unique()` becomes proof-derived. **Long-term impact.** The linear-solving results become the second T-06 worked example (with §13). **Alternatives.** Keep `NotSupported` defaults — rejected: E-05. **Risk.** Medium: `LinearSolution` is used by `ode_families` and `recurrence`. **Priority / effort:** P1 / M.

## 34. linalg/vector_geometry.hpp (100 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `angle_cos` sem `LinalgOptions` (`vector_geometry.hpp:65`) vs `project_onto` com (`:86-87`); `AngleCosResult` reason string (`:54-62`).

**What it does.** Declares vector geometry over `linalg`'s `Vector`: `cross`, `norm_sq`, `norm`, `angle_cos` (with `AngleCosResult`), `project_onto` (with `ProjectionResult`), `vector_add`, `vector_sub`. The header records the exactness discipline (rational folding via `canon_rat_*`, the injected `ZeroTest` for division by a norm, and `norm` publishing a perfect-square root only when proven).

**Concerns.** (a) `vector_geometry.hpp:50-62`: `AngleCosResult` and `ProjectionResult` carry `FailureKind` + `const char* reason` — the named-refusal channel, but with no typed refusal enum, unlike `IntegrationRefusal` (§13). (b) `vector_geometry.hpp:65-80`: `project_onto` takes `LinalgOptions` and uses the injected `ZeroTest`, but `angle_cos` (:50-62) takes no options at all — the two faces that divide by a norm disagree about whether the zero decision is injectable. (c) `vector_geometry.hpp:28-48`: `cross`/`norm_sq`/`norm` return `Result`, while `angle_cos`/`project_onto` return result structs — two outcome shapes for one module, with no stated rule for which is which. (d) `vector_geometry.hpp:82-100`: `vector_add`/`vector_sub` return `Result<Vector>` and refuse empty vectors — but the header does not say whether an empty vector is `InvalidArgument` or `NotSupported`, leaving the caller to invent the kind.

**Proposal — E-02 + S-12 (reused).** One typed refusal for the norm division; one options contract.

```cpp
// BEFORE — include/symmath/linalg/vector_geometry.hpp:50-80
struct AngleCosResult { Expression cos_theta; FailureKind failure = FailureKind::None; const char* reason = nullptr; };
SYMMATH_API AngleCosResult angle_cos(const Vector& a, const Vector& b);
struct ProjectionResult { Vector value; Expression conditions; FailureKind failure; const char* reason = nullptr; };
SYMMATH_API ProjectionResult project_onto(const Vector& v, const Vector& axis, const LinalgOptions& options = {});
```

```cpp
// AFTER (sketch)
// enum class NormRefusal { None, EmptyVector, DimensionMismatch, ZeroNormProven, ZeroNormUndecided };
//   AngleCosResult / ProjectionResult carry NormRefusal + FailureKind + GateReport (T-06: gate "norm proven nonzero").
// angle_cos gains the same LinalgOptions as project_onto (S-12) — the zero decision is injectable in both.
// cross / norm_sq / norm keep Result (they are pure computations); the norm-division faces keep structs (they publish conditions).
```

**Short-term impact.** `angle_cos` gains an options parameter; two result structs gain a typed refusal. **Long-term impact.** The zero-decision discipline is uniform across the geometry faces. **Alternatives.** Keep `reason` strings — rejected: E-02. **Risk.** Low. **Priority / effort:** P2 / S.

## 35. numeric/integrate.hpp (82 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `NIntegrationResult.failure=NotSupported` (`numeric/integrate.hpp:33`); `n_integrate_contour` bare `ComplexApproximation` (`:77`). Sub-item 'sempre vazio' SUPERSEDED (fatia Q(i) `:75-77`).

**What it does.** Declares numerical integration: `NIntegrateOptions` (extends `NumericOptions`, adds `breakpoints`), `NIntegrationResult` (value, status, warnings, evaluations, failure, `NumericOrigin`), `n_integrate`, `n_integrate_black_box`, and `n_integrate_contour`. The header records that breakpoints (real singularities) and contour waypoints are separate types, and that warnings are data, not text.

**Concerns.** (a) `integrate.hpp:33`: `NIntegrationResult.failure` defaults to `NotSupported` (E-05), while `status` defaults to `NotConverged` — a default-constructed result is simultaneously "not implemented" and "not converged", and `converged()` (:46-48) requires both to be good, so the default is at least falsy. (b) `integrate.hpp:64-68`: `n_integrate_contour` is documented as "Atualmente devolve ComplexApproximation vazio, pois a avaliação complexa no núcleo é ausência declarada" — a public face that always returns an empty value with no status or failure channel at all. (c) `integrate.hpp:19-21`: `NIntegrateOptions` extends `NumericOptions` but the header does not say which `NumericOptions` fields the adaptive quadrature actually consults (goals vs limits vs working digits). (d) `integrate.hpp:40-44`: `origin` defaults to `MachineApproximation` — a *correct* default for this face (sampling), but the header gives no way to distinguish "origin asserted by the face" from "origin measured".

**Proposal — E-05 + E-04 (reused).** Give the contour face a result struct; neutralise the default; split the stop reason.

```cpp
// BEFORE — include/symmath/numeric/integrate.hpp:28-46, 64-68
struct NIntegrationResult {
  Approximation value; NumericStatus status = NumericStatus::NotConverged;
  std::vector<NumericWarning> warnings; long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
  NumericOrigin origin = NumericOrigin::MachineApproximation;
  SYMMATH_API bool converged() const { return status == NumericStatus::Converged && failure == FailureKind::None; }
};
SYMMATH_API ComplexApproximation n_integrate_contour(const Expression& integrand, const Expression& variable,
                                                    const std::vector<Expression>& waypoints, const NIntegrateOptions& options = {});
// (doc: atualmente devolve ComplexApproximation vazio)
```

```cpp
// AFTER (sketch)
// failure default -> None (E-05). NumericStatus gains a distinct stop reason for the contour face
//   (E-04: ContourNotImplemented is a refusal, not NotConverged).
// n_integrate_contour returns NContourResult { ComplexApproximation value; NumericStatus status;
//   FailureKind failure; const char* reason; } — an always-empty return becomes a named refusal.
// NIntegrateOptions gains a documented consumption contract (S-12): which NumericOptions fields the ladder uses.
```

**Short-term impact.** `n_integrate_contour` changes shape; `NIntegrationResult` default changes. **Long-term impact.** The numeric integration faces stop publishing empty values as if they were results. **Alternatives.** Keep the empty return — rejected: it is the "plausible zero" the header itself warns against. **Risk.** Low. **Priority / effort:** P1 / S.

## 36. numeric/ode_advanced.hpp (222 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 4 defaults `NotSupported` (`numeric/ode_advanced.hpp:99,151,180,204`); completeness bool+count intacto.

**What it does.** Declares the *declared-but-unimplemented* ODE faces: `ode_advanced_available`/`ode_advanced_face_name`/`ode_advanced_absence_reason`, event detection (`OdeEvent`, `OdeCrossing`, `OdeEventsOutcome`, `locate_ode_events`), boundary-value shooting (`BvpProblem`, `ShootingOutcome`, `bvp_shooting`), stiffness diagnosis (`StiffnessDiagnosis`, `stiffness_diagnosis`), and automatic Jacobian (`JacobianOutcome`, `ode_jacobian`). The header's discipline is explicit: structural validation *before* capacity, malformed input → `InvalidArgument`, well-formed but no body → `NotSupported` with a named literal.

**Concerns.** (a) `ode_advanced.hpp:99,151,180,204`: all four result structs default `failure` to `NotSupported` — correct *for this header's purpose* (the faces are unimplemented), but it means a default-constructed `OdeEventsOutcome` is indistinguishable from a genuine "no event detection hook" refusal, and `resolved()` (:105-107) checks `!is_failure(failure) && !crossings.empty()`, so a result with crossings and `NotSupported` reads as unresolved — which is the right answer for the wrong reason. (b) `ode_advanced.hpp:145-157`: `ShootingOutcome` carries an `OdeSolution`, an `optional<Rational> residual`, an `integrated` bool, a `NumericStatus` and a `FailureKind` — five overlapping "did it work" channels. (c) `ode_advanced.hpp:165-186`: `StiffnessDiagnosis` carries four `optional<Rational>` scales plus `stiff_declared` plus `status` plus `failure` — the header's own comment says a `bool stiff` would be "opinativo", yet `stiff_declared` *is* a bool whose truth depends on unmeasured scales. (d) `ode_advanced.hpp:190-211`: `JacobianOutcome.complete()` checks `rows.size() == components && components > 0` — a completeness definition that a caller cannot distinguish from "rows were measured but wrong".

**Proposal — T-05 + E-05 (reused).** Keep the declared-absence discipline, but make the default distinguishable and the completeness a gate.

```cpp
// BEFORE — include/symmath/numeric/ode_advanced.hpp:145-157, 165-186
struct ShootingOutcome {
  OdeSolution solution; std::optional<Rational> residual; bool integrated = false;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported; const char* reason = nullptr;
  SYMMATH_API bool resolved() const { return integrated && !is_failure(failure); }
};
struct StiffnessDiagnosis {
  std::optional<Rational> fastest_scale; std::optional<Rational> slowest_scale;
  std::optional<Rational> ratio_estimate; long long sampled_nodes = 0; bool stiff_declared = false;
  /* ... */ FailureKind failure = FailureKind::NotSupported;
};
```

```cpp
// AFTER (sketch)
// All four defaults -> a dedicated Undecided status (append-only) with failure None; the
//   "not implemented" refusal is produced by the function, not by the default (E-05).
// ShootingOutcome / StiffnessDiagnosis / JacobianOutcome gain GateReport proof (T-06): the completeness
//   definition (rows measured, scales sampled, residual computed) becomes a gate, not a bool+count check.
// ode_advanced_available() stays the single capability query — the header's registry discipline is good;
//   keep it and pin it with X-09 (available == false for all four until a body lands).
```

**Short-term impact.** Four defaults and three completeness definitions change; `ode_advanced_available` is untouched. **Long-term impact.** When a body lands, only the gate fills in — the result shape does not change. **Alternatives.** Keep the `NotSupported` defaults — rejected: they are the E-05 example in its purest form (a default that asserts non-implementation). **Risk.** Low: these faces are unimplemented by design. **Priority / effort:** P1 / S.

## 37. numeric/ode.hpp (135 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `OdeSolution.failure=NotSupported` (`numeric/ode.hpp:164`); `error_witness` `0.0=NÃO MEDIDO` (`:175`); `Interpolant` agregado (`:148`).

**What it does.** Declares initial-value ODE solving: `OdeSystem`, `OdeRange`, `OdeMethod` (8 methods, append-only), `OdeOptions` (method, difference order, max steps, step bounds, adaptive tolerances, goal-derived tolerances), `Interpolant`, `OdeSolution`, `n_ode_solve`, and `interpolate`. The header records that boundary-value problems, DAEs and delays are out of scope, and that tolerances are per-call, never global.

**Concerns.** (a) `ode.hpp:95`: `OdeSolution.failure` defaults to `NotSupported` (E-05). (b) `ode.hpp:88-112`: `OdeSolution` carries `branches`, `status`, `reached`, `steps`, `evaluations`, `failure`, `origin`, and `error_witness` — `error_witness` is documented as `0.0 = NÃO MEDIDO` (fixed methods have no local estimate), so a `0.0` witness is simultaneously "measured zero error" and "not measured". (c) `ode.hpp:62-84`: `OdeOptions` has two tolerance sources (explicit `abs_tol`/`rel_tol` and goal-derived `goals.accuracy_digits`/`precision_digits`) with a documented priority, but the header does not say what happens when a goal-derived tolerance is *invalid* beyond "InvalidArgument estruturado" — the refusal channel is in the function, not in the options type. (d) `ode.hpp:100-112`: `interpolate` takes a `long long component` index with no bound check in the type, returning `Result` — good — but `Interpolant` (:79-88) is a public aggregate whose `derivs` may be "vazias/desalinhadas" and then `interpolate` silently falls back to linear interpolation. A silent fallback in an interpolant is a correctness risk, not a convenience.

**Proposal — E-05 + T-04 / T-06 (reused).** Neutralise the default, type the witness, validate the interpolant.

```cpp
// BEFORE — include/symmath/numeric/ode.hpp:88-112
struct OdeSolution {
  std::vector<Interpolant> branches; NumericStatus status = NumericStatus::NotConverged;
  Rational reached; long long steps = 0; long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
  NumericOrigin origin = NumericOrigin::MachineApproximation; double error_witness = 0.0;  // 0.0 = NÃO MEDIDO
  SYMMATH_API bool converged() const { return status == NumericStatus::Converged && failure == FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// failure default -> None (E-05). error_witness becomes std::optional<double> (nullopt = not measured);
//   a measured 0.0 is then distinguishable from "fixed method, no estimate".
// class Interpolant { static std::optional<Interpolant> try_make(nodes, values, derivs);
//   // T-04: derivs empty-or-aligned is validated once; interpolate refuses a misaligned interpolant
//   //   instead of silently falling back to linear interpolation. }
// OdeOptions gains a validate() that names an invalid goal-derived tolerance before the solve starts (E-02).
```

**Short-term impact.** `error_witness` and `Interpolant` change shape; `OdeOptions` gains a validation step. **Long-term impact.** The interpolant's dense-output guarantee is structural, not a fallback. **Alternatives.** Keep `0.0` for "not measured" — rejected: it is a magic sentinel with a mathematical meaning. **Risk.** Medium: `OdeSolution` is used by `ode_advanced`. **Priority / effort:** P1 / M.

## 38. numeric/optimize.hpp (92 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `scope=Local` (`numeric/optimize.hpp:84`), `failure=NotSupported` (`:86`); constraints sem kind tipado.

**What it does.** Declares numeric optimisation: `OptimizationScope` (`Local` / `GlobalAttempt`), `OptimizationResult`, and `find_minimum`/`n_minimize`/`find_maximum`/`n_maximize`. The header records that a local minimum is not a global one, that `n_minimize` never publishes a `Rigorous` bound, and that constraint handling is refused by name (`"unsupported_constraints"`).

**Concerns.** (a) `optimize.hpp:31`: `OptimizationResult.failure` defaults to `NotSupported` (E-05). (b) `optimize.hpp:24-44`: `OptimizationResult` carries `value`, `point`, `scope`, `status`, `failure`, `reason` and `warnings` — `scope` defaults to `Local`, so a default-constructed result claims a local search was attempted, when nothing was. (c) `optimize.hpp:57-92`: all four faces take `std::vector<Expression> constraints` and refuse non-empty ones by name, but the header does not say whether the refusal is `InvalidArgument` or `NotSupported` — the caller must invent the kind. (d) `optimize.hpp:46-48`: `converged()` requires `status == Converged && failure == None`, but `value` may be an `Approximation` with `BoundKind::Estimated` — the header says the value is never `Rigorous`, yet nothing in the type prevents a caller from reading `value.error` as a bound.

**Proposal — E-05 + T-06 / E-02 (reused).** Neutralise the default; gate the bound kind.

```cpp
// BEFORE — include/symmath/numeric/optimize.hpp:24-48
struct OptimizationResult {
  Approximation value; std::vector<ComplexApproximation> point;
  OptimizationScope scope = OptimizationScope::Local;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported; const char* reason = nullptr;
  std::vector<NumericWarning> warnings;
  SYMMATH_API bool converged() const { return status == NumericStatus::Converged && failure == FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// failure default -> None (E-05); scope default -> Undecided (append-only) — a default result claims no search.
// OptimizationResult gains GateReport proof (T-06): gates "search completed", "bound kind is Estimated"
//   (never Rigorous); converged() requires proof.all_proven().
// Constraints refusal becomes a typed OptimizationRefusal::UnsupportedConstraints (E-02) with InvalidArgument.
```

**Short-term impact.** One default and one `converged()` change; the constraint refusal gains a kind. **Long-term impact.** The "local only, estimated only" honesty rule is a gate, not a comment. **Alternatives.** Keep `Local` default — rejected: it asserts a search happened. **Risk.** Low. **Priority / effort:** P2 / S.

## 39. numeric/result.hpp (131 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `NumericalResult.failure=None` default (`numeric/result.hpp:63`); bool→warning em `result_from_n_sum` (`:119`). `results_from_roots_all` (`:102`) sub-item.

**What it does.** Declares the unified numeric result contract: `NumericalMethod`, `NumericalResult` (optional value, optional residual, declared precision, iterations, method, status, failure, warnings), and the bridge converters `results_from_find_root`, `results_from_roots`, `result_from_n_integration`, `result_from_optimization`, `result_from_n_sum`, `results_from_complex`, `result_from_approximation`. The header's discipline is that bridges transport witnesses without recalculating, and that `value` is `std::optional<Approximation>` so absence is typed, not a magic zero.

**Concerns.** (a) `result.hpp:60-73`: `NumericalResult` defaults `failure` to `None` — the *only* numeric result struct in the set to do so — while its siblings (§35, §37, §38, §40, §41) default to `NotSupported`. The unified contract is therefore less honest than the faces it unifies: a default-constructed `NumericalResult` reads as "no failure" when nothing was tried. (b) `result.hpp:55-63`: `precision_digits` is documented as "dígitos DECLARADOS na publicação (não os effective digits internos do engine)" — a declared-vs-effective distinction that lives only in a comment, so a caller cannot tell whether `precision_digits` was measured or asserted. (c) `result.hpp:78-118`: the bridge converters take `status` and `failure` as caller-supplied parameters for `results_from_complex` / `result_from_approximation` — the caller must invent the kind, exactly the failure mode E-02 exists to remove. (d) `result.hpp:95-100`: `result_from_n_sum` converts `convergence_verified == false` into a `ConvergenceNotVerified` warning — a bool from §41 becomes a warning, losing the distinction between "not verified" and "verified false".

**Proposal — E-05 + T-06 (reused).** Make the unified contract the honest one.

```cpp
// BEFORE — include/symmath/numeric/result.hpp:50-73
struct NumericalResult {
  std::optional<Approximation> value; std::optional<Approximation> residual;
  long long precision_digits = 0; long long iterations = 0;
  NumericalMethod method = NumericalMethod::Unspecified;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::None;   // the only numeric default that is None
  std::vector<NumericWarning> warnings;
  SYMMATH_API bool converged() const { return value.has_value() && status == NumericStatus::Converged && failure == FailureKind::None; }
};
```

```cpp
// AFTER (sketch)
// NumericalResult gains a dedicated Undecided default: failure = None is replaced by a
//   "not yet decided" state (a status value, not a FailureKind), so a default result is falsy
//   without claiming "no failure". GateReport proof (T-06) replaces the bool-to-warning conversion
//   in result_from_n_sum: the convergence gate is recorded, not warned about.
// results_from_complex / result_from_approximation take a GateReport instead of caller-invented
//   status/failure — the bridge derives them from the witness (E-02).
```

**Short-term impact.** `NumericalResult` gains a gate report; two bridge signatures change. **Long-term impact.** The unified contract becomes the reference for migrating the other numeric result structs onto it. **Alternatives.** Keep `failure == None` default — rejected: it is the one default that *lies* by omission. **Risk.** Medium: every numeric face bridges here. **Priority / effort:** P1 / M.

## 40. numeric/roots.hpp (123 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `RootsResult.complete` bool (`numeric/roots.hpp:35`); defaults `NotSupported` (`:37,69`).

**What it does.** Declares numeric root finding: `RootsResult` (roots, multiplicities, points, `complete`, status, failure, typed `reason`), `StartPoint`, `FindRootResult`, and `n_roots`, `n_roots_system`, `find_root`, `find_root_bracketed`. The header's central distinction is that `NSolve` promises a complete set while `FindRoot` promises one witness from a start point, and that only the bracketed route is rigorous.

**Concerns.** (a) `roots.hpp:35-43`: `RootsResult.complete` is a bare bool documented as "true significa que o número de raízes encontradas == grau do polinômio, PROVADO (Σ multiplicidades == grau após deflation)" — a proof claim carried by a flag, with no gate record of the deflation. (b) `roots.hpp:37,69`: both result structs default `failure` to `NotSupported` (E-05). (c) `roots.hpp:59-63`: `StartPoint` is a public aggregate `{Expression variable; Expression start;}` with no validation that `variable` is a symbol or that `start` is rational — the header documents that a non-rational start is a named refusal (`"find_root_start_not_rational"`), but the type does not enforce it at construction. (d) `roots.hpp:86-98`: `n_roots` takes a `ClosedFormPolicy` defaulting to `RootObjects` — a symbolic policy parameter on a *numeric* face, with no statement of what the policy does when the numeric route is taken.

**Proposal — T-06 + T-04 / E-05 (reused).** Gate the completeness claim; validate the start point.

```cpp
// BEFORE — include/symmath/numeric/roots.hpp:28-43, 59-63
struct RootsResult {
  std::vector<ComplexApproximation> roots; std::vector<long long> multiplicities;
  std::vector<std::vector<ComplexApproximation>> points;
  bool complete = false; NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported; const char* reason = nullptr;
};
struct StartPoint { Expression variable; Expression start; };
```

```cpp
// AFTER (sketch)
// RootsResult gains GateReport proof (T-06): gates "deflation closed", "Σ multiplicities == degree",
//   "all roots within budget". complete() becomes proof.all_proven() (derived, not stored).
// failure defaults -> None (E-05). class StartPoint { static std::optional<StartPoint> try_make(Expression, Expression);
//   // T-04: variable is a symbol, start is rational — the named refusal moves into the factory. }
// n_roots's ClosedFormPolicy is documented as affecting only the exact-rational route, or the parameter moves to a separate face.
```

**Short-term impact.** `RootsResult.complete` becomes derived; `StartPoint` becomes factory-built. **Long-term impact.** Completeness claims are gate-derived, matching §44's algebraic isolation. **Alternatives.** Keep the bool — rejected: P-02 requires constructive counts, not flags. **Risk.** Medium: `RootsResult` is bridged by §39. **Priority / effort:** P1 / M.

## 41. numeric/sum.hpp (74 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `convergence_verified` bool (`numeric/sum.hpp:37`); `failure=NotSupported` (`:40`). Só `reason` (`:43`) adjacente.

**What it does.** Declares numeric summation and products: `SumMethod`, `NSumOptions` (method, explicit terms, `verify_convergence`), `NSumResult` (value, `method_used`, `convergence_verified`, status, warnings, failure), and `n_sum` / `n_product`. The header records that Euler–Maclaurin, Wynn epsilon and alternating-sign methods assume term properties, and that when an assumption fails the result is wrong without a signal in the Wolfram model — so `method_used` and `warnings` are the defence here.

**Concerns.** (a) `sum.hpp:35-40`: `NSumResult.convergence_verified` is a bare bool — and §39's bridge converts `false` into a warning, losing "verified false" vs "not verified". (b) `sum.hpp:40`: `NSumResult.failure` defaults to `NotSupported` (E-05). (c) `sum.hpp:25-30`: `NSumOptions.verify_convergence` is a bool that *requests* verification; the header does not say what happens when verification is requested but the method cannot verify — the result's `convergence_verified` then reads as "verification was requested and failed" or "verification was not performed", indistinguishable. (d) `sum.hpp:50-74`: `n_sum`/`n_product` accept arbitrary `Expression`s for term, index, first, last and step, with no validation that `first <= last` or that `step` is non-zero — the header gives no refusal channel for a malformed range.

**Proposal — T-06 + E-05 (reused).** Make convergence a gate, not a request flag.

```cpp
// BEFORE — include/symmath/numeric/sum.hpp:25-40
struct NSumOptions : NumericOptions { SumMethod method = SumMethod::Auto; long long explicit_terms = 15; bool verify_convergence = true; };
struct NSumResult {
  Approximation value; SumMethod method_used = SumMethod::Auto;
  bool convergence_verified = false; NumericStatus status = NumericStatus::NotConverged;
  std::vector<NumericWarning> warnings; FailureKind failure = FailureKind::NotSupported;
};
```

```cpp
// AFTER (sketch)
// NSumResult gains GateReport proof (T-06): gates "method applicable", "convergence verified",
//   "tail bounded". convergence_verified() becomes proof.at(ConvergenceGate).proven() — derived.
// failure default -> None (E-05). verify_convergence becomes an enum ConvergenceVerification { Required, BestEffort, Skip }
//   so "requested but impossible" is a distinct outcome (BudgetExhausted / NotProven, E-01).
// n_sum / n_product take a validated SumRange (T-04): first <= last, step != 0, checked before the method runs.
```

**Short-term impact.** `NSumResult` gains a gate report; `verify_convergence` becomes an enum. **Long-term impact.** The §39 bridge stops converting a bool into a warning. **Alternatives.** Keep the bool — rejected: it is the proof-as-bool pattern in its purest form. **Risk.** Low. **Priority / effort:** P2 / S.

## 42. numeric/transcendent.hpp (159 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `TranscendentDigits`/`NumvEvaluated` agregados; `is_complex` (`transcendent.hpp:130`); `method`/`rounding` `const char*` (`:51-52`).

**What it does.** Declares digitisation of `pi`/`e` (`TranscendentDigits`, `transcendental_digits`) and the structural `numv` evaluator (`NumvEvaluated`, `numv_eval`) with its two error tracks (exact rational and approximate double), worst-case affine error propagation, and the `NumvRefusal` / `TranscendentRefusal` typed refusal enums. The header's rules are strict: never return to exact, never hard-code precision (consult `machine_precision`), and refuse composed `pi`/`e` trees by name.

**Concerns.** (a) `transcendent.hpp:38-64`: `TranscendentDigits` is a public aggregate with 12 fields — `available`, `refusal`, `symbol`, `origin`, `value`, `requested_digits`, `effective_digits`, `mantissa_bits`, `decimal_digits`, `truncation_error_bound`, `representation_error`, `achieved_error`, `method`, `rounding` — and no invariant that `available == false` implies `value` is meaningless, or that `origin` is derived from `value`. (b) `transcendent.hpp:120-155`: `NumvEvaluated` is a 16-field aggregate with the same problem, plus `is_complex` splitting the result into `value` (a machine(0) marker) and `complex_re`/`complex_im`/`complex_error_bound` — a complex result is represented by *not* using the value field, which is a convention, not a type. (c) `transcendent.hpp:45-52`: `method` and `rounding` are `const char*` literals whose values ("machin_leibniz", "ieee754-round-nearest") are presentation strings, not a typed provenance. (d) `transcendent.hpp:88-118`: `NumvRefusal` has 10 values, but `numv_eval` takes `const std::vector<Replacement>* bindings = nullptr` — a raw pointer for an optional binding list, the only raw-pointer parameter in the set.

**Proposal — T-04 + T-05 (reused).** Make both results validated values with a variant for the complex case.

```cpp
// BEFORE — include/symmath/numeric/transcendent.hpp:38-64, 120-155
struct TranscendentDigits {
  bool available = false; TranscendentRefusal refusal = TranscendentRefusal::ComposedDeferred;
  const char* symbol = nullptr; NumericOrigin origin = NumericOrigin::Exact;
  double value = 0.0; long long requested_digits = 0; long long effective_digits = 0;
  unsigned mantissa_bits = 0; std::size_t decimal_digits = 0;
  double truncation_error_bound = 0.0; double representation_error = 0.0; double achieved_error = 0.0;
  const char* method = nullptr; const char* rounding = "ieee754-round-nearest";
  const char* refusal_name_or_empty() const { return available ? "" : transcendent_refusal_name(refusal); }
};
```

```cpp
// AFTER (sketch)
// class TranscendentDigits { static TranscendentDigits available(...); static TranscendentDigits refused(TranscendentRefusal);
//   // T-04: available() enforces origin == MachineApproximation and achieved_error >= truncation + representation.
//   NumericOrigin origin() const; double value() const; };  // accessors refuse to expose a meaningless value
// NumvEvaluated: std::variant<RealValue, ComplexValue> — the is_complex split becomes a type (T-05).
// method / rounding become typed enums (DigitisationMethod, RoundingMode) with name functions (C-10).
// numv_eval takes std::optional<std::reference_wrapper<const std::vector<Replacement>>> instead of a raw pointer.
```

**Short-term impact.** Both aggregates become classes with factories and accessors; `numv_eval`'s signature gains an optional. **Long-term impact.** The error-bound provenance is structural, and the complex case stops being a marker convention. **Alternatives.** Keep the aggregates — rejected: 12 and 16 fields with no invariant is the T-04 problem at its largest. **Risk.** Medium: `numv_eval` is called from `n_value` and the REPL. **Priority / effort:** P1 / M.

## 43. numeric/value.hpp (159 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `Approximation` agregado (`value.hpp:78-92`); `NumericLimits.max_recursion` à mão (`:111-126`).

**What it does.** Declares the numeric value vocabulary: `BoundKind` (`Rigorous`/`Estimated`/`Unknown`), `NumericStatus` (8 values), `NumericWarning`, `Approximation` (rational value + rational error bound), `ComplexApproximation`, `Goals`, `NumericLimits`, `NumericOptions`, and the exact evaluation faces `n_value` / `n_value_complex`. The header records the design decisions: values are rationals with an error radius, not doubles; `BoundKind` distinguishes a proven bound from an adaptive estimate; warnings are data.

**Concerns.** (a) `value.hpp:78-92`: `Approximation` is a public aggregate `{Rational value; Rational error; BoundKind bound;}` with the invariant "error nunca negativo por construção" — but the struct is publicly constructible, so a caller can build `Approximation{value, Rational(-1), BoundKind::Rigorous}` and `exact()` (:88-91) will still report true if `error.is_zero()` is false... actually `exact()` checks `error.is_zero()`, so a negative error reads as not exact — but `trustworthy()` (:85-87) only checks `bound != Unknown`, so a negative-error approximation is "trustworthy". (b) `value.hpp:94-103`: `ComplexApproximation` is a pair of `Approximation`s with no coupling — the two bounds are independent, so a complex result can claim a rigorous real part and an unknown imaginary part with no single status. (c) `value.hpp:111-126`: `NumericLimits` uses `max_recursion = 256` aligned with `ResourceLimits::recursion_depth` "porque a proposta original pedia 12" — a comment that two budget dialects exist and were reconciled by hand, with no shared type. (d) `value.hpp:128-143`: `NumericOptions` carries `record_trace` with a 17-line comment about a module-level collector in `src/internal/trace.cpp` — a side-effect flag on an otherwise pure options struct, whose effect is invisible from the header's contract.

**Proposal — T-04 + T-12 (reused).** Validate the approximation; one limits type.

```cpp
// BEFORE — include/symmath/numeric/value.hpp:78-92, 111-126
struct Approximation {
  Rational value; Rational error; BoundKind bound = BoundKind::Unknown;
  SYMMATH_API bool trustworthy() const { return bound != BoundKind::Unknown; }
  SYMMATH_API bool exact() const { return bound == BoundKind::Rigorous && error.is_zero(); }
};
struct NumericLimits { long long min_recursion = 0; long long max_recursion = 256;
  long long max_evaluations = 100000; ResourceLimits resources; };
```

```cpp
// AFTER (sketch)
// class Approximation { static std::optional<Approximation> try_make(Rational, Rational, BoundKind);
//   // T-04: error >= 0 enforced; Rigorous + error == 0 is the only exact state. }
// ComplexApproximation gains a combined bound() derived from both parts (worst case) — one status for the pair.
// NumericLimits embeds ResourceLimits directly (T-12) instead of re-declaring max_recursion; the "aligned by hand" comment is deleted.
// record_trace moves out of NumericOptions into a separate TraceOptions — a pure options struct gains no side effects.
```

**Short-term impact.** `Approximation` becomes a factory-built class; `NumericLimits` loses a field. **Long-term impact.** The numeric value vocabulary — used by every numeric header — stops being publicly constructible in an invalid state. **Alternatives.** Keep the aggregate — rejected: the header itself states the invariant and then makes it unenforceable. **Risk.** Medium: `Approximation` is everywhere. **Priority / effort:** P1 / M.

## 44. solver/algebraic.hpp (150 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `AlgebraicNumber() = default` witness-less (`algebraic.hpp:48-49`); `refusal=NaoRadicalPuro` (`:105`).

**What it does.** Declares exact algebraic numbers in the solver layer: `AlgebraicNumber` (private polynomial + isolation interval, friend factories), `AlgebraicFromExpression`, `AlgebraicCompareResult`, `AlgebraicOrder` / `AlgebraicComparisonStatus`, and `algebraic_from_expression` / `algebraic_compare` / `algebraic_numbers_equal`. The header's scope is deliberately narrow — pure radicals `x^n - q` with positive rational `q` — and its identity claim is that minimal-polynomial uniqueness makes structural equality sound.

**Concerns.** (a) `algebraic.hpp:52-108`: `AlgebraicNumber` has a public default constructor that creates a number with an empty polynomial and no isolation witness — the header admits this (:52-56: "sem polinômio mínimo nem testemunho"), so a default-constructed `AlgebraicNumber` is a legal-looking value that is not a number. (b) `algebraic.hpp:86-100`: `equals()` requires the same polynomial *and* the same isolation witness — so two algebraic numbers that are the same mathematical value but were isolated with different refinement depths are *not* equal, which contradicts the header's own uniqueness claim (:8-11: "polinômio mínimo é ÚNICO"). (c) `algebraic.hpp:110-126`: `AlgebraicFromExpression` defaults `refusal` to `NaoRadicalPuro` — a default-constructed result claims the input was not a pure radical, a positive mathematical claim (E-05 in refusal form). (d) `algebraic.hpp:128-142`: `AlgebraicComparisonStatus` has only `Decided` and `BudgetExhausted`, but `algebraic_compare` can also fail because one input is a default-constructed (witness-less) number — no refusal for that case.

**Proposal — T-04 + T-28 / E-05 (reused).** Remove the witness-less default; make equality depend on the polynomial only.

```cpp
// BEFORE — include/symmath/solver/algebraic.hpp:52-56, 86-100
class AlgebraicNumber {
 public:
  SYMMATH_API AlgebraicNumber() = default;   // default = sem polinômio mínimo nem testemunho
  /* ... */
  SYMMATH_API bool equals(const AlgebraicNumber& other) const;  // mesmo polinômio mínimo E mesmo testemunho
};
```

```cpp
// AFTER (sketch)
// AlgebraicNumber loses the public default constructor; the only constructions are the friend factories
//   (algebraic_from_expression, algebraic_compare's refinement) — a witness-less number is unrepresentable (T-04).
// equals() compares the minimal polynomial only (uniqueness makes that sound); the isolation witness
//   is a cache, not identity. AlgebraicComparisonStatus gains InvalidInput for a witness-less input (T-28).
// AlgebraicFromExpression.refusal default -> Undecided (append-only), not NaoRadicalPuro (E-05).
```

**Short-term impact.** `AlgebraicNumber` loses a constructor; `equals()` semantics change (more pairs become equal — correctly). **Long-term impact.** The algebraic-number type becomes the reference for "identity is the minimal polynomial, not the witness". **Alternatives.** Keep the default constructor — rejected: it is the only way to build an invalid value in this header. **Risk.** Low. **Priority / effort:** P1 / S.

## 45. solver/numeric.hpp (101 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `BoundedValue` agregado (`solver/numeric.hpp:28-38`); defaults `NotSupported` (`:36,81`).

**What it does.** Declares the numeric equation-solving face, isolated from the exact core: `numeric::BoundedValue` (midpoint, lower, upper, `converged`, typed `failure`/`status`/`bound`), `bounded_roots`, `bracketed_root`, `definite_integral`, `BoundedRootsOutcome`, `bounded_roots_outcome`, and `approximation_of`. The header records the F10 closure: typed failure/state channels so "not supported" no longer collides with "empty".

**Concerns.** (a) `numeric.hpp:30-38`: `BoundedValue` carries `midpoint`, `lower`, `upper` as `Expression`s with no invariant that `lower <= midpoint <= upper` — a caller can build a `BoundedValue` whose bounds do not contain the midpoint, and `approximation_of` (:95-101) must re-check. (b) `numeric.hpp:36`: `BoundedValue.failure` defaults to `NotSupported` and `status` to `NotConverged` — a default-constructed value is simultaneously "not implemented" and "not converged", and `converged` (:32) is a separate bool that must agree with both. (c) `numeric.hpp:78-84`: `BoundedRootsOutcome` defaults `failure` to `NotSupported` and `status` to `NotConverged` — the same double-default as §35, and the header's own doc (:78-82) explains the distinction only in prose. (d) `numeric.hpp:95-101`: `approximation_of` is documented to return an `Unknown`-bound approximation when the midpoint or bounds are not rational — a *silently degraded* result, not a refusal.

**Proposal — T-04 + E-05 (reused).** Validate the interval; neutralise the defaults; refuse instead of degrading.

```cpp
// BEFORE — include/symmath/solver/numeric.hpp:28-38
struct BoundedValue {
  Expression midpoint; Expression lower; Expression upper;
  bool converged = false;
  FailureKind failure = FailureKind::NotSupported;
  NumericStatus status = NumericStatus::NotConverged;
  BoundKind bound = BoundKind::Unknown;
};
```

```cpp
// AFTER (sketch)
// class BoundedValue { static std::optional<BoundedValue> try_make(Expression midpoint, Expression lower, Expression upper);
//   // T-04: lower <= midpoint <= upper checked at construction; a non-rational bound is a refusal, not Unknown.
//   bool converged() const; };
// failure defaults -> None (E-05); `converged` becomes derived from status + failure, not a stored bool.
// approximation_of returns std::optional<Approximation> (nullopt = non-rational bounds) instead of a degraded Unknown bound.
```

**Short-term impact.** `BoundedValue` becomes factory-built; `approximation_of` gains an absence channel. **Long-term impact.** The numeric equation face stops publishing intervals that do not contain their midpoint. **Alternatives.** Keep the aggregate — rejected: the ordering invariant is the whole point of a bracket. **Risk.** Low. **Priority / effort:** P2 / S.

## 46. solver/ode_exact.hpp (273 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `residual_verified` bool (`ode_exact.hpp:178`); `determined` bool (`:197`); `OdeSpec` agregado (`:74`). `fix_constants` (`:428`) adjacente.

**What it does.** Declares exact ODE solving: the `OdeClass` enum (17 classes), `OdeSpec`, `OdeClassificationReason`, `OdeClassificationResult`, `SymbolicOdeResult`, `OdeInitialValue`, `SymbolicIvResult`, the special-function descriptor (`SpecialFunction`, `special_function`, `airy_function`, `special_derivative`), and `ode_solve_exact` / `ode_solve_ivp`. The header's central contract is that a family is published only when the substitution residual is canonically zero, and that `SolveStatus::Complete` requires constructive coverage.

**Concerns.** (a) `ode_exact.hpp:163-176`: `SymbolicOdeResult` carries `implicit_form`, `constants`, `singular`, `status`, `conditions`, `failure`, `residual_verified` (bool) and `origin` — the residual proof is a bool asserted by the implementation, and the header itself defines `FailureKind::ResourceLimit` as "não provei dentro do orçamento" (:12), i.e. E-01's proof-failure job hiding in a resource kind. (b) `ode_exact.hpp:66-98`: `OdeSpec` is a public aggregate with 14 fields, most of them "ignored" for the requested class ("Campos inexistentes na classe pedida são ignorados") — a caller can build an `OdeSpec` with `kind == Separable` and only `px`/`qx` set, and the failure is only discovered at solve time. (c) `ode_exact.hpp:186-197`: `SymbolicIvResult` carries `solution`, `general`, `determined`, `inconsistent`, `conditions`, `failure` — three "did it work" channels with no gate record of the linear system that fixed the constants. (d) `ode_exact.hpp:200-273`: the special-function descriptor is documented as "DADO CONSTANTE" but the header gives no way to ask which families are *supported* — `special_derivative` returns `nullopt` for an unsupported form with no kind.

**Proposal — T-06 + P-01 / P-02 (reused), T-04.** Gate the residual proof; validate the spec per class.

```cpp
// BEFORE — include/symmath/solver/ode_exact.hpp:163-176
struct SymbolicOdeResult {
  Expression family; bool implicit_form = false;
  std::vector<Identifier> constants; std::vector<Expression> singular;
  SolveStatus status = SolveStatus::Unknown; Assumptions conditions;
  FailureKind failure = FailureKind::None;
  bool residual_verified = false;       // true ⇔ substituição exata deu identicamente zero
  ProofOrigin origin = ProofOrigin::Unverified;
};
```

```cpp
// AFTER (sketch)
// SymbolicOdeResult gains GateReport proof (T-06): gates "residual zero", "basis count == order",
//   "singular solutions enumerated". residual_verified() becomes proof.at(ResidualGate).proven();
//   origin is derived from proof (P-01), never asserted. ResourceLimit-as-proof-failure becomes NotProven (E-01).
// OdeSpec gains per-class factories: OdeSpec::separable(fx, gy, ...), OdeSpec::first_order_linear(px, qx, ...)
//   — the ignored-field problem is unrepresentable (T-04). SymbolicIvResult gains GateReport proof for
//   "system consistent", "null space empty" (P-02: determined only on a constructive count).
```

**Short-term impact.** `SymbolicOdeResult` gains a gate report; `OdeSpec` gains factories (the aggregate remains during migration). **Long-term impact.** The ODE result becomes the reference T-06 implementation for the solver. **Alternatives.** Keep the bool — rejected: the header's own definition of `ResourceLimit` as "not proven" is the E-01 problem. **Risk.** Medium: `SymbolicOdeResult` is used by `ode_families` (§47). **Priority / effort:** P1 / M.

## 47. solver/ode_families.hpp (307 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `OdeFamily`+`ode_family_of_class` (`ode_families.hpp:42,149`); `recurrence_verified` bool (`:254`).

**What it does.** Declares the symbolic ODE families that do not yet have a face in `ode_exact.hpp`: `OdeFamily` (17 values), `OdeSolutionMethod`, `OdeProblemType`, `OdeSupportStatus`, the support-status queries (`ode_family_support_status`, `ode_support_status`, `ode_family_of_class`), and per-family faces (`ode_solve_exact_differential`, `ode_solve_homogeneous`, `ode_solve_bernoulli`, `ode_solve_power_series`, `ode_solve_ivp_laplace`, `ode_solve_logistic`) with their own spec structs.

**Concerns.** (a) `ode_families.hpp:44-58`: `OdeFamily` and `OdeClass` (§46) are two enums for the same mathematical classification with overlapping values (`Separable`, `LinearFirstOrder` vs `FirstOrderLinear`, `ConstantCoefficients`, `CauchyEuler`, `HomogeneousFirstOrder`, `ExactDifferential`) — `ode_family_of_class` is a translation table between two truths, and the header admits the collision with `OdeMethod` in `numeric/ode.hpp` forced a rename. (b) `ode_families.hpp:70-79`: `OdeSupportStatus` has `Unsupported`/`Recognized`/`Solvable`/`Solved`, but `ode_support_status` (:112-118) derives `Solved` from `result.residual_verified` — the bool from §46 — so the support-status layer inherits the proof-as-bool problem. (c) `ode_families.hpp:240-260`: `SymbolicSeriesSolution` carries `recurrence_verified` as a bool with the same problem. (d) `ode_families.hpp:150-165`: `OdeExactSpec`/`OdeHomogeneousSpec`/`OdeBernoulliSpec` are public aggregates whose required fields are checked only at solve time — the same T-04 problem as `OdeSpec`.

**Proposal — T-06 + P-01 (reused).** One classification, one proof gate.

```cpp
// BEFORE — include/symmath/solver/ode_families.hpp:44-58, 112-118
SYMMATH_API OdeFamily ode_family_of_class(OdeClass kind);
SYMMATH_API OdeSupportStatus ode_support_status(const OdeSpec& spec, const SymbolicOdeResult& result);
// (doc: Solved quando há família com resíduo provado — derived from result.residual_verified, a bool)
```

```cpp
// AFTER (sketch)
// OdeFamily is folded into OdeClass (append-only extension of the one enum) — ode_family_of_class is removed
//   and existing OdeFamily values become aliases for one release. The three orthogonal axes
//   (family / method / problem type) remain, but the family axis is single-sourced.
// ode_support_status reads result.proof (T-06) instead of residual_verified: Solved iff proof.all_proven().
// SymbolicSeriesSolution gains GateReport proof; recurrence_verified() becomes derived.
// Per-family spec structs gain try_make factories (T-04) — required fields checked at construction.
```

**Short-term impact.** `OdeFamily` becomes an alias for `OdeClass`; `ode_support_status` reads the gate report. **Long-term impact.** One classification and one proof channel for the whole ODE surface. **Alternatives.** Keep two enums — rejected: the translation table is already a second truth. **Risk.** Medium: `OdeFamily` is used by presentation code. **Priority / effort:** P1 / M.

## 48. solver/recurrence.hpp (94 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `rule_verified` bool (`recurrence.hpp:109`); `initial_values` sem validação na construção (`:73-76`); `period` `optional` (`:115`).

**What it does.** Declares linear recurrence solving: `ForcingTerm`, `RecurrenceSpec`, `RecurrenceVerdict`, `RecurrenceSolutionResult`, and `solve_linear_recurrence`. The header records the method (characteristic polynomial, rational root scan, constants from initial conditions via `linear_solve`, and verification by substitution against the first generated terms, with `terms_checked` visible).

**Concerns.** (a) `recurrence.hpp:70-84`: `RecurrenceSolutionResult` carries `verdict`, `failure`, `origin`, `closed_form`, `generated_terms`, `rule_verified` (bool), `terms_checked` and `period` — `rule_verified` is a bool whose truth depends on *how many* terms were checked, and `terms_checked` is the only record of that scope. (b) `recurrence.hpp:45-52`: `RecurrenceSpec` is a public aggregate whose `initial_values` must have exactly `k` entries ("k valores") — checked only at solve time, with `InitialCountMismatch` as the verdict. (c) `recurrence.hpp:56-66`: `RecurrenceVerdict` has six values but no `FailureKind` mapping in the header — the caller must translate `CharacteristicRootsIncomplete` to `NotSupported` or `ResourceLimit` by hand. (d) `recurrence.hpp:76-84`: `period` is an `optional<long long>` documented as "presente mesmo sem forma fechada" — a period measured by repetition of pairs is a *measurement*, not a proof, and the header gives no distinction between "period proven" and "period observed within the search limit".

**Proposal — T-06 + P-02 / E-02 (reused).** Gate the verification; validate the spec; type the period.

```cpp
// BEFORE — include/symmath/solver/recurrence.hpp:70-84
struct RecurrenceSolutionResult {
  RecurrenceVerdict verdict = RecurrenceVerdict::OrderUnsupported;
  FailureKind failure = FailureKind::None; ProofOrigin origin = ProofOrigin::Unverified;
  Expression closed_form; std::vector<Rational> generated_terms;
  bool rule_verified = false; std::size_t terms_checked = 0;
  std::optional<long long> period;
};
```

```cpp
// AFTER (sketch)
// RecurrenceSolutionResult gains GateReport proof (T-06): gates "characteristic roots complete",
//   "initial system determined", "closed form verified over terms_checked terms".
//   rule_verified() becomes proof.at(VerificationGate).proven() — derived, with terms_checked as a gate input.
// RecurrenceSpec gains try_make (T-04): initial_values.size() == coefficients.size() checked at construction.
// Period becomes a PeriodCertificate { long long period; std::size_t evidence_terms; } — measured vs proven
//   is a gate, not a bare optional. RecurrenceVerdict gains a FailureKind mapping function (E-02).
```

**Short-term impact.** `RecurrenceSolutionResult` gains a gate report; `RecurrenceSpec` gains a factory. **Long-term impact.** The recurrence result joins §46/§47 as a T-06 consumer. **Alternatives.** Keep the bool — rejected: `terms_checked` is the proof's scope, and a bool hides it. **Risk.** Low. **Priority / effort:** P2 / S.

## 49. solver/root_isolation.hpp (97 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — 0 commits. `ok()` só `refusal` (`root_isolation.hpp:84`); `point_exact` duplicando `lo==hi` (`:52-58`).

**What it does.** Declares certified real-root isolation for univariate polynomials over `Q[x]`: `RootIsolationRefusal`, `RootIsolationOptions`, `IsolatedRealRoot`, `RootIsolationResult`, and `isolate_real_roots`. The header's contract is exact: rational certificates (`RationalInterval`), open-interval semantics or exact point singletons, Sturm completeness, and named refusals on budget exhaustion — never a partial, silent result.

**Concerns.** (a) `root_isolation.hpp:60-84`: `RootIsolationResult` carries `roots`, `complete` (bool), `refusal`, `failure`, and `evaluations` — `ok()` (:84) checks only `refusal == None`, so a result with `complete == false` and `failure == ResourceLimit` still reads as "ok" (the refusal is the only channel that says the budget ran out). (b) `root_isolation.hpp:52-58`: `IsolatedRealRoot` carries `interval` plus `point_exact` — a bool that duplicates the interval's own `lo == hi` property, so a caller can construct an `IsolatedRealRoot` with `point_exact == true` and `lo < hi`. (c) `root_isolation.hpp:40-47`: `RootIsolationOptions` uses `max_coefficient_bits = 512` as an `int` and `max_bisection_steps` as a `long long` with no validation that the three caps are non-negative — a negative cap is a legal-looking value that only fails at run time. (d) `root_isolation.hpp:88-97`: `isolate_real_roots` is the only header face in the set that returns a *certificate* result, yet it has no `GateReport` — the completeness claim is a bool, not a record of the Sturm count that proved it.

**Proposal — T-06 + T-04 (reused).** Derive `point_exact` and `ok()`; gate the completeness claim.

```cpp
// BEFORE — include/symmath/solver/root_isolation.hpp:52-84
struct IsolatedRealRoot { RationalInterval interval; bool point_exact = false; };
struct RootIsolationResult {
  std::vector<IsolatedRealRoot> roots; bool complete = false;
  RootIsolationRefusal refusal = RootIsolationRefusal::None;
  FailureKind failure = FailureKind::None; std::size_t evaluations = 0;
  SYMMATH_API bool ok() const { return refusal == RootIsolationRefusal::None; }
};
```

```cpp
// AFTER (sketch)
// IsolatedRealRoot loses point_exact: point_exact() is derived from interval.lo == interval.hi (T-04 —
//   the bool and the interval cannot disagree). RootIsolationOptions gains try_make: negative caps refused.
// RootIsolationResult gains GateReport proof (T-06): gate "Sturm count closes the real line" —
//   complete() becomes proof.all_proven(); ok() becomes failure == None && refusal == None (not refusal alone).
// Budget exhaustion becomes FailureKind::BudgetExhausted (E-01), not the shared ResourceLimit.
```

**Short-term impact.** `point_exact` becomes a derived method; `ok()` gains the `failure` check. **Long-term impact.** The isolation certificate becomes the reference for "completeness is a gate" (P-02). **Alternatives.** Keep the bool — rejected: `lo == hi` already encodes it. **Risk.** Low. **Priority / effort:** P1 / S.

## 50. solver/solve.hpp (318 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `ReductionResult.resolved()` value-only (`solve.hpp:127`); `empty()` lossy (`:183`); `*_report` out-param (`:301,340`).

**What it does.** Declares the exact equation-solving core: `SolveMode`, `SolveDomain`, `SolveStatus`, `SolveRefusal`, `ClosedFormPolicy`, `SolveOptions`, `ReductionResult`, `SolutionSet`, `SolveProvenance`, and `solve` / `solve_one` / `solve_values` / `solve_values_report` / `reduce_equations` / `find_instance` / `find_instance_report`. The header's design is that there is one kernel (`solve`, returning the rich `SolutionSet`) and thin projections, with `SolveProvenance` distinguishing published values, proven absence, refusal, and partial search.

**Concerns.** (a) `solve.hpp:165-195`: `SolutionSet` carries `solutions`, `status`, `conditions`, `failure`, `origin` and `refusal` — `empty()` (:167) is documented as "não distingue prova de ausência de busca parcial", and `proven_empty()` (:183) requires `status == Complete && failure == None && solutions.empty()`, so a caller who reads `empty()` alone gets the lossy answer the header warns about. (b) `solve.hpp:110-121`: `ReductionResult.resolved()` is `!statement.is_null()` — it ignores `status` and `failure`, so a `Partial` reduction with a non-null statement reads as resolved. (c) `solve.hpp:230-265`: `solve_values` and `find_instance` are documented as "lossy projections" whose `*_report` siblings carry provenance via a `SolveProvenance&` out-param — the report channel is an out-parameter, not a return value, so a caller who forgets the `_report` variant silently loses provenance. (d) `solve.hpp:130-160`: `SolveOptions` is a public aggregate whose `mode`, `domain` and `closed_form` interact ("Complete ⇒ conjunto completo com condições") — the interaction is documented in a comment, and `ClosedFormPolicy::Auto` is a router whose fallback order (Cardano → Ferrari → RootOf) is not visible from the header.

**Proposal — T-05 + T-06 (reused).** Make the projections return provenance; gate the completeness claim.

```cpp
// BEFORE — include/symmath/solver/solve.hpp:165-195, 230-265
struct SolutionSet {
  std::vector<std::vector<Replacement>> solutions; SolveStatus status = SolveStatus::Unknown;
  Assumptions conditions; FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified; SolveRefusal refusal = SolveRefusal::None;
  SYMMATH_API bool empty() const { return solutions.empty(); }
  SYMMATH_API bool proven_empty() const { return status == SolveStatus::Complete && failure == FailureKind::None && solutions.empty(); }
};
SYMMATH_API std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
                                                 const std::vector<Expression>& unknowns,
                                                 const Assumptions& assumptions = {}, const SolveOptions& options = {});
```

```cpp
// AFTER (sketch)
// SolutionSet gains GateReport proof (T-06): gates "search complete", "conditions closed", "closed form proven".
//   proven_empty() becomes proof.all_proven() && solutions.empty(); empty() is renamed has_no_solutions() —
//   the lossy reading is no longer available under a misleading name.
// solve_values / find_instance return ProjectionResult { values; SolveProvenance provenance; } —
//   provenance is a return value, not an out-param (T-05 / E-03); the lossy variants become deprecated shims.
// ReductionResult.resolved() requires status == Complete && proof.all_proven() (P-02).
```

**Short-term impact.** `empty()` and the two projection faces change shape; `solve()` itself is unchanged. **Long-term impact.** The solve core becomes the reference for "proven absence" across the solver. **Alternatives.** Keep the out-param provenance — rejected: it is the only out-param report channel in the set. **Risk.** Medium: `solve_values` is used by presentation code. **Priority / effort:** P1 / M.

## 51. symmath.hpp (83 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** STILL OPEN — `symmath.hpp` omite 15 headers (incl. novo `finite_sum.hpp`); ordem append-only pós-`status.hpp` (`:72-84`) intacta.

**What it does.** The single entry point: includes `core/*` (attributes, assumptions, complexity, constants, equivalence, failure, expression, format, head, index, identifier, integer, machine_precision, rational_value, node identity/properties/descriptor, free_symbols, serialization, node_invariants, symbol), then `calculus` (differentiate, integrate, limit, series, sum_product), `algebra` (complex, expand, factor, polynomial, groebner, rational, simplify, structural, trigonometric), `engine` (composition, definitions, limits, traversal, patterns, rules), `linalg` (matrix, solve, eigen, linear_programming), `numeric` (value, transcendent, roots, integrate, sum, ode, optimize), `solver/numeric.hpp`, `solver/solve.hpp`, and `engine/status.hpp`, followed by append-only additions `numeric/ode_advanced.hpp` and `solver/ode_families.hpp`.

**Concerns.** (a) **The umbrella omits 14 of the 51 files in scope**: `algebra/parity.hpp`, `calculus/continuity.hpp`, `calculus/rational_shape.hpp`, `calculus/vector_ops.hpp`, all four `inequalities/*`, `linalg/vector_geometry.hpp`, `numeric/result.hpp`, `solver/algebraic.hpp`, `solver/ode_exact.hpp`, `solver/recurrence.hpp`, `solver/root_isolation.hpp`. A consumer including only `symmath.hpp` cannot call `parity()`, `analyze_rational()`, `reduce_inequality()`, `ode_solve_exact()`, `solve_linear_recurrence()` or `isolate_real_roots()` — the "single entry point" claim (line 3) is false for a quarter of the public surface, and `engine/status.hpp`'s catalogue (§24) does not notice. (b) `symmath.hpp:1-83`: the include order is append-only by history (core, calculus, algebra, engine, linalg, numeric, solver), not by dependency — `calculus/vector_ops.hpp` includes `linalg/matrix.hpp` and `solver/ode_families.hpp` includes `solver/ode_exact.hpp`, neither of which is included before it, so a consumer that includes `symmath.hpp` gets them only transitively through other headers. (c) `symmath.hpp:69-83`: the two append-only additions are included *after* `engine/status.hpp`, so `Operation` (§24) cannot enumerate `ode_advanced`/`ode_families` faces — the catalogue lags the umbrella by construction.

**Proposal — S-13 (new) + X-09.** Make the umbrella complete and measurable.

```cpp
// BEFORE — include/symmath/symmath.hpp:22-83 (excerpt)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/calculus/sum_product.hpp"
// ... (no parity, continuity, rational_shape, vector_ops, inequalities/*, vector_geometry, result, algebraic, ode_exact, recurrence, root_isolation)
```

```cpp
// AFTER (sketch)
// S-13: include every public header in dependency order (core -> algebra -> engine -> calculus ->
//   linalg -> numeric -> inequalities -> solver), append-only in the sense that no existing include moves
//   relative to its dependents; the 14 missing headers are added in one batch.
// X-09 contract test: enumerate include/symmath/**/*.hpp (excluding core/) and assert each is included
//   by symmath.hpp (string search) and that declared_operations() covers each public face — the omission
//   fails the build instead of drifting silently.
```

**Short-term impact.** 14 includes added; no API change. **Long-term impact.** The umbrella is a real entry point, and §24's catalogue becomes checkable against it. **Alternatives.** Keep the umbrella partial and document "include the header directly" — rejected: that is the current state and it already hid the omission. **Risk.** Low: additive includes only. **Priority / effort:** P1 / S.

## 52. calculus/finite_sum.hpp (60 LOC) — NEW in revalidation

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`):** NEW FILE — no original proposal (landed
> `14f44a3f`, L-FS, after the 27/dez baseline). Not counted in the 51 above. It already
> repeats two cross-cutting patterns: `FiniteSumOutcome.failure = FailureKind::NotSupported`
> (`finite_sum.hpp:38`, E-05) and `FiniteSumCertificate.verified` bare bool (`:32`); it is
> also omitted from `symmath.hpp` (S-13). No proposal for it was written in the original
> pass; its audit belongs to a future per-file section, not to a revalidation marker.

## Verification

- Inventory: `find include/symmath -type f -not -path '*/core/*' | sort` = **51 files, 8,411 LOC**. This document has one section per file, §§1-51, in that order.
- Every section states what the file does, gives `file:line` concerns, and gives a concrete proposal (before snippet, before/after sketch, short- and long-term impact, alternatives, risk, priority/effort). No file is a no-proposal file: every header in this set has at least one code-grounded concern.
- New proposal IDs (registered above and in the tracker): **T-27, T-28, T-29, T-30, T-31, S-12, S-13, C-10, E-08, X-09**. Reused: T-03, T-04, T-05, T-06, T-09, T-10, T-12, S-02, S-03, S-04, C-01, C-03, C-04, P-01, P-02, P-03, E-01, E-02, E-03, E-04, E-05, X-01, X-02, X-03, X-04.
- Files left unread: **none** (51/51 read completely; files over 200 lines in 200-line chunks).
- Only `docs/architecture/modules/include-others.md` and `docs/architecture/trackers/include-others.md` were written. No production or test code was modified, and no other architecture document (including `FILE_TRACKER.md`) was edited. Pre-existing working-tree state was preserved.

