# Module: `src/solver/` (18 files, 18,399 LOC)

> **Revalidação 28/dez/2026 (HEAD bb67dd42, branch v2, versão 0.5.0)** —
> Revalidação documental contra a árvore atual (sem builds; só leitura de
> código e `git log --oneline -- <file>`). A análise original de 27/dez/2026
> (baseline 0587f932/0b1b0750) está **preservada abaixo sem reescrita**;
> esta revalidação apenas (a) refresca o inventário/LOC no topo,
> (b) acrescenta marcadores de status por proposta/concern e (c) anexa a
> tabela-resumo de revalidação no fim. Veredictos: **IMPLEMENTED**
> (com commit/evidence), **STILL OPEN** (com `file:line` atual) ou
> **SUPERSEDED/OBSOLETE** (com motivo).
>
> **Resultado: 17 seções com proposta primária (§1–§10, §12–§18): 0
> IMPLEMENTED, 17 STILL OPEN, 0 SUPERSEDED.** Concerns secundários: 1
> SUPERSEDED (`half_of`, `root_isolation.cpp`, via 77c5feac →
> `detail::rat_half`); os demais secundários (E-01/E-04/E-05, T-02/C-02
> em §8, E-01 em §9, prova em §10) seguem **STILL OPEN**. Capacidades
> novas desde a baseline (Euler-Cauchy genérico `afa85b2c`, D_ν
> escalado/simbólico `9063dd99`/`e830ace6`, recorrências ordens 1–3
> `953d4755`/`b30b1897`, Laplace `cc34f049`) são features, não
> implementação destas propostas arquiteturais — onde tocaram um
> concern, o marcador diz isso.
>
> **Inventário refrescado (`wc -l src/solver/*`, HEAD bb67dd42):**
> `algebraic.cpp` 233 · `cardano_detail.cpp` 857 · `cardano_detail.hpp`
> 198 · `numeric.cpp` 235 · `ode_classify.cpp` 1811 · `ode_common.cpp`
> 121 · `ode_common.hpp` 90 · `ode_exact.cpp` 4131 · `ode_families.cpp`
> 1414 · `ode_special.cpp` 2312 · `ode_special.hpp` 24 ·
> `recurrence.cpp` 1314 · `root_isolation.cpp` 336 · `solve.cpp` 2962 ·
> `solve_detail.cpp` 1039 · `solve_detail.hpp` 246 · `trig_solve.cpp`
> 1051 · `trig_solve.hpp` 25 — **total 18 arquivos, 18,399 LOC**
> (baseline do documento: 14,961 LOC; 12 arquivos tocaram entre
> 0587f932 e HEAD; 0 commits desde a baseline em `algebraic.cpp`,
> `cardano_detail.hpp`, `numeric.cpp`, `ode_special.hpp`,
> `solve_detail.hpp`, `trig_solve.hpp`).

Per-file architectural analysis, documentation only. Every file found by
`find src/solver -type f | sort` was read completely before its section was
written (large files in 200-line chunks). No production or test code was
modified; pre-existing working-tree modifications were preserved untouched.
The previous module-level overview is superseded by the per-file sections
below; its central findings are retained here in per-file form with line
evidence from the current code.

## Method and conventions

- **Data model / opaque `Expression` vs typed:** whether a value records how
  it was produced, or consumers must re-inspect trees.
- **State lifetime:** attempt state that must not leak across deflations,
  retries, or sub-problems.
- **Boundary signatures forcing callers to invent failure kinds:** `bool` /
  `std::nullopt` / `std::optional` returns that erase *why* a call failed.
- **FailureKind misuse:** in particular `ResourceLimit` used for "not proven",
  "incomplete", or "not supported" (see `ERROR_TAXONOMY.md`).
- **Canonical-form duplication:** several local "prove zero / dedup / key"
  implementations that can drift.
- **Proof-as-bool:** a single `bool` hiding which gate failed.
- **Testability:** whether the invariant is a field a test can assert, or only
  inferable from downstream behaviour.

Recent fixes are built on, not redone: `find_roots` per-polynomial `tried`
scope (`solve.cpp:447`), `characteristic_basis` dedup (`ode_exact.cpp:1426-1470`),
Cardano canonical keys / binomial-cyclotomic fallback (`ode_exact.cpp:1538-`,
`1820-2045`), and even-quartic complex `y` (`cardano_detail.cpp:464-510`).

## Proposal ID registry

Reused from the consolidated catalogues (do not redefine; see the cited file):

| ID | Proposal | Source |
|---|---|---|
| T-01 | `ClosedFormRoot` variant | TYPES_AND_STATES.md |
| T-02 | `RootSet` (distinct → multiplicity) | TYPES_AND_STATES.md |
| T-03 | `CanonicalKey` + `DistinctSet` | TYPES_AND_STATES.md |
| T-04 | `DensePoly` invariant wrapper / `Polynomial<Rational>` | TYPES_AND_STATES.md |
| T-05 | `PublishResult<T>` / `VerificationReport` | TYPES_AND_STATES.md |
| T-06 | `GateReport` / `ProofReport` | TYPES_AND_STATES.md |
| T-07 | `AttemptScope` / per-attempt RAII state | TYPES_AND_STATES.md |
| T-11 | `OdeBasis` + generalized `RootProof` | TYPES_AND_STATES.md |
| T-12 | `ResourceBudget` (typed caps) | TYPES_AND_STATES.md |
| S-01 | Deflation loop as explicit state machine | TYPES_AND_STATES.md |
| S-02 | Publish pipeline `Propose → Verify → Publish/Refuse` | TYPES_AND_STATES.md |
| S-03 | Fallback cascade as ordered strategy chain | TYPES_AND_STATES.md |
| C-01 | Single canonicalization entry | TYPES_AND_STATES.md |
| C-02 | Radical key normalization, extracted | TYPES_AND_STATES.md |
| C-04 | Dedup discipline: sort before `unique`, or `DistinctSet` | TYPES_AND_STATES.md |
| P-01 | Proof as derived report, not asserted flag | TYPES_AND_STATES.md |
| P-02 | Completeness requires a constructive count | TYPES_AND_STATES.md |
| E-01 | Split `ResourceLimit` (append-only) | ERROR_TAXONOMY.md |
| E-02 | Gate/reason reporting: typed reasons, not `const char*` | ERROR_TAXONOMY.md |
| E-03 | One attempt-failure shape (`AttemptResult`) | ERROR_TAXONOMY.md |
| E-04 | Numeric stop reasons are not resources | ERROR_TAXONOMY.md |
| E-05 | `NotSupported` defaults on result structs | ERROR_TAXONOMY.md |
| X-01 | Property tests for pure kernels | TEST_STRATEGY.md |
| X-02 | Coverage matrix: class × order × root type | TEST_STRATEGY.md |
| X-03 | Mutation testing of the solver | TEST_STRATEGY.md |

New IDs assigned here only for proposals that do not fit the above
(registered also in `docs/architecture/trackers/src-solver.md`):

| New ID | Proposal | First used in |
|---|---|---|
| T-13 | `AlgebraicWitness`: separate mathematical identity from isolation witness | §1 algebraic.cpp |
| T-14 | `NumericProjection`: typed real-only projection of numeric roots | §4 numeric.cpp |
| T-15 | `TrigCompleteness`: completeness proof carrier for trig families | §17 trig_solve.cpp |
| T-16 | `QuadraticField<Q(√D)>`: field type owning discriminant `D` | §12 recurrence.cpp |
| C-05 | Single residual-zero oracle with domain/assumptions and gate report | §6 ode_common.cpp |
| S-06 | Classification as a decision value (no `out&` mutation) | §5 ode_classify.cpp |
| X-06 | Dispatch-order / completeness property tests for `solve` routes | §14 solve.cpp |

---

### 1. `src/solver/algebraic.cpp`

**What it does.** Implements the `AlgebraicNumber` domain: parsing only
`pow(q, 1/n)` radicals, reducing them by repeated exact rational roots
(`minimal_radical_form`), isolating the positive root of `x^e − q` by
deterministic fixed-depth bisection, and comparing two algebraic numbers by
refining isolation intervals until they are disjoint. It also provides the
`AlgebraicRefusal` / `AlgebraicOrder` name tables. All arithmetic goes
through `canon_rat_*` and the exact integer-root helpers.

**Concerns (evidence).**
- *Identity conflated with witness:* `AlgebraicNumber::equals`
  (`algebraic.cpp:129-133`) requires `polynomial_ == other.polynomial_` **and**
  `lower_ == other.lower_ && upper_ == other.upper_`. Two numbers with the
  same minimal polynomial but different bisection witnesses are therefore
  "not equal" — equality is a property of the proof artefact, not of the
  number. `algebraic_compare` (`algebraic.cpp:192-230`) then copies both
  numbers into `working_left` / `working_right` and refines the mutable
  copies, so the witness is both identity and scratch state.
- *Magic budgets, proof-as-budget:* `kIsolationDepth = 80`
  (`algebraic.cpp:17`, used at `:85`) and `kSeparationBudget = 512`
  (`algebraic.cpp:208`) are bare constants; exhausting the second returns
  `BudgetExhausted` (`:229`), which is honest, but the caller cannot tell
  whether the budget was a bisection-depth policy or a separation policy.
  This is the T-12 shape.
- *Assumed invariant:* `to_expression` (`algebraic.cpp:119-127`) comments
  that the leading coefficient is always `1` because `normalize_integer_poly`
  keeps it positive — a convention the type does not enforce; a future caller
  constructing a non-normalized polynomial would silently emit a wrong
  radicand.

**Proposal T-13 — `AlgebraicWitness` separation (new).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `AlgebraicWitness` em
> `src/solver/` (grep vazio). `AlgebraicNumber::equals` ainda compara
> `lower_/upper_` (`algebraic.cpp:129-133`); `kIsolationDepth = 80`
> (`:17`, usado `:85`) e `kSeparationBudget = 512` (`:208`,
> `BudgetExhausted` `:229`) intactos; `algebraic_compare` ainda refina
> cópias `working_left/right` (`:206-226`); `to_expression` ainda
> assume líder 1 por comentário (`:119-127`). 0 commits em
> `algebraic.cpp` desde 0587f932.

```cpp
// BEFORE — algebraic.cpp:129-133 (identity includes the witness)
bool AlgebraicNumber::equals(const AlgebraicNumber& other) const {
  if (polynomial_ != other.polynomial_) return false;
  return lower_ == other.lower_ && upper_ == other.upper_;
}
```

```cpp
// AFTER (sketch) — identity is the minimal polynomial; witness is a replaceable proof
struct AlgebraicWitness { Rational lower, upper; std::size_t depth; };  // refine() -> new witness
struct AlgebraicNumber { std::vector<Integer> polynomial; AlgebraicWitness witness; };
bool operator==(const AlgebraicNumber&, const AlgebraicNumber&);  // polynomial_ only
AlgebraicCompareResult algebraic_compare(const AlgebraicNumber&, const AlgebraicNumber&);
//     builds fresh AlgebraicWitness copies internally; never mutates the inputs' witnesses
```

- Short-term: keep `equals` behaviour behind a compatibility wrapper during
  migration; `algebraic_compare` already works on copies, so it moves
  unchanged onto the new type.
- Long-term: "same number" and "same proof" are different questions; tests
  assert identity on polynomial alone (X-01) and separation on witness width.
- Alternatives: keep witness comparison but add a tolerance — rejected,
  intervals are exact rationals; comparing by polynomial alone without a
  witness type — rejected, bisection state would still leak into the value
  type.
- Risk: low; additive type split, one public function signature unchanged.
- Priority: P1. Effort: S.

### 2. `src/solver/cardano_detail.cpp`

**What it does.** Cardano/Ferrari primitives for exact solving: rational-root
probing by divisor candidates, cubic depression and the three discriminant
branches, even quartics by the quadratic in `y = x²`, Ferrari via a rational
resolvent root, exhaustive integer quadratic-factor search for quartics, and
the `PolyStructure` certificate. It owns the radical-sign decision used by
even quartics and the squarefree radical handling in `signed_sqrt` callers.

**Concerns (evidence).**
- *Unsorted `std::unique` (latent dedup bug):* `even_quartic_roots`
  (`cardano_detail.cpp:506`), `shift_roots` (`:559`), and
  `ferrari_from_resolvent_root` (`:580`) call `std::unique` without a
  preceding sort. `unique` only removes adjacent duplicates; the lists are
  safe only if the two quadratic factor root lists happen to interleave
  identically (both ascending from `quadratic_roots`). `cubic_multiple_roots`
  (`:391`) does sort first — the inconsistency is the tell. C-04 applies
  verbatim.
- *Proof-as-bool / whole-result failure:* `even_quartic_roots`
  (`:491-510`) returns `std::nullopt` for three distinct situations: a
  complex `y` that `append_complex_y_roots` (`:466-488`) cannot handle, a
  sign-unknown radical when `real_only` (`sign_unknown` flag, `:503-507`),
  and a non-even input. The caller (`solve.cpp:316-321`) cannot distinguish
  "no even-quartic shape" from "shape matched, proof failed". `append_y_roots`
  (`:421-462`) reports sign-unknown as a bare `bool` return.
- *Opaque root lists:* every producer returns `std::vector<Expression>`
  (`cubic_three_real_roots`, `even_quartic_roots`, `ferrari_*`); how a root
  was produced (trig, radical, complex pair) is lost and must be re-derived
  by tree inspection (T-01). `probe_rational_root` (`:216-268`) does the
  opposite well — `RationalProbe::capped` separates "proven absence" from
  "budget cut" — and should be the model for the quartic producers.

**Proposal C-04 — sort-before-`unique` / `DistinctSet` (reused, P0).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Os três sites continuam
> com `std::unique` sem sort prévio: `cardano_detail.cpp:506`
> (`even_quartic_roots`), `:559` (`shift_roots`), `:580`
> (`ferrari_from_resolvent_root`); só `cubic_multiple_roots` ordena
> antes (`:390-391`). Sem `DistinctSet`/`CanonicalKey` em
> `src/solver/` (grep vazio). 3 commits desde a baseline
> (604ed856, 6ebb9f7e, 277e1c1a) — nenhum tocou estes sites.

```cpp
// BEFORE — cardano_detail.cpp:506 (and :559, :580)
out.erase(std::unique(out.begin(), out.end()), out.end());
```

```cpp
// AFTER (sketch) — DistinctSet (T-03) canonicalizes on insert; duplicates impossible
DistinctSet<Expression> out;                 // insert() dedups by CanonicalKey
out.add(...);                                // +/- pairs from each y, any order
return out.values();                         // sorted by CanonicalKey, deterministic
```

- Short-term: replace the three sites mechanically; no behaviour change
  except that non-adjacent duplicates are now actually removed.
- Long-term: dedup stops depending on the accidental ordering of
  `quadratic_roots`; the same helper serves `solve.cpp:201-235` and
  `ode_exact.cpp` consumers.
- Alternatives: keep `unique` but add `internal::small_sort` before it —
  accepted as a one-day stopgap (it is what `:391` already does), rejected
  as the end state because the call sequence is still forgettable.
- Risk: low; X-03 dedup mutants (drop the sort) become killable by a
  `DistinctSet` permutation property (X-01).
- Priority: P0. Effort: S.

> **Revalidação 28/dez/2026 — STILL OPEN (secundário).**
> `even_quartic_roots` ainda `std::optional<std::vector<Expression>>`
> (`cardano_detail.cpp:491-510`): `nullopt` para não-even, `y` complexo
> não tratável (`append_complex_y_roots`, `:466-488`) e sinal
> desconhecido sob `real_only`; `append_y_roots` ainda retorna `bool`
> (`:427`). Sem `AttemptResult`/`GateReport` em `src/solver/`.
>
> Secondary: migrate `even_quartic_roots` to an `AttemptResult` (E-03) carrying
`GateReport` (T-06) distinguishing shape / sign-unknown / complex-`y`
failure — P1, M, under T-01/T-06; not a separate ID.

### 3. `src/solver/cardano_detail.hpp`

**What it does.** Private declarations for the Cardano/Ferrari layer:
`RationalProbe`, `DepressedCubic` / `CubicCase`, even-quartic and Ferrari
entries, `RationalQuarticFactorization`, the `PolyStructure` certificate
enum, and `dense_to_expression`. It defines `RationalTriedSet` as
`flat_ordered_map<Rational, Rational>` (a set encoded as a key-to-itself
map) and documents the soundness claims behind `PolyStructure` in detail.

**Concerns (evidence).**
- *Set-as-self-map:* `cardano_detail.hpp:33`
  (`using RationalTriedSet = flat_ordered_map<Rational, Rational>;`) makes
  "membership" an insert of a pair; call sites write
  `tried.insert({*probe.root, *probe.root})` (`solve.cpp:447` area,
  `cardano_detail.cpp:719-728`). The shape is documented and justified
  (avoiding `_Rb_tree`), but the type does not say "set", and nothing
  prevents a caller from inserting mismatched pairs.
- *Attempt state is a parameter, not a scope:* `probe_rational_root`
  takes `const RationalTriedSet& tried` (`cardano_detail.hpp:44-46`) and
  `certify_polynomial_structure` declares `RationalTriedSet tried;`
  (`cardano_detail.cpp:719`) outside its deflation loop while
  `find_roots` scopes it inside (`solve.cpp:447`). The header gives no
  indication which lifetime each caller must use — the exact lifetime
  defect fixed in `solve.cpp` (T-07/S-01).
- *`PolyStructure` conflates proof kinds:* the enum (`cardano_detail.hpp:170-180`)
  mixes proven facts (`Irreducible`, `HasQuadraticFactor`) with
  resource/deferral states (`Capped`, `UnprovenAtThisDegree`). It is a good
  enum, but it is not a `GateReport` (T-06): a caller cannot tell whether
  `Capped` was a divisor-scan cap or a factor-search cap.

**Proposal T-07 — `DeflationAttempt` RAII owner (reused, P0).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `DeflationAttempt`
> (grep vazio). `RationalTriedSet` ainda
> `flat_ordered_map<Rational, Rational>` (`cardano_detail.hpp:33`) e
> `probe_rational_root` ainda toma `const RationalTriedSet& tried`
> (`cardano_detail.hpp:50-52`); `find_roots` ainda escopa `tried`
> dentro do laço (`solve.cpp:468-469`, correto) e
> `certify_polynomial_structure` ainda declara `tried` fora do laço
> (`cardano_detail.cpp:719-721`). `cardano_detail.hpp`: 0 commits
> desde a baseline.

```cpp
// BEFORE — cardano_detail.hpp:44-46 / callers manage `tried` lifetime by hand
RationalProbe probe_rational_root(const DensePoly& poly, const RationalTriedSet& tried,
                                  std::size_t trial_limit);
//   solve.cpp:447  solver_detail::RationalTriedSet tried;   // inside loop — correct
//   cardano_detail.cpp:719  RationalTriedSet tried;         // outside loop — caller decides
```

```cpp
// AFTER (sketch) — attempt owns its tried set; destruction discards it
class DeflationAttempt {
 public:
  RationalProbe probe(const DensePoly& poly, std::size_t trial_limit);  // fresh tried per attempt
  void note_tried(const Rational& root);                                // records into owned set
};  // no `tried` parameter anywhere; lifetime is lexical
using RationalProbeSet = std::vector<Rational>;  // or a named Set<Rational> wrapper
```

- Short-term: `find_roots` and `certify_polynomial_structure` become
  one-line changes; `RationalTriedSet` becomes a private detail of the
  attempt class.
- Long-term: "reset on retry" is structural; a future retry loop cannot
  re-introduce the pre-fix accumulation by forgetting a declaration.
- Alternatives: manual `tried.clear()` at loop top — rejected, it is the
  bug's sibling and still forgettable; keep the self-map but document —
  rejected, documentation did not prevent the original bug.
- Risk: low; S-01 checklist already demonstrated in `solve.cpp`.
- Priority: P0. Effort: S.

### 4. `src/solver/numeric.cpp`

**What it does.** The numeric projection layer: `bounded_roots[_outcome]`
wraps the exact `n_roots` sweep, `bracketed_root` expands a bracket around a
rational estimate and bisects, `definite_integral` wraps adaptive Simpson,
and `approximation_of` converts a `BoundedValue` back to an `Approximation`.
Failure travels in additive `failure` / `status` / `bound` fields on
`BoundedValue`, and only real witnesses are projected.

**Concerns (evidence).**
- *Silent discarding of complex witnesses:* `bounded_roots_outcome`
  (`numeric.cpp:153-155`) computes `purely_real` and `continue`s past any
  root with a non-zero imaginary part, with no count or flag recording that
  witnesses were dropped. The header comment admits the real-only
  projection, but downstream cannot distinguish "no roots" from "roots
  existed, all complex".
- *First-failure aggregation:* `numeric.cpp:137-142` keeps only the first
  `swept.failure` when `aggregate == FailureKind::None`; later equations'
  failures are erased. `aggregate` conflates `InvalidArgument`,
  `NotSupported`, and budget cuts into one `FailureKind`.
- *Wrong kind for a budget/seed failure:* `bracketed_root`
  (`numeric.cpp:189-205`) maps `SeedStatus::NoBracket` (64 doubling rounds
  exhausted — a resource/seed failure) to `FailureKind::InvalidArgument`,
  and `NotSampleable` to `NotSupported`, although neither is an argument
  error. This is E-01/E-04 territory: stop reasons are not resources, and
  resources are not invalid arguments.
- *Lossy defaults:* `interval_of` (`numeric.cpp:44-54`) returns a
  default-constructed `BoundedValue` when the approximation is not
  trustworthy; `definite_integral` (`numeric.cpp:222-232`) returns a bare
  `absent` default when bounds are not rational/double. Default-constructed
  results are indistinguishable from genuine refusals (E-05).

**Proposal T-14 — `NumericProjection` (new).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `NumericProjection`
> (grep vazio). Discarte silencioso de complexos intacto em
> `numeric.cpp:153-155` (`purely_real` + `continue`, sem contador);
> agregação first-failure em `:149`
> (`aggregate == FailureKind::None`); `NoBracket` →
> `FailureKind::InvalidArgument` (`:185-188`) e `NotSampleable` →
> `NotSupported` (`:179-184`); `interval_of` default em `:44-54` e
> `definite_integral` default `absent` em `:196-220`. `numeric.cpp`:
> 0 commits desde a baseline.

```cpp
// BEFORE — numeric.cpp:153-155 (witnesses vanish without a trace)
const bool purely_real = root.im.value.is_zero() && root.im.error.is_zero() &&
                         root.im.bound == BoundKind::Rigorous;
if (!purely_real) continue;
```

```cpp
// AFTER (sketch) — projection is a value that counts what it dropped
struct NumericProjection {
  std::vector<BoundedValue> real_roots;
  std::size_t complex_witnesses_dropped = 0;      // recorded, not silently skipped
  std::vector<GateResult> gates;                  // T-06: per-equation, not first-failure-only
};
NumericProjection project_real_only(const RootsResult& swept);   // pure, testable
```

- Short-term: `bounded_roots_outcome` keeps its signature and fills the
  projection counters; `bracketed_root` gains a `BudgetExhausted` (E-01)
  mapping for `NoBracket` instead of `InvalidArgument`.
- Long-term: "real-only projection" is a named, queryable operation; a
  caller that wants complex roots calls `n_roots` directly, as the header
  already advises.
- Alternatives: add an `im` slot to `BoundedValue` — rejected, the public
  header is outside this module's scope and the real-only contract is
  deliberate; keep first-failure aggregation but log — rejected, logging is
  not a queryable channel.
- Risk: medium; `BoundedRootsOutcome` shape is additive-only, so migration
  is one producer at a time.
- Priority: P1. Effort: M.

> **Revalidação 28/dez/2026 — STILL OPEN (secundários E-04/E-05).**
> Sem split de `Halt` nem defaults `NotSupported` em `numeric.cpp`
> (mesmas evidências de `:44-54`, `:179-188`, `:196-220` acima).
>
> Secondary: E-04 (split numeric `Halt` values) and E-05 (non-`NotSupported`
defaults) apply here and are tracked in the registry.

### 5. `src/solver/ode_classify.cpp`

**What it does.** Classifies an ODE equation into an `OdeSpec` for
`ode_solve_exact`: first a syntax-bound linear collection
(`collect_ode_terms`, with Leibniz/product-rule pre-expansion and disguise
folding), then detectors in a fixed order — direct integration, constant
coefficients, Cauchy-Euler, Hermite/Airy/parametric second-order, first-order
linear — and finally a first-order fallback (exact, linear-by-slope,
separable, Bernoulli, homogeneous). It never publishes a family; it only
labels.

**Concerns (evidence).**
- *Mutated `out&` with redundant `ok`:* every detector takes
  `OdeClassificationResult& out` (`decide_ode_class_direct` `:755`,
  `decide_ode_class_cauchy_euler` `:815`, `decide_ode_class` `:879`) and
  sets both `out.ok = true` and `out.reason`. `ok` is derivable from
  `reason`, but nothing enforces that; a detector that sets `reason`
  without `ok` (or vice versa) would be silently wrong. `classify_ode_equation`
  (`:1542-1550`) then checks `if (!out.ok)` to run the first-order fallback,
  so the redundancy is load-bearing.
- *Duplicate structural helpers:* `ode_classify_monomial` / `collect_factors`
  / `fold_disguises` / `distribute` are re-implemented locally with
  `ode_classify_` prefixes, while `residual_zero_basic` (from
  `ode_common`) is the only shared proof helper. The local duplication is
  largely justified (classification must not canonicalize the equation
  away), but `ode_classify_contains_symbol` / `mentions_symbol` style
  helpers exist in several spellings.
- *Reason vocabulary is the only failure channel:* refusal reasons are
  good (`OdeClassificationReason`, `:40-64`), but `cond_nonzero` travels as
  a side field on the result (`:755` direct-leader path) rather than as
  part of a decision, and `CoefficientUnsupportedForm` vs
  `OrderOrTermUnsupported` (`decide_ode_class` tail) is chosen by
  `all_rational` alone.

**Proposal S-06 — classification decision value (new).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `ClassificationDecision`
> (grep vazio). Detectores ainda tomam `OdeClassificationResult& out`
> e setam `out.ok = true` + `out.reason` separadamente —
> `decide_ode_class_direct` `ode_classify.cpp:842`,
> `decide_ode_class_cauchy_euler` `:1014`, `decide_ode_class` `:1027`
> (e ~20 sites de `out.ok = true`, ex. `:861`, `:883`, `:946`, `:1066`).
> A novidade desde a baseline é só a capacidade: detector Euler
> generalizado (`:899-948`) via `try_normalize_euler_coeffs`
> (`afa85b2c`) — a forma `out&` foi preservada.

```cpp
// BEFORE — ode_classify.cpp:879-916 (mutation + redundant flag)
void decide_ode_class(OdeClassificationResult& out, const OdeTermCollection& collection, ...) {
  ...
  out.ok = true;                                  // and separately:
  out.reason = OdeClassificationReason::ConstantCoefficients;
  out.spec.kind = OdeClass::ConstantCoefficients;
}
```

```cpp
// AFTER (sketch) — decision is a value; `ok` is derived, never stored
struct ClassificationDecision {
  OdeSpec spec;                                   // present iff accepted
  OdeClassificationReason reason;                 // always present, accepted or not
  std::optional<Expression> cond_nonzero;         // travels with the decision
  bool accepted() const { return spec.kind != OdeClass::Unspecified; }
};
ClassificationDecision decide_ode_class(const OdeTermCollection&, const Expression&);
```

- Short-term: detectors return `std::optional<ClassificationDecision>`;
  `classify_ode_equation` chains them with `||` instead of mutating a
  shared result.
- Long-term: a classification is inspectable and testable as a value
  (X-02 classification row); the first-order fallback is a second stage
  over the same decision type.
- Alternatives: keep `out&` but add a debug assert `ok == (reason != ...)` —
  rejected, it detects the bug at runtime only; return `bool` + out-param
  for `reason` only — rejected, that is today's shape with the flag removed
  but the mutation kept.
- Risk: medium; the fallback chain must preserve detector order exactly
  (goldens are byte-pinned).
- Priority: P1. Effort: M.

### 6. `src/solver/ode_common.cpp`

**What it does.** Shared ODE helpers extracted from a header: `nth_derivative`
(iterated `differentiate`), `integrable_step` (resolved and Closed/Conditional),
`residual_zero_basic` (prove zero by `full_simplify`, then by `expand`),
`collect_ids` (binder-aware, first-occurrence, deduped), and
`fresh_constants` (deterministic `C#k` generation avoiding a scope).

**Concerns (evidence).**
- *Proof-as-bool, no domain:* `residual_zero_basic` (`ode_common.cpp:29-34`)
  takes only the candidate; it cannot prove an identity that holds only
  under `Assumptions` (e.g. `x > 0` for fractional powers) and it discards
  which of its two strategies (plain vs expanded) proved zero. Callers that
  need a domain proof re-implement their own `proof_zero`
  (`ode_special.cpp:1002-` adds three fixed-point rounds under a domain)
  or `residual_is_zero` (`ode_exact.cpp` adds monomial combining,
  power normalization, and an equivalence oracle).
- *Unbounded loop:* `nth_derivative` (`:15-19`) iterates `differentiate`
  `order` times with no budget; a huge `order` from an untrusted spec is
  only stopped by the caller.
- *Out-param accumulation:* `collect_ids` (`:42-46`) appends to a caller
  vector with a linear `std::find` dedup — O(n²) and a hidden contract
  ("pass an empty vector, or it accumulates"). `fresh_constants`
  (`:48-63`) rebuilds `taken` from the scope on every call.

**Proposal C-05 — single residual-zero oracle (new).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `prove_zero`/
> `ZeroProof`/`GateReport` em `src/solver/` (grep vazio).
> `residual_zero_basic` ainda `bool` de 2 estratégias sem domínio
> (`ode_common.cpp:33-37`); `nth_derivative` ainda sem orçamento
> (`:15-19`); `collect_ids` ainda out-param com `std::find` linear
> (`:42-46`). A única adição compartilhada desde a baseline é o
> `try_normalize_euler_coeffs` (`ode_common.cpp:44-`, `afa85b2c`) —
> normalização Euler, não oráculo de zero unificado.

```cpp
// BEFORE — ode_common.cpp:29-34 (two strategies, no domain, no gate record)
bool residual_zero_basic(const Expression& candidate) {
  if (candidate.is_null()) return false;
  if (expr_equal(full_simplify(candidate), number(0))) return true;
  return expr_equal(full_simplify(expand(candidate)), number(0));
}
```

```cpp
// AFTER (sketch) — one oracle, domain-aware, gate-reported (T-06)
struct ZeroProof { GateReport gates; bool proven() const; };   // gates: Plain, Expanded, Domain, Oracle
ZeroProof prove_zero(const Expression& candidate, const Assumptions& domain = {});
// residual_zero_basic(e) becomes a thin wrapper: prove_zero(e).proven()
```

- Short-term: `ode_families.cpp:197` `residual_zero` and
  `ode_special.cpp` `proof_zero` delegate to `prove_zero` with their
  domains; behaviour is preserved because each strategy is tried in the
  same order.
- Long-term: "what proved zero?" is a field, and adding a strategy
  (radical key, C-02) happens once instead of in four files.
- Alternatives: keep `bool` helpers and document each one's strength —
  rejected, that is the current state and it produced the drift; make
  `prove_zero` return only `bool` with the domain — rejected, it keeps
  proof-as-bool.
- Risk: medium; `proof_zero`'s fixed-point rounds are deliberately
  stronger than `residual_zero_basic` and must remain available as a
  strategy, not be folded away.
- Priority: P1. Effort: M.

### 7. `src/solver/ode_common.hpp`

**What it does.** Private declarations only for the shared ODE helpers:
`nth_derivative`, `integrable_step`, `residual_zero_basic`, `collect_ids`,
and `fresh_constants`, with Doxygen documentation of the binder-aware and
deterministic-freshness contracts. Bodies live in `ode_common.cpp`.

**Concerns (evidence).**
- *Signature lacks the domain:* `residual_zero_basic` is declared at
  `ode_common.hpp:48-53` taking only `const Expression& candidate`. The
  missing `Assumptions` parameter is a header-level design decision, not a
  body bug — every domain-dependent proof in the module therefore
  re-implements its own zero check (see §6).
- *Out-param and lifetime in the contract:* `collect_ids` (`:55-60`)
  declares an `out` vector to fill, and `fresh_constants` (`:62-68`)
  returns pairs; both are fine, but the header's doc for `fresh_constants`
  promises "deterministic and without a global counter" — a lifetime
  guarantee that is only enforceable if no other file re-implements the
  generator (one does: `ode_families.cpp:222` `fresh_constant_pair`).
- *`bool` predicate in the public shape:* `integrable_step` (`:40-45`)
  returns `bool`, so a caller that needs "resolved but Conditional" vs
  "resolved but not Closed" must re-inspect `IntegrationResult` itself.

**Proposal C-05 (header part; same ID as §6).**

> **Revalidação 28/dez/2026 — STILL OPEN (mesma proposta de §6).**
> `ode_common.hpp:48-53` ainda declara só
> `bool residual_zero_basic(const Expression& candidate)` — sem
> `Assumptions`, sem `prove_zero`. `collect_ids` out-param em
> `:55-60` e `fresh_constants` em `:62-68` intactos; o duplicado
> `fresh_constant_pair` segue em `ode_families.cpp:225` (ver §9).
> Único acréscimo: `EulerCoeffNormalization`/`try_normalize_euler_coeffs`
> (`ode_common.hpp:70-90`, `afa85b2c`).

```cpp
// BEFORE — ode_common.hpp:48-53
bool residual_zero_basic(const Expression& candidate);
```

```cpp
// AFTER (sketch) — domain-aware, gate-reported; old name kept as wrapper
ZeroProof prove_zero(const Expression& candidate, const Assumptions& domain = {});
bool residual_zero_basic(const Expression& candidate);   // == prove_zero(c).proven()
```

- Short-term: header change only; bodies follow in §6.
- Long-term: all ODE families share one zero-proof vocabulary and one
  freshness contract; `fresh_constants` becomes the only generator.
- Alternatives: keep the `bool` header and add a second domain-aware
  overload — rejected, two names for one oracle is the duplication this
  proposal removes.
- Risk: low for the header (additive overload + wrapper); the real risk is
  in migrating callers, tracked in §6.
- Priority: P1. Effort: S (header) / M (migration).

### 8. `src/solver/ode_exact.cpp`

**What it does.** The symbolic ODE core: a local monomial-combining residual
prover (`expand_monomials`, `combined_coefficients_vanish`,
`residual_is_zero`), direct integration, separable, first-order linear,
constant coefficients (homogeneous via characteristic roots, binomial and
cyclotomic fallbacks, non-homogeneous by variation of parameters),
Cauchy-Euler, Clairaut, Riccati, autonomous, parametric coefficients, and
Hermite eigenfunctions, plus the IVP layer. It is the largest file in the
module (3,435 LOC).

**Concerns (evidence).**
- *Proof-as-bool publish with in-place mutation:* `publish_basis`
  (`ode_exact.cpp:1791-1806`) mutates `SymbolicOdeResult& result` and
  returns `bool`; on failure it clears `result.family`. The caller
  (`:2004-2014`, `:2018-2025`) then has to clear `result.constants` itself
  and retry fallbacks. The function's own comment admits independence of
  the basis is unproven while `residual_verified = true` is set — a `bool`
  cannot express "residual proven, independence unchecked" (T-06/P-01).
- *Parallel vectors with a hand-checked invariant:* `binomial_basis`
  (`:1820-1863`) returns `basis` and `proofs` as two vectors with the
  invariant `basis.size() == proofs.size()` checked at the end; the same
  function returns `false` for a dozen distinct reasons (shape, rational
  coefficient, middle coefficient non-zero, size mismatch). `BinomialProof`
  (`:1810-1819`) is a `bool is_pair` union reused for the binomial theorem
  and for the cyclotomic prime fallback (`:1925-1965`), whose proof shape
  differs (ρ = 1, angle `2πk/p`).
- *Occurrence-vs-distinct, fixed locally:* `characteristic_basis`
  (`:1426-1470`) uses a linear `processed_roots` scan with `expr_equal` to
  skip duplicate occurrences; `euler_characteristic_basis` (`:2588-2640`)
  duplicates the pairing logic without the dedup, and adds a multiplicity-1
  fallback by counting distinct roots when substitution fails. Both are
  T-02 / P-02 cases; the fix in one function does not generalize.
- *Canonical key by presentation:* `cardano_residual_is_zero`
  (`:1538-1730`) sorts `others` by `format()` (`:1682-1690` area) to build
  keys — presentation, not structure. The squarefree radical normalization
  is now correct for the measured cases (the recent fix), but the key
  construction is still local to this one checker (C-02).
- *FailureKind misuse at scale:* 17 `ResourceLimit` sites in this file
  alone (grep count), most of them "residual did not prove" or "root
  structure not proven" — proof failures, not budgets (E-01). The file
  header (`:10`) even documents the conflation.

**Proposal T-11 + T-06 + S-02 — `OdeBasis` and publish as a value (reused).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `OdeBasis`/
> `PublishResult` (grep vazio). `publish_basis` ainda `bool` mutando
> `SymbolicOdeResult&` e limpando `result.family` (`ode_exact.cpp:1879-1892`);
> `binomial_basis` ainda retorna `basis`/`proofs` paralelos com
> `basis.size() == proofs.size()` conferido ao fim (`:1908-1950`);
> `characteristic_basis` ainda usa `processed_roots` linear
> (`:1514-1557`) e `euler_characteristic_basis` ainda duplica o
> pareamento sem dedup de ocorrência (`:2726-2770`, `consumed` bool).
> `cardano_residual_is_zero` ainda ordena por `format()`
> (`:1769-1770`). `FailureKind::ResourceLimit`: 17 ocorrências em
> `ode_exact.cpp` (mesma contagem da baseline; `NotProven`: 0).

```cpp
// BEFORE — ode_exact.cpp:1791-1806
bool publish_basis(const OdeSpec& spec, const Expression& family,
                   const Expression& variable, SymbolicOdeResult& result) {
  if (!constant_coeffs_residual_proven(spec, family, variable)) {
    result.family = Expression();             /* sem prova: nada publicado */
    return false;
  }
  result.family = family;
  result.residual_verified = true;            /* independence: unproven, but no field says so */
  result.status = SolveStatus::Generic;
  return true;
}
```

```cpp
// AFTER (sketch) — publish is a value; basis carries its own invariant
class OdeBasis {                               // construction asserts size == order, distinctness
  OdeBasis(std::vector<ClosedFormRoot> roots, std::vector<RootProof> proofs);  // T-01
};
PublishResult<VerifiedFamily> publish_basis(const OdeSpec&, const OdeBasis&,
                                            const Expression& variable) {
  GateReport gates = GateReport{{.residual = verify(...), .basis_count = basis.size() == order,
                                 .independence = GateStatus::Unchecked}};
  if (!gates.all_proven()) return PublishResult::refused(gates);   // no partial write
  return PublishResult::published(VerifiedFamily{...}, gates);     // T-05
}
```

- Short-term: migrate `publish_basis` first (one caller family, plus the
  binomial/cyclotomic `*_fallback_publish` functions); `basis`/`proofs`
  vectors become one `OdeBasis` at the `binomial_basis` boundary.
- Long-term: basis-count completeness (P-02) is enforced by construction;
  "which gate failed" is a field a test can assert (X-01/X-03), and
  `ResourceLimit` sites migrate to `NotProven` under E-01 in the same
  batch.
- Alternatives: return `std::pair<bool, GateReport>` — rejected, still a
  bare bool in disguise; keep parallel vectors plus a final assert —
  rejected, that is the current shape and it produced the
  `processed_roots` workaround.
- Risk: high (largest file, most goldens); mitigate by migrating one
  publish site at a time and keeping `SolutionSet`/`SymbolicOdeResult`
  layouts unchanged.
- Priority: P1. Effort: L.

> **Revalidação 28/dez/2026 — STILL OPEN (secundários T-02/C-02).**
> Sem `RootSet`/`ClosedFormRoot` (grep vazio); o dedup de
> `characteristic_basis` (`ode_exact.cpp:1528-1536`) não se generalizou
> para `euler_characteristic_basis` (`:2726-`); a chave por `format()`
> de `cardano_residual_is_zero` (`:1769-1770`) segue local a esse
> checker.
>
> Secondary: T-02 `RootSet` for `characteristic_basis` consumers (P0) and
C-02 extraction of the radical key from `cardano_residual_is_zero` (P1) are
tracked here; neither needs a new ID.

### 9. `src/solver/ode_families.cpp`

**What it does.** ODE families outside the core: exact differential,
homogeneous first-order (via separable reduction plus lost-line recovery),
Bernoulli, local power series, the declared-absent Laplace IVP face, and
logistic. It also publishes the family/method/problem-type/support-status
name tables and `ode_family_of_class` / `ode_family_support_status`.

**Concerns (evidence).**
- *Duplicated single-owner helpers:* `residual_zero` (`ode_families.cpp:197`)
  is a one-line wrapper over `residual_zero_basic`, and
  `fresh_constant_pair` (`:222-239`) re-implements the `IdentifierGenerator`
  loop that `ode_common::fresh_constants` already owns (used by
  `ode_exact.cpp` and `ode_special.cpp`). Two generators can drift on
  collision handling; `fresh_constant_pair` takes an `Identifier&` out-param
  instead of returning a pair, so its call sites (`:310`, `:784`) differ
  from the canonical one.
- *Proof-as-bool gates with invented failure kinds:* `solve_exact_differential`
  (`:250-`) maps a failed exactness proof to `NotSupported` and a failed
  residual proof to `ResourceLimit`; `solve_power_series` (`:557-`) uses
  `ResourceLimit` for "factorial left the declared range" and for
  "recurrence not verified" alike. Fourteen `ResourceLimit` sites in this
  file; the distinction between budget and proof failure is lost (E-01).
- *Status tables as prose:* `ode_family_support_status` (`:84-130`) is a
  hand-maintained switch whose comments say "recognized ≠ supported" —
  the distinction is real, but it is only enforced by the switch's author
  remembering it; `ode_support_status` (`:132-150`) then re-derives a
  status from `result.failure` + `residual_verified`, so two tables can
  disagree.

**Proposal C-01 + C-05 — single-owner helpers (reused; fresh-constant

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem
> `prove_zero`/`fresh_constants`-único: `bool residual_zero`
> (wrapper de `residual_zero_basic`) segue em
> `ode_families.cpp:200` e `fresh_constant_pair` (out-param
> `Identifier&`) em `:225-244`, com call sites `:321` e `:1333`.
> `ode_common::fresh_constants` continua o único usado por
> `ode_exact.cpp`/`ode_special.cpp`. (Detalhe E-01: ver marcador
> secundário abaixo — `ResourceLimit` subiu de 14 para 17.)
>
> deletion is a mechanical cleanup under the same ownership rule).**

```cpp
// BEFORE — ode_families.cpp:222-239 (second generator, out-param shape)
Expression fresh_constant_pair(const std::vector<Expression>& scope, unsigned long long index,
                               Identifier& identifier_out) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  for (unsigned long long step = 0; step < index; ++step) generator = generator.advance();
  ...
}

// BEFORE — ode_families.cpp:197
bool residual_zero(const Expression& candidate) { return residual_zero_basic(candidate); }
```

```cpp
// AFTER (sketch) — one owner for each helper
auto [id, symbol] = fresh_constants(scope, 1).front();   // ode_common, pair-returning
if (!prove_zero(candidate).proven()) { /* GateReport says which gate */ }   // C-05
```

- Short-term: delete `fresh_constant_pair` and the local `residual_zero`
  wrapper; call `fresh_constants` / `prove_zero` directly (two call sites
  each).
- Long-term: freshness and zero-proof have one definition; the support
  tables can be generated from the same registry that `ode_family_of_class`
  uses, instead of being hand-synced.
- Alternatives: keep both helpers but add a comment "identical to
  ode_common" — rejected, that is how the duplication happened;
  generalize `fresh_constants` to take an index — rejected, returning the
  whole vector is the canonical shape already used by three files.
- Risk: low; both deletions are behaviour-preserving if the collision
  loop is copied faithfully.
- Priority: P1. Effort: S.

> **Revalidação 28/dez/2026 — STILL OPEN.** O wrapper
> `bool residual_zero(const Expression&) { return residual_zero_basic(candidate); }`
> segue em `ode_families.cpp:200` e `fresh_constant_pair` (out-param
> `Identifier&`) em `:225-244`, com call sites `:321` e `:1333`;
> `ode_common::fresh_constants` continua o único usado por
> `ode_exact.cpp`/`ode_special.cpp`. Contagem de `ResourceLimit`
> **subiu de 14 para 17** em `ode_families.cpp` (ex.
> `:297`, `:315`, `:409`, `:514`, `:603`, `:617`) — ainda para
> "prova não fechou" (E-01), não orçamento. Laplace ordens 1–2
> (`cc34f049`) é capacidade nova, não migração de helpers.
>
> Secondary: E-01 migration of the fourteen `ResourceLimit` proof-failure
sites to `NotProven` belongs to the same batch as §8.

### 10. `src/solver/ode_special.cpp`

**What it does.** Special-function ODEs (EDO-008): a constant descriptor
table for Bessel J/Y/I/K derivative and recurrence rules, a Laurent matcher
that proposes weight/scale/change-of-variable, a residual auditor that
collapses orders into a two-term window and proves coefficients zero, and
an Airy layer (Ai/Bi, including parametric `y'' + K·x·y = 0`). Publication
is gated by the residual audit in both layers.

**Concerns (evidence).**
- *Hand-synced index switches:* `rule_index_of` (`ode_special.cpp:100-115`),
  `kind_at` (`:165-175`), and `family_token` (`:178-182`) are three switches
  over the same four `RULE_TABLE` entries; adding a family requires
  editing all three and the table. This is the T-08 pattern (FnKind
  registry) in miniature.
- *Proof strength varies by layer, silently:* `proof_zero` (`:1002-1035`)
  does up to three `full_simplify`/`expand` rounds under a domain, while
  `residual_zero_basic` does two passes with no domain; `airy_residual_proven`
  (`:1240-`) adds a power-folding second chance. Each is documented, but
  a reader cannot tell which strength a given gate used — proof-as-bool
  again (C-05).
- *Mutable audit state:* `AuditState` (`:900-910` area) carries `ok`,
  `budget`, `buckets`, and `strays`; `audit_term` mutates it and
  `audit_proven` reads it. `DistributeCtx` likewise carries a budget and
  an `ok` flag threaded through recursion. This is attempt state that
  should be a value (E-03), though it is correctly kept local to one
  audit run.
- *Return shape hides shape-vs-proof:* `solve_airy_layer` returns
  `std::pair<SymbolicOdeResult, bool>` where the bool means "shape
  matched", and `solve_special_ode` (`:1481-`) uses it to preserve the
  old `InvalidArgument` contract. The public header (`ode_special.hpp`)
  only sees the final `SymbolicOdeResult`, so callers cannot distinguish
  "shape matched, proof failed" from "no shape".

**Proposal T-08 (registry pattern, reused) + C-05 (proof oracle).**

> **Revalidação 28/dez/2026 — STILL OPEN.** `SpecialRule` ainda sem
> campo `kind` (`ode_special.cpp:72-80`); os três switches seguem:
> `rule_index_of` `:84-`, `kind_at` `:180-`, `family_token` `:195-`.
> `proof_zero` ainda `bool` (`:1064-1084`, `PROOF_ZERO_EXTRA_ROUNDS = 3`
> em `:1056`); `AuditState` ainda mutável com `ok`/`budget`
> (`:894-901`); `solve_airy_layer` ainda
> `std::pair<SymbolicOdeResult, bool>` (`:2176`). D_ν novo
> (`9063dd99` escalado, `e830ace6` ν simbólico) foi mantido
> **separado** de `RULE_TABLE` (`:304` "SEPARADAS de RULE_TABLE") e
> usa a mesma forma `pair<…, bool>` — alargou, não resolveu.

```cpp
// BEFORE — ode_special.cpp:100-115, :165-182 (three switches, one table)
int rule_index_of(SpecialFunction kind) { switch (kind) { case SpecialFunction::BesselJ: return 0; ... } }
SpecialFunction kind_at(int index)      { switch (index) { case 0: return SpecialFunction::BesselJ; ... } }
std::string_view family_token(int index) { if (index < 0 || index > 3) return {}; return RULE_TABLE[index].token; }
```

```cpp
// AFTER (sketch) — the table is the single source; index functions are derived
constexpr std::array<SpecialRule, 4> SPECIAL_RULES = { ... };   // already present as RULE_TABLE
static_assert(std::size(SPECIAL_RULES) == 4);
SpecialFunction kind_at(std::size_t i) { return SPECIAL_RULES[i].kind; }   // kind stored in the rule
std::string_view family_token(std::size_t i) { return SPECIAL_RULES[i].token; }
```

- Short-term: store `SpecialFunction kind` in `SpecialRule` and derive the
  two lookups; no behaviour change, four entries.
- Long-term: adding a special function is one table row plus a compile
  error if a view is missed; `proof_zero` delegates to the C-05 oracle
  with the audit's domain.
- Alternatives: keep the switches and add a round-trip test over the four
  kinds — accepted as a stopgap only (it is the X-01 registry property);
  unify `proof_zero` with `residual_zero_basic` by folding the rounds
  away — rejected, the rounds are measured-necessary for Airy/Bessel
  coefficients.
- Risk: low for the registry; medium for the proof unification, which is
  why it is a separate increment under C-05.
- Priority: P2 (registry). Effort: S.

### 11. `src/solver/ode_special.hpp`

**What it does.** A 24-line private header declaring a single function,
`special::solve_special_ode(const OdeSpec&) -> SymbolicOdeResult`, with a
doc comment stating the architecture: constant descriptors, layered
matching, residual verification against the original equation, and typed
absence (`FailureKind` named) on any other outcome. The public surface
lives in `include/symmath/solver/ode_exact.hpp`.

**Concerns (evidence).**
- *No data model of its own:* the header declares no types, enums, or
  state. All architectural risk (descriptor table, audit buckets, proof
  strength) lives in `ode_special.cpp`, analysed in §10.
- *Shape-vs-proof is not in the signature:* `solve_special_ode` returns
  only `SymbolicOdeResult`, so a caller cannot distinguish "Bessel shape
  matched but the audit failed" (`ResourceLimit`, `ode_special.cpp:1500-1510`
  area) from "no shape at all" (`NotSupported`, `:1490-1495` area) except
  by reading `failure`. The header doc promises "absence with a named
  `FailureKind`", which is true but coarse; the finer distinction is
  internal to the `.cpp` (`solve_airy_layer`'s `bool`).

**No proposal for this header alone.**

> **Revalidação 28/dez/2026 — STILL OPEN (sem proposta própria).**
> `ode_special.hpp` inalterado (24 linhas, 0 commits desde a
> baseline); `solve_special_ode` ainda só retorna
> `SymbolicOdeResult`. A distinção shape-vs-prova segue interna:
> `solve_airy_layer` `ode_special.cpp:2176` retorna
> `std::pair<SymbolicOdeResult, bool>` (shape), com
> `ResourceLimit` (`:2224`) quando casou mas a prova falhou, vs
> `InvalidArgument` quando não casou. The boundary is by-value, single
function, additive-only, and its only defect (shape-vs-proof
indistinguishability) is an internal `.cpp` concern already covered by the
§10 proposal and by E-01/E-03: if `solve_airy_layer`'s internal `bool`
becomes a `GateReport`, the header signature does not need to change,
because `SymbolicOdeResult::failure` plus the gate report can travel
inside the result. Changing the header to return a pair would break the
`ode_exact.cpp` dispatch site for no additional information the caller
can act on today.

### 12. `src/solver/recurrence.cpp`

**What it does.** Solves constant-coefficient linear recurrences: builds the
characteristic polynomial, finds rational roots by the shared dense scan,
generates terms exactly, detects periodicity, and publishes a closed form
by a two-stage exact construction (particular solution for forcing
`c·sⁿ`, then homogeneous constants by `linear_solve`), verifying by
substitution against generated terms. A separate quadratic-irrational
path handles discriminants that are positive non-squares in `Q(√D)`.

**Concerns (evidence).**
- *Field arithmetic as free functions with a threaded parameter:*
  `QuadElem` (`recurrence.cpp:143-145`) is a plain `{u, v}` pair and
  `quad_add` / `quad_sub` / `quad_mul` / `quad_div` (`:147-161`) take the
  discriminant `d` as an argument at every call. Nothing prevents mixing
  elements from two different fields, and `quad_div`'s `nullopt` on a
  zero norm is the only invariant check. This is a T-04-style wrapper
  missing.
- *Verification is a fallback chain ending in a bool:*
  `solve_quadratic_irrational` (`:165-238`) tries `simplify(substitute)`,
  then `simplify(expand(substitute))`, then exact field evaluation, and
  collapses the outcome into `rule_verified` (bool) plus `terms_checked`
  (count). The main path (`:400-430` area) does only the first two tries.
  The file's own comment admits the simplifier's negative-`√D` asymmetry
  is why the field fallback exists — proof-as-bool hiding which
  representation proved the term.
- *Magic budgets:* `kVerifyTerms = 12` (`:52`) and
  `kMaxPeriodSearch = 64` (`:57`) are bare constants; `rational_pow`
  (`:67-73`) is linear repeated multiplication with no cap. T-12 applies.

**Proposal T-16 — `QuadraticField<Q(√D)>` (new).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem classe `QuadraticField`
> (grep vazio). `QuadElem {u, v}` ainda par livre (`recurrence.cpp:369-372`)
> e `quad_add/sub/mul/div` ainda threadam `const Rational& d`
> (`:373-389`). `solve_quadratic_irrational` segue em `:396-`;
> as ordens 1–3 novas (`953d4755`, `b30b1897`;
> `solve_order3_complex_residual` `:808-`) **reutilizam** as mesmas
> funções livres — alargaram o alcance, não encapsularam o campo.
> `kVerifyTerms = 12` (`:53`), `kMaxPeriodSearch = 64` (`:58`) e
> `rational_pow` iterativo sem teto (`:80-83`) intactos.

```cpp
// BEFORE — recurrence.cpp:143-161 (discriminant threaded through every op)
struct QuadElem { Rational u; Rational v; };
QuadElem quad_mul(QuadElem a, QuadElem b, const Rational& d) { ... }
std::optional<QuadElem> quad_div(QuadElem a, QuadElem b, const Rational& d) { ... }
```

```cpp
// AFTER (sketch) — the field owns D; elements cannot be mixed across fields
class QuadraticField {
  Rational d_;                                   // invariant: d > 0, not a rational square
 public:
  static std::optional<QuadraticField> with_discriminant(Rational d);
  struct Element { Rational u, v; };             // u + v·√d
  Element add(Element, Element) const;  Element mul(Element, Element) const;
  std::optional<Element> div(Element, Element) const;   // nullopt iff norm == 0
  Expression to_expression(Element) const;
};
```

- Short-term: `solve_quadratic_irrational` becomes a field-local function;
  the `d` parameter disappears from every call site inside it.
- Long-term: `Q(√D)` becomes reusable for other quadratic-irrational
  consumers (e.g. `cardano_detail` resolvent roots), and the verification
  fallback chain can be reported as a `GateReport` (T-06) instead of a
  bool.
- Alternatives: keep free functions but pass `const Rational& d` by
  reference and add a debug assert — rejected, it does not stop mixing;
  generalize to an arbitrary `AlgebraicField` — rejected, premature: only
  the quadratic case exists today.
- Risk: medium; the Cramer/conjugate solve in `solve_quadratic_irrational`
  must be re-checked against the field's `div` after the refactor.
- Priority: P1. Effort: M.

### 13. `src/solver/root_isolation.cpp`

**What it does.** Isolates distinct real roots of a rational polynomial:
rational roots first by the shared divisor scan with Ruffini deflation,
then irrational roots of the residual cofactor by a Sturm chain and dyadic
bisection over Cauchy's bound, merging exact singletons and open intervals
in increasing order with completeness by construction.

**Concerns (evidence).**
- *Mutable attempt state with flag-based failure:* `class Isolator`
  (`root_isolation.cpp:93-`) holds `chain_ready`, `budget_exhausted`,
  `evals`, and `target` as members; `ensure_chain` clears the chain and
  sets `budget_exhausted` on a bit-cap overflow (`:250-270` area) instead
  of returning a result. `count_checked` returns `nullopt` for both
  "budget exceeded" and "chain invalid", so `run()` maps both to the same
  `SturmOverBudget` refusal.
- *One refusal kind for many causes:* the local `refused()` helper
  (`:64-74`) takes a reason, a kind, and an eval count, but `run()` calls
  it with `FailureKind::ResourceLimit` for divisor-scan abort, Cauchy
  bound failure, depth overflow, and evaluation-cap overflow alike, while
  `isolate_real_roots` (`:300-`) uses `InvalidArgument` for
  non-polynomial/zero inputs and `ResourceLimit` for canon-budget
  exhaustion. A caller cannot tell a depth policy from a coefficient-bit
  policy (E-01, T-12).
- *Defensive fallback that hides a bug:* `half_of` (`:185-189`) falls back
  to returning the input when `canon_rat_div` fails, although division by
  2 can never fail. It is commented as defensive, but a silent no-op
  halfway through a bisection would corrupt the interval without a trace.

**Proposal T-12 + E-03 — `ResourceBudget` and `AttemptResult` for the

> **Revalidação 28/dez/2026 — STILL OPEN (exceto `half_of`, ver
> abaixo).** `class Isolator` ainda com `chain_ready`/
> `budget_exhausted` mutáveis (`root_isolation.cpp:94-`, `:200-273`);
> `count_checked` ainda `nullopt` para orçamento e cadeia inválida
> indistintos (`:230-`); 6 ocorrências de
> `FailureKind::ResourceLimit` em `run()`/`isolate_real_roots`
> (`:116`, `:137`, `:146`, `:149`, `:300`, `:330`). Sem
> `SturmBudget`/`SturmAttempt`/`AttemptResult` (grep vazio).
isolator (reused).**

```cpp
// BEFORE — root_isolation.cpp:93-110, :64-74 (flag state; one kind for all causes)
class Isolator {
 public:
  RootIsolationResult run() { ... }
 private:
  const Dense* target = nullptr;
  std::vector<Dense> chain;
  std::size_t evals = 0;
  bool chain_ready = false;
  bool budget_exhausted = false;   // set as a side effect inside ensure_chain()
};
RootIsolationResult refused(RootIsolationRefusal reason, FailureKind kind, std::size_t evals);
```

```cpp
// AFTER (sketch) — budget is a value; each attempt returns its own result
struct SturmBudget { std::size_t max_depth; std::size_t max_evaluations; int max_coefficient_bits; };
struct SturmAttempt { SturmBudget budget; std::size_t evals = 0; bool over_budget() const; };
AttemptResult<IsolatedRealRoot> isolate_node(const SturmNode&, SturmAttempt&);  // E-03
// run() aggregates AttemptResults; FailureKind is BudgetExhausted (E-01) with a GateResult per cap
```

- Short-term: replace the `budget_exhausted` flag with a returned
  `AttemptResult`; keep `RootIsolationResult`'s shape and refusal names.
- Long-term: "which cap stopped this?" is a field; the depth, bit, and
  evaluation caps become a named policy a caller can widen (X-04 fuzz
  seeds already exercise the boundaries).
- Alternatives: keep flags but add a `last_failure` enum — rejected, it
  still threads mutable state through recursion-free code that could
  return values; pass `RootIsolationOptions` by value and check caps
  inline — rejected, that is the current shape.
- Risk: medium; the Sturm chain is the most correctness-critical code in
  the module, so the refactor must be purely structural (X-01 deflation
  and Sturm-count properties guard it).
- Priority: P1. Effort: M.

> **Revalidação 28/dez/2026 — SUPERSEDED/OBSOLETE (concern `half_of` apenas).**
> `half_of` foi removido em `77c5feac` (consolidação da
> arbitragem A.1–A.16): o ponto médio agora usa o dono único
> `detail::rat_half` (`root_isolation.cpp:161`, include em `:28`).
> O concern de "fallback defensivo silencioso" não existe mais;
> os demais concerns de §13 (flag state, `ResourceLimit` único)
> seguem STILL OPEN — ver marcador da proposta acima.

### 14. `src/solver/solve.cpp`

**What it does.** The exact `solve` kernel: single-unknown polynomial solving
by rational-root probing and deflation, cubic/quartic dispatch, `root_of`
enumeration, rational equations by common-denominator reduction, radical
and exp/log/power routes, parametric quadratic/cubic/monomial families,
trig families via `trig_solve`, linear systems over Q and parametric
square systems, and the public projections (`solve_values`,
`find_instance`, `reduce_equations`).

**Concerns (evidence).**
- *Strategy cascade with no dispatch record:* `stuck_dispatch`
  (`solve.cpp:348-412`) nests three policy/domain branches that each try
  `cubic_stuck_set` / `quartic_stuck_set` / `root_object_set` and merge
  with `ordered_merge`. The caller (`find_roots`, `:435-465`) only learns
  `RootFinding::partial` and `failure`; which strategy ran, and why the
  first was rejected, is only in `TRACE_STEP` output. This is S-03.
- *Root identity re-derived at merge time:* `ordered_merge`
  (`:201-235`) splits rationals from symbolic roots, dedups rationals by
  `std::find`, dedups `RootOf` by `compare_root_of_families`, and only then
  sorts. It is the one place that knows "distinct" vs "occurrence", and it
  is duplicated in spirit by `intersect_rational_roots` (`:2265-`) and by
  `ode_exact.cpp`'s `processed_roots` scan. T-01/T-02.
- *Proof-as-bool at the top level:* `RootFinding::partial`
  (`solve_detail.hpp:36-38`) is the only completeness signal; `solve.cpp`
  translates it into `SolveStatus::Unknown` at six sites (`:581`, `:693`,
  `:842`, `:940`, `:1457`, `:2250`) and into `NotSupported` at
  `:2272`. `verified_partial_roots` (`:2125-2157`) publishes roots found
  by substituting a small candidate list and marks the result `Unknown`
  — honest, but the candidate list (constants, `0, ±1, ±2, ±1/2, e, π`)
  is a closed-world guess, and the result does not record that the search
  was a bounded probe (X-03).
- *Route ordering is invisible:* `solve_single_unknown` (`:2180-2262`)
  tries rational, radical-zero, radical-rhs, exp/log, swapped, trig,
  parametric, and verified-partial routes in a fixed order, each returning
  `std::optional<SolutionSet>`. A `nullopt` from one route falls through
  silently; a named refusal from an early route is only preserved by
  checking `refusal.failure == FailureKind::None` before the partial
  fallback (`:2235-2240`).

**Proposal S-03 + T-02 — strategy chain with a dispatch record (reused).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `DispatchRecord`/
> `RootSet`/`RootFinding2` (grep vazio). `stuck_dispatch` ainda
> ramificação aninhada por policy/domain (`solve.cpp:369-430`),
> `ordered_merge` ainda dedup dual por `std::find`/`compare_root_of_families`
> (`:201-235`), `solve_single_unknown` ainda cadeia de
> `std::optional<SolutionSet>` com fallthrough silencioso (`:2248-`),
> `verified_partial_roots` ainda lista fechada de candidatos
> (`:2206-2237`). `RootFinding::partial` segue o único sinal de
> completude (`solve_detail.hpp:31-38`).

```cpp
// BEFORE — solve.cpp:348-412 (nested policy branches, no record of what ran)
RootFinding stuck_dispatch(const DensePoly& original, const DensePoly& residual, ...,
                           SolveDomain domain, ClosedFormPolicy policy, std::size_t trial_limit) {
  if (policy == ClosedFormPolicy::Auto && domain != SolveDomain::Real) {
    RootFinding closed = (residual.size() == 4) ? cubic_stuck_set(...)
                        : (residual.size() == 5) ? quartic_stuck_set(...) : root_failed(...);
    if (closed.failure == FailureKind::None && !closed.partial) { ... merge ... }
    // fall through to root_of enumeration
  }
  ...
}
```

```cpp
// AFTER (sketch) — ordered strategy chain returning a RootSet and a record
struct DispatchRecord { std::vector<GateResult> attempts; };   // T-06
struct RootFinding2 { RootSet roots; DispatchRecord record; };  // T-02
RootFinding2 find_roots(...) {
  for (const auto& strategy : strategies_for(policy, domain)) {        // S-03
    if (auto found = strategy(residual)) return found;                 // first proven wins
  }
  return RootFinding2::refused(record);
}
```

- Short-term: first increment is a `DispatchRecord` attached to the
  existing `RootFinding` (additive field), filled by `stuck_dispatch` and
  `solve_single_unknown`; `RootSet` replaces `ordered_merge`'s dual
  dedup inside `find_roots` only.
- Long-term: "which strategy ran and why did it stop?" is inspectable from
  the result (X-02 matrix gains a strategy column); the `(r-1)²` and
  partial-Cardano classes become unrepresentable rather than test-covered.
- Alternatives: keep nested `if`s and add a debug log — rejected, logs are
  not a queryable channel and `TRACE_STEP` already exists; make `solve()`
  return distinct roots only — rejected, deflation accounting needs
  occurrences (T-02 keeps both views).
- Risk: high (2829 LOC, the most-tested file in the module); mitigate by
  recording first, migrating one dispatch site at a time.
- Priority: P1. Effort: L.

### 15. `src/solver/solve_detail.cpp`

**What it does.** Polynomial primitives for the exact solver: divisor
candidates, `signed_sqrt` canonicalization, exact quadratic roots,
parametric quadratic/linear and cased (discriminant-sign) readers,
`univariate_coeffs` normalization, rational-equation forms, RootOf
normalization/comparison, and residue checks by Horner.

**Concerns (evidence).**
- *Three overlapping quadratic readers:* `read_x_term` /
  `read_poly_monomials` (`solve_detail.cpp:190-340` area) feed
  `parametric_quadratic_roots`, while `cased_quadratic_roots` reuses
  `read_param_coeffs` and `casus_of_item` re-derives discriminant sign from
  `Assumptions`. The degree-≤2 distribution machinery
  (`convolve_monomials`, `read_power_monomials`, capped at
  `k_max_power_exponent = 64`, `:190`) is a third reader. Each is correct
  in isolation; the risk is drift in what "degree exactly 2 with a
  structurally non-zero leading coefficient" means.
- *Bare magic caps, scattered:* `k_max_power_exponent = 64` (`:190`),
  `kDegreeSaturation = 100000` (`:815` area), `degree > 1024` rejection
  in `dense_univariate_from`, `kMaxRationalDenominators = 64`
  (`:880` area), and `CanonBudget budget{4096}` repeated at five sites
  (`:880`, `:930`, `:970`, `:990`, `:1010` area). No single policy says
  which cap is a caller-visible budget and which is internal.
- *Dedup by linear scan:* `collect_denominator_bases` (`:885-910`)
  collects per child and then re-dedups globally with `std::find` at the
  end, after already deduping per level — O(n²) on pathological trees,
  and the comment explains why the second pass exists. `root_of_degree`
  (`:1015-1025`) finds the single free symbol by `collect_symbol_nodes`
  with a linear dedup callback.

**Proposal T-04 + T-12 — invariant `Polynomial` wrapper and typed caps

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem wrapper
> `Polynomial` nem `ResourceBudget` (grep vazio). Tetos ainda
> literais e espalhados: `k_max_power_exponent = 64`
> (`solve_detail.cpp:203`), `degree > 1024` (`:796`),
> `kDegreeSaturation = 100000` (`:816`),
> `kMaxRationalDenominators = 64` (`:884`), `CanonBudget{4096}` em
> 4 sites (`:610`, `:726`, `:872`, `:921`). Os três leitores
> quadráticos seguem (`read_x_term` `:160`, `read_poly_monomials`
> `:205/273`, `cased_quadratic_roots` `:709`), e
> `collect_denominator_bases` foi renomeado para
> `collect_denominator_pow_bases` (`:884-`) — dedup global linear
> por `std::find` intacto.
>
> (reused).**

```cpp
// BEFORE — solve_detail.cpp:930-955 (degree check is a convention, budget is a literal)
std::optional<DensePoly> dense_univariate_from(const CanonPoly& poly, const std::string& var_key) {
  ...
  if (degree < 0 || degree > 1024) return std::nullopt;
  coeffs.resize(static_cast<std::size_t>(degree) + 1, Rational{});
}
```

```cpp
// AFTER (sketch) — invariant wrapper; caps come from one ResourceBudget
class Polynomial {                            // T-04: non-empty => leading != 0
  static Polynomial from(std::vector<Rational>);
  degree() const;  leading() const;  Polynomial monic() const;
  std::optional<Polynomial> deflate(Rational root) const;
};
std::optional<Polynomial> univariate_coeffs(..., const ResourceBudget& budget);  // T-12
// dense_univariate_from becomes Polynomial::from(dense) with budget.max_degree checked once
```

- Short-term: wrap `DensePoly` at the `solve_detail` boundary only;
  `densepoly::Dense` remains the storage. Replace the five
  `CanonBudget{4096}` literals with one `ResourceBudget` field.
- Long-term: "empty == zero polynomial" and "monic" stop being
  conventions; the three quadratic readers share one degree-2 predicate
  over `Polynomial`.
- Alternatives: add `is_monic()` predicates — rejected, predicates drift
  and invariants do not; keep caps but name them `k*Budget` only —
  accepted as a stopgap, rejected as the end state (T-12).
- Risk: medium; `DensePoly` is an alias shared with `cardano_detail` and
  `eigen`, so the wrapper must be additive at first.
- Priority: P1. Effort: M.

### 16. `src/solver/solve_detail.hpp`

**What it does.** Private declarations for the polynomial primitives:
`exact_sqrt` / `isqrt_floor` forwarders, `signed_sqrt`, `quadratic_roots`,
parametric quadratic/linear and cased readers, `RationalEquationForm`,
`CasedQuadratic`, `univariate_coeffs`, RootOf parts/comparison, and
`deflate_by_root`. It defines the `DensePoly` alias and the `RootFinding`
struct.

**Concerns (evidence).**
- *Alias with no invariants:* `DensePoly` is `using DensePoly =
  densepoly::Dense;` (`solve_detail.hpp:28`), documented only as
  "coefficients in increasing degree; empty == identically zero". Every
  consumer re-checks size/leading-zero (see §15).
- *Completeness as a bare bool:* `RootFinding` (`:31-39`) is
  `std::vector<Expression> roots; FailureKind failure; bool partial;`
  with a comment explaining that consumers must report `status !=
  Complete` when `partial`. The type permits the confusion it warns
  about; `solve.cpp` translates `partial` at six sites.
- *Null-as-zero convention:* `RationalEquationForm` (`:122-135`),
  `read_param_coeffs` slots, and `ParametricLinearRoot::conditions` use
  `Expression()` / a null slot to mean "coefficient absent, i.e. zero",
  documented per struct. `RationalEquationForm::numerator` uses
  `std::optional<DensePoly>` plus an empty-vector convention for `P ≡ 0`
  plus a `zero_denominator` flag — three absence encodings in one struct.

**Proposal T-01 + T-02 + T-04 — typed root finding (reused).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `ClosedFormRoot`/
> `RootSet` (grep vazio). `DensePoly` alias sem invariante
> (`solve_detail.hpp:28`) e `RootFinding { roots; failure; bool partial; }`
> (`:31-38`) inalterados; `RationalEquationForm` (`:122-135`) segue
> com `std::optional<DensePoly>` + vazio==zero + `zero_denominator`.
> `solve_detail.hpp`: 0 commits desde a baseline.

```cpp
// BEFORE — solve_detail.hpp:28-39
using DensePoly = densepoly::Dense;              // no degree / leading / monic invariant
struct RootFinding {
  std::vector<Expression> roots;                 // how was each made? unknown
  FailureKind failure = FailureKind::None;
  bool partial = false;                          // completeness is a bool
};
```

```cpp
// AFTER (sketch) — roots carry their form; multiplicity is a field; partial is a report
using ClosedFormRoot = std::variant<RationalRoot, RadicalRoot, RootOfRoot, ComplexPairRoot, TrigScaledRoot>;  // T-01
struct RootSet {
  std::map<CanonicalKey, RootOccurrence> by_key;   // distinct key -> {root, multiplicity, proof}
  std::vector<Expression> expand() const;          // occurrences, for legacy callers
};
struct RootFinding { RootSet roots; FailureKind failure = FailureKind::None; GateReport gates; };  // T-06
```

- Short-term: introduce `RootSet` in `solver_detail`; `find_roots`
  consumes it internally while `RootFinding::roots` stays a projection
  for existing callers.
- Long-term: multiplicity and partiality are fields a test can assert
  (X-01); `RootOf` dedup by family becomes variant equality.
- Alternatives: add a parallel `std::vector<unsigned> multiplicity` —
  rejected, two vectors drift (the `basis`/`proofs` pattern); keep
  `partial` but document harder — rejected, it is already documented and
  still translated at six sites.
- Risk: medium; the header is consumed by `solve.cpp`, `cardano_detail`,
  `eigen`, and `recurrence`, so migration is consumer-by-consumer.
- Priority: P0. Effort: L.

### 17. `src/solver/trig_solve.cpp`

**What it does.** Periodic trig families for `n ∈ ℤ`: mono-term and affine
`sin/cos/tan(a·x + b) = c`, harmonic zero pairs `A·sin(θ) + B·cos(θ) = 0`,
symbolic-linear zero families, and nested `outer(sin/cos(θ)) = 0` peeling,
all published as `SolutionSet` families with integer-parameter conditions
and a completeness status.

**Concerns (evidence).**
- *Completeness by spelling, not proof:* `gated_family`
  (`trig_solve.cpp:197-215` area) sets
  `result.status = value.type() == identity_of(NumericNodeType::Rational)
  ? SolveStatus::Complete : SolveStatus::BranchLimited`. A rational `c`
  is used as a proxy for "range proven", although the header comment
  (`trig_solve.hpp:14-17`) states the hard condition: never `Complete`
  without a published completeness proof. The proof for the harmonic and
  zero families is a long comment (`:600-620`, `:800-820`), not a value
  the result carries.
- *Out-parameter readers:* `split_trig_difference` (`:120-160`) takes
  `rest`, `argument`, and `coefficient` by reference and returns `bool`;
  `trig_family_folder` then re-derives the target `c` from `rest` by two
  paths (`literal_rhs` vs `symbolic_rhs`). A reader that fails midway
  leaves the out-parameters in an unspecified state.
- *Parameter freshness by trial:* `family_parameter` (`:165-180`) tries
  only `{"k", "n"}` and returns `nullopt` if both clash; the freshness
  check inspects `mentions(item, candidate)` per published datum, but
  `published_data` is assembled by hand at each call site and could omit
  a datum (e.g. the offset in the affine case, handled specially at
  `:470` area).

**Proposal T-15 — `TrigCompleteness` proof carrier (new).**

> **Revalidação 28/dez/2026 — STILL OPEN.** Sem `TrigCompleteness`
> (grep vazio). `gated_family` foi renomeado para
> `gated_rational_family` (`trig_solve.cpp:205-214`) mas o status
> segue proxy de spelling: `value.type() == Rational ? Complete :
> BranchLimited`. `split_trig_difference` ainda out-params
> (`:109-`), `family_parameter` ainda só prova `{"k", "n"}`
> (`:181-`) — sem carrier de prova.

```cpp
// BEFORE — trig_solve.cpp:197-215 (status from the spelling of `value`)
SolutionSet gated_family(..., const Expression& value, ...) {
  ...
  result.status = value.type() == identity_of(NumericNodeType::Rational)
                      ? SolveStatus::Complete : SolveStatus::BranchLimited;
}
```

```cpp
// AFTER (sketch) — completeness is a proof value, not a type test
struct TrigCompleteness {
  enum Kind { RangeProven, ZeroTheorem, HarmonicTheorem, BranchOnly } kind;
  GateReport gates;                              // T-06: range / periodicity / domain gates
  bool complete() const { return kind != BranchOnly && gates.all_proven(); }
};
SolutionSet publish_family(..., TrigCompleteness completeness) {
  result.status = completeness.complete() ? SolveStatus::Complete : SolveStatus::BranchLimited;
}
```

- Short-term: `gated_family` builds a `TrigCompleteness` from the existing
  `proved_out_of_range` / range checks; harmonic and zero folders pass
  `HarmonicTheorem` / `ZeroTheorem` explicitly instead of relying on the
  comment.
- Long-term: completeness claims are auditable values; adding a family
  requires naming its proof kind, and `SolveStatus::Complete` for trig
  can no longer be produced by a rational literal alone.
- Alternatives: keep the rational proxy but add a debug assert —
  rejected, it detects only in debug builds; return `std::pair<SolutionSet,
  CompletenessProof>` from every folder — rejected, the proof should
  travel inside the published result's gate report.
- Risk: medium; `trig_family_solution`'s dispatch order (mono, affine,
  harmonic, zeros, nested) is gold-pinned and must not change.
- Priority: P1. Effort: M.

### 18. `src/solver/trig_solve.hpp`

**What it does.** A 25-line private header declaring a single function,
`solver_detail::trig_family_solution(difference, unknown, domain = Complex)
-> std::optional<SolutionSet>`, with a doc comment stating the hard
condition that the family never leaves `Complete` without a published
completeness proof. It is consumed only by `solve.cpp`'s `refusal_solution`.

**Concerns (evidence).**
- *`optional` erases the refusal kind:* a `nullopt` from
  `trig_family_solution` (`trig_solve.hpp:20-24`) means "no trig fold
  applies", which `solve.cpp:2103-2110` then treats as "fall through to
  `branch_ambiguous_equation`, else `NotSupported`". A budget/ceiling
  refusal inside a folder (e.g. `family_parameter` finding `k` and `n`
  both captured, `trig_solve.cpp:165-180`) is indistinguishable from
  "shape does not match".
- *Domain default is a trap:* the default argument `SolveDomain::Complex`
  means a caller that omits the domain gets complex behaviour; the
  `trig_nested_zero_folder` domain split (Real bound proof vs Complex
  peeling, `trig_solve.cpp:960-1010`) depends on it being passed
  explicitly.

**Proposal E-02 — typed refusal at the trig boundary (reused).**

> **Revalidação 28/dez/2026 — STILL OPEN.** `trig_family_solution`
> ainda `std::optional<SolutionSet>` com default
> `SolveDomain domain = SolveDomain::Complex` (`trig_solve.hpp:20-24`);
> sem `TrigFamilyResult`. O único caller (`solve.cpp:2184`) hoje
> passa `options.domain` explicitamente, mas a assinatura — e o
> `nullopt` que apaga o motivo da recusa — não mudou.
> `trig_solve.hpp`: 0 commits desde a baseline.

```cpp
// BEFORE — trig_solve.hpp:20-24
std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown,
                                               SolveDomain domain = SolveDomain::Complex);
```

```cpp
// AFTER (sketch) — refusal kind travels with the result
struct TrigFamilyResult {
  std::optional<SolutionSet> family;             // present iff a fold applies
  FailureKind failure = FailureKind::None;       // BudgetExhausted (E-01) vs NotSupported
  TrigCompleteness completeness;                 // T-15, when a family is present
};
TrigFamilyResult trig_family_solution(const Expression& difference,
                                      const Expression& unknown, SolveDomain domain);
```

- Short-term: one caller (`solve.cpp:2103`) adapts; the default `Complex`
  is removed so the domain is always explicit.
- Long-term: a trig refusal is queryable by kind (E-01) and a trig
  family carries its completeness proof (T-15); `solve.cpp` stops
  guessing from `nullopt`.
- Alternatives: keep `optional` and add a thread-local / out-param
  refusal — rejected, that reintroduces hidden state; keep the default
  domain but document it — rejected, the default is the trap.
- Risk: low; single caller, additive result struct.
- Priority: P2. Effort: S.

---

## Cross-file summary

| Concern class | Where it concentrates | Primary IDs |
|---|---|---|
| Opaque `vector<Expression>` roots, re-inspected by consumers | `solve.cpp`, `cardano_detail.*`, `ode_exact.cpp` | T-01, T-02 |
| Proof-as-bool / `bool publish_*` mutating results | `ode_exact.cpp`, `ode_families.cpp`, `ode_common.*` | T-05, T-06, S-02, C-05 |
| `ResourceLimit` for not-proven / incomplete | `ode_exact.cpp` (17), `ode_families.cpp` (14), `root_isolation.cpp` (6) | E-01 |
| Unsorted `unique` / presentation keys | `cardano_detail.cpp` (3), `ode_exact.cpp` (`format()` keys) | C-04, C-02, T-03 |
| Attempt-state lifetime | `solve.cpp` (fixed), `cardano_detail.hpp`, `root_isolation.cpp` | T-07, S-01, T-12 |
| Duplicated single-owner helpers | `ode_families.cpp` (fresh constants, residual), `ode_special.cpp` (index switches) | C-01, C-05, T-08 |
| Completeness as proxy / comment | `trig_solve.*`, `ode_exact.cpp` (Generic status) | T-15, P-02, P-01 |

## Verification

- Files found: 18 (`find src/solver -type f | sort`).
- Files read completely: 18 (see `docs/architecture/trackers/src-solver.md`).
- Files left unread: none.
- No production or test code was modified; only this module doc and the
  tracker fragment were written.

## Revalidação 28/dez/2026 (HEAD bb67dd42) — resumo

Verificação só por leitura de código e `git log --oneline -- <file>`
(nenhum build, nenhum código fonte/teste alterado). Prioridades e
efforts são as da análise original — não foram reestimados.

| § | Arquivo | Proposta(s) | Veredito | Evidência atual (HEAD bb67dd42) |
|---|---|---|---|---|
| 1 | `algebraic.cpp` | T-13 | **STILL OPEN** | `equals` com `lower_/upper_` `:129-133`; `kIsolationDepth` `:17`; 0 commits desde 0587f932 |
| 2 | `cardano_detail.cpp` | C-04; E-03 (sec.) | **STILL OPEN** | `std::unique` sem sort `:506`, `:559`, `:580`; `even_quartic_roots` `nullopt` `:491-510` |
| 3 | `cardano_detail.hpp` | T-07 | **STILL OPEN** | `RationalTriedSet` self-map `:33`; `probe_rational_root(..., tried, ...)` `:50-52`; `tried` fora do laço `cardano_detail.cpp:719` |
| 4 | `numeric.cpp` | T-14; E-04/E-05 (sec.) | **STILL OPEN** | `purely_real`/`continue` `:153-155`; first-failure `:149`; `NoBracket`→`InvalidArgument` `:185-188`; 0 commits |
| 5 | `ode_classify.cpp` | S-06 | **STILL OPEN** | `decide_ode_class` `out&` `:1027`; `out.ok = true` `:861`/`:883`/`:946`…; Euler genérico `afa85b2c` manteve `out&` |
| 6 | `ode_common.cpp` | C-05 | **STILL OPEN** | `residual_zero_basic` `bool` `:33-37`; sem `prove_zero` (grep vazio) |
| 7 | `ode_common.hpp` | C-05 (header) | **STILL OPEN** | só `bool residual_zero_basic` `:48-53` |
| 8 | `ode_exact.cpp` | T-11/T-06/S-02; T-02/C-02 (sec.) | **STILL OPEN** | `publish_basis` `bool` `:1879-1892`; `binomial_basis` vetores paralelos `:1908-1950`; `format()` key `:1769-1770`; `ResourceLimit` ×17 |
| 9 | `ode_families.cpp` | C-01/C-05; E-01 (sec.) | **STILL OPEN** | `residual_zero` `:200`; `fresh_constant_pair` `:225-244`; `ResourceLimit` ×17 (era 14) |
| 10 | `ode_special.cpp` | T-08/C-05 | **STILL OPEN** | `rule_index_of` `:84`, `kind_at` `:180`, `family_token` `:195`; `proof_zero` `bool` `:1064`; D_ν separado de `RULE_TABLE` (`:304`) |
| 11 | `ode_special.hpp` | — (nenhuma) | **STILL OPEN** (concern) | header inalterado (24 linhas, 0 commits); `solve_airy_layer` `pair<…, bool>` `ode_special.cpp:2176` |
| 12 | `recurrence.cpp` | T-16 | **STILL OPEN** | `QuadElem` livre `:369-372`, `quad_*` threadando `d` `:373-389`; ordens 1–3 (`953d4755`/`b30b1897`) reutilizam as funções livres |
| 13 | `root_isolation.cpp` | T-12/E-03 | **STILL OPEN** (exc. `half_of`) | `chain_ready`/`budget_exhausted` `:200-273`; `ResourceLimit` ×6; **`half_of` SUPERSEDED** — removido em `77c5feac`, agora `detail::rat_half` `:161` |
| 14 | `solve.cpp` | S-03/T-02 | **STILL OPEN** | `stuck_dispatch` `:369-430`; `ordered_merge` `:201-235`; `RootFinding::partial` `solve_detail.hpp:31-38` |
| 15 | `solve_detail.cpp` | T-04/T-12 | **STILL OPEN** | `degree > 1024` `:796`; `CanonBudget{4096}` ×4 (`:610`/`:726`/`:872`/`:921`); dedup linear em `collect_denominator_pow_bases` |
| 16 | `solve_detail.hpp` | T-01/T-02/T-04 | **STILL OPEN** | `DensePoly` alias `:28`; `RootFinding` `bool partial` `:31-38`; 0 commits |
| 17 | `trig_solve.cpp` | T-15 | **STILL OPEN** | `gated_rational_family` (ex-`gated_family`) proxy `Rational ? Complete : BranchLimited` `:205-214` |
| 18 | `trig_solve.hpp` | E-02 | **STILL OPEN** | `std::optional<SolutionSet>` + default `Complex` `:20-24`; 0 commits |

**Contagem:** propostas primárias revalidadas: **17** (§1–§10, §12–§18).
**IMPLEMENTED: 0 · STILL OPEN: 17 · SUPERSEDED: 0** (propostas primárias).
Concerns secundários: 1 SUPERSEDED (`half_of`, §13), demais STILL OPEN.
A contagem de `ResourceLimit` por arquivo atualizou-se: `ode_exact.cpp`
17 (igual), `ode_families.cpp` 17 (era 14), `root_isolation.cpp` 6
(igual), `ode_special.cpp` 4 — `BudgetExhausted`/`NotProven`: 0 em todo
`src/solver/`. Os "recent fixes" citados no cabeçalho original seguem
válidos: `tried` por-polinômio em `solve.cpp:468`, dedup de
`characteristic_basis` em `ode_exact.cpp:1514-1557`, `append_complex_y_roots`
em `cardano_detail.cpp:466-488`.


