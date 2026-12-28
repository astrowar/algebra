# Module: `src/inequalities/` (per-file architectural analysis)

## Revalidação 28/dez/2026 (HEAD bb67dd42)

Revalidated 28/dez/2026 against HEAD `bb67dd42ab7fc731c86aa576765985e2ca869a34`
(branch `v2`, version 0.5.0), superseding the 2026-12-27 baseline
(`0587f932` / `0b1b0750`). Method: read-only — files read, `grep` for every
proposed type/symbol, and `git log --oneline -- <file>` / `git diff --stat
0587f932 HEAD -- src/inequalities/ include/symmath/inequalities/` for
evidence. No builds, no source or test code changed, no commit/push. The
original analysis below is preserved; this note, the per-section markers
under each `## N.` heading, the per-proposal `> **Revalidação …**` markers,
and the per-finding status lines in the cross-cutting list are the only
additions.

**Result: 8 concrete proposals revalidated — 0 IMPLEMENTED, 8 STILL OPEN,
0 SUPERSEDED/OBSOLETE.** `grep` for every proposed name (`SignAlgebra`,
`SignVerdict`, `sign_product`, `sign_sum`, `classify_power`, `PowerClass`,
`HeadKind`, `head_of`, `RelationWitnessRefusal`, `ResourceBudget`,
`try_make_constraint`, `try_relation_reverse`, `try_relation_negate`,
`kReverseTable`, `kNegateTable`, `SignPremise`, `TransformationRefusal`,
`InequalityRefusal`, `ReductionAttempt`, `RootCertificate`, `Location`,
`IntersectionOutcome`, `kind_of`) returns **0 hits** in `src/` +
`include/` (and in the `esp32/` mirror). No proposal was implemented as
specified; the landings below are sub-element fixes or adjacent layers,
not the proposals as written.

**Concern-level detail (20 per-file concerns + 5 cross-cutting findings
rechecked, current `file:line` in the per-section markers):** 2 sub-defects
were fixed behaviourally, without the proposed design — §1.1
`combine_product` strictness (`2308862f`) and the §1.2 denominator-parity
case (`2308862f`); the §2 single-operator-level design (concern 3) and the
`child_is_constraint` wrapper (concern 4) remain exactly as the original
analysis decided (no proposal was made for them); every other concern is
STILL OPEN or only partially mitigated by an adjacent landing (see below).

**Partial / adjacent landings (sub-elements only — proposals stay open):**
`sign_of` now merges a second route, `prove()` (SOS / Gram / intervals /
Pow-Mul rules, `67fcfcd6`, `2308862f`), on top of `classify`
(`src/inequalities/analysis.cpp:855-883`) — decision power grew, but the
face is still a bare `Sign` and `Unknown` still conflates budget, `Complex`
and undecided; `decide_strict_inequality` (`33fd008d`, `analysis.cpp:1064`),
the interval / critical-point layer (`a6758fd6` / `19749038`, `:1298`),
the pi-lattice layers (`19749038`, `:1553`, `:1739`, `:1884`), the
non-strict and system deciders (`19749038`, `:1406`, `:2046`) and
`gram_sos_nonnegative` to 28 variables (`src/core/assumptions.cpp:1042`,
`d29b9dea`; Motzkin pin `tests/inequalities_test.cpp:972`) landed in
`analysis.cpp` / `core` — none of them implements T-24, T-25, P-06 or
T-26; the `nonnegative()` vocabulary P-06 presupposes landed in core
(`a5096bcf`, `include/symmath/core/assumptions.hpp:271`,
`PredicateKind::Nonnegative` at `:51`) but `transformations.cpp` is
byte-identical to baseline and still drops weak premises; a parallel
`IntervalBoundary` certificate (`analysis.cpp:1095-1099`, `lo == hi`
means exact) exists in the new interval layer, but
`inequality_solve.cpp`'s `CriticalBoundary` bools are untouched.

**Inventory refresh (top counts).** Still 4 files under
`src/inequalities/`. Total LOC 2,707 → **3,941**.
`git diff --stat 0587f932 HEAD -- src/inequalities/
include/symmath/inequalities/`: only 4 files changed —
`src/inequalities/analysis.cpp` 895 (documented as 900) → **2,134** (+1,263/−24),
`include/symmath/inequalities/analysis.hpp` 97 → **367** (+270/−0),
`src/inequalities/inequality.cpp` 190 → 190 (+1/−1: `default:` branch in
`relation_from_expression`, `98c082c7`), `src/inequalities/inequality_solve.cpp`
1,087 → 1,087 (+3/−3: `atom_bound` → `atom_relation_bound` rename).
`src/inequalities/transformations.cpp` and
`include/symmath/inequalities/{inequality,inequality_solve,transformations}.hpp`
are byte-identical to baseline. Headers now total 774 LOC
(367 + 159 + 76 + 172). Per-section headings keep their original LOC for
traceability; current LOC is given in the status marker where it changed.

Pre-existing / parallel-agent working-tree modifications present during
this revalidation (the other `docs/architecture/modules/*.md` documents
and `.github/`) were left untouched. Documentation only: this file was
the only file edited by this revalidation.

Inventory: `find src/inequalities -type f | sort` returns **4 files,
3,941 LOC** (verified with `wc -l`):

| # | File | LOC |
|---|---|---|
| 1 | `src/inequalities/analysis.cpp` | 2,134 |
| 2 | `src/inequalities/inequality.cpp` | 190 |
| 3 | `src/inequalities/inequality_solve.cpp` | 1,087 |
| 4 | `src/inequalities/transformations.cpp` | 530 |

Every file was read completely (200-line chunks for the files over
200 lines). Headers under `include/symmath/inequalities/` were read
as context for boundary signatures only; the per-file sections cover
the 4 files found under `src/inequalities/`.

No production or test code was modified. Pre-existing working-tree
modifications captured by `git status --short` before this work
(including the pre-existing modification of
`src/inequalities/analysis.cpp`) were preserved untouched; only this
module doc and `docs/architecture/trackers/src-inequalities.md`
were written. This doc overwrites the previous high-level sketch of
the same module; no other `docs/architecture/` file was edited.

## Proposal registry for this module

New IDs are **globally next-free** in the current
`docs/architecture/` snapshot: the highest allocated IDs anywhere
in `docs/architecture/modules/` and `docs/architecture/trackers/`
are T-23, S-10, C-08, P-05, E-06 and X-07, so the new IDs below
(T-24, T-25, T-26, P-06) do not collide with any other module's
allocations. All other IDs are reused from the canonical catalogues:
`docs/architecture/TYPES_AND_STATES.md` (T-/S-/C-/P-),
`docs/architecture/ERROR_TAXONOMY.md` (E-) and
`docs/architecture/TEST_STRATEGY.md` (X-). No new S-, C-, E- or
X- ID was minted: dispatch tables (C-07), typed refusals (E-02),
attempt shapes (E-03) and budget types (T-12) already have global
allocations, and inventing per-module copies would duplicate them.

| ID | Proposal | First section |
|---|---|---|
| **T-24** (new) | `SignAlgebra`: total, table-driven `Sign` combination (sum / product / power parity) replacing flag-accumulation in `combine_sum`/`combine_product` and the inline `Pow` case; internal `SignVerdict` carries the proof gate (P-03) behind the bare-`Sign` public face | §1 analysis.cpp |
| **T-25** (new) | Validated `InequalityConstraint` construction (`try_make_constraint`) plus table-driven, `static_assert`-complete `Relation` reverse/negate tables, following the invariant-wrapper pattern of T-04 | §2 inequality.cpp |
| **P-06** (new) | `SignPremise` publication: every accepted transformation that depends on a sign premise publishes it (including weak `NonNegative` premises), distinguishing discharged premises from caller hypotheses, via an append-only `nonnegative(...)` predicate | §3 transformations.cpp |
| **T-26** (new) | `RootCertificate` / certified critical boundary: location as `Exact(Rational)` vs `Interval(Rational, Rational)` (not independent bools), rigorous interval matching, single dedup for numerator/denominator boundaries | §4 inequality_solve.cpp |
| T-09 (reused) | `PowerClass`: total base × exponent classification | §1 |
| P-03, T-06 (reused) | Sign proof as a `GateReport`, not an asserted flag | §§1, 3 |
| C-07 (reused) | Single dispatch table for family/subtype consumers | §1 |
| T-12 (reused) | `ResourceBudget`: typed caps, not scattered constants | §§1, 4 |
| E-02 (reused) | Typed refusal reasons, not `const char*` | §§1, 3, 4 |
| E-01 (reused) | Split `ResourceLimit` into `BudgetExhausted` / `NotProven` / `Incomplete` (append-only) | §§3, 4 |
| E-03 (reused) | One attempt-failure shape (`AttemptResult`) for internal strategy chains | §§3, 4 |
| S-02, S-03 (reused) | Publish pipeline `Propose → Verify → Publish/Refuse`; ordered strategy chain with attempt records | §§3, 4 |
| T-03 (reused) | `CanonicalKey` / `DistinctSet`: one identity, dedup by construction | §4 |
| P-02 (reused) | Completeness requires a constructive count | §4 |
| X-01, X-02 (reused) | Property tests for pure kernels; coverage matrix (inequalities row) | §§1–4 |

## Cross-cutting findings (evidence in the per-file sections)

1. **The sign decision is bare everywhere it matters.** `sign_of`
   returns a bare `Sign` (`analysis.cpp:801-803` is just
   `return classify(...)`); `transformations.cpp` flips an
   inequality on that bare value (`scale_both_sides:143-153`,
   `normalize_linear:314-348`) and `analysis.cpp:669` collapses
   budget exhaustion (`kMaxPower`) into `Unknown`, indistinguishable
   from "genuinely undecided" and from "contains a `Complex`
   operand" (`analysis.cpp:618`). The typed counter-example is
   already in the module: `Relation` / `InequalityConstraint`
   (`inequality.cpp`) carry their structure explicitly, while
   `Sign` carries none of its justification (T-24, P-03, P-06).

   > **Revalidação 28/dez/2026:** STILL OPEN, partially mitigated.
   > `sign_of` still returns a bare `Sign` (`analysis.cpp:855`) and still
   > collapses `kMaxPower` exhaustion into `Unknown` (`:49`, `:120`, `:701`)
   > and `Complex` operands (`:856`), but it now merges a second route,
   > `prove()` (`:864-873`, `67fcfcd6` / `2308862f`), on top of `classify`.
   > `transformations.cpp` still flips on the bare value (`:144`, `:343`).
   > No `SignVerdict` / `GateReport` anywhere (T-24 stays open).
2. **Refusals are `const char*` until the last mile, and then
   guessed.** All four files name refusals with string literals
   (`transformations.cpp` ~35 sites, `inequality_solve.cpp`
   `std::variant<..., const char*>` at `:613`, `analysis.cpp:819,824,880,885`).
   The only place a string becomes a `FailureKind` is
   `failure_kind_for_reason` (`inequality_solve.cpp:814-827`), whose
   catch-all maps every unlisted literal — including
   `critical_root_not_verified` and `critical_points_not_complete`
   — to `NotSupported` (E-02, E-01).

   > **Revalidação 28/dez/2026:** STILL OPEN. String reasons everywhere:
   > `transformations.cpp` 37 `refused(FailureKind::, "…")` sites
   > (was ~35), `analysis.cpp` 5 `witness.reason =` sites (`:896, 901, 957,
   > 962, 971`), `inequality_solve.cpp` `std::optional<const char*>` at
   > `:204` and `std::variant<…, const char*>` at `:459, 534, 577, 613`,
   > and the new decision structs repeat `const char* reason` in
   > `include/symmath/inequalities/analysis.hpp:109, 152, 175, 208, 245,
   > 287, 331, 355`. `failure_kind_for_reason` still maps only 4 literals
   > to `InvalidArgument`, 2 to `ResourceLimit`, everything else (incl.
   > `critical_root_not_verified`, `critical_points_not_complete`) to
   > `NotSupported` (`inequality_solve.cpp:814-829`).
3. **Opaque `Expression` is the universal currency, but this module
   is where the cost shows.** `InequalityConstraint`, `RuleOutcome`
   and `InequalityReductionResult` are all structs of `Expression`
   plus bools/strings; there is no typed interval, sign or
   boundary type until the proposal types in §§1, 3 and 4.
   `inequality.cpp` shows the alternative already exists in-house.

   > **Revalidação 28/dez/2026:** STILL OPEN. `InequalityConstraint`,
   > `RuleOutcome` and `InequalityReductionResult` are still structs of
   > `Expression` plus bools/strings (`transformations.hpp:18-36`); the new
   > decision structs add `bool complete` + `const char* reason`
   > (`analysis.hpp:142-152`) instead of a typed interval/sign/boundary.
4. **State lifetime is the one healthy axis.** No mutable globals
   anywhere in the module; the only `static const` values are
   function-local constants with thread-safe initialisation
   (`machin_pi` at `analysis.cpp:217`, `series_e` at `:227-234`),
   which are explicitly *not* findings. The lifetime problems are
   lexical instead: out-params (`collect_critical_boundaries`'s
   `vector*` at `inequality_solve.cpp:204-211`) and
   strategy-retry state discarded wholesale at `:320-321`.

   > **Revalidação 28/dez/2026:** STILL OPEN (the healthy half still
   > holds: no mutable globals; `machin_pi` at `analysis.cpp:225` and
   > `series_e` at `:235` are still function-local `static const`).
   > Out-params still present: `collect_critical_boundaries`'s
   > `std::vector<CriticalBoundary>* out` (`inequality_solve.cpp:204-207`),
   > `rat_to_double_checked`'s `const char**` (`:137-148`), and the
   > Radicals re-run still clears `critical` / `algebraic_irrational`
   > wholesale (`:308-309`, `:320`).
5. **Canonical-form discipline is per-function.** Three different
   rational→expression paths exist (`canon_rat_expr` in
   `analysis.cpp:843` / `transformations.cpp:288`;
   `rational_to_expr` via `simplify` in `inequality_solve.cpp:85-87`;
   `number()` elsewhere), and `simplify(...)` is applied only when
   a `try_rational()` succeeds (`transformations.cpp:282-287,366-367`).

   > **Revalidação 28/dez/2026:** STILL OPEN, and a fourth path was
   > added: `interval_rat_to_expr` (`analysis.cpp:1101-1103`) uses
   > `simplify(number(num) / number(den))`, same as
   > `rational_to_expr` (`inequality_solve.cpp:85-87`), while
   > `canon_rat_expr` is used at `analysis.cpp:915` and
   > `transformations.cpp:283, 367, 475`.

---

## 1. `src/inequalities/analysis.cpp` — 900 LOC

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, current 2,134 LOC, +1,263/−24
> vs baseline; header `include/symmath/inequalities/analysis.hpp` 97 → 367
> LOC, 9 commits `33fd008d`…`2308862f`):** concern 1 (below) FIXED
> behaviourally — `combine_product` (`:462-493`) now tracks weak factors
> separately (`any_weak` / `all_sign_known`) and returns weak sides instead
> of strict ones (`Positive × NonPositive` → `NonPositive`,
> `Positive × NonNegative` → `NonNegative`), `2308862f`; concern 2
> PARTIALLY fixed — denominator parity is now consulted (`:684-699`, q even
> + negative base → `Unknown`, `2308862f`) and proven-zero bases return
> `Unknown` for `x^0` (`:678-680`), but the `1/2` arm is still
> unconditional (`:670`, no base check) and an `Unknown` base still falls
> through to `Positive` for `x^0`; concern 3 STILL OPEN — four
> family/subtype switches remain (`eval_exact` `:90`, `eval_double` `:309`,
> `classify` leaf `:548` and compound `:641`); concern 4 STILL OPEN —
> `sign_of` still returns bare `Sign` (`:855`), `kMaxPower` still `:49`
> (`:120`, `:701`), though `prove()` is now merged in (`:864-873`);
> concern 5 STILL OPEN — double layer still re-implements the relation ×
> order table inline (`:947-956` vs `decide_by_order` `:411`), witness
> reasons still `const char*` (`:896, 901, 957, 962, 971`), structural-
> equality shortcut still leaves `lhs`/`rhs` at `0.0` defaults with
> `exact = true` (`:923-930`); concern 6 STILL OPEN — `contains_complex`
> (`:526-534`) is still called at `:639` and `:856` on every `classify`
> path, and the recursive evaluators still have no depth budget.
> Proposals A (T-24) and B (C-07/E-02/T-12): STILL OPEN (markers below).

### What it does

`analysis.cpp` implements the module's two foundations: `SignAnalysis`
(`sign_of` and its helpers, deciding the sign of an `Expression`
under declared `Assumptions` conservatively — `Unknown` means
"not determined here", never a guess) and instantiation
verification (`verify_relation` / `verify_constraint`, deciding a
binary relation after simultaneous substitution, first exactly in
ℚ via `eval_exact`, then by labelled `double` via `eval_double`).
The anonymous namespace holds the machinery: rational folding
(`eval_exact`, `angle_coefficient`), approximate evaluation
(`eval_double` and its `Add`/`Mul`/`Pow` helpers, a `FnKind`→
`std::` dispatch table, Machin's `π` and a Taylor `e`), the
conservative sign combinators (`combine_sum`, `combine_product`),
the hypothesis reader (`sign_from_hypotheses`), and the recursive
classifier (`classify`) with its `Pow` case.

### Architectural concerns (with evidence)

1. **Sign combination is flag accumulation, and it loses
   strictness.** `combine_product` (`analysis.cpp:449-472`) tracks
   `seen_zero`, `negative` (parity) and `any_strict`, but lumps
   `NonNegative`, `NonPositive` and `NonZero` into a single
   `all_nonzero = false` (`:459-462`). The final decision
   (`:471`) then returns `Negative`/`Positive` whenever any factor
   is strict, regardless of weak factors. `Positive × NonPositive`
   therefore returns `Positive` (the correct answer is
   `NonPositive`, since the weak factor can be negative or zero),
   and `Positive × NonNegative` returns `Positive` although the
   product can be `0`. `combine_sum` (`:418-447`) happens to be
   sound for the same flag style, which is exactly why the defect
   survives review: the shape looks proved, the table is not.
   This is not a local bug only: `combine_product` feeds
   `sign_of`, which feeds every flip in `transformations.cpp`.
2. **The `Pow` case is an ordered if-sequence, not a
   classification.** `classify`'s `Pow` arm (`:646-676`) returns
   `NonNegative` for exponent `1/2` *without looking at the base*
   (`:649`), so `(-4)^(1/2)` — no real value — is classified
   `NonNegative`. The non-integer-exponent arm (`:658-666`)
   decides by numerator parity only and never consults the
   denominator's parity, so `p/q` with even `q` and negative base
   (again: no real value, e.g. `(-8)^(3/2)`) returns the base's
   sign. The zero-exponent arm (`:652-657`) excludes only a base
   *proven* `Zero`; an `Unknown` base falls through to
   `Sign::Positive`, although `0^0` is undefined and the code's
   own comment says `x^0 = 1` holds only with a proven-nonzero
   base. The distinction "not proven zero" vs "proven nonzero"
   is exactly what a bare `Sign` cannot express.
3. **Four exhaustive family/subtype switches, three of them
   doing almost nothing.** `eval_exact` (`:81`), `eval_double`
   (`:290`), the leaf pass of `classify` (`:528`) and the
   compound pass (`:621`) each enumerate every `NodeFamily` and
   every subtype, even though each handles two to six heads and
   falls through to `nullopt` / `Unknown`. The leaf pass returns
   only for `Rational` / `Approximate` / `Constant(π,e)` and
   otherwise drops into a full `contains_complex` scan
   (`:618`); the compound pass re-enumerates the same families.
   Adding a node subtype requires four coordinated edits, and a
   missed arm is silent because every `break` arm is identical.
   (`eval_double`'s `kStdlib` table at `:309-321`, with its
   `static_assert` on size 40, is the in-file counter-example:
   the dispatch-table pattern already exists here, just not for
   the family switches.)
4. **Proof is a bare enum; `Unknown` conflates four different
   absences.** `sign_of` returns only `Sign`
   (`:801-803`). `Unknown` is produced by budget exhaustion
   (`k < -kMaxPower || k > kMaxPower` at `:669`, and the same cap
   in `eval_exact` at `:111`), by a `Complex` operand (`:618`),
   by a missing hypothesis, and by a genuinely non-rational
   form. `transformations.cpp` can therefore only refuse with
   the generic `multiplier_sign_unknown`. `kMaxPower = 64`
   (`:40`) is an unnamed-by-policy local constant (cf. T-12),
   and `eval_exact`'s `nullopt` for over-cap exponents is
   indistinguishable from "not a rational form".
5. **`RelationVerdict` decision logic is implemented twice.**
   `decide_by_order` (`:398-412`) serves the exact layer
   (`:837-845`); the `double` layer re-implements the same
   `Relation` × order table as an inline `switch` (`:869-878`).
   `RelationWitness::reason` is a `const char*` assigned four
   literals (`:819, 824, 880, 885`), and the witness's
   `exact` / `lhs` / `rhs` fields are unguarded: the structural-
   equality shortcut (`:846-854`) sets `exact = true` while
   leaving `lhs`/`rhs` at their `0.0` defaults, so the invariant
   "values are meaningful only when `!exact`" lives only in a
   header comment.
6. **Repeated, unbounded scans.** `contains_complex`
   (`:505-513`) walks the whole tree on every `classify` call
   that reaches `:618`, and `classify` recurses into children,
   so the scan is repeated per composite node; `eval_exact`,
   `eval_double`, `classify` and `contains_complex` all recurse
   with no depth budget (the only cap in the file is the
   exponent cap).

### Proposal A — T-24 (new): `SignAlgebra` + proof-carrying `SignVerdict`

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `SignAlgebra`, no `sign_product` / `sign_sum` tables, no `SignVerdict`,
> no `GateReport`, no `PowerClass` / `classify_power` (`grep` 0 hits in
> `src/` + `include/`). `combine_sum` (`:431-453`) and `combine_product`
> (`:462-493`) are still flag functions, and `classify`'s `Pow` arm
> (`:667-715`) is still an ordered if-sequence. Adjacent landings only:
> the `combine_product` strictness defect and the denominator-parity case
> were fixed behaviourally in `2308862f`, and `sign_of` (`:855-883`) now
> merges `prove()` (`67fcfcd6`) — the public face is still a bare `Sign`
> and `Unknown` still conflates `kMaxPower` (`:49`), `Complex` (`:856`)
> and undecided. Priority/effort unchanged: P0 / M.

**Before** (`src/inequalities/analysis.cpp:449-472`, abridged):

```cpp
Sign combine_product(const std::vector<Sign>& parts) {
  bool seen_zero = false;  bool negative = false;  bool any_strict = false;
  bool all_nonzero = true;                       // NonNegative/NonPositive/NonZero all land here
  for (const Sign part : parts) {
    switch (part) {
      case Sign::Positive: any_strict = true; break;
      case Sign::Negative: negative = !negative; any_strict = true; break;
      case Sign::NonNegative: case Sign::NonPositive:
      case Sign::NonZero: all_nonzero = false; break;   // three distinct weak kinds, one flag
      ...
    }
  }
  if (!any_strict) return all_nonzero && !parts.empty() ? Sign::NonZero : Sign::Unknown;
  return negative ? Sign::Negative : Sign::Positive;  // weak factors forgotten
}
```

**After** (sketch):

```cpp
// Total 7x7 tables, generated once and unit-tested exhaustively (X-01).
constexpr Sign sign_product(Sign, Sign);   // Positive x NonPositive -> NonPositive, etc.
constexpr Sign sign_sum(Sign, Sign);       // Unknown dominates; weak+weak stays weak
struct SignVerdict {                       // internal; public sign_of() projects .sign
  Sign sign;
  GateReport proof;                         // P-03/T-06: gates named (hypothesis, structural, ...)
  bool budget_exhausted() const;            // kMaxPower cut -> BudgetExhausted (E-01), not Unknown
};
SignVerdict classify_power(PowerClass pc, const SignVerdict& base);  // T-09 inputs
SignVerdict classify(const Expression&, const Assumptions&);         // internal
Sign sign_of(const Expression&, const Assumptions&);                 // unchanged public face
```

**Short-term impact.** No public-API break: `sign_of` keeps its
signature as a projection. The `7×7` sum/product tables replace
two flag functions and are testable by exhaustive enumeration;
`classify`'s `Pow` arm becomes a `PowerClass` lookup (T-09), so
the `1/2`/denominator-parity/unknown-base cases above become
table rows, not control-flow accidents.

**Long-term impact.** Every sign consumer can ask *why*:
`transformations.cpp` distinguishes "budget cut" from "no
hypothesis" (P-06), and the same `PowerClass` serves the other
zero-power guards in the codebase instead of four divergent
ones. Strictness stops being a convention of one function.

**Alternatives considered.** (1) Fix the flags locally in
`combine_product` — rejected: the same flag style lives in
`combine_sum` and the `Pow` arm, and a local fix re-creates the
class at the next combinator. (2) Keep bare `Sign` and add a
parallel `const char*` reason — rejected: that is the
`RelationWitness` anti-pattern (E-02). (3) Make `Sign` itself
carry the proof — rejected: `Sign` is a lattice key used by
`sign_implies` tables; the verdict wrapper keeps the lattice
pure.

**Risk.** A wrong table entry is now a single wrong fact rather
than scattered control flow; mitigated by the exhaustive
`7×7` property test and by generating the tables from the
lattice definition, not by hand-writing 49 cases.

**Priority / Effort:** P0 / M (sign feeds inequality flips).

### Proposal B — C-07 (reused) dispatch tables + E-02 typed witness refusal + T-12 named budget

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `HeadKind` / `head_of`, no `RelationWitnessRefusal`, no `ResourceBudget`
> (`grep` 0 hits). The four family/subtype switches are unchanged in
> shape (`eval_exact` `:90`, `eval_double` `:309`, `classify` leaf `:548`
> and compound `:641`), `RelationWitness::reason` is still `const char*`
> (`include/symmath/inequalities/analysis.hpp:75`; 5 assignment sites
> `analysis.cpp:896, 901, 957, 962, 971`), and `kMaxPower` is still the
> bare `constexpr int` at `analysis.cpp:49`. Priority/effort unchanged:
> P1 / M.

**Before** (`src/inequalities/analysis.cpp:81, 290, 528, 621`):

```cpp
switch (expression.type().family) {           // eval_exact; eval_double; classify x2
  case NodeFamily::Algebraic: switch (subtype) { case Add: ... }
  case NodeFamily::Functional: switch (subtype) { case Fn: ... }
  case NodeFamily::Numeric: switch (subtype) { case Rational: ... }
  ... // every family, every subtype, mostly `break;`
}
```

and (`:819, 824, 880, 885`):

```cpp
witness.reason = "relation_expected";             // const char* (header)
witness.reason = "comparison_within_machine_tolerance";
```

**After** (sketch):

```cpp
enum class HeadKind { Scalar, Add, Mul, Pow, Fn, Other };   // one table: NodeType -> HeadKind
static_assert(head_dispatch.size() == kNodeTypeCount);
HeadKind head_of(const Expression&);   // eval_exact / eval_double / classify all dispatch on it
enum class RelationWitnessRefusal { RelationExpected, BindingIncomplete,
                                    WithinMachineTolerance, OrderingNotDecidable };
struct RelationWitness { /* ... */ RelationWitnessRefusal refusal; /* reason kept as projection */ };
ResourceBudget budget{ /* .max_integer_power = 64 (was kMaxPower) */ };
```

**Short-term impact.** The four switches collapse to three
handler functions keyed by `HeadKind`; adding a subtype touches
one table row, and a missed row is a `static_assert` failure
(the `kStdlib` precedent at `:309-321`). Witness refusals become
matchable enum values; `kMaxPower` becomes a named budget field
whose exhaustion is a `BudgetExhausted` gate (E-01/T-12), not
an anonymous `nullopt`.

**Long-term impact.** This is the C-07 pattern other modules
are adopting; once `head_of` exists, `eval_exact` and
`eval_double` share the head classification instead of each
re-deriving it.

**Alternatives considered.** (1) Keep the switches and add a
comment listing handled heads — rejected: the leaf pass's
`break` arms are already identical; a comment is not a check.
(2) One mega-switch over all families — rejected: that is the
current shape with different whitespace. (3) Keep string
reasons and assert them in tests — rejected (E-02): strings
drift and cannot be switched on safely.

**Risk.** Low-to-medium: the table must be built from the same
`NodeType` enumeration the switches use; mitigated by the
`static_assert` and by round-trip tests over generated heads
(X-01). The witness enum is additive (public `reason` string
kept as a projection for existing consumers).

**Priority / Effort:** P1 / M.

---

## 2. `src/inequalities/inequality.cpp` — 190 LOC

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, current 190 LOC, +1/−1 vs
> baseline — only a `default:` branch in `relation_from_expression`,
> `98c082c7`):** concern 1 STILL OPEN — `make_constraint` still copies
> without validation (`:86-91`), `is_valid_constraint` still repeated at
> 11 `transformations.cpp` sites (`:91, 110, 138, 195, 211, 258, 378, 394,
> 427, 451, 462`) plus `analysis.cpp:2054`; concern 2 STILL OPEN —
> `relation_reverse` / `relation_negate` still fall through to
> `return Relation::Equal;` (`:79`, `:89`) while `relation_symbol` returns
> `"?"` (`:18`) and `relation_to_expression` returns `nullopt` (`:32`);
> concern 3 STILL OPEN as a documented design choice — `system_from_expression`
> still forces a lone constraint into `And` (`:134-137`) and rejects
> mixed-operator nesting (`:117-126`), `system_to_expression` still folds
> left-nested (`:157-177`) — no proposal was made for it, decision stands;
> concern 4 STILL OPEN (cosmetic, no proposal) — `child_is_constraint`
> still a one-line wrapper (`:112-114`). Proposal A (T-25): STILL OPEN
> (marker below).

### What it does

`inequality.cpp` is the module's pure conversion layer between
the typed face (`Relation`, `InequalityConstraint`,
`InequalitySystem`) and the existing AST relation nodes: it
provides the symbol table for `Relation`, both directions of
conversion between `Relation` and AST nodes, the strictness /
reverse / negate tables, and the flattening parser
(`system_from_expression`, which collects same-operator
`And`/`Or` children into a flat constraint list) plus its
inverse (`system_to_expression`, which folds constraints back
into binary `cond_and`/`cond_or` chains). It decides no order
and no sign; it only moves structure.

### Architectural concerns (with evidence)

1. **The central value type is unvalidated.** `InequalityConstraint`
   is a plain struct (default-constructed with null sides and
   `Relation::Equal`), and `make_constraint`
   (`inequality.cpp:86-91`) copies its arguments with no check;
   validity is a separate predicate, `is_valid_constraint`
   (`:82-84`), that every consumer must remember to call. The
   cost is visible downstream: `transformations.cpp` repeats
   `if (!is_valid_constraint(...)) return refused(...,
   "constraint_invalid", ...)` at essentially every rule entry
   (e.g. `:92, 111, 139, 196, 212, 259`), and
   `inequality_solve.cpp` routes around the type via
   `constraint_from_expression`. A type that can represent an
   invalid constraint forces this repetition by construction.
2. **Out-of-enum handling is inconsistent.** `relation_symbol`
   returns `"?"` (`:18`) and `relation_to_expression` returns
   `std::nullopt` (`:23, 32`) for out-of-enum input, but
   `relation_reverse` (`:67`) and `relation_negate` (`:79`)
   fall through to `return Relation::Equal;` — a guess, however
   unreachable for valid enum values. The same inconsistency
   appears in `analysis.cpp`'s `sign_name`, so the module has
   three different answers to "what if the enum is forged?".
3. **`InequalitySystem` can represent only one operator level.**
   `system_from_expression` (`:128-154`) forces a lone
   constraint into `LogicalOperator::And` (`:134-137`) and
   rejects any child that is not an atomic relation or a
   same-operator nesting (`collect_constraints`, `:117-126`),
   all-or-nothing. Mixed nesting (`And` inside `Or`) therefore
   lives only in the AST, not in the typed face — a documented
   design choice (the header says the recursive tree lives in
   AST), but it means `system_from_expression` is a *partial*
   projection, and callers must know which side of that line
   they are on. `system_to_expression` (`:157-177`) similarly
   canonicalises to left-nested binary folds, so AST shape is
   not preserved on round-trip, only constraint content and
   operator.
4. **Minor:** `child_is_constraint` (`:112-114`) is a one-line
   wrapper around `constraint_from_expression` used in three
   places; it adds a name, not a check.

### Proposal A — T-25 (new): validated constraint construction + total Relation tables

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `try_make_constraint`, no `try_relation_reverse` / `try_relation_negate`,
> no `kReverseTable` / `kNegateTable` (`grep` 0 hits in `src/` +
> `include/`). `make_constraint` still copies without validation
> (`src/inequalities/inequality.cpp:86-91`), `relation_reverse` and
> `relation_negate` still fall through to `return Relation::Equal;`
> (`:79`, `:89`), and `is_valid_constraint` guards are still repeated
> downstream (11 sites in `transformations.cpp`). The only change since
> baseline is a `default: return std::nullopt;` in
> `relation_from_expression` (`:49`, `98c082c7`). Priority/effort
> unchanged: P1 / M.

**Before** (`src/inequalities/inequality.cpp:86-91, 67, 79`):

```cpp
InequalityConstraint make_constraint(const Expression& lhs, Relation relation,
                                    const Expression& rhs) {
  InequalityConstraint constraint;          // no validation; null sides allowed
  constraint.lhs = lhs;  constraint.relation = relation;  constraint.rhs = rhs;
  return constraint;
}
Relation relation_reverse(Relation relation) {
  switch (relation) { /* ... */ }
  return Relation::Equal;                    // out-of-enum guess
}
```

**After** (sketch):

```cpp
// Additive: existing make_constraint kept as a precondition-guarded wrapper.
std::optional<InequalityConstraint> try_make_constraint(const Expression& lhs,
                                                        Relation relation,
                                                        const Expression& rhs);  // null side -> nullopt
constexpr std::array<std::array<Relation, 6>, 6> kReverseTable;   // indexed by Relation ordinal
constexpr std::array<std::array<Relation, 6>, 6> kNegateTable;
static_assert(kReverseTable.size() == 6 && kNegateTable.size() == 6);
std::optional<Relation> try_relation_reverse(Relation);            // table lookup; no guess default
std::optional<Relation> try_relation_negate(Relation);
```

**Short-term impact.** Internal callers (`transformations.cpp`,
`inequality_solve.cpp`) migrate to `try_make_constraint` and the
`try_*` relation functions, deleting the repeated
`is_valid_constraint` guards at rule entry; the legacy
`make_constraint` / `relation_reverse` / `relation_negate`
remain for the public face, now documented as total only on
valid enum values with the table as their single source.

**Long-term impact.** An invalid constraint becomes
unrepresentable at the construction site, and the reverse /
negate tables become exhaustive-testable (6 values, X-01)
instead of switch arms with a guess default.

**Alternatives considered.** (1) Make `make_constraint` return
`std::optional` directly — rejected: it is a published
`SYMMATH_API` face and the house rule is additive-only; the
`try_` form is the migration path. (2) A validating constructor
for `InequalityConstraint` — rejected: the struct is
aggregate-style and used with default initialisation throughout
the module; a factory is the least invasive invariant. (3)
Keep the `return Relation::Equal` defaults with a comment —
rejected: it is the same shape as `sign_name`'s honest `"?"`,
and the table removes the need for a default branch at all.

**Risk.** Low. The only behavioural surface is the legacy
wrappers, whose semantics on valid input are unchanged; the
migration is mechanical and grep-checkable.

**Priority / Effort:** P1 / M (additive factory is S; migrating
the ~15 internal call sites is the rest).

### No proposal for the remaining design (code-grounded)

The `optional`-returning conversions (`relation_from_expression`
`:34-51`, `constraint_from_expression` `:97-102`), the
all-or-nothing flattening in `collect_constraints`, and the
left-nested binary folding in `system_to_expression` are
sound as written and are *not* proposed for redesign.
Flattening only same-operator nesting and refusing mixed
nesting is honest (the recursive shape already has a single
owner — the AST `cond_and`/`cond_or` nodes — and duplicating
it in a typed tree would create a second truth, exactly what
the header's representation decision forbids). Round-trip
stability in constraint content (not AST shape) is the
correct invariant to test, and it is already implied by the
existing `child_is_constraint` / `collect_constraints` pair.
The `child_is_constraint` wrapper (`:112-114`) is a naming
indirection with one call pattern; removing it would be
cosmetic churn, not an architectural change, and no proposal
is made for it.

---

## 3. `src/inequalities/transformations.cpp` — 530 LOC

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, current 530 LOC, byte-
> identical to baseline — no commit since `0587f932` touches this file or
> its header):** concern 1 STILL OPEN — `combine_multiplicative` still
> publishes only strict `Positive` premises (`:236-238`), `power_even_exponent`
> still publishes only strict premises (`:418-422`), `absolute_value_expansion`
> `=`/`!=` still builds its outcome by hand with no conditions (`:523-525`
> after the `Sign::NonNegative` check at `:510`), and `scale_both_sides`
> still never sets `sign_basis` (`:141-181`); concern 2 STILL OPEN —
> `refused()` still takes `const char*` (`:28-37`) with 37 call sites
> (was ~35), `NotSupported` still used for unproven premises (`:223, 348,
> 400, 411, 434, 442`) and `InvalidArgument` for domain cases (`:158, 277,
> 295, 333, 382`); concern 3 STILL OPEN — `refused()` still echoes the
> input into `result` (`:30`) and `accepted()` still always sets `op = And`
> (`:49`), with three hand-built outcomes in `absolute_value_expansion`
> (`:489-491, 502-504, 523-525`); concern 4 STILL OPEN — `normalize_linear`
> still decides rationals by ℚ order (`:289-313`) and symbolic coefficients
> via `sign_of` with two hypothesis-scanning lambdas (`:319-330`), the
> dead `exponent < 0 && exponent > -1` guard still stands (`:382`) and
> `power_even_exponent`'s lower-end selection is still redundant
> (`:412-414`). The only prerequisite that landed is outside this file:
> `nonnegative()` / `PredicateKind::Nonnegative` in core (`a5096bcf`) —
> unused here. Proposals A (P-06) and B (E-02/E-01/E-03/S-02): STILL
> OPEN (markers below).

### What it does

`transformations.cpp` implements the eleven §3–§8
transformation rules as pure functions over
`InequalityConstraint` / `Assumptions`, each returning a
`RuleOutcome`: equivalent `InequalitySystem`, sufficient
conditions published as `Assumptions`, the canonical rule name,
and — for sign-dependent rules — a flip or preservation of
sense justified by `sign_of` or by a hypothesis. The rules are
`transitive_chain`, `add_both_sides`, the shared
`scale_both_sides` behind `multiply_both_sides` /
`divide_both_sides`, `combine_additive` /
`combine_multiplicative`, `normalize_linear`, `power_odd_exponent`
/ `power_even_exponent`, `reciprocal_transform`,
`exp_monotone` and `absolute_value_expansion`.

### Architectural concerns (with evidence)

1. **Sign premises are published incompletely — an accepted
   outcome can look unconditional when it is not.**
   `combine_multiplicative` (`transformations.cpp:234-239`)
   publishes a condition only when a smaller end is *strictly*
   `Positive`; a `NonNegative`-only end contributes nothing, so
   `conditions` can be empty (which the header defines as
   "unconditional") although the rule depended on `>= 0`. The
   same pattern recurs in `power_even_exponent` (`:415-422`).
   `absolute_value_expansion`'s `=`/`!=` case checks
   `sign_implies(..., NonNegative)` (`:510`) but builds its
   outcome manually (`:523-525`) and publishes no conditions
   at all. The root cause is a vocabulary gap the code itself
   documents (`:240-242, 413-414`): `Assumptions` has no
   `nonnegative(...)` predicate, so weak premises are silently
   dropped instead of being published. Meanwhile
   `normalize_linear` publishes conditions even for *discharged*
   (internally decided) signs (`:299-309, 336-341`) and
   `scale_both_sides` flips on `Sign::Negative` (`:153`)
   without ever setting `sign_basis` (stays `nullptr`), so the
   proof basis is recorded for one rule family and not the
   others.
2. **Refusals are strings and `FailureKind` is used loosely.**
   `refused()` (`:28-37`) takes a `const char*` reason; about
   thirty-five call sites pass literals. `NotSupported` is used
   for premises that are merely unproven — `sign_premise_missing`
   (`:223`), `multiplier_sign_unknown` (`:348`),
   `power_even_requires_nonnegative` (`:400, 411`),
   `reciprocal_sign_premise_missing` (`:434, 442`) — while
   `InvalidArgument` covers domain/degenerate cases that are
   not malformed input (`zero_multiplier_collapse` `:158`,
   `zero_divisor`, `coefficient_vanishes` `:277, 295, 333`,
   `exponent_not_odd` `:382`). The distinction E-01 draws
   (`NotProven` vs `NotSupported` vs `InvalidArgument`) is
   exactly what the current mapping erases.
3. **`RuleOutcome` is a dual-channel result with an echo.**
   On failure, `refused()` puts the *input* constraint into
   `result` (`:30`) with `failure`/`reason` set and `rule` /
   `sign_basis` left `nullptr`; on success `accepted()`
   (`:43-54`) always sets `op = And`. A failure outcome is
   therefore structurally indistinguishable from a
   one-constraint success except by checking `failure` — the
   T-05 publish-shape problem in miniature. Three of the
   `absolute_value_expansion` branches bypass the helpers
   entirely and hand-build outcomes (`:489-491, 502-504,
   523-525`), setting `rule` but no conditions or sign basis.
4. **The sign decision is made twice in `normalize_linear`.**
   The rational-coefficient path (`:289-313`) decides by
   canonical ℚ order, the symbolic path (`:314-348`) by
   `sign_of`, and hypothesis provenance is re-derived by two
   local lambdas scanning `hypotheses.items()` (`:319-330`),
   duplicating `sign_from_hypotheses`'s scan in `analysis.cpp`.
   Canonicalisation is also inconsistent: `simplify(...).try_rational()`
   folds the coefficient (`:282-287`) and the isolated RHS
   (`:366-368`) only when the result is rational, leaving the
   other forms unsimplified. Minor: `power_odd_exponent`'s guard
   `exponent < 0 && exponent > -1` (`:381`) is dead code for
   integers, and `power_even_exponent`'s lower-end selection
   (`:413-414`) tests `relation_is_strict` and then the same
   relations again.

### Proposal A — P-06 (new): publish sign premises, including weak ones

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `SignPremise`, no `premises` field on `RuleOutcome`, no
> `accepted_premised`, no `Origin` enum (`grep` 0 hits).
> `combine_multiplicative` still publishes only strict `Positive`
> premises (`src/inequalities/transformations.cpp:236-238`),
> `power_even_exponent` still only strict ones (`:418-422`), and
> `absolute_value_expansion` still builds its `=`/`!=` outcome by hand
> with no conditions (`:523-525`). The vocabulary prerequisite did land:
> `PredicateKind::Nonnegative` (`include/symmath/core/assumptions.hpp:51`)
> and the `nonnegative()` factory (`:271`, `a5096bcf`) — but
> `transformations.cpp` is byte-identical to baseline and still carries
> the stale comment claiming the predicate does not exist (`:231-233`).
> Priority/effort unchanged: P1 / M.

**Before** (`src/inequalities/transformations.cpp:234-239`):

```cpp
Assumptions conditions;
std::vector<Assumption> items;
if (sign_implies(small_first, Sign::Positive)) items.push_back(positive(both_up ? first.lhs : first.rhs));
if (sign_implies(small_second, Sign::Positive)) items.push_back(positive(both_up ? second.lhs : second.rhs));
if (!items.empty()) conditions = Assumptions(std::move(items));   // NonNegative-only -> empty = "unconditional"
return accepted(result, "multiplicative_combine", std::move(conditions));
```

**After** (sketch):

```cpp
// Append-only vocabulary in core/assumptions.hpp:
PredicateKind::NonNegative;  Assumption nonnegative(const Expression&);

// Every rule that depends on a sign decides through one gate (P-03/T-06):
struct SignPremise { Expression subject; Sign required; Sign established;
                     enum class Origin { Discharged, Hypothesis, Structural } origin; };
struct RuleOutcome { /* ... existing fields ... */
  std::vector<SignPremise> premises;   // additive; conditions derived from premises, not hand-built
};
RuleOutcome accepted_premised(..., std::vector<SignPremise>);  // builds conditions from premises
```

**Short-term impact.** `combine_multiplicative`,
`power_even_exponent` and `absolute_value_expansion` publish
`NonNegative` premises instead of dropping them; `scale_both_sides`
and `normalize_linear` record the same `SignPremise` (with
`Origin::Discharged` for internally decided signs, replacing the
ad-hoc `sign_basis` strings `"divisor_positivo"` /
`"sinal_estabelecido"` / `"sinal_via_hipotese"`).
`normalize_linear`'s two hypothesis-scanning lambdas are
deleted in favour of the gate's `Origin`.

**Long-term impact.** "Which premises made this flip valid, and
were they discharged or assumed?" becomes a field of the
result, not a prose comment; consumers (the REPL adapter) stop
re-interpreting `sign_basis` literals.

**Alternatives considered.** (1) Publish weak premises as
`positive(...)` — rejected: it strengthens the premise beyond
what was established (unsound publication). (2) Keep
`Assumptions` only and require strict premises — rejected:
that would refuse valid `NonNegative`-only multiplications
that the current code accepts. (3) Record premises only in a
`GateReport` without extending `Assumptions` — rejected:
the boundary contract of this module *is* `Assumptions`
(spec §objetivo final); a parallel channel would drift.

**Risk.** Medium: extending `PredicateKind` touches core, so
it must be append-only with a single `nonnegative()` factory
and golden tests; mitigated by deriving `conditions` from
`premises` in one place instead of building both by hand.

**Priority / Effort:** P1 / M.

### Proposal B — E-02 (reused) typed refusals + E-01 kinds + E-03/S-02 publish pipeline

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `TransformationRefusal`, no `kind_of`, no `transformation_refusal_name`
> (`grep` 0 hits). `refused()` still takes `const char*` (`:28-37`) with
> 37 literal call sites (was ~35), `FailureKind` is still chosen per call
> site (`NotSupported` for unproven premises at `:223, 348, 400, 411,
> 434, 442`; `InvalidArgument` for domain cases at `:158, 277, 295, 333,
> 382`), and the three hand-built outcomes in `absolute_value_expansion`
> (`:489-491, 502-504, 523-525`) still bypass `accepted()` / `refused()`.
> File byte-identical to baseline. Priority/effort unchanged: P1 / M.

**Before** (`src/inequalities/transformations.cpp:28-37, 153-169`):

```cpp
RuleOutcome refused(FailureKind failure, const char* reason, const InequalityConstraint& echo) {
  RuleOutcome outcome;  outcome.result.constraints.push_back(echo);  // failure looks like a result
  outcome.failure = failure;  outcome.reason = reason;  return outcome;
}
...
return refused(FailureKind::NotSupported, "sign_premise_missing", first);   // unproven != unimplemented
return refused(FailureKind::InvalidArgument, "zero_multiplier_collapse", constraint);  // domain != malformed
```

**After** (sketch):

```cpp
enum class TransformationRefusal { ConstraintInvalid, MiddleTermMismatch, ChainDirectionConflict,
  SignPremiseMissing, MultiplierSignUnknown, ZeroMultiplierCollapse, ZeroDivisor,
  CoefficientVanishes, ExponentNotOdd, /* ... one per literal today */ };
const char* transformation_refusal_name(TransformationRefusal);          // single literal table
FailureKind kind_of(TransformationRefusal);  // NotProven for premises, InvalidArgument for malformed, NotSupported only for unsupported families
RuleOutcome refused(TransformationRefusal, const InequalityConstraint& echo);  // reason = projection
// S-02: accepted() only from a verified candidate; absolute_value_expansion goes through the helpers
```

**Short-term impact.** All ~35 refusal sites become enum
values with one mapping table; tests assert kinds, so the
`NotProven`-vs-`NotSupported` distinction becomes
mutation-killable (X-03). The three hand-built outcomes in
`absolute_value_expansion` go through `accepted_premised` /
`refused`.

**Long-term impact.** This is the E-02 per-face pattern the
rest of the codebase is adopting; the module stops inventing
failure kinds at call sites (the failure class documented for
`factor.cpp` in the algebra analysis).

**Alternatives considered.** (1) Keep strings, assert them in
tests — rejected: brittle and undetectable under mutation
(X-03). (2) Encode the kind as a string prefix — rejected:
that is the current state with extra steps; `failure_matrix.hpp`
exists because strings drift. (3) Split `FailureKind` first
(E-01) without typed reasons — rejected as insufficient:
the kind would still be chosen per call site with no record
of *which* premise failed.

**Risk.** Low-to-medium: mechanical conversion, but the
`FailureKind` mapping must be reviewed site by site (premise
vs malformed vs unsupported); the mapping table makes that
review one page instead of thirty-five call sites.

**Priority / Effort:** P1 / M.

---

## 4. `src/inequalities/inequality_solve.cpp` — 1,087 LOC

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, current 1,087 LOC, +3/−3 vs
> baseline — only the `atom_bound` → `atom_relation_bound` rename, no
> behavioural commit):** concern 1 STILL OPEN — `collect_critical_boundaries`
> still returns `std::optional<const char*>` with an out-param (`:204-207`),
> helpers still return `std::optional<std::variant<…, const char*>>` (`:459,
> 534, 577`), `inequality_solve_impl` still a bare `variant` (`:613`),
> `failure_kind_for_reason` still maps 4 literals to `InvalidArgument`, 2 to
> `ResourceLimit`, everything else (incl. `critical_root_not_verified`,
> `critical_points_not_complete`) to `NotSupported` (`:814-829`), and
> `reduce_inequality_system` still invents `relation_not_an_atom` for an
> empty input list (`:1016-1019`); concern 2 STILL OPEN — `collect` still
> always returns `true` (`:296`), `expand(poly)` is still recomputed per
> candidate (`:283`), the Radicals re-run still discards the first attempt
> (`:308-309`, `:320`); concern 3 STILL OPEN — `CriticalBoundary` still
> has two independent bools (`:176-182`), dedup by `(sort_lo, sort_hi)` is
> still implemented twice (`:385-395` and `:685-698`), Sturm-leaf matching
> still uses an unrigorous `double` probe (`:357-359`) with `std::size_t(-1)`
> / `SIZE_MAX` sentinels (`:352-353, 360, 370`) and `rat_to_double_checked`
> still reports overflow via `const char**` (`:137-148`); concern 4 STILL
> OPEN — `intersect_intervals` still returns `nullopt` for both undecidable
> and proven-empty (`:944-995`), `reduce_inequality_system` still sets
> `empty_proven = true` when `next.empty()` (`:1058-1060`), and
> `atom_relation_bound` still returns `false` for `±∞` bounds (`:896`),
> so `flatten_pieces` still rejects full-line pieces; concern 5 PARTIALLY
> mitigated, still open — `ineq_collect_symbols` now delegates to
> `internal::free_symbols_of` (`:56-67`), but dedup is still a linear `==`
> scan, `ineq_mentions` still collects the whole vector (`:71-77`),
> `has_variable` still walks `args()` (`:538-545`), `expr_equal` still
> used (`:539, 547, 551, 884`), `numv_eval(…, 20)` still hardcoded (`:583,
> 864`) and the first `solve()` still uses default `SolveOptions()` (`:216`)
> with only `closed_form` changed on the re-run (`:310-313`); concern 6
> STILL OPEN — `rational_to_expr` still builds via `simplify(number/number)`
> (`:85-87`). Proposals A (E-02/E-03), B (T-26) and C (E-03/P-02): STILL
> OPEN (markers below).

### What it does

`inequality_solve.cpp` is the exact `Reduce` engine for
univariate polynomial/rational inequalities: `inequality_solve_impl`
parses the relation, routes `±∞` boundaries and variable-isolated
constants directly, builds `f = together(lhs − rhs)` without
simplifying (so discontinuities survive), collects critical
boundaries from the numerator and denominator by `solve()` with
substitution-proved rootness, a `Radicals` re-run, and Sturm
isolation for irrationals, then decides each open segment by
exact rational sampling derived from the certificates and
assembles runs, isolated roots, and a proven-empty verdict.
`reduce_inequality` projects the internal string refusal onto
`InequalityReductionResult`, and `reduce_inequality_system`
intersects per-relation solutions as `PieceInterval`s.

### Architectural concerns (with evidence)

1. **The internal boundary is a string `variant` plus
   out-params.** `collect_critical_boundaries` returns
   `std::optional<const char*>` and writes through
   `std::vector<CriticalBoundary>* out`
   (`inequality_solve.cpp:204-211`); the boundary/constant
   helpers return `std::optional<std::variant<InequalityReductionResult, const char*>>`
   (`:459, 534, 577`); `inequality_solve_impl` returns a bare
   `variant` (`:613`). A caller must distinguish three absence
   shapes (nullopt = "not this case", `const char*` = refusal,
   result = success with `empty_proven` possibly true). The
   file header (`:7-11`) admits this is verbatim adapter
   plumbing, and the public projection
   `failure_kind_for_reason` (`:814-827`) maps only four
   literals to `InvalidArgument`, two to `ResourceLimit`, and
   **everything else — including `critical_root_not_verified`
   and `critical_points_not_complete` — to `NotSupported`**
   (with `nullptr` also mapping to `NotSupported`, the
   anti-pattern E-02 names). `reduce_inequality_system`
   additionally invents `relation_not_an_atom` for an *empty*
   input list (`:1016-1018`), which is not an atom problem.
2. **Strategy retries discard their own record.** `collect_critical_boundaries`
   runs `solve()` once (`:213-215`), and if any candidate is
   unverified it clears `critical` and `algebraic_irrational`
   (`:320-321`) and re-runs with `ClosedFormPolicy::Radicals`,
   losing the first attempt entirely. `collect`'s return type
   is `bool` but it always returns `true` (`:296`), and
   `expand(poly)` is recomputed for every candidate inside
   `collect` (`:285`). The caller cannot tell which policy
   produced the boundaries or what was discarded.
3. **Critical boundaries are bools plus sentinel-index
   matching.** `CriticalBoundary` (`:176-182`) is
   `Rational sort_lo, sort_hi; Expression expr; bool point_exact;
   bool discontinuity` — two independent bools for what is
   really a location kind plus a discontinuity flag. Deduplication
   by `(sort_lo, sort_hi)` is implemented twice: once inside
   `collect_critical_boundaries` (`:385-395`) and again when
   merging numerator and denominator boundaries
   (`:685-698`), where the second loop additionally ORs the
   discontinuity flag. Matching Sturm leaves to radical
   expressions is done by a `double` probe from `n_evaluate`
   (`:357-359`) with no error bound — unlike the rigorous
   `numv_eval` used at `:583` and `:864` — and indexed with
   `std::size_t(-1)` sentinels and `SIZE_MAX` (`:352-353,
   360, 370`). `rat_to_double_checked` reports overflow through
   a `const char**` out-param (`:137-148`).
4. **Interval intersection conflates undecidable with
   proven-empty.** `intersect_intervals` (`:944-994`) returns
   `std::nullopt` both when `compare_piece_bounds` cannot
   decide (`:957, 975, 988`) and when the intersection is
   genuinely empty (`:990-992`). `reduce_inequality_system`
   then treats `next.empty()` as `empty_proven = true`
   (`:1057-1060`) — so if *every* pairwise intersection is
   undecidable (e.g. bounds within `numv_eval`'s error bound),
   the system claims a proven empty set. Separately,
   `atom_bound` returns `false` for `±∞` bounds (`:896`),
   so `flatten_pieces` (`:910-941`) rejects full-line pieces
   (`ineq_full_line_piece`) as unreadable; the
   `PieceBound.present = false` ray representation exists
   (`:841-843`) but is never produced by the parser, only by
   the initial `PieceInterval{}` (`:1024`).
5. **Symbol and identity helpers duplicate owners.**
   `ineq_collect_symbols` (`:56-67`) wraps the single-owner
   `internal::free_symbols_of` but then converts back to
   `Expression`s and dedups by linear `==` scan (O(n²));
   `ineq_mentions` (`:71-77`) collects the whole vector just
   to test membership; `has_variable` in
   `inequality_solve_constant_boundary` (`:537-545`) walks
   `args()` directly instead of using the free-symbol owner,
   and `expr_equal` is used for structural identity at
   `:539, 547, 551, 884` (cf. T-03). `numv_eval(diff, 20)`
   hardcodes its precision twice (`:583, 864`), and
   the first `solve()` call uses default `SolveOptions()`
   (`:216-217`) and the re-run only changes `closed_form`
   (`:310-313`), so a budget cut by the solver surfaces only
   as the string `inequality_roots_absent` (`:219`).
6. **Canonicalisation is a third path.** `rational_to_expr`
   (`:85-87`) builds via `simplify(number(num) / number(den))`
   instead of the `canon_rat_expr` used in `analysis.cpp` and
   `transformations.cpp`.

### Proposal A — E-02 (reused) typed `InequalityRefusal` + E-03 attempt shape (+ S-03, E-01)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `InequalityRefusal`, no `ReductionAttempt`, no `AttemptRecord`, no
> `kind_of` (`grep` 0 hits). `collect_critical_boundaries` still returns
> `std::optional<const char*>` with an out-param
> (`src/inequalities/inequality_solve.cpp:204-207`), the boundary helpers
> still return `std::optional<std::variant<…, const char*>>` (`:459, 534,
> 577`), `inequality_solve_impl` is still a bare `variant` (`:613`),
> `failure_kind_for_reason` still maps 4 literals to `InvalidArgument`,
> 2 to `ResourceLimit` and everything else to `NotSupported` (`:814-829`),
> and the Radicals re-run still clears `critical` /
> `algebraic_irrational` (`:308-309`) instead of recording an attempt.
> Priority/effort unchanged: P1 / M.

**Before** (`src/inequalities/inequality_solve.cpp:204-211, 814-827`):

```cpp
std::optional<const char*> collect_critical_boundaries(const Expression& poly,
                                                       const Expression& variable,
                                                       std::vector<CriticalBoundary>* out);  // out-param + string

FailureKind failure_kind_for_reason(const char* reason) {
  if (reason == nullptr) return FailureKind::NotSupported;
  if (/* 4 literals */) return FailureKind::InvalidArgument;
  if (/* 2 literals */) return FailureKind::ResourceLimit;
  return FailureKind::NotSupported;   // critical_root_not_verified, critical_points_not_complete, ...
}
```

**After** (sketch):

```cpp
enum class InequalityRefusal { RelationNotAnAtom, RelationIsEquationUseSolve, RelationNeqUnsupported,
  NonPolynomialInequality, CriticalRootNotVerified, CriticalPointsNotComplete,
  CriticalIsolationOverBudget, CriticalIsolMatchAmbiguous, SampleSignNotDecidable, /* ... */ };
const char* inequality_refusal_name(InequalityRefusal);   // single literal table (public reason = projection)
struct ReductionAttempt {          // E-03: replaces variant<result, const char*> + out-params
  std::optional<InequalityReductionResult> value;   // present iff no refusal
  InequalityRefusal refusal;                   // meaningful iff !value
  std::vector<AttemptRecord> strategies;       // S-03: default solve, Radicals re-run, isolation
};
ReductionAttempt collect_critical_boundaries(const Expression& poly, const Expression& variable);
FailureKind kind_of(InequalityRefusal);  // BudgetExhausted / NotProven / InvalidArgument / NotSupported
```

**Short-term impact.** The `variant` helpers and the `out*`
parameter disappear; `reduce_inequality` becomes a projection
from `InequalityRefusal` (kind + name), and the Radicals
re-run records its predecessor attempt instead of clearing it
(`:320-321` becomes an `AttemptRecord` append). `hoist
expand(poly)` out of the candidate loop.

**Long-term impact.** Refusal kinds become assertable, so a
test can distinguish "not verified" (`NotProven`) from "not
polynomial" (`NotSupported`) from "budget cut"
(`BudgetExhausted`) — the distinction the current catch-all
erases. This is the E-02/E-03 pattern the other modules are
adopting, applied to the module's own public face.

**Alternatives considered.** (1) Keep strings and extend
`failure_kind_for_reason` — rejected: the mapping table would
grow to ~30 entries and still be a string switch; E-02's
point is that the *internal* channel should never be a
string. (2) Return `Error` from the public face — rejected:
the public result struct is published and additive-only;
the typed enum lives internally and projects onto it.
(3) Fix only the catch-all (map two literals to new kinds) —
rejected: it leaves the `variant`/`out*` plumbing and the
discarded retry state intact.

**Risk.** Medium: ~10 internal return sites change shape and
every literal needs a kind decision (premise vs budget vs
malformed); mitigated by the single `kind_of` table and by
keeping the public `reason` strings byte-identical (REPL
corpus stability).

**Priority / Effort:** P1 / M.

### Proposal B — T-26 (new): `RootCertificate` / certified critical boundary

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `RootCertificate`, no `Location` variant, no `RationalInterval` / `merge_boundaries`
> (`grep` 0 hits). `CriticalBoundary` still has the two independent bools
> (`src/inequalities/inequality_solve.cpp:176-182`), dedup by
> `(sort_lo, sort_hi)` is still implemented twice (`:385-395` and
> `:685-698`), Sturm-leaf matching still uses an unrigorous `double` probe
> (`:357-359`) with `std::size_t(-1)` / `SIZE_MAX` sentinels (`:352-353,
> 360, 370`), and `rational_to_expr` still builds via
> `simplify(number/number)` (`:85-87`). Adjacent only: the new interval
> layer in `analysis.cpp` has its own `IntervalBoundary` (`:1095-1099`,
> `lo == hi` = exact) — a parallel certificate, not this proposal.
> Priority/effort unchanged: P1 / M.

**Before** (`src/inequalities/inequality_solve.cpp:176-182, 352-378`):

```cpp
struct CriticalBoundary {
  Rational sort_lo;  Rational sort_hi;  Expression expr;
  bool point_exact = false;  bool discontinuity = false;
};
...
std::vector<size_t> leaf_user(open_leaves.size(), std::size_t(-1));   // sentinel indices
...
const double probe = approximated.numeric_payload();                  // n_evaluate: no error bound
for (size_t j = 0; j < open_leaves.size(); j++) { /* interval containment by double */ }
if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) return "...";
```

**After** (sketch):

```cpp
using Location = std::variant<Rational, RationalInterval>;  // Exact vs Isolated, not a bool
struct RootCertificate {
  Location location;              // Exact(r) or Interval(lo, hi) with lo < hi
  Expression published;           // rational via canon_rat_expr, or radical from the solver
  bool discontinuity;             // denominator root: divides the axis, never a solution
  GateReport proof;               // T-06: rootness + isolation gates that closed
};
std::vector<RootCertificate> merge_boundaries(num, den);   // one DistinctSet<CanonicalKey> (T-03)
std::optional<RootCertificate> match_leaf(const Expression& radical,
                                          const IsolatedRealRoot& leaf);  // numv_eval with error bound
```

**Short-term impact.** The two dedup loops (`:385-395`,
`:685-698`) become one `DistinctSet` merge; `point_exact`
stops being a guessable bool (an `Interval` location cannot
be mistaken for a point); matching uses `numv_eval`'s error
bound like the rest of the file, so a close pair of roots
yields a named refusal instead of a possibly wrong pairing
by unrigorous `double`. `rational_to_expr` becomes
`canon_rat_expr` (C-01).

**Long-term impact.** A boundary is a certificate, not a
record: sampling, run-merging and discontinuity handling all
read `location` / `discontinuity` / `proof` instead of
re-deriving position from `sort_lo`/`sort_hi` and bools. This
is the inequalities module's version of the root-certificate
idea behind T-01.

**Alternatives considered.** (1) Keep `CriticalBoundary` and
add comments on the bools — rejected: the bools are the
representation that let two dedup loops disagree about
merging. (2) Match by sorting both lists by `double` probe —
rejected: ordering by an unbounded approximation is the
current ambiguity source; interval containment with an
error bound is the certified version. (3) Reuse `ClosedFormRoot`
(T-01) directly — rejected: a root *form* does not carry an
isolation interval or a discontinuity flag; the certificate
needs both.

**Risk.** Medium: the matching change can turn previously
accepted (but mis-paired) inputs into refusals — that is the
point, and it must be covered by the X-02 inequalities row
(critical-root cases) before landing.

**Priority / Effort:** P1 / M.

### Proposal C — E-03 (reused) tri-state interval intersection + P-02 proven emptiness

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** — no
> `IntersectionOutcome`, no `Intersection` struct, no `GateId`
> (`grep` 0 hits). `intersect_intervals` still returns
> `std::optional<PieceInterval>` and returns `std::nullopt` for both
> undecidable boundaries (`src/inequalities/inequality_solve.cpp:949,
> 962, 974`) and proven-empty intersections (`:975, 977`),
> `reduce_inequality_system` still sets `empty_proven = true` whenever
> `next.empty()` (`:1058-1060`), and `atom_relation_bound` still returns
> `false` for `±∞` bounds (`:896`), so `flatten_pieces` still rejects
> full-line pieces. Priority/effort unchanged: P0 / M.

**Before** (`src/inequalities/inequality_solve.cpp:944-994, 1057-1060`):

```cpp
std::optional<PieceInterval> intersect_intervals(const PieceInterval& a, const PieceInterval& b) {
  ...
  if (!cmp) return std::nullopt;          // undecidable
  ...
  if (*cmp > 0) return std::nullopt;      // proven empty  -- same shape as undecidable
}
...
if (next.empty()) { result.empty_proven = true; return result; }   // undecidable -> "proven empty"
```

**After** (sketch):

```cpp
enum class IntersectionOutcome { Intersected, ProvenEmpty, Undecidable };
struct Intersection { IntersectionOutcome outcome; PieceInterval interval; GateId undecidable_gate; };
Intersection intersect_intervals(const PieceInterval& a, const PieceInterval& b);  // never nullopt
// flatten_pieces: ±∞ bounds produce PieceBound{present=false} (ray), not failure;
// reduce_inequality_system: empty_proven only when every outcome is ProvenEmpty
// (P-02: completeness from a constructive partition, not from an empty accumulator).
```

**Short-term impact.** The false-`empty_proven` path is
unrepresentable: undecidable intersections propagate as
`Undecidable` and become a named refusal, while genuinely
empty intersections still prove emptiness. Full-line pieces
parse as rays, so intersecting with a whole-line solution
works instead of refusing with
`inequality_intersection_unreadable`.

**Long-term impact.** `empty_proven` becomes a claim the
result can justify from its own outcomes, matching the
header's promise ("prova de conjunto vazio pela partição
completa") and the P-02 completeness discipline elsewhere.

**Alternatives considered.** (1) Keep `optional` and have
`reduce_inequality_system` re-check whether any
`compare_piece_bounds` call failed — rejected: that
information is lost inside `intersect_intervals`; the
tri-state must be born there. (2) Treat undecidable as
empty (current behaviour) with a comment — rejected: it
publishes a proof of emptiness that was never proved.
(3) Treat undecidable as "keep the piece" — rejected:
that publishes solutions that were not shown to satisfy
the relation.

**Risk.** Low-to-medium: behaviour changes only on inputs
that today produce a possibly false `empty_proven` or an
unreadable-piece refusal; both are covered by adding
property tests over random interval pairs (X-01) asserting
`empty_proven` implies a `ProvenEmpty` outcome in the trace.

**Priority / Effort:** P0 / M (correctness of a published
proof claim).

---

## Verification

- Files found (`find src/inequalities -type f | sort`): **4**,
  2,707 LOC; every file read completely (200-line chunks).
- New proposals registered here and in
  `docs/architecture/trackers/src-inequalities.md`: **T-24,
  T-25, T-26, P-06**. All other IDs are reused.
- No production or test code was modified; only
  `docs/architecture/modules/inequalities.md` and
  `docs/architecture/trackers/src-inequalities.md` were
  written, and pre-existing modifications were preserved.
- **Revalidação 28/dez/2026 (HEAD `bb67dd42`, v2, 0.5.0):** 8 proposals
  revalidated — 0 IMPLEMENTED, 8 STILL OPEN, 0 SUPERSEDED/OBSOLETE;
  20 per-file concerns + 5 cross-cutting findings rechecked (2 sub-defects
  fixed behaviourally: §1.1 `combine_product`, §1.2 denominator parity,
  both in `2308862f`). Status markers are appended in the header, under
  each `## N.` heading and under each Proposal heading; the original
  analysis above is unchanged apart from the refreshed inventory/LOC
  counts at the top.
