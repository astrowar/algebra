# Module: `include/symmath/` (97 files, 17268 LOC — revalidado 28/dez/2026, HEAD `bb67dd42`; ver § Revalidação no fim)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, branch `v2`, versão 0.5.0 — `CMakeLists.txt:17`, `bb67dd42`).**
> Esta nota e a seção `## Revalidação 28/dez/2026` no fim do documento são **anexos de status**:
> a análise original de 27/dez/2026 (baseline `0587f932`/`0b1b0750`) **não foi reescrita**.
> Inventário atual (medição por `wc -l` em 28/dez): **97 arquivos / 17.268 LOC** (era 95 / 13.825):
> `core/` 45 arquivos / 5.964 LOC, `calculus/` 9 / 3.436, `algebra/` 10 / 1.687,
> `engine/` 7 / 1.514, `solver/` 7 / 1.593, `numeric/` 9 / 1.381, `linalg/` 5 / 835,
> `inequalities/` 4 / 774, `symmath.hpp` 1 / 84. Novos desde a baseline:
> `calculus/finite_sum.hpp` e `core/logic.hpp` (`git diff --name-status 0587f932 HEAD -- include/`:
> 46 arquivos alterados, +3.515/−50 linhas). **Resultado resumido: das 11 propostas
> substantivas revalidadas, 10 seguem STILL OPEN (5 com progresso parcial), 1 SUPERSEDED
> (S-05 — decisão D-15 de congelar `esp32/`; a migração em si segue aberta) e 0
> totalmente IMPLEMENTED** — nenhum tipo `GateReport`/`PublishResult`/`RootSet`/`ZeroPolicy`/
> `VerifiedExpression`/`ResourceBudget` existe em `include/`, `src/` ou `tests/`. Decisões
> D-09 (estático/header-only) e D-10 (remover `src/` do include público) foram **registradas**
> em `Decisoes.md` §8 (`f1e4170b`) mas **não executadas** (`CMakeLists.txt:221` ainda `PUBLIC …/src`,
> `src/core/identifier.hpp` ainda 0 bytes). Detalhes, file:line atuais e commits: seção final.

Public headers only. The code is declarations; the architectural
defects here are *shapes* — result structs that carry `failure` +
loose bools, defaults that lie, and enums that must be edited in N
places.

## (a) Data model (header shapes)

| Shape | Where | Defect |
|---|---|---|
| Result struct with `FailureKind failure` + `bool` flags | `solver/solve.hpp` (`SolutionSet`, `ReductionResult`), `solver/ode_exact.hpp` (`SymbolicOdeResult`, `SymbolicIvResult`), `calculus/series.hpp`, `calculus/limit.hpp`, `linalg/eigen.hpp`, `numeric/result.hpp` | bool flags (`residual_verified`, `determined`, `implicit_form`) do not say which gate produced them. **T-05/T-06.** |
| `failure` default `NotSupported` | `linalg/eigen.hpp:31`, `numeric/*`, `solver/numeric.hpp:36,81`, `calculus/series.hpp:136,190` | "Not implemented" is the *zero value* of a result — a default-constructed result looks like a refusal, which is honest, but it also means "not proven" and "not tried" wear the same default. Distinguish via **E-01** (`NotProven` vs `NotSupported`). |
| `ok` + `reason` enum | `solver/ode_exact.hpp:144` (`OdeClassificationResult`) | Good pattern — `reason` is typed and `ok` is derived in spirit. Extend this pattern to other faces instead of `const char* reason`. **E-02.** |
| Append-only refusal enums | `solver/solve.hpp:52` (`SolveRefusal`), `calculus/integrate.hpp` (`IntegrationRefusal`), `core/proof_origin.hpp` | The house's best pattern. Every new face should get one; `FailureKind` alone is not enough (**E-01/E-02**). |
| `*_report` out-param provenance | `solver/solve.hpp:255-285` (`SolveProvenance`), `core/failure.hpp:71` (`FrontierReport`) | Good, but the lossy sibling (`solve_values`, `find_instance`) remains the first overload. **T-05.** |
| `Operation` / `OdeClass` / `SpecialFunction` registries | `engine/status.hpp`, `solver/ode_exact.hpp` | Single-source name tables (good). `FnKind` (in `core/expression.hpp`) lacks the same discipline — **T-08**. |

## (b) State

No header-level mutable state. `SYMMATH_API` declarations only.
`identifier_generator.hpp` is explicitly stateless. Good.

## (c) Boundaries

- **Additive-only public headers** (house rule, repeated in
  `failure.hpp` and `proof_origin.hpp` comments). All proposals in
  this analysis respect it: new enums/values append, new structs are
  added beside old ones, migrations move callers in batches.
- `symmath.hpp` (83 LOC umbrella) includes everything — no
  modular inclusion discipline, but that is a build/embedded concern
  (gc-sections), not a type-safety one. The esp32 build uses
  `slim_stubs.cpp` instead.
- **esp32 mirror boundary (separate from host headers).**
  `esp32/repl_cardputer_slim/src/lib/inc/symmath/` duplicates the
  public headers. Measured: of 130 `src/` files that have a mirror,
  only **6 are byte-identical** (`identifier.hpp`,
  `identifier_generator.cpp`, `index.cpp`, `numeric_value.cpp`,
  `proof_origin.cpp`, `traversal.cpp`); 124 differ — and the
  differences are *not* just embedded guards: `esp32`'s
  `solve.cpp` uses a different node API (`NodeType::Symbol`,
  `FnKind::EvEqual`) from the host (`identity_of(AtomicNodeType::Symbol)`,
  `relation_kind_of`), i.e. esp32 is a **divergent fork**, not a
  generated mirror. Any type introduced in host headers (T-01…T-12)
  must be decided for esp32 *explicitly* (port, stub, or feature-flag)
  or the fork silently drifts further. See **S-05**. Do not
  hand-sync files; generate or conformance-test (see TEST_STRATEGY).

## (d) Proof / validation contracts

- `ProofOrigin` (7 values, default `Unverified`) is the vocabulary;
  `residual_verified` bools are the de-facto channel. Headers should
  move from bool to `GateReport` (T-06) — this is the header-level
  change that makes all other modules' proof handling uniform.
- `series.hpp:136` comment: "`FailureKind::NotSupported` — motivo
  nominal da recusa/ausência" — the header itself acknowledges the
  kind is nominal, not diagnostic. E-01 fixes the vocabulary.

## (e) Testability

- Headers are testable via the `contract_*` test binaries
  (`tests/`). Every proposed header type should ship with a
  contract test asserting the invariant (e.g. `RootSet` cannot
  construct with `multiplicity == 0`; `VerifiedFamily` cannot
  construct without a `GateReport`).
- The `FnKind` registry `static_assert` (T-08) is a compile-time
  test that runs on every build — the cheapest gate in this set.

## Per-file findings (by sub-directory)

| Sub-directory | Files | Finding | Proposal |
|---|---|---|---|
| `core/` (44) | `expression.hpp` (1441), `failure.hpp`, `failure_matrix.hpp`, `proof_origin.hpp`, `error.hpp`, `trap.hpp`, `node/*`, `assumptions.hpp`, `equivalence.hpp`, `serialization.hpp`, `interval.hpp` | see `core.md` | E-01, T-08, T-06, T-10 |
| `solver/` (7) | `solve.hpp` (exemplar `SolveRefusal`/`SolveProvenance`), `ode_exact.hpp` (best `OdeClassificationResult`), `ode_families.hpp`, `algebraic.hpp`, `numeric.hpp`, `recurrence.hpp`, `root_isolation.hpp` | `SymbolicOdeResult` bool proof; `NotSupported` defaults | T-05, T-06, E-01 |
| `calculus/` (8) | `integrate.hpp` (exemplar), `series.hpp`, `limit.hpp`, `differentiate.hpp`, `rational_shape.hpp`, `continuity.hpp`, `sum_product.hpp`, `vector_ops.hpp` | `IntegrationResult` is the template; others lag | T-05, T-06, E-01 |
| `algebra/` (10) | `parity.hpp` (`verified` bool), `factor.hpp`, `simplify.hpp`, `expand.hpp`, `polynomial.hpp`, `rational.hpp`, `groebner.hpp`, `complex.hpp`, `structural.hpp`, `trigonometric.hpp` | proof bools; no gate report | T-06, C-03 |
| `engine/` (7) | `status.hpp` (exemplar registry), `rules.hpp`, `patterns.hpp`, `composition.hpp`, `limits.hpp`, `definitions.hpp`, `traversal.hpp` | two-field success tests | T-06, T-12 |
| `linalg/` (5) | `eigen.hpp`, `solve.hpp`, `matrix.hpp`, `linear_programming.hpp`, `vector_geometry.hpp` | `NotSupported` default; `ProofOrigin` asserted, not gate-derived | T-06, E-01 |
| `numeric/` (9) | `result.hpp`, `value.hpp`, `integrate.hpp`, `ode.hpp`, `ode_advanced.hpp`, `roots.hpp`, `sum.hpp`, `optimize.hpp`, `transcendent.hpp` | three-field success; `NotSupported` defaults | T-06, E-01 |
| `inequalities/` (4) | `analysis.hpp` (`Sign` good), `inequality.hpp`, `inequality_solve.hpp`, `transformations.hpp` | `resolved()` hides completeness; `reason` string | T-06, E-02 |
| `symmath.hpp` (1) | umbrella | no modular discipline (build concern only) | — |

## Before / after (headers)

```cpp
// BEFORE — include/symmath/solver/ode_exact.hpp:164-176
struct SymbolicOdeResult {
  Expression family;
  bool implicit_form = false;
  std::vector<Identifier> constants;
  bool residual_verified = false;          // which gates? unknown
  ProofOrigin origin = ProofOrigin::Unverified;
};
// AFTER — T-05 / T-06 (sketch, additive)
struct SymbolicOdeResult {
  Expression family;
  ...
  GateReport proof;                        // residual, basis_count, domain — each named
  ProofOrigin origin = ProofOrigin::Unverified;  // derived from proof, not asserted
};
```

**Impacts.** Header changes are additive-only and therefore safe
when sequenced: add `GateReport`/`PublishResult`/`RootSet` types
first, migrate one result struct at a time, keep old fields until
all callers move. **Alternatives:** change `FailureKind` in place
(renumber) — rejected: breaks published literals (DEC-35); change
`SolutionSet` shape — rejected: pinned by goldens; introduce a
parallel "v2" API — rejected: two truths, the exact defect this
analysis exists to remove. **Effort/priority:** T-08 `S`/`P0`;
T-06 `M`/`P1`; E-01 `L`/`P1`; S-05 `L`/`P2` (esp32 decision needed).

---

## Revalidação 28/dez/2026 (HEAD `bb67dd42`) — anexo de status (análise original acima preservada)

Método: leitura dos headers atuais em `include/symmath/`, `grep` por tipo/flag, e
`git log --oneline -- <file>` / `git diff 0587f932 HEAD -- include/` para evidência.
Sem build, sem alteração de código/testes. Baseline original: 27/dez/2026, HEAD
`0587f932`/`0b1b0750`. Intervalo: 92 commits `0b1b0750..HEAD` (51 tocando `include/`);
versões no intervalo: `0.5.0` → `0.6.0` (`573918a4`) → rollback `0.4.3` (`622b7596`)
→ `0.5.0` (`bb67dd42`, ordem direta do dono, superfícies `CMakeLists.txt`/`README.md`/`src/engine/status.cpp:28`).

**Aviso de colisão de IDs:** os `T-05`/`T-06`/`T-08` fechados em `docs/PENDENCIAS.md:206-209`
(auditoria de suporte de famílias, fuzz de `deserialize`/accessors, `docs/simplification_hypotheses.md`)
são **itens diferentes** das propostas `T-05`/`T-06`/`T-08` deste documento (canal `*_report`,
`GateReport`, registro `FnKind`). Os fechamentos do `PENDENCIAS.md` **não** implementam as propostas daqui.

### Inventário revalidado (28/dez/2026, `wc -l`)

| Sub-dir | Arquivos | LOC | Δ vs. doc original (27/dez) |
|---|---|---|---|
| `core/` | 45 | 5.964 | 44 → 45 (`+core/logic.hpp`); `expression.hpp` 1.441 → 1.534 |
| `calculus/` | 9 | 3.436 | 8 → 9 (`+calculus/finite_sum.hpp`) |
| `algebra/` | 10 | 1.687 | inalterado em contagem |
| `engine/` | 7 | 1.514 | inalterado em contagem |
| `solver/` | 7 | 1.593 | inalterado em contagem |
| `numeric/` | 9 | 1.381 | inalterado em contagem |
| `linalg/` | 5 | 835 | inalterado em contagem |
| `inequalities/` | 4 | 774 | inalterado em contagem |
| `symmath.hpp` | 1 | 84 | 83 → 84 (`+logic.hpp`, `1478795b`) |
| **Total** | **97** | **17.268** | 95 / 13.825 → **97 / 17.268** (+2 arquivos, +3.443 LOC) |

### Verificação file:line (original → atual)

| Afirmação original | Veredito | Evidência atual (28/dez) |
|---|---|---|
| `linalg/eigen.hpp:31` default `NotSupported` | **Confirmado (linha +1)** | `include/symmath/linalg/eigen.hpp:32` `FailureKind failure = FailureKind::NotSupported;` (`EigenResult:30-39`) |
| `solver/numeric.hpp:36,81` defaults `NotSupported` | **Confirmado, exato** | `include/symmath/solver/numeric.hpp:36` (`BoundedValue`) e `:81` (`BoundedRootsOutcome`); `last` commit `git log -- include/symmath/solver/numeric.hpp` sem mudança de default |
| `calculus/series.hpp:136,190` defaults + comentário "motivo nominal" | **Confirmado, deslocado** | `include/symmath/calculus/series.hpp:156` (`SeriesSumOutcome`, comentário "motivo nominal da recusa/ausência"), `:210` e `:240` (outros defaults `NotSupported`) |
| `solver/ode_exact.hpp:144` `OdeClassificationResult` (ok+reason) | **Confirmado, deslocado** | `include/symmath/solver/ode_exact.hpp:150-155` (`ok` + `OdeClassificationReason reason`, enum em `:123`); declaração `classify_ode_equation` em `:164` |
| Before/After `ode_exact.hpp:164-176` (`SymbolicOdeResult`) | **STILL OPEN** | Estrutura agora em `include/symmath/solver/ode_exact.hpp:170-180`: `implicit_form` `:172`, `residual_verified` `:178`, `ProofOrigin::Unverified` `:179` — **sem `GateReport`**; acrescidos `status`/`conditions`/`failure` (`:175-177`) |
| `solver/solve.hpp:52` `SolveRefusal` | **Confirmado, deslocado** | `include/symmath/solver/solve.hpp:75-80` (append-only, `solve_refusal_name()` `:87`); `SolutionSet` `:157-168` com `refusal` tipado |
| `solver/solve.hpp:255-285` `SolveProvenance`, lossy primeiro | **Parcialmente mitigado; STILL OPEN** | `SolveProvenance` `:272-276`; `solve_values` `:287` **antes** de `solve_values_report` `:301`, e `find_instance` `:327` **antes** de `find_instance_report` `:340` — ambos com `@note Projeção lossy: use …_report` |
| `core/failure.hpp:71` `FrontierReport` | **Confirmado, deslocado** | `include/symmath/core/failure.hpp:74-83` (`failure` default `None` `:76`, `const char* reason` `:77`) |
| `ProofOrigin` 7 valores, default `Unverified` | **Confirmado** | `include/symmath/core/proof_origin.hpp:30-41` (7 valores, append-only); 18 defaults `ProofOrigin::Unverified` em `include/` (ex.: `ode_exact.hpp:179`, `solve.hpp:163`) |
| `FailureKind` default `NotSupported` em `numeric/*` | **Confirmado** | 34 defaults `FailureKind::NotSupported` em `include/` (ex.: `numeric/ode_advanced.hpp:99,151,180,204`, `numeric/roots.hpp:37,69`, `linalg/solve.hpp:58,78,90,101,128,219,236`); `FailureKind` continua com **4 valores** (`core/failure.hpp:38-43`) — sem `NotProven`/`NotImplemented` (`grep NotProven` vazio) |
| `core/expression.hpp` `FnKind` sem disciplina | **Parcialmente mitigado** | `FnKind` `include/symmath/core/expression.hpp:123-209`; catálogo único interno `src/internal/fn_catalog.hpp` + `src/internal/fn_catalog.cpp` (`df58bac1`) e `fn_kind_of`/`fn_kind_name` (`expression.hpp:221,227`) — **sem `static_assert`** em header público |
| `symmath.hpp` 83 LOC, inclui tudo | **SUPERSEDED (premissa falsa hoje)** | `include/symmath/symmath.hpp` 84 LOC: 59 includes diretos de 96 headers; **78/96 alcançáveis** via includes transitivos; **18 inalcançáveis** (ver proposta umbrella abaixo) |
| `esp32/` espelho: 130 `src/` com mirror, 6 byte-idênticos; fork divergente | **Confirmado; piorou na métrica de byte-idêntico** | `esp32/repl_cardputer_slim/src/lib/inc/`: 74 headers, **1 byte-idêntico** (`core/api.hpp`) de 74 comuns; `esp32/.../core/expression.hpp:29` ainda `enum class NodeType`, `src/lib/src/solver/solve.cpp` ainda `NodeType::Symbol` / `FnKind::EvEqual` |
| `identifier_generator.hpp` stateless | **Confirmado** | `include/symmath/core/identifier_generator.hpp:5` ("sem estado global nem contador mutável"), classe em `:19` |
| `SYMMATH_API` só em aliases etc. (`complexity.hpp:16`, `composition.hpp:31`) | **Confirmado e expandido** | `SYMMATH_API using` também em `engine/composition.hpp:34,37,40`, `engine/rules.hpp:56`, `linalg/solve.hpp:35`; `core/api.hpp:27-44` já trata o macro como vazio em build estático/header-only (D-09, ver abaixo) |
| `algebra/parity.hpp` `verified` bool; `calculus/integrate.hpp` exemplar | **Confirmado** | `include/symmath/algebra/parity.hpp:42` `bool verified = false;`; `include/symmath/calculus/integrate.hpp:112` `IntegrationRefusal`, `:164` `IntegrationResult` |
| `inequalities/…` `resolved()` esconde completude; `reason` string | **Confirmado** | `include/symmath/inequalities/inequality_solve.hpp:53` `resolved()` só exige `failure == None`; 84 ocorrências `const char* reason` em 25 headers de `include/symmath/` |
| `engine/` two-field success tests | **Confirmado** | `include/symmath/engine/composition.hpp:164-169` (`converged` + `failure` + `reason`); `engine/definitions.hpp:159-169` `RewriteOutcome` idem |
| `numeric/result.hpp` três campos de sucesso | **Confirmado** | `include/symmath/numeric/result.hpp:53` `NumericalResult`, `converged()` `:71-73` (valor + `NumericStatus::Converged` + `failure == None`); ponte aditiva `results_from_*` `:86-121` (D-11 parcial), **nenhum retorno migrado** |

### Status por proposta (IMPLEMENTED / STILL OPEN / SUPERSEDED)

| # | Proposta (original) | Veredito | Evidência / progresso parcial |
|---|---|---|---|
| 1 | **T-06** — `GateReport`/`PublishResult`/`RootSet`/`VerifiedFamily`, migrar result structs um a um (incl. Before/After de `SymbolicOdeResult`) | **STILL OPEN** | `grep GateReport\|PublishResult\|RootSet\|VerifiedFamily` vazio em `include/`, `src/`, `tests/`. `residual_verified` segue `bool` em `ode_exact.hpp:178`; `algebra/parity.hpp:42` e 20+ `bool verified` em `calculus/vector_ops.hpp:431…` seguem sem gate report. Alternativas rejeitadas no original (renumerar `FailureKind`, mudar `SolutionSet`, API "v2") continuam sem uso. |
| 2 | **T-05** — canal `*_report` de proveniência; lossy não deve ser o primeiro overload | **STILL OPEN** (progresso parcial) | Faces `*_report` existem (`solve_values_report` `solve.hpp:301`, `find_instance_report` `:340`, `SolveProvenance` `:272`); política decidida em `Decisoes.md` D-06. **Mas** o overload lossy continua declarado primeiro (`:287` antes de `:301`; `:327` antes de `:340`). `grep` de `*_report` em `include/` é amplo — canal existe, ordem/migração não fecharam. |
| 3 | **E-01** — distinguir `NotProven` de `NotSupported` em `FailureKind` | **STILL OPEN** | `core/failure.hpp:38-43`: apenas `None`, `NotSupported`, `InvalidArgument`, `ResourceLimit`. `grep NotProven` vazio em todo o repo. 34 defaults `NotSupported` mantidos (ver tabela acima). Mitigação parcial: `failure_matrix.hpp` (norma de motivos, regra 3) e enums tipados por família reduzem ambiguidade sem tocar o enum. |
| 4 | **E-02** — estender padrão `ok` + `reason` tipado (ex.: `OdeClassificationResult`) às demais faces | **STILL OPEN** (progresso parcial) | Exemplar intacto (`ode_exact.hpp:150-155`). Novas faces tipadas surgiram (`SolveRefusal` `solve.hpp:75`, `IntegrationRefusal` `integrate.hpp:112`, `SeriesSumStatus` `series.hpp:151`, `ProjectionStatus` `solve.hpp:270`, `FixConstantsVerdict` `ode_exact.hpp:212-`); **mas** 84 `const char* reason` em 25 headers (ex.: `inequalities/analysis.hpp:75,109,152…`, `engine/composition.hpp:169`). |
| 5 | **Refusal enums append-only para cada nova face** | **STILL OPEN** (progresso parcial) | Padrão documentado como norma em `core/failure_matrix.hpp` regra 4 (famílias tipadas usam enum + `*_name()`, `reason == nullptr`); `SolveRefusal`/`IntegrationRefusal` append-only. Não é universal: faces novas como `calculus/finite_sum.hpp:38` e `calculus/vector_ops.hpp` seguem com default `NotSupported` + `bool verified` / `const char* reason`. |
| 6 | **T-08** — registro `FnKind` de fonte única + `static_assert` em build | **STILL OPEN** (progresso parcial) | Fonte única parcial: `src/internal/fn_catalog.hpp`/`fn_catalog.cpp` (`df58bac1`, dono único) + `fn_kind_of`/`fn_kind_name`/`catalog_fn_names` (`expression.hpp:221-232`). **Faltam**: `static_assert` no header e registro público (catálogo vive só em `src/internal/`); o teste `internal_fn_catalog` citado nos comentários do catálogo **não existe mais** na árvore (removido em `7febeaa7`, flattening em `8aa4bd7d`). Não confundir com `T-08` de `PENDENCIAS.md:209` (hipóteses de simplificação, fechado). |
| 7 | **T-12** — `ResourceBudget` tipado (caps) | **STILL OPEN** | `grep ResourceBudget` vazio. Existe `ResourceLimits` (`engine/limits.hpp:36`, usado em `solve.hpp:110`) — estrutura de limites por chamada, não o tipo `ResourceBudget` do sketch (`docs/architecture/TYPES_AND_STATES.md` §T-12). |
| 8 | **C-03** — `ZeroPolicy` como parâmetro | **STILL OPEN** | `grep ZeroPolicy` vazio em `include/`/`src/`. Só `ZeroTest` (`linalg/solve.hpp:35`) — tipo distinto. |
| 9 | **T-10** — tipos branded (`VerifiedExpression`, `MatrixIndex`) | **STILL OPEN** | `grep VerifiedExpression\|MatrixIndex` vazio. `Matrix::at` 1-based segue documentado em `linalg/matrix.hpp` (D-14 parcial em `Decisoes.md`). |
| 10 | **S-05** — decisão `esp32/`: portar, stub ou flag para cada tipo novo | **SUPERSEDED** (decisão) — migração **STILL OPEN** | Decisão registrada: congelar a cópia embarcada em trilha própria (`Decisoes.md` §8 D-15; migração só por esforço dedicado via `esp32/sync_nolib_ui.sh`). Portanto a moldura original "gerar ou conformance-test" foi **substituída** por congelamento deliberado. Residuo aberto: `esp32/.../core/expression.hpp:29` ainda `NodeType`; 73/74 headers divergem; nenhum novo tipo deste doc foi portado/stubado por regra explícita. |
| 11 | **Umbrella `symmath.hpp`** — disciplina modular de inclusão | **STILL OPEN** (premissa superseded) | Premissa original ("inclui tudo") já falsa: 59 diretos, 78 transitivos. **18 headers inalcançáveis** a partir de `symmath.hpp`: `algebra/parity.hpp`, `calculus/{continuity,finite_sum,rational_shape,vector_ops}.hpp`, `core/{failure_matrix,gaussian_value,interval,numeric_core}.hpp`, `inequalities/{analysis,inequality,inequality_solve,transformations}.hpp`, `linalg/vector_geometry.hpp`, `numeric/result.hpp`, `solver/{algebraic,recurrence,root_isolation}.hpp`. Adições para faces novas **landaram** (ex.: `ode_families.hpp` `symmath.hpp:84`, `logic.hpp` `:31` em `1478795b`), mas faces inteiras (toda `inequalities/`) seguem fora. |

**Contagem:** 11 propostas — **10 STILL OPEN** (5 com progresso parcial: #2, #4, #5, #6, #11), **1 SUPERSEDED** (#10, decisão), **0 totalmente IMPLEMENTED**. Progresso parcial **não** foi contado como implementado: nenhum dos tipos novos do sketch existe.

### Itens de contexto (não contam nas 11 propostas acima)

- **D-09 (estático/header-only): decisão SUPERSEDED/registrada, execução STILL OPEN.** `Decisoes.md` §8 (commit `f1e4170b`): suporte oficial atual = estático/header-only; `shared` só volta após saneamento de `SYMMATH_API` em aliases/campos. `core/api.hpp:27-44` já condiciona `SYMMATH_EXPORT` a `SYMMATH_BUILD_SHARED` (macro nunca definida em `CMakeLists.txt` — `grep BUILD_SHARED` vazio) e `SYMMATH_API using` persiste (`complexity.hpp:16`, `composition.hpp:31`).
- **D-10 (`src/` no include público): decisão registrada, execução STILL OPEN.** `Decisoes.md` §8 D-10: remover `src/` da interface pública, preservando includes privados de testes. Hoje `CMakeLists.txt:221` `target_include_directories(symmath PUBLIC … ${CMAKE_CURRENT_SOURCE_DIR}/src)` e `src/core/identifier.hpp` segue 0 bytes (sombra de `include/symmath/core/identifier.hpp`).
- **Q-05 (varredura de documentação pública): IMPLEMENTED.** `8825d31d` (Doxygen `@details` em `src`+`include`) e `a6758fd6` (Q-05 fechado, famílias `algebra`/`internal`/`inequalities`/`engine`); `@details` presente em todos os headers exceto `core/api.hpp`, `core/node/node_family.hpp`, `core/node/node_identity_fwd.hpp` (metadados sem funções). Não é proposta deste documento — é contexto que melhora a superfície verificada acima.
- **(e) Testabilidade:** binários `contract_*` existem (`tests/core_serialization_test.cpp`, `tests/node_identity_intrafamiliar_test.cpp`, `tests/ode_advanced_contract_test.cpp`…), mas nenhum pode assertar invariante de `GateReport`/`RootSet`/`VerifiedFamily` — tipos inexistentes (#1).
- **(b)/(c) Estado e additive-only:** sem estado mutável em headers (verificado); regra additive-only segue pinada nos comentários de `proof_origin.hpp:13-20`, `failure.hpp:62`, `symmath.hpp:74-84` (blocos APPEND-ONLY).
- **Prioridade/esforço original** (T-08 `S`/`P0`, T-06 `M`/`P1`, E-01 `L`/`P1`, S-05 `L`/`P2`): mantidos; T-08 e S-05 perderam urgência parcial pela mitigação registrada (#6, #10), T-06/E-01 seguem exatamente como no original.
