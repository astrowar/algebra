# Critical review — module `internal` (`src/internal/`)

> **Only output of this review:** this file. Documentation only. No
> production/test code and no existing `docs/architecture/` file was
> modified. Method: `docs/critical-analysis/PROMPT.md` read first and
> followed as written (evidence, before/after, impacts, alternatives,
> no claim without `file:line`, checkbox discipline).

## 0. Scope, method, and honest limits

- **First action:** `git status --short` — at review start the tree had
  **no modified tracked files**, only four untracked entries:
  `coverage-asan/`, `docs/critical-analysis/reviews/`,
  `tools/mutation/repl_results_adapter_ops.json`,
  `tools/mutation/repl_results_catalog.json`. All preserved; none
  touched. This matters: see problem **F-27** (the module doc and
  tracker both claim pre-existing modifications to
  `src/internal/node_build.cpp` / `src/internal/poly_canon.cpp` and
  "26 other files" that do not exist in the tree at review time).
- **Inventory re-derived:** `find src/internal -type f | sort` = **64
  files**, `wc -l` = **10,180 LOC** — the module doc's headline
  numbers are correct.
- **Files read:** all 64 files in `src/internal/` were read in full
  (chunked for files over 200 lines: `ast_args.cpp`, `poly_canon.cpp`,
  `poly_canon.hpp`, `rat_detail.cpp`, `special_values.cpp`,
  `rat_z.cpp`, `trig_identities.cpp`, `walk.cpp`, `text.cpp`,
  `dense_rat_poly.cpp`, `conditional_rules.cpp`). Every `file:line`
  citation below was re-checked against the code I read.
- **Cross-checks:** `docs/architecture/ADDENDUM_PER_FILE.md` (ID
  collision table, lines 21–65), `docs/architecture/TYPES_AND_STATES.md`
  (T-/S-/C-/P- definitions), `docs/architecture/ERROR_TAXONOMY.md`
  (E-01/E-02/E-03), `docs/architecture/TEST_STRATEGY.md` (X-01–X-04),
  and the proposal registries of the other module docs
  (`algebra`, `engine`, `inequalities`, `numeric`, `linalg`) **at
  registry/grep level only** — I did not read those module docs in
  full, so duplication/conflict findings below cite registry lines and
  section headings, not full-text paraphrase.
- **Not read, and therefore not asserted by me:** `src/algebra/polynomial.cpp`
  (the `KFrac` consumer of `poly_divrem_dense` — only the header's own
  claim in `src/internal/poly_divrem.hpp:1-13` was available),
  `limit_detail.cpp` (the `exp(u)` extension of `provably_positive_core`
  is asserted in `src/internal/positivity.hpp:12-14` itself, which I
  read), any test file except `tests/core_stack_budget_test.cpp:44`
  (found by grep), and `include/symmath/core/*` beyond the `FnKind`
  enum at `include/symmath/core/expression.hpp:114-164`.
- **Verdict vocabulary** (per `PROMPT.md`): `ACCEPT` (proposal, or a
  no-proposal justification, is correct and evidence-backed),
  `ACCEPT-WITH-CHANGES` (sound core, but a cited line, a sketch, a
  shape, or an impact is wrong and must be fixed before implementation),
  `REJECT` (do not implement as sketched), `NEEDS-TEST-FIRST`
  (the equivalence the proposal relies on is unproven; pin behaviour
  before restructuring).

## 1. Registry verdicts — the nine "new" IDs

The module doc's registry (`docs/architecture/modules/internal.md:24-34`)
claims the new IDs "continue the global numbering past every ID already
used by `core` / `solver` / `calculus`". **That premise is false.**
`ADDENDUM_PER_FILE.md:26-34, 45, 52, 57, 63` shows eight of the nine
already minted by `algebra` (and, for C-07/S-09/P-05/X-07, also by
`engine`):

| ID | Internal meaning | Collides with | Verdict |
|---|---|---|---|
| T-18 | `CanonOutcome`/`CanonResult<T>` (`internal.md:26`) | `algebra.md:33` `PowerMergePolicy`; also `engine.md:27` `StopRecord` | **REJECT as numbered** — renumber; substance is `ACCEPT-WITH-CHANGES` at §35 (§1.1) |
| T-19 | `AtomRegistry` replacing global `AtomInterner` (`internal.md:27`) | `algebra.md:34` `RationalFunction` | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §3 |
| T-20 | Single `GaussianRational` (`internal.md:28`) | `algebra.md:35` `Factorization` | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §§20–22 |
| T-21 | `RealSignVerdict` (`internal.md:29`) | `algebra.md:36` `FieldElement<F>` | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §§1–2 |
| C-07 | Kind-dispatch visitor/table (`internal.md:30`) | `algebra.md:39` `AlgebraHead` table; `engine.md:30` engine dispatch table; reused as pattern in `inequalities.md:49`, `numeric.md:264` | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §4; merge the *pattern* only (U-I4) |
| S-09 | `CanonBudget` lease / sub-allocation (`internal.md:31`) | `algebra.md:41` `BudgetLedger`; `engine.md:29` single iteration core | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §35; pick one budget discipline globally (U-I3) |
| P-05 | `PolynomialZeroVerdict`/`EqualityVerdict` (`internal.md:32`) | `algebra.md:43` `ParityProof`; `engine.md:31` `RewriteProof`/`AppliedRule` | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §§43/60, but §42 stretches it to a `GaussVerdict` it does not cover |
| E-06 | `CanonRefusal` enum (`internal.md:33`) | — `ADDENDUM_PER_FILE.md:59` lists it only under `internal` | **ACCEPT-WITH-CHANGES** — the only unique new ID; keep, but its sketch in §35 is a bare `enum` inside a non-exclusive `CanonResult` (see F-20) |
| X-07 | Dispatch/table completeness property tests (`internal.md:34`) | `algebra.md:44` algebra oracle matrix; `engine.md:32` engine property matrix | **REJECT as numbered** — renumber; substance `ACCEPT-WITH-CHANGES` at §§17/33 |

**Reused-ID audit (phantom reuse).** The "Reused IDs" list at
`internal.md:38-39` and the verification block at `internal.md:1600-1602`
claim 24 reused IDs. Nine of them — **S-01, C-02, P-02, P-03, E-05,
X-02, X-03, X-04, T-07** — appear **nowhere except those two list
lines** (grep of `internal.md`): no per-file section proposes them.
The list overstates reuse; the unifier should not count them as
internal proposals. Two further "reuses" are mislabelled:

- **T-10 at §§63–64** (`internal.md:1556, 1580`): `TYPES_AND_STATES.md:216-230`
  defines T-10 as branded expression types (`VerifiedExpression`,
  `MatrixIndex`). The internal proposal — `linear_index` returning
  owning `Expression` handles instead of `std::vector<const Node*>` —
  is a lifetime/handle proposal, not a branding proposal. Re-tag it
  (see §63/§64 verdicts).
- **S-02 at §45** (`internal.md:1207`): `TYPES_AND_STATES.md:281-288`
  defines S-02 as the publish pipeline `Propose → Verify → Publish/Refuse`.
  The §45 proposal is a budget-lease + `Assumptions` plumbing change;
  nothing in `simplify_candidate.cpp` is a publish pipeline. Mislabel.

## 2. Per-proposal verdicts (§1–§64)

Counts: **ACCEPT 23 · ACCEPT-WITH-CHANGES 38 · NEEDS-TEST-FIRST 3 · REJECT 0**
at section level. The single REJECT-level substance is the
`AtomKeyScheme` interface in §43 (see §2.43) and the eight
renumberings in §1 (substance mostly `ACCEPT-WITH-CHANGES`).

| § | File | Primary ID(s) | Verdict | Decisive evidence / correction |
|---|---|---|---|---|
| 1 | `ast_args.cpp` | T-21, C-07 | ACCEPT-WITH-CHANGES | `finite_real_sign` starts `:153` (not the `Add` case at `:242` — that is the Calculus `Count` break; `Add` returns `nullopt` before line 201). `extended_product_value` two-call protocol at `:308` is correct. Sketch's `RealSignVerdict { Kind }` cannot say *why* `Unknown` — contradicts the doc's own rejection of a bare sign enum. |
| 2 | `ast_args.hpp` | T-21 | ACCEPT-WITH-CHANGES | Precondition note at `:62-68` correct; `ast_arg_at` at `:30-35` correct. Deprecated-forwarding-wrapper has no deprecation mechanism in this codebase — state that, don't imply one. |
| 3 | `atom_intern.hpp` | T-19 | ACCEPT-WITH-CHANGES | `AtomInterner::global()` is `poly_canon.cpp:1769-1772`, not `:1784-1788` (that range is `intern()`). Single-thread contract is `atom_intern.hpp:20-28`, not `:30-38`. `key_of` reject at `poly_canon.cpp:1807-1808` correct. False claim: "second interner would silently change `MonoKey` order" — `atom_less` compares key *content* (`poly_canon.cpp:1816-1819`), independent of IDs. |
| 4 | `binders.hpp` | C-07 | ACCEPT-WITH-CHANGES | `calculus_binder` `:21-138` correct; Sum/Product read at `:95-107`, not `:100-116`. `binder_free_slots` `{1,2}` is at `:154`, not `:159`. The two copies are **not interchangeable**: `ast_args.cpp:355` encodes `{1,1,1,2}` as (child, subslot) pairs, `binders.hpp:154` returns subslots of `arg1` — reconcile before "delete the copy". |
| 5 | `canon_flat_map.hpp` | S-04, X-07 | ACCEPT-WITH-CHANGES | `raw()` is `:372` (mutable) / `:377` (const), not `:352-359`. `at()` is `:292-296` / `:303-307`, not `:288-307`. `operator[]` `:273-278` correct. Wrong evidence: " `poly_canon.cpp:1107-1108` relies on `at()` abort" — `:1107` calls `division_step`; the `at()` call is `division_step` at `poly_canon.cpp:1086`. Concern stands; the named call site does not. |
| 6 | `complex_rules.cpp` | T-20, C-07 | ACCEPT-WITH-CHANGES | `.args()` bypass is at `:129` and `:132`, not `:161`/`:165` (`:161` is a `break`). `factors.size() == 2` identity return is `:131`, not `:168`. Two-factor `gauss_of` case is `:120-125`; the doc attributes the special case to `:131-136`. Two `Q(i)` arithmetics are real (`gauss_rat.hpp` header vs `gauss_detail.hpp:1-4` both claim sole ownership). |
| 7 | `complex_rules.hpp` | — (no proposal) | **ACCEPT** | Declaration-only; justification (change belongs at §6) is correct and code-grounded. |
| 8 | `conditional_rules.cpp` | T-06, E-02 | ACCEPT-WITH-CHANGES | `bounded_by` `:28-38` and `log_factor` `:73-91` correct. `inverse_composition_rule` loop/break is at `:187-195`, not `:189` alone. Overstated: the `default:` at `:239` is **not** "proof forgery" — the empty `case` arms (`:214-238`) are explicit fallthrough to a function that itself checks outer/inner kind and `bounded_by` and returns `nullopt` otherwise (DEC-04=B, `:239`). Re-frame as explicit dispatch, not a defect of the default branch. The `GateReport` sketch also changes a `std::optional` API into a report without stating which callers consume it. |
| 9 | `conditional_rules.hpp` | — (no proposal) | **ACCEPT** | Signatures carry `Assumptions`/`std::optional`; dispatcher body is §8's. Correct. |
| 10 | `dense_rat_poly.cpp` | T-04, P-05 | ACCEPT-WITH-CHANGES | `ruffini_deflate` `:57-63` and `poly_div` `:222-238` correct. `RootScanResult` fields are `dense_rat_poly.hpp:61-67` (`:59-68` range includes the struct line, acceptable). Misattributed: the header does **not** claim the gcd loop lives in `poly_divrem.hpp` — `dense_rat_poly.hpp:1-12` lists `poly_gcd_monic` and `poly_div` as separate entries; only `poly_div` uses the shared loop. `fits_long_long` abort is at `:84` (doc says `:84-90`, which is the `A0 == 0` branch). `ruffini_deflate` precondition is unguarded — correct, and `scan_rational_roots` guards via `horner` before calling at `:121`. |
| 11 | `dense_rat_poly.hpp` | T-04 | ACCEPT-WITH-CHANGES | `Dense` alias and `RootScanResult` bools correct. `Polynomial` sketch's `deflate() -> CanonResult` presupposes the collided T-18/E-06 — sequence it after renumbering, don't present it as independently implementable. |
| 12 | `embedded_eh_shim.cpp` | — (no proposal) | **ACCEPT** | Full file read; single `extern "C"` symbol, `nullptr`/`-1` at `:20-24`. Justification sound. |
| 13 | `exp_rules.cpp` | T-03 | **NEEDS-TEST-FIRST** | O(n²) fusion `:44-82` and budget-only-in-`collect_exp_term` (`:26`) are real. But `DistinctSet<ExpTerm>` keyed by `CanonicalKey` must first be proven equivalent to the current `expr_equal` element-wise comparison on sorted factors — `TYPES_AND_STATES.md:74-93` defines `DistinctSet` over a `CanonicalKey` that does not exist for `ExpTerm` yet. Pin fusion equivalence by property test before restructuring. |
| 14 | `exp_rules.hpp` | — (no proposal) | **ACCEPT** | Signatures carry `CanonBudget&`/`Assumptions`. Correct. |
| 15 | `flat_hash_map.cpp` | — (no proposal) | **ACCEPT** | `insert` `:36-49` and `find` `:21-29` correct; the empty-table growth-before-probe ordering is indeed handled by statement order. No-proposal justification is code-grounded. |
| 16 | `flat_hash_map.hpp` | — (no proposal) | **ACCEPT** | Append-only/no-iteration contract at `:8-16` is deliberate. Correct. |
| 17 | `fn_catalog.cpp` | T-08 | ACCEPT-WITH-CHANGES | `kTable` is `:21-54` (21 rows), not `:22-57`. **Sketch is non-compilable as written:** `static_assert(kFnCatalog.size() == kFnKindCount)` — the `FnKind` enum has 31 values including `None` (`expression.hpp:114-164`); the table deliberately omits `Gamma`, `Abs`, `Floor`, `Sign`, `BigO`, `Binomial`, `HarmonicNumber`, `PolyGamma`. Define the asserted count as "catalogued kinds" or add the missing rows — the doc does neither. |
| 18 | `fn_catalog.hpp` | T-08 | ACCEPT-WITH-CHANGES | `FnSpec` is `:77-92`, not `:89-106`. The `has_primitive`/`prim_target` invariant concern is real (sentinel `FnKind::None` / `prim_target == kind` self-reference), but "keep `FnSpec` + add a validation function" has no stated caller — X-07 test or compile-time check, pick one. |
| 19 | `free_symbols.hpp` | C-07, X-01 | ACCEPT-WITH-CHANGES | `id_in` `:20-24`, switch `:29-140`, binder second phase `:142-159` all correct. The two-phase binder handling is already delegated to `binders.hpp` — a C-07 "dispatch table" here would re-litigate §4. Restrict to the `BoundSet`/`id_in` fix and keep the phase split; the "single dispatch pattern for all internal walkers" claim is over-broad. |
| 20 | `gauss_detail.cpp` | T-20 | ACCEPT-WITH-CHANGES | `gauss_pow` `:87-93` never returns `nullopt` — correct. `gauss_inv` `:69-80` double-checks infallible `canon_rat_div` results after the zero check — correct. `gauss_mul` is `:49-60` (doc §6 cites it correctly in one place). |
| 21 | `gauss_detail.hpp` | T-20 | ACCEPT-WITH-CHANGES | Public mutable `Gauss` fields `:31-34` correct. Private-fields sketch needs a construction-site audit (`Gauss{...}` aggregate literals at `gauss_detail.cpp:28-60`); the doc's "no caller change except construction" understates that. |
| 22 | `gauss_rat.hpp` | T-20 | ACCEPT-WITH-CHANGES | Magic `depth >= 8` at `:45`, `expr.args()` at `:35` correct. `gauss_of` handles `Add`/`Mul` but not `Pow` — correct. The claim "depth cap only in `gauss_rat`" is verified: `gauss_detail.cpp` has no depth parameter. `GaussRat` is `std::pair` at `:13` (doc's "pair type cannot express genuine Gaussian" — true, but `gauss_real_if_collapse` in `gauss_detail.cpp:16-20` already expresses it; the proposal should reuse that, not invent a third notion). |
| 23 | `hold_scope.hpp` | — (no proposal) | **ACCEPT** | Whole file read (26 lines); `Inactive` fallthrough to `false` at `:24` is the documented contract. Justification sound. |
| 24 | `input_guards.cpp` | E-02, S-04 | ACCEPT-WITH-CHANGES | `require_*` reject at `:40-51`, `hi < lo` sentinel at `:24-34` correct. `try_non_null`/`try_symbol` returning `CanonResult` presupposes the collided T-18; S-04 (`TYPES_AND_STATES.md:297-307`) is a deserializer boundary, not a general input-guard type. Pick the shape after renumbering; do not present S-04 as the existing home for this. |
| 25 | `input_guards.hpp` | — (no proposal) | **ACCEPT** | Declarations match §24's bodies. Correct. |
| 26 | `iterate.hpp` | E-03, T-03 | **NEEDS-TEST-FIRST** | `seen` linear scan at `:74-79` and check order (header `:1-20`) correct. `DistinctSet<Expression>` for cycle history must first be proven to use exactly `operator==` semantics — if `CanonicalKey` normalizes anything, cycle detection changes observable behaviour. The E-03 shape itself matches `ERROR_TAXONOMY.md:110-124` (`AttemptResult<T>` + `GateReport` + `FailureKind`), so the shape is fine; the key equivalence is unproven. |
| 27 | `linear_form.cpp` | T-12 | ACCEPT-WITH-CHANGES | Magic `depth > 32` at `:36`, `Mul` convolution `:70-90` correct. "Returns typed refusal for degree-overflow vs depth-overflow" changes an anonymous-namespace helper — fine — but the doc's short-term ("one named constant, same behaviour") contradicts the before/after (which adds a refusal channel). Pick one. |
| 28 | `linear_form.hpp` | — (no proposal) | **ACCEPT** | Null-means-absent at `:27-33` is explicitly tied to SOLV-001 in the header; justification is code-grounded. |
| 29 | `node_build.cpp` | S-04 | ACCEPT-WITH-CHANGES | `push_operand` `:54-70` (depth update `:66-69`), `note_child_depth` `:76-79`, `rebuild_node` depth reset `:103-108`, `operand_at_depth_ceiling` `:48-51` all correct. `NodeBuilder` returning `CanonResult<NodePtr, BuildRefusal>` presupposes the collided T-18 and is a large surface change; the doc's "short-term: builder used by deserialization first" is the right sequencing but is stated as a risk note, not as the plan. Promote it. |
| 30 | `node_build.hpp` | S-04 | ACCEPT-WITH-CHANGES | `note_child_depth` declaration at `:27` (doc's `:22-24` is the comment). Same T-18 dependency and sequencing as §29; do not implement the header change independently of §29. |
| 31 | `nonzero_canon.cpp` | T-18, E-06 | ACCEPT-WITH-CHANGES | `exact_rational_exponent` `:19-22` calls unbounded `full_simplify` — correct. `nonzero_item` `:62-67` bypass — correct. `kPeelDepthLimit` is `nonzero_canon.hpp:29` — correct. Proposal's `CanonResult<Rational, CanonRefusal>` again presupposes the renumbered T-18/E-06. |
| 32 | `nonzero_canon.hpp` | — (no proposal) | **ACCEPT** | Constant + declarations state the contract; esp32 mirror is documented at `:16-18`. Correct. |
| 33 | `notable_angles.cpp` | X-07 | ACCEPT-WITH-CHANGES | `mark_hit` `:47-52`, `inverse_mag_row` `:168-172` correct. The X-07 property test must go through consumers (`pi_special_value_rule` / `inverse_value_rule` in `trig_identities.cpp`), not the tables alone — the doc says this in one clause but its "Before" frames it as table completeness only. State the consumer path as the test entry point. |
| 34 | `notable_angles.hpp` | — (no proposal) | **ACCEPT** | Data-only boundary. Correct. |
| 35 | `poly_canon.cpp` | T-18, E-06, S-09, T-19 | ACCEPT-WITH-CHANGES | Core concern is real: `canon_polynomial` signature at `:663-665` (doc's `:660-672` spans the doc comment), depth cap `:256`, exponent caps `:517`/`:525`, `x^0` `Nonzero` guard `:621-623` all correct. **Errors:** private `rat_*` are `:50-~105` (doc's `:49-97` truncates `rat_pow_integer`); `canon_rat_functions_equal` is `:1672-1681`, not `:1693-1703` (that is `operator<` on `MonoKey`); `division_step`'s `.at()` is `:1086`. **Overstated:** `canon_poly_div`'s `guard = budget.limit + 1` (`:1105`) ignores `used`, but each step that does work spends via `canon_poly_mul` inside `division_step` (`:1089`) and breaks on failure — "can run past the caller's remaining budget" is not demonstrated. And the `CanonResult { std::optional<T> value; CanonRefusal refusal; }` sketch permits both-present/both-absent states — use a variant. |
| 36 | `poly_canon.hpp` | T-18, S-09, T-12 | ACCEPT-WITH-CHANGES | `CanonBudget` is `:61-69` (doc's `:62-72` includes the following comment); `limit = 4096` at `:62` correct. `CanonRatForm` `:298-301` correct. `#include <map>` at `:21` is indeed unused (no `std::map` in the header) — correct. Lease design must address `atom_memo` (`:53-59, 68`): a lease that shares the memo's `Expression` anchors changes lifetime accounting the doc never mentions. |
| 37 | `poly_divrem.hpp` | S-09 | ACCEPT-WITH-CHANGES | Signature at `:43-46` correct. Misleading premise: `poly_canon`'s `canon_poly_div` (`poly_canon.cpp:1099-1110`) does **not** use `poly_divrem_dense` — it is a separate `division_step` algorithm. A `std::function<bool()> spend` callback threaded through a header-only template for two callers is disproportionate; the `deg(a) < deg(b)` convention is already documented at `:10-12` of this header. Prefer a documented caller-side check. |
| 38 | `positivity.hpp` | T-21 | ACCEPT-WITH-CHANGES | `Pow` case `:52-56` correct. **Flawed concern:** "does not check the `Nonzero` hypothesis `poly_canon.cpp:623` requires for `x^0`" — if the base is *provably positive*, it is non-zero by definition; the `x^0` guard is about unknown bases, not positive ones. The real issue is only the `false` conflation (`:125`) and the `exp(u)` extension documented at `:12-14`. Fix the concern; the `SignPolicy` proposal survives. |
| 39 | `power_rules.cpp` | T-09, T-21, C-07 | ACCEPT-WITH-CHANGES | `a^0 → 1` at `:102-107` is real and does diverge from `poly_canon.cpp:621-623` (symbolic base folds without `Nonzero`). **Wrong line:** the two-call protocol is `:106-107`, not `:115-118` (doc §1 cites it correctly at `:106-108`). `TYPES_AND_STATES.md:196-213` T-09 `PowerClass` already exists with the exact `NonZeroBaseZeroExponent` kind — the proposal should reuse it, not invent `classify_power` as new. |
| 40 | `power_rules.hpp` | — (no proposal) | **ACCEPT** | Single fallible signature; §39 is the implementation. Correct. |
| 41 | `rat_detail.cpp` | E-02, T-12, X-01 | ACCEPT-WITH-CHANGES | `rat_half` `.value_or(value)` at `:296-298` correct (doc's "Before" cites `:300-302` — wrong). `literal_rational_of` is `:92-~186`, not `:89-157`. `integer_nth_root` `spent <= budget` at `:208` correct. **Misleading:** `decided = true` at `:352` is indeed never changed — but `consistent` is set `true` at `:353` only as an initial value and **overwritten** at `:367` (`result.consistent = !rhs_pivoted`), so "consistent defaults to true before the pivot check" misdescribes a corrected initial value. The `decided` problem is real; the `consistent` problem is not. |
| 42 | `rat_detail.hpp` | T-04, P-05 | ACCEPT-WITH-CHANGES | `RatVec`/`RatGrid` are `:34-35`, not `:40-41`; `consistent`/`decided` are `:121-122`, not `:135-136`. **P-05 stretch:** the internal P-05 registry (`internal.md:32`) is `PolynomialZeroVerdict`/`EqualityVerdict`; §42 proposes a `GaussVerdict` under P-05. Either P-05 must be redefined as a general verdict family or §42 needs its own ID. `rat_rref` indexing `reduced[0]` at `:319` without a ragged-row check is real. |
| 43 | `rat_z.cpp` | C-01, P-05, T-18 | ACCEPT-WITH-CHANGES — **scheme part REJECT** | `rational_difference_zero` `:429-434` conflating budget failure with proven-nonzero is real. `integer_power` `:236-252`, cap `4096` at `:229` correct. **Factually false:** "forward declarations (`rat_of` at `:37`, `atom_key_of` at `:71`) have no definition in the file, only use" — definitions are at `:221` (`atom_key_of`) and `:325` (`rat_of`). **REJECT the `AtomKeyScheme` interface (C-01):** it directly contradicts the recorded decision at `rat_z.cpp:30-36` ("RatZ NÃO migra … fundir os domínios mudaria QUAL expressões casam") and C-01's own single-entry thesis. Keep only the `PolynomialZeroVerdict` return change, sequenced after renumbering. |
| 44 | `rat_z.hpp` | P-05, T-04 | ACCEPT-WITH-CHANGES | `RatZ` struct `:31-34` correct (doc's `:31-40` includes the following declarations). The "denominator never empty" invariant comment is `rat_z.cpp:30`, not `:36`. Factory sketch is sound; sequence after §43's verdict change. |
| 45 | `simplify_candidate.cpp` | S-02, S-09 | ACCEPT-WITH-CHANGES | Fresh `CanonBudget fold_budget{256}` at `:56` correct; `Assumptions{}` at `:86` and `:100` correct; re-expansion `:134-148` correct. **Wrong "Before":** `:66` is not the fold-budget line (that is `:56`). **Understated impact:** `trig_id_candidate` (`simplify_candidate.hpp:21`) has no `Assumptions` parameter at all, so "candidate_impl takes an `Assumptions&`" changes the entry signature and every caller — the doc presents it as an implementation detail. The `Assumptions{}` calls are also *documented as deliberate* at `:100-102` (literal-only firing), not silently empty. S-02 is the wrong ID (§1). |
| 46 | `simplify_candidate.hpp` | — (no proposal) | **ACCEPT** | Signature carries `CanonBudget&`; lease/hypothesis defects are §45's. Correct. |
| 47 | `small_sort.hpp` | — (no proposal) | **ACCEPT** | 33-line insertion sort; callers `exp_rules.cpp:37` / `poly_canon.cpp:1215` are as cited. Justification sound. |
| 48 | `special_values.cpp` | T-12, E-06, X-01 | ACCEPT-WITH-CHANGES | `canonically_is` fresh `CanonBudget{256}` at `:20-28` correct; duplicate `rational_integer_power` call at `:394-395` correct; `n ≤ 2000` at `:249` and exponent `≤ 32` at `:366` correct. **Line errors:** zeta cap is `:56`, not `:62`; gamma integer/half caps are `:97`/`:100-108`, not `:101-118`. **Overstated:** `canonically_is` is called from `special_value_rule` only in the `at_zero`/`log_at_one` branches (`:349`, `:353`), not "for every `Fn` node". |
| 49 | `special_values.hpp` | — (no proposal) | **ACCEPT** | Declarations state the fallible contract. Correct. |
| 50 | `sqrt_detail.cpp` | — (no proposal) | **ACCEPT** | `isqrt_floor` Newton + correction loops `:11-25` read in full. No-proposal justification (proven upper-bound guess) is code-grounded. |
| 51 | `sqrt_detail.hpp` | — (no proposal) | **ACCEPT** | Two declarations; §50 carries the termination argument. Correct. |
| 52 | `square_collapse.cpp` | T-03, X-01 | **NEEDS-TEST-FIRST** | `collapse_terms` `:154-169`, budget spend after match at `:161`, `match_squared` `:21-51` correct. Indexing by `(FnKind, angle-key)` via `DistinctSet` must first be proven to preserve the canonical primary/secondary assignment (`match_squared_pair` `:128-134`) and the operand-order independence pinned by EQU-001/EQU-HYP — unproven in the doc. Pin both-orders property tests first. |
| 53 | `square_collapse.hpp` | — (no proposal) | **ACCEPT** | Signature carries `CanonBudget&`. Correct. |
| 54 | `stack_budget.cpp` | — (no proposal) | ACCEPT-WITH-CHANGES | Frame sizes 144/224 at `:9-14` correct; `reserved_bytes` formula at `:23-25` correct. **False justification:** "`stack_budget_reserved_bytes` has no consumer in this module" — it is consumed by `tests/core_stack_budget_test.cpp:44`. The no-proposal conclusion still stands, but the stated reason is wrong. |
| 55 | `stack_budget.hpp` | — (no proposal) | **ACCEPT** | `stack_budget_max_depth() == 512` at `:32` for both modes; history documented. Correct. |
| 56 | `text.cpp` | E-02 | ACCEPT-WITH-CHANGES | `format_fixed` is `:79-126`, `Buffer::fixed` `:131-138`, `write_unsigned` `:157-167` — doc cites `:72-122`, `:139-149`, `:181-194` (all off by 14–24 lines). Semantics concern is real: `nan`/`inf`/`-inf` return `true` (`:80-87`) while out-of-range returns `false` (`:89`, `:107`); `write_unsigned` returns `0` for null/zero-capacity/insufficient-capacity (`:158-160`). |
| 57 | `text.hpp` | — (no proposal) | **ACCEPT** | Boundary contract is the header's point. Correct. |
| 58 | `trace.cpp` | — (no proposal) | **ACCEPT** | Unsynchronized static store at `:16-19`, `trace_drain` copy-then-clear at `:38-42` correct; diagnostic-only justification is code-grounded. |
| 59 | `trace.hpp` | — (no proposal) | **ACCEPT** | Zero-cost-off macro at `:80-82` is the design. Correct. |
| 60 | `trig_identities.cpp` | P-05, T-06, S-09 | ACCEPT-WITH-CHANGES | `trig_id_equal` `:203-216` correct. **Misstated condition:** the guard is `if (!lhs && !rhs)` at `:207` (both fail), not "rat_of failure on either side" — and the fallback at `:211-215` runs even when exactly one side failed or both succeeded without a zero difference. `trig_id_rewrite` `:169-195`, `trig_id_node_rule` `:134-161` (doc's `:171-200` / `:134-168` overrun by 5–7 lines). Cascade-order "untested as an order" is asserted without test evidence — mark it unproven, not established. |
| 61 | `trig_identities.hpp` | P-05 | ACCEPT-WITH-CHANGES | `trig_id_equal` declaration at `:57-58` (doc's `:55-58` includes the return doc comment). `bool` conflating unproven with proven-not-equal is real. |
| 62 | `unreachable.hpp` | — (no proposal) | **ACCEPT** | `context` discarded in GCC/Clang and MSVC branches `:24-29`; fail-loud portability purpose is documented. Correct. |
| 63 | `walk.cpp` | C-07, T-10, T-03 | ACCEPT-WITH-CHANGES | `rebuild_levels` `:27-81`, `rebuild_post` `:101-151` (doc's `:27-92` / `:101-161` overrun), `linear_index` `:168-177`, `form_seen` `:186-189` correct. **Overstated:** raw `const Node*` from `linear_index` dangle only if the owning `Expression` is destroyed — `Expression` holds an intrusive refcount, so pointers are valid while `root` lives; the hazard is a non-owning view, not automatic UB. T-10 is the wrong ID (§1). Hold duplication is real (both rebuilders use `hold_child_evaluated` inline at `:61-63` / `:129-131`). |
| 64 | `walk.hpp` | T-10 | ACCEPT-WITH-CHANGES | `linear_index` at `:52` correct; `LevelVisitor` takes `depth`, `PostLevelVisitor` does not (`:22-23` vs `:38`) — correct observation. Same T-10 mislabel and lifetime overstatement as §63. |

## 3. Problems found

### 3.1 Factually wrong (citation / claim errors, verified)

1. **Intro/tracker integrity (F-27).** `internal.md:3-5` and
   `trackers/src-internal.md:5-7` claim pre-existing modifications to
   `src/internal/node_build.cpp`, `src/internal/poly_canon.cpp`, and
   "26 other files". `git status --short` at review start shows no
   modified tracked files at all. The verification blocks
   (`internal.md` "Verification", tracker "Verification") therefore
   assert a state that does not hold. The 64/64 and 10,180-LOC counts
   *do* check out.
2. **Registry premise.** "New IDs continue the global numbering past
   every ID already used by `core` / `solver` / `calculus`"
   (`internal.md:24-25`) is false for `algebra` and `engine` (§1).
3. **§3:** `global()` at `poly_canon.cpp:1769-1772`, not `:1784-1788`;
   single-thread contract at `atom_intern.hpp:20-28`, not `:30-38`;
   the "second interner changes `MonoKey` order" claim is false —
   `atom_less` compares key content (`poly_canon.cpp:1816-1819`).
4. **§4:** Sum/Product read at `binders.hpp:95-107`, not `:100-116`;
   `{1,2}` at `:154`, not `:159`. The `{1,1,1,2}` vs `{1,2}` encodings
   are different conventions, not the same table copied.
5. **§5:** `raw()` `:372`/`:377`, `at()` `:292-296`/`:303-307`, not
   `:352-359`/`:288-307`; the `at()` call site named
   (`poly_canon.cpp:1107-1108`) is actually a `division_step` call —
   the `.at()` call is at `:1086`.
6. **§6:** `.args()` at `complex_rules.cpp:129`/`:132`, not `:161`/`:165`;
   identity return at `:131`, not `:168`; two-factor case at
   `:120-125`.
7. **§10:** the header does not claim the gcd loop lives in
   `poly_divrem.hpp`; `fits_long_long` abort at `dense_rat_poly.cpp:84`.
8. **§17/§18:** `kTable` `:21-54`, `FnSpec` `:77-92`, not `:22-57` /
   `:89-106`.
9. **§35:** private `rat_*` `:50-~105`; `canon_rat_functions_equal`
   `poly_canon.cpp:1672-1681`, not `:1693-1703`.
10. **§39 vs §1:** the two-call protocol is `power_rules.cpp:106-107`
    (correct in §1, wrong as `:115-118` in §39).
11. **§41:** `rat_half` `:296-298` (the "Before" cites `:300-302`);
    `literal_rational_of` `:92-~186`, not `:89-157`; `consistent` is
    overwritten at `:367`, not left as a default.
12. **§42:** `RatVec`/`RatGrid` `:34-35`, `consistent`/`decided`
    `:121-122`, not `:40-41` / `:135-136`.
13. **§43:** `rat_of` and `atom_key_of` **do** have definitions in
    `rat_z.cpp` (`:325` and `:221`); the "no definition, only use"
    claim is false. Denominator-invariant comment is `:30`, not `:36`.
14. **§45:** `fold_budget` is at `:56`, not `:66` (the "Before").
15. **§48:** zeta cap `:56`, gamma caps `:97`/`:100-108`, not `:62` /
    `:101-118`.
16. **§56:** `format_fixed` `:79-126`, `Buffer::fixed` `:131-138`,
    `write_unsigned` `:157-167` — doc ranges are off by 14–24 lines.
17. **§60/§63:** `if (!lhs && !rhs)` means *both* sides fail, not
    "either side"; `trig_id_rewrite` `:169-195` and `rebuild_post`
    `:101-151` overrun by 5–7 lines in the doc.
18. **§54:** `stack_budget_reserved_bytes` *does* have a consumer —
    `tests/core_stack_budget_test.cpp:44`.

### 3.2 Unproven / unvalidated assertions

- **§35 `canon_poly_div` guard:** "can run past the caller's remaining
  budget" — the `guard = budget.limit + 1` at `poly_canon.cpp:1105`
  ignores `used`, but `division_step` spends via `canon_poly_mul`
  (`:1089`) and breaks on failure. No evidence either way was offered.
- **§17 `static_assert`:** as sketched it cannot compile (31 enum
  values incl. `None` vs 21 rows, 8 deliberately uncatalogued kinds).
  The underlying "no completeness check" concern is proven
  (`fn_catalog.cpp:21` has no assertion); the proposed fix is not.
- **§6 "both Gaussian implementations agree on `Q(i)` arithmetic,
  pinned by X-01":** no X-01 property test for `GaussRat` vs `Gauss`
  was cited or found; the doc asserts agreement without evidence.
- **§13 / §26 / §52 `CanonicalKey`/`DistinctSet` equivalence:**
  `TYPES_AND_STATES.md:74-93` defines `DistinctSet` over a
  `CanonicalKey` built once per attempt; no `CanonicalKey` exists yet
  for `ExpTerm`, `Expression` cycle history, or `(FnKind, angle)`
  keys. Equivalence to the current `expr_equal`/`operator==`
  comparisons is unproven — hence NEEDS-TEST-FIRST.
- **§60 cascade-order "load-bearing and untested as an order":**
  asserted without naming a test or a failing case. Treat as
  unproven until a test is cited.
- **§38 `exp(u)` divergence:** stated only in `positivity.hpp:12-14`
  itself; I did not read `limit_detail.cpp`, so the second call site
  is unverified by this review.
- **§19 "deep tree recurses unboundedly (relying on the 512
  construction ceiling)":** the ceiling is enforced at construction
  (`node_build.cpp:48-51`), which bounds tree depth, but the doc does
  not show that `free_symbols_of` is only ever called on
  construction-built trees. Plausible, not proven.
- **§1 `finite_real_sign` "re-derives sign with its own rules":**
  true, but the doc's claim that callers "must re-check
  `is_finite_real_term` before calling" overstates the protocol —
  `extended_product_value` (`ast_args.cpp:308`) does check, and
  `power_rules.cpp:106-107` does check. The hazard is the
  *precondition documentation*, not a demonstrated mis-call.

### 3.3 Over-engineering / missing alternatives or impacts

- **§43 `AtomKeyScheme` interface** — REJECT (§2.43): a registry for
  two deliberately divergent key schemes, against a recorded decision
  and against C-01.
- **§37 `std::function<bool()> spend` callback** in a header-only
  template for two callers, to fix a convention already documented
  at `poly_divrem.hpp:10-12`.
- **§35 `CanonResult { optional<T> value; CanonRefusal refusal; }`** —
  permits inconsistent states; a `std::variant<T, CanonRefusal>`
  (or the `ERROR_TAXONOMY.md:110-124` `AttemptResult` shape) is the
  alternative the doc never considers. Also, "delete the private
  `rat_*` names in favour of `canon_rat_*`" is a rename, not a
  unification — the doc presents it as one.
- **§3 T-19 `AtomRegistry` (L):** threading a registry through
  `derive_atom_id` / `canon_polynomial` / `CanonBudget` is presented
  as "injectable into tests" with no caller-count or impact analysis
  for the hot path; the global interner is a *deliberate* ESP32/
  single-thread decision (`atom_intern.hpp:20-28`), not an oversight.
- **§19/§4 C-07 dispatch tables for every walker:** the switches
  mostly enumerate non-working cases (verified: only 2–3 cases do
  work per switch). A table whose only entries are the working cases
  plus a default is a rename of the current shape; the doc does not
  cost the exhaustive-switch generation it would need to keep the
  "no silent fallthrough" property.
- **§45 / §29 / §31:** three proposals presuppose the (collided,
  not-yet-existing) T-18/E-06 types. None states the dependency
  order. The unifier must sequence: renumber → define `CanonResult`/
  `CanonRefusal` → then §29/§31/§43/§45. The doc's per-file
  "short-term" notes do not do this.
- **§1 `RealSignVerdict`:** sketch has no reason/payload for
  `Unknown`, although the doc rejects a bare sign enum precisely
  because it "cannot say *why* unknown". The after-sketch fails its
  own criterion.
- **Missing impacts, generally:** §13, §26, §52 give no caller counts
  for the `DistinctSet` migrations; §6 gives no caller count for
  `GaussianRational`; §45 gives no caller count for changing
  `trig_id_candidate`'s signature. Priority/effort are asserted, not
  derived.

### 3.4 Duplicated or conflicting proposals (for the unifier)

- **T-18:** internal `CanonResult` (§35) vs `algebra` T-18
  `PowerMergePolicy` (`algebra.md:227`) vs `engine` T-18
  `StopRecord` (`engine.md:132`). Three unrelated meanings — renumber
  all but the earliest; do not merge the substances (they are
  different domains).
- **T-19:** internal `AtomRegistry` (§3) vs `algebra` T-19
  `RationalFunction` (`algebra.md:853, 925, 1161, 1229`). Unrelated —
  renumber.
- **T-20:** internal `GaussianRational` (§§20–22) vs `algebra` T-20
  `Factorization` (`algebra.md:458, 524, 597`). Unrelated — renumber.
- **T-21:** internal `RealSignVerdict` (§§1–2) vs `algebra` T-21
  `FieldElement<F>` (`algebra.md:691`). Unrelated — renumber.
- **C-07 (pattern, merge the pattern only):** internal §§4/6/19/63,
  `algebra.md:132, 307, 379, 996` (`AlgebraHead`), `engine.md:242`
  (dispatch table), `inequalities.md:267`, `numeric.md:264`.
  One dispatch-table *pattern* with per-module tables; do not share
  table contents.
- **S-09 (pick one discipline):** internal `BudgetLease` (§§35–36)
  vs `algebra` `BudgetLedger` (`algebra.md:132, 307, 458`) vs
  `engine` "single iteration core" (`engine.md:132`). Three different
  mechanisms under one number. The internal lease and the algebra
  ledger are the closest (both sub-allocation); the engine item is a
  different concern (loop duplication). Decide one lease/ledger shape
  globally (U-I3).
- **P-05 (three proof carriers, one number):** internal
  `PolynomialZeroVerdict`/`EqualityVerdict` (§§43/60) vs `algebra`
  `ParityProof` (`algebra.md:764`) vs `engine` `RewriteProof`/
  `AppliedRule` trail (`engine.md:242, 547`). The internal verdicts
  are the only ones already sharing a shape with E-01's
  `BudgetExhausted`/`NotProven` (`ERROR_TAXONOMY.md:51-70`); merge
  only the refusal vocabulary, not the proof carriers.
- **X-07 (three matrices, one number):** internal §§17/33 (dispatch
  & catalog completeness) vs `algebra.md:1410` (expand↔factor /
  Groebner oracle matrix) vs `engine.md:32, 440, 737` (fixed-point /
  matcher / beta properties). One harness *discipline*, three
  matrices. Share the harness only (U-I7).
- **E-06 is the only non-colliding new ID** (`ADDENDUM_PER_FILE.md:59`);
  keep it for `CanonRefusal` and define it once, in `poly_canon.hpp`
  (or a new `internal/refusal.hpp` — §35 currently proposes declaring
  it nowhere specific).
- **Internal conflicts with the catalogues:** §43's `AtomKeyScheme`
  contradicts C-01 (`TYPES_AND_STATES.md:318-323`, single
  canonicalization entry) and the recorded RatZ decision
  (`rat_z.cpp:30-36`); §45's S-02 and §§63–64's T-10 contradict the
  catalogue definitions (§1); §42's `GaussVerdict` stretches the
  internal P-05 registry definition. §39's `classify_power` should
  reuse the existing T-09 (`TYPES_AND_STATES.md:196-213`), not
  re-invent it.

### 3.5 Files with no analysis, or only a generic concern

All 64 files have a section, and none is blank. However, **13
declaration-only headers (§§7, 9, 14, 25, 32, 34, 40, 46, 49, 51,
53, 57, 59) are analysed by template**: each says, in substance,
"no proposal for this header alone; the defect lives in §N". That
is usually *correct* (the signatures were checked), but it is not
independent analysis of the header's own claims — e.g. §7 does not
verify that `complex_candidate`'s `std::optional` contract matches
`simplify_candidate.cpp:118`'s use, and §57 does not verify
`Buffer::fixed`'s `"?"` mapping against `text.cpp:131-138`. The
unifier should treat these as "checked, no action", not as
"analysed".

No file is missing a section; no tracker row is un-checked; but
see F-27: the "all checked" claim in `trackers/src-internal.md`
rests on a `git status` assertion that does not hold.

## 4. Unification candidates

- **U-I1 — Global renumbering.** Renumber the eight collided new
  IDs (T-18, T-19, T-20, T-21, C-07, S-09, P-05, X-07) in a single
  registry pass, keeping the earliest module's number and moving
  the rest (internal first, then engine where it also collides).
  E-06 stays. Do this before any implementation; every §29/§31/
  §35/§37/§43/§45 proposal depends on it.
- **U-I2 — One `CanonResult`/`CanonRefusal`.** Define `CanonResult<T>`
  as a `std::variant<T, CanonRefusal>` (not the doc's
  `optional + enum` pair) once, in `poly_canon.hpp`, with E-06 as
  the single refusal vocabulary. This serves §§35, 36, 43, 44, 48,
  31 and the T-04 `deflate` sketch in §11 — but not §60's
  `EqualityVerdict` (a proof verdict, not a refusal).
- **U-I3 — One budget discipline.** Choose between internal
  `BudgetLease` (§35) and `algebra` `BudgetLedger` (`algebra.md:41`);
  apply the winner to §§35–36, 45, 48, 60 and to the algebra
  call sites. Do not adopt the `engine` "single iteration core"
  (`engine.md:29`) under the same number — it is a loop-duplication
  fix, not a budget shape.
- **U-I4 — Dispatch-table pattern, per-module tables.** Adopt one
  C-07 *pattern* (exhaustive table + compile-time completeness check)
  for internal §§4/6/19/63, `algebra` §§1/4, `engine` §2,
  `inequalities` §1, `numeric` §2. Merge only the pattern; the
  tables stay module-local. Fix §17's completeness check to assert
  against the *catalogued* set (21 rows), not the full `FnKind` enum.
- **U-I5 — One `Q(i)` type.** Merge internal §§20–22 and §6 into a
  single `GaussianRational` with the `gauss_real_if_collapse`
  notion (`gauss_detail.cpp:16-20`) as the collapse rule; delete
  `GaussRat`/`gauss_of` after pinning `gauss_of`'s depth-8 behaviour
  by test. No other module proposes a `Q(i)` type (grep-level
  check) — this one is internal-only.
- **U-I6 — One sign verdict.** Merge internal T-21 (§§1–2, 38, 39)
  with the sign work in `calculus`/`inequalities` if any exists
  under T-06/P-03 (grep-level: `inequalities` uses P-06, not a
  sign verdict). Give `Unknown` a reason payload; otherwise the
  verdict re-creates the two-call protocol it replaces.
- **U-I7 — One property-test harness, three matrices.** Share the
  harness discipline for internal X-07 (§§17/33), `algebra` X-07
  (`algebra.md:1410`) and `engine` X-07 (`engine.md:32`); keep the
  matrices separate. Internal §17's catalog completeness test is
  the natural first matrix entry.
- **U-I8 — Power classification.** Internal §39 should reuse
  `TYPES_AND_STATES.md:196-213` T-09 `PowerClass` (`NonZeroBaseZeroExponent`
  already exists) rather than inventing `classify_power`; the
  `algebra`/`calculus` T-09 proposals (`algebra.md:132`,
  `calculus.md:181, 830`) should consume the same table.
- **U-I9 — Proof verdicts vs refusals.** Keep internal P-05
  (`PolynomialZeroVerdict`/`EqualityVerdict`, §§43/60) distinct
  from `algebra` `ParityProof` and `engine` `RewriteProof`; share
  only the E-01 refusal vocabulary (`BudgetExhausted` /
  `NotProven` / `Incomplete`, `ERROR_TAXONOMY.md:51-70`). §42's
  `GaussVerdict` needs its own ID or a redefinition of P-05 as a
  verdict *family*.
- **U-I10 — No merge: RatZ key scheme.** Do **not** merge
  `rat_z.cpp`'s key scheme with `poly_canon`'s. The recorded
  decision (`rat_z.cpp:30-36`, EQ-23) is a semantics decision, not
  an oversight; §43's `AtomKeyScheme` is rejected. Only the
  `PolynomialZeroVerdict` return change (§43, §44) should proceed.

## 5. Open items

1. **Renumbering authority:** who owns the global ID registry, and
   does `ADDENDUM_PER_FILE.md` get regenerated from the renumbered
   module docs, or vice versa? (U-I1.)
2. **`CanonResult` home:** `poly_canon.hpp` vs a new
   `src/internal/refusal.hpp` — §35 says "declared here" (header)
   in one place and defines it in the `poly_canon.cpp` proposal in
   another. Decide before §29/§31/§45 are scheduled.
3. **Lease + `atom_memo` lifetime:** does a `BudgetLease` share the
   parent's `atom_memo` anchors (`poly_canon.hpp:53-59`)? Unanswered
   in §36; blocks the S-09 design.
4. **`fn_catalog` completeness definition:** catalogued-set (21
   rows) vs full `FnKind` enum (31 values) — §17's sketch needs
   this decision before it can compile. (U-I4.)
5. **`CanonicalKey` existence:** no `CanonicalKey` for `ExpTerm`,
   `Expression`, or `(FnKind, angle)` exists yet
   (`TYPES_AND_STATES.md:74-93` is a sketch). §§13/26/52 are gated
   on it — confirm whether T-03 is landed, or schedule it first.
6. **Cascade-order test evidence (§60):** cite the test that
   demonstrates `trig_id_node_rule`'s order is load-bearing, or
   downgrade the claim to "unproven".
7. **`Assumptions` plumbing (§45):** does changing
   `trig_id_candidate`'s signature ripple into `algebra`/`core`
   callers? Caller count needed (grep-level only in this review).
8. **§41 `decided` semantics:** is `decided` ever meant to be
   `false` in `ExactGauss` (`rat_detail.hpp:122`)? If the rational
   case always decides, the field is vestigial and should be
   removed rather than wrapped in a verdict.
9. **Intro/tracker correction:** the module doc and tracker must
   drop the pre-existing-modifications claim (F-27) or re-verify
   `git status` at the time of the next edit.
10. **13 template headers (§3.5):** confirm each "no proposal"
    header's contract against its `.cpp` use before the unifier
    treats them as fully analysed.

## 6. Verification

- Files found / read: **64 / 64**; LOC re-verified: **10,180**.
- Per-proposal verdicts: **ACCEPT 23 · ACCEPT-WITH-CHANGES 38 ·
  NEEDS-TEST-FIRST 3 · REJECT 0** (section level); registry level:
  **8 new IDs REJECT as numbered** (renumber required), **1
  ACCEPT-WITH-CHANGES** (E-06).
- Problems found: **18 factual errors** (§3.1), **8 unproven
  assertions** (§3.2), **8 over-engineering / missing-impact items**
  (§3.3), **10 duplication/conflict items** (§3.4), **13 template
  no-proposal headers** (§3.5).
- Unification candidates: **U-I1–U-I10**.
- Only output created: `docs/critical-analysis/reviews/internal.md`.
  Pre-existing untracked entries (`coverage-asan/`,
  `tools/mutation/repl_results_*.json`) preserved untouched.
