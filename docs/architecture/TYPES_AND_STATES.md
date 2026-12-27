# TYPES AND STATES — Consolidated Catalogue of Proposed Types

All proposals are **sketches (illustrative C++-like pseudocode), not
implementations**. They respect the house rules: additive-only public
headers, no renumbering of published enum values, `std::nullopt` /
named refusal over guess. Each entry: motivation (defect class),
before/after, short-term / long-term impact, alternatives, effort,
priority. Module docs link to these IDs; `FILE_TRACKER.md` links to
the module docs.

Conventions: `T-` = new data type, `S-` = state-machine / boundary
transition, `C-` = canonical-form discipline, `P-` = proof contract.
Error kinds: `E-` in `ERROR_TAXONOMY.md`. Tests: `X-` in
`TEST_STRATEGY.md`.

---

## T-01 — `ClosedFormRoot` (variant)

**Motivation.** Roots are `std::vector<Expression>` everywhere
(`solve_detail.hpp:31-39`, `cardano_detail.hpp:124`). Consumers
re-inspect the tree to recover how a root was produced; the
`characteristic_basis` duplicate-chain bug and the
`partial`-bool confusion both live in that re-inspection.
**Before** — `src/solver/cardano_detail.cpp:506`:
```cpp
std::vector<Expression> out;                 // how was each made? unknown
out.erase(std::unique(out.begin(), out.end()), out.end());
```
**After** (sketch):
```cpp
using ClosedFormRoot = std::variant<
  RationalRoot,            // Rational value, multiplicity known
  RadicalRoot,              // Cardano/Ferrari expression + form (Cubic|Quartic)
  RootOfRoot,               // minimal polynomial + index (RootOfComparison family)
  ComplexPairRoot,          // re/im pair (conjugate pair, one object)
  TrigScaledRoot>;          // rho * exp(i*pi*m/n) — binomial/cyclotomic family
struct RootFinding { std::vector<ClosedFormRoot> roots; ... };
```
**Short-term.** Additive: keep `vector<Expression>` projections
(`to_expressions()`) for existing callers; migrate producers one
at a time. **Long-term.** "Which form produced this root?" becomes
a type question, not a tree inspection; `RootOf` dedup by family
(`solve.cpp:224` `compare_root_of_families`) becomes a variant
equality. **Alternatives.** Parallel `vector<RootForm>` beside the
expressions — rejected: two vectors drift (the `basis`/`proofs`
pattern). **Effort/priority:** L / P0. **See also:** T-02, S-03.

## T-02 — `RootSet` (distinct → multiplicity)

**Motivation.** Occurrence-vs-distinct conflation: `solve()` returns
one entry per occurrence; `characteristic_basis` treated occurrences
as distinct roots (fixed locally with a linear `processed_roots`
scan, `ode_exact.cpp:1426-`). **Before** — `ode_exact.cpp:1430-1465`
(pre-fix): `for i in roots.solutions: compute multiplicity; push chain`
— a multiple root pushed its chain twice.
**After** (sketch):
```cpp
struct RootSet {
  std::map<CanonicalKey, RootOccurrence> by_key;   // distinct key -> {root, multiplicity, proof}
  std::vector<CanonicalKey> order;                 // deterministic publication order
  RootOccurrence at(CanonicalKey) const;           // multiplicity is part of the value
  std::vector<Expression> expand() const;          // occurrences, for legacy callers
};
```
**Short-term.** Introduce in `solver_detail`; `characteristic_basis`
consumes `RootSet` instead of `SolutionSet::solutions` (which stays
for other callers). **Long-term.** Multiplicity is a property of a
distinct root, not a count of list entries; the `(r-1)²` class
becomes unrepresentable. **Alternatives.** Distinct-only `solve()`
return — rejected (deflation accounting needs occurrences).
**Effort/priority:** L / P0. **See also:** T-01, T-03, X-01.

## T-03 — `CanonicalKey` + `DistinctSet`

**Motivation.** Identity is computed ad hoc: `expr_equal` linear
scans (290 sites), `format()` sort keys (`calc_detail.cpp:237`,
`ode_exact.cpp:1682`), `std::unique` without sort (`cardano_detail.cpp:506,559,580`).
**After** (sketch):
```cpp
struct CanonicalKey { std::uint64_t hash; std::string structural; }; // built once per attempt
bool operator<(CanonicalKey, CanonicalKey);   // total, presentation-free
template <class T> struct DistinctSet {       // insert() canonicalizes; duplicates impossible
  void add(T v);                              // non-adjacent duplicates rejected by construction
  std::vector<T> values() const;              // sorted by CanonicalKey
};
```
**Short-term.** `DistinctSet` replaces the five sort+unique sites
in algebra (all currently correct — regression only) and the three
unsorted sites in `cardano_detail.cpp` (a latent bug). **Long-term.**
One identity definition; `expr_equal` becomes a convenience over
keys. **Alternatives.** Sort-then-`unique` everywhere with a comment
— accepted as the stopgap (C-04), rejected as the end state: the
call sequence is still forgettable. **Effort/priority:** M / P0.

## T-04 — `DensePoly` invariant wrapper / `Polynomial<Rational>`

**Motivation.** `DensePoly` is a bare alias (`solve_detail.hpp:28`);
degree/leading-nonzero/monicity are re-checked per function
(`cardano_detail.cpp:587`). **After** (sketch):
```cpp
class Polynomial {                            // owns vector<Rational> ascending
  static Polynomial zero();  static Polynomial from(std::vector<Rational>);
  degree() const;  leading() const;           // precondition: non-empty => leading != 0
  Polynomial monic() const;                   // separate view, not a flag
  std::optional<Polynomial> deflate(Rational root) const;
};
```
**Short-term.** Keep `densepoly::Dense` as the storage; wrap at the
`solver_detail` boundary. **Long-term.** "Empty == zero polynomial"
and "monic" stop being conventions. **Alternatives.** Add
`is_monic()` predicates — rejected: predicates drift, invariants
don't. **Effort/priority:** M / P1.

## T-05 — `PublishResult<T>` / `VerificationReport`

**Motivation.** `bool publish_*` functions mutate a result struct in
place and return a bare `bool` (`ode_exact.cpp:1791` `publish_basis`,
`limit_detail.cpp:1346` `publishable_value`). On failure the caller
cannot tell which gate failed, and a previously-held result can be
cleared as a side effect. **After** (sketch):
```cpp
template <class T> struct PublishResult {
  std::optional<T> value;                     // present iff published
  GateReport gates;                           // every gate, with its own outcome
  static PublishResult published(T, GateReport);
  static PublishResult refused(GateReport);    // no partial write
};
```
**Short-term.** Additive; migrate `publish_basis` first (one caller
family), then `binomial_fallback_publish` etc. **Long-term.**
Publication becomes a value, not a side effect; "unpublished" is
unrepresentable as a mutated success. **Alternatives.** Return
`std::pair<bool, GateReport>` — rejected: still a bare bool in
disguise; the variant carries the value only when proven.
**Effort/priority:** M / P1. **See also:** T-06, S-02.

## T-06 — `GateReport` / `ProofReport`

**Motivation.** Proof is a single `bool` (`residual_verified`,
`verified`, `converged`) that hides which gate failed
(`publish_basis` publishes with `residual_verified=true` while
independence is unproven — see module solver §d).
**After** (sketch):
```cpp
struct GateResult { GateId id; GateStatus status; FailureKind kind; };
struct GateReport { std::vector<GateResult> gates;
  bool all_proven() const;                    // derived, not asserted
  GateResult at(GateId) const;
};
```
**Short-term.** `IntegrationResult` gains `proof` (its `status` stays);
other result structs gain it one at a time. **Long-term.**
`ProofOrigin` becomes *derived* from the report (P-01); debugging
"why refused?" reads the report, not the source. **Alternatives.**
A `std::map<GateId, bool>` — rejected: loses failure kind and
reason; `GateResult` is the minimal honest shape. **Effort/priority:**
M / P1. **See also:** P-01, P-03.

## T-07 — `AttemptScope` / per-attempt state (RAII)

**Motivation.** The `tried`-lifetime bug (`solve.cpp:436-455`,
fixed): attempt state declared outside the deflation loop
accumulated across polynomials. **After** (sketch):
```cpp
class DeflationAttempt {                      // owns RationalTriedSet, one polynomial
  RationalProbe probe(const Polynomial& p, std::size_t budget);
};                                             // destruction discards tried — no leak
```
**Short-term.** The fix already demonstrates the pattern; apply the
same scoping checklist to `basis`/`proofs` accumulation in
`binomial_basis` and to any future retry loop. **Long-term.** State
lifetime is lexical; "reset on retry" is structural, not remembered.
**Alternatives.** Manual `tried.clear()` at loop top — rejected:
that is the bug's sibling (easy to forget, and the pre-fix code
*looked* correct). **Effort/priority:** S / P0.

## T-08 — `FnKind` registry (single source)

**Motivation.** Two hand-synced `std::array<FnKind, 29>` tables
(`serialization.cpp:21-51`); Erfi omission (F-04) was a silent
runtime failure, not a compile error.
**After** (sketch):
```cpp
constexpr auto FN_KIND_REGISTRY = std::to_array<FnKind>({..., FnKind::Erfi, ...});
static_assert(FN_KIND_REGISTRY.size() == kFnKindCount);
std::size_t fn_kind_index(FnKind)   // derived from registry
FnKind fn_kind_from_index(std::size_t)  // derived, append-only
```
**Short-term.** One-line `static_assert` + registry move; existing
indices unchanged (append-only). **Long-term.** Adding a function
kind is one edit + a compile error if a view is missed.
**Alternatives.** Keep tables + a round-trip test for all kinds —
accepted as stopgap only. **Effort/priority:** S / P0.

## T-09 — `PowerClass` (base × exponent classification)

**Motivation.** Zero-power guards re-implemented and diverging in
`integrate.cpp:247`, `integ_detail.cpp:1759`, `limit_detail.cpp:129`,
`structural.cpp` (F-07), `poly_canon.cpp:94`; F-06 was an *ordering*
bug in exactly this classification.
**After** (sketch):
```cpp
struct PowerClass { enum Kind {
  ZeroBasePositiveExponent, ZeroBaseZeroExponent, ZeroBaseNegativeExponent,
  ZeroBaseNonIntegerExponent, NonZeroBaseZeroExponent, Generic, Unknown } kind; };
PowerClass classify_power(const Expression& base, const Expression& exponent);  // total
```
**Short-term.** Replace the four guards with one call; the matrix
becomes a test table (X-01). **Long-term.** `0^0`/`0^(-1)` handling
is one decision, not four. **Alternatives.** Fix each site by probe
(the F-07 approach) — rejected: sibling sites were left
"unconfirmed" precisely because the class is per-site. **Effort/priority:**
S / P0.

## T-10 — Branded expression types / index types

**Motivation.** Raw `Expression` is universal; "verified candidate",
"canonical rational", "published result" are all the same type.
1-based `Matrix` indexing (`matrix.cpp:69`) leaks presentation into
arithmetic. **After** (sketch):
```cpp
struct VerifiedExpression { Expression value; GateReport proof; };  // constructible only from a proven GateReport
struct MatrixIndex { std::size_t zero_based; };                     // 1-based only at the UI boundary
```
**Short-term.** Introduce `VerifiedExpression` at publish points
only. **Long-term.** Publishing an unverified expression becomes a
type error. **Alternatives.** Naming convention (`verified_*`
functions) — rejected: that is today's state and it failed.
**Effort/priority:** M / P1 (VerifiedExpression), S / P2 (MatrixIndex).

## T-11 — `OdeBasis` invariant type + generalized `RootProof`

**Motivation.** `BinomialProof` is a `bool is_pair` union reused for
two theorems (`ode_exact.cpp:1812-`); `basis.size() == order` is
checked by hand at the end of `binomial_basis`.
**After** (sketch):
```cpp
class OdeBasis {                               // construction asserts size == order, distinctness
  OdeBasis(std::vector<ClosedFormRoot> roots, std::vector<RootProof> proofs);
};
struct RootProof { enum Kind { DeMoivre, CardanoResidual, MultiplicityCheck } kind; ... };
```
**Short-term.** Wrap `binomial_basis`/`cyclotomic_*` first (they
already have proofs). **Long-term.** The basis-count invariant
(`Complete` only on constructive count, per `ode_exact.hpp` header
lesson) is enforced by the constructor. **Alternatives.** Keep
parallel vectors + final assert — rejected: that is the current
shape and it produced the `processed_roots` workaround.
**Effort/priority:** M / P1. **See also:** T-01, T-02, P-02.

## T-12 — `ResourceBudget` (typed caps)

**Motivation.** Caps are magic constants scattered per file:
`512` (depth), `1024` (`interval.cpp` pow), `64` (`kMaxPower`,
`kSld01ProbeLimit`), `4096` (`integer_root`), `8` (`kOrbitCap`),
`80` (`kIsolationDepth`), `256`/`32`/`1024` in `ResourceLimits`.
**After** (sketch):
```cpp
struct ResourceBudget { std::size_t nodes; long long iterations; std::size_t depth;
  FailureKind on_exhaustion() const;           // BudgetExhausted (E-01), not ResourceLimit catch-all
};
```
**Short-term.** Audit pass: replace local caps with `ResourceLimits`
fields where the budget is caller-visible; keep internal caps but
name them `k*Budget` and document the policy (as F-12 did for
`interval.cpp`). **Long-term.** "What budget stopped this?" is a
field, not a comment. **Alternatives.** One global cap table —
rejected: caps are policy, they differ legitimately per family.
**Effort/priority:** S / P2 (audit), M / P1 (type).

## S-01 — Deflation loop as an explicit state machine

States: `Probe → Deflate → (StuckDispatch | LowDegree) → Done`.
Attempt state (`tried`) is owned by the `Probe` state (T-07); the
`found` accumulator is owned by the loop, not by attempts. The
pre-fix bug was a state-lifetime error: `tried` belonged to `Probe`
but was declared in `Done`'s scope. **Quick win / P0** — pattern
demonstrated; apply the checklist to retry loops elsewhere.

## S-02 — Publish pipeline: `Propose → Verify → Publish/Refuse`

No `*_publish` function mutates a result in place. `Propose`
builds a candidate (no side effects); `Verify` produces a
`GateReport`; `Publish` constructs the result from the report
(T-05). Applies to `ode_exact`, `integrate` (already closest),
`limit_detail`. **M / P1.**

## S-03 — Fallback cascade as an ordered strategy chain

`ClosedFormPolicy::Auto` (Cardano → Ferrari → RootOf), integration
families, ODE families: record each attempted strategy and its
`GateReport`, then publish the first proven one. Today the cascade
is nested `if`s with `partial` bools. **L / P1.** First increment:
make `RootFinding::partial` a `GateReport` (T-06).

## S-04 — Fallible construction boundary (deserializer)

`push_operand` → `reject_overflow` → `trap` → `std::abort` is an
invariant-violation channel. Deserialization (and any untrusted
input) must use a fallible builder that returns
`Result<NodePtr, BuildRefusal>` with its own depth budget — the
F-05 fix added the check locally; S-04 generalizes it to a builder
type so the next recursive consumer cannot re-introduce the abort.
`Node::depth` is recomputed by the builder, never copied (F-13).
**M / P0.**

## S-05 — esp32 divergence boundary

Measured: 124/130 mirrored files differ, and the differences include
a different node API — esp32 is a fork, not a mirror. Decide per
new host type: port it, stub it, or feature-flag it. Mechanically:
generate the mirror from host sources where possible, and
conformance-test the shared subset (the 6 byte-identical files are
the conformance baseline). **L / P2** — needs an owner decision
before any T-* lands. **See also:** TEST_STRATEGY § esp32.

## C-01 — Single canonicalization entry

`canon_rat_*` / `CanonPoly` / `CanonicalKey` (T-03) are the only
canonical forms. `format()` is presentation only (never a sort key:
`calc_detail.cpp:237`, `ode_exact.cpp:1682`). **M / P1.**

## C-02 — Radical key normalization (extracted)

The `cardano_residual_is_zero` fix (squarefree decomposition,
`radical_counts`, sorted `others`) is the correct radical-key
algorithm — extract it as `radical_key()` in `internal/` and use it
in every residual checker (`eigen`, `ode_common`, integration
oracle). **M / P1.**

## C-03 — Zero/absorption policy as a parameter

`ZeroPolicy { Pointwise | RationalFunction }` (see algebra.md):
`simplify` keeps its BUG-21 convention *as a mode*; `eval`/adapter
uses `Pointwise`. One `has_unsafe_zero_factor` implementation.
**M / P1.**

## C-04 — Dedup discipline (quick win)

Sort before `std::unique`, or use `DistinctSet` (T-03). Immediate
fix list: `cardano_detail.cpp:506, 559, 580` (unsorted). All other
sites were verified sorted. **S / P0.**

## P-01 — Proof as a derived report, not an asserted flag

`ProofOrigin` is derived from a `GateReport` (T-06): a result
carries `VerificationBySubstitution` only if the substitution gate
is in its report. `equivalence.cpp:268` `default: Equal` must
become `Undecided`/`Unknown` — a fallthrough that equates unknown
orders is a proof forgery by default branch. **M / P1.**

## P-02 — Completeness requires a constructive count

`SolveStatus::Complete` / `IntegrationStatus::Closed` are
constructible only from a count invariant (`basis.size() == order`,
`RootSet` cardinality == degree). This is the `ode_exact.hpp`
header lesson ("Complete só quando a cobertura vem de contagem
construtiva") made structural (T-11). **M / P1.**

## P-03 — Sign / parity proof as a report

`Sign` and parity `verified` bools become `GateReport`s naming the
gate (e.g. `SignProof{base_zero_proven, exponent_sign}`), so
`transformations.cpp` flips are checked against a proof, not
trusted. **S / P1.** (See inequalities.md.)

### Quick wins vs structural

| Quick wins (S, high leverage) | Structural (L, migration plan) |
|---|---|
| C-04 sort-before-unique / `DistinctSet` | T-01 `ClosedFormRoot`, T-02 `RootSet` |
| T-07/S-01 attempt-scoping checklist | T-11 `OdeBasis`, S-03 strategy chain |
| T-08 FnKind `static_assert` registry | T-05/T-06 publish + gate reports (all modules) |
| T-09 `PowerClass` table | S-04 fallible builder, T-10 branding |
| T-12 cap audit (name/document caps) | E-01 `FailureKind` extension + migration |
