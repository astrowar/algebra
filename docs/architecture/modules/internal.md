# Module: `src/internal/` (64 files, 11,711 LOC)

## Revalidação 28/dez/2026 (HEAD bb67dd42)

Revalidated 28/dez/2026 against HEAD `bb67dd42ab7fc731c86aa576765985e2ca869a34`
(branch `v2`, version 0.5.0), superseding the 2026-12-27 baseline
(`0587f932` / `0b1b0750`). Method: read-only — files read, `grep` for every
proposed type/symbol, and `git log --oneline -- <file>` / `git diff --stat
0587f932 HEAD -- src/internal/` for evidence. No builds, no source or test
code changed, no commit/push. The original analysis below is preserved;
this note and the per-section `> **Revalidação …**` markers appended under
each `### §` heading are the only additions.

**Result: 40 section-proposals revalidated — 0 IMPLEMENTED, 40 STILL OPEN,
0 SUPERSEDED/OBSOLETE** (24 no-proposal sections also rechecked). No proposal
was implemented as specified: `grep` for every new type/symbol proposed
below (`RealSignVerdict`, `real_sign`, `AtomRegistry`, `GaussianRational`,
`CanonResult`, `CanonRefusal`, `BudgetLease`, `PolynomialZeroVerdict`,
`EqualityVerdict`, `CanonOutcome`, `AtomKeyScheme`, `PowerClass`,
`GaussVerdict`, `FixedOutcome`, `DistinctSet`, `NodeBuilder`, `GateReport`,
`AttemptResult`, `SpecialValueBudget`, `ResourceBudget`, `try_at`,
`insert_sorted`) returns **0 hits** in `src/internal/` (and in `src/` +
`include/` + the `esp32/` mirror). All 9 new IDs (T-18, T-19, T-20, T-21,
C-07, S-09, P-05, E-06, X-07) remain open.

**Partial / adjacent landings (sub-elements only — the proposals stay open):**
§35/§3 — `CanonAtoms` keyed by `AtomId` and the `pow(0, r>0)` fold
(`77c5feac`, A.9/L-STRINGS; `poly_canon.hpp:130`, `poly_canon.cpp:617-619`);
§39 — `0^a = 0` for rational `a > 0` and finite-real-positive `a`
(`77c5feac`, SHC-108/111); §45 — gaussian folding candidates
(`9063dd99`, `93882726`, `b30b1897`) and `match_flat` (`582d0483`,
`src/internal/simplify_candidate.cpp:887`) — the file grew 154 → 1,071 LOC
but `fold_budget`/`Assumptions{}` are untouched; §6/§22 — a `GaussianValue`
facade (`9063dd99`/`b30b1897`) is a *third* Q(i) representation, not the
T-20 unification; §36 — `CanonMemoEntry`/`atom_memo` (ALLOC-R5,
`poly_canon.hpp:53-68`) is memoization, not a lease; §17/§18 — `fn_catalog`
grew 21 → 23 rows (`Ci`, `ArcSinh`, `ArcCosh`) with no `static_assert`;
§55 — `stack_budget_max_depth()` is now derived from HWM ÷ frame
(`stack_budget.hpp:46-51`).

**Inventory refresh (top counts).** Still 64 files. Total LOC 10,180 →
**11,711**. Only 16 files changed vs the baseline
(`git diff --stat 0587f932 HEAD -- src/internal/`: +1,588/−49); the other 48
are byte-identical to the analysed tree. Changed files, baseline → current
LOC: `ast_args.hpp` 133→202, `conditional_rules.cpp` 249→256,
`fn_catalog.cpp` 89→99, `fn_catalog.hpp` 118→121, `node_build.cpp` 112→112
(comment + depth-reset only), `notable_angles.cpp` 178→212,
`poly_canon.cpp` 1,866→1,901, `poly_canon.hpp` 373→388,
`power_rules.cpp` 185→190, `simplify_candidate.cpp` 154→1,071,
`simplify_candidate.hpp` 21→34, `special_values.cpp` 563→847,
`stack_budget.cpp` 28→24, `stack_budget.hpp` 35→67, `text.cpp` 203→298,
`text.hpp` 106→122. Per-section headings keep their original LOC for
traceability; current LOC is given in the status marker where it changed.

Scope: `src/internal/` only (the `esp32/repl_cardputer_slim/src/lib/`
mirror was not revalidated). Pre-existing working-tree modifications
present before this revalidation — `docs/architecture/modules/algebra.md`,
`docs/architecture/modules/core.md`, `.github/` — were left untouched.

Documentation only. Inventory: `find src/internal -type f | sort` (64 files,
verified with `wc -l`); every file was read completely, chunked for files
over 200 lines. Pre-existing working-tree modifications (including
`src/internal/node_build.cpp` and `src/internal/poly_canon.cpp`) were
preserved untouched. No production or test code was modified.

This module is the canonical kernel: `poly_canon.*` owns `CanonPoly` /
`CanonRatForm` / `CanonBudget`, `atom_intern.hpp` owns atom identity, and
most other files are rule families, AST-read helpers, or pure arithmetic
over `Rational`. The recurring defects are therefore not local bugs but
boundary shapes: one `std::nullopt` / `bool` conflating *not polynomializable*
with *budget exhausted*, a second atom-key / Gaussian / binder implementation
next to the first, and exhaustive family/subtype switches whose only work is
one or two cases.

## New proposal registry (this module only)

New IDs continue the global numbering past every ID already used by
`core` / `solver` / `calculus` (which each reused T-13+ locally); they are
registered here and in `docs/architecture/trackers/src-internal.md`.

| ID | Proposal | Primary section(s) |
|---|---|---|
| T-18 | `CanonOutcome` / `CanonResult<T>`: canonicalization returns a typed refusal, not bare `nullopt` | §35, §36, §43 |
| T-19 | Explicit `AtomRegistry` passed in, replacing the global `AtomInterner` | §3, §35 |
| T-20 | Single `GaussianRational` type unifying `gauss_detail.*` and `gauss_rat.hpp` | §6, §20, §22 |
| T-21 | `RealSignVerdict`: one proven-sign carrier for `finite_real_*`, `provably_positive_core`, power guards | §1, §2, §38, §39 |
| C-07 | Internal kind-dispatch visitor/table replacing exhaustive family/subtype switch scaffolding | §4, §6, §19, §63 |
| S-09 | `CanonBudget` sub-allocation / `BudgetLease`: attributable exhaustion, no shared mutable budget across independent sides | §35, §36, §45, §60 |
| P-05 | `PolynomialZeroVerdict` / `EqualityVerdict` (internal): proven-zero vs unproven-with-stage, not `bool` | §10, §35, §43, §60 |
| E-06 | `CanonRefusal` enum: typed internal refusal for `canon_*` / `rat_of` / `densepoly` | §35, §43, §48 |
| X-07 | Internal dispatch & table completeness property tests (every `FnKind`, family/subtype, catalog row) | §17, §19, §33 |

## Reused IDs

`T-03, T-04, T-06, T-07, T-08, T-09, T-10, T-12, S-01, S-02, S-04, C-01,
C-02, C-04, P-01, P-02, P-03, E-01, E-02, E-03, E-05, X-01, X-02, X-03, X-04`
from `docs/architecture/TYPES_AND_STATES.md`, `ERROR_TAXONOMY.md`, and
`TEST_STRATEGY.md`. `S-05` (esp32 mirror) is reused only where a file is an
explicit esp32 mirror; `T-15` is not reused here — its fallible-accessor
work lives in `src/core`.

---

## Per-file sections (in `find` order)

### §1 — `src/internal/ast_args.cpp` — 569 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `finite_real_sign` still `std::optional<int>` with the unchecked precondition (`ast_args.cpp:153`, note at `:151`); `binder_of` duplicate still present (`:343`, used at `:471` and `:516`); two-call protocol still used by `power_rules.cpp:111-114`. File unchanged vs baseline (569 LOC).

**What it does.** Implements the zero-allocation AST readers declared in
`ast_args.hpp`: `is_finite_real_term` / `finite_real_sign`, extended
sum/product decisions, `mentions` / `mentions_symbol` / `has_free_symbol`
(binder-aware), and `has_fn_node` / `contains_residual`. It is a pure,
recursive descent over `ast_arg_at`, with no budget or state of its own.

**Concerns.**
- Proof-as-bool with a fragile precondition: `finite_real_sign` at
  `ast_args.cpp:153` is documented "Precondition: `is_finite_real_term`"
  but the function re-derives sign with its own rules and returns
  `std::nullopt` for `Add` (`:242`) and for non-literal bases (`:181-183`);
  callers cannot distinguish "not finite-real" from "finite-real, sign
  undecidable locally". `power_rules.cpp:106-108` and `extended_product_value`
  (`ast_args.cpp:298-310`) must re-check `is_finite_real_term` before calling.
- Binder logic is duplicated here: the anonymous-namespace `binder_of`
  (`:343-430`) re-encodes Sum/Product/Integral/Series/Limit arity and
  free-slot rules that `binders.hpp` already owns (`calculus_binder` +
  `binder_free_slots`), including the odd `{1, 1, 1, 2}` encoding at
  `ast_args.cpp:398` versus `binders.hpp:159` `{1, 2}`.
- Every predicate is an exhaustive family/subtype switch (`:39-120`,
  `:194-267`, `:385-430`) where only two or three cases do work; a new
  node family silently falls through to `false`/`nullopt`.

**Proposal T-21 + C-07 (P1 / M).**
- Before (`ast_args.cpp:153`): `std::optional<int> finite_real_sign(...)`
  under an unchecked precondition, beside `bool is_finite_real_term(...)`.
- After: one total verdict,
  ```cpp
  struct RealSignVerdict { enum Kind { ProvenZero, ProvenNegative, ProvenPositive, Unknown } kind; };
  RealSignVerdict real_sign(const Expression&);        // T-21: no precondition
  bool is_finite_real_term(const Expression&);          // kept as kind != Unknown && ... (thin)
  ```
  and binder lookup delegated to `binders.hpp` (C-07 visitor replaces the
  per-file switches).
- Short-term: `power_rules.cpp` / `extended_product_value` call one function;
  the `binder_of` copy is deleted. Long-term: sign reasoning is a value, not
  a two-call protocol. Alternatives: keep the pair and document harder —
  rejected, the precondition is exactly what callers get wrong; a
  `Sign` enum alone — rejected, it still cannot say *why* unknown.
  Risk: verdict must preserve the conservative `0^0`/negative-base rules at
  `:71-78`; pin with the X-01 sign matrix. Priority P1, effort M.

### §2 — `src/internal/ast_args.hpp` — 133 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `std::optional<int> finite_real_sign(...)` still declared (`ast_args.hpp:156`, precondition note at `:154`); no `RealSignVerdict`/`real_sign`. File grew 133 → 202 LOC (declarations/comments only, no signature change).

**What it does.** Declares the internal AST readers: `ast_arg_count` /
`ast_arg_at` (inline, direct `node->args` access), `collect_symbol_nodes`,
and the predicates implemented in `ast_args.cpp`, with the contract that
out-of-range indices yield a null `Expression`, never a guess.

**Concerns.**
- The header encodes the T-21 hazard as documentation only:
  `finite_real_sign` carries a "Precondition: `is_finite_real_term(expr)`"
  note (`ast_args.hpp:62-68`) with no type-level link between the two
  functions. `ast_arg_at` returning null on out-of-range (`:30-35`) also
  forces every caller to check arity first — the contract says so, but
  nothing enforces it.

**Proposal T-21 (header surface, P1 / M).**
- Before (`ast_args.hpp:62-68`): `std::optional<int> finite_real_sign(...)`.
- After: declare `RealSignVerdict real_sign(const Expression&)` alongside
  the retained `is_finite_real_term`; `finite_real_sign` becomes a
  deprecated forwarding wrapper for one release.
- Short-term/long-term/alternatives/risk as §1. Priority P1, effort M
  (header change lands with §1).

### §3 — `src/internal/atom_intern.hpp` — 123 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial adjacente)** — `AtomInterner::global()` still the process-global owner (`atom_intern.hpp:52-58,99`; `poly_canon.cpp:1804-1805` static); no `AtomRegistry` injection. Adjacent landing only: `CanonAtoms`/`MonoKey` are now keyed by `AtomId` (`77c5feac`, A.9/L-STRINGS; `poly_canon.hpp:130`) — identity by id, not an explicit registry. File unchanged (123 LOC).

**What it does.** Declares the single owner of textual identity:
`AtomInterner` with `intern` / `find` / `key_of` / `atom_less`, backed by a
`flat_hash_map<AtomId>` index and an append-only `std::deque<std::string>`
whose references are stable for the process lifetime.

**Concerns.**
- State lifetime: `AtomInterner::global()` (`poly_canon.cpp:1784-1788`) is
  a function-local static, process-global, single-thread by contract
  (`atom_intern.hpp:30-38`), with monotonic never-reused IDs and no
  eviction. The header documents the prohibition but the type does not
  enforce it — any TU can intern into the shared table, and
  `atom_key_less` ordering is derived from table contents, so a second
  interner would silently change `MonoKey` order.
- `key_of` (`poly_canon.cpp:1807-1811`) calls `reject()` on an out-of-domain
  ID — an invariant channel reachable from any caller holding a raw
  `AtomId` (`uint32_t`).

**Proposal T-19 (P1 / L).**
- Before: `AtomId atom_intern(std::string_view)` → `AtomInterner::global()`.
- After: `struct AtomRegistry { ... };` owned by the caller (typically a
  `CanonBudget` scope or a test fixture); free functions take
  `AtomRegistry&`. The global becomes a thin `process_registry()` shim for
  the embedder profile, deleted once callers migrate.
- Short-term: registry is injectable into `poly_canon` tests (deterministic
  IDs, no cross-test contamination). Long-term: interning is lexical state
  (T-07), not process state. Alternatives: thread-local interner —
  rejected (hides the global, still not testable); keep global + comment —
  rejected, that is the current state. Risk: `AtomId` values are used as
  map keys across a `CanonBudget` lifetime; the registry must outlive the
  budget (documented ownership). Priority P1, effort L.

### §4 — `src/internal/binders.hpp` — 163 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `calculus_binder` still an exhaustive family/subtype switch with `BinderInfo& out` (`binders.hpp:21`, `:152` for `binder_free_slots`); `ast_args.cpp:343` `binder_of` duplicate still exists. File unchanged (163 LOC).

**What it does.** Single table of calculus binders: `calculus_binder`
extracts the bound symbol for Integral/Series/Limit/Sum/Product and
`binder_free_slots` lists free child slots, for `free_symbols`,
`mentions_symbol`, and substitution.

**Concerns.**
- `calculus_binder` (`binders.hpp:21-140`) is an exhaustive family/subtype
  switch where only the Calculus cases do work; the rest are empty
  `break`s. The Sum/Product cases read `ast_arg_at(ast_arg_at(expr, 1), 0)`
  (`binders.hpp:100-116`) with no arity guard on `expr` itself — `ast_arg_at` masks
  out-of-range as null, then `binder.type()` comparison fails closed, so
  it is safe by accident of the null contract, not by a check.
- Duplicate binder knowledge: `ast_args.cpp:385-430` re-implements the
  same arity/free-slot table (see §1), so the "single table" claim in the
  header (`binders.hpp:1-4`) is already false at the `mentions_symbol`
  site.

**Proposal C-07 (P1 / M).**
- Before (`binders.hpp:21-140`): exhaustive switch, `BinderInfo& out`
  out-parameter.
- After: a `KindVisitor` table keyed by `NodeIdentity` with one entry per
  binder shape; `calculus_binder` returns `std::optional<BinderInfo>`;
  `ast_args.cpp`'s `binder_of` is deleted and calls it.
- Short-term: one place to add a binder shape. Long-term: the C-07 dispatch
  table is the pattern for §6/§19/§63. Alternatives: keep `out&` and add
  a comment — rejected, the out-param is how the duplicate drifted.
  Risk: Sum/Product subslot encoding differs between the two copies
  (`{1,2}` vs `{1,1,1,2}`); reconcile by property test before deleting.
  Priority P1, effort M.

### §5 — `src/internal/canon_flat_map.hpp` — 413 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `at()` still `reject()`s on a missing key (`canon_flat_map.hpp:292-304`); mutable `raw()` still exposed (`:372`); no `try_at`/`insert_sorted`. File unchanged (413 LOC).

**What it does.** `flat_ordered_map<Key, Value>`: sorted contiguous storage
replacing `std::map` for `CanonPoly` / `CanonAtoms`, with binary-search
`find`, in-place `insert`/`emplace`, `lower_bound`, and iterator
invalidation on structural change.

**Concerns.**
- Invariant by convention: `raw()` (`:352-359`) exposes the mutable backing
  vector, so any caller can break sortedness / uniqueness silently; the
  header acknowledges weaker guarantees than `std::map` (`:11-15`) but
  `raw()` makes even the stated contract untestable from outside.
- `at()` (`:288-307`) calls `reject()` on a missing key — an abort channel
  for what should be an internal invariant violation, with a single generic
  message. `operator[]` (`:268-279`) default-constructs a missing value,
  which for `CanonPoly` means a zero-coefficient entry that `prune_zero`
  must later remove (see §35).

**Proposal S-04 + X-07 (P1 / M).**
- Before (`canon_flat_map.hpp:288-307`): `Value& at(...) { if (found == end()) reject(...); }`.
- After: `std::optional<const Value&> try_at(...)` for lookups and a
  fallible builder path for `CanonPoly` construction; `raw()` becomes
  `const`-only, with a named `insert_sorted` as the only mutator.
- Short-term: no behaviour change for existing `at()` call sites once
  audited. Long-term: sortedness is enforced by the container, not by
  reviewers. Alternatives: keep `reject` — rejected for any path reachable
  from untrusted input (S-04); keep `raw()` — rejected, it defeats the
  invariant. Risk: `at()` callers in `poly_canon.cpp:1107-1108`
  (`division_step`) rely on the abort as a bug trap; keep a debug-only
  assert, not a release abort. Priority P1, effort M.

### §6 — `src/internal/complex_rules.cpp` — 225 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial adjacente)** — still reads `complex_factor->args()` (`complex_rules.cpp:129-132`) and folds via the `gauss_rat` pair (`gauss_of`, `:121-122`); no `GaussianRational`. Adjacent: `simplify_candidate.cpp` gained gaussian folding candidates (`9063dd99`, `93882726`) over a new `GaussianValue` facade — a third Q(i) representation, not T-20 unification. File unchanged (225 LOC).

**What it does.** Folds `Complex` nodes: `Add` with Complex/rational terms
component-wise and `Mul` with one or two rational `Complex` factors via
Gaussian arithmetic (`gauss_of` / `gauss_mul` from `gauss_rat.hpp`).

**Concerns.**
- Two Gaussian arithmetics exist: `gauss_rat.hpp` (`GaussRat` =
  `pair<Rational, Rational>`, inline) is used here, while `gauss_detail.*`
  (`struct Gauss`, `canon_rat_*` based) is the other owner — see §20/§22.
- Bypasses the zero-allocation readers: `complex_factor->args().size()`
  (`:161`) and `.args()` (`:165`) allocate a vector where
  `ast_arg_count` / `ast_arg_at` exist; the same pattern appears in
  `gauss_rat.hpp:35`.
- `scalar_only && complex_factors.size() == 1` (`:127`) and
  `factors.size() == 2` (`:168`) returns the bare factor — an identity return that only helps
  because the caller checks cost; the rule conflates "no change" with
  "folded".

**Proposal T-20 + C-07 (P1 / M).**
- Before (`complex_rules.cpp:161-165`): `complex_factor->args()` /
  `gauss_of(*complex_factors[0])` via the `gauss_rat` pair API.
- After: `GaussianRational::from_expression(...)` from the single T-20
  owner, arity via `ast_arg_count`, and the family/subtype switch
  (`:41-225`) replaced by a C-07 dispatch on `Add` / `Mul` only.
- Short-term: one Gaussian type in tests. Long-term: `Complex` folding and
  `gauss_detail` consumers share proofs. Alternatives: keep two types —
  rejected, they already diverged (depth cap only in `gauss_rat`).
  Risk: low; both implementations agree on `Q(i)` arithmetic, pinned by
  X-01. Priority P1, effort M.

### §7 — `src/internal/complex_rules.hpp` — 21 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** `complex_candidate` signature still at `complex_rules.hpp:19`; the new gaussian entry point landed in the neighbouring `simplify_candidate.hpp:32` (`gaussian_literal_candidate`), not here. File unchanged (21 LOC).

**What it does.** Declares `complex_candidate(const Expression&) ->
std::optional<Expression>`; the header comment states the `Complex` node
is first-class `(re, im)`, not an `Add` with `Constant(i)`.

**Concerns.** None that the header alone can fix: the signature is a
single fallible candidate function, and the Gaussian-type and dispatch
defects live in §6 / §22.

**No proposal for this header alone.** Changing the return type here
without the §6 implementation would break the dispatch contract in
`simplify_candidate.cpp:118`. The T-20 migration is registered at §6 and
§22; this declaration stays as the stable entry point.

### §8 — `src/internal/conditional_rules.cpp` — 249 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `default: return inverse_composition_rule(...)` still the fallthrough (`conditional_rules.cpp:245`), empty `case` arms at `:185-242`; no `GateReport`. File grew 249 → 256 LOC (rename `log_factor`→`log_pow_factor` + one `sin(atan x)` row, no dispatcher change).

**What it does.** Conditional rewrites under `Assumptions`: `log_decomposition`
(positive bases only), `inverse_composition_rule` (principal-branch
compositions via a three-row table), and the `conditional_rule` dispatcher
for `log(exp)`, `exp(log)`, and `sin(arcsin)` / `cos(arccos)`.

**Concerns.**
- Proof-as-fallthrough: `conditional_rule` (`:200-240`) ends in
  `default: return inverse_composition_rule(node, assumptions)` with ~20
  empty `case FnKind::...:` arms (`:214-240`). The comment calls this
  DEC-04=B, but the shape means any future `FnKind` silently gets the
  inverse-composition treatment instead of a `nullopt` — the exact
  fallthrough class P-01 warns about.
- `log_factor` (`:73-91`) calls `ast_arg_at(factor, 1).rational_value()`
  after a `try_rational()` guard — safe only because the guard precedes
  it; the same unguarded pattern elsewhere would fabricate `0/1`.
- `bounded_by` (`:28-38`) linearly scans `assumptions.items()` with
  `expr_equal` per item, and `inverse_composition_rule` breaks out of the
  row loop on first outer-kind match (`:189`), so table order is a hidden
  precondition.

**Proposal T-06 + E-02 (P1 / M).**
- Before (`conditional_rules.cpp:214-240`): empty `case` arms falling to
  `default: return inverse_composition_rule(...)`.
- After: exhaustive `switch` over the five kinds actually handled
  (`Log`, `Exp`, `Sin`, `Cos`, plus the three inverse compositions via
  table lookup by `fn_kind()`), with `default: return std::nullopt` and a
  `GateReport` recording which hypothesis gate failed.
- Short-term: new `FnKind`s are inert until a row is added.
  Long-term: conditional rules report *why* they refused (E-02 typed
  reasons). Alternatives: keep DEC-04 fallthrough — rejected, it is a
  proof forgery by default branch for any kind added later.
  Risk: low; the three inverse rows are pinned by existing tests.
  Priority P1, effort M.

### §9 — `src/internal/conditional_rules.hpp` — 41 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** Signatures unchanged; the §8 fallthrough persists in the `.cpp`. File unchanged (41 LOC).

**What it does.** Declares `log_decomposition`, `inverse_composition_rule`,
and `conditional_rule`; documents that log decomposition uses only
declared-positive bases.

**Concerns.** None header-local: the fallthrough and hypothesis-scan
defects are in §8's dispatcher.

**No proposal for this header alone.** The signatures already express
the fallible contract (`std::optional` + `Assumptions`); the §8 proposal
changes the dispatcher body, not these declarations.

### §10 — `src/internal/dense_rat_poly.cpp` — 226 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `ruffini_deflate` still unchecked (`dense_rat_poly.cpp:57`); `RootScanResult` still `complete`/`aborted` bools (`dense_rat_poly.hpp:61-63`); `poly_gcd_monic` still hand-rolled Euclid (`:144-197`) — `poly_divrem_dense` is used only by `poly_div` (`:199`). File unchanged (226 LOC).

**What it does.** Dense rational polynomial utilities: `horner`,
`ruffini_deflate`, `cauchy_bound`, `scan_rational_roots` (rational root
theorem with divisor enumeration), `poly_gcd_monic` (Euclid), and
`poly_div` / `poly_exact_quotient` delegating to `poly_divrem.hpp`.

**Concerns.**
- `RootScanResult` (`dense_rat_poly.hpp:59-68`) carries `bool complete`
  and `bool aborted` — two bools whose combination encodes
  proven-complete / cut-by-cap / non-integer-leading, with no field for
  *which* cap (divisor magnitude vs non-integer vs `fits_long_long`
  at `:84-90`). Callers must re-inspect `residual` to guess.
- `poly_gcd_monic` (`:144-219`) re-implements the Euclidean loop instead
  of using the shared `poly_divrem_dense` that `poly_div` uses (`:222-238`);
  the header claims the loop lives in `poly_divrem.hpp`, but gcd does not
  use it.
- `ruffini_deflate` (`:57-63`) trusts the precondition
  `horner(coeffs, root) == 0` with no check; `scan_rational_roots` checks
  it via `horner(...).is_zero()` before calling (`:121`), but any other
  caller gets a wrong quotient silently.

**Proposal T-04 + P-05 (P1 / M).**
- Before (`dense_rat_poly.cpp:56-63`): unchecked `ruffini_deflate`, and
  `:84-94` setting `result.aborted = true` with no reason.
- After: `Polynomial<Rational>` (T-04) makes "non-empty => leading != 0"
  structural and `deflate(root)` returns `CanonResult<Polynomial>` with
  `CanonRefusal::NotARoot` / `BudgetExhausted` (P-05); `poly_gcd_monic`
  is rewritten on `poly_divrem_dense`.
- Short-term: `scan_rational_roots` keeps its signature, gains a
  `refusal` field. Long-term: completeness is a verdict, not two bools.
  Alternatives: add a `reason` string — rejected (E-02); keep gcd loop —
  rejected, it is the second Euclidean truth. Risk: gcd loop has a
  same-degree extra step (`:206-212`) that the shared loop must reproduce;
  property-test against the current implementation. Priority P1, effort M.

### §11 — `src/internal/dense_rat_poly.hpp` — 104 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `using Dense = std::vector<Rational>` still (`dense_rat_poly.hpp:23`); no `Polynomial` class. File unchanged (104 LOC).

**What it does.** Declares the dense-polynomial surface: `Dense` =
`std::vector<Rational>` ascending, `RootScanResult`, `DivWithRemainder`,
and the Euclid/division entry points, with `kMaxDivisorMagnitude` as the
named cap.

**Concerns.**
- `Dense` is a bare alias (`:32`): "empty == zero" and "leading nonzero"
  are conventions re-checked per function (`cauchy_bound` `:46-48`,
  `poly_gcd_monic`'s `trim_high` calls). `RootScanResult`'s two bools
  (`:60-61`) are the proof-as-bool defect at header level.

**Proposal T-04 (P1 / M).**
- Before (`dense_rat_poly.hpp:32`): `using Dense = std::vector<Rational>;`
- After: `class Polynomial { std::vector<Rational> coeffs_; ... }` with
  `degree()`, `leading()`, `deflate() -> CanonResult<Polynomial>`, keeping
  `Dense` as the storage type at the boundary.
- Short-term: wrap only `scan_rational_roots` / `poly_gcd_monic` first.
  Long-term: T-04's invariant (see TYPES_AND_STATES) holds here too.
  Alternatives: add `is_normalized()` predicates — rejected, predicates
  drift. Risk: `Dense` is used as a by-value parameter in several
  signatures; migration is mechanical but broad. Priority P1, effort M.

### §12 — `src/internal/embedded_eh_shim.cpp` — 22 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (22 LOC).

**What it does.** Defines a strong `extern "C" __cxa_demangle` that always
returns `nullptr` with `*status = -1`, so static/no-exceptions links never
pull the Itanium demangler for terminate paths.

**Concerns.** None architectural: it is a link symbol, unconditional,
with honest absence as its only behaviour. The header comment documents
why (58 KB of dead demangler sections) and the no-exceptions contract.

**No proposal.** Growing this into a real demangler or a profile-dependent
symbol would re-introduce exactly the dead-code and profile-divergence
problems the shim exists to remove. The only testable property is that it
returns `nullptr`/`-1` — already trivially covered by its single call
shape.

### §13 — `src/internal/exp_rules.cpp` — 127 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `exp_arg_add` still fuses by pairwise `expr_equal` (`exp_rules.cpp:58`) after `small_sort` by `structural_less` (`:35-37`); budget spent only in `collect_exp_term` (`:28`). No `DistinctSet<ExpTerm>`. File unchanged (127 LOC).

**What it does.** Folds `exp(u)·exp(v) → exp(u+v)` (`exp_product_rule`) and
`(e^t)^r → e^(r·t)` (`exp_power_rule`, requiring a real hypothesis for
non-integer `r`), summing exponents via the `ExpTerm` collector.

**Concerns.**
- `exp_arg_add` (`:44-82`) fuses terms with an O(n²) pairwise scan using
  `expr_equal` per factor pair, and only spends budget inside
  `collect_exp_term` (`:26`), not in the fusion loop — a pathological
  `Mul` with many distinct `Exp` factors can loop without budget
  accounting (the comment at `:60-62` documents a prior busy-loop fix).
- `collect_exp_term` (`:23-40`) sorts factors with `small_sort` by
  `structural_less`, then `exp_arg_add` re-compares with `expr_equal` —
  two identity notions for the same term.

**Proposal T-03 (P2 / M).**
- Before (`exp_rules.cpp:44-82`): pairwise `expr_equal` fusion loop.
- After: collect into a `DistinctSet<ExpTerm>` keyed by `CanonicalKey`
  (T-03); budget spend per term added, not per factor.
- Short-term: identical output for existing pins (fusion is commutative).
  Long-term: term identity is one key, not sort-then-compare.
  Alternatives: keep O(n²) — acceptable for small `Mul`s, rejected as the
  general shape; sort once with `expr_equal` — rejected, still O(n²)
  comparisons. Risk: `structural_less` vs `expr_equal` ordering must
  agree; pin with a property test (X-01). Priority P2, effort M.

### §14 — `src/internal/exp_rules.hpp` — 30 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (30 LOC).

**What it does.** Declares `exp_product_rule` / `exp_power_rule`; the
header notes both identities hold unconditionally (in `ℂ`) except the
non-integer power, which needs a real hypothesis.

**Concerns.** None header-local: the budget and identity issues are in
§13's fusion loop.

**No proposal for this header alone.** The signatures correctly carry
`CanonBudget&` and `Assumptions`; the §13 T-03 change is internal to the
`.cpp`.

### §15 — `src/internal/flat_hash_map.cpp` — 106 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** Growth-before-probe ordering still as analysed; file byte-identical vs baseline (106 LOC).

**What it does.** Explicit instantiation of the `flat_hash_map` template
for its only value type, `AtomId`: FNV-1a hashing, linear probing,
doubling growth at load > 7/10, append-only insertion.

**Concerns.**
- `insert` (`:36-49`) checks `size_ + 1 > capacity() * 7 / 10` before
  probing; when the table is empty `capacity()` is 0 and `grow()` runs
  first, so the empty case is handled only by ordering — a maintainer
  reordering the two statements would probe an empty vector.
- `find` returns `std::optional<Value>` by value (`:21-29`), copying the
  value on every hit; for `AtomId` this is trivial, but the template's
  contract invites heavier value types.

**No proposal.** The append-only, no-erase, single-thread contract is
deliberate and documented (`flat_hash_map.hpp:8-16`), and the only
instantiation is `AtomId` (`flat_hash_map.cpp:104`). The growth-order
hazard is a two-line local invariant, not a boundary defect; the real
lifetime question is the global interner, owned by T-19 at §3. A
property test for `find`/`insert`/`grow` is covered by X-01 via
`AtomInterner`.

### §16 — `src/internal/flat_hash_map.hpp` — 104 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (104 LOC).

**What it does.** Declares `flat_hash_map<Value>`: string-keyed, linear
probing, capacity a power of two, no erase and no iteration by design,
FNV-1a hash, `std::string_view` lookup without allocation.

**Concerns.** The "no iteration" contract means the table cannot be
audited from outside (e.g. to verify `AtomInterner` invariants), and
`probe` (`:84-89`) returns the first empty slot when the key is absent —
callers must check `occupied`, as `find`/`insert` do. Both are
consequences of the append-only design, not defects.

**No proposal.** This is a deliberately minimal interning table, not a
general map; replacing it with `std::unordered_map` would re-introduce
the per-node heap allocation the header exists to remove. Any change
belongs to T-19 (who owns the registry), not to this container.

### §17 — `src/internal/fn_catalog.cpp` — 89 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `const FnSpec kTable[]` still a hand-written array scanned linearly (`fn_catalog.cpp:19`, `:75-78`); no `static_assert`, no `kFnKindCount`/`fn_kind_index()`. The table grew 21 → 23 rows (`Ci`, `ArcSinh`, `ArcCosh` added) — the growth the proposal guards against. File 89 → 99 LOC. `tests/modules/internal_fn_catalog_test.cpp` no longer exists in the tree (flattened in `8aa4bd7d`, removed in `7febeaa7`).

**What it does.** The canonical `FnKind` data table: 21 `FnSpec` rows
(family, derivative shape/sign/partner, primitive, reduction pair,
notable-at-zero) with linear-scan `fn_spec` / `fn_in_family` /
`covered_kind`.

**Concerns.**
- No completeness check: `kTable` (`:22-57`) is a hand-written array with
  no `static_assert` tying its size to the `FnKind` enum, so a new kind
  silently becomes "no spec" — the exact failure class T-08 fixes for
  serialization. The header's fail-closed claim (`fn_catalog.hpp:20-24`)
  is only as good as the row list.
- `Zeta` and `ZetaDeriv` rows are near-duplicates (`:54-55`); `Erf`, `Si`,
  `Ei`, `Erfi`, `Beta`, `LambertW`, `LambertWm1` all use `kFamilyNone`,
  so `fn_in_family` answers "not in any family" for kinds that do have
  derivative rules — callers must remember the two questions differ.

**Proposal T-08 (P0 / S).**
- Before (`fn_catalog.cpp:22`): `const FnSpec kTable[] = { ... };` scanned
  linearly, no size assertion.
- After: `constexpr auto kFnCatalog = std::to_array<FnSpec>({...})` with
  `static_assert(kFnCatalog.size() == kFnKindCount)` and a derived
  `fn_kind_index()`; rows keep `kFamilyNone` where family membership is
  genuinely none, but a test asserts every row's `derivative != None`
  implies a builder case exists.
- Short-term: compile error on the next omitted kind. Long-term: adding
  a function is one row. Alternatives: round-trip test only — accepted
  as stopgap, rejected as the end state (T-08). Risk: low; indices are
  derived, not stored. Priority P0, effort S.

### §18 — `src/internal/fn_catalog.hpp` — 118 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `FnSpec` still a flat public-field struct (`fn_catalog.hpp:80`); no validation function, no completeness query on `fn_spec` (`:111`). File 118 → 121 LOC (three new `DerivShape` enumerators only).

**What it does.** Declares the catalog vocabulary: `FamilyClass` bit
masks, named mask constants, `DerivShape`, `PrimitiveOuter`,
`NotableAtZero`, the flat `FnSpec` struct, and the three lookup functions.

**Concerns.**
- `FnSpec` (`fn_catalog.hpp:89-106`) is a flat struct with sentinel
  values (`FnKind::None`, `PrimitiveOuter::None`, `NotableAtZero::Absent`,
  `deriv_partner == kind` meaning "self") — no invariant ties e.g. a
  `has_primitive` row to a valid `prim_target`, so a malformed row
  compiles and fails closed only by luck.
- The header promises fail-closed behaviour for kinds outside the table
  but cannot distinguish "kind not yet catalogued" from "kind catalogued
  with `DerivShape::None`" — both return `nullopt` from the same call.

**Proposal T-08 (P0 / S).**
- Before: flat `FnSpec` + `std::optional<FnSpec> fn_spec(FnKind)`.
- After: keep `FnSpec` for compatibility, add `static_assert`-checked
  registry (§17) and a `FnSpec` validation function used by tests
  (X-07); `fn_spec` gains a `FnKind` completeness query.
- Short-term: malformed rows fail tests, not users. Long-term: the
  catalog is the single `FnKind` source. Alternatives: variant-typed
  `FnSpec` — rejected, too large a migration for the value here.
  Risk: low. Priority P0, effort S.

### §19 — `src/internal/free_symbols.hpp` — 169 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `id_in` linear scan still used twice per symbol (`free_symbols.hpp:22`); exhaustive family/subtype switch still at `:40-140` with binder handling as a second phase (`:142-159`). No dispatch table / `BoundSet`. File unchanged (169 LOC).

**What it does.** Binder-aware free-symbol collection: `collect_free_into`
recurses over all node families, treating `Lambda` parameters and calculus
binders (via `binders.hpp`) as bound, and `RootOf` as opaque.

**Concerns.**
- `id_in` (`:20-24`) is a linear scan used twice per symbol (`bound` and
  `out`), so collection is O(n²) in the number of distinct symbols; the
  header has no `CanonBudget` or depth cap, so a deep tree recurses
  unboundedly (relying on the 512 construction ceiling).
- The family/subtype switch (`:29-140`) is exhaustive scaffolding where
  only `Symbol`, `Lambda`, and `RootOf` do work; the binder handling is
  deferred to a second phase (`:142-159`) after the switch, so the two
  mechanisms must agree on which nodes are binders.

**Proposal C-07 + X-01 (P1 / M).**
- Before (`free_symbols.hpp:20-24`): `id_in` linear scans inside
  `collect_free_into`.
- After: a C-07 dispatch table (only Symbol/Lambda/RootOf/C calculus
  cases listed) with a `BoundSet` (T-03 `DistinctSet<Identifier>`);
  binder handling moves into the same dispatch via `binders.hpp`.
- Short-term: identical results (binder rules unchanged). Long-term: one
  dispatch pattern for all internal walkers. Alternatives: keep linear
  scans — acceptable for small trees, rejected as the stated "single
  implementation" for the whole engine. Risk: `RootOf` opacity and
  `Lambda` body-only rules must be preserved exactly; property-test
  against `mentions_symbol`. Priority P1, effort M.

### §20 — `src/internal/gauss_detail.cpp` — 93 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `gauss_pow` still `std::optional<Gauss>` that always succeeds (`gauss_detail.cpp:82-91`); `gauss_inv` still double-checks `canon_rat_div` after the zero check (`:59-67`). File unchanged (93 LOC).

**What it does.** Exact `Q(i)` arithmetic on `Gauss` pairs: negation,
addition, multiplication, inverse by rationalization, division, and
binary-exponentiation `gauss_pow` for non-negative exponents.

**Concerns.**
- `gauss_pow` (`:87-93`) returns `std::optional<Gauss>` but never
  returns `nullopt` — the signature promises a failure channel that
  cannot fire (the header comment notes `gauss_pow_negative` was removed
  because it had no caller).
- `gauss_inv` (`:69-80`) checks `norm_sq.is_zero()` then double-checks
  `canon_rat_div` results that cannot fail on a non-zero divisor — dead
  defensive code that obscures the one real failure (zero).
- This is the second `Q(i)` arithmetic; see §22 for the first.

**Proposal T-20 (P1 / M).**
- Before (`gauss_detail.cpp:87-93`): `std::optional<Gauss> gauss_pow(...)`
  that always succeeds.
- After: one `GaussianRational` owner (T-20) with `pow(unsigned)` returning
  `GaussianRational` directly and `inv()` returning `CanonResult<...>`
  (`CanonRefusal::ZeroDivisor`); `gauss_detail` becomes a thin alias
  during migration.
- Short-term: `gauss_pow` callers drop the `if (!result)` checks.
  Long-term: `Q(i)` has one representation. Alternatives: keep both —
  rejected (see §22). Risk: low; arithmetic is field axioms.
  Priority P1, effort M.

### §21 — `src/internal/gauss_detail.hpp` — 81 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `struct Gauss { Rational re; Rational im; }` still public-field (`gauss_detail.hpp:24-27`); no `GaussianRational` factories. File unchanged (81 LOC).

**What it does.** Declares `struct Gauss { Rational re, im; }` with
`k_gauss_zero`, and the `gauss_*` operations, documented as using only
`canon_rat_*` ("no second arithmetic truth").

**Concerns.** The struct's fields are public and mutable, so the
header's "canonical pair" invariant (`im != 0 ⇔ genuine Gaussian`) is a
comment, not a type; and the `gauss_pow` optional signature is the
header-level form of the §20 dead failure channel.

**Proposal T-20 (P1 / M).**
- Before: `struct Gauss { Rational re; Rational im; };` with public fields.
- After: `GaussianRational` with private fields, factories
  `from_pair` / `from_rational` / `imaginary`, and value semantics;
  `Gauss` remains as a using-alias for one migration step.
- Short-term: no caller change except construction. Long-term: the
  invariant is enforced. Alternatives: keep public struct — rejected,
  it is how the two `Q(i)` types diverged. Risk: low. Priority P1,
  effort M.

### §22 — `src/internal/gauss_rat.hpp` — 97 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial adjacente)** — `GaussRat` still a `std::pair`; magic `depth >= 8` at `gauss_rat.hpp:53`; children still read via `expr.args()` (`:48-56`). Adjacent only: `simplify_candidate.cpp` now consumes `gauss_of` via a `GaussianValue` facade (`9063dd99`/`b30b1897`) — the pair header remains the Q(i) reader. File unchanged (97 LOC).

**What it does.** Inline `Q(i)` arithmetic on `GaussRat` =
`std::pair<Rational, Rational>`: `gauss_mul` / `gauss_add` / `gauss_scale`,
`gauss_of` (reading an expression as a Gaussian rational), and
`gauss_to_expression`.

**Concerns.**
- This is the first of the two `Q(i)` arithmetics: `gauss_of_depth`
  (`:32-68`) caps recursion at a magic `depth >= 8` (`:45`) with no named
  constant, and reads children via `expr.args()` (`:35`) instead of
  `ast_arg_at`, allocating a vector per node.
- `gauss_of` accepts `Add`/`Mul` of Gaussian literals but not `Pow`, so
  `complex_rules.cpp:131-136` must special-case two `Complex` factors
  separately; the pair type cannot express "genuine Gaussian" vs real.
- Duplicate `gauss_mul` / `gauss_add` formulas exist in both this header
  and `gauss_detail.cpp:49-60`, differing only in representation.

**Proposal T-20 (P1 / M).**
- Before (`gauss_rat.hpp:32-68`): depth-8 magic cap, `expr.args()` walk.
- After: `GaussianRational::try_from_expression(expr, CanonBudget&)`
  over the single owner; `GaussRat` / `gauss_of` become forwarding
  wrappers, then are deleted.
- Short-term: `complex_rules.cpp` (§6) migrates first. Long-term: one
  `Q(i)` type, one depth policy (T-12). Alternatives: keep the pair
  header for simplicity — rejected, it is the second truth the module
  exists to eliminate. Risk: `gauss_of`'s depth-8 behaviour must be
  pinned before replacement. Priority P1, effort M.

### §23 — `src/internal/hold_scope.hpp` — 26 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** Fallthrough `return false` still at `hold_scope.hpp:24-25`; file byte-identical vs baseline (26 LOC).

**What it does.** `hold_child_evaluated` decides, for a `Hold` node, which
children are evaluated positions by `HoldKind` (`First` → child 1,
`Rest` → children ≥ 2, `All`/`None` → none).

**Concerns.** The function falls through to `return false` for
`HoldKind::Inactive` and any unlisted kind (`:21-24`), and its precondition
(arity ≥ 1, `child_index` from `ast_arg_at`) is documented but unchecked.
Both are safe because callers iterate existing children and `Inactive`
is handled by callers — but the fallthrough is indistinguishable from
"no children are evaluated" for a future `HoldKind`.

**No proposal.** This is a single 26-line predicate whose contract is
stated in its header comment and whose only callers (`walk.cpp`,
`simplify_candidate.cpp`) iterate real children. A dispatch table (C-07)
for four `HoldKind` values would add machinery without removing a real
risk; the fallthrough is the documented `Inactive` behaviour.

### §24 — `src/internal/input_guards.cpp` — 53 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `require_non_null` / `require_symbol` still `reject(what)` (`input_guards.cpp:40-51`); `hi < lo` sentinel still at `:24-34`. No `try_non_null`/`try_symbol`. File unchanged (53 LOC).

**What it does.** Single source for integer-literal reading:
`int_literal`, `int_literal_in_range`, and the `require_non_null` /
`require_symbol` rejection helpers, replacing 20+ copied guard idioms.

**Concerns.**
- `require_*` (`:40-51`) call `reject(what)` — the abort/invariant
  channel — for what is often *caller* input, conflating invalid input
  with internal invariant violation. The header documents "first error
  wins" but the channel cannot express `InvalidArgument` vs
  `ResourceLimit`.
- `int_literal_in_range` (`:24-34`) encodes "no upper bound" as
  `hi < lo`, a sentinel the caller must remember; a negative `lo` with a
  real `hi` is fine, but the convention is invisible at call sites.

**Proposal E-02 + S-04 (P1 / S).**
- Before (`input_guards.cpp:40-51`): `if (expression.is_null()) reject(what);`
- After: fallible `try_non_null` / `try_symbol` returning
  `CanonResult<...>` with a typed `InputRefusal`; `require_*` remain as
  internal-invariant-only wrappers that assert the input came from the
  library, not the caller.
- Short-term: no caller change until audited. Long-term: input failures
  are values (E-03), not aborts. Alternatives: keep `reject` — rejected,
  it is the S-04 problem at the smallest scale. Risk: low; the helpers
  are leaf functions. Priority P1, effort S.

### §25 — `src/internal/input_guards.hpp` — 50 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (50 LOC).

**What it does.** Declares the four input-guard helpers and documents the
contracts: `nullopt` (never truncate) for literals, `hi < lo` = no ceiling,
`require_*` rejects via the caller's message.

**Concerns.** None header-local beyond the `hi < lo` sentinel and the
`reject` channel, both implemented in §24.

**No proposal for this header alone.** The declarations state the
intended contracts accurately; the §24 proposal changes the bodies
(fallible variants) and adds declarations there, not a redesign of this
header.

### §26 — `src/internal/iterate.hpp` — 90 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — cycle history still `std::vector<Expression> seen` scanned with `operator==` (`iterate.hpp:68-82`); `IterateOutcome` still carries only `status`/`passes`, no `GateReport`. File unchanged (90 LOC).

**What it does.** Shared fixed-point loop: `iterate_until_stable` runs a
step function with pre-step budget, node-ceiling, adoption-memory, and
cycle detection, returning `IterateOutcome { value, status, passes }`.

**Concerns.**
- Cycle history is a `std::vector<Expression> seen` (`:74`) scanned with
  `operator==` (structural equality) per pass — O(passes²) and the same
  identity-by-`expr_equal` pattern T-03 replaces.
- The check order (pre-step budget → step → null → fixed-point → node
  ceiling → adoption memory → cycle) is documented as observable, but
  `IterateStatus` does not record *which* budget or *how many* nodes —
  the outcome is a status, not a `GateReport`.

**Proposal E-03 + T-03 (P2 / M).**
- Before (`iterate.hpp:74-89`): linear `seen` scan, `IterateStatus` only.
- After: `DistinctSet<Expression>` (CanonicalKey) for cycle history and
  an `AttemptResult<Expression>` (E-03) carrying `GateReport` for the
  ceiling that fired.
- Short-term: both engine consumers keep their signatures via adapters.
  Long-term: iteration outcomes are inspectable. Alternatives: keep
  vector scan — acceptable for the current pass caps, rejected as the
  general shape. Risk: low; check order must be preserved exactly.
  Priority P2, effort M.

### §27 — `src/internal/linear_form.cpp` — 118 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — unnamed magic cap `depth > 32u` still (`linear_form.cpp:35`); no `CanonBudget&` / typed refusal. File unchanged (118 LOC).

**What it does.** Single owner of reading an expression as `a·v + b`:
`decompose` distributes `Mul`/`Pow`/`Add` structurally, `linear_form`
assembles the `coeff` / `rest` slots (null = absent, never unit).

**Concerns.**
- `decompose` caps recursion at a magic `depth > 32` (`:36`) with no
  budget parameter, so a deep-but-linear expression is refused for a
  reason callers cannot query; the header's "pure, no global state"
  claim holds, but the cap is unnamed policy.
- The `Mul` convolution (`:70-90`) builds `next` by pairwise combination
  and returns `nullopt` on any degree > 1 — correct, but it discards the
  whole term instead of reporting which factor exceeded the degree.

**Proposal T-12 (P2 / S).**
- Before (`linear_form.cpp:36`): `if (depth > 32u) return std::nullopt;`
- After: a named `kLinearFormDepthBudget` (or a `CanonBudget&` parameter
  matching `poly_canon`); `decompose` returns a typed refusal for
  degree-overflow vs depth-overflow.
- Short-term: one named constant, same behaviour. Long-term: caps are
  policy fields, not literals (T-12). Alternatives: keep 32 — rejected
  only because it is unnamed; the value itself is fine. Risk: none
  beyond renaming. Priority P2, effort S.

### §28 — `src/internal/linear_form.hpp` — 41 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** Null-means-absent convention unchanged; file byte-identical vs baseline (41 LOC).

**What it does.** Declares `struct LinearForm { Expression coeff, rest; }`
with the documented null-means-absent convention, and `linear_form`.

**Concerns.** The null sentinel is a real API wart — a missing slot is
indistinguishable from a null `Expression` value — but the header
explicitly ties it to the SOLV-001 regression (absent slot must never
become unit), and changing it to `std::optional<Expression>` would
rewrite every consumer's slot logic.

**No proposal for this header alone.** The null convention is a
documented, regression-pinned contract, and the arithmetic defect
(magic depth cap) lives in §27. Converting to `optional` fields is a
consumer-wide migration justified only if a second owner appears; none
does in this module.

### §29 — `src/internal/node_build.cpp` — 112 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `push_operand` still `reject()`/`reject_overflow()` and hand-maintains `Node::depth` (`node_build.cpp:55-65`); `note_child_depth` still a public helper (`:73-75`); depth reset in `rebuild_node` still at `:107`. No `NodeBuilder`. File unchanged in LOC (112); vs baseline only a comment + the reset block changed.

**What it does.** Private node construction helpers: `push_operand`
(depth-ceiling check + `Node::depth` maintenance), `note_child_depth`,
`new_node` (constructibility gate), and `rebuild_node` (copy source,
reset depth, re-push children).

**Concerns.**
- `Node::depth` is a cached value maintained by hand in three places:
  `push_operand` (`:66-69`), `note_child_depth` (`:76-79`), and
  `rebuild_node`'s reset (`:103-108`). The F-13 fix (reset to 1 before
  re-pushing) proves the invariant is fragile: any new direct-child
  insertion site that forgets `note_child_depth` silently corrupts the
  O(1) ceiling check in `operand_at_depth_ceiling` (`:48-51`).
- `push_operand` uses `reject()` for null operands and
  `reject_overflow()` for depth (`:57-62`) — two channels, but both
  abort the process; there is no fallible build path for untrusted
  input (the S-04 gap the old module doc flagged).

**Proposal S-04 (P0 / M).**
- Before (`node_build.cpp:53-69`): `void push_operand(...)` that
  `reject()`s / `reject_overflow()`s and mutates `node->depth`.
- After: a `NodeBuilder` owning depth, recomputed in `commit()`,
  returning `CanonResult<NodePtr, BuildRefusal>` (`DepthExceeded`,
  `NullOperand`); `push_operand` becomes a checked internal helper that
  the builder calls.
- Short-term: builder used by deserialization first. Long-term: depth
  cannot be stale by construction. Alternatives: keep `reject` for
  internal invariant violations — accepted for factory paths, rejected
  for untrusted input (S-04). Risk: `rebuild_node` callers in
  `walk.cpp` / `trig_identities.cpp` must handle the result; they
  already go through `push_operand` paths. Priority P0, effort M.

### §30 — `src/internal/node_build.hpp` — 50 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `note_child_depth` still declared as a public-to-`src/` helper (`node_build.hpp:27-28`); no `NodeBuilder`. File unchanged (50 LOC).

**What it does.** Declares the private construction helpers:
`MutableNode` (`IntrusivePtr<Node>`), `adopt`, `push_operand`,
`note_child_depth`, `new_node`, `rebuild_node`.

**Concerns.** The header presents `note_child_depth` as an undocumented
"update depth after direct child insertion" (`:22-24`) — the escape
hatch that makes the §29 invariant depend on caller memory, with no
statement of which callers may use it.

**Proposal S-04 (P0 / M).**
- Before: `void note_child_depth(MutableNode, const Expression&);` as a
  public-to-`src/` helper.
- After: `NodeBuilder` declared here (S-04); `note_child_depth` becomes
  a private builder method, and `rebuild_node` returns
  `CanonResult<NodePtr>`.
- Short-term: builder replaces the two depth helpers. Long-term: one
  construction path. Alternatives: document the escape hatch — rejected,
  it is the F-13 shape. Risk: same as §29. Priority P0, effort M.

### §31 — `src/internal/nonzero_canon.cpp` — 71 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `exact_rational_exponent` still calls `full_simplify(exponent)` with no budget (`nonzero_canon.cpp:19`); `nonzero_item` still present (`:63-67`) and now has live callers (`src/algebra/structural.cpp:348`, `src/algebra/simplify.cpp:1027,1047,1066`). No `CanonResult`/`CanonRefusal`. File unchanged (71 LOC).

**What it does.** Canonicalizes `nonzero(...)` subjects: `peel_nonzero_subject`
descends rational `Pow` bases and zero-sums (depth ≤ 4), and
`nonzero_canonical` / `nonzero_item` publish conditions.

**Concerns.**
- `exact_rational_exponent` (`:19-22`) calls `full_simplify(exponent)`
  on every non-literal exponent with no budget — a potentially expensive
  rewrite hidden inside a "peel" helper, and its result is cached
  nowhere, so `peel_nonzero_subject` can re-simplify the same exponent
  on each iteration.
- `nonzero_item` (`:62-67`) deliberately bypasses canonicalization, so
  callers can publish `nonzero(b^e)` in the non-canonical form the
  header exists to prevent; the two factories differ only by a comment.
- The depth limit `kPeelDepthLimit = 4` is in the header (`:29`) with an
  esp32-mirror justification, but nothing ties the four layers to a
  measured form.

**Proposal T-18 + E-06 (P1 / M).**
- Before (`nonzero_canon.cpp:19-22`): `return full_simplify(exponent).try_rational();`
- After: `exact_rational_exponent` takes a `CanonBudget&` and returns
  `CanonResult<Rational, CanonRefusal>`; `nonzero_item` is removed in
  favour of `nonzero_canonical`, or marked internal-only with a comment
  stating the only callers that may bypass.
- Short-term: budget parameter threaded from the two callers.
  Long-term: condition publication is canonical by construction.
  Alternatives: cache `full_simplify` results — rejected, the budget
  problem remains. Risk: `full_simplify` budget exhaustion must now
  return the unpeeled subject (current behaviour on failure), pinned by
  test. Priority P1, effort M.

### §32 — `src/internal/nonzero_canon.hpp` — 56 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** `kPeelDepthLimit = 4` still at `nonzero_canon.hpp:29`; esp32 mirror still at `src/calculus/integ_detail.cpp:1137`. File byte-identical vs baseline (56 LOC).

**What it does.** Declares the `nonzero` canonical-form helpers and the
`kPeelDepthLimit = 4` constant, documenting why normalization lives at
the publishing site (not in `Assumptions::with`) and the deliberate
esp32 mirror in `integ_detail.cpp`.

**Concerns.** None header-local beyond the mirror duplication (a build
decision, S-05) and the constant's provenance.

**No proposal for this header alone.** The constant and declarations
state the contract; the unbounded `full_simplify` call is §31's defect.
Unifying the esp32 mirror is an S-05 owner decision, not a header edit.

### §33 — `src/internal/notable_angles.cpp` — 178 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — tables still function-local statics scanned linearly (`kMagRows` `notable_angles.cpp:132`, `kRawRows` `:155`, `mark_hit` `:40`); no row-enumerating completeness property test found (tests contain only behavioural spot checks, e.g. `tests/algebra_rational_reduce_test.cpp:299-326`). File 178 → 212 LOC.

**What it does.** Canonical data for notable-angle values: quarter marks
for sin/cos/tan, rational sixth-marks (SHC-132), and principal-branch
inverse rows keyed by magnitude (`coeff·√radicand`).

**Concerns.**
- Tables are function-local statics (`kQuarterMarks`, `kSixthSin`, ...)
  scanned linearly (`mark_hit` `:47-52`, `inverse_mag_row` `:168-172`)
  with `Expression` equality against `mag_key` — correct, but there is
  no completeness assertion that every tabulated `FnKind` row is
  reachable (e.g. a `MagRow` for `ArcSin` with a sign-flip path that
  `inverse_value_rule` never exercises).
- The sixth-mark tables intentionally omit radical values (`:57-61`
  comment) — absence by decision, but the code cannot distinguish
  "radical, deliberately absent" from "not yet tabulated".

**Proposal X-07 (P2 / S).**
- Before: linear scans over `kMagRows` / `kRawRows`, no completeness test.
- After: property test enumerating every `MagRow` / `RawRow` / mark and
  asserting `inverse_value_rule` / `pi_special_value_rule` round-trips
  it; a `NotableCompleteness` test pinning the deliberate absences
  (radical sixths) as named refusals.
- Short-term: tests only. Long-term: table growth is test-driven.
  Alternatives: convert tables to `std::map` — rejected, linear scan
  over ≤ 10 rows is fine and the header documents the regime.
  Risk: none. Priority P2, effort S.

### §34 — `src/internal/notable_angles.hpp` — 56 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (56 LOC).

**What it does.** Declares `pi_special_at`, `inverse_raw_row`, and
`inverse_mag_row` — the data-only notable-angle lookups, with the
division of labour vs `fn_catalog` (zero values) documented.

**Concerns.** None header-local: the tables and their linear scans are
§33's implementation.

**No proposal for this header alone.** The three signatures are the
correct data-only boundary; the completeness question is a test
(X-07, §33), not a signature change.

### §35 — `src/internal/poly_canon.cpp` — 1,866 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial)** — `canon_polynomial` still `std::optional<CanonPoly>` (`poly_canon.hpp:136-137`); no `CanonResult`/`CanonRefusal` anywhere. Still present: static `atom_key_scratch` (`poly_canon.cpp:120`) and `merge_scratch` (`:354`); `canon_poly_div` guard still `budget.limit + 1` (`:1140`), not `canon_budget_spend`; private `rat_add`/`rat_mul`/`rat_neg`/`rat_pow_integer` still (`:50-93`, re-exported at `:1054-1071`). **Implemented sub-elements:** `CanonAtoms` keyed by `AtomId` (`poly_canon.hpp:130`) and the `pow(0, r>0)` fold incl. Gaussian-zero base (`poly_canon.cpp:607-619`) in `77c5feac` (A.9/L-STRINGS); `CanonMemoEntry`/`atom_memo` (ALLOC-R5, `poly_canon.hpp:53-68`). File 1,866 → 1,901 LOC.

**What it does.** The canonical polynomial kernel: `canon_polynomial`
(normalizes Add/Mul/Pow/Complex/atoms into `CanonPoly`), `canon_rat_*`
arithmetic, `CanonRatForm` normalization (`canon_rational_form`),
`canon_render`, `canon_poly_div`, and the `AtomInterner` implementation.

**Concerns.**
- One `std::nullopt` for every failure: `canon_polynomial` returns it
  for non-polynomializable forms, budget exhaustion, depth > 64
  (`:256`), exponent caps (`:517, 525`), and `x^0` without a `Nonzero`
  hypothesis (`:619-625`). Callers cannot tell "not provable" from
  "too expensive" (E-01 job 2 vs 1).
- A second rational arithmetic lives here: private `rat_add` / `rat_mul`
  / `rat_neg` / `rat_pow_integer` (`:49-97`) are re-exported as
  `canon_rat_*` (`:1019-1037`), but internal code uses the private
  names, so the "single truth" claim is only true at the public seam.
- Mutable global scratch: `static std::string atom_key_scratch` (`:120`)
  and `static MonoKey merge_scratch` (`:354`) are shared, non-reentrant
  buffers; the comments forbid nested `canon_poly_mul` and document the
  single-thread contract, but the type does not prevent reentrancy.
  `imaginary_unit_atom_id` (`:360-366`) caches in a function-local static
  via a throwaway `CanonBudget`.
- `canon_poly_div` (`:1098-1110`) guards its loop with
  `guard = budget.limit + 1`, not with `canon_budget_spend`, so the
  loop can run past the caller's remaining budget.
- `CanonBudget` is a plain mutable struct passed by reference everywhere;
  `trig_id_equal` (`trig_identities.cpp:203-218`) and `canon_rat_functions_equal`
  (`:1693-1703`) share one budget across both sides, so exhaustion on
  the left masquerades as failure of the right.

**Proposal T-18 + E-06 + S-09 + T-19 (P0 / L).**
- Before (`poly_canon.cpp:660-672`): `std::optional<CanonPoly> canon_polynomial(...)`
  returning `std::nullopt` for domain, budget, and depth failures alike.
- After: `CanonResult<T> { std::optional<T> value; CanonRefusal refusal; }`
  with `CanonRefusal { None, NonPolynomializable, BudgetExhausted,
  DepthExceeded, ExponentCap, HypothesisMissing }` (E-06); `CanonBudget`
  gains `lease(sub_limit)` returning a `BudgetLease` (S-09); atom
  derivation takes an `AtomRegistry&` (T-19) and `merge_scratch` becomes
  a parameter-local buffer.
- Short-term: `CanonResult` added beside the `optional` signatures,
  migrated one caller family at a time (equivalence first).
  Long-term: every canonicalization refusal is queryable; the private
  `rat_*` names are deleted in favour of `canon_rat_*`.
  Alternatives: keep `nullopt` + a thread-local "last refusal" — rejected
  (hidden state, same as the scratch buffers); encode in `reason`
  strings — rejected (E-02). Risk: high — this is the hot path for
  `expand`/`factor`/`equivalent`; migrate behind X-01 property tests
  (commutativity, gcd-divides, `deflate` round-trip). Priority P0,
  effort L.

### §36 — `src/internal/poly_canon.hpp` — 373 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial)** — `CanonBudget` still a plain mutable struct (`poly_canon.hpp:61-68`, `limit = 4096`, `atom_memo`); no `lease()`/`BudgetLease`, no `CanonResult`; `CanonRatForm` fields still public (`:313-316`); `#include <map>` still present and unused (`:18`). Adjacent landing only: `CanonMemoEntry`/`atom_memo` (ALLOC-R5) — memoization inside the budget, not sub-allocation. File 373 → 388 LOC.

**What it does.** Declares the canonical kernel vocabulary: `CanonBudget`
(with `CanonMemoEntry`), `MonoKey` / `CanonPoly`, `CanonAtoms`,
`canon_rat_*`, `CanonRatForm`, and the render/division entry points.

**Concerns.**
- `CanonBudget` (`:62-72`) is a plain struct with `limit = 4096` and a
  `std::vector<CanonMemoEntry> atom_memo` — no type distinguishes a
  top-level budget from a sub-budget, and `used` is mutated through a
  reference with no lease, so two independent normalizations sharing
  one budget are indistinguishable from one.
- `CanonRatForm` (`:298-302`) documents "den NEVER zero" but both
  fields are public and mutable; `canon_rat_form_from_poly` and the
  `rat_of_*` helpers maintain it by convention.
- `#include <map>` (`:18`) is unused — the header migrated to
  `flat_ordered_map` but the include remains, a small sign the header
  is edited by accretion.

**Proposal T-18 + S-09 + T-12 (P1 / M).**
- Before (`poly_canon.hpp:62-72`): `struct CanonBudget { std::size_t limit = 4096; ... };`
- After: `CanonBudget` becomes a value with `lease()` / `BudgetLease`,
  `CanonResult` declared here (T-18), and `CanonRatForm` gains a
  factory `CanonRatForm::from(num, den)` that rejects a zero denominator
  (or a `den` invariant asserted in the constructor).
- Short-term: lease API added, existing `limit` retained as the top-level
  default. Long-term: budget exhaustion is attributable per attempt
  (S-09). Alternatives: keep plain struct — rejected, it is the §35
  hazard at type level. Risk: `CanonBudget` is copied by value in
  several places (`CanonBudget fold_budget{256}`); lease semantics must
  not break copy behaviour. Priority P1, effort M.

### §37 — `src/internal/poly_divrem.hpp` — 75 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `poly_divrem_dense` signature still budget-free (`poly_divrem.hpp:40-44`); failure still bare `std::nullopt` (`:50,56,60,62`). File unchanged (75 LOC).

**What it does.** The single dense Euclidean division loop
`poly_divrem_dense`, parametrized over coefficient operations
(`div`/`sub`/`mul`/`is_zero`), used by `densepoly::poly_div` and by the
`KFrac` division in `polynomial.cpp`.

**Concerns.** The loop takes no budget: callers that need one (the
`CanonBudget` division in `poly_canon`) must wrap it, and the
`deg(a) < deg(b)` case returns empty quotient + `a` as remainder, which
`densepoly::poly_div` maps to `nullopt` while `pv_divrem` uses it
differently — the header documents both, but the loop itself cannot
say which convention fired.

**Proposal S-09 (P2 / S).**
- Before (`poly_divrem.hpp:43-46`): `std::optional<std::pair<...>> poly_divrem_dense(a, b, div, sub, mul, is_zero, zero)`.
- After: add an optional budget callback parameter
  (`std::function<bool()> spend` or a `CanonBudget*`), returning
  `CanonRefusal::BudgetExhausted` instead of bare `nullopt`.
- Short-term: default argument preserves both current callers.
  Long-term: division exhaustion is attributable. Alternatives: keep
  budget-free loop — acceptable if callers pre-check sizes; rejected
  because `densepoly::poly_div` currently has no budget at all.
  Risk: low; loop body unchanged. Priority P2, effort S.

### §38 — `src/internal/positivity.hpp` — 126 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `inline bool provably_positive_core(...)` still (`positivity.hpp:32`); `Pow` case still only checks `try_rational()` on the exponent (`:46-49`), no sign/`Nonzero` check, no `RealSignVerdict`/`SignPolicy`. File unchanged (126 LOC).

**What it does.** `provably_positive_core`: structural proof that an
expression is positive — positive rationals, `pi`/`e`, rational powers
of positive bases, and products of positive factors.

**Concerns.**
- Proof-as-bool: returns `false` for "unknown", "negative", and
  "not a proof by this rule" alike (`:118-120`), and the header's own
  comment admits a deliberate divergence: `limit_detail` adds `exp(u)`
  on top of this core, while `format` does not — so "provably positive"
  means two different things at two call sites.
- The Pow case (`:52-56`) requires the exponent to be rational via
  `try_rational()` but does not check the exponent's sign or the
  `Nonzero` hypothesis that `poly_canon.cpp:623` requires for `x^0`.

**Proposal T-21 (P1 / M).**
- Before (`positivity.hpp:18-120`): `inline bool provably_positive_core(const Expression&)`.
- After: `RealSignVerdict provably_positive(const Expression&, const Assumptions&)`
  (T-21) returning `ProvenPositive` / `ProvenNegative` / `ProvenZero` /
  `Unknown`, with the `exp(u)` extension as an explicit `SignPolicy`
  parameter instead of a caller-side add-on.
- Short-term: `bool` wrapper retained for existing callers.
  Long-term: positivity is one verdict with a policy. Alternatives:
  keep bool + comment — rejected, the header already documents the
  divergence as a bug class. Risk: low; rules are conservative.
  Priority P1, effort M.

### §39 — `src/internal/power_rules.cpp` — 185 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial)** — `a^0 → 1` still fires for any non-literal-zero base without a `Nonzero` hypothesis (`power_rules.cpp:102-107`); finite-real check still the two-call `is_finite_real_term` + `finite_real_sign` protocol (`:111-114`); exhaustive switch still (`:33-185`). **Implemented sub-element:** `0^a = 0` for rational `a > 0` and for finite-real-positive `a` (SHC-108/111, `77c5feac`, `:108-121`) — still no `PowerClass` classification. File 185 → 190 LOC.

**What it does.** `power_candidate`: folds `1^r → 1`, `i^n` cyclically,
`Mul` with ≥ 2 `i` factors, `a^0 → 1` (nonzero base), `0^a → 0` for
provably-positive finite-real `a`, and delegates extended bases to
`extended_pow_value`.

**Concerns.**
- Zero-power guards are re-implemented here and diverge from the other
  owners: `poly_canon.cpp:623` requires `Nonzero(base)` for `x^0`,
  `rat_z.cpp:274-305` folds towers under different conditions, and this
  file folds `a^0 → 1` for any non-literal-zero base (`:102-107`)
  without a `Nonzero` hypothesis — the T-09 / F-06 class.
- `is_finite_real_term` + `finite_real_sign` (`:115-118`) is the two-call
  precondition protocol from §1.
- The exhaustive family/subtype switch (`:33-185`) does work only in
  the `Mul` and `Pow` cases.

**Proposal T-09 + T-21 + C-07 (P1 / M).**
- Before (`power_rules.cpp:102-107`): `if (exp_zero && !base_rat->is_zero()) return number(1);`
- After: `PowerClass classify_power(base, exponent)` (T-09) returning
  `ZeroBaseZeroExponent` / `NonZeroBaseZeroExponent` / ...; the `a^0`
  fold fires only for `NonZeroBaseZeroExponent` under a `Nonzero`
  hypothesis, and the finite-real check is one `real_sign` call (T-21).
- Short-term: `PowerClass` table replaces the three guard sites.
  Long-term: `0^k` handling is one decision. Alternatives: fix each
  site by probe — rejected (T-09). Risk: `1^r → 1` for symbolic `r`
  (`:1-2` comment) must be preserved. Priority P1, effort M.

### §40 — `src/internal/power_rules.hpp` — 18 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (18 LOC).

**What it does.** Declares `power_candidate(const Expression&) ->
std::optional<Expression>` for `1^r` / `i^n` / `i`-factor products.

**Concerns.** None header-local: the zero-power divergence is §39's.

**No proposal for this header alone.** The single fallible signature is
correct; the §39 T-09 change is internal to the implementation.

### §41 — `src/internal/rat_detail.cpp` — 498 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `rat_half` still `canon_rat_div(...).value_or(value)` (`rat_detail.cpp:296-298`); `result.decided = true` unconditional (`:352`) and `consistent` defaulted (`:353,367`); root budget still `spent <= budget` (`:208`). No `GaussVerdict`, no named `ResourceBudget`. File unchanged (498 LOC).

**What it does.** Exact rational linear algebra over `Rational`: literal
reading (`literal_rational_of`), `integer_nth_root` / `rational_nth_root`,
`rat_rref` (Gauss-Jordan), `rat_gauss_solve`, Bareiss determinants, and
Lagrange interpolation.

**Concerns.**
- `literal_rational_of` (`:89-157`) recurses over Add/Mul/Pow with no
  depth cap or budget; the only bound is the construction ceiling.
- `rat_half` (`:296-298`) does `canon_rat_div(value, Rational(2)).value_or(value)`
  — silently returning the input when division fails (it cannot fail
  for denominator 2, but the pattern masks the failure channel).
- `ExactGauss.decided` is hardcoded `true` in `rat_gauss_solve`
  (`:352`) and `consistent` defaults to `true` before the pivot
  check, so a caller reading `decided` learns nothing about *why* a
  system was decided; `integer_nth_root`'s `budget` is an iteration
  count checked as `spent <= budget` (`:208`), so `budget+1` iterations
  run.

**Proposal E-02 + T-12 + X-01 (P1 / M).**
- Before (`rat_detail.cpp:300-302`): `return canon_rat_div(value, Rational(2)).value_or(value);`
- After: `rat_half` uses the (infallible-for-2) division directly;
  `ExactGauss` carries a typed `GaussVerdict` (`ProvenConsistent` /
  `ProvenInconsistent` / `Undecided`) instead of `decided`/`consistent`
  bools; root budgets become named `ResourceBudget` caps (T-12).
- Short-term: verdict added beside the bools. Long-term: linear-algebra
  outcomes are proofs, not flags. Alternatives: keep bools — rejected,
  `decided=true` unconditionally is the proof-as-bool defect.
  Risk: `rat_gauss_solve`'s `rhs_pivoted` early return must map to the
  new verdict exactly. Priority P1, effort M.

### §42 — `src/internal/rat_detail.hpp` — 155 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `using RatVec`/`RatGrid` still bare `std::vector` aliases (`rat_detail.hpp:34-35`); `ExactGauss` still `bool consistent`/`bool decided` (`:121-122`). File unchanged (155 LOC).

**What it does.** Declares the rational linear-algebra surface:
`RatVec` / `RatGrid` aliases, `RrefResult`, `ExactGauss`, and the
root/determinant/interpolation entry points, documented as rational-only
by design (SLD-05).

**Concerns.** `RatVec` / `RatGrid` are bare `std::vector` aliases
(`:40-41`) with no rectangularity invariant — `try_rational_grid`
assumes it, `rat_rref` indexes `result.reduced[0].size()` without a
check. `ExactGauss`'s `consistent` / `decided` bools (`:135-136`) are
the header form of the §41 defect.

**Proposal T-04 + P-05 (P1 / M).**
- Before: `using RatVec = std::vector<Rational>;` / `bool consistent; bool decided;`
- After: `RatGrid` becomes a rectangularity-checked wrapper (T-04
  family) and `ExactGauss` gains a `GaussVerdict` (P-05) with the
  bools derived from it.
- Short-term: wrapper used at the `try_rational_grid` boundary only.
  Long-term: shape invariants are structural. Alternatives: keep
  aliases — rejected for `RatGrid` (ragged input is a real failure
  mode). Risk: `RatGrid` is passed by value in several signatures;
  migration is mechanical. Priority P1, effort M.

### §43 — `src/internal/rat_z.cpp` — 436 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `rational_difference_zero` still `bool` (`rat_z.cpp:429-436`, budget failure → `false` at `:432-433`); `integer_power` still linear in the exponent (`:236-256`); forward declarations `rat_of` (`:37`) / `atom_key_of` (`:71`) still definition-less in-file. Adjacent only: `MonoZ` keys interned via `atom_intern` (`:267,299,339,350`). No `AtomKeyScheme`, no `PolynomialZeroVerdict`. File unchanged (436 LOC).

**What it does.** A second rational-function normalization, `rat_of` /
`RatZ`, over `CanonPoly` with its own atom-key scheme (`Q:`, `S:`, `K:`,
`F<kind>:`, `A:`/`M:`/`P:` composite keys) for `trig_id_equal`'s proof,
including `integer_power`, `pow_rule` (tower folding via
`canon_tower_read`), and `rational_difference_zero`.

**Concerns.**
- Canonical-form duplication: this atom-key scheme deliberately differs
  from `poly_canon`'s (header comment: order-preserving, `S:text` without
  `@origin`, `Q:n/d` literals) and the file states "RatZ NÃO migra por
  decisão registrada" (`:38-42`) — so two truths are maintained by
  decision, and any change to one key scheme must be re-decided for the
  other.
- `rational_difference_zero` (`:429-436`) returns `bool`, conflating
  budget exhaustion (`!cross_left || !cross_right` → `false`) with
  proven-nonzero; `trig_id_equal`'s second attempt (`trig_identities.cpp:212-218`)
  then falls back to `expr_equal`, masking the difference.
- `integer_power` (`:236-256`) is linear in the exponent (loop
  `step < |exponent|`, cap 4096) rather than binary, and several
  forward declarations (`rat_of` at `:37`, `atom_key_of` at `:71`) have
  no definition in the file, only use — a readability hazard.

**Proposal C-01 + P-05 + T-18 (P1 / L).**
- Before (`rat_z.cpp:429-436`): `bool rational_difference_zero(...) { if (!cross_left || !cross_right) return false; ... }`
- After: extract a shared `AtomKeyScheme` interface (C-01) with two
  registered schemes (poly_canon's, RatZ's) so the difference is data,
  not two implementations; `rational_difference_zero` returns
  `PolynomialZeroVerdict` (P-05: `ProvenZero` / `ProvenNonZero` /
  `BudgetExhausted` / `NonPolynomializable`), backed by `CanonResult`
  (T-18).
- Short-term: scheme interface, no key change. Long-term: adding a
  scheme is one registration. Alternatives: merge RatZ into
  `CanonRatForm` — explicitly rejected by the recorded decision
  (EQ-23 semantics differ); keep bool — rejected (P-05).
  Risk: high — key equality defines what `trig_id_equal` proves; any
  scheme change needs X-01 property tests. Priority P1, effort L.

### §44 — `src/internal/rat_z.hpp` — 41 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `struct RatZ` still public-field (`rat_z.hpp:25-28`); `rational_difference_zero` still `bool` (`:39`). No `RatZ::from` factory, no verdict type. File unchanged (41 LOC).

**What it does.** Declares `MonoZ` / `PolyZ` aliases, `RatZ` (numerator /
denominator `PolyZ`), `rat_of`, and `rational_difference_zero`.

**Concerns.** `RatZ`'s fields are public and mutable, so the header's
"denominator never empty" invariant (`rat_z.cpp:36`) is maintained only
by the constructors that set `poly_one()`; `rational_difference_zero`'s
`bool` return is the header form of the §43 defect.

**Proposal P-05 + T-04 (P1 / M).**
- Before (`rat_z.hpp:31-40`): `struct RatZ { PolyZ numerator{}; PolyZ denominator{poly_one()}; };`
- After: `RatZ` gains a factory `RatZ::from(num, den)` that rejects an
  empty denominator, and `rational_difference_zero` returns
  `PolynomialZeroVerdict`.
- Short-term: factory used by `rat_of` / `ratz_*`. Long-term: the
  invariant is structural. Alternatives: keep public fields — rejected,
  they are how the invariant was lost in the first place.
  Risk: low. Priority P1, effort M.

### §45 — `src/internal/simplify_candidate.cpp` — 154 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN (parcial adjacente)** — fresh `CanonBudget fold_budget{256}` still created per `Fn` node (`simplify_candidate.cpp:936`); `exp_power_rule` and `conditional_rule` still called with `Assumptions{}` (`:971`, `:985`). Adjacent landings only: gaussian folding candidates (`gaussian_pow/mul/add/sqrt/conjugate/...`, `9063dd99`, `93882726`, `b30b1897`) and `match_flat` dispatch (`582d0483`, `:887`) — new rules, not budget/hypothesis fixes. File 154 → 1,071 LOC.

**What it does.** The simplify candidate dispatcher: bottom-up recursion
(`candidate_impl`) with `Hold` scoping, constant-argument folding via
`canon_polynomial`, extended-infinity decisions, then ordered rule
families (complex, exp, power, special values, `Abs`/`Floor`/`Sign`),
and finally `collapse_terms` for `Add`.

**Concerns.**
- A fresh `CanonBudget fold_budget{256}` (`:56`) is created for every
  `Fn` node during constant folding, so the fold's cost is not charged
  against the caller's budget — a `Mul` of many `Fn`s can do 256 units
  of work each without the outer budget noticing.
- `exp_power_rule` and `conditional_rule` are called with
  `Assumptions{}` (`:86` and `:100`), so hypotheses are silently empty on the
  simplify path while `trig_id_node_rule` passes the real ones — the
  same rules fire differently depending on entry point.
- The non-`Add` re-expansion path (`:134-148`) returns `base` when
  `changed` even if `expand(base) == base`, conflating "child reduced"
  with "candidate improved".

**Proposal S-02 + S-09 (P1 / M).**
- Before (`simplify_candidate.cpp:66`): `CanonBudget fold_budget{256};`
- After: fold work draws from a `BudgetLease` of the caller's budget
  (S-09); `candidate_impl` takes an `Assumptions&` and passes it to
  `exp_power_rule` / `conditional_rule` instead of `Assumptions{}`.
- Short-term: lease API (S-09) shared with §35. Long-term: simplify is
  one budgeted, hypothesis-aware pipeline (S-02). Alternatives: keep
  local budget — rejected, it defeats the caller's cap.
  Risk: `Assumptions{}` behaviour for literal arguments (the comment at
  `:120-122`) must be preserved for the no-hypothesis case.
  Priority P1, effort M.

### §46 — `src/internal/simplify_candidate.hpp` — 21 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked.** `trig_id_candidate` signature unchanged, but the header grew 21 → 34 LOC with the new `gaussian_literal_candidate` declaration (`:32`, from `9063dd99`/`b30b1897`); the §45 budget/hypothesis defects remain in the `.cpp`.

**What it does.** Declares `trig_id_candidate` (keeping the legacy name)
taking `CanonBudget&`, documented as the ordered rule dispatcher.

**Concerns.** None header-local: the budget-lease and hypothesis defects
are §45's.

**No proposal for this header alone.** The signature already carries
the budget; the §45 proposal changes how the implementation spends it.

### §47 — `src/internal/small_sort.hpp` — 33 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** No size guard added; callers now also include `poly_canon.cpp:1019,1249` (budget-bounded in practice). File byte-identical vs baseline (33 LOC).

**What it does.** Stable insertion sort for small random-access ranges,
replacing `std::sort` / `std::stable_sort` where shared-code size beats
O(n²) worst case (ROM-05 experiment).

**Concerns.** The header warns "do not use on potentially large inputs"
but the template has no size guard — callers must know their bound
(CanonBudget-bounded in practice). The stability guarantee is correct
for the implemented loop.

**No proposal.** This is a deliberately bounded experiment whose
contract is stated in its header comment, and every current caller
(`poly_canon.cpp:1215`, `exp_rules.cpp:37`) operates on
budget-bounded ranges. Adding a runtime size check would re-introduce
the overhead the experiment exists to avoid; if a caller exceeds the
bound, that caller's budget is the defect (see S-09).

### §48 — `src/internal/special_values.cpp` — 563 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — magic caps still literals: zeta `|s| ≤ 50` (`special_values.cpp:56`), gamma/beta `≤ 41`/`≤ 20` (`:100,160,202`), binomial `n ≤ 2000` (`:479`), `rational_integer_power` `[-32, 32]` (`:646-653`); `canonically_is` still fresh `CanonBudget{256}` (`:20-21`); duplicate `rational_integer_power` call still at `:677-678`. File 563 → 847 LOC.

**What it does.** Exact special-function values: Bernoulli numbers,
`zeta` / `gamma` / `beta` / `digamma` / `harmonic` rational values,
`pi_coefficient`, `periodic_residue`, `pi_special_value_rule`,
`inverse_value_rule`, and extended (`±∞`) function/pow tables.

**Concerns.**
- Magic caps everywhere: `|s| ≤ 50` for zeta (`:62`), integer `≤ 20`
  and half-integer `≤ 41` for gamma/beta/digamma (`:101-118`),
  `n ≤ 2000` for binomial (`:250`), exponent `≤ 32` for
  `rational_integer_power` (`:367`). None is named or tied to a
  `ResourceBudget` (T-12); each is a literal in a different function.
- `canonically_is` (`:20-29`) creates a fresh `CanonBudget{256}` per
  call and is invoked from `special_value_rule` for every `Fn` node,
  so the 256-unit fold is uncharged (same as §45).
- `pi_coefficient` (`:377-414`) calls `rational_integer_power` twice
  on the same arguments (`:394-395`) — the second call recomputes the
  first's result.

**Proposal T-12 + E-06 + X-01 (P1 / M).**
- Before (`special_values.cpp:62`): `if (value < -50 || value > 50) return std::nullopt;`
- After: a named `SpecialValueBudget` (or `ResourceBudget` fields) for
  each family, `canonically_is` takes a `CanonBudget&`, and the
  duplicate `rational_integer_power` call is hoisted.
- Short-term: named constants, same behaviour. Long-term: caps are
  policy fields and exhaustion is a `CanonRefusal` (E-06).
  Alternatives: keep literals — rejected, they are the T-12 class.
  Risk: low; caps are only refusals. Priority P1, effort M.

### §49 — `src/internal/special_values.hpp` — 63 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (63 LOC).

**What it does.** Declares the special-value entry points:
`pi_scaled`, `special_value_rule`, `pi_special_value_rule`,
`inverse_value_rule`, `extended_fn_value`, `extended_pow_value`,
`extended_value_rule`, `inverse_rule`, `periodic_residue`.

**Concerns.** None header-local: caps and the uncharged fold budget are
§48's.

**No proposal for this header alone.** The declarations state the
fallible contract; the §48 proposal changes bodies and adds a budget
parameter, not this header's surface.

### §50 — `src/internal/sqrt_detail.cpp` — 41 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (41 LOC).

**What it does.** `isqrt_floor` (Newton iteration with correction loops)
and `exact_sqrt` (both numerator and denominator perfect squares).

**Concerns.** `isqrt_floor`'s main loop is `while (true)` (`:11-16`)
with no explicit bound, relying on Newton convergence plus two
correction loops. For a non-negative `Integer` this terminates (the
guess starts above the root), but there is no budget parameter if a
caller ever feeds a huge value.

**No proposal.** The algorithm is a textbook Newton floor with
post-correction, the initial guess `2^ceil(bits/2)` is a proven upper
bound, and the function is pure with no state. Adding a budget
parameter would change a signature whose callers (solver square-root
checks) already bound input sizes; termination is a mathematical
property here, not a policy. Property coverage is X-01 via
`solver`/`algebra` tests.

### §51 — `src/internal/sqrt_detail.hpp` — 28 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (28 LOC).

**What it does.** Declares `exact_sqrt` and `isqrt_floor` in
`symmath::detail`, documented as a pure relocation (D6) from
`solve_detail`.

**Concerns.** None header-local.

**No proposal for this header alone.** The two declarations are the
complete surface; the termination argument is §50's.

### §52 — `src/internal/square_collapse.cpp` — 169 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — O(n²) pair scan still (`square_collapse.cpp:154-159`); budget spent only *after* a `match_squared_pair` hit (`:156-158`). No key-indexed `DistinctSet`. File unchanged (169 LOC).

**What it does.** Collapses `sin² + cos² = 1` and `sinh² − cosh² = 1`
pairs (unit coefficients) into `1`, `-1`, or `±cos(2t)` / `±cosh(2t)`,
scanning all term pairs.

**Concerns.**
- The pair scan is O(n²) with `match_squared_pair` re-matching the same
  terms repeatedly; `collapse_terms` (`:154-169`) spends budget only
  after a match is found (`:161`), so a large `Add` with no collapsible
  pair does no budget accounting.
- `match_squared` (`:21-51`) has a documented history of pointer-lifetime
  bugs (DEC-54 / BUG-MATCH-SQUARED-LIFETIME): `body` points into a
  function-scope `factors` vector that must outlive the `if` — correct
  now, but the pattern invites regression.

**Proposal T-03 + X-01 (P2 / M).**
- Before (`square_collapse.cpp:154-169`): double loop, budget spend
  after match.
- After: index terms once by `(FnKind, angle-key)` via `DistinctSet`
  (T-03), spend budget per pair examined, and keep the
  function-scope `factors` lifetime rule as a documented pattern.
- Short-term: identical collapses. Long-term: pair scanning is
  key-based. Alternatives: keep O(n²) — acceptable for the current
  term counts, rejected as the general shape. Risk: the
  primary/secondary canonicalisation (`:128-134`) must be preserved
  exactly; property-test both operand orders. Priority P2, effort M.

### §53 — `src/internal/square_collapse.hpp` — 21 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (21 LOC).

**What it does.** Declares `collapse_terms(std::vector<Expression>,
CanonBudget&) -> std::optional<std::vector<Expression>>`, preserving
the order of non-collapsed terms.

**Concerns.** None header-local: the scan cost is §52's.

**No proposal for this header alone.** The signature correctly carries
the budget; the §52 proposal changes the scan, not the declaration.

### §54 — `src/internal/stack_budget.cpp` — 28 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked.** `stack_budget_reserved_bytes()` still has no consumer in this module; file 28 → 24 LOC (comments only). The derivation improvement landed in the header (§55).

**What it does.** `stack_budget_frame_bytes()` (144 for the embedded
no-exceptions build, 224 for host `-Os`) and `stack_budget_reserved_bytes()`
as `max_depth × frame`.

**Concerns.** The frame sizes are compile-time branches tied to measured
builds (ledger §8), and `stack_budget_reserved_bytes` has no consumer
in this module — it exists as documentation of the derivation.

**No proposal.** This is the single-channel depth budget the old module
doc praised: one `constexpr` accessor (`stack_budget.hpp`), measured
values, no magic literals at call sites. `reserved_bytes` being
unused is a ledger artefact, not a defect; wiring it into a typed
`ResourceBudget` (T-12) is the §36 work, not this file's.

### §55 — `src/internal/stack_budget.hpp` — 35 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, concern partially addressed.** `stack_budget_max_depth()` is now derived, not a bare literal: `floor(stack_budget_hwm_bytes() / stack_budget_frame_bytes_value())` (`stack_budget.hpp:46-51`, frames 144/224 at `:28-30`). Still not a `ResourceBudget` field. File 35 → 67 LOC.

**What it does.** Declares the single depth ceiling:
`constexpr int stack_budget_max_depth() { return 512; }` for both build
modes, plus the frame-byte accessors.

**Concerns.** Both historical branches valued 512, so the header is a
single constant with a comment explaining the history — no longer a
branch, which is correct, but the value is not tied to a
`ResourceBudget` field.

**No proposal for this header alone.** The single-owner, zero-cost
accessor is the intended shape; the T-12 audit (naming/documenting
caps) is registered at §36/§48, where the caps actually live.

### §56 — `src/internal/text.cpp` — 203 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `format_fixed` still `bool` + `std::string& out` (`text.cpp:174`, four outcomes via `"nan"`/`"inf"`/`"-inf"`/`false`); `write_unsigned` still returns `0` for null/empty/insufficient capacity (`:252-257`). No `FixedOutcome`/`std::optional`. File 203 → 298 LOC (escaping helpers `escape_name`/`decode_escaped_name` added, unrelated).

**What it does.** The sole text boundary: `Buffer` accumulation,
`integer` / `rational` decimal rendering, `format_fixed` (fixed decimal
via integer scaling, round-half-up), `decimal_length`, and
`write_unsigned`.

**Concerns.**
- `format_fixed` returns `bool` + `std::string& out` and uses
  `"nan"` / `"inf"` / `"-inf"` / `false` as four distinct outcomes
  (`:72-122`); `Buffer::fixed` maps failure to `"?"` (`:139-149`),
  conflating "out of range" with "caller printed a question mark".
- `write_unsigned` returns `0` for null buffer, zero capacity, *and*
  insufficient capacity (`:181-194`) — three failures, one sentinel,
  with the comment "quem chama confere antes".

**Proposal E-02 (P2 / S).**
- Before (`text.cpp:72-122`): `bool format_fixed(double, unsigned, std::string& out)`.
- After: `FixedOutcome { Ok, NotANumber, Infinite, OutOfRange }` (or a
  `std::variant<std::string, FixedRefusal>`) and `write_unsigned`
  returning `std::optional<std::size_t>`; `"?"` stays only at the
  `Buffer::fixed` presentation layer.
- Short-term: one caller family migrated. Long-term: text failures
  are typed, not sentinel `0`/`false`. Alternatives: keep bool —
  rejected, it is the E-02 class at the smallest scale. Risk: low;
  the scale-guard logic (`:103-111`) is untouched. Priority P2,
  effort S.

### §57 — `src/internal/text.hpp` — 106 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked.** `format_fixed` (`text.hpp:91`) and `write_unsigned` (`:113`) signatures unchanged; header grew 106 → 122 LOC with the `escape_name`/`decode_escaped_name` declarations (`:97-110`).

**What it does.** Declares `text::Buffer` and the free functions
`format_fixed`, `write_unsigned`, `decimal_length`, documenting that
this TU is the only place allowed to touch textual facilities.

**Concerns.** None header-local beyond the `bool` + `out` shape in §56.

**No proposal for this header alone.** The boundary contract is the
point of the header; the §56 proposal changes the return shape, which
is a call-site migration, not a header redesign.

### §58 — `src/internal/trace.cpp` — 78 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (78 LOC).

**What it does.** The diagnostic trace collector: function-local static
`std::vector<TraceStep>` store, `trace_clear` / `trace_drain` /
`trace_record`, compiled to nothing when `SYMMATH_TRACE` is off.

**Concerns.** The store is an unsynchronized static vector
(`trace.cpp:15-19`); the header documents single-thread investigation
builds only, and `trace_drain` copies the whole vector then clears.
Both are acceptable for a diagnostic channel, but a concurrent caller
would race — the type does not enforce the convention.

**No proposal.** The header's contract is explicit: compile-time zero
when off, single-thread by convention when on, and `TRACE_STEP`
arguments are not evaluated when off. Adding synchronization would
defeat the "diagnostic only" purpose; the race is documented, not
hidden. If the channel ever becomes production, it belongs to T-19's
explicit-context work, not here.

### §59 — `src/internal/trace.hpp` — 84 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (84 LOC).

**What it does.** Declares `TraceStep`, the trace API, and the
`TRACE_STEP` macro (no-op `((void)0)` when `SYMMATH_TRACE` is off),
with `canon_rat_expr` conversion helpers.

**Concerns.** None header-local: the static-store race is §58's
documented diagnostic convention.

**No proposal for this header alone.** The macro's zero-cost-off
property is the design; the §58 race is a documented diagnostic-only
trade-off.

### §60 — `src/internal/trig_identities.cpp` — 219 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `trig_id_equal` still `bool` (`trig_identities.cpp:203-215`): `!lhs && !rhs` → `false` (`:207`), then `expr_equal` structural fallback (`:215`); no `EqualityVerdict`/`BudgetLease`/`GateReport`. File unchanged (219 LOC).

**What it does.** The transcendental identity engine: unconditional
rules (`hyperbolic_exp_rule`, `pythagorean_rule` via a three-row table,
`tangent_quotient_rule`), the bottom-up `trig_id_rewrite` driver, and
`trig_id_equal` (exact rational proof via `rat_of` / `RatZ`, with a
structural fallback).

**Concerns.**
- `trig_id_equal` (`:203-218`) returns `bool`: `rat_of` failure on
  either side (`!lhs && !rhs`, `:207`) and budget exhaustion both
  become `false`, then the code falls back to `trig_id_candidate` +
  `expr_equal` — so "not proven by algebra" and "proven by structural
  collapse" are indistinguishable to the caller, and a budget cut
  silently downgrades to structural equality.
- `trig_id_rewrite` (`:171-200`) needs pre-checks for the Pythagorean
  rule and inverse compositions before descending, because descending
  first destroys the pattern — an ordering invariant documented in
  comments but not enforced by the structure.
- `trig_id_node_rule` (`:134-168`) is an ordered cascade of ~10 rule
  families; the order (Pythagorean → exp → special → π → extended →
  inverse → tangent → hyperbolic → conditional) is load-bearing and
  untested as an order.

**Proposal P-05 + T-06 + S-09 (P1 / M).**
- Before (`trig_identities.cpp:203-218`): `bool trig_id_equal(...)` with
  `if (!lhs && !rhs) return false;` and the `expr_equal` fallback.
- After: `EqualityVerdict { ProvenEqual, ProvenNotEqual, Unproven(UnprovenStage) }`
  (P-05), with each side normalized under a `BudgetLease` (S-09) so
  exhaustion is attributed, and a `GateReport` (T-06) recording which
  stage failed; the fallback becomes a named stage, not a `bool`.
- Short-term: verdict added beside the `bool` for one caller family
  (`equivalence.cpp`). Long-term: identity proofs report their stage.
  Alternatives: keep bool + comment — rejected, that is the P-01
  defect. Risk: the pre-check ordering must be preserved; pin with
  X-01 rewrite property tests. Priority P1, effort M.

### §61 — `src/internal/trig_identities.hpp` — 68 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `bool trig_id_equal(...)` still declared (`trig_identities.hpp:57-58`). File unchanged (68 LOC).

**What it does.** Declares the identity engine: `has_identity_surface`,
`trig_id_rewrite`, `trig_id_node_rule`, `trig_id_equal`, and
`trig_id_candidate`, documenting the D3 absence-vs-guess semantics.

**Concerns.** `trig_id_equal`'s `bool` return is the header form of the
§60 defect: the header promises "false when not proven (never a guess)"
but cannot distinguish unproven from proven-not-equal.

**Proposal P-05 (P1 / M).**
- Before (`trig_identities.hpp:55-58`): `bool trig_id_equal(...)`.
- After: `EqualityVerdict trig_id_equal(...)` (P-05), with the `bool`
  retained as a forwarding wrapper for one release.
- Short-term/long-term as §60. Risk: low. Priority P1, effort M.

### §62 — `src/internal/unreachable.hpp` — 38 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): NO PROPOSAL — rechecked, unchanged.** File byte-identical vs baseline (38 LOC).

**What it does.** Portable `[[noreturn]] unreachable_named(context)`:
`__builtin_unreachable` on GCC/Clang, `__assume(0)` on MSVC, `std::abort`
elsewhere, plus the `SYMMATH_UNREACHABLE` macro.

**Concerns.** The `context` argument is discarded in the GCC/Clang and
MSVC branches (`:20-26`), so a diagnostic build gets no information
about *which* unreachable site fired; only the fallback `abort()` path
could use it, and it does not.

**No proposal.** The purpose is fail-loud portability, not diagnostics:
the `context` exists for source audit (a grep for `SYMMATH_UNREACHABLE`
finds the site), and the abort path is a last resort for toolsets with
no unreachable primitive. Threading the context into an assert or
log would re-introduce a dependency the header explicitly avoids.
Callers that need a named failure should use `reject()` (S-04), not
this macro.

### §63 — `src/internal/walk.cpp` — 191 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `Hold` handling still duplicated in `rebuild_levels` (`walk.cpp:51-57`) and `rebuild_post` (`:123-131`); `linear_index` still returns `std::vector<const Node*>` (`:168-175`); `form_seen` still a linear `operator==` scan (`:186-189`). File unchanged (191 LOC).

**What it does.** Level-based tree rewriting: `rebuild_levels`
(pre-order) and `rebuild_post` (post-order) with `Hold` evaluation
scoping, plus `linear_index` (pre-order node pointers) and `form_seen`.

**Concerns.**
- `rebuild_levels` and `rebuild_post` duplicate the `Hold` handling
  (`:27-92` and `:101-161`) with subtly different visit order
  (pre-order visits the wrapper before descending; post-order visits
  children first, then the wrapper) — the duplication is the point of
  the two semantics, but the `Hold` child-filtering is copy-pasted.
- `linear_index` (`:168-175`) builds sub-vectors and `insert`s them
  per node — O(n²) for deep trees, and it returns `std::vector<const
  Node*>`, raw pointers that dangle once the owning `Expression`
  tree is rebuilt or destroyed.
- `form_seen` (`:183-186`) is a linear `operator==` scan; `walk` has
  no budget parameter, relying on the 512 construction ceiling for
  recursion safety.

**Proposal C-07 + T-10 + T-03 (P2 / M).**
- Before (`walk.cpp:166-175`): `std::vector<const Node*> linear_index(...)`.
- After: a shared `HoldChildren` iterator used by both rebuilders
  (C-07); `linear_index` returns `std::vector<Expression>` handles
  (T-10, no dangling pointers); `form_seen` consults a `DistinctSet`
  (T-03) when the caller already has one.
- Short-term: handle-returning `linear_index` is additive. Long-term:
  one traversal pattern. Alternatives: keep raw pointers — rejected,
  they are the lifetime hazard this module's depth work exists to
  prevent. Risk: low; visit-order semantics are pinned by tests.
  Priority P2, effort M.

### §64 — `src/internal/walk.hpp` — 60 LOC

> **Revalidação 28/dez/2026 (HEAD bb67dd42): STILL OPEN** — `std::vector<const Node*> linear_index(const Expression&)` still declared (`walk.hpp:52`); `form_seen` still at `:58`. File unchanged (60 LOC).

**What it does.** Declares `LevelVisitor` / `PostLevelVisitor`
(`std::function` callbacks), `rewrite_levels`, `rewrite_postorder`,
`linear_index`, and `form_seen`, documenting the pure, rebuild-without-
aliasing contract.

**Concerns.** `linear_index` returning `std::vector<const Node*>` is the
header form of the §63 dangling-pointer hazard; `LevelVisitor` takes
`long long depth` but `PostLevelVisitor` does not, an asymmetry callers
must remember.

**Proposal T-10 (P2 / S).**
- Before (`walk.hpp:52-55`): `std::vector<const Node*> linear_index(const Expression&);`
- After: `std::vector<Expression> linear_index(const Expression&)`
  returning owning handles; the raw-pointer variant is deleted.
- Short-term: one caller family migrated. Long-term: no raw node
  pointers escape this module. Alternatives: keep raw pointers with a
  lifetime comment — rejected, the comment is the current state.
  Risk: low. Priority P2, effort S.

---

## Verification

- Files found by `find src/internal -type f | sort`: 64.
- Sections written: 64 (§1–§64, in `find` order), each with what-it-does,
  line-evidenced concerns, and either a full proposal (before snippet,
  after sketch, short-/long-term impact, alternatives, risk, priority,
  effort) or a code-grounded no-proposal justification.
- New proposals registered: T-18, T-19, T-20, T-21, C-07, S-09, P-05,
  E-06, X-07 (this document's registry and `trackers/src-internal.md`).
- Reused: T-03, T-04, T-06, T-07, T-08, T-09, T-10, T-12, S-01, S-02,
  S-04, C-01, C-02, C-04, P-01, P-02, P-03, E-01, E-02, E-03, E-05,
  X-01, X-02, X-03, X-04.
- No production or test code was modified; pre-existing `git status`
  modifications were preserved untouched.
- Revalidação 28/dez/2026 (HEAD `bb67dd42`, v2, 0.5.0): 64 sections
  rechecked, 40 proposals — **0 IMPLEMENTED, 40 STILL OPEN, 0
  SUPERSEDED/OBSOLETE**; inventory refreshed at the top (64 files,
  11,711 LOC). Per-section status markers are appended under each
  `### §` heading; partial/adjacent landings are noted where they exist
  (`77c5feac`, `9063dd99`, `93882726`, `b30b1897`, `582d0483`).
