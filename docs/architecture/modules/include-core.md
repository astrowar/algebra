# Per-file architectural analysis — `include/symmath/core/` (headers only)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, versão 0.5.0, branch `v2`).**
> Verificação contra a árvore atual por leitura dos headers, `grep` e
> `git log --oneline -- <file>` / `git diff 0587f932..HEAD` — sem builds,
> sem alteração de código de produção ou de testes. O texto original
> (2026-12-27, baseline `0587f932`/`0b1b0750`, 44 arquivos / 5.392 LOC)
> é preservado como histórico; esta nota e as notas de status por seção
> são o único acréscimo. **Inventário revalidado:** 45 arquivos,
> 5.964 LOC (`wc -l`, `find include/symmath/core -type f | sort`) —
> novo `include/symmath/core/logic.hpp` (90 LOC, `1478795b`); 17 headers
> mudaram desde a baseline e 28 ficaram intocados. LOC atuais que
> divergem do título de seção original: `assumptions.hpp` 309→423,
> `expression.hpp` 1.441→1.534, `failure_matrix.hpp` 458→658,
> `gaussian_value.hpp` 172→183, `node_identity_fwd.hpp` 37→38,
> `node_properties.hpp` 65→66, `rational_value.hpp` 194→247 e os nove
> `node/types/*.hpp` tratados (+1 LOC de comentário cada, `f281dddb`).
> **Resultado:** 39 propostas com seção (44 seções − 5 sem proposta)
> revalidadas — **1 IMPLEMENTED** (§13, núcleo: expoente assinado;
> forma de recusa `GaussianResult` não aterrissou, residual aberto),
> **38 STILL OPEN**, **0 SUPERSEDED/OBSOLETE**. Nenhum tipo proposto
> (`ValidatedHead`, `AttributeSet`, `ConstantKind`, `ValidatedIndex`,
> `SealedLimbs`, `ApiSurfaceMarker`, `AssumptionVerdict`, `CostVerdict`,
> `EquivalenceVerdict`, `TypedRefusal`, `IntervalResult`, `GateReport`,
> `NumericConversion`, `DeserializeResult`, `TrapKind`, …) existe em
> `include/symmath/core/`; `try_identity_of` tem 0 ocorrências. Os
> incrementos aterrissados desde a baseline são aditivos e fora do
> desenho das propostas (append-only `FnKind`/`PredicateKind`,
> `try_*` preexistentes, tabelas de serialização em `src/` 35→37,
> `NumericalResult` em `include/symmath/numeric/result.hpp`) —
> evidência por seção nas notas de status abaixo.

Inventory: `find include/symmath/core -type f | sort` — **44 files, 5,392 LOC**
(verified with `wc -l`). Every file below was read completely, in 200-line
chunks for the files over 200 lines (`expression.hpp` 1,441; `failure_matrix.hpp`
458; `integer.hpp` 471; `assumptions.hpp` 309). `git status --short` was
captured first; this document and `docs/architecture/trackers/include-core.md`
are the only files written. No production or test code was modified, and no
other architecture document was touched.

This module is the public contract layer: the opaque `Expression`/`Node` data
model, the `FailureKind` taxonomy, the numeric value types, and the node-family
vocabulary that every `src/` module dispatches on. Header defects here cannot
be fixed locally in a caller — a defensive-default accessor, a trap-only
constructor, or an unchecked `identity_of()` is inherited by all 279 `src/`
files. The recurring themes are therefore: (1) **defensive defaults that
conflate absence with a legitimate value** (`0`, `false`, `None`, empty
`Identifier`), (2) **trap-only construction** on untrusted or caller-controlled
input, where a fallible `Result`/`optional` would be the house rule elsewhere,
(3) **hand-synced dispatch tables** (identity, properties, descriptors, names)
with no single owner, and (4) **sentinels** (`-1`, `0`, `nullptr`, empty
`Assumptions`) that overload rejection, absence, and a real result.

## New proposal registry (this module only)

New IDs start above every ID already allocated anywhere in `docs/architecture/`
at the time of writing (`T-26`, `S-11`, `C-09`, `P-06`, `E-07`, `X-08` were
already taken with other meanings). Each is defined in its primary section
below and registered in the tracker fragment.

| ID | Proposal | Primary section | Priority | Effort |
|---|---|---|---|---|
| T-27 | `ValidatedHead` — variant-backed `Head` (no sentinel defaults) | §14 `head.hpp` | P1 | M |
| T-28 | `AttributeSet` — bitmask invariant replacing `vector<Attribute>` | §3 `attributes.hpp` | P2 | S |
| T-29 | `ConstantKind` — typed constant identity replacing `constant("pi")` spelling | §5 `constants.hpp` | P2 | S |
| T-30 | `ValidatedIndex` — sealed `Index` construction | §17 `index.hpp` | P2 | S |
| T-33 | `SealedLimbs` — invariant-enforcing limb storage | §18 `integer.hpp` | P2 | M |
| S-12 | Projection contract — every `*_of`/`*_value` projection returns `optional`/`Result`, no defensive defaults | §8 `expression.hpp` (also §43) | P1 | M |
| S-13 | `ApiSurfaceMarker` — distinguishable `SYMMATH_STUB` and a checked API inventory | §1 `api.hpp` | P2 | S |
| E-08 | `FailureMatrix` validation — uniqueness, kind/reason consistency, and a checked lookup | §10 `failure_matrix.hpp` | P1 | M |
| X-09 | Enum-name totality test — every `*_name()` covers its enum exhaustively | §1 `api.hpp` (reused §10, §26) | P2 | S |

All other proposals reuse existing IDs: `T-01`–`T-17`, `T-12`, `S-04`, `S-06`
(src-core checked counter), `S-07`, `C-01`, `C-04`, `C-05`, `C-06`, `P-01`,
`P-03`, `P-04`, `E-01`, `E-02`, `E-03`, `E-05`, `X-01`, `X-04`, `X-06` — see
`docs/architecture/TYPES_AND_STATES.md`, `ERROR_TAXONOMY.md`, and
`TEST_STRATEGY.md`. Where a reused ID was first defined for a `src/` file,
the header is the place the fix must land, and this document says so.

> **Revalidação do registry (28/dez/2026, HEAD `bb67dd42`):** os 9 IDs
> novos seguem **STILL OPEN** — T-27 (§14), T-28 (§3), T-29 (§5),
> T-30 (§17), T-33 (§18), S-12 (§8, parcial: `try_*` preexistentes),
> S-13 (§1), E-08 (§10) e X-09 (§1, sem teste de inventário de
> `SYMMATH_API`/`SYMMATH_STUB`). A única proposta implementada no
> núcleo é a de §13 (expoente assinado `gaussian_pow_signed()`),
> que não pertence a este registry. Q-05 aterrissou como
> documentação/incrementos adjacentes (ex.: `prove()`/`simplify_conditions()`
> em `assumptions.hpp`, `logic.hpp` em `1478795b`) sem fechar nenhum
> ID acima.

---

## 1. `include/symmath/core/api.hpp` (46 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado desde a baseline (46 LOC). `api.hpp:40,46`:
> `SYMMATH_API` e `SYMMATH_STUB` seguem textualmente idênticos
> (`SYMMATH_EXPORT`); sem `SYMMATH_NO_EXPORT`, `dllexport`/`dllimport`
> ou marcador `SYMMATH_STUB_MARK`; `SYMMATH_STUB` não é usado em nenhum
> outro header. S-13 e o teste de inventário X-09 não aterrissaram.

**What it does.** Defines the two public-surface markers, `SYMMATH_API` and
`SYMMATH_STUB`, both expanding to `SYMMATH_EXPORT`, which is
`__attribute__((visibility("default")))` only under a shared build and empty
otherwise. The header comment explains the intent: let external tools grep
for declared surface, and distinguish real API from stubs that echo their
input. It contains no types or functions of its own.

**Concerns.**

- `api.hpp:40,46` — `SYMMATH_API` and `SYMMATH_STUB` are *textually
  identical* macros. A stub is therefore indistinguishable from real API in
  the compiled artifact and in any grep that does not special-case the
  spelling; the distinction the header exists to create survives only as
  which macro a human happened to write.
- `api.hpp:31-35` — `SYMMATH_EXPORT` handles visibility only. There is no
  `dllexport`/`dllimport` handling and no `SYMMATH_NO_EXPORT` for internal
  symbols, so a shared build would export internals by default. The comment
  defers this to "when there is a real shared build", but the macro name
  promises export control it does not provide.
- `api.hpp:13-14` — the header admits the tracking scripts
  (`tools/mark_api.sh`, `tools/gen_api_surface.sh`) were removed and the
  discipline is "verified by hand". Nothing in the header itself can fail a
  build when a new declaration is left unmarked.

**Proposal — S-13 `ApiSurfaceMarker` (P2, S; tested by X-09).**

Before (`api.hpp:40-46`):

```cpp
#define SYMMATH_API SYMMATH_EXPORT
#define SYMMATH_STUB SYMMATH_EXPORT
```

After (sketch):

```cpp
#define SYMMATH_API  SYMMATH_EXPORT
// A stub is marked, not just exported: a distinct attribute/namespace tag
// makes "stub" a machine-readable fact, and the inventory test (X-09) can
// count API vs stub declarations from the source tree.
#define SYMMATH_STUB SYMMATH_EXPORT SYMMATH_STUB_MARK
// (MSVC: __declspec(dllexport/dllimport) selected by SYMMATH_BUILD_SHARED
//  and SYMMATH_EXPORTS; SYMMATH_NO_EXPORT for internal helpers.)
```

Short-term impact: additive macro change; existing `SYMMATH_API` declarations
are untouched, and stubs become countable. Long-term impact: the API surface
becomes a generated, checked artifact instead of a hand-maintained appendix
column. Alternatives: keep identical macros and rely on review — rejected,
that is the current state and it already lost its scripts; a separate stub
header — rejected, stubs are declared next to real faces by design. Risk:
low; a mis-expanded attribute on an old compiler is mitigated by gating the
marker behind the same `__GNUC__/__clang__` test that guards visibility.
Priority/effort: **P2 / S**. X-09 adds the inventory test: every
`SYMMATH_API`/`SYMMATH_STUB` declaration is listed, and every `*_name()`
function is checked for totality over its enum.

---

## 2. `include/symmath/core/assumptions.hpp` (309 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (423 LOC). `struct Assumption` segue agregada em
> `assumptions.hpp:60-65` (slots por `kind`); fábricas nuas
> `real()`/`integer()`/`positive()` (`:234`, `:249`, `:254`) coexistem
> com `Result<Assumption>` (`even()` `:277`); `has_positive()` `:125` e
> `implies_positive()` `:201` sem `AssumptionVerdict`. Aterrisou
> adjacente (não satisfaz a proposta): `PredicateKind` append-only
> `Complex`/`Imaginary`/`Negative`/`Nonnegative`, `prove()` e
> `simplify_conditions()` (`a5096bcf`). T-13/E-02 ainda abertos.

**What it does.** Defines `PredicateKind`, the `Assumption` struct, and the
immutable `Assumptions` collection, plus factory functions (`real`, `positive`,
`even`, …) and query methods (`has_positive`, `has_integer`, …). The header
presents itself as a purely functional, declaration-only model: nothing is
inferred, and combinations return new values. `ConditionPolicy` for
`integrate`/`limit` also lives here.

**Concerns.**

- `assumptions.hpp:49-55` — `Assumption` is a single struct with three
  `Expression` slots (`subject`, `lhs`, `rhs`) whose meaning depends entirely
  on `kind`. A `Real` assumption carries a `subject`; `Greater` carries
  `lhs`/`rhs`; `Even`/`Odd` use `subject` as a function; `Periodic` smuggles
  the period into `lhs` (header comment at `:20-23`). The struct admits
  every invalid combination — `Real` with `lhs` set, `Greater` with an empty
  `rhs` — and no factory validates the shape it produces.
- `assumptions.hpp:203,224` — factories split into two regimes: `real`,
  `integer`, `positive`, `nonzero`, `greater`, `less`, `equal` return a bare
  `Assumption`, while `even`, `odd`, `periodic`, `injective` return
  `Result<Assumption>`. A caller cannot tell from the signature whether a
  factory can refuse, and the bare ones cannot.
- `assumptions.hpp:114` — `has_positive` is documented as inferring from a
  `Greater` declaration against a non-negative rational, while `has_negative`
  and `has_nonzero` accept declarations only. The asymmetry is a hidden
  inference rule inside a `bool`, and `implies_positive` (`:192`) is a
  redundant alias of `has_positive`, so "declared" and "derived" are not
  distinguishable at the boundary.

**Proposal — T-13 `AssumptionVerdict` + E-02 (P1, M; P-03 for the inference
rule).** This reuses the src-core T-13, whose header half is here.

Before (`assumptions.hpp:49-55,203,224`):

```cpp
struct Assumption {
  PredicateKind kind = PredicateKind::Real;
  Expression subject = Expression();   // meaning depends on kind
  Expression lhs = Expression();       // Greater/Less/Equal (or Periodic period)
  Expression rhs = Expression();
};
SYMMATH_API Assumption real(const Expression& x);
SYMMATH_API Result<Assumption> even(const Expression& f);   // some factories refuse, others cannot
```

After (sketch):

```cpp
// One validated variant per shape; no slot is meaningful for the wrong kind.
using Assumption = std::variant<UnaryAssumption,   // Real|Integer|Positive|Nonzero
                                BinaryAssumption,  // Greater|Less|Equal
                                FunctionAssumption>; // Even|Odd|Periodic|Injective|...
// Every factory is Result<Assumption>: null / wrong-shape / non-positive period
// are refusals with a typed reason (E-02), never a malformed Assumption.
SYMMATH_API Result<Assumption> real(const Expression& x);
SYMMATH_API Result<Assumption> even(const Expression& f);
// Queries return a verdict naming the rule used, not a bare bool (T-13):
struct AssumptionVerdict { bool holds; AssumptionRule rule; /* Declared|DerivedFromGreater|Literal */ };
AssumptionVerdict positive_verdict(const Expression& x) const;
```

Short-term impact: additive `Result` factories and a verdict query beside
the existing `bool` queries; old `bool` queries become projections of the
verdict. Long-term impact: an `Assumption` value is a proof-shaped
declaration, and "declared positive" vs "derived from `x > 0`" stops being
invisible. Alternatives: keep the struct and validate in each factory —
rejected, that is what produced the two-regime factory list; add a
`validate()` post-check — rejected, it can be forgotten, as the `lhs`-as-
period convention shows. Risk: medium; `Assumption` is a public struct and
some callers aggregate-initialize it, so the variant migration must keep a
conversion path for one release. Priority/effort: **P1 / M**.

---

## 3. `include/symmath/core/attributes.hpp` (99 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (99 LOC): estado `std::vector<Attribute> attributes_`
> em `attributes.hpp:89`, `attributes()` expondo o vetor bruto em `:76`.
> Sem máscara/bitmask `AttributeSet`, sem dedup/canonicalização no
> construtor. T-28 ainda aberto.

**What it does.** Defines the `Attribute` enum (`HoldAll`, `Flat`, `Orderless`,
…) and the immutable `SymbolAttributes` value type, whose `with`/`without`
return new instances. Attributes describe how a symbol's arguments are
evaluated, so they are part of evaluation semantics, not presentation.

**Concerns.**

- `attributes.hpp:89` — the state is a plain `std::vector<Attribute>`,
  stored as given. Nothing prevents duplicates (`{Flat, Flat}`), and the
  header does not state whether order is significant. `with()` (in the
  implementation) is the only place that dedupes, so a constructor-built
  set and a `with()`-built set have different invariants.
- `attributes.hpp:76` — `attributes()` exposes the raw vector. Consumers
  must re-implement "contains?" and "canonical order" per call site, and
  equality of two attribute sets depends on insertion order if the
  implementation compares vectors.

**Proposal — T-28 `AttributeSet` (new, P2, S).**

Before (`attributes.hpp:35,89`):

```cpp
class SymbolAttributes {
 public:
  explicit SymbolAttributes(std::vector<Attribute> attributes);
  const std::vector<Attribute>& attributes() const { return attributes_; }
 private:
  std::vector<Attribute> attributes_;   // duplicates and order: unspecified
};
```

After (sketch):

```cpp
// Bitmask over the (append-only) enum: duplicates are unrepresentable and
// equality is order-free by construction. A vector<Attribute> is only an
// output projection, sorted by enum value.
class SymbolAttributes {
  std::uint32_t mask_ = 0;
 public:
  bool has(Attribute) const noexcept;              // bit test
  SymbolAttributes with(Attribute) const;          // mask | bit
  SymbolAttributes without(Attribute) const;       // mask & ~bit
  std::vector<Attribute> attributes() const;       // derived, sorted
};
```

Short-term impact: small; `with`/`without`/`has` keep their signatures.
Long-term impact: attribute sets become a value with one invariant, and
evaluation dispatch can test bits instead of scanning vectors. Alternatives:
sort-and-unique in the constructor — rejected, it preserves the vector's
mutable-looking surface and still needs a canonical order decision; keep the
vector and document "no duplicates" — rejected, documentation is the failure
mode that produced the current split. Risk: low; the enum is small and
append-only, so a `uint32_t` mask has headroom. Priority/effort: **P2 / S**.

---

## 4. `include/symmath/core/complexity.hpp` (55 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (55 LOC): `ComplexityFunction` segue
> `std::function<long long>` (`complexity.hpp:16`), `-1` rejeição em
> `:15`/`:33`, `evaluate_cost()` em `:45`, `estimate_footprint()` em
> `:53` sem orçamento. `leaf_count_cost()` ainda equivale à contagem de
> nós em `src/core/complexity.cpp:20-23`. Sem `CostVerdict`/`FootprintReport`.
> T-14 ainda aberto.

**What it does.** Declares the user-swappable complexity criterion used to
choose between candidate forms in `simplify`/`full_simplify`: a
`ComplexityFunction` (`std::function<long long(const Expression&)>`), the
`node_count_cost` and `leaf_count_cost` factories, a `with_penalty`
combinator, `evaluate_cost`, and `estimate_footprint`.

**Concerns.**

- `complexity.hpp:27` — `leaf_count_cost` is documented as "hoje equivale à
  contagem de nós" (today equals the node count). The API promises a leaf
  count it does not compute; a caller choosing it to break ties gets node
  count and no signal.
- `complexity.hpp:16,45` — the criterion returns `long long` with `-1` as
  the rejection sentinel and `0` as the empty-criterion result. Rejection,
  overflow, and "no criterion" are three different outcomes in one integer;
  `with_penalty` (header `:42-43`) collapses any negative result to `-1`,
  losing the magnitude.
- `complexity.hpp:53` — `estimate_footprint` returns a bare `std::size_t`
  estimate that the implementation computes recursively and without a node
  budget, so a deep tree can exhaust the stack while measuring itself.

**Proposal — T-14 `CostVerdict` + `FootprintReport` (P1, M; T-12 for the
budget).** Reuses the src-core T-14; the header is where the return type
changes.

Before (`complexity.hpp:16,45`):

```cpp
SYMMATH_API using ComplexityFunction = std::function<long long(const Expression&)>;
SYMMATH_API long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression);
// -1 = reject, 0 = empty criterion: two outcomes, one integer.
```

After (sketch):

```cpp
struct CostVerdict {
  std::optional<long long> cost;   // absent iff rejected, with a reason
  CostRefusal refusal = CostRefusal::None; // EmptyCriterion | Overflow | NodeBudget
};
using ComplexityFunction = std::function<CostVerdict(const Expression&)>;
struct FootprintReport { std::size_t bytes; std::size_t nodes_visited; bool budget_hit; };
FootprintReport estimate_footprint(const Expression& e, ResourceBudget budget);
```

Short-term impact: `evaluate_cost` gains a verdict overload; the `long long`
form stays as a projection (`cost.value_or(-1)`) for one release.
Long-term impact: rejection stops being a magic number, and `leaf_count_cost`
must either count leaves or be renamed. Alternatives: keep `long long` and
document the sentinels — rejected, the doc already documents them and the
alias still lies; make `leaf_count_cost` a real leaf count only — accepted
as the first increment, but it leaves the `-1`/`0` conflation intact.
Risk: medium; `std::function` criteria are user-supplied, so the new verdict
must be ergonomic to return from a lambda. Priority/effort: **P1 / M**.

---

## 5. `include/symmath/core/constants.hpp` (36 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (36 LOC): `pi()` segue `constant("pi")` em
> `constants.hpp:16`; `is_constant_named()` com `std::string_view` em
> `:34`. Sem `ConstantKind`, `constant_of()` ou `constant_kind_of()`.
> T-29 ainda aberto.

**What it does.** Provides typed-identity accessors for the mathematical
constants: `pi()`, `euler()`, and `imaginary_unit()` return `Constant` nodes
named `"pi"`, `"e"`, `"I"`, and `is_constant_named` tests a node against a
textual name. The header states that numeric values belong to the numeric
module, not the exact core.

**Concerns.**

- `constants.hpp:16,22,29` — constant identity is a string literal passed
  to `constant(...)`. There is no `ConstantKind` enum, so a user constant
  named `"pi"` is indistinguishable from the mathematical constant, and a
  typo (`"p1"`) compiles and silently creates a different constant.
- `constants.hpp:34` — `is_constant_named` takes a free `std::string_view`.
  Callers must know the exact spelling, and a new constant requires no
  compile-time signal when a consumer forgets to handle it.

**Proposal — T-29 `ConstantKind` (new, P2, S).**

Before (`constants.hpp:16,34`):

```cpp
SYMMATH_API inline Expression pi() { return constant("pi"); }
SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name);
```

After (sketch):

```cpp
enum class ConstantKind { Pi, Euler, ImaginaryUnit };  // append-only
SYMMATH_API Expression constant_of(ConstantKind kind);   // sole constructor for math constants
SYMMATH_API std::optional<ConstantKind> constant_kind_of(const Expression& e);
// is_constant_named stays as a spelling projection for legacy callers.
```

Short-term impact: `pi()`/`euler()`/`imaginary_unit()` delegate to
`constant_of`; no call-site changes needed. Long-term impact: "is this
`pi`?" becomes a type question, and user constants cannot impersonate
mathematical ones. Alternatives: keep strings and add a test that enumerates
them — rejected, a test pins today's spellings but does not stop a new
stringly constant; add a `bool is_pi()` per constant — rejected, that is N
predicates for one enum. Risk: low; the `Constant` node payload is
unchanged. Priority/effort: **P2 / S**.

---

## 6. `include/symmath/core/equivalence.hpp` (118 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (118 LOC): três `equivalent()` retornam `bool`
> (`equivalence.hpp:40,48,57`); `max_nodes = 4096` mágico em `:30`,
> sem `ResourceBudget`. Sem `EquivalenceVerdict`. P-04 ainda aberto.

**What it does.** Declares the mathematical-equivalence contract, explicitly
separated from structural `operator==`: three `equivalent` overloads (plain,
under `Assumptions`, under an `EquivalenceQuery` with a `max_nodes` budget),
`OrderResult`/`compare_values`, total `structural_order`, and
`expression_hash`/`alpha_equivalent`.

**Concerns.**

- `equivalence.hpp:40,48,57` — every `equivalent` overload returns a bare
  `bool`. `false` conflates "proven unequal", "not proven within budget",
  "not polynomializable", and "numeric payload present". A caller that
  wants to retry with a larger budget cannot distinguish a proof failure
  from a budget cut, and the header's own promise ("only true under proof")
  makes `false` a safe-but-useless answer.
- `equivalence.hpp:30` — `EquivalenceQuery::max_nodes` defaults to the
  magic `4096`. The budget is a policy, not a constant of nature, and it
  is not expressed as a `ResourceBudget` (T-12); two callers cannot tell
  whether a `false` came from their budget or the default.
- `equivalence.hpp:62` — `OrderResult` correctly includes `NotComparable`,
  but the header does not say what `compare_values` does for `Numeric`
  payloads, whose header comment says they are "not provable by design" —
  the ordering contract for the approximate world is left to the
  implementation.

**Proposal — P-04 `EquivalenceVerdict` (P1, M; T-12, T-06, E-01).** Reuses
the src-core P-04; the verdict type belongs in this header.

Before (`equivalence.hpp:57`):

```cpp
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                            const EquivalenceQuery& query);
// false: unproven? over budget? numeric? non-polynomializable? indistinguishable.
```

After (sketch):

```cpp
struct EquivalenceVerdict {
  bool proven_equal;                 // true only with a closed proof
  EquivalenceRefusal refusal;        // None | Unproven | BudgetExhausted(E-01) | NumericPayload
  std::optional<GateReport> proof;   // T-06: which gate closed, if any
};
EquivalenceVerdict equivalent_verdict(const Expression& l, const Expression& r,
                                      const EquivalenceQuery& query);
// bool equivalent(...) remains as `verdict.proven_equal`.
struct EquivalenceQuery { Assumptions assumptions; ResourceBudget budget{/* 4096 nodes, T-12 */}; };
```

Short-term impact: additive verdict overloads; the `bool` faces stay.
Long-term impact: budget failures become retryable signals, and
`compare_values` can report `NotComparable` with the same refusal vocabulary
instead of a second, ad-hoc one. Alternatives: return
`std::optional<bool>` — rejected, absence still does not say why; add a
`reason` string — rejected by E-02, strings drift and are not comparable.
Risk: medium; `equivalent` is called in hot paths, so the verdict must be
constructed without extra canonicalization. Priority/effort: **P1 / M**.

---

## 7. `include/symmath/core/error.hpp` (96 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (96 LOC): `Error` segue com defaults
> `kind = InvalidArgument`, `reason = nullptr` (`error.hpp:22-24`);
> `MaybeResult<T> = variant<optional<T>, Error>` em `:36`.
> Sem fábricas tipadas nem `TypedRefusal`. E-02/E-03 ainda abertos.

**What it does.** Defines the house error channel: `Error` (a `FailureKind`
plus a `const char*` reason), `Result<T>` as `std::variant<T, Error>`,
`MaybeResult<T>` as `std::variant<std::optional<T>, Error>`, and the
`ok`/`error_of`/`value_of` helpers. The header comment states the three
channels (verification, predictable input error, structural result) and that
`Expression()` null is forbidden as a sentinel.

**Concerns.**

- `error.hpp:22-25` — `Error` defaults to `kind = InvalidArgument` and
  `reason = nullptr`. A default-constructed `Error` looks like a genuine
  invalid-argument refusal, and `nullptr` reason is both "no reason" and
  "reason not recorded" — the same ambiguity `FrontierReport` has.
- `error.hpp:36` — `MaybeResult<T> = variant<optional<T>, Error>` nests an
  optional inside a variant. `ok()` for `MaybeResult` (`:52`) tests only
  that the first alternative is present, so a present-but-nullopt value and
  an error are distinguishable only by an extra `has_value()` check that
  every caller must remember.
- `error.hpp:65-95` — `error_of`/`value_of` abort via `reject` when misused.
  That is the house trap rule, but it means a `Result` cannot be probed
  defensively without first calling `ok`; a misordered probe is a crash,
  not a compile error.

**Proposal — E-02 typed refusal factories + E-03 attempt shape (P1, S).**

Before (`error.hpp:22-25,36`):

```cpp
struct Error {
  FailureKind kind = FailureKind::InvalidArgument;  // default looks like a real refusal
  const char* reason = nullptr;                     // absence or omission?
};
template <typename T> using MaybeResult = std::variant<std::optional<T>, Error>;
```

After (sketch):

```cpp
struct Error {
  FailureKind kind;                 // no default: construct via a named factory
  TypedRefusal refusal;              // enum, not const char*; reason string is diagnostic only
  const char* diagnostic = nullptr;  // static literal, never derived from kind
  static Error invalid_argument(TypedRefusal);
  static Error budget_exhausted(TypedRefusal);  // E-01 kinds, not ResourceLimit catch-all
};
// MaybeResult collapses to one discriminated shape with E-03's AttemptResult
// for internal strategies; public faces keep Result<T>.
```

Short-term impact: additive factories; existing `Error{kind, reason}`
aggregate construction keeps working during migration. Long-term impact:
`kind` stops being guessable from a default, and refusal reasons become
comparable values (E-02 rule 1). Alternatives: make `Error` a class with
private constructors only — rejected as too disruptive for a one-release
migration; document "never default-construct" — rejected, the default is
the bug. Risk: low; additive factories, no signature changes.
Priority/effort: **P1 / S**.

---

## 8. `include/symmath/core/expression.hpp` (1,441 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (1.534 LOC). Defaults conflitos persistem: `rational_value()`
> `expression.hpp:628`, `numeric_payload()` retornando `0.0` em `:634-640`,
> `fn_kind()` em `:648`, `bool_value_of()` em `:1085`;
> `rebuild()` segue sem validação em `:891`. Os acessores `try_*`
> (`try_rational()` `:654`, `try_symbol_identity()` `:659`,
> `try_fn_kind()` `:664`, `try_numeric_payload()` `:670`) já existiam
> **antes** da baseline (`da6d15e6`, `289d5759`) — incremento parcial,
> não S-12. Aterrisou append-only (não é C-05/T-08): `FnKind::Ceiling`
> `:176`, `BesselJ`/`BesselY` `:183-184`, `Conj` `:188`, `Ci` `:193`,
> `ArcSinh`/`ArcCosh` `:207-208` e fábricas `bessel_j()` `:1337`,
> `ceiling()`/`conj()`/`arcsinh()`/`arccosh()`; tabelas espelhadas
> manualmente em `src/core/serialization.cpp:24,38` (35→37).
> S-12/T-15/C-05 ainda abertos.

**What it does.** The core data model: `IntrusivePtr`/`NodePtr`, the `Node`
struct with an anonymous union payload (`NumericValue`, `Identifier`,
`FnPayload`, `ExtendedKind`, `RelationKind`, `bool`), the immutable
`Expression` handle over an intrusive refcount, `FnKind`/`RelationKind`/
`NodeCategory` enums, and roughly 120 factory functions (`symbol`, `number`,
`make_add`, `make_fn`, `integral_term`, the arithmetic operators, and the
elementary-function constructors). Every other header in this module builds
on it.

**Concerns.**

- `expression.hpp:431-450` — the union payload has manual lifetime: a
  `Node` is constructed/destroyed by type-specific code, and the `*_ref()`
  accessors abort on a wrong type (`expression.hpp:505-520`). The header
  exposes both the raw union members and the checked accessors, with a
  comment forbidding direct access — a rule enforced by convention, not by
  the type system.
- `expression.hpp:576,582,1389` — many projections use defensive defaults
  that conflate absence with a real value: `rational_value()` returns
  `Rational()` (zero), `numeric_payload()` returns `0.0`, `fn_kind()`
  returns `None`, `bool_value_of` returns `false`. The `try_*` accessors
  (`:602-618`) exist for only some payloads, so callers must memorize which
  projections are safe.
- `expression.hpp:839` — `rebuild(NodeIdentity, args)` is an explicit
  escape hatch that does not validate `node_invariants_hold` and loses the
  source payload. Malformed nodes are constructible through a public
  function, and only `deserialize_expression` checks invariants.
- `expression.hpp:560-566` — `type()` aborts on a null `Expression`, while
  `is_null()` is the only legitimate probe. The single-thread, non-atomic
  refcount (`expression.hpp:205-220`) is documented but nothing in the type
  prevents sharing an `Expression` across threads.

**Proposal — S-12 Projection Contract + T-15/C-05 (P1, L).** S-12 is new;
T-15 (fallible payload accessors) and C-05 (single payload-dispatch table)
are reused from src-core, and their header half is here.

Before (`expression.hpp:582,839`):

```cpp
SYMMATH_API double numeric_payload() const {   // 0.0: absent, or a real zero?
  if (!node_ || node_->type != identity_of(NumericNodeType::Approximate)) return 0.0;
  ...
}
SYMMATH_API Expression rebuild(NodeIdentity head, const std::vector<Expression>& arguments);
// payload discarded; no invariant check; malformed nodes are public.
```

After (sketch):

```cpp
// Every projection is total and discriminated (S-12):
std::optional<double> numeric_payload() const;          // absent = not Approximate
std::optional<ExtendedKind> extended_kind_of(const Expression&) const;
std::optional<bool> bool_value_of(const Expression&) const;
// *_ref() on Node become try_*_ref() returning optional<reference-witness>,
// and the union is driven by one C-05 dispatch table (construction, copy,
// move, destruction, accessors all read the same table).
// rebuild() is replaced by a fallible builder (S-04) returning Result<Expression>;
// the unchecked form moves to internal/ only.
```

Short-term impact: additive `optional` projections beside the existing
defaults; callers migrate one accessor at a time. Long-term impact: "is
this zero or absent?" stops being a per-callsite memory exercise, and
`rebuild` stops manufacturing invariant-violating nodes. Alternatives:
keep defaults and document "use `try_*`" — rejected, that is today's state
and the `try_*` set is incomplete; make `Expression` a `std::variant` of
typed nodes — rejected for now, the union and its size budget are deliberate
and C-05/T-15 preserve them. Risk: high; this is the largest header and
every `src/` file touches it, so the migration must be gated behind the
X-06 conformance test. Priority/effort: **P1 / L**. Also reuses T-10
(branded `VerifiedExpression` at publish points), T-03 (`expr_equal` over
`CanonicalKey`), T-08 (`FnKind` registry), and S-04 (fallible builder).

---

## 9. `include/symmath/core/failure.hpp` (85 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (85 LOC): `FailureKind` segue com exatamente 4
> valores (`failure.hpp:38-43`); `FrontierReport` com
> `reason = nullptr` em `:74-77`, sem `GateReport`. E-01 ainda aberto.

**What it does.** Defines `FailureKind` (exactly four values: `None`,
`NotSupported`, `InvalidArgument`, `ResourceLimit`), `failure_kind_name` /
`is_failure`, and `FrontierReport`, the rich `{expression, failure, reason}`
return used by the algebraic `*_report` faces. The header comment states the
three refusal channels and the precedence rule that only `failure`+`reason`
are significant under refusal.

**Concerns.**

- `failure.hpp:38-44` — `ResourceLimit` is the only kind for budget cuts,
  unproven candidates, and incomplete results. `ERROR_TAXONOMY.md` measures
  it doing four jobs; a caller that wants to retry with a larger budget
  cannot tell whether it should.
- `failure.hpp:74-83` — `FrontierReport` carries `reason` as a bare
  `const char*`. A kind is then sometimes derived from whether the string
  is null (the `inequality_solve` anti-pattern), and two faces can emit the
  same string for different kinds.
- `failure.hpp:38-44` — `NotSupported` doubles as the default for
  result structs elsewhere, so a default-constructed result is
  indistinguishable from a genuine "not implemented" refusal (E-05).

**Proposal — E-01 split `ResourceLimit` + T-06 gate report (P1, L).**

Before (`failure.hpp:38-44,74-83`):

```cpp
enum class FailureKind {
  None, NotSupported, InvalidArgument,
  ResourceLimit     // budget cut, not proven, incomplete, and catch-all
};
struct FrontierReport {
  Expression expression;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
```

After (sketch):

```cpp
enum class FailureKind {  // append-only: existing values keep their ordinals
  None, NotSupported, InvalidArgument, ResourceLimit,   // legacy, kept
  BudgetExhausted,   // a cap cut the work; retryable with a larger budget
  NotProven,         // a candidate exists; a verification gate did not close
  Incomplete         // partial result published; completeness not established
};
struct FrontierReport {
  Expression expression;
  FailureKind failure = FailureKind::None;
  GateReport gates;               // T-06: which gate, with its own kind
  const char* reason = nullptr;   // diagnostic only, never the kind
};
```

Short-term impact: `failure_kind_name` gains three literals; `ResourceLimit`
stays legal during migration. Long-term impact: retry logic and refusal
text branch on a queryable kind instead of parsing strings, and the
`failure_matrix.hpp` table (E-08) must be extended in the same batch.
Alternatives: encode the distinction only in `reason` — rejected, that is
the current state; remove `ResourceLimit` outright — rejected, it breaks
pinned goldens and the append-only rule. Risk: low if `ResourceLimit` is
kept as a legacy value; medium only for the `GateReport` migration.
Priority/effort: **P1 / L**.

---

## 10. `include/symmath/core/failure_matrix.hpp` (458 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (658 LOC). Tabela cresceu (ocorrências de `FailureFamily::` 123→208)
> sem validação: nenhum `static_assert` de unicidade/consistência;
> `failure_matrix_lookup()` segue por texto retornando
> `const FailureMatrixEntry*` (`failure_matrix.hpp:630`); linhas
> `FailureKind::None` + razão não-nula persistem em `:160`
> (`fixed_point_structural_cycle`) e `:437` (`hessian_symmetry_unchecked`).
> Unicidade é só teste em tempo de execução
> (`tests/core_failure_matrix_test.cpp:91-92`). E-08 ainda aberto.

**What it does.** A read-only, append-only `constexpr` table
(`kFailureMatrix`) listing every canonical refusal `reason` literal, its
`FailureFamily`, and its `FailureKind`, plus lookup/formatting helpers
(`failure_matrix_lookup`, `for_each_failure_matrix_entry`,
`failure_matrix_as_text`). The header presents it as the single normative
place where a new literal must be registered before use in `src/`.

**Concerns.**

- `failure_matrix.hpp:84` — the table is a hand-written array with no
  validation. Nothing checks for duplicate `reason` strings, for a
  `reason` used with two different `FailureKind`s, or for a family/kind
  combination that contradicts rule 3 in the header comment. `failure_matrix_lookup`
  (`:430`) searches by reason text alone, so a duplicate silently returns
  the first match.
- `failure_matrix.hpp:160,383` — the table itself records rows that break
  its own rule 3: `fixed_point_structural_cycle` and
  `hessian_symmetry_unchecked` are `FailureKind::None` with a non-null
  reason. The header calls this "recorded as the code does today", which
  means the normative table normalizes the defect it exists to prevent.
- `failure_matrix.hpp:72-82` — `FailureMatrixEntry::producer` is free-form
  text, not a key. A producer typo is invisible, and the table cannot be
  checked against the actual producers by tooling.

**Proposal — E-08 `FailureMatrix` Validation (new, P1, M; with E-01).**

Before (`failure_matrix.hpp:430`):

```cpp
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(const char* reason);
// linear scan by text; duplicates return the first entry silently.
```

After (sketch):

```cpp
// Compile-time: a duplicate (family, reason) or a kind/reason pairing that
// contradicts the family x kind rules is a build error, not a review note.
static_assert(is_unique_by_reason(kFailureMatrix));
static_assert(all_entries_consistent_with_family_kind_rules(kFailureMatrix));
// Lookup is keyed on (family, reason) and returns nullopt, not nullptr,
// so "not in the matrix" is a value, not a null deref hazard.
std::optional<FailureMatrixEntry> lookup(FailureFamily, std::string_view reason);
// The two None+reason rows are migrated to a distinct "marker" kind or
// removed in the E-01 batch; the table no longer normalizes them.
```

Short-term impact: `static_assert`s plus a `lookup` overload; existing
`kFailureMatrix` access is unchanged. Long-term impact: the matrix becomes
a checked contract — a new literal must satisfy the rules before it can
exist, instead of being audited after the fact. Alternatives: keep the
table and add a runtime test — accepted as a stopgap only, since the table
is `constexpr` and the checks are free at compile time; generate the table
from `src/` — rejected, the header states the table is the norm and code
must pass through it first. Risk: low; the risk is a false-positive in the
consistency predicate, mitigated by landing the checks after the E-01
migration. Priority/effort: **P1 / M**. Tested by X-09 (name totality).

---

## 11. `include/symmath/core/format.hpp` (84 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): SEM PROPOSTA —
> revalidado, intocado.** Arquivo idêntico à baseline (84 LOC):
> `format_into()` em `format.hpp:50,60`, `operator<<` sob
> `SYMMATH_NO_IO` em `:81`. Nada a marcar; C-06/X-06 continuam
> dependentes da implementação, como no texto original.

**What it does.** Declares the only text-producing boundary in the system:
`format` for `Expression`, `Assumption`, and `Assumptions`, the allocation-
free `format_into` buffer forms, and `join`. The header states that no
semantics depend on strings and that the current form is a stable prefix
dump.

**Concerns.**

- `format.hpp:50,60` — `format_into` returns the number of bytes needed
  and, per the docs, writes nothing when the buffer is too small. The
  return value alone cannot distinguish "exactly fits" from "needed more"
  without a second call, and a null buffer with a nonzero capacity is not
  specified.
- `format.hpp:81` — `operator<<` is compiled out under `SYMMATH_NO_IO`,
  so the same expression has a streamable and a non-streamable face
  depending on a build flag that is invisible at the call site.

**No proposal.** This header is a thin declaration layer over
`src/core/format.cpp`, and the defects that matter — empty-case fallthrough
in `predicate_label`, `format(Assumptions)` deduping by splitting rendered
text, recursive unbounded `dump` — live in the implementation and are
already covered by C-06 (total presentation tables) and X-06 (conformance).
Changing the header (for example, returning a `Result<std::string>` from
`format`, or a `FormatOutcome` from `format_into`) would break every caller
for no benefit: `format` has no failure channel to model, and the
`format_into` "bytes needed" convention is the standard two-call idiom. The
`SYMMATH_NO_IO` split is a deliberate embedded-profile decision, documented
at `:72-74`, and the header already routes embedded callers to
`format_into`. If C-06's totality work finds a header-visible gap, that is
when a header change should be proposed — not speculatively now.

---

## 12. `include/symmath/core/free_symbols.hpp` (37 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): SEM PROPOSTA —
> revalidado, intocado.** Arquivo idêntico à baseline (37 LOC):
> `mentions_symbol()` em `free_symbols.hpp:21`, `free_symbols_of()` em
> `:35`. Facade de delegação inalterada; sem proposta a marcar.

**What it does.** A public facade for free-symbol analysis:
`mentions_symbol`, `has_free_symbol`, and `free_symbols_of` (first-
appearance order, no duplicates). The header states the implementation
lives once in `src/internal` and this facade only delegates, respecting
binders (`Lambda`, `Sum`, `Product`, `Integral`, `Series`).

**Concerns.**

- `free_symbols.hpp:21` — `mentions_symbol` takes the symbol as an
  `Expression` (a `Symbol` node), not as an `Identifier`. Callers must
  construct a node to ask about a name, and passing a non-`Symbol`
  expression is silently accepted by the signature.
- `free_symbols.hpp:35` — `free_symbols_of` returns `std::vector<Identifier>`,
  discarding whether a free occurrence was a plain symbol or appeared under
  a binder's scope check. The result is correct for "which names are
  free", but a caller that needs the occurrence site cannot recover it
  from this return type.

**No proposal.** The header is a delegation facade by design, and the
header comment explicitly says it must not grow a second implementation.
Neither concern is a header defect: `mentions_symbol` taking an
`Expression` matches the `Expression`-centric API everywhere else in this
module, and `free_symbols_of` returning `Identifier`s is the documented
contract ("identificadores livres, sem duplicatas"). A richer return type
(occurrences with positions) would belong in a new internal API, not in a
change to this facade, and there is no caller evidence in this module that
such a type is needed. The binder-correctness risk lives in the single
`src/internal` implementation, which is where X-01 property tests should
target it — not here.

---

## 13. `include/symmath/core/gaussian_value.hpp` (172 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): IMPLEMENTED**
> (núcleo; 183 LOC). Expoente assinado aterrissou em
> `3809eea5` (D-04): `gaussian_pow_signed()` em
> `gaussian_value.hpp:168-169` (`long long`; `nullopt` sse base zero e
> expoente negativo), delegado ao `gaussian_pow()` unsigned de `:157`.
> O nome distinto (em vez de sobrecarga) é a variante do desenho
> registrada no próprio header (`:164-167`). **Residual aberto:** a
> forma de recusa `GaussianResult` (valor + `GaussianRefusal`) não
> aterrissou — `gaussian_div()`/`gaussian_pow()` seguem `std::optional`.

**What it does.** The immutable exact `Q(i)` value type `GaussianValue`
(real and imaginary parts as normalized `Rational`s), with a private
constructor and friend factory `gaussian_value`, plus arithmetic
(`gaussian_add`/`_sub`/`_mul`/`_div`/`_pow`) and collapse helpers
(`gaussian_collapsed_rational`, `gaussian_to_double`). The header explains
why it is a sibling facade rather than a third `NumericValue` alternative
(node-size budget).

**Concerns.**

- `gaussian_value.hpp:157-159` — `gaussian_pow` takes only an
  `unsigned long long` exponent. Negative powers (the common `z^-1` case)
  have no representation, so callers must invert the base and negate
  manually, and a zero base with a negative exponent is unrepresentable
  rather than a named refusal.
- `gaussian_value.hpp:149` — `gaussian_div` returns
  `std::optional<GaussianValue>` and `gaussian_pow` likewise. Zero-divisor
  and zero-base-negative-exponent failures are both plain absence, with no
  refusal kind to distinguish them (E-02).

**Proposal — E-03 attempt shape / signed power overload (P2, S).**

Before (`gaussian_value.hpp:157-159`):

```cpp
SYMMATH_API std::optional<GaussianValue> gaussian_pow(const GaussianValue& base,
                                                      unsigned long long exponent);
// z^-1: no way to say it. z^0 with z == 0: also just nullopt.
```

After (sketch):

```cpp
SYMMATH_API std::optional<GaussianValue> gaussian_pow(const GaussianValue& base,
                                                      long long exponent);  // signed; nullopt iff base==0 && exponent<0
// The unsigned overload stays for compatibility and delegates.
// Div/pow gain a refusal-carrying form for new callers (E-03):
struct GaussianResult { std::optional<GaussianValue> value; GaussianRefusal refusal; };
```

Short-term impact: one additive overload; existing unsigned callers are
untouched. Long-term impact: `Q(i)` powers are total over the integers, and
refusals become named instead of bare absence. Alternatives: change the
existing signature to `long long` — rejected, it breaks unsigned callers
and the `unsigned` choice is load-bearing for the `pow` loop; keep the
unsigned form and document inversion — rejected, that is the current
manual workaround. Risk: low; the signed form delegates to the unsigned
implementation after a reciprocal. Priority/effort: **P2 / S**.

---

## 14. `include/symmath/core/head.hpp` (93 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (93 LOC): acessores sentinela em `head.hpp:51`
> (`structural_type()` → `Rational`), `:56` (`symbolic_name()` →
> `Identifier()` vazio), `:61` (`functional_term()` → `Expression()`
> nula); default `kind_ = Structural`, `structural_type_ = Rational`
> em `:72-73`. Sem `ValidatedHead` (variant). T-27 ainda aberto.

**What it does.** Defines `HeadKind` (`Structural`, `Symbolic`, `Functional`)
and the `Head` value type, plus `head(const Expression&)`. `Head` answers
"under which identity is this expression", including user-defined function
heads, for the rule engine.

**Concerns.**

- `head.hpp:51,56,61` — the three accessors return sentinel defaults that
  are indistinguishable from legitimate values: `structural_type()` returns
  `identity_of(NumericNodeType::Rational)` for a non-structural head,
  `symbolic_name()` returns an empty `Identifier`, and `functional_term()`
  returns a null `Expression`. A caller checking `structural_type()` cannot
  tell "this head is `Add`" from "this head is not structural at all".
- `head.hpp:72-75` — the state is three parallel fields (`kind_`,
  `structural_type_`, `symbol_`, `term_`) with only `kind_` discriminating
  which of the other three is meaningful. `Head` is publicly constructible
  by default and the fields are private, but the default-constructed value
  is a `Structural` head of type `Rational` — a real-looking identity for
  an uninitialized head.

**Proposal — T-27 `ValidatedHead` (new, P1, M; T-15 for the accessors).**

Before (`head.hpp:51-61,72-75`):

```cpp
SYMMATH_API NodeIdentity structural_type() const;  // Rational when not structural
SYMMATH_API Identifier symbolic_name() const;      // empty Identifier when not symbolic
SYMMATH_API Expression functional_term() const;    // null Expression when not functional
private:
  HeadKind kind_ = HeadKind::Structural;
  NodeIdentity structural_type_ = identity_of(NumericNodeType::Rational);
  Identifier symbol_; Expression term_;
```

After (sketch):

```cpp
// A variant: exactly one payload, exactly one kind. No sentinel defaults.
using Head = std::variant<StructuralHead, SymbolicHead, FunctionalHead>;
struct StructuralHead { NodeIdentity type; };     // validated, non-Count
struct SymbolicHead   { Identifier symbol; };     // non-empty
struct FunctionalHead { Expression term; };       // non-null
std::optional<NodeIdentity> structural_type(const Head&) const;  // absent if not Structural
```

Short-term impact: the three `HeadKind`-guarded factories stay; the
accessors become `optional`-returning free functions. Long-term impact:
"what kind of head is this?" is a type question, and the rule engine
stops pattern-matching on fabricated `Rational` identities. Alternatives:
keep the fields and document "check `kind()` first" — rejected, that is
the current convention and it is exactly what the sentinel defaults
punish; add a `bool is_structural()` per kind — rejected, three booleans
still do not make the payload safe to read. Risk: medium; `Head` is used
by the engine's pattern matching, so the variant migration needs a
conformance test (X-06) first. Priority/effort: **P1 / M**.

---

## 15. `include/symmath/core/identifier_generator.hpp` (61 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (61 LOC): `advance()` em
> `identifier_generator.hpp:54` segue incrementando `counter_` sem
> checagem de overflow; nenhum `try_advance()` existe. S-06 ainda aberto.

**What it does.** A pure, immutable `IdentifierGenerator` that produces
deterministic derived tokens (`base#counter`) for alpha-renaming, without
global state. `generate()` returns the token for the current state;
`advance()` returns a new generator with the counter incremented.

**Concerns.**

- `identifier_generator.hpp:54` — `advance()` increments `counter_` with no
  overflow check. At `ULLONG_MAX` it wraps to `0`, silently re-issuing
  `base#0` and breaking the uniqueness the generator exists to provide.
  The header documents a trap for `generate()` when the counter does not
  fit (`:48-50`), but the overflow happens one step earlier, in `advance`,
  which is documented only as "counter + 1".
- `identifier_generator.hpp:58` — the generator has no notion of a budget
  or a maximum number of generated tokens, so a caller can exhaust the
  counter space without any signal until the wrap occurs.

**Proposal — S-06 checked counter (P2, S; src-core S-06, header half).**

Before (`identifier_generator.hpp:54`):

```cpp
SYMMATH_API IdentifierGenerator advance() const;
// counter_ + 1, unchecked: ULLONG_MAX wraps to 0 and re-issues base#0.
```

After (sketch):

```cpp
SYMMATH_API std::optional<IdentifierGenerator> try_advance() const;  // nullopt at ULLONG_MAX
SYMMATH_API IdentifierGenerator advance() const;                      // traps on overflow, as generate() does
```

Short-term impact: one additive `try_advance`; existing `advance` callers
keep the trap-on-overflow behavior but now at the right place. Long-term
impact: token uniqueness becomes a checked invariant rather than an
assumption about how many tokens a caller generates. Alternatives: saturate
at `ULLONG_MAX` — rejected, it would re-issue the same token forever;
keep wrapping and document it — rejected, a wrap that looks like a fresh
token is the worst failure mode. Risk: low; only callers near the maximum
counter are affected. Priority/effort: **P2 / S**.

---

## 16. `include/symmath/core/identifier.hpp` (125 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (125 LOC): construtor trap-only em
> `identifier.hpp:44`; nenhum `try_identifier()` (grep 0 ocorrências).
> T-15/S-04 ainda abertos.

**What it does.** The atomic name token: a fixed 32-byte inline buffer
(`max_length = 31`), a `Origin` enum (`User`/`Generated`), text/length
accessors, and origin-sensitive equality, ordering, and hashing. The header
states the design rationale (no heap allocation for names, explicit refusal
rather than truncation).

**Concerns.**

- `identifier.hpp:44` — the constructor traps via `reject` when the text
  exceeds `max_length` or a user name contains `'#'`. Untrusted input (a
  parser, a deserializer) therefore cannot probe validity without crashing
  the process; the header's own rationale ("fail loud and clear") is the
  program-invariant channel applied to user data.
- `identifier.hpp:101-103` — `data_` is a raw `char[32]` with a separate
  `length_` and `origin_`. The invariant "buffer is NUL-terminated and
  `length_` matches the text" is maintained by the constructor alone; there
  is no validated factory a caller can use to build an `Identifier` from
  untrusted text.

**Proposal — T-15/S-04 fallible factory (P1, M).**

Before (`identifier.hpp:44`):

```cpp
SYMMATH_API Identifier(std::string_view text, Origin origin = Origin::User);
// too long or '#' in a user name: reject() -> abort. No way to probe.
```

After (sketch):

```cpp
SYMMATH_API Result<Identifier> try_identifier(std::string_view text, Origin origin = Origin::User);
// typed refusal: TooLong | HashInUserName. The trapping constructor stays
// for trusted, internally generated names.
```

Short-term impact: one additive factory; all existing construction sites
are untouched. Long-term impact: deserialization and parsing stop
aborting on malformed names, which is the S-04 fallible-builder boundary
applied to the smallest token in the system. Alternatives: make the
constructor return `optional<Identifier>` — rejected, it breaks every
construction site in the codebase; truncate long names — explicitly
rejected by the header's own rationale. Risk: low; additive only.
Priority/effort: **P1 / M**.

---

## 17. `include/symmath/core/index.hpp` (91 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (91 LOC): agregada pública em `index.hpp:43-47`;
> `span()` sem validar em `:79-81` (limites negativos seguem sem
> especificação). A base 1 já estava documentada na baseline
> (`:6,16-17,54-56` — D-14), o que não satisfaz o selamento T-30:
> nenhum `Result<Index>`, campos privados ou accessors. T-30 ainda aberto.

**What it does.** Typed part addresses: `IndexKind` (`Position`, `FromEnd`,
`All`, `Span`) and an `Index` struct with `start`/`stop`, plus factories
`position`, `from_end`, `all`, and `span`. The header documents the
contract: 1-based positions, `position(n)` with `n < 1` traps, `span(a,b)`
with `a > b` yields an empty selection (not an error), and out-of-range
extraction returns a null `Expression`.

**Concerns.**

- `index.hpp:43-47` — `Index` is a plain aggregate with public `kind`,
  `start`, and `stop`. The factories validate, but `Index{IndexKind::Position, 0, 0}`
  compiles and describes an invalid address; the documented contracts are
  enforced only on the factory path.
- `index.hpp:79-81` — `span()` accepts any `from`/`to`, including negative
  bounds and `from > to`. The header declares `from > to` an empty
  selection, but negative bounds are not addressed at all: are they
  `FromEnd` semantics or an error? The extraction code must guess.

**Proposal — T-30 `ValidatedIndex` (new, P2, S).**

Before (`index.hpp:43-47,79`):

```cpp
struct Index {
  IndexKind kind = IndexKind::Position;
  long long start = 0;
  long long stop = 0;   // freely writable; no invariant
};
SYMMATH_API inline Index span(long long from, long long to) {
  return Index{IndexKind::Span, from, to};   // negative bounds: unspecified
}
```

After (sketch):

```cpp
// Sealed: construction only through validated factories, fields private.
class Index {
 public:
  static Result<Index> position(long long n);    // n >= 1, else typed refusal
  static Result<Index> from_end(long long n);    // n >= 1
  static Index all();
  static Index span(long long from, long long to); // from/to >= 1; from > to = empty, documented
  IndexKind kind() const; long long start() const; long long stop() const;
};
```

Short-term impact: additive accessors; `index_equal` is unchanged.
Long-term impact: an `Index` value cannot describe an invalid address, and
the negative-`span` question gets an answer in the type instead of in
extraction code. Alternatives: keep the aggregate and validate in
extraction — rejected, that is the current split and it duplicates the
contract per consumer; document negative bounds as errors — rejected,
documentation does not stop the aggregate construction. Risk: low;
`Index` is a small, leaf type. Priority/effort: **P2 / S**.

---

## 18. `include/symmath/core/integer.hpp` (471 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (471 LOC): mutadores públicos `Limbs::at()`
> `integer.hpp:95`, `operator[]` `:108`, `pop_back()` `:125`,
> `push_back()` `:130`; `from_decimal()` `:267`, `to_long_long()` `:304`
> e `pow(unsigned)` `:363` seguem trap-only, sem `try_*` nem orçamento.
> T-33 ainda aberto.

**What it does.** Arbitrary-precision integers: the `Limbs` magnitude
storage (inline up to two 32-bit limbs, heap beyond, sign in a metadata
word) and the immutable `Integer` class with arithmetic, `divmod`, `pow`,
`gcd`, and decimal conversion. The header states the contract: immutable,
no global state, text only at the boundaries.

**Concerns.**

- `integer.hpp:95,125,130` — `Limbs` exposes mutable `at()`,
  `operator[]`, `pop_back`, and `push_back` publicly. The invariants the
  implementation relies on (little-endian, no trailing zero limbs, sign
  only in the metadata word) can be broken by any caller, and the class
  cannot distinguish its own internal mutation from external misuse.
- `integer.hpp:267,304,336,363` — `from_decimal`, `to_long_long`,
  `divmod`, and `pow` all trap on invalid input (bad digits, out of range,
  division by zero, unbounded exponent). There is no fallible form, so a
  caller parsing untrusted text must pre-validate, and `pow(unsigned)` has
  no budget (T-12).

**Proposal — T-33 `SealedLimbs` + E-02 fallible boundaries (P2, M; T-12
for the `pow` budget).**

Before (`integer.hpp:95,267`):

```cpp
std::uint32_t& at(std::size_t index);           // public mutation; invariants unenforced
SYMMATH_API static Integer from_decimal(std::string_view digits);
// bad digit or empty input: reject() -> abort, on untrusted text.
```

After (sketch):

```cpp
// Limbs' mutators become private; a small set of validated operations
// (grow_to, push, trim) enforce "no trailing zero limbs" at the boundary.
class Limbs { /* at() becomes a const accessor; mutation via checked ops */ };
SYMMATH_API Result<Integer> try_from_decimal(std::string_view digits);  // typed refusal
SYMMATH_API std::optional<long long> try_to_long_long() const;          // nullopt out of range
SYMMATH_API Integer pow(unsigned exponent, ResourceBudget budget);      // T-12
```

Short-term impact: additive `try_*` factories; the trapping forms stay for
internal use. Long-term impact: `Integer`'s representation invariants
become structural, and untrusted text stops aborting the process.
Alternatives: keep `Limbs` public and document the invariants — rejected,
the current public mutators are the hazard; add a `validate()` method —
rejected, a post-check can be forgotten, as with `rebuild` (§8). Risk:
medium; `Limbs` is touched by every integer operation, so the sealing
needs the existing integer test suite as a gate. Priority/effort: **P2 / M**.

---

## 19. `include/symmath/core/interval.hpp` (145 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (145 LOC): `IntervalRefusal` existe (`interval.hpp:18`)
> mas `build()` `:44`, `div()` `:96` e `pow()` `:102` seguem
> `std::optional<RationalInterval>`; teto de `pow()` não documentado
> como orçamento. Sem `IntervalResult`. T-17 ainda aberto.

**What it does.** Exact interval arithmetic over rational endpoints:
`RationalInterval` with `add`/`sub`/`mul`/`neg`/`scale`/`div`/`pow`/
`sqrt`/`intersection`/`contains`, and an `IntervalRefusal` enum
(`Accepted`, `OrdemInvalida`, `ZeroNoIntervalo`, `RaizNaoPerfeita`).

**Concerns.**

- `interval.hpp:18-23,44,96,102,107,126` — the header defines
  `IntervalRefusal`, but almost no operation uses it. `build`, `div`, `pow`,
  `sqrt`, and `intersection` all return bare `std::optional<RationalInterval>`,
  so a zero divisor, a negative exponent, an imperfect square root, and an
  empty intersection are the same `nullopt`. The refusal vocabulary exists
  and is then not used by the signatures.
- `interval.hpp:102` — `pow(long long)` returns `nullopt` for a negative
  exponent, but the header does not state whether a large exponent hits a
  cap (the implementation caps at 1024) or is computed by repeated
  multiplication. The cap is an implementation detail, not a contract.

**Proposal — T-17 `IntervalResult` (P1, M; T-12 for the `pow` cap).**
Reuses the src-core T-17; the result type belongs in this header.

Before (`interval.hpp:44,96`):

```cpp
SYMMATH_API static std::optional<RationalInterval> build(Rational lower, Rational upper);
SYMMATH_API std::optional<RationalInterval> div(const RationalInterval& other) const;
// nullopt: order invalid? divisor contains zero? both, indistinguishable.
```

After (sketch):

```cpp
struct IntervalResult {
  std::optional<RationalInterval> value;
  IntervalRefusal refusal = IntervalRefusal::Accepted;  // now actually used
};
static IntervalResult build(Rational lower, Rational upper);
IntervalResult div(const RationalInterval&) const;
IntervalResult pow(long long exponent, ResourceBudget budget = /* 1024 */);
// The bare-optional forms stay as projections during migration.
```

Short-term impact: additive result overloads; `IntervalRefusal` stops
being decorative. Long-term impact: interval failures become named, and
the `pow` cap becomes a documented budget rather than a hidden constant.
Alternatives: keep `optional` and add a separate `*_refusal()` query —
rejected, two calls can disagree; keep the enum and document each `nullopt`
— rejected, that is the current state and the enum already exists unused.
Risk: low; the type is small and self-contained. Priority/effort: **P1 / M**.

---

## 20. `include/symmath/core/machine_precision.hpp` (91 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (91 LOC): global mutável `machine_precision()`
> `machine_precision.hpp:55` e `set_machine_precision()` `:61`;
> `machine_power_of_ten()` retornando `double` em `:90` (saturação).
> `machine_precision_from_ieee()` `:49` já existia antes da baseline
> (`e05cb12e`) e não é o valor validado por `Result` proposto.
> S-07 ainda aberto.

**What it does.** The single source of truth for floating-point machine
precision: `MachinePrecision` (mantissa/exponent bits, decimal digits,
`eps`), `machine_precision()` / `set_machine_precision()`, and derived
queries (`machine_eps`, `machine_default_tolerance`, `machine_power_of_ten`,
…). The header states the single-thread contract and that `set_*` is
initialization-before-use.

**Concerns.**

- `machine_precision.hpp:55,61` — the configuration is a mutable global
  returned by reference. Any call to `set_machine_precision` after first
  use silently changes the meaning of every previously derived tolerance,
  and the header's "no synchronization, single-thread" contract is a
  comment, not a type. A result computed under one precision is
  indistinguishable from one computed under another.
- `machine_precision.hpp:30-35,90` — `MachinePrecision` default-constructs
  to all zeros, an invalid machine, and `machine_power_of_ten` saturates
  exponents outside `[-30, +18]` silently. Neither is a named refusal;
  `machine_power_of_ten` returns a clamped value that looks exact.

**Proposal — S-07 explicit precision contract (P2, M).**

Before (`machine_precision.hpp:55-61,90`):

```cpp
SYMMATH_API const MachinePrecision& machine_precision();   // mutable global
SYMMATH_API void set_machine_precision(MachinePrecision precision);
SYMMATH_API double machine_power_of_ten(long long exponent);  // saturates silently
```

After (sketch):

```cpp
// A validated value type, not a mutable global:
class MachinePrecision {
  static Result<MachinePrecision> from_ieee(unsigned mantissa, unsigned exponent);
  // decimal_digits and eps are derived, never stored independently.
};
// Consumers take a MachinePrecision by value (or a LimitsScope that restores
// the previous one); machine_power_of_ten returns optional<double> for
// out-of-range exponents instead of clamping.
```

Short-term impact: a validated `from_ieee` beside the existing setters;
the global stays during migration. Long-term impact: precision becomes a
parameter that travels with a computation, and saturation becomes an
explicit absence. Alternatives: keep the global and document
"initialize before use" — rejected, the header already documents it and
nothing enforces it; make `machine_power_of_ten` trap outside the range —
rejected, a library function should not abort on a range question.
Risk: medium; many numeric call sites read the global, so the value-based
form must be introduced incrementally. Priority/effort: **P2 / M**.

---

## 21. `include/symmath/core/node_invariants.hpp` (29 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (29 LOC): `node_invariants_hold()` em
> `node_invariants.hpp:20` e `invariant_violation()` retornando
> `const char*` genérico em `:27`. Sem `InvariantReport`/`GateReport`.
> T-06 ainda aberto.

**What it does.** Declares the AST well-formedness checker:
`node_invariants_hold(const Expression&)` and
`invariant_violation(const Expression&)` returning a problem string or
`nullptr`. The header states the checker exists for tests and debugging
while the structural fix (validated factories or a variant node) is
pending.

**Concerns.**

- `node_invariants.hpp:20,27` — the only failure channel is a `bool` plus
  a single generic `const char*` (`"invariante de no violada"`). Which
  invariant failed, for which node, and at which child is not recoverable
  from this API, so a failing test cannot localize the defect.
- `node_invariants.hpp:20` — `node_invariants_hold` returns `true` for a
  null expression. Null is absence, not a well-formed node, and collapsing
  the two means a caller cannot distinguish "checked and valid" from
  "there was nothing to check".

**Proposal — T-06 `GateReport` (P1, M; X-06 for the conformance test).**

Before (`node_invariants.hpp:20,27`):

```cpp
SYMMATH_API bool node_invariants_hold(const Expression& expression);
SYMMATH_API const char* invariant_violation(const Expression& expression);
// false + one generic string: which invariant, on which node, unknown.
```

After (sketch):

```cpp
struct InvariantReport {
  std::vector<GateResult> gates;   // T-06: arity, payload, depth, per node
  bool holds() const;              // derived from the gates, not asserted
};
InvariantReport check_node_invariants(const Expression& e);  // null = Absent gate
// node_invariants_hold stays as report.holds() for existing tests.
```

Short-term impact: additive report function; the `bool` form stays.
Long-term impact: invariant failures become diagnosable, and the report is
the same vocabulary `equivalent` (§6) and `FrontierReport` (§9) use.
Alternatives: return a longer string — rejected by E-02, strings are not
comparable; keep the `bool` and add tests — rejected, tests cannot localize
a failure the API does not report. Risk: low; read-only checker.
Priority/effort: **P1 / M**.

---

## 22. `include/symmath/core/node/node_descriptor.hpp` (51 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (51 LOC): `describe()` retornando ponteiro em
> `node_descriptor.hpp:32`, `all_node_descriptors()` vetor de ponteiros
> em `:38`. Sem forma `std::optional<NodeDescriptor>`/`std::span`.
> C-05 ainda aberto.

**What it does.** The central node introspection record: `NodeDescriptor`
(identity, canonical name, properties, `reserved` flag) and the queries
`describe`, `all_node_descriptors`, and `is_valid_properties`. The header
states descriptors carry no algorithm rules and that the registry is
derived from the family enums plus `node_identity_name`/`getNodeProperties`
to avoid a second table.

**Concerns.**

- `node_descriptor.hpp:32,38` — `describe` returns a pointer into a static
  store and `all_node_descriptors` returns a `std::vector` of pointers.
  The lifetime of the pointed-to descriptors is unspecified in the header;
  a caller storing the vector and using it after a rebuild (or in a
  different TU) has no contract to rely on.
- `node_descriptor.hpp:32` — `describe` returns `nullptr` for an invalid
  identity, which is the same value a caller gets for a reserved identity
  if the store does not include it. The header says reserved identities
  are included, but the `nullptr` channel cannot express "valid but
  reserved" versus "invalid" without the caller re-checking `is_valid`.

**Proposal — C-05 single dispatch table (P1, L; X-06).**

Before (`node_descriptor.hpp:32,38`):

```cpp
SYMMATH_API const NodeDescriptor* describe(NodeIdentity identity);
// nullptr: invalid, or valid-but-reserved if the store omits it?
SYMMATH_API std::vector<const NodeDescriptor*> all_node_descriptors();  // lifetime unspecified
```

After (sketch):

```cpp
// One table, owned by node_descriptor.cpp, built once from the family enums
// (C-05): describe() and getNodeProperties() read the same rows, so the
// properties and the descriptor cannot disagree.
std::optional<NodeDescriptor> describe(NodeIdentity) const;  // value, not pointer
std::span<const NodeDescriptor> all_node_descriptors();      // lifetime = table lifetime
```

Short-term impact: additive value-returning overloads; the pointer forms
stay during migration. Long-term impact: introspection becomes one source
of truth instead of a derived view that can drift from `node_properties`.
Alternatives: keep pointers and document the static lifetime — rejected,
the header does not document it and the `nullptr` ambiguity remains;
generate descriptors at compile time — accepted as the long-term form of
C-05, not as a first step. Risk: medium; `describe` is used by
serialization and format, so the value/span change needs the X-06
conformance test. Priority/effort: **P1 / L**.

---

## 23. `include/symmath/core/node/node_family.hpp` (30 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): SEM PROPOSTA —
> revalidado, intocado.** Arquivo idêntico à baseline (30 LOC):
> sentinela `Count` em `node_family.hpp:27`, regra append-only em `:13`.
> Sem proposta a marcar.

**What it does.** Defines `NodeFamily`, the first layer of the node
architecture: ten append-only families (`Numeric` … `Quantum`) plus a
`Count` sentinel. The header states it is a semantic grouping only, not a
C++ inheritance hierarchy.

**Concerns.**

- `node_family.hpp:22` — `Count` is the only sentinel, and the header does
  not state whether `Count` itself is ever a valid identity component.
  `is_valid_family` lives in `node_identity.hpp`, so this header's readers
  must go elsewhere to learn that `Count` is invalid.
- `node_family.hpp:14` — the enum is `std::uint8_t`-based and append-only,
  but nothing in the header constrains new families to be added "before
  `Count`" except the comment. A family appended after the sentinel would
  silently break `node_identity_count`-style range checks.

**No proposal.** This is a pure enum declaration with no state, no
failure channel, and no dispatch of its own. The validation rules that
matter — `Count` is invalid, ranges are derived from the enum, new values
go before the sentinel — are enforced in `node_identity.hpp` and are the
subject of C-05/X-06 there. Adding a `static_assert` or a helper to this
header would duplicate the validation that already lives in one place, and
the append-only discipline is a convention the header comment states
explicitly. The only header-appropriate improvement would be a comment, and
this analysis is not a comment. If C-05 materializes the family table as
data, this enum becomes a projection of that table — that is a C-05
increment, not a separate proposal for this file.

---

## 24. `include/symmath/core/node/node_identity_fwd.hpp` (37 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): SEM PROPOSTA —
> revalidado (38 LOC).** Apenas +1 LOC de comentário (`f281dddb`);
> defaults persistem: `family = Numeric`, `subtype = 0` em
> `node_identity_fwd.hpp:15-16`. Sem proposta a marcar.

**What it does.** The dependency-free forward declaration of `NodeIdentity`:
a `NodeFamily` plus a `std::uint16_t` subtype, with defaulted equality and
ordering and a `std::hash` specialization. Family headers include this
instead of `expression.hpp` to avoid include cycles.

**Concerns.**

- `node_identity_fwd.hpp:13-14` — a default-constructed `NodeIdentity` is
  `Numeric`/`0`, i.e. the `Rational` identity. "No identity" is not
  representable, so a default-constructed value looks like an explicit
  `Rational` node identity. The header comments do not call this out.
- `node_identity_fwd.hpp:21-23` — the `hash` packs family in the high
  16 bits and subtype in the low 16, which is collision-free only if
  `NodeFamily` values stay below `2^16` and subtypes stay below `2^16`.
  The `uint8_t` family enum makes the first bound safe, but the subtype
  bound is an assumption about every family enum.

**No proposal.** This header must stay dependency-free and minimal by
design — it is included by every family header precisely so they do not
have to include `expression.hpp`. The default-value hazard is real but
cannot be fixed here without breaking the include-cycle constraint: an
"invalid" sentinel would need a value outside the enum ranges, and
validation (`is_valid`, `is_valid_subtype`) already lives in
`node_identity.hpp`, which is the correct place for it. The hash packing
is sound given the `uint8_t` family enum and the `uint16_t` subtype field
are both fixed in this header; a static assertion on those bounds would be
a one-line addition, but it would guard an invariant that cannot change
without editing this same file. Both points are recorded so a future
`node_identity.hpp` change (C-05) revisits them; no separate header
proposal is warranted now.

---

## 25. `include/symmath/core/node/node_identity.hpp` (97 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (97 LOC): `family_of()` trap em
> `node_identity.hpp:23`, `node_identity_count()` `:31`,
> `is_valid_subtype()` `:70`. Sem `std::optional<NodeFamily>` nem
> tabela única de despacho. C-05 ainda aberto.

**What it does.** The query layer over `NodeIdentity`: `family_of`,
`node_identity_count`, `node_family_name`, `node_subtype_name`,
`node_identity_name`, and the validators `is_valid_family`,
`is_valid_subtype`, `is_valid`, `is_reserved_identity`, and
`is_constructible_identity`.

**Concerns.**

- `node_identity.hpp:23` — `family_of` dereferences `expression.type()`,
  which aborts on a null `Expression`. The header documents the trap, but
  a null check is the only safe way to call it, and the header does not
  offer a null-safe variant for the many call sites that probe first.
- `node_identity.hpp:31,70` — `node_identity_count` and
  `is_valid_subtype` are the range authorities, but the implementation
  duplicates the family/subtype knowledge in separate switches for names,
  counts, and reserved-ness. Adding a subtype requires editing several
  switches, and missing one is a silent runtime gap, not a compile error.

**Proposal — C-05 single dispatch table (P1, L; X-06).**

Before (`node_identity.hpp:23,31`):

```cpp
SYMMATH_API NodeFamily family_of(const Expression& expression);   // traps on null
SYMMATH_API std::size_t node_identity_count(NodeFamily family);
// counts, names, validity, and reserved-ness: separate hand-synced switches.
```

After (sketch):

```cpp
// One registry row per family: { enum range, name, reserved subtypes }.
// node_identity_count, is_valid_subtype, node_subtype_name, and
// is_reserved_identity all read the same rows (C-05), so adding a subtype
// is one edit and a missed view is a compile error, not a runtime gap.
std::optional<NodeFamily> family_of(const Expression&) const;  // nullopt on null
```

Short-term impact: the `optional` form is additive; the trapping form
stays. Long-term impact: identity validation becomes data, and the
`Count`-sentinel and reserved-identity rules are checked by one predicate
set. Alternatives: keep the switches and add a round-trip test for all
identities (X-06) — accepted as the stopgap, since the switches are
correct today; generate the table from the enums — the long-term form of
C-05. Risk: medium; `family_of` is called pervasively, so the `optional`
migration must be incremental. Priority/effort: **P1 / L**.

---

## 26. `include/symmath/core/node/node_properties.hpp` (65 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (66 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `getNodeProperties()` segue em `node_properties.hpp:55` retornando
> `None` ambíguo; nenhum `static_assert` de contiguidade. C-05/X-06
> ainda abertos.

**What it does.** Defines `NodeProperty` flags (`Commutative`, `Associative`,
`HasChildren`, `HasBoundVars`, `HoldsArguments`, `Numeric`, `Evaluatable`)
and the central table queries `getNodeProperties` / `hasProperty`. The
header states that only Add is Commutative, that reserved identities have
`None`, and that traversal policies do not live here.

**Concerns.**

- `node_properties.hpp:54` — `getNodeProperties` returns `None` for an
  invalid, reserved, or out-of-enum identity. A caller cannot distinguish
  "this identity has no properties" from "this identity does not exist",
  and `hasProperty(id, NodeProperty::None)` is always `false` (header
  `:61`), so the `None` result is also untestable as a property.
- `node_properties.hpp:26-35` — the flags are bit positions in a
  `uint32_t`. The implementation's validity check assumes the flags are
  contiguous, but the header does not state the contiguity invariant, so a
  future flag added out of order would silently break `is_valid_properties`.

**Proposal — C-05 + X-06 conformance (P1, M).**

Before (`node_properties.hpp:54`):

```cpp
SYMMATH_API NodeProperty getNodeProperties(NodeIdentity identity);
// None: no properties, reserved, or invalid identity — indistinguishable.
```

After (sketch):

```cpp
// Properties are read from the same C-05 registry row as the descriptor
// (node_descriptor.hpp), so getNodeProperties cannot disagree with
// describe(). A separate getNodeProperties_result returns
// optional<NodeProperty> to distinguish "valid, no properties" from
// "invalid identity".
static_assert(contiguous_flag_values<NodeProperty>());
```

Short-term impact: additive result form; the flag form stays.
Long-term impact: properties become one row in one table, and the
conformance test (X-06) can assert that every identity's properties agree
across `describe`, `getNodeProperties`, and `is_valid_properties`.
Alternatives: keep the table in `node_properties.cpp` and test it —
accepted as the stopgap; move the table into the header as `constexpr` data
— rejected, it would bloat every TU that includes the header. Risk: low;
the table is read-only. Priority/effort: **P1 / M**.

---

## 27. `include/symmath/core/node/types/algebraic_node.hpp` (21 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (22 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em
> `algebraic_node.hpp:18`; nenhum `try_identity_of()` (0 ocorrências
> em `include/symmath/core/`). C-05 ainda aberto.

**What it does.** Declares `AlgebraicNodeType` (`Add`, `Mul`, `Pow`,
`RootOf`, `Count`) and the constexpr `identity_of` mapping a subtype to its
`NodeIdentity`. All four subtypes are real nodes.

**Concerns.**

- `algebraic_node.hpp:17` — `identity_of` accepts any enum value,
  including the `Count` sentinel. `identity_of(AlgebraicNodeType::Count)`
  produces a `NodeIdentity` that `is_valid` must then reject; the factory
  itself does not guard the sentinel.
- `algebraic_node.hpp:17` — the mapping is one constexpr function per
  family header, duplicated across all ten family headers. There is no
  single place that lists every family's subtypes, so a new subtype is
  added by editing one header and hoping the name/property/descriptor
  switches notice (C-05).

**Proposal — C-05 single registry (P1, L).** Before (`algebraic_node.hpp:17`):

```cpp
constexpr NodeIdentity identity_of(AlgebraicNodeType subtype) {
  return NodeIdentity{NodeFamily::Algebraic, static_cast<std::uint16_t>(subtype)};
}  // Count accepted: validity is checked later, elsewhere.
```

After (sketch):

```cpp
// The registry row for Algebraic lists its subtypes; identity_of is
// generated from the row and rejects Count (and any out-of-range value)
// at the point of use, instead of manufacturing an invalid identity.
constexpr std::optional<NodeIdentity> try_identity_of(AlgebraicNodeType subtype);
```

Short-term impact: `identity_of` stays; `try_identity_of` is additive.
Long-term impact: the sentinel stops being a constructible identity, and
the family's subtype list lives in one row shared with names and
properties. Alternatives: keep the constexpr mapping and validate with
`is_valid` — rejected, that is the current two-step and it is forgettable;
assert in `identity_of` — rejected, a `constexpr` assert fires only in
constant-evaluation contexts. Risk: low; four subtypes, all real.
Priority/effort: **P1 / L** (the L is the shared C-05 work, not this file).

---

## 28. `include/symmath/core/node/types/atomic_node.hpp` (19 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (20 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em `atomic_node.hpp:16`;
> sem `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `AtomicNodeType` (`Symbol`, `Constant`, `Count`)
and its `identity_of` mapping. Both subtypes are real leaf nodes.

**Concerns.**

- `atomic_node.hpp:15` — same unchecked `identity_of`: `Count` produces an
  invalid identity that only `is_valid` catches downstream.
- `atomic_node.hpp:9-12` — the header says both subtypes "map to real
  `NodeTypes`", but the mapping to the payload union in `expression.hpp`
  (`symbol_id` for both `Symbol` and `Constant`) is not recorded here, so
  a reader must cross-reference `expression.hpp:438` to learn that the two
  share one payload member.

**Proposal — C-05 single registry (P1, L).** Before (`atomic_node.hpp:15`):

```cpp
constexpr NodeIdentity identity_of(AtomicNodeType subtype) {
  return NodeIdentity{NodeFamily::Atomic, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row: { Symbol -> payload symbol_id, Constant -> payload symbol_id }.
// The payload sharing is recorded once, and try_identity_of rejects Count.
constexpr std::optional<NodeIdentity> try_identity_of(AtomicNodeType subtype);
```

Short-term impact: additive `try_identity_of`; the mapping itself is
unchanged. Long-term impact: the payload-sharing fact stops being a
cross-file inference, and C-05's table can drive construction, destruction,
and accessors uniformly. Alternatives: add a comment recording the shared
payload — rejected, comments are what the current cross-reference already
is; keep the mapping and rely on `is_valid` — rejected, same two-step as
§27. Risk: low; two subtypes. Priority/effort: **P1 / L** (shared C-05).

---

## 29. `include/symmath/core/node/types/calculus_node.hpp` (27 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (28 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em `calculus_node.hpp:24`;
> sem `try_identity_of()` nem tabela de aridade. C-05 ainda aberto.

**What it does.** Declares `CalculusNodeType` (`Derivative`, `Integral`,
`Limit`, `Sum`, `Product`, `Series`, `Count`) and its `identity_of`
mapping. The header records that these were promoted from `FnKind` to
real nodes.

**Concerns.**

- `calculus_node.hpp:23` — unchecked `identity_of` (see §27): `Count`
  yields an invalid identity.
- `calculus_node.hpp:11-16` — each subtype's factory is named in a
  comment (`integral_term`, `make_sum`, …), but the header does not
  record arity or bound-variable shape. `Integral` has two arities (2 and
  4 arguments, `expression.hpp:1089-1103`), and that fact lives only in
  `node_invariants` and the factories — a consumer cannot learn arity
  from the identity header.

**Proposal — C-05 single registry (P1, L).** Before (`calculus_node.hpp:23`):

```cpp
constexpr NodeIdentity identity_of(CalculusNodeType subtype) {
  return NodeIdentity{NodeFamily::Calculus, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row per subtype carries arity and bound-variable shape, so
// node_invariants and the factories read one description instead of
// re-deriving it per call site.
struct CalculusNodeSpec { std::size_t arity; bool has_bound_vars; };
constexpr std::optional<NodeIdentity> try_identity_of(CalculusNodeType subtype);
```

Short-term impact: additive `try_identity_of` and a spec table.
Long-term impact: arity stops being a per-factory convention, and the
`Integral` 2-vs-4-arity question becomes data. Alternatives: document
arity in the header comments — rejected, the comments already exist and
are not checked; keep `Count` constructible — rejected, same sentinel
hazard as §27. Risk: low for the mapping; medium for the arity data, which
needs the X-06 conformance test. Priority/effort: **P1 / L** (shared C-05).

---

## 30. `include/symmath/core/node/types/evaluation_node.hpp` (19 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (20 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em `evaluation_node.hpp:16`;
> sem `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `EvaluationNodeType` (`Hold`, `Inactive`,
`Count`) and its `identity_of` mapping. Both subtypes are real nodes.

**Concerns.**

- `evaluation_node.hpp:15` — unchecked `identity_of`: `Count` produces an
  invalid identity.
- `evaluation_node.hpp:9-12` — `Hold` and `Inactive` are the two
  evaluation-suppression nodes, but the header does not distinguish their
  traversal semantics (`Hold` preserves arguments, `Inactive` never
  evaluates). The distinction lives in `node_properties` (`HoldsArguments`)
  and in the evaluation engine, so the identity header alone cannot tell a
  consumer whether a node holds its arguments.

**Proposal — C-05 single registry (P1, L).** Before (`evaluation_node.hpp:15`):

```cpp
constexpr NodeIdentity identity_of(EvaluationNodeType subtype) {
  return NodeIdentity{NodeFamily::Evaluation, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row carries the HoldsArguments property, so getNodeProperties
// and the traversal engines read one fact instead of re-deriving it.
constexpr std::optional<NodeIdentity> try_identity_of(EvaluationNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: the
Hold/Inactive distinction is data, and `NodeProperty::HoldsArguments`
stops being a separately maintained switch. Alternatives: keep the enum
and rely on `node_properties` — rejected, that is the duplication C-05
removes; document the distinction here — rejected, documentation is not a
dispatchable fact. Risk: low; two subtypes. Priority/effort: **P1 / L**
(shared C-05).

---

## 31. `include/symmath/core/node/types/functional_node.hpp` (20 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (21 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em `functional_node.hpp:17`;
> sem `try_identity_of()` nem registro de payload `FnPayload`. C-05
> ainda aberto.

**What it does.** Declares `FunctionalNodeType` (`Fn`, `Lambda`, `Apply`,
`Count`) and its `identity_of` mapping. All three subtypes are real nodes.

**Concerns.**

- `functional_node.hpp:16` — unchecked `identity_of`: `Count` produces an
  invalid identity.
- `functional_node.hpp:9-12` — `Fn` is the only node whose payload is a
  `FnPayload` (`expression.hpp:440`) shared between catalog functions and
  user-defined functions. The header does not record that `Fn` carries a
  payload, while `Lambda` and `Apply` carry none; a consumer must consult
  `expression.hpp` to learn which subtypes need payload construction.

**Proposal — C-05 single registry (P1, L).** Before (`functional_node.hpp:16`):

```cpp
constexpr NodeIdentity identity_of(FunctionalNodeType subtype) {
  return NodeIdentity{NodeFamily::Functional, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row records the payload member (FnPayload for Fn, none for
// Lambda/Apply), driving C-05's single payload-init/destroy table.
constexpr std::optional<NodeIdentity> try_identity_of(FunctionalNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: payload
construction stops being a per-subtype switch in `expression.cpp`, and the
`Fn` payload fact is recorded once. Alternatives: keep the mapping and
document the payload — rejected, the `expression.hpp` union comment already
does and it is not enforced; add a `has_payload` predicate per family —
rejected, that is another hand-synced table. Risk: low; three subtypes.
Priority/effort: **P1 / L** (shared C-05).

---

## 32. `include/symmath/core/node/types/linear_algebra_node.hpp` (22 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (23 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count`/`Tensor` reservado em
> `linear_algebra_node.hpp:19`; sem `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `LinearAlgebraNodeType` (`Matrix`, `Tensor`,
`Count`) and its `identity_of` mapping. `Matrix` is a real node;
`Tensor` is reserved.

**Concerns.**

- `linear_algebra_node.hpp:18` — unchecked `identity_of`: `Count` produces
  an invalid identity, and `identity_of(Tensor)` produces a *valid but
  reserved* identity that only `is_reserved_identity` distinguishes from a
  constructible one. The header comment says `Tensor` is reserved, but the
  mapping does not encode that.
- `linear_algebra_node.hpp:12-13` — `Determinant`/`Transpose`/`Inverse`/
  `Trace` are functions applied to matrices, not nodes, but the header
  does not state which operations are nodes versus functions in a
  machine-readable way; a consumer must know the convention.

**Proposal — C-05 single registry (P1, L).** Before (`linear_algebra_node.hpp:18`):

```cpp
constexpr NodeIdentity identity_of(LinearAlgebraNodeType subtype) {
  return NodeIdentity{NodeFamily::LinearAlgebra, static_cast<std::uint16_t>(subtype)};
}  // Tensor: valid but reserved; Count: invalid. Both pass this mapping.
```

After (sketch):

```cpp
// Registry row marks Tensor reserved, so is_constructible_identity reads
// the same fact and try_identity_of can distinguish "reserved" from "real".
constexpr std::optional<NodeIdentity> try_identity_of(LinearAlgebraNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: reserved
status stops being a comment, and `is_constructible_identity` becomes a
table lookup. Alternatives: keep the comment and rely on
`is_reserved_identity` — rejected, that switch is exactly the duplication
C-05 removes; remove `Tensor` until it is real — rejected, the append-only
enum keeps its ordinal for future use. Risk: low; two subtypes.
Priority/effort: **P1 / L** (shared C-05).

---

## 33. `include/symmath/core/node/types/logic_node.hpp` (22 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (23 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em `logic_node.hpp:19`;
> sem `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `LogicNodeType` (`Boolean`, `Relation`,
`LogicalOp`, `Count`) and its `identity_of` mapping. The header records
that `Relation`/`LogicalOp` carry a `RelationKind` payload.

**Concerns.**

- `logic_node.hpp:18` — unchecked `identity_of`: `Count` produces an
  invalid identity.
- `logic_node.hpp:9-12` — `Relation` and `LogicalOp` share the
  `relation` payload member, but `Boolean` uses `boolean_value`. The header
  records the sharing in prose, not in data, so the payload-init switch
  in `expression.cpp` must re-derive which subtypes share a member.

**Proposal — C-05 single registry (P1, L).** Before (`logic_node.hpp:18`):

```cpp
constexpr NodeIdentity identity_of(LogicNodeType subtype) {
  return NodeIdentity{NodeFamily::Logic, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row records the payload member (relation for Relation and
// LogicalOp, boolean_value for Boolean), driving the single payload table.
constexpr std::optional<NodeIdentity> try_identity_of(LogicNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: the
shared-payload fact is data, and `relation_kind_of`/`logic_op_of` (§8)
can be generated from the same row. Alternatives: keep the prose and the
payload switch — rejected, that is the current duplication; add a payload
enum per family — rejected, another hand-synced table. Risk: low; three
subtypes. Priority/effort: **P1 / L** (shared C-05).

---

## 34. `include/symmath/core/node/types/numeric_node.hpp` (28 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado desde a baseline (28 LOC — o único `node/types/*.hpp`
> sem o +1 de comentário): `identity_of()` segue aceitando `Count` e
> `SpecialFunction` reservado em `numeric_node.hpp:24`; sem
> `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `NumericNodeType` (`Rational`, `Complex`,
`Approximate`, `Extended`, `SpecialFunction`, `Count`) and its
`identity_of` mapping. `SpecialFunction` is reserved; the others are real
nodes sharing the single `NumericValue` payload member (or, for
`Extended`, the `ExtendedKind` member).

**Concerns.**

- `numeric_node.hpp:24` — unchecked `identity_of`: `Count` produces an
  invalid identity, and `SpecialFunction` is valid-but-reserved with only
  a comment recording that special functions live in `FnKind` today.
- `numeric_node.hpp:11-19` — `Rational` and `Approximate` share one
  `NumericValue` union member (the `[F6]` unification), while `Complex`
  is a two-`Expression` node and `Extended` uses `ExtendedKind`. The
  header's comment notes the sharing, but the payload layout is only
  recorded in `expression.hpp:437-443`, so a reader of this header cannot
  tell which subtypes are leaves and which carry children.

**Proposal — C-05 single registry (P1, L).** Before (`numeric_node.hpp:24`):

```cpp
constexpr NodeIdentity identity_of(NumericNodeType subtype) {
  return NodeIdentity{NodeFamily::Numeric, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row records payload member and leaf/children shape, and marks
// SpecialFunction reserved. The Rational/Approximate unification is one row.
constexpr std::optional<NodeIdentity> try_identity_of(NumericNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: the
`[F6]` payload unification becomes table data, and promoting
`SpecialFunction` to a real node is one registry edit plus the
evaluation/format work the header already names. Alternatives: keep the
mapping and the comments — rejected, the comments are the current
cross-reference; remove `SpecialFunction` — rejected, append-only enum
keeps its ordinal. Risk: low; five subtypes. Priority/effort: **P1 / L**
(shared C-05).

---

## 35. `include/symmath/core/node/types/quantum_node.hpp` (24 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (25 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando toda a família reservada em
> `quantum_node.hpp:21`; sem `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `QuantumNodeType` (`Commutator`,
`AntiCommutator`, `Adjoint`, `TensorProduct`, `Count`) and its
`identity_of` mapping. The header states the whole family is reserved:
no quantum type is represented today, and `node_type_of` returns
`nullopt` for all of them.

**Concerns.**

- `quantum_node.hpp:20` — unchecked `identity_of`: every subtype except
  `Count` yields a *valid but reserved* identity, and `Count` yields an
  invalid one. The mapping itself carries no information that the family
  is unconstructible; a caller must consult `is_reserved_identity`
  separately.
- `quantum_node.hpp:9-12` — the family exists "to evolve independently
  without touching the core", but `identity_of` makes reserved identities
  freely constructible as values. A `NodeIdentity` for `Commutator` can
  be manufactured and passed anywhere, and only the construction layer
  refuses it.

**Proposal — C-05 single registry (P1, L).** Before (`quantum_node.hpp:20`):

```cpp
constexpr NodeIdentity identity_of(QuantumNodeType subtype) {
  return NodeIdentity{NodeFamily::Quantum, static_cast<std::uint16_t>(subtype)};
}  // every subtype: reserved; Count: invalid. Neither is distinguished here.
```

After (sketch):

```cpp
// Registry row marks the whole family reserved, so is_constructible_identity
// and the builder refuse at one place, and try_identity_of can return a
// reserved-specific refusal instead of a bare identity.
constexpr std::optional<NodeIdentity> try_identity_of(QuantumNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: a
reserved family cannot be mistaken for a constructible one, and promoting
a quantum subtype is a registry edit, not a comment change. Alternatives:
keep the enum and rely on `is_reserved_identity` — rejected, that switch
is the duplication C-05 removes; remove the family until it is real —
rejected, append-only and the header's stated purpose is independent
evolution. Risk: low; no real nodes exist yet. Priority/effort: **P1 / L**
(shared C-05).

---

## 36. `include/symmath/core/node/types/structural_node.hpp` (19 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (20 LOC). Apenas +1 LOC de comentário (`f281dddb`);
> `identity_of()` segue aceitando `Count` em `structural_node.hpp:16`;
> sem `try_identity_of()`. C-05 ainda aberto.

**What it does.** Declares `StructuralNodeType` (`List`, `Piecewise`,
`Count`) and its `identity_of` mapping. Both subtypes are real nodes.

**Concerns.**

- `structural_node.hpp:15` — unchecked `identity_of`: `Count` produces an
  invalid identity.
- `structural_node.hpp:9-12` — `Piecewise` has a documented arity shape
  (pairs of condition/value plus an optional default, `expression.hpp:
  970-981`), but the identity header does not record it. A consumer
  cannot learn `Piecewise`'s shape from this header alone.

**Proposal — C-05 single registry (P1, L).** Before (`structural_node.hpp:15`):

```cpp
constexpr NodeIdentity identity_of(StructuralNodeType subtype) {
  return NodeIdentity{NodeFamily::Structural, static_cast<std::uint16_t>(subtype)};
}
```

After (sketch):

```cpp
// Registry row records Piecewise's pair shape (even arity, optional
// trailing default), so node_invariants and the factory read one spec.
constexpr std::optional<NodeIdentity> try_identity_of(StructuralNodeType subtype);
```

Short-term impact: additive `try_identity_of`. Long-term impact: `Piecewise`
arity stops being a factory convention checked only by `node_invariants`.
Alternatives: document arity in the comment — rejected, the comment already
exists and is unchecked; keep `Count` constructible — rejected, same
sentinel hazard as §27. Risk: low; two subtypes. Priority/effort: **P1 / L**
(shared C-05).

---

## 37. `include/symmath/core/numeric_core.hpp` (50 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (50 LOC): `NumericFromExpression` com
> `refusal = NaoNumerico` em `numeric_core.hpp:32-34`;
> `expression_from_numeric()` segue `std::optional<Expression>` em
> `:49`. Sem `NumericConversion` unificado. E-02/E-03 ainda abertos.

**What it does.** The AST-to-facade bridge for numeric values:
`NumericRefusal` (`Accepted`, `NaoNumerico`, `ForaDeLongLong`,
`Estendido`), `NumericFromExpression`, `numeric_from_expression`, and
`expression_from_numeric`. The header states the two directions and their
named refusals (constants and composite forms are refused; exact values
outside `long long` are refusals, never truncation).

**Concerns.**

- `numeric_core.hpp:32-36` — `NumericFromExpression` defaults `refusal`
  to `NaoNumerico` and `value` to empty. A default-constructed result
  looks like a genuine "non-numeric" refusal, and a successful conversion
  must be distinguished by `value.has_value()`, not by `refusal`. The
  two fields can disagree (`value` present with a non-`Accepted` refusal)
  and nothing prevents it.
- `numeric_core.hpp:49` — `expression_from_numeric` returns a bare
  `std::optional<Expression>`, so "exact value outside `long long`" and
  any other failure are the same absence, even though this header owns a
  `NumericRefusal` vocabulary for exactly that distinction.

**Proposal — E-02/E-03 typed conversion result (P1, M).**

Before (`numeric_core.hpp:32-36,49`):

```cpp
struct NumericFromExpression {
  std::optional<NumericValue> value;
  NumericRefusal refusal = NumericRefusal::NaoNumerico;  // default looks like a refusal
};
SYMMATH_API std::optional<Expression> expression_from_numeric(const NumericValue& value);
// nullopt: outside long long, or anything else — indistinguishable.
```

After (sketch):

```cpp
// One discriminated result for both directions (E-03):
struct NumericConversion {
  std::optional<NumericValue> value;          // facade direction
  std::optional<Expression> expression;       // AST direction
  NumericRefusal refusal = NumericRefusal::Accepted;  // default = success, not a refusal
};
NumericConversion numeric_from_expression(const Expression&);
NumericConversion expression_from_numeric(const NumericValue&);
```

Short-term impact: additive result overloads; the current forms stay as
projections. Long-term impact: the `NumericRefusal` vocabulary is used by
both directions, and a conversion result cannot carry a value and a
refusal simultaneously. Alternatives: keep two separate structs and add a
refusal to `expression_from_numeric` — rejected, that is the current
asymmetry; return `Result<NumericValue>` — rejected, the facade direction
also needs the `Accepted`/`Estendido` distinction that `Error` does not
carry. Risk: low; self-contained bridge. Priority/effort: **P1 / M**.

---

## 38. `include/symmath/core/numeric_facade.hpp` (225 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (225 LOC): construtores não-`explicit`
> `NumericValue(int)` `numeric_facade.hpp:48` e `NumericValue(double)`
> `:63`; `numeric_add()` `std::optional` em `:122`;
> `numeric_accepts()` em `:166`; sentinelas em `RationalRecognition`
> `:185`. A ponte `NumericalResult` (D-11) aterrissou fora deste
> header, em `include/symmath/numeric/result.hpp:53` (`77c5feac`),
> e não satisfaz a proposta T-16/E-02 para esta facade. Ainda aberto.

**What it does.** The AST-independent numeric facade: the
`NumericValue` class (a `std::variant<Rational, double>` storage, exact
or machine kinds), free arithmetic (`numeric_add` … `numeric_neg`),
`numeric_accepts`, rational recognition (`recognize_rational`), and the
`NumericOrigin` vocabulary. The header states the promotion rules:
cross-domain promotion is allowed with an honest label, and approx-to-exact
does not exist.

**Concerns.**

- `numeric_facade.hpp:48-63` — four non-explicit constructors (`int`,
  `long long`, `Rational`, `double`). An `int` literal can convert to
  `NumericValue` implicitly, and the overload set invites accidental
  conversion of a `double` into the exact world or vice versa, contrary to
  the header's "no implicit promotion" discipline. The comment explains
  why the `int` overload exists, but implicitness is the hazard.
- `numeric_facade.hpp:122,146` — `numeric_add`/`numeric_div` return bare
  `std::optional<NumericValue>`. Overflow, zero divisor, and promotion
  failure are the same `nullopt`, even though `numeric_accepts`
  (`:166`) uses a `bool` + `const char*` refusal that is also not a typed
  kind (E-02).
- `numeric_facade.hpp:185-193` — `RationalRecognition` uses sentinel
  fields: `machine_mantissa_bits = 0` and `machine_resolution_floor = 0.0`
  mean "no acceptance" or "no floor" depending on context, and
  `achieved_error = 0.0` is both "perfect match" and "no representative".
  The presence of `representative` is the only reliable signal, and the
  header documents it as such only in a comment.

**Proposal — T-16 typed scalar payloads + E-02/E-03 (P1, M).**

Before (`numeric_facade.hpp:48-63,122`):

```cpp
SYMMATH_API NumericValue(int value);
SYMMATH_API NumericValue(double value);          // implicit: double -> exact-looking value
SYMMATH_API std::optional<NumericValue> numeric_add(const NumericValue&, const NumericValue&);
// nullopt: overflow, zero divisor (div), promotion failure — indistinguishable.
```

After (sketch):

```cpp
// Explicit factories only; no implicit conversion from double or int.
static NumericValue integer(long long);  static NumericValue rational(Rational);
static NumericValue machine(double);
// Arithmetic returns a discriminated result carrying the refusal kind:
struct NumericResult { std::optional<NumericValue> value; NumericRefusal refusal; };
NumericResult numeric_add(const NumericValue&, const NumericValue&);
// RationalRecognition gains a present/absent flag instead of sentinel zeros.
```

Short-term impact: additive explicit factories and result overloads; the
constructors become `explicit` (a source break, gated by a compile check
across the tree). Long-term impact: exact/approx promotion becomes a
visible, typed decision, and `NumericValue` stops being a drop-in for
`double`. Alternatives: keep implicit constructors and document the
promotion table — rejected, the header already documents it and the
overload set still invites accidents; keep `optional` arithmetic and add a
`numeric_refusal()` query — rejected, two calls can disagree.
Risk: medium; `NumericValue` is in the `Node` union, so constructor
changes affect every node construction. Priority/effort: **P1 / M**.

---

## 39. `include/symmath/core/numeric_value.hpp` (126 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (126 LOC): `approximately_equal()` com default
> `machine_default_tolerance()` em `numeric_value.hpp:64-65`;
> `compare()` `:74`; `operator/` propagando inf/NaN em `:103` sem
> recusa. S-07 ainda aberto.

**What it does.** The `Numeric` approximate-value type (a single `double`,
`SYMMATH_NO_IO`-aware formatting via `to_string`) with tolerance-based
`approximately_equal` and `compare`, arithmetic operators, and the
reference constants `kDefaultTolerance` and `kDisplayDecimalPlaces`.

**Concerns.**

- `numeric_value.hpp:64-65,74` — `approximately_equal` and `compare`
  default their `tolerance` to `machine_default_tolerance()`, a mutable
  global read at call time. The same comparison can flip its answer when
  `set_machine_precision` is called, and the call site gives no indication
  that a global is involved.
- `numeric_value.hpp:103` — `operator/` propagates infinity/NaN on
  division by zero silently. The header documents propagation, but there
  is no refusal channel: an approximate division by zero is a value,
  indistinguishable from a legitimate infinite result.

**Proposal — S-07 explicit tolerance (P2, S).**

Before (`numeric_value.hpp:64-65`):

```cpp
SYMMATH_API bool approximately_equal(Numeric other,
                                     double tolerance = machine_default_tolerance()) const {
  return std::fabs(value_ - other.value_) <= tolerance;  // global read, hidden
}
```

After (sketch):

```cpp
// Tolerance is a parameter, not a global default. A convenience overload
// takes a MachinePrecision by value (S-07) so the comparison carries its
// own precision context instead of reading the mutable global.
bool approximately_equal(Numeric other, double tolerance) const;  // no default
bool approximately_equal(Numeric other, const MachinePrecision& mp) const;
```

Short-term impact: one call-site migration to pass a tolerance (or a
`MachinePrecision`); the global default is removed from the signature.
Long-term impact: approximate comparisons become reproducible, and a
result computed under one precision cannot be silently re-interpreted
under another. Alternatives: keep the global default and document it —
rejected, the header already documents it and the mutation is invisible
at the call site; make `Numeric` store its tolerance — rejected, that
couples every approximate value to a precision it may not have been
computed under. Risk: low; `Numeric` is a leaf type. Priority/effort:
**P2 / S**.

---

## 40. `include/symmath/core/proof_origin.hpp` (49 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): SEM PROPOSTA —
> revalidado, intocado.** Arquivo idêntico à baseline (49 LOC):
> `ProofOrigin` append-only em `proof_origin.hpp:30`, sem helper
> `is_proven()`. Sem proposta a marcar; P-01/T-06 continuam
> dependentes de result structs em `src/`, como no texto original.

**What it does.** The append-only `ProofOrigin` enum (`Unverified`,
`ExactComputation`, `VerificationBySubstitution`, `RewritingProved`,
`ExhaustiveEnumeration`, `StructuralInduction`, `UserAssumed`) and its
canonical `proof_origin_name`. The header states the rules: append-only
ordinals, one name source, structural default `Unverified`.

**Concerns.**

- `proof_origin.hpp:30-46` — the enum is a pure vocabulary. Nothing in
  the header (or in the type) prevents a result struct from setting
  `VerificationBySubstitution` without having run the substitution gate;
  the header's own rule 3 says wiring is case-by-case, which means the
  proof claim is asserted by the producer, not derived from a report.
- `proof_origin.hpp:30` — `UserAssumed` is a valid `ProofOrigin` value
  with the same status as a real proof. A consumer checking "is this
  proven?" must remember to exclude `UserAssumed` and `Unverified` — two
  values, one check, no helper.

**No proposal.** The header is exactly what it should be: an append-only
vocabulary with one name source, and changing it alone fixes nothing —
the defect lives in result structs that *set* a `ProofOrigin` without a
`GateReport` behind it. That is P-01 (proof as a derived report) and
T-06, whose landing places are the result structs in `src/`, not this
enum. Adding a helper here (for example, `is_proven(ProofOrigin)`) would
only encode the `UserAssumed`/`Unverified` exclusion in one more place
and would not stop a producer from asserting a stronger origin. The
correct increment is to make `ProofOrigin` *derived* from a `GateReport`
at publication time (P-01), at which point this header needs no change
beyond possibly appending a value. Recording the concern here, rather
than inventing a header-only fix, keeps the vocabulary honest.

---

## 41. `include/symmath/core/rational_value.hpp` (194 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (247 LOC). Construtores trap-only persistem:
> `Rational(Integer, Integer)` em `rational_value.hpp:58`;
> nenhum `try_rational()` para `Rational` (os 3 hits de grep são
> `Expression::try_rational()` em `expression.hpp:654` e comentários).
> Aterrisou adjacente em `6ebb9f7e`: `exact_sqrt_report()` com recusa
> nomeada em `:195,202` — padrão análogo, não a fábrica proposta.
> T-15 ainda aberto.

**What it does.** The exact `Rational` value type (a normalized
`Integer` numerator/denominator pair, sign on the numerator) with
comparison, predicates, and the `igcd` helper. The header states the
normalization invariant is enforced once, in the constructor.

**Concerns.**

- `rational_value.hpp:57,69` — both two-argument constructors trap via
  `reject` on a zero denominator. A caller parsing untrusted text (a
  serialized rational, a user-supplied fraction) cannot probe validity
  without aborting the process; there is no `try_rational` factory.
- `rational_value.hpp:57` — the invariant "denominator positive,
  gcd-reduced" is enforced in the constructor, but the header does not
  expose a way to construct a `Rational` from an already-normalized pair
  without re-running normalization, so internal callers that know the
  pair is normalized pay for the check again (a minor performance
  concern, not a correctness one).

**Proposal — T-15 fallible factory (P2, S).**

Before (`rational_value.hpp:57`):

```cpp
SYMMATH_API Rational(const Integer& numerator, const Integer& denominator);
// denominator == 0: reject() -> abort. No way to probe from untrusted text.
```

After (sketch):

```cpp
SYMMATH_API Result<Rational> try_rational(const Integer& numerator,
                                          const Integer& denominator);  // typed refusal: ZeroDenominator
SYMMATH_API Result<Rational> try_rational(long long numerator, long long denominator);
```

Short-term impact: two additive factories; the trapping constructors stay
for internal, already-validated construction. Long-term impact: untrusted
fraction parsing stops aborting, matching the S-04 fallible-builder
boundary. Alternatives: make the constructors return `optional<Rational>`
— rejected, it breaks every construction site; pre-check the denominator
at each call site — rejected, that is the current duplication and it is
forgettable. Risk: low; additive only. Priority/effort: **P2 / S**.

---

## 42. `include/symmath/core/serialization.hpp` (35 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Header intocado (35 LOC): `deserialize_expression()` segue
> `std::optional<Expression>` em `serialization.hpp:33`, sem orçamento
> nem `DeserializeResult`. Aterrisou em `src/` (não neste header):
> tabelas `FnKind` de `src/core/serialization.cpp:24,38` 35→37,
> incluindo `Ceiling`/`BesselJ`/`BesselY`/`Conj`/`Ci`/`Hypergeometric2F1`/`ArcSinh`/`ArcCosh`
> — sincronia manual mantida, não o registro único T-08. S-04/T-08
> ainda abertos.

**What it does.** The structural serialization boundary:
`serialize_expression` (deterministic text, `null` for a null expression)
and `deserialize_expression` returning `std::optional<Expression>`. The
header states deserialization validates identity, payload, and invariants
before publishing, and that corrupt input returns `nullopt`, never a trap.

**Concerns.**

- `serialization.hpp:33` — `deserialize_expression` takes only a
  `std::string_view`. There is no depth budget or size parameter, so a
  maliciously deep input relies entirely on the implementation's internal
  cap, which the caller cannot set or inspect. A refusal for depth, for
  an unknown identity, and for a bad payload are all the same `nullopt`.
- `serialization.hpp:25` — `serialize_expression` on a null expression
  returns the string `"null"`, a valid-looking serialization. A caller
  that serializes a null without checking `is_null()` first publishes a
  value that deserializes back to absence — a silent round-trip loss.

**Proposal — S-04 fallible builder + T-08 (P0, M).**

Before (`serialization.hpp:33`):

```cpp
SYMMATH_API std::optional<Expression> deserialize_expression(std::string_view text);
// nullopt: depth? unknown identity? bad payload? indistinguishable; no budget.
```

After (sketch):

```cpp
struct DeserializeResult {
  std::optional<Expression> value;
  DeserializationRefusal refusal;  // None | DepthBudget | UnknownIdentity | BadPayload | Arity
  ResourceBudget budget_used;      // T-12: the cap that applied
};
DeserializeResult deserialize_expression(std::string_view text, ResourceBudget budget);
// The FnKind tables used by the implementation become one registry (T-08),
// so a new FnKind cannot silently fail to round-trip.
```

Short-term impact: additive result overload; the `optional` form stays as
a projection. Long-term impact: untrusted input is handled by a builder
that reports *why* it refused and under what budget, instead of aborting
or returning bare absence. Alternatives: keep `optional` and add a
`*_with_reason` variant — rejected, that is the proliferation E-03
removes; document the internal cap — rejected, a cap the caller cannot
set or inspect is not a contract. Risk: medium; deserialization is the
untrusted-input boundary, so the result form needs the X-04 fuzz seeds
(600-deep nesting, unknown `f:` indices, `LLONG_MIN` literals) before it
lands. Priority/effort: **P0 / M**.

---

## 43. `include/symmath/core/symbol.hpp` (29 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (29 LOC): `symbol_of()` segue retornando
> `Identifier()` vazio para não-símbolos em `symbol.hpp:27`;
> `is_symbol()` em `:18`. Sem forma `std::optional<Identifier>`.
> S-12 ainda aberto.

**What it does.** Two symbol predicates: `is_symbol` and `symbol_of`,
which returns the `Identifier` of a `Symbol` node or an empty
`Identifier` for any other type.

**Concerns.**

- `symbol.hpp:27` — `symbol_of` returns `Identifier()` (empty) for
  non-symbol expressions. An empty `Identifier` is also a legitimate
  default-constructed value, so a caller cannot distinguish "this is a
  symbol with an empty name" from "this is not a symbol at all" without
  first calling `is_symbol`. The header documents the empty return, but
  the signature forces the two-call pattern.
- `symbol.hpp:18` — `is_symbol` is a thin wrapper over the node type
  check, duplicating the `type()` comparison that `Expression` already
  exposes. It is harmless but adds a second way to ask the same question.

**Proposal — S-12 Projection Contract (P2, S).**

Before (`symbol.hpp:27`):

```cpp
SYMMATH_API Identifier symbol_of(const Expression& expression);
// Identifier() empty: not a symbol, or a symbol with no name? Call is_symbol first.
```

After (sketch):

```cpp
SYMMATH_API std::optional<Identifier> symbol_of(const Expression& expression);
// nullopt: not a Symbol node. is_symbol stays as a projection.
```

Short-term impact: one signature change to an additive overload
(`symbol_of` returning `optional`, with the old form kept as a
`value_or(Identifier{})` projection during migration). Long-term impact:
the symbol projection joins the S-12 family of discriminated accessors
and the two-call pattern disappears. Alternatives: keep the empty return
and document it — rejected, that is the current state and the
`Expression::try_symbol_identity` accessor already shows the better
pattern; remove `symbol_of` and use `try_symbol_identity` — accepted as
the long-term destination, but an alias keeps existing call sites working.
Risk: low; two functions, one module. Priority/effort: **P2 / S**.

---

## 44. `include/symmath/core/trap.hpp` (41 LOC)

> **Status revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> Arquivo intocado (41 LOC): `reject(const char*)` `trap.hpp:26`,
> `reject(std::string_view)` `:32` e `reject_overflow()` `:39` seguem
> três funções distintas; nenhum `TrapKind`. S-04 ainda aberto.

> **Novo arquivo sem seção original:** `include/symmath/core/logic.hpp`
> (90 LOC, criado em `1478795b`) — fragmento proposicional
> `validate_formula()`/`cond_implies()` sobre os nós lógicos
> existentes; fora do escopo da análise original (44 arquivos), sem
> proposta retroativa nesta revalidação.

**What it does.** The single decision point for how invalid input is
reported: `reject(const char*)`, `reject(std::string_view)`, and
`reject_overflow(const char*)`, all `[[noreturn]]` and routing to a
platform hook (default: abort). The header states `reject` is reserved
for broken programming invariants, never user input.

**Concerns.**

- `trap.hpp:32` — `reject(std::string_view)` takes a view that may point
  to a temporary string. The platform hook receives a pointer into a
  temporary whose lifetime ends when `reject` returns — but `reject` is
  `[[noreturn]]` and aborts, so the hazard is only if a hook ever logs
  asynchronously. The header does not state that the view must be a
  static literal, and the `const char*` overload exists for exactly that
  reason.
- `trap.hpp:26-39` — there are three functions but no `TrapKind` enum:
  `reject_overflow` is distinguished by name only, so a hook that wants
  to report "overflow" versus "bad parameter" must parse the context
  string. The invariant-versus-input boundary is a comment, not a type,
  and nothing stops a user-input path from calling `reject` (the header
  says it must not, but the function is public and unchecked).

**Proposal — S-04 typed trap boundary (P1, M).**

Before (`trap.hpp:26-39`):

```cpp
SYMMATH_API [[noreturn]] void reject(const char* context);
SYMMATH_API [[noreturn]] void reject(std::string_view context);   // may point at a temporary
SYMMATH_API [[noreturn]] void reject_overflow(const char* context); // kind by name only
```

After (sketch):

```cpp
enum class TrapKind { Invariant, Overflow, BadParameter };
SYMMATH_API [[noreturn]] void reject(TrapKind kind, const char* static_context);
// One function, static-literal context only; the string_view overload is removed.
// User-input paths use Result/optional (E-02) and never reach reject.
```

Short-term impact: additive `reject(TrapKind, …)` beside the existing
forms; the `string_view` overload is deprecated. Long-term impact: the
hook receives a comparable kind instead of a string, and the
invariant-versus-input boundary becomes a signature the compiler can
enforce (user-input code that calls `reject` with a non-static string is
a review-visible smell, not a latent lifetime bug). Alternatives: keep
three functions and document "static literals only" — rejected, the
header already documents it and the overload still invites temporaries;
replace `reject` with exceptions — rejected, the header states the
exception-free policy is deliberate for embedded targets. Risk: low;
`reject` is called from many sites but the change is signature-additive
first. Priority/effort: **P1 / M**.
