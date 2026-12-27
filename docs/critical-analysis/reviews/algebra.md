# Critical review — module `algebra` only

**Object under review:** `docs/architecture/modules/algebra.md` (1,458 lines,
17 file sections §§1–17 plus a cross-cutting X-07 proposal) and its tracker
fragment `docs/architecture/trackers/src-algebra.md` (17 rows), against the
actual source in `src/algebra/`.

**Documentation only.** This review creates exactly one file,
`docs/critical-analysis/reviews/algebra.md`. No production, test, header or
existing `docs/architecture/` file was modified. Initial `git status --short`
showed only pre-existing untracked entries (`coverage-asan/`,
`tools/mutation/repl_results_adapter_ops.json`,
`tools/mutation/repl_results_catalog.json`) — no tracked modifications, and
none were touched.

> Note on the reviewed doc's own provenance claim: the header of
> `docs/architecture/modules/algebra.md` asserts pre-existing working-tree
> modifications to `src/algebra/parity.cpp`, `simplify_detail.cpp` and
> `structural.cpp` were preserved. At the start of this review `git status`
> showed **no** tracked modifications at all. That claim is therefore not
> supported by the tree as found; it may describe an earlier session, but
> as written it is inaccurate. The inventory claim in the same header
> (17 files, 12,488 LOC) **is** correct — verified by re-running
> `find src/algebra -type f | sort` and `wc -l` (17 files, 12,488 total).

## Scope / method

Method, verbatim in intent, from `docs/critical-analysis/PROMPT.md`:

1. **Inventory first.** `find src/algebra -type f | sort` → 17 files;
   `wc -l` → 12,488 LOC total. Per-file LOC in the tracker matches the
   re-measured counts for all 17 files.
2. **Evidence, not assertion.** Every cited `file:line` in the module doc
   that is load-bearing for a verdict was re-checked against the source
   with `grep`/`sed`/`read` of the cited range (and, where the range was
   a doc-comment anchor, of the function it documents). No claim in this
   review cites a line I did not open.
3. **Honesty about reading depth (checkbox discipline).** This review did
   **not** re-read all 12,488 lines in full; it verified the cited ranges,
   the functions they name, and the neighbouring code that changes the
   meaning of the citation. Consequently the tracker/module-doc claim
   "all 17 files read completely, chunks for >200 lines" is **not
   independently verifiable** from this review — the tracker has 17 rows
   marked `- [x]` (counted: 17 checked, 0 unchecked) and no `—`/`see module
   doc` analysis, but a citation that is off by 10–70 lines (see §"Factually
   wrong") is evidence that at least the line-level spot-check in the
   original analysis was sloppy, even where the underlying observation
   is right. I do not endorse "read completely" as a fact; I endorse only
   the per-citation verdicts below.
4. **ID cross-check.** New IDs were checked against
   `docs/architecture/ADDENDUM_PER_FILE.md` (index + per-ID entries),
   `docs/architecture/TYPES_AND_STATES.md` (T-01…T-12, S-01…S-05,
   C-01…C-04, P-01…P-03), `docs/architecture/ERROR_TAXONOMY.md`
   (E-01…E-05) and `docs/architecture/TEST_STRATEGY.md` (X-01…X-05),
   plus the allocation registries of the other module docs
   (`engine`, `internal`, `core`, `solver`, `calculus`, `inequalities`,
   `linalg`, `numeric`, `include-core`, `include-others`).
5. **Verdicts** use exactly: `ACCEPT`, `ACCEPT-WITH-CHANGES`, `REJECT`,
   `NEEDS-TEST-FIRST`. A section verdict is about the proposal **as
   sketched**; sub-increments that fail outright are called out as
   rejected separately, so a whole-proposal `ACCEPT-WITH-CHANGES` does
   not launder a bad sub-increment.

## Verdict summary

18 review units: the 17 file sections plus the cross-cutting X-07 proposal.

| Unit | Proposal(s) as sketched | Verdict |
|---|---|---|
| §1 `arith_fold.cpp` | C-07 + S-09 (+ T-09/C-03 increment) | **ACCEPT-WITH-CHANGES** |
| §2 `arith_fold.hpp` | T-18 `PowerMergePolicy` | **ACCEPT** |
| §3 `complex.cpp` | S-09 + E-02 (+ C-07) | **ACCEPT-WITH-CHANGES** |
| §4 `expand.cpp` | S-03 + C-07 | **NEEDS-TEST-FIRST** |
| §5 `expand_factor_detail.cpp` | T-20 `Factorization` + S-09 | **ACCEPT-WITH-CHANGES** |
| §6 `expand_factor_detail.hpp` | T-20 (header half) | **ACCEPT-WITH-CHANGES** |
| §7 `factor.cpp` | T-20 + E-01/E-05 | **ACCEPT-WITH-CHANGES** |
| §8 `groebner.cpp` | T-21 + T-22 + S-10 | **NEEDS-TEST-FIRST** |
| §9 `parity.cpp` | P-05 `ParityProof` | **ACCEPT-WITH-CHANGES** |
| §10 `polynomial.cpp` | T-19 + T-04 | **NEEDS-TEST-FIRST** |
| §11 `rational.cpp` | T-19 + X-07 (E-01/E-02) | **ACCEPT-WITH-CHANGES** |
| §12 `rational_reduce.cpp` | E-01 + S-09 (+ C-07) | **NEEDS-TEST-FIRST** |
| §13 `simplify.cpp` | S-03 + T-05 (C-03/T-09) | **ACCEPT-WITH-CHANGES** |
| §14 `simplify_detail.cpp` | T-19 + C-08 | **ACCEPT-WITH-CHANGES** |
| §15 `simplify_detail.hpp` | T-19 (+ T-04, E-02) | **ACCEPT-WITH-CHANGES** |
| §16 `structural.cpp` | T-09 + E-03 (+ C-07) | **ACCEPT-WITH-CHANGES** |
| §17 `trigonometric.cpp` | T-23 + C-07 (+ C-08) | **ACCEPT-WITH-CHANGES** |
| Cross-cutting | X-07 algebra property/oracle matrix | **ACCEPT-WITH-CHANGES** |

**Counts: 18 units — 1 ACCEPT, 13 ACCEPT-WITH-CHANGES, 4 NEEDS-TEST-FIRST,
0 REJECT at unit level.** No proposal is wholly baseless: every section
identified a real pattern in real code. The failures are over-specification,
duplication of an existing owner, and unvalidated behaviour claims — hence
`ACCEPT-WITH-CHANGES` / `NEEDS-TEST-FIRST` rather than wholesale rejection.

**Sub-increments REJECTED outright (4):**

1. **S-09 as a new `BudgetLedger` type** (§§1, 3, 12): reject as sketched.
   `CanonBudget` already exists with `limit`/`used` and
   `canon_budget_spend` (`src/internal/poly_canon.hpp:61-76`). The algebra
   proposal reinvents it. Redirect to internal S-09's `CanonBudget::lease`
   (`docs/architecture/modules/internal.md` §35–36) plus an
   `exhaustion_kind()` on the existing type.
2. **`try_reciprocal` for `ef::reciprocal`** (§6): reject. Both call sites
   pass `ef::content_of(...)`, which returns a positive content for a
   non-zero polynomial (`src/algebra/factor.cpp:161,349` and
   `src/algebra/expand_factor_detail.cpp:677-695`), so the `r != 0`
   precondition is already discharged by construction. Changing it is churn.
3. **Render-order duplication claim / C-01 increment** (§15): reject.
   `render_poly` and `ef::rebuild` both call
   `canon_render(..., CanonRenderOrder::DegreeDesc)`
   (`src/algebra/simplify_detail.cpp:132-134`,
   `src/algebra/expand_factor_detail.cpp:743`); there is no divergence
   to unify there. `canonical_c` (Q(i) pairs,
   `src/algebra/complex.cpp:161`) and `render_rational_poly` (dense
   `vector<Rational>` Horner, `src/algebra/polynomial.cpp:1149`) are
   different input domains, not a second `CanonPoly` order.
4. **`OrderedPoly` template-over-order as the first step** (§8): reject
   as a first step. Do the `check_order()` debug assertion first; the
   template migration is `NEEDS-TEST-FIRST` (see §8 below).

## Per-proposal verdicts (evidence)

### §1 — `arith_fold.cpp` — C-07 + S-09 — **ACCEPT-WITH-CHANGES**

Verified: `normalize_container` switch at `src/algebra/arith_fold.cpp:780`
and `fold_exact` at `:887` are exhaustive family/subtype switches whose
live arms are only `Add`/`Mul`/`Pow`/`Fn`; `LikeFold::budget{512}` at
`:133` and the local `CanonBudget budget{512}` in `merge_exponent` at
`:281` are unnamed literals; `fold_product` returns `number(0)` for a
zero literal at `:589`; `fold_pow` preserves `0^0` at `:647-650` and
only folds `0^a` for proven-positive `a` at `:660-664`. The linear
`emitted` scan is real (`:220-245`).

Changes required:

- **S-09 must not invent `BudgetLedger`.** The fallback in
  `route_fold_term` (`:189-195`) is on `!poly` from `canon_polynomial`
  generally — the code comment says "forma fora do domínio", not
  budget exhaustion — so the doc's claim "a budget cut inside
  `canon_polynomial` falls back to the legacy path silently (:176)"
  over-attributes a domain failure to the budget. The fix is to
  distinguish domain vs budget at the `canon_polynomial` boundary
  (internal T-18 `CanonResult`), not to give `LikeFold` a new ledger.
- **C-07's guarantee is overstated.** The sketched
  `FOLD_HANDLERS` table is a *runtime* lookup; "a missing handler is a
  compile-time/static-assert question" is only true if the table is
  generated from / checked against a single `NodeIdentity` registry.
  That registry is core C-05 (`docs/architecture/modules/core.md` §21),
  which the algebra doc never mentions. Sequence C-07 (algebra) behind
  C-05, or scope it explicitly as per-consumer tables only.
- The T-09/C-03 zero-policy increment is under-specified: `fold_product`
  (`:589`, guarded by `!has_infinity`) and
  `rational_form_candidate` (`src/algebra/simplify.cpp:152-154`, zero
  numerator → `number(0)` regardless of denominator) are not shown to
  be instances of one `ZeroPolicy` value. Baseline C-03
  (`docs/architecture/TYPES_AND_STATES.md:332-337`) already names this
  proposal; §1 should consume it, not re-propose it.

### §2 — `arith_fold.hpp` — T-18 `PowerMergePolicy` — **ACCEPT**

Verified: `merge_power_factors` takes the three positional bools
`preserve_mul_base, absorb_unitary_fractions, fold_result` at
`src/algebra/arith_fold.hpp:144-146`; the parallel `bases`/`exponents`/
`group_from_pow` scan and the unitary-fraction second pass are at
`:168-195`; `merge_same_base_powers` calls it with
`(false, false, true)` at `src/algebra/arith_fold.cpp:718-728` and
`expand.cpp`'s `combine_powers` calls it with `(true, true, false)` at
`src/algebra/expand.cpp:383-394`. The two named factories in the sketch
capture exactly these two policies.

Corrections (documentation, not design): there are **two** direct call
sites, not "the four call sites" claimed in §2 and the tracker. The
ROM-08b comment is at `:97-101`, not `:118-121`, and it does not say
capturing callers "cannot exist" — it says a capturing caller must keep
its state alive and keep its own wrapper. The O(n²) characterisation is
fair (linear `expr_equal` scan per factor over distinct bases). Accept
the type; fix the counts.

### §3 — `complex.cpp` — S-09 + E-02 (+ C-07) — **ACCEPT-WITH-CHANGES**

Verified: depth `>= 8` guards in `mul_lit` (`src/algebra/complex.cpp:96`),
`add_lit` (`:132`) and `lit_of_depth` (`:132`-adjacent, definition at
`:136`); `WalkCtx { budget = 2048, depth, truncated }` at `:33-37`;
`|k| <= 4096` in `fold_pow` at `:229`; `complex_conjugate_report` and
`complex_abs_report` return `NotSupported` with `nullptr` reason at
`:520` and `:557`; `reduce_node` switch at `:276`; `complex_expand`
returns `Expression()` when `ctx.truncated` at `:468`.

Changes required: the three caps are **not one budget** — the depth-8
cap governs literal recognition (`lit_of_depth`, used by
`complex_conjugate`/`complex_abs`), the 2048 budget governs the
`complex_expand` walk, and 4096 governs `fold_pow`. The sketched
`ComplexRefusal { …, BudgetExhausted, DepthExhausted }` lumps them into
one outcome type for both faces; the proposal must say which face
reports which refusal, or it recreates the conflation it criticises.
The doc's "template for S-09" praise for `WalkCtx.truncated` applies
only to `complex_expand`, not to the conjugate/abs faces. And
`FailureKind::BudgetExhausted` does not exist yet
(`include/symmath/core/failure.hpp:38-44` has only
`None/NotSupported/InvalidArgument/ResourceLimit`) — this proposal is
blocked on E-01 landing first (see "Conflicting / dependencies").

### §4 — `expand.cpp` — S-03 + C-07 — **NEEDS-TEST-FIRST**

Verified: four switches at `:67, :201, :325, :720` (`piecewise_expand_node`,
not `:726`); the `Mul`-over-`Add` distribution in `expand_children`
(`:86-103`) and the `(a·b)^n` distribution in `expand_children`
(`:104-112`) and `expand_node` (`:222-231`) really are near-duplicates
differing only in which recursive face they call; the `count > 64`
binomial cap is at `:40`; `expand_report` returns `FailureKind::None`
unconditionally at `:510-515` while the header comment (`:5-7`)
documents that a canon overflow "devolve-se expansão parcial via
descida estrutural".

Why test-first: the proposed `ExpansionReport { strategy, complete }`
requires threading a strategy record through a function that calls
itself (`expand` is called from `expand_children`, `expand_node`,
`combine_powers` at `:386`, `expand_binomial_pow` at `:59-60`). The doc
acknowledges re-entrancy risk but proposes no pinning test for the
current observable behaviour: what does `expand` actually return today
for a canon-cut input, and is `FailureKind::None` with a fallback
expansion a bug or the documented contract? Also, a fallback that
*produces* a result is E-01 `Incomplete` (partial published), not
`BudgetExhausted` (work cut) — the sketch chooses the wrong kind, and
only a test that distinguishes "fully expanded" from "fallback only"
can settle it. Do that test, then thread the record.

### §5 — `expand_factor_detail.cpp` — T-20 `Factorization` + S-09 — **ACCEPT-WITH-CHANGES**

Verified: `ScanWorkAccount` at `:68-72` (limit `1u << 13` = 8192),
`mark_abort` first-wins at `:91-95`, `DivisorCursor` with `rewind()` at
`:273-345`, `run_sign_pass` replaying the `q` stream per `p` at
`:379`, `factorize` at `:755-780` returning `nullopt` on `truncated`
and publishing `abort_reason` through the out-param on the non-budget
path.

Correction that weakens the doc's framing: the distinction is **not**
lost at `run_sign_pass` — it returns `RootScanVerdict { Found,
NotFound, Interrupted }` (`:348-363`). It is collapsed one level up,
where `find_rational_root` returns `bool` (`:420-445`, collapsing
`Interrupted` to `false` at `:445`) and `univariate_factor` breaks on
`!find_rational_root(...)` at `:612`. The proposal should start from
`RootScanVerdict`, not re-invent the distinction.

Changes required: `Factorization::complete` must be defined against
*both* interruption classes — a non-budget `abort_reason` (e.g.
`coefficient_outside_long_long`, `expand_factor_detail.cpp:438`) also
publishes a remainder as irreducible, and the current
`factor_list_report` success-with-abort path
(`src/algebra/factor.cpp:311-314`) depends on exactly that. The sketch's
`FactorRefusal { BudgetExhausted | DomainLimit | NotApplicable }` does
not yet encode "published remainder, not complete". Use a `GateReport`/
`T-06` backing for completeness, not a bare `bool complete` — see the
conflict note under §10. And `factorize` has **four** call sites
(`factor.cpp:81,305`; `rational.cpp:214`; `trigonometric.cpp:985`),
not `factor.cpp (×3)` plus two.

### §6 — `expand_factor_detail.hpp` — T-20 (header half) — **ACCEPT-WITH-CHANGES**

Verified: `kDefaultBudget = 65536` at `:27`; `FactorResult` has no
completeness field (`:90-94`); `factorize` takes
`const char** abort_reason` (`:99-102`); `reciprocal`'s `r != 0`
precondition is comment-only at `:70`. Header declarations are at
`:56, 63, 70, 77` (the doc's `:56-70` range omits `scale_coefficient`
at `:77`) and definitions at `expand_factor_detail.cpp:677, 695, 707,
715` (not `:681-700`).

Accept the `Factorization` header move; **reject the `try_reciprocal`
increment** (see sub-increment list). Also note the §6 claim that a
non-budget abort produces a `FactorResult` "indistinguishable from a
complete factorization" is true only of the value itself — callers
*do* use the `abort_reason` out-param to tell (`factor.cpp:311-314`,
`factor_report_impl` at `:104-111`). The problem is that the
distinction lives in a side channel, not that it does not exist.

### §7 — `factor.cpp` — T-20 + E-01/E-05 — **ACCEPT-WITH-CHANGES**

Verified: `FactorFail { None, OutsideDomain, Interrupted }` at `:66`;
`factor_polynomial` sets `OutsideDomain` when `ef::normalize` fails
(`:80-89`), conflating domain failure with normalize budget failure —
the comment at `:106-107` admits this; `factor_report_impl` maps
`OutsideDomain` → `InvalidArgument` and `Interrupted` →
`ResourceLimit` at `:104-111`; `factor()` returns the input on
failure at `:285-288`; `factor_list_report` refuses zero at `:317-324`
and has the abort-with-factored-present success path at
`:311-314`; `FactorListReport::failure` defaults to `NotSupported` at
`include/symmath/algebra/factor.hpp:60`.

Factual error: the doc claims "`factor_report` … re-runs the whole
factorization" and "the report pays for it twice". It does not:
`factor_report_impl` makes **one** call to `factor_polynomial`
(`:104`). The pure and report faces share one implementation; the
duplication only appears if a caller invokes both `factor()` and
`factor_report()` separately. The proposal's "one `FactorOutcome`"
still helps, but the stated motivation is wrong.

Also unresolved in the sketch: `factor_report_impl` **discards** a
factored result when `abort_reason != nullptr`
(`factor.cpp:108-111` returns `FrontierReport{expression, …}`), while
`factor_list_report` **publishes** it (`:311-314`). The unifier must
decide which is correct; the current two faces already disagree, and
the §7 sketch does not say.

### §8 — `groebner.cpp` — T-21 + T-22 + S-10 — **NEEDS-TEST-FIRST**

Verified: `Coeff` tagged union at `:23-35`; `coeff_add`/`coeff_mul`
dispatch on `a.gf` without a prime-match check (`:59, :92`);
`coeff_inv` for GF runs Euclid on `a.mod` with no non-zero guard
(`:129-147`); `Poly` invariant is a comment at `:178`;
`Ctx` first-error `fail()` at `:200-207`, `steady_clock::start` at
`:193`; `run_with_parsed` copies `result.stats` before/after at
`:975-978`; `eliminate` re-parses the rendered basis via `parse_poly`
at `:1280-1295`; `is_groebner` bare `bool` at `:1185-1210`;
`ideal_contains` compares against a fresh reduction of zero at
`:1213-1219`; `extract_level` `bool` + `const char** refusal` at
`:1694-1760`; `groebner_solve_system` status switch at `:1801-1826`
with `Ok`/`Unsupported`/`Cancelled`/`InternalError` falling through
to `failure` still default, `Overflow` mapped to `ResourceLimit` with
an admitting comment, and `default:` → `NotSupported`; empty
`solutions` mapped to `NotSupported`/`"groebner_not_zero_dimensional"`
at `:1846-1851`.

Why test-first (not just accept-with-changes): the bundle is L-sized
and changes the type of every `Poly` consumer at once. The doc's own
risk note ("`compute_basis`'s termination argument depends on the
order invariant") is the reason to land a failing test first:
`groebner_verify(generators, groebner(generators)) == Valid`
(`src/algebra/groebner.cpp:1512`, `GroebnerVerification::Valid` at
`include/symmath/algebra/groebner.hpp:336`) must be pinned over QQ
and GF(p) before `Coeff` operations become methods and `Poly` becomes
`OrderedPoly`. Split the work: (1) `check_order()` debug assertion —
accept now; (2) `FieldElement` operations as methods — accept-with-
changes; (3) template-over-order — needs the pinned oracle. Also
missing from §8: the header half (`GroebnerLimits` `-1` sentinels,
`GroebnerResult` defaults, `groebner_gf` prime validation) already
proposed in `include-others.md` §4 under T-04/T-05/T-06 — §8 must
land with it, not after it.

### §9 — `parity.cpp` — P-05 `ParityProof` — **ACCEPT-WITH-CHANGES**

Verified: `report.verified = true` after `equivalent(...)` at
`:117` and `:122`, with no record of which cross-product identity
closed; `parity_assumption` trusts the bool at `:138`; `Neither` is
reserved/unreachable (`:125`, `include/symmath/algebra/parity.hpp:14,
31`); the `LLONG_MIN` guard at `:45` is correct.

Correction: there are **four** `decompose_fraction` `nullopt` sites
(`:29, :45, :54, :58`), not five. Merge required: `include-others.md`
§5 (`algebra/parity.hpp`) already proposes the same change as
P-03 + T-06/T-10 — `GateReport proof`, `verified()` derived,
`ProvenParity` branding. Algebra's `ParityProof { GateId gate; … }`
invents `GateId` values (`CrossProductEven | CrossProductOdd`) for a
`GateId`/`GateReport` that exists only as a sketch in
`docs/architecture/TYPES_AND_STATES.md:138-158`, not in code. The
unifier should adopt the header proposal's shape and delete P-05's
parallel type; P-05 as sketched duplicates it.

### §10 — `polynomial.cpp` — T-19 + T-04 — **NEEDS-TEST-FIRST**

Verified: `KFrac` `den` "never zero" by comment at `:187-191`;
`kf_add`/`kf_mul` do not reduce (`:236-267`); `kfrac_render` reduces
only when `canon_poly_div` succeeds (`:383-403`); `PVoly` at `:281`;
`RationalSlice` at `:957-982`; `sorted_variables` at `:141-150`,
re-merged in `parametric_domain` at `:831-838`, and `shared_atom_key`
/ `param_main_key` rescan it (`:169-182, :847-862`); `pv_gcd` guard
`budget.limit + 1` at `:364`, `rat_gcd` guard at `:1127`;
`polynomial_resultant_report`/`polynomial_discriminant_report`
collapse every pure-face `nullopt` to `NotSupported`/`nullptr`
(`:1210-1219` and the discriminant sibling).

Corrections: the third `budget.limit + 1` guard attributed to
`squarefree_classes` at `:1317` is wrong on both counts — `:1317` is
the Sylvester grid loop, and `squarefree_classes` (`:1277-1310`) uses
`guard = primitive.size() + 2`, a degree-derived bound, not a canon
budget. And `polynomial_gcd_report` is **not** the collapse site the
doc implies: `gcd_internal` already produces a typed `GcdResult`
(`:786, :917-944`) distinguishing `InvalidArgument` /
`ResourceLimit` / `NotSupported` by reason — the residual ambiguity
is narrower (canonicalize failure → `InvalidArgument` even when it
was a budget cut). Finally, `degree`'s tri-state is praised as "the
good pattern" while `DegreeResult::degree` still defaults to the `-1`
sentinel (`include/symmath/algebra/polynomial.hpp:106-109`) that §15
proposes to remove — the doc cannot have both.

Why test-first: `RationalFunction` as sketched conflates three
different mathematical objects — a fraction over `CanonPoly`
(`KFrac`), a `CanonPoly` num/den (`RatFn`), and a dense
`vector<Rational>` (`RationalSlice`) — into one template, when
`CanonRatForm { CanonPoly num; CanonPoly den; /* never zero */ }`
already exists as the owner of num/den at
`src/internal/poly_canon.hpp:298-301`. The unifier must first decide
whether T-19 is a factory on `CanonRatForm` (internal §36 proposal)
or a new algebra-layer type; migrating `pv_leading_is_rational`
(`:427-433`), which depends on the *unreduced* `KFrac` shape, behind
a property test (expand∘factor / gcd-divides, X-07) is the only
safe order. Note also the squarefree recomposition check already
exists in code (`:1367-1375`, exact scalar quotient) — X-07's
recomposition property would duplicate a runtime gate unless it
tests the gate itself.

### §11 — `rational.cpp` — T-19 + X-07 (E-01/E-02) — **ACCEPT-WITH-CHANGES**

Verified: `frontier_of` maps every `Tagged::reason` to
`InvalidArgument` at `src/algebra/rational.cpp:476-479` (not
`:545-551` — that range is `domain_restrictions`);
`apart_tagged` reasons include `not_rationalizable`,
`no_unique_symbol`, `pole_shape_unsupported` (`:417-444`);
`denominator_shape` prefers structural `linear_shape`, then
`rational_linear_shape` via `ef::factorize` (`:186-245` region);
`rational_equivalent` returns `std::optional<GuardedExpression>` via
`canon_rat_functions_equal` at `:567-573` and publishes `lhs` with
denominator conditions, recording no proof.

Changes required: the doc's examples `poly_division_failed` at
`:508` and `rebuild_failed` at `:516` are misattributed —
`poly_division_failed` comes from `proper_part` (`:376`) via
`division_failure`, and `rebuild_failed` from `together_tagged` /
`cancel_tagged` (`:453, :468`), not from `apart_tagged`. More
materially, `Tagged` is shared by `together`/`cancel`/`apart` (all in
this TU, declared in `simplify_detail.hpp:204-208`), so the proposed
`RationalRefusal` enum must cover *all* reasons
(`reduce_failed`, `partial_fractions_failed`,
`variable_absent_from_denominator`, …), not just the `apart` list in
the sketch. `canon_keys` (`:116-123`) does duplicate
`sorted_variables` — that part is right. T-19 here depends on the
§10 decision; land the refusal typing first, the type unification
second.

### §12 — `rational_reduce.cpp` — E-01 + S-09 (+ C-07) — **NEEDS-TEST-FIRST**

Verified: caps `kRegistryBudget`/`kReduceBudget`/`kCertificateBudget`
and `kMaxExponent`/`kMaxLeaves`/`kMaxBases` at
`src/algebra/rational_reduce.cpp:13-18`; cap hits (`too_big`,
`kMaxBases`) reported as `InvalidArgument` /
`"outside_polynomial_domain"` at `:288-292, :318-322`; certificate
failure reported as `InvalidArgument` / `"rebuild_failed"` at
`:410-413`; switches at `:36` (`collect_product_factors`) and `:140`
(`distribute_sums`); per-base fresh `base_budget` at `:330`.

Line numbers in the doc are systematically ~10–25 out (caps cited as
`:28-33`, too-big as `:313-318`, certificate as `:397-400`).

Why test-first: the doc lumps *all* `InvalidArgument` /
`outside_polynomial_domain` sites together, but they are not all caps:
`canon_rational_form` failure (`:283-286`) and `parsed.ok` failure
(`:297-301`) are genuine non-polynomial/domain failures, while
`too_big` and `kMaxBases` are declared wave-1 policy caps — and the
code itself comments "cotas da onda 1 são domínio declarado"
(`:292`). Re-labelling caps as `BudgetExhausted` changes a pinned
contract and needs an owner decision plus a per-site audit and a
failing test that distinguishes cap-hit from domain-failure before
any relabel. The certificate → `NotProven` change is sound and can
land independently, once E-01's `NotProven` exists (it does not yet —
see dependencies).

### §13 — `simplify.cpp` — S-03 + T-05 (C-03/T-09) — **ACCEPT-WITH-CHANGES**

Verified: `choose_searched` returns `Expression()` when
`search.truncated` (`src/algebra/simplify.cpp:723-726`);
`simplify_report` runs `build_candidates` a second time only when
`simplify_recursive` returned null (`:1014-1029`); `RewriteFunctor`
is a function pointer + `void* context`
(`include/symmath/algebra/simplify.hpp:45-47`); cached presets are
`static const` vectors at `:606-620` and `build_candidates` adds a
separate hypothesis-guarded `rational_form_candidate` path when
`!assumptions.empty()` (`:645-651`); `contains_undetermined_zero_power`
exempts `positive(u)` but not `nonzero(u)` (`:95-117`, DEC-09=A);
pass cap 4 (`:856`) and depth cap 32 (`:837`).

Correction: the doc says `simplify_report` "runs `simplify_recursive`
again"; it does not — it re-runs `build_candidates` (a single-node
search, not the recursive simplify). The wasted-work claim stands,
the mechanism is misstated. Citation drift is large here
(`choose_searched` cited as `:790`, actually `:723`;
`default_rewrite_functors_cached` as `:640`, actually `:606`;
`rational_form_candidate` as `:148`, function starts `:119`).
`SimplifyOutcome` must preserve the current observable contract:
`simplify_report` only surfaces `ResourceLimit` on the null path
(`:1025-1026`) and `candidate_forms` deliberately returns the
partial list ("observable pelo tamanho", `:788-792`) — the outcome
type must not change either without a pinning test.

### §14 — `simplify_detail.cpp` — T-19 + C-08 — **ACCEPT-WITH-CHANGES**

Verified: `rf_from_expr` switch at `:300` (live arms `Add`/`Mul`/`Pow`
after a `canon_polynomial` fast path at `:294-296` which the doc omits);
`atom_keys_of` sort+unique at `:260-267`; `shared_atoms` at
`:275-282`; `collect_atoms` returns `nullopt` on empty at `:168-175`,
with the two special-case workarounds in `polynomial.cpp:54-62` and
`rational.cpp:55-64` (plus a third in `structural.cpp:329-335`);
`rf_to_expr` returns `number(0)` for a zero numerator at `:551`.

Correction: `rf_reduce`'s first two stages (monomial common factor at
`:517-522`, constant gcd at `:525-530`) are unconditional, not
"silent skips"; only the third stage (univariate gcd, `:532-545`) is
guarded. The concern is real but narrower than stated. All four
atom-key sites (`polynomial.cpp:141`, `rational.cpp:116`,
`simplify_detail.cpp:260`, `trigonometric.cpp:871`) already sort
before `unique` — verified — so C-08 is consolidation, not a bug fix,
and should consume internal T-19's `AtomRegistry` design
(`docs/architecture/modules/internal.md` §3) instead of inventing a
parallel `DistinctAtomSet`.

### §15 — `simplify_detail.hpp` — T-19 (+ T-04, E-02) — **ACCEPT-WITH-CHANGES**

Verified: `RatFn { CanonPoly num; CanonPoly den; }` bare at `:93-96`;
`degree_in` / `poly_degree_in` return `-1` when absent at `:54, :78`;
`Tagged` raw `const char* reason` at `:204-208`;
`rf_reciprocal` precondition comment at `:119-121`. Accept the
`RatFn` invariant and `optional` sentinel changes.

Reject the render-order C-01 increment (see sub-increment list) and
flag a dependency the doc misses: `poly_degree_in` is called with
`-1` semantics in `polynomial.cpp:751`
(`std::max(poly_degree_in(...), 0LL)`) and `degree`/`exponent`
(`:729-741`), so changing the return type touches the tri-state
`DegreeResult` whose `-1` default the doc elsewhere praises. Audit
call sites first; do not present the sentinel removal as header-only.

### §16 — `structural.cpp` — T-09 + E-03 (+ C-07) — **ACCEPT-WITH-CHANGES**

Verified: `fold_linear` returns `Expression()` (present in the
`optional`) for non-finite `approx_acc` at `:623` (function at
`:602-612`); `fold_rat_int_pow` returns `nullopt` for `0^0` at
`:624` and `Expression()` for `0^negative` at `:635`;
`fold_pow`'s zero-exponent block re-derives zero-ness for rational,
approximate and complex bases (`:658-680`) and returns `nullopt` for
`0.0^0.0` at `:672`, `Expression()` for non-finite at `:677`;
`eval_numeric_node` switch at `:931`; `split_fraction` atom-free
workaround at `:329-335`; `replace_deep` at `:101-218` has no budget
or depth bound.

Correction: the absence shapes are not all equivalent at the public
face. `fold_linear` returning `nullopt` means "no child folds" and
`eval_add_or_mul` then **rebuilds** the node (`:815-830`), it does
not produce absence. The public collapse is real (both `Expression()`
and `nullopt` from a child become `Expression()` at
`:806-807`), but the doc's "three absence shapes" description of the
internal functions overstates the uniformity. The proposed
`EvaluationOutcome` must preserve the `has_free_symbol` identity
short-circuit at `:996-1003`. Also note the file *does* have a
`CanonBudget` for `split_fraction`/`collapse` (`:231, :315`) — the
unboundedness claim is specific to `replace_deep`, which is correct
as stated but should not be generalised to the file.

### §17 — `trigonometric.cpp` — T-23 + C-07 (+ C-08) — **ACCEPT-WITH-CHANGES**

Verified: `rebuild_with` recomputes `Node::depth` by hand with a
`uint16_t` cast and no overflow check at `:37-45`;
`addition_formula`'s `default:` calls `quotient_formula` at `:164`;
`addition_rule` gates on `fn_in_family(kind, kTrigExpansionMates)` at
`:173-178`; `EulerShape` at `:598`; `parse_euler` at `:716`,
`assemble_trig` at `:755`; `to_trig_tree` calls `assemble_trig` twice
at `:807`; `monomial_content` at `:871-930` (sort+unique at
`:878-880`); `trig_factor_labeled` maps budget cut to
`ResourceLimit` at `:989-993` and non-trig surface to
`InvalidArgument` at `:959-963`.

Corrections: the doc's line anchors are badly off for this section
(`parse_euler` cited as `:562-600`, actually `:716`; double assembly
as `:826-827`, actually `:807`; `rebuild_with` as `:28-40`, actually
`:37-45`; `monomial_content` as `:880-930`, actually `:871-930`).
Substance corrections: every non-{Sin,Cos,Sinh,Cosh} `FnKind` is
explicitly listed falling through to `default:` (`:108-163`), so a
new kind does not silently hit the quotient formula — it first needs
a catalog entry (`kTrigExpansionMates`) and an explicit case; the
guard is stronger than the doc presents. The depth-overflow claim is
plausible but unproven: no evidence in the doc shows a tree reaching
`depth == 65535` through the parser. **Needs a test** before the
cast is treated as a live bug rather than a latent one.

Gap: §17 never analyses `power_expand` (both overloads, `:1180-1194`)
or `function_expand` (`:1168`), although the header face's lying
`bool allow_conditional` overload is already flagged in
`include-others.md` §9 (trigonometric.hpp). The section's "What it
does" mentions `power_expand` and then drops it.

### X-07 — algebra property/oracle matrix — **ACCEPT-WITH-CHANGES**

Most oracles exist: `groebner_verify` with
`GroebnerVerification::Valid` (`src/algebra/groebner.cpp:1512`);
`canon_rat_functions_equal` (`src/algebra/rational.cpp:567`,
`src/algebra/rational_reduce.cpp:410`);
`square_free_decomposition`'s recomposition check is already a
runtime gate (`src/algebra/polynomial.cpp:1367-1375`).
`tests/harness.hpp` and `tests/algebra_*_test.cpp` exist as the
proposed home.

Changes required: `expand(factor(p)) ≡ p` is false as stated for
arbitrary `p` — `factor()` returns the input on failure
(`src/algebra/factor.cpp:285-288`) and publishes irreducible
remainders on non-budget aborts, so the property needs the
precondition "factorization completed" (use `factor_list_report`
success / `Factorization::complete` once T-20 lands) and a canonical
comparison, not structural equality. The squarefree row duplicates
an existing runtime gate unless it tests the gate's failure mode
(e.g. by mutation). The `exp_to_trig(trig_to_exp(e)) ≡ e` row needs
the generator to define the *image* of `trig_to_exp`, not arbitrary
expressions. And the `CanonPoly` commutativity/associativity/gcd
row is already X-01 in `docs/architecture/TEST_STRATEGY.md` — merge,
do not re-mint. X-07 (algebra) is distinct in content from
X-07 (internal, dispatch completeness) and X-07 (engine, property
matrix) but collides in ID; renumber in the global registry.

## Problems found

### A. Factually wrong (claim → source reality)

| # | Doc claim | Source reality |
|---|---|---|
| F-1 | Header: pre-existing modifications to `parity.cpp`, `simplify_detail.cpp`, `structural.cpp` preserved | `git status --short` at review start: no tracked modifications at all. |
| F-2 | New IDs `T-18…T-23, C-07/C-08, S-09/S-10, P-05, X-07` are "next free ranges" / not colliding | 9 of 12 collide: `ADDENDUM_PER_FILE.md` index — T-18 (algebra/internal/engine), T-19 (algebra/internal), T-20 (algebra/internal), T-21 (algebra/internal), S-09 (algebra/internal/engine), S-10 (algebra/engine), C-07 (algebra/internal/engine), P-05 (algebra/internal/engine), X-07 (algebra/internal/engine). Only T-22, T-23, C-08 are unique. The doc accounts for T-13…X-06 being taken but not for engine/internal also taking T-18 onward. |
| F-3 | §2: "four call sites" for `merge_power_factors` | Two: `arith_fold.cpp:719`, `expand.cpp:383`. |
| F-4 | §7: `factor_report` "re-runs the whole factorization", "pays for it twice" | One call to `factor_polynomial` at `factor.cpp:104`. |
| F-5 | §9: five `decompose_fraction` `nullopt` shapes | Four sites: `parity.cpp:29, 45, 54, 58`. |
| F-6 | §10: third `budget.limit + 1` guard in `squarefree_classes` at `:1317` | `:1317` is the Sylvester grid loop; `squarefree_classes` (`:1277`) uses `primitive.size() + 2`. |
| F-7 | §11: `frontier_of` at `:545-551`; `apart_tagged` reasons at `:508, :516` | `frontier_of` at `rational.cpp:476-479`; `:508/:516` are the `apart`/`cancel` pure-face wrappers; `rebuild_failed` sites are `:453, :468`. |
| F-8 | §12: caps at `:28-33`, too-big at `:313-318`, certificate at `:397-400` | Caps at `rational_reduce.cpp:13-18`; too-big at `:288-292`; certificate at `:410-413`. |
| F-9 | §13: `simplify_report` "runs `simplify_recursive` again" | It re-runs `build_candidates` (`simplify.cpp:1024`), not `simplify_recursive`. |
| F-10 | §15: render orders diverge (`ef::rebuild` `:735`, `canonical_c`, `render_rational_poly`) | `ef::rebuild` and `render_poly` both use `DegreeDesc` (`expand_factor_detail.cpp:743`, `simplify_detail.cpp:134`). |
| F-11 | §17: `parse_euler` at `:562-600`; double assembly at `:826-827` | `parse_euler` at `trigonometric.cpp:716`; double assembly at `:807`. |
| F-12 | §5: `factorize` called from `factor.cpp (×3)` | `factor.cpp:81, 305` — twice, plus `rational.cpp:214`, `trigonometric.cpp:985`. |
| F-13 | §3: `WalkCtx` budget/depth cited at `:31-36, :446` | `WalkCtx` at `complex.cpp:33-37`; `:446` is the `distribute_conjugate` template. |
| F-14 | §6: `reciprocal` call sites "3 in this file's TU" | Two, both in `factor.cpp:161, 349`; definitions at `expand_factor_detail.cpp:707, 715`, not `:681-700`. |
| F-15 | §1: `route_fold_term` fallback at `:176` is a budget cut | Fallback at `arith_fold.cpp:189-195` is on any `canon_polynomial` failure, commented as domain. |
| F-16 | §2: ROM-08b at `:118-121` says capturing callers cannot exist | Comment at `arith_fold.hpp:97-101`: capturing callers must keep state alive / keep their own wrapper. |
| F-17 | §16: `fold_linear` `nullopt` is one of three "absence shapes" | `nullopt` from `fold_linear` leads to node rebuild (`structural.cpp:815-830`), not absence. |

Most of these are citation drift, not inverted analysis — the
observations behind them are usually right. But F-2, F-4, F-6, F-10
and F-15 change what a reader would do if they trusted the line.

### B. Unproven / unvalidated assertions

- **No failing test is cited for any proposal.** Every "short-term
  impact: behaviour-neutral" claim (C-07, T-18, T-20, S-09, P-05,
  T-23) is a promise, not a measurement. `docs/critical-analysis/
  CRITICAL_ANALYSIS.md` §3 already flags this pattern for the four
  preserved module docs; algebra repeats it. The PROMPT's
  test-first rule ("confirm with a failing test before implementing
  any P0") is honoured in §4/§8/§10/§12 only by my verdicts, not by
  the doc.
- **`rebuild_with` depth overflow** (§17): the `uint16_t` cast at
  `trigonometric.cpp:44` is real, but no input reaching depth 65535
  is exhibited. Latent, not proven.
- **`coeff_inv` GF(0) behaviour** (§8): the doc says it "assumes
  `a.mod != 0` with no check". In fact Euclid on `old_r = 0` returns
  a value (not a trap); whether that value is ever observable (the
  only caller is `coeff_div`, on leading terms that are non-zero by
  invariant) is unproven. The invariant is unstated, which is a real
  concern, but the doc's implied "trap" is not established.
- **"All currently sort first (verified by reading)"** (cross-cutting
  §4): true for the four atom-key sites I opened; it is not a proof
  about every `std::unique` in the module (e.g. `expand_factor_detail`
  and `groebner` have their own dedups the doc does not inventory).
- **"No file is a no-proposal file"** (tracker): this is a
  methodological smell, not evidence. Forcing one proposal per file
  produces the weakest increments in the doc (§6 `try_reciprocal`,
  §15 render-order). The PROMPT explicitly requires a justified
  "no proposal" instead of filling every row — the original analysis
  never used that escape hatch.

### C. Duplicated

**Within `src/algebra/` (correctly identified by the doc, noted here
so the unifier does not double-count):** exhaustive switches,
atom-key sort+unique, monomial-content extraction, `0^0` guards,
`collect_atoms` empty-map workarounds, three `RatFn`/`KFrac`/
`RationalSlice` representations, three completeness bools
(`Factorization::complete`, `ExpansionReport::complete`,
`SimplifyOutcome::complete`).

**Duplicated against other modules / baseline catalogues (missed by
the doc):**

| Algebra proposal | Already proposed elsewhere | Action |
|---|---|---|
| C-07 dispatch tables (§§1, 4, 14, 16, 17) | core C-05 single `NodeIdentity` dispatch table (`core.md` §21); internal C-07 binder/ast_args; engine C-07 `definitions`/`rules` | One registry (C-05) + per-consumer tables. Do not mint three "single table" designs. |
| S-09 `BudgetLedger` (§§1, 3, 12) | internal S-09 `CanonBudget::lease`/`BudgetLease` (§35–36); engine S-10 `ResourceLimits` as passed value; baseline T-12 `ResourceBudget` | Extend `CanonBudget`; delete `BudgetLedger`. |
| T-19 `RationalFunction` (§§10, 11, 14, 15) | internal §36 `CanonRatForm` factory (den ≠ 0); internal T-18 `CanonResult` for `canon_polynomial` | Decide owner: `CanonRatForm` factory vs new algebra type. |
| P-05 `ParityProof` (§9) | `include-others.md` §5 parity.hpp: P-03 + T-06 + T-10 `GateReport`/`ProvenParity` | Merge; use the header shape. |
| T-09 zero-power consumers (§§1, 13, 16) | baseline T-09 `PowerClass`; internal §39 `power_rules` T-09; core `equivalence` T-09; engine §5 T-09 | Single owner; algebra sites are consumers. |
| C-03 zero-policy (§§1, 13) | baseline C-03 `ZeroPolicy` (`TYPES_AND_STATES.md:332-337`), which already cites algebra | Consume, do not re-propose. |
| §8 groebner (header side) | `include-others.md` §4: `GroebnerLimits`/`GroebnerDomain` T-04, `GroebnerResult` T-05/T-06 | Land together. |
| §17 `power_expand` (omitted) | `include-others.md` §9 trigonometric.hpp: lying `bool allow_conditional` overload | Add to §17 or cross-reference; currently a gap. |
| §14 `DistinctAtomSet` (C-08) | baseline T-03 `DistinctSet`; internal T-19 `AtomRegistry` (§3) | Instance of T-03 keyed on the registry, not a new owner. |
| X-07 `CanonPoly` row | baseline X-01 (`TEST_STRATEGY.md`) | Merge. |
| S-03 strategy records (§§4, 13) | baseline S-03 + E-03 `AttemptResult` | One attempt shape; algebra's three `complete` bools should become it. |

### D. Conflicting / dependencies the doc does not surface

- **E-01 does not exist in code.** `FailureKind` has four values
  (`include/symmath/core/failure.hpp:38-44`); `BudgetExhausted`,
  `NotProven`, `Incomplete` appear only as sketches in
  `ERROR_TAXONOMY.md` §E-01. Yet §§3, 4, 5, 7, 11, 12, 17 use them
  as if assignable, and E-01 also requires `failure_matrix.hpp`
  registration ("literals pass through the matrix first"). No algebra
  proposal using a new kind is implementable until E-01 lands, and
  the doc never states that ordering globally.
- **Wrong kind for partial-but-published results.** §§4 and 17 map a
  fallback/irreducible-remainder publication to `BudgetExhausted`;
  E-01 defines that case as `Incomplete` ("partial result published;
  completeness not established"). §4's own `complete=false` sketch
  needs `Incomplete`, not `BudgetExhausted`.
- **Completeness as `bool` vs derived proof.** T-20, §4 and §13 all
  introduce `bool complete`/`bool truncated`, while the house thesis
  (P-01/P-02, T-06) is that completeness is *derived* from a count
  or a `GateReport`. The three new bools contradict the thesis they
  invoke.
- **§10 praises `degree`'s tri-state while §15 attacks its `-1`
  sentinel.** `DegreeResult.degree` defaults to `-1`
  (`include/symmath/algebra/polynomial.hpp:109`). The doc cannot
  present the tri-state as the template and the sentinel as the
  defect without saying the tri-state must be rebuilt on
  `optional`.
- **`FailureKind::None` default vs E-05.** §7 correctly flags
  `FactorListReport::failure = NotSupported` (`factor.hpp:60`), but
  §9's `ParityReport` has the same shape (`failure = None` while
  `kind == Unknown`, `parity.hpp:41-45`) and §10's
  `SquareFreeResult` defaults to `NotSupported`
  (`polynomial.cpp:1330` comment). The doc treats these as three
  separate finds instead of one E-05 sweep.
- **ID claim vs ADDENDUM.** The doc's "reuses only the base
  catalogue" is true; its "allocates new IDs only from the next free
  ranges" is false globally (F-2). `ADDENDUM_PER_FILE.md` §"central
  warning" already says: cite as `ID (module)`, never as a bare ID,
  and do not implement until renumbering. The algebra doc's
  allocation table should have been qualified the same way.

## Unification candidates (for the unifier)

| # | Algebra ID / section | Other module + ID | What to merge |
|---|---|---|---|
| U-1 | C-07 (§§1, 4, 14, 16, 17) | core C-05; internal C-07; engine C-07 | One `NodeIdentity` registry; algebra tables are views of it. Renumber the bare ID. |
| U-2 | S-09 BudgetLedger (§§1, 3, 12) | internal S-09 (lease); engine S-10; baseline T-12 | `CanonBudget::lease` + `exhaustion_kind()`; delete `BudgetLedger`. |
| U-3 | T-19 RationalFunction (§§10, 11, 14, 15) | internal §36 `CanonRatForm` factory; internal T-18 `CanonResult` | Choose one num/den owner. `KFrac`/`PVoly`/`RatFn`/`RationalSlice` migrate behind an X-07 oracle. |
| U-4 | P-05 ParityProof (§9) | include-others §5 (P-03 + T-06 + T-10) | Single `GateReport`-backed `ParityReport`/`ProvenParity`; delete `ParityProof`. |
| U-5 | T-18 PowerMergePolicy (§2) | internal T-18 `CanonOutcome`; engine T-18 `StopRecord` | ID collision only — concepts disjoint. Renumber; borrow engine T-18's stop-record vocabulary for S-09. |
| U-6 | T-20 Factorization (§§5–7) | internal T-20 `GaussianRational`; linalg S-11 `FactorizationStatus` (name only) | ID collision only. Factorization completeness → `GateReport`, not `bool`. |
| U-7 | T-21 FieldElement (§8) | internal T-21 `RealSignVerdict` | ID collision only. |
| U-8 | S-10 GroebnerComputation (§8) | engine S-10 `ResourceLimits`; include-others §4 groebner header | RAII owner for `Ctx` only; limits/domain stay with the header proposal (T-04/T-05/T-06). |
| U-9 | T-09 / C-03 consumers (§§1, 13, 16) | baseline T-09 `PowerClass`, C-03 `ZeroPolicy`; internal §39 | One classification table + one zero-policy parameter; algebra calls them. |
| U-10 | C-08 DistinctAtomSet (§§14, 17) | baseline T-03 `DistinctSet`; internal T-19 `AtomRegistry` | `DistinctSet` keyed on the registry. |
| U-11 | X-07 (§11 + cross-cutting) | internal X-07; engine X-07; baseline X-01 | One property-matrix programme per domain; renumber bare ID; merge the `CanonPoly` row into X-01. |
| U-12 | S-03 / T-05 strategy outcomes (§§4, 13) | baseline S-03; E-03 `AttemptResult` | One attempt shape carrying `GateReport`; replace three `complete`/`truncated` bools. |
| U-13 | E-01/E-02/E-05 sweeps (§§3, 5, 7, 11, 12) | baseline `ERROR_TAXONOMY.md` | Land E-01 (`FailureKind` extension + `failure_matrix.hpp`) before any algebra kind change. |

## Coverage gaps: files / concerns with no or only generic analysis

All 17 files have a section, but the following are thin or missing
despite being visible in the code I opened:

- **`trigonometric.cpp` — `power_expand` / `function_expand`**
  (`:1168-1194`): named in "What it does", no concern, no proposal.
  The lying `bool allow_conditional` overload is already documented
  in `include-others.md` §9; §17 should at least cross-reference it.
- **`expand.cpp` — `piecewise_expand` report absence**
  (`:906-910`): praised as careful, but the S-03 proposal does not
  name it as a strategy that should record "structural descent"
  (cf. include-others S-12's `StructuralDescent`).
- **`groebner.cpp` — `groebner_verify` itself** (`:1512-1630`):
  only used as an X-07 oracle; its own `GateReport` gap
  (`include-others.md` §4) is not analysed in §8.
- **`polynomial.cpp` — inspection faces** (`coefficient`,
  `coefficient_list`, `monomial_list`, `terms_list`, `exponent`,
  `:683-745` region): no concern beyond the `degree` tri-state.
  Whether they should share the `DegreeResult` tri-state pattern is
  never asked.
- **`simplify_detail.cpp` — `as_linear`/`linear_root`,
  `collect_denominators`, `poly_gcd`**: no concern. `poly_gcd`'s
  `budget.limit + 1` guard (`:497`) is a fourth instance of the
  pattern §10 flags, unmentioned in §14.
- **`simplify_detail.hpp` — `LinearForm` slope precondition**
  (`:182-200`): `linear_root` divides by `slope` on a comment-only
  precondition, the same class as §6's `reciprocal`, unflagged.
- **`structural.cpp` — `GuardedExpression` substitution and
  `part`/`first`/`last`/`part_path`**: no concern at all; only
  `split_fraction`, `n_evaluate`, `replace_deep` are analysed.
- **`arith_fold.cpp` — notable-value evaluation**
  (`trig_pi_value`, `inverse_trig_value`, `lambert_self_identity`):
  named in "What it does", no concern (budget, fallthrough, or
  assumption handling).
- **`complex.cpp` — `lit_of_depth` vs `WalkCtx` conflation**: §3
  treats the three caps as one budget problem (see §3 above); the
  section does not separate the two faces' budgets.

No file is entirely absent from the doc, and no section is a pure
`—`/`see module doc` stub (the How-to-read rules were followed in
form). The gaps are unanalysed *functions within* analysed files,
plus the tracker-level claim that every file was read completely,
which this review cannot corroborate.

## Open items

1. **Global ID registry (blocking).** Renumber T-18…T-23, C-07/C-08,
   S-09/S-10, P-05, X-07 into one registry; until then cite every
   algebra proposal as `ID (algebra)` and do not implement any of
   them under a bare ID. (`ADDENDUM_PER_FILE.md` §"central warning".)
2. **E-01 first.** `FailureKind` extension + `failure_matrix.hpp`
   registration before any §3/§4/§5/§7/§11/§12/§17 kind change.
   Decide `BudgetExhausted` vs `Incomplete` for fallback publication.
3. **T-06/`GateReport`/`GateId` do not exist in code.**
   `docs/architecture/TYPES_AND_STATES.md:138-158` is a sketch only.
   P-05, T-20 completeness, §12 certificate and §13 `SimplifyOutcome`
   all depend on it; define the `GateId` registry once.
4. **Owner decision: `RationalFunction` vs `CanonRatForm` factory**
   (U-3) and **`BudgetLedger` vs `CanonBudget::lease`** (U-2).
   Both are currently two designs for one owner.
5. **Pinning tests before NEEDS-TEST-FIRST units land:** §4 partial-
   expansion behaviour; §8 `groebner_verify` oracle over QQ/GF(p);
   §10 `KFrac`/`pv_leading_is_rational` unreduced-shape dependence;
   §12 per-site cap-vs-domain audit.
6. **Undecided face disagreements:** `factor_report_impl` discards
   an aborted factorization while `factor_list_report` publishes it
   (`factor.cpp:108-111` vs `:311-314`) — pick one. `DegreeResult`
   `-1` default vs §15 sentinel removal.
7. **Missing analyses:** `power_expand`, `piecewise_expand` report,
   `groebner_verify`, `poly_gcd` guard, `LinearForm` precondition,
   `GuardedExpression` substitution (see Coverage gaps).
8. **Verify the "all read completely" claim** independently (or
   downgrade it to "cited ranges verified") — the citation drift
   documented in F-3…F-17 suggests the original chunked reading did
   not include a line-number spot-check pass.

## Final tally

- Proposals reviewed: **18** (17 file sections + X-07 cross-cutting).
- Verdict counts: **1 ACCEPT, 13 ACCEPT-WITH-CHANGES, 4 NEEDS-TEST-FIRST,
  0 REJECT** at unit level; **4 sub-increments REJECTED** (new
  `BudgetLedger` type, `try_reciprocal`, §15 render-order claim,
  `OrderedPoly` template as first step).
- Problems found: **17 factual/citation errors** (F-1…F-17), **5
  unproven assertions**, **18 duplication points** (7 internal to
  `src/algebra`, 11 against other modules/baseline catalogues),
  **6 conflicts/dependencies**, **9 coverage gaps**.
- Unification candidates: **13** (U-1…U-13), of which U-1, U-2, U-3,
  U-4, U-11, U-12 require a design decision before implementation.
