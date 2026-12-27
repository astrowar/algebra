# Critical review — `src/solver/` module only

## Scope and method

- **Only output of this review:** `docs/critical-analysis/reviews/solver.md`.
  No production/test code and no existing `docs/architecture/` file was
  modified. `git status --short` was run first; the pre-existing untracked
  entries (`coverage-asan/`, `tools/mutation/repl_results_*.json`,
  `docs/critical-analysis/reviews/`) were preserved untouched.
- **Method:** `docs/critical-analysis/PROMPT.md` read first, applied as
  specified: inventory first, evidence with `file:line`, no claim without
  reading the cited code, before/after + impacts + alternatives checked
  against the real source. Cross-checks used
  `docs/architecture/ADDENDUM_PER_FILE.md` and
  `docs/architecture/TYPES_AND_STATES.md`, plus `ERROR_TAXONOMY.md` and
  `TEST_STRATEGY.md` where solver proposals depend on them.
- **Inventory re-derived:** `find src/solver -type f | sort` = **18 files,
  14,961 LOC** (`wc -l`), matching `docs/architecture/modules/solver.md`
  header and `docs/architecture/trackers/src-solver.md` (18 rows, all
  `- [x]`). Tracker anchors were checked against the module doc sections.
- **Honesty on reading depth:** every `file:line` / range cited in the
  module doc was spot-checked against the real code (grep + targeted
  reads of the cited ranges; small files read in full, e.g.
  `ode_common.cpp`/`.hpp`, `cardano_detail.hpp`, `solve_detail.hpp`,
  `trig_solve.hpp`, `ode_special.hpp`). **Full-file read is NOT claimed**
  for the large files (`ode_exact.cpp` 3,435 LOC, `ode_classify.cpp`
  1,553, `solve.cpp` 2,829, `ode_special.cpp` 1,523, `trig_solve.cpp`
  1,010, `solve_detail.cpp` 1,039, `cardano_detail.cpp` 857). Verdicts
  below rest only on the cited ranges and grep evidence; where a claim
  needed code outside a cited range, that is flagged as unproven rather
  than assumed.
- **Counting convention:** 19 proposal instances = 18 file sections,
  counting §14's `S-03+T-02` and its separately-registered `X-06` as two
  instances, and §6/§7's `C-05` (`.cpp` + header) as two instances of one
  ID. Secondary IDs mentioned inside a section (e.g. §2's `E-03/T-06`
  note, §8's `T-02/C-02/E-01`) are assessed inside the parent proposal,
  not counted separately. The registry lists 25 reused IDs + 7 "new" IDs.

## Verdict summary

| Verdict | Count | Proposals |
|---|---|---|
| ACCEPT | **1** | §11 `ode_special.hpp` no-proposal |
| ACCEPT-WITH-CHANGES | **16** | §1 T-13, §2 C-04, §3 T-07, §4 T-14, §5 S-06, §7 C-05 (header), §8 T-11/T-06/S-02, §9 C-01+C-05, §10 T-08+C-05, §12 T-16, §13 T-12+E-03, §14 S-03+T-02, §15 T-04+T-12, §16 T-01/T-02/T-04, §17 T-15, §18 E-02 |
| REJECT | **1** | §14 X-06 (no proposal body exists) |
| NEEDS-TEST-FIRST | **1** | §6 C-05 (single residual-zero oracle) |

**ID-level verdict (separate from content): all 7 "new" IDs are REJECT as
numbered** — `T-13`, `T-14`, `T-15`, `T-16`, `C-05`, `S-06`, `X-06` all
already name different proposals in other modules (see P-1). Content
accepted-with-changes above is conditional on global renumbering. The
25 reused IDs are baseline IDs; several solver sketches diverge from the
baseline definitions (see F-11/F-12), which is a unification item, not a
new-ID collision.

---

## Per-proposal verdicts

### §1 `algebraic.cpp` — T-13 `AlgebraicWitness` — **ACCEPT-WITH-CHANGES**

Verified: `equals` at `algebraic.cpp:129-133` does require both
`polynomial_` and `lower_ == other.lower_ && upper_ == other.upper_`;
`kIsolationDepth = 80` at `:17`, used `:85`; `kSeparationBudget = 512`
at `:208`; `algebraic_compare` copies into `working_left`/`working_right`
at `:206-207` and returns `BudgetExhausted` at `:229`; `to_expression`
at `:119-127` relies on the comment that the leading coefficient is 1.
Problems: (1) the doc's motivating scenario — same polynomial, different
witnesses — is asserted, not evidenced: the file's own comment at
`:132` says the witness is *"testemunho determinístico idêntico"* and
`isolate_positive_root` is fixed-depth deterministic, so whether two
differently-built `AlgebraicNumber`s can ever differ in witness is
unproven (no caller or test was shown producing one; `equals` has one
caller, `algebraic_numbers_equal` at `:176-177`, and `algebraic_compare`
at `:200`). (2) The header half of the same defect is unaddressed:
`include-others.md` §44 shows `AlgebraicNumber()` default-constructs a
witness-less value and `equals` should be polynomial-only there too.
(3) `T-13` collides with `core` §2 `AssumptionVerdict` and `calculus`
`PathScopedTrail` (`ADDENDUM_PER_FILE.md` T-13). Renumber; merge with
`include-others.md` §44 (U-S1).

### §2 `cardano_detail.cpp` — C-04 sort-before-`unique` — **ACCEPT-WITH-CHANGES**

Verified: `std::unique` without preceding sort at `cardano_detail.cpp:506`
(`even_quartic_roots`), `:559` (`shift_roots`), `:580`
(`ferrari_from_resolvent_root`); contrast `:391` (`cubic_multiple_roots`)
does `small_sort` first. `append_y_roots` returns a bare `bool` at
`:427`; `even_quartic_roots` at `:491-505` returns `nullopt` for
non-even input, complex-`y` failure, and `sign_unknown && real_only`;
caller is `solve.cpp:316-321` (`quartic_stuck_set` falls through to
Ferrari/factorization).
Problems: the claim that `:506` is a latent bug because the two
quadratic root lists "happen to interleave identically" is **unproven**.
`quadratic_roots` (`solve_detail.cpp:119-153`) returns roots in a
documented ascending order, and each `x` is derived injectively from a
distinct `y` (±√y), so duplicates at `:506` are unlikely to be
non-adjacent; the real exposure is `:559`/`:580`, where two independent
quadratics can share a root non-adjacently. The proposal's fix (sort or
`DistinctSet`) is safe and cheap, but the doc must not assert a bug at
`:506` without a counterexample polynomial. Secondary `E-03/T-06`
`AttemptResult` for `even_quartic_roots` is directionally right (the
three `nullopt` causes are real) but names no `GateId`s and does not
reconcile with `TYPES_AND_STATES.md` T-06's `GateResult` (whose
`GateId`/`GateStatus` are themselves undefined there).

### §3 `cardano_detail.hpp` — T-07 `DeflationAttempt` — **ACCEPT-WITH-CHANGES**

Verified: `RationalTriedSet` is `flat_ordered_map<Rational, Rational>`
at `cardano_detail.hpp:33`; `probe_rational_root` takes
`const RationalTriedSet& tried` at `:50-51`; `find_roots` declares
`tried` inside the loop at `solve.cpp:447`; `certify_polynomial_structure`
declares it before its `while` loop at `cardano_detail.cpp:719` and
inserts found roots at `:728`.
Problems: (1) Factual error — the doc claims call sites write
`tried.insert({*probe.root, *probe.root})` at "`solve.cpp:447` area";
`solve.cpp:447` is only the declaration. The only `tried.insert` callers
are `cardano_detail.cpp:728` (and `probe_rational_root`'s internal
`emitted` set at `:239`). (2) The lifetime rationale is misdiagnosed:
`certify_polynomial_structure`'s accumulation is arguably intentional
(it probes a deflated polynomial, and skipping already-found roots does
not change its `PolyStructure` outcome, since `found_rational_root`
already records the hit); it is not the pre-fix `find_roots` defect,
which was re-probing a deflated residual with a stale tried set.
Declaring a scope defect without showing a wrong `PolyStructure` result
is unproven. The RAII pattern itself is sound (and matches
`TYPES_AND_STATES.md` T-07), but the sketch must state that
`certify_polynomial_structure`'s semantics are preserved, not just
"fresh tried per attempt". `PolyStructure` (`:174-180`) conflating
proven facts with `Capped`/`UnprovenAtThisDegree` is correctly observed.

### §4 `numeric.cpp` — T-14 `NumericProjection` — **ACCEPT-WITH-CHANGES**

Verified: `purely_real` computed and `continue`d past complex witnesses
at `numeric.cpp:153-155` (no count/flag); first-failure-only aggregation
at `:149` (`aggregate == FailureKind::None` guard); `interval_of`
returns a default-constructed `BoundedValue` at `:44-54`;
`definite_integral` returns a bare default `absent` at `:208`.
Problems: (1) Line/range error — `bracketed_root` is at
`numeric.cpp:168-194`, `NoBracket → InvalidArgument` at `:185-188`;
the doc's "`numeric.cpp:189-205`" starts after the relevant branch and
ends in `definite_integral`. (2) The "silently dropped" framing
overstates: the code comments at `:151-152` state the real-only
projection is deliberate ("nunca se descarta o im em silêncio" is the
comment's own wording, and the check does not discard `im` from a
witness it publishes — it skips non-real roots entirely). The real
defect is the missing *count*, which the proposal fixes; the doc should
say so. (3) `T-14` collides with `core` §1 `CostVerdict/FootprintReport`
(`ADDENDUM_PER_FILE.md` T-14). (4) Unmerged duplicate: `include-others.md`
§45 proposes `T-04 + E-05` for the same `BoundedValue`/
`BoundedRootsOutcome` defaults in `include/symmath/solver/numeric.hpp`;
the solver doc's secondary E-05 note does not cite it (U-S2).

### §5 `ode_classify.cpp` — S-06 classification decision value — **ACCEPT-WITH-CHANGES**

Verified: detectors take `OdeClassificationResult& out` and set both
`out.ok` and `out.reason` — `decide_ode_class_direct` `:755` (sets at
`:774-775`, `:796-797`), `decide_ode_class_cauchy_euler` `:815` (sets
`:866-867`), `decide_ode_class` `:879` (sets `:918-919`, refusal-only
`out.reason` at `:886-894`); `cond_nonzero` is a side field, set only at
`:803`; fallback keyed on `!out.ok` at `ode_classify.cpp:1548`. The
`OdeClassificationResult` shape (`ok`, `reason`, `spec`, `cond_nonzero`)
is at `include/symmath/solver/ode_exact.hpp:144-149`.
Problems: (1) The sketch's `accepted()` — `spec.kind != OdeClass::Unspecified`
— is unvalidated: no check was shown that every successful detector
sets a non-`Unspecified` kind and every refusal leaves it `Unspecified`
(the refusal branches at `:886-894` do not touch `spec`). (2) The sketch
mixes return shapes (`std::optional<ClassificationDecision>` in prose,
plain `ClassificationDecision` in code) without deciding which. (3) The
claim that `CoefficientUnsupportedForm` vs `OrderOrTermUnsupported` is
"chosen by `all_rational` alone" was not re-verified at the tail of
`decide_ode_class` (`:1074` area shows the choice, but the full branch
context was not cited). (4) `S-06` collides with `core` §13 (checked
`IdentifierGenerator` counter) and `calculus` (definite-integration
gate pipeline) — `ADDENDUM_PER_FILE.md` S-06 lists three meanings.

### §6 `ode_common.cpp` — C-05 single residual-zero oracle — **NEEDS-TEST-FIRST**

Verified: `residual_zero_basic` at `ode_common.cpp:29-34` is exactly the
two-strategy, no-domain, no-gate-record `bool` quoted; `nth_derivative`
at `:15-19` iterates `differentiate` `order` times with no budget;
`collect_ids` at `:42-46` appends to a caller vector with linear
`std::find`; `fresh_constants` at `:48-63` rebuilds `taken` per call.
Problems: the proposal's central short-term claim — "behaviour is
preserved because each strategy is tried in the same order" — is
**false for the strongest callers**. `ode_special.cpp:998-1011`
`proof_zero` deliberately does *not* fold into `residual_zero_basic`
(comment at `:1002-1003`: "força de prova deliberadamente distinta; não
fundir sem goldens") and adds domain rounds; `ode_exact.cpp:607-...`
`residual_is_zero` is a five-layer prover (simplify, `normalize_powers`,
`combined_coefficients_vanish`, `complex_expand`, equivalence oracle),
not a two-strategy wrapper. A single `prove_zero` oracle that is
"one" without first pinning, by golden/property tests, which strategy
closes which measured case risks silently weakening Airy/Bessel
verification. Also `nth_derivative`'s "huge `order` from an untrusted
spec" reachability is asserted, not shown — all callers pass
`spec.order`/`condition.order` from already-parsed specs. Do the
oracle only after a strategy×case test matrix exists (X-01/X-02);
renumber `C-05` (collides with `core` §21 payload-dispatch table,
`ADDENDUM_PER_FILE.md` C-05).

### §7 `ode_common.hpp` — C-05 header part — **ACCEPT-WITH-CHANGES**

Verified in substance: `residual_zero_basic` takes only
`const Expression& candidate`, `integrable_step` returns `bool`,
`collect_ids` takes an `out` vector, `fresh_constants` returns pairs.
Problems: line error — the declaration is at `ode_common.hpp:44`
(single line), not "`:48-53`"; the doc's range is off by 4. The header
proposal itself (additive `prove_zero` + wrapper) is low-risk; the risk
is entirely in §6's migration. This is the same ID as §6 and should be
reviewed/landed with it, not as an independent increment.

### §8 `ode_exact.cpp` — T-11+T-06+S-02 `OdeBasis`/publish — **ACCEPT-WITH-CHANGES**

Verified: `publish_basis` at `ode_exact.cpp:1791-1806` mutates
`SymbolicOdeResult&` and returns `bool`, clears `result.family` on
failure, sets `residual_verified = true` and `status = Generic` with
independence unproven (comment at `:1804`); callers clear
`result.constants` at `:2009-2014`. `BinomialProof` at `:1810-1819`
is a `bool is_pair` union; `binomial_basis` at `:1820-1863` returns
`basis.size() == n && proofs.size() == basis.size()` at `:1862`;
`characteristic_basis` at `:1426-1470` dedups via linear `processed_roots`
scan with `expr_equal`; `cardano_residual_is_zero` at `:1538-...` sorts
`others` by `format()` at `:1682-1690`. `ResourceLimit` appears 17
times (15 direct assignments + 2 ternaries at `:2005`, `:2327`) — the
doc's "grep count" phrasing is accurate only as a mention count.
Problems: (1) The sketch diverges from baseline `TYPES_AND_STATES.md`
T-11/T-05: it adds `PublishResult<VerifiedFamily>` and a `GateReport`
with `.basis_count`/`.independence` gates that baseline T-11 does not
define, and omits `publish_basis`'s actual `origin =
ProofOrigin::VerificationBySubstitution` assignment. (2) `euler_characteristic_basis`
(`:2588-2640`) was claimed to "duplicate the pairing logic without the
dedup" — spot-check confirms it has a `consumed` vector but no
`processed_roots`-style duplicate skip; the doc's consequence claim
(multiplicity-1 fallback) was not evidenced. (3) `T-11`'s "construction
asserts size == order" does not match current code, which checks at the
end of `binomial_basis`; making it a constructor invariant is the
proposal, but the doc presents it as if already a check. (4) Unmerged
duplicate: `include-others.md` §46 proposes `T-06 + P-01/P-02` on
`SymbolicOdeResult` (`GateReport proof`, `residual_verified()` derived,
`origin` derived) — the same publish surface; the solver doc never
cites it (U-S3). Effort L / high risk stands.

### §9 `ode_families.cpp` — C-01 + C-05 single-owner helpers — **ACCEPT-WITH-CHANGES**

Verified: `residual_zero` is a one-line wrapper at `ode_families.cpp:197`;
`fresh_constant_pair` at `:222-239` re-implements the
`IdentifierGenerator` loop, called only at `:310` and `:784`;
`ode_family_support_status` is a hand switch at `:84-130` and
`ode_support_status` re-derives from `failure`/`residual_verified` at
`:132-150`; `solve_exact_differential` maps failed exactness proof to
`NotSupported` at `:265-266` and failed residual proof to
`ResourceLimit` at `:286`.
Problems: (1) "two call sites each" is wrong for `residual_zero` — it
has ~15 call sites in this file (grep: `:265, 285, 297-298, 339, 369,
431, 488, 493, 521, 672, 749, 772, 792`, …). (2) The `ResourceLimit`
count "fourteen" is a mention count (13 assignments + the `switch`
case at `:138`); several of those 13 are genuine declared-range caps
(power-series terms/factorial at `:592, 647`), not proof failures —
the doc's blanket E-01 migration claim overgeneralizes. (3) The
long-term claim that support tables "can be generated from the same
registry that `ode_family_of_class` uses" has no evidence that such a
registry exists or that the two switches encode the same partition —
reject that sub-claim; keep the mechanical deletions. Deletions
themselves are behaviour-preserving (the loops are visibly identical
in shape to `fresh_constants`).

### §10 `ode_special.cpp` — T-08 (registry pattern) + C-05 — **ACCEPT-WITH-CHANGES**

Verified in substance: `RULE_TABLE` is a 4-entry constexpr table at
`:65-70`; `rule_index_of`, `kind_at`, `family_token` are three hand
switches/lookups over it; `proof_zero` at `:998-1011` is stronger than
`residual_zero_basic` (domain rounds, `PROOF_ZERO_EXTRA_ROUNDS`);
`AuditState` carries `ok`, `buckets`, `strays`, `budget` at `:828-837`;
`DistributeCtx` threads `spent`/`ok` at `:777`; `solve_airy_layer`
returns `std::pair<SymbolicOdeResult, bool>` at `:1425` and
`solve_special_ode` at `:1481` preserves the old `InvalidArgument`
contract when shape does not match.
Problems — citation errors (the pattern is right, the lines are not):
`rule_index_of` is at `:77`, not "`:100-115`"; `kind_at` at `:173`, not
"`:165-175`" (close); `family_token` at `:188`, not "`:178-182`";
`AuditState` at `:828`, not "`:900-910`"; `proof_zero` at `:998`, not
"`:1002-1035`". The sketch's `SPECIAL_RULES` already exists as
`RULE_TABLE` — the only real change is storing `SpecialFunction kind`
in the row, which is fine but smaller than presented. C-05
unification of `proof_zero` is NEEDS-TEST-FIRST for the same reason
as §6 (the `:1002` comment explicitly forbids folding without
goldens); the registry part alone is P2/S and safe.

### §11 `ode_special.hpp` — no proposal — **ACCEPT**

Verified: 24-line header, single declaration `solve_special_ode` at
`ode_special.hpp:20-24` (doc's range is correct), no types of its own.
The no-proposal justification is code-grounded: the shape-vs-proof
distinction is internal (`solve_airy_layer`'s `bool` at
`ode_special.cpp:1425`), and changing the header would not give the
`ode_exact.cpp` dispatch site new actionable information. The doc's
citations "`ode_special.cpp:1500-1510` area" / "`1490-1495` area" are
vague ("area") but the actual `ResourceLimit` sites at `:1473` and
`:1513` and `NotSupported` at `:1493-1495` are consistent with the
claim. One of only two sections with no ID — correctly, since the
defect is an internal `.cpp` concern already covered by §10.

### §12 `recurrence.cpp` — T-16 `QuadraticField<Q(√D)>` — **ACCEPT-WITH-CHANGES**

Verified: `QuadElem { Rational u, v; }` at `recurrence.cpp:143-145`;
`quad_add`/`quad_sub`/`quad_mul`/`quad_div` at `:147-161` thread
`const Rational& d`; `quad_div` returns `nullopt` on zero norm at
`:154-161`; `solve_quadratic_irrational` at `:165-238` tries
`simplify(substitute)`, then `simplify(expand(substitute))`, then
exact field evaluation, collapsing to `rule_verified` + `terms_checked`;
`kVerifyTerms = 12` at `:52`, `kMaxPeriodSearch = 64` at `:57`;
main-path verification at `:400-430` area does only the first two tries.
No other module proposes a quadratic-field type (grep of
`docs/architecture/modules/*.md` found this content only in solver),
so the *content* is unique. Problems: (1) `T-16` collides with `core`
§23 typed scalar payloads (`ADDENDUM_PER_FILE.md` T-16) — renumber.
(2) The sketch's `with_discriminant` invariant (`d > 0`, non-square)
matches the caller's guards at `:175` (`d.is_zero() || d.is_negative() ||
exact_sqrt(d)`), but the proposal does not say what happens to
`quad_to_expression`'s `d` threading, which is also part of the
current API surface. (3) "The Cramer/conjugate solve must be re-checked"
is stated as risk, but no alternative (keep free functions, type
`d` as a field-identity token) is actually evaluated against the
mixing concern — the alternatives section dismisses free functions
without addressing a cheaper `struct QuadElem` + `Rational d` pair
guard. Acceptable after renumbering; do not present as collision-free.

### §13 `root_isolation.cpp` — T-12 + E-03 — **ACCEPT-WITH-CHANGES**

Verified: `class Isolator` at `root_isolation.cpp:93`, members
`chain`, `evals`, `chain_ready`, `target`, `budget_exhausted` at
`:195-203`/`:282`; `ensure_chain` clears the chain and sets
`budget_exhausted = true` on bit-cap overflow at `:246-275`;
`count_checked` returns `nullopt` for evaluation-cap at `:236-244`;
`refused()` helper at `:64-74`; six `ResourceLimit` refusal sites
(`:115, 136, 145, 148, 309, 339`) all use the single
`RootIsolationRefusal::SturmOverBudget` reason.
Problems: (1) `half_of` is at `:206-210`, not "`:185-189`" (the
`value_or(value)` fallback is real, but the range is wrong).
(2) The sketch invents `SturmBudget`, `SturmAttempt`, `SturmNode`,
`isolate_node` — none of these appear in baseline T-12
(`ResourceBudget { nodes, iterations, depth }`) or E-03
(`AttemptResult`), and `RootIsolationOptions` (already a typed caps
struct in the public header) is ignored. (3) Unmerged duplicate:
`include-others.md` §49 proposes `T-06 + T-04` on
`root_isolation.hpp` (`ok()` ignoring `failure`, `point_exact`
duplicating `lo == hi`, unvalidated negative caps, `GateReport`
completeness gate) — the header half of exactly this proposal (U-S4).
(4) "X-04 fuzz seeds already exercise the boundaries" is unproven —
`TEST_STRATEGY.md` X-04 seeds do not include `root_isolation` caps.
The `budget_exhausted` flag critique is sound; the fix should be
built on `RootIsolationOptions` + baseline T-12/E-03, not a parallel
budget type.

### §14 `solve.cpp` — S-03 + T-02 strategy chain — **ACCEPT-WITH-CHANGES**

Verified: `stuck_dispatch` at `solve.cpp:348-412` nests three
policy/domain branches trying `cubic_stuck_set`/`quartic_stuck_set`/
`root_object_set` via `ordered_merge`; `find_roots` at `:435-465`
scopes `tried` inside the loop; `ordered_merge` at `:201-235` splits
rationals, dedups by `std::find`, dedups `RootOf` by
`compare_root_of_families`; `RootFinding::partial` translated to
`SolveStatus::Unknown` at `:581, 693, 842, 940, 1457, 2250` and to
`NotSupported` at `:2272`; `verified_partial_roots` at `:2125-2157`
publishes a closed-world candidate list (`0, ±1, ±2, ±1/2, e, π` plus
constants from the equation) with `status = Unknown` at `:2153`;
`solve_single_unknown` returns `std::optional<SolutionSet>` per route
and preserves a named refusal only by checking
`refusal.failure == FailureKind::None` at `:2234-2238`.
Problems: (1) "translated at six sites" undercounts: `Unknown`
assignments also appear at `:1256, 2031, 2077, 2153` (at least ten
total); the doc lists six and presents them as exhaustive. (2)
`solve_single_unknown` is at `:2167-2255`, not "`2180-2262`".
(3) The sketch's `strategies_for(policy, domain)` + "first proven
wins" is underspecified: `stuck_dispatch`'s second branch deliberately
accepts a *partial* quartic result (`if (closed.failure == None)` at
`:386-392`, dropping the `!closed.partial` guard of the first branch)
and the root_of fallback exists precisely because a partial closed
form is worse than a complete formal enumeration — a naive
first-proven-wins chain would change that. (4) The doc's claim that
`ordered_merge`'s distinction is "duplicated in spirit by
`intersect_rational_roots` (`:2265-`)" was not evidenced — that
function intersects rational-root sets, it does not re-derive
distinct-vs-occurrence. Acceptable as a recording-first increment
(additive `DispatchRecord`), not as the sketched `RootFinding2`
replacement.

### §14 X-06 dispatch-order/completeness property tests — **REJECT**

There is no X-06 proposal body in `docs/architecture/modules/solver.md`
— only the registry row at `:75` and the tracker summary. No before,
no after, no impacts, no alternatives, no priority/effort of its own
(the §14 P1/L belongs to S-03+T-02). `ADDENDUM_PER_FILE.md` confirms:
"X-06 (solver) — dispatch-order / completeness property tests ⚠ gap …
There is no dedicated proposal body in the module doc". A test
proposal with no property, generator, or oracle cannot be accepted,
and `X-06` collides with `core` §20 (`NodeIdentity` conformance) and
`calculus` (pole/oracle matrix). Write the body (properties over
`stuck_dispatch`/`solve_single_unknown` route order and `partial`
translation, with generators) under a renumbered ID, or delete the
registry entry.

### §15 `solve_detail.cpp` — T-04 + T-12 — **ACCEPT-WITH-CHANGES**

Verified: `k_max_power_exponent = 64` at `solve_detail.cpp:203`;
`kDegreeSaturation = 100000` at `:816`; `kMaxRationalDenominators = 64`
at `:884`; `degree > 1024` rejection inside `dense_univariate_from` at
`:796`; `collect_denominator_bases` at `:891-` does per-child collection
plus a final global `std::find` dedup; `root_of_degree` at `:992-`
finds the single free symbol via `collect_symbol_nodes` with a linear
dedup callback.
Problems — factual errors: (1) "`CanonBudget budget{4096}` repeated at
five sites (`:880, :930, :970, :990, :1010` area)" is wrong: there are
**four** literal sites in this file — `:610, 726, 872, 921`; `:930`
reuses the `:921` budget variable. (2) The BEFORE sketch cites
"`solve_detail.cpp:930-955`" for `dense_univariate_from`; that range is
`rational_equation_form` (`:917-`). `dense_univariate_from` is at
`:784-796`. (3) "`read_x_term` / `read_poly_monomials` (`:190-340`)"
inflates the range: `read_x_term` is at `:160`, `read_poly_monomials`
at `:273`. The "three overlapping quadratic readers" claim is
under-specified (the third reader is never named; `read_param_coeffs`
is in this file, `casus_of_item`/`cased_quadratic_roots` at
`:621`/`:709` are named only in passing). The `Polynomial` wrapper
proposal itself is sound and consistent with baseline T-04, and the
doc correctly notes `DensePoly` is shared with `cardano_detail` and
`eigen`. Accept after correcting the citations.

### §16 `solve_detail.hpp` — T-01 + T-02 + T-04 — **ACCEPT-WITH-CHANGES**

Verified: `DensePoly` alias at `solve_detail.hpp:28` ("empty ==
identically zero"); `RootFinding` at `:31-39` (`roots`, `failure`,
`bool partial` with the documented warning); `RationalEquationForm`
at `:130-134` (`zero_denominator` + `std::optional<DensePoly>
numerator` + `denominators`).
Problems: (1) "null-as-zero conventions in `read_param_coeffs` slots"
mislocates the evidence: `read_param_coeffs` is a `.cpp` function, not
a header type; the header itself has no null-as-zero slot except via
the comment at `:125-127` ("VAZIO <=> P≡0"). (2) The `RootSet` sketch
diverges from baseline `TYPES_AND_STATES.md` T-02: it drops the
`order` field (deterministic publication order) and adds a `proof`
field to `RootOccurrence` that baseline does not define. (3) The
`ClosedFormRoot` variant in the sketch matches baseline T-01, but the
migration claim "`find_roots` consumes it internally while
`RootFinding::roots` stays a projection" contradicts the sketch's own
`struct RootFinding { RootSet roots; ... }` — pick one. Accept as a
baseline-aligned increment after reconciling the two `RootSet` shapes.

### §17 `trig_solve.cpp` — T-15 `TrigCompleteness` — **ACCEPT-WITH-CHANGES**

Verified: `gated_family` sets `result.status` from
`value.type() == identity_of(NumericNodeType::Rational) ? Complete :
BranchLimited` at `trig_solve.cpp:214-215`; harmonic zeros publish
`Complete` with the proof only in a comment at `:644` ("completude
PROVADA no comentário-de-cabeçalho acima"); zero folders at `:839`
similarly; `family_parameter` tries only `{"k", "n"}` at `:181-194`
and returns `nullopt` if both clash; `split_trig_difference` takes
`rest`/`argument`/`coefficient` by reference and returns `bool` at
`:109-132`.
Problems: (1) Ranges inflated: `gated_family` is at `:205-219`, not
"`197-215`"; `family_parameter` at `:181-194`, not "`165-180`";
`split_trig_difference` at `:109-132`, not "`120-160`".
(2) **Missed duplicate site**: `trig_linear_family_folder` at
`:921-922` applies the *same* rational-proxy rule
(`value->try_rational().has_value() ? Complete : BranchLimited`) with
the same DEC-S1=A comment. A `TrigCompleteness` that only fixes
`gated_family` leaves the proxy in place. (3) The claim that the
header comment (`trig_solve.hpp:14-17`) states a hard condition is
correct, but the doc does not note that `proved_out_of_range`
(`:229-`) already publishes `Complete` for *proven* empty results —
the proposal must distinguish "proven out of range" from
"rational spelling" in its `Kind` enum, which the sketch only
implicitly does. (4) `T-15` collides with `core` §6 fallible payload
accessors (`ADDENDUM_PER_FILE.md` T-15). Renumber; fix both sites.

### §18 `trig_solve.hpp` — E-02 typed refusal — **ACCEPT-WITH-CHANGES**

Verified: `trig_family_solution` returns
`std::optional<SolutionSet>` with `SolveDomain domain =
SolveDomain::Complex` default at `trig_solve.hpp:20-24`; the sole
caller `solve.cpp:2103-2105` treats `nullopt` as "fall through to
`branch_ambiguous_equation`, else `NotSupported`" at `:2111-2115`.
Problems: (1) **Mislabelled ID**: baseline `E-02` in
`ERROR_TAXONOMY.md` is "typed reasons, not `const char*`"
(`GateFailure`/`RefusalReason`). Changing `optional` to a struct
carrying `FailureKind` is the `E-03` `AttemptResult` shape, not E-02.
The `TrigFamilyResult` sketch is fine; the ID is wrong.
(2) The `family_parameter` citation "`trig_solve.cpp:165-180`" is off
(actual `:181-194`, see §17). (3) The sketch adds a `TrigCompleteness`
field to the header result, coupling §18 to §17's (renumbered) T-15 —
state that dependency explicitly. Accept as a relabelled E-03
increment.

---

## Problems found

### Factually wrong (F)

- **F-1. All 7 "new" IDs already exist.** `ADDENDUM_PER_FILE.md`:
  T-13 = `core` §2 `AssumptionVerdict` + `calculus` `PathScopedTrail`
  (solver `AlgebraicWitness` is the third meaning); T-14 = `core` §1
  `CostVerdict/FootprintReport`; T-15 = `core` §6 fallible payload
  accessors; T-16 = `core` §23 typed scalar payloads; C-05 = `core`
  §21 payload-dispatch table; S-06 = `core` §13 checked counter +
  `calculus` definite-integration gate pipeline; X-06 = `core` §20
  `NodeIdentity` conformance + `calculus` pole/oracle matrix. The
  module doc's registry heading ("New IDs assigned here only") and
  the tracker's "New proposal IDs registered here" are false globally.
  `FILE_TRACKER.md:17` already lists this as the main open item.
- **F-2. X-06 has no body.** Registry + tracker only; `ADDENDUM_PER_FILE.md`
  X-06 (solver) is a ⚠ gap. No before/after/impact/alternatives.
- **F-3. `CanonBudget{4096}` count and lines (§15).** Four sites
  (`solve_detail.cpp:610, 726, 872, 921`), not five at
  `:880, 930, 970, 990, 1010`.
- **F-4. `dense_univariate_from` range (§15).** Actual `:784-796`;
  doc's `:930-955` is `rational_equation_form`.
- **F-5. `ode_special.cpp` line errors (§10).** `rule_index_of` `:77`
  (doc `:100-115`); `AuditState` `:828` (doc `:900-910`); `proof_zero`
  `:998` (doc `:1002-1035`).
- **F-6. `tried.insert` at `solve.cpp:447` (§3).** `:447` is the
  declaration; inserts are at `cardano_detail.cpp:728` only (plus the
  internal `emitted` set at `:239`).
- **F-7. `ode_common.hpp` declaration range (§7).** `residual_zero_basic`
  declared at `:44`, not "`:48-53`".
- **F-8. `half_of` range (§13).** Actual `root_isolation.cpp:206-210`,
  not "`:185-189`".
- **F-9. Trig ranges (§17/§18).** `gated_family` `:205-219` (doc
  `197-215`); `family_parameter` `:181-194` (doc `165-180`);
  `split_trig_difference` `:109-132` (doc `120-160`).
- **F-10. `bracketed_root` range (§4).** Actual `numeric.cpp:168-194`;
  `NoBracket` branch at `:185-188` (doc `189-205`).
- **F-11. Partial-translation count (§14).** "Six sites" omits
  `SolveStatus::Unknown` assignments at `solve.cpp:1256, 2031, 2077,
  2153` (≥10 total).
- **F-12. `solve_single_unknown` range (§14).** Actual `:2167-2255`,
  not `2180-2262`.
- **F-13. Baseline-shape divergences.** §8's `OdeBasis`/`PublishResult`
  sketch vs baseline T-11/T-05; §16's `RootSet` (drops `order`, adds
  `proof`) vs baseline T-02; §13's `SturmBudget`/`SturmAttempt` vs
  baseline T-12/E-03; §18's "E-02" vs baseline E-02's definition.
  These are not new-ID collisions, but they make the solver doc
  unimplementable as written against the catalogues it claims to
  reuse.
- **F-14. §9 call-site count.** `residual_zero` has ~15 call sites in
  `ode_families.cpp`, not "two call sites each" (only
  `fresh_constant_pair` has two, at `:310` and `:784`).

### Unproven / over-generalised (U)

- **U-1. §1:** that two `AlgebraicNumber`s with the same polynomial
  can ever have different witnesses (deterministic construction;
  no producer shown).
- **U-2. §2:** that `even_quartic_roots` `:506` has non-adjacent
  duplicates (each `x` is injective in `y`; `quadratic_roots` is
  ascending). No counterexample polynomial given.
- **U-3. §3:** that `certify_polynomial_structure`'s outside-loop
  `tried` is a defect (no wrong `PolyStructure` outcome shown).
- **U-4. §6/§10:** that one residual-zero oracle preserves behaviour
  (contradicted by the deliberate-strength comments at
  `ode_special.cpp:1002-1003` and the five-layer `residual_is_zero`
  at `ode_exact.cpp:607-`).
- **U-5. §9:** that support tables can be generated from a registry
  (no such registry evidenced).
- **U-6. §13:** that X-04 fuzz seeds exercise the isolation caps
  (`TEST_STRATEGY.md` X-04 has no `root_isolation` row).
- **U-7. §14:** that `intersect_rational_roots` duplicates
  `ordered_merge`'s distinct-vs-occurrence logic.
- **U-8. §6:** that `nth_derivative`'s unbounded loop is reachable
  with an untrusted `order` (callers pass spec orders only).
- **U-9. §4:** that `interval_of`/`definite_integral` defaults are
  "indistinguishable from genuine refusals" — both code paths set
  `failure`/`status` explicitly on the non-default path, and
  `BoundedValue`'s `failure` default (`NotSupported`) is the
  `include-others.md` §45 E-05 issue, not a solver-`.cpp` defect.
  The doc conflates the two layers.

### Duplicated (D) — proposals duplicating other modules

- **D-1.** §1 T-13 ↔ `include-others.md` §44 `solver/algebraic.hpp`
  (polynomial-only equality, witness as cache). Same fix, two owners.
- **D-2.** §4 E-05 (secondary) ↔ `include-others.md` §45
  `solver/numeric.hpp` (validate `BoundedValue` interval, neutralise
  `NotSupported` defaults, `approximation_of` absence channel).
- **D-3.** §8 T-06/S-02 ↔ `include-others.md` §46
  `solver/ode_exact.hpp` (`SymbolicOdeResult` `GateReport`,
  `residual_verified()`/`origin` derived, `OdeSpec` factories).
- **D-4.** §13 T-12/E-03 ↔ `include-others.md` §49
  `solver/root_isolation.hpp` (`ok()` ignoring `failure`,
  `point_exact` derived, cap validation, completeness `GateReport`).
- **D-5.** §14 S-03+T-02 ↔ `include-others.md` §50
  `solver/solve.hpp` (`SolutionSet` `GateReport`, `proven_empty()`
  derived, projection provenance as return value).
- **D-6.** §17/§18 ↔ `include-others.md` §44/§45 pattern: header-side
  proposals for the same `solver/` headers are never cited from the
  `.cpp` sections, and vice versa — the solver doc treats
  `include/symmath/solver/` as out of scope while its proposals
  change those headers' contracts.
- **D-7.** §10 T-08 pattern ↔ `core.md` §28 / `engine.md` §6 / T-08
  itself: acceptable as pattern reuse, but the solver doc's sketch
  (`static_assert(std::size(SPECIAL_RULES) == 4)`) restates a
  baseline quick win without noting `RULE_TABLE` already exists.

### Conflicting (C)

- **C-1.** §6/§10's "one oracle, same order" vs the measured
  necessity comments at `ode_special.cpp:1002-1003` and
  `ode_exact.cpp:1313-` (residual provers were strengthened
  because the weaker prover measurably failed; folding them back
  risks reintroducing measured failures).
- **C-2.** §14's "first proven wins" sketch vs `stuck_dispatch`'s
  deliberate partial-acceptance branch (`solve.cpp:386-392`) and the
  root_of fallback rationale (a partial closed form is *worse* than
  a complete formal enumeration).
- **C-3.** §4's "no `im` slot to `BoundedValue`" vs `include-others.md`
  §45's `T-04` factory for `BoundedValue` — the two proposals change
  the same struct from opposite directions without coordination.
- **C-4.** §3's "fresh tried per attempt" vs
  `certify_polynomial_structure`'s found-root skipping semantics
  (see F-6/U-3): the sketch does not state whether certify's
  behaviour is intended to change.

---

## Unification candidates (for the unifier)

- **U-S1.** One `AlgebraicWitness`/polynomial-only-equality proposal:
  solver §1 + `include-others.md` §44. One owner (header side, since
  `equals` lives in `include/symmath/solver/algebraic.hpp:76`).
  Renumber `T-13 (solver)` globally.
- **U-S2.** One numeric-projection/defaults proposal: solver §4
  `NumericProjection` + `include-others.md` §45 (`BoundedValue`
  factory, E-05 defaults, `approximation_of` absence). Split
  `.cpp` counting from header invariants. Renumber `T-14 (solver)`.
- **U-S3.** One `SymbolicOdeResult` gate proposal: solver §8
  (publish as value) + `include-others.md` §46 (`GateReport`,
  derived `residual_verified`/`origin`, `OdeSpec` factories) + §9's
  E-01 batch. One `GateReport` field, one `NotProven` migration
  list. Baseline T-11/T-05/T-06 only.
- **U-S4.** One root-isolation completeness proposal: solver §13
  (`Isolator` flag state, per-cap refusals) + `include-others.md`
  §49 (`ok()`/`point_exact` derivation, cap validation,
  `GateReport` completeness). Build on `RootIsolationOptions` +
  baseline T-12/E-03; drop `SturmBudget`/`SturmAttempt` inventions.
- **U-S5.** One `solve` completeness proposal: solver §14 (dispatch
  record, `RootSet`) + `include-others.md` §50 (`SolutionSet`
  `GateReport`, `proven_empty()` derived, projection provenance).
  Reconcile the two `RootSet` sketches (§16 vs baseline T-02).
- **U-S6.** One residual-zero oracle (test-first): solver §6 + §7
  + §9 + §10, *after* a strategy×case golden matrix. Until then,
  `proof_zero` and `residual_is_zero` stay separate; only
  `ode_families.cpp`'s wrapper deletion (§9) is safe now.
- **U-S7.** Renumber all 7 new solver IDs into the global registry
  (`ADDENDUM_PER_FILE.md` count note: `T-32` unused). Keep
  `core`/`calculus` meanings for the bare numbers; give solver
  proposals fresh numbers (`T-33+`/`C-11+`/`S-14+`/`X-10+` as the
  global registry allocates). The solver doc's "new IDs assigned
  here only" claim must be removed in the same batch.
- **U-S8.** One `E-03` shape for trig: solver §18 (relabeled from
  E-02) + §17's `TrigCompleteness` (renumbered). Fix both
  rational-proxy sites (`gated_family` `:214` and
  `trig_linear_family_folder` `:921`) in one batch.
- **U-S9.** One registry-pattern note (no new ID): solver §10 T-08
  pattern, `engine.md` §6 `Operation`, `core.md` §28 `FnKind` —
  pattern only; solver's change is a 4-row table, not a registry
  type.

## File-coverage check

All 18 files have a section in the module doc; no file is left
without analysis in the doc, and no section's concern field is
blank or `—` (tracker verification agrees). Specific findings:

- **Only no-proposal file:** §11 `ode_special.hpp` — justified
  (single declaration, defect internal to the `.cpp`, §10 covers it).
  ACCEPT (see above).
- **Generic/underspecified concerns (flagged, not blank):** §15's
  "three overlapping quadratic readers" never names the third
  reader; §3's `PolyStructure` concern is a vocabulary observation
  with no proposed change beyond the T-07 sketch; §9's support-table
  concern is prose about a switch with no measured disagreement
  between the two tables. These sections are present but weaker
  than the evidence-backed ones (§1, §2, §5, §12, §17).
- **Tracker completeness:** 18 rows, all `- [x]`, LOC matching
  `wc -l`. This review could not independently confirm the author
  read every large file in full (only cited ranges were re-checked
  here); the tracker claim of full reads is unverifiable from the
  artifacts and is not endorsed by this review.

## Open items

1. Renumber `T-13`, `T-14`, `T-15`, `T-16`, `C-05`, `S-06`, `X-06`
   (solver) globally; remove "new IDs assigned here only" claims.
2. Write an X-06 (solver) proposal body or delete the registry row —
   currently a ⚠ gap in `ADDENDUM_PER_FILE.md`.
3. Correct the factual errors F-3–F-14 (CanonBudget count, several
   line ranges, the `solve.cpp:447` insert claim, partial-site count).
4. Decide, with a test matrix, whether `proof_zero` /
   `residual_is_zero` may be folded into a single oracle (§6/§10,
   NEEDS-TEST-FIRST) — do not fold on the strength of "same order".
5. Supply a counterexample polynomial for the §2 `:506` unsorted
   `unique` claim, or downgrade it to a hygiene fix.
6. Reconcile solver sketches with baseline definitions (T-02
   `order` field, T-11 `OdeBasis`, T-12/E-03, E-02 vs E-03 for
   §18) before any implementation.
7. Merge the header-side duplicates U-S1–U-S5 with
   `include-others.md` §§44–50 so `include/symmath/solver/` headers
   have exactly one owner per proposal.
