# Critical review — module `core` only

**Subject reviewed:** `docs/architecture/modules/core.md` (31 sections, 12 “new” IDs,
12 reused-ID invocations) and its tracker fragment
`docs/architecture/trackers/src-core.md`, against the actual source in
`src/core/` (31 files, 7,194 LOC) and cross-checked against
`docs/architecture/ADDENDUM_PER_FILE.md` and
`docs/architecture/TYPES_AND_STATES.md` (plus `ERROR_TAXONOMY.md` and
`TEST_STRATEGY.md`, the other two catalogues the module doc claims to reuse).

**Documentation only.** No production, test, or existing documentation file was
modified. This file, `docs/critical-analysis/reviews/core.md`, is the only output.

## Scope and method

Method: `docs/critical-analysis/PROMPT.md` verbatim, as far as it applies to a
*review* (it prescribes the per-file analysis; this review checks that analysis
instead of redoing it). Rules applied:

- `git status --short` first; pre-existing state preserved. At start the only
  untracked entries were `coverage-asan/`,
  `tools/mutation/repl_results_adapter_ops.json`, and
  `tools/mutation/repl_results_catalog.json` — none touched. The module doc’s
  claim that `interval.cpp`/`serialization.cpp` were pre-modified could not be
  re-verified from `git status` (they show clean now) and is not relied on.
- Inventory regenerated: `find src/core -type f | sort` = **31 files**,
  `wc -l` = **7,194** — matches the module doc and tracker exactly. Every
  section-header LOC claim was checked against `wc -l` and all 31 match.
- Every `file:line` claim tied to `src/core/` was checked against the cited
  code. Cross-references outside `src/core/` (`src/algebra/simplify.cpp:578`,
  `src/internal/stack_budget.hpp:20`, `src/internal/poly_canon.hpp`,
  `src/internal/node_build.cpp`, `src/internal/ast_args.hpp`, headers in
  `include/symmath/`) were checked where the verdict depends on them.
- IDs were cross-checked against `TYPES_AND_STATES.md` (baseline T-01…T-12,
  S-01…S-05, C-01…C-04, P-01…P-03), `ERROR_TAXONOMY.md` (E-01…E-05),
  `TEST_STRATEGY.md` (X-01…X-05), and `ADDENDUM_PER_FILE.md` (the combined
  11-module snapshot, 81 distinct proposals under 44 bare IDs).
- Verdicts: **ACCEPT** / **ACCEPT-WITH-CHANGES** / **REJECT** /
  **NEEDS-TEST-FIRST**. No claim below is made about a file whose cited code
  was not read.

**Honesty limit — what was and was not fully read.** Fully read end-to-end:
`assumptions.cpp`, `attributes.cpp`, `complexity.cpp`, `constants.cpp`,
`failure.cpp`, `failure_matrix.cpp`, `free_symbols.cpp`, `gaussian_value.cpp`,
`head.cpp`, `identifier.cpp`, `identifier_generator.cpp`, `index.cpp`,
`interval.cpp`, `machine_precision.cpp`, `node_invariants.cpp`,
`node/node_descriptor.cpp`, `node/node_identity.cpp`, `node/node_properties.cpp`,
`numeric_core.cpp`, `numeric_value.cpp`, `proof_origin.cpp`, `rational_value.cpp`,
`symbol.cpp`, `trap.cpp`; plus the existing tests
`tests/core_node_descriptor_test.cpp` and `tests/gaussian_foundation_test.cpp`
end-to-end. Range-checked (cited ranges + targeted `grep`, **not** a complete
read): `equivalence.cpp` (lines 1–290), `expression.cpp` (229–260, 400–560,
670–800, 785–895), `integer.cpp` (255–290, 630–680), `nodes.cpp` (1–300,
300–369 via `sed`), `serialization.cpp` (1–70, 220–270, 445–484),
`format.cpp` (525–610, 870–915). Claims in the module doc that are *not*
tied to a cited range (e.g. the “almost every file” cross-cutting claim, the
`dump_complex_node` duplication claim in §31) were spot-checked by `grep`
where feasible and are flagged as unverified where they were not. No build
or test run was performed (documentation only); “test-first” verdicts are
static-evidence verdicts.

## Per-section verdicts (31)

| § | File | Proposal(s) in module doc | Verdict | Evidence (short) |
|---|---|---|---|---|
| 1 | `complexity.cpp` | T-14 (+T-12, X-01) | ACCEPT-WITH-CHANGES | Sentinels verified: `leaf_count_cost` alias at 20–23, `-1` at 25–32, empty criterion `0` at 34–36, recursion at 77. Footprint-switch line range “86–108” is loose (Approximate break is at 89, Algebraic at 100–108); `kNodeBase` is at 49, not part of the switch. Leaf-vs-`HasChildren` equivalence unproven (see U1). |
| 2 | `assumptions.cpp` | T-13 (+E-02, P-03) | ACCEPT-WITH-CHANGES | Asymmetry verified: `has_positive` 61–70, `has_negative` 71–82 (declaration only, literals excluded — doc omits this), `has_nonzero` 84–90. Line ranges for `greater`/`less`/`equal` and `condition_policy_name` are off by ~3–6 lines (actual 305–327 and 331–338). Sketch’s `Rule` enum has no negative-literal case. |
| 3 | `attributes.cpp` | C-04 | ACCEPT-WITH-CHANGES | Constructors store as given (47–52); `with` dedupes (29–35); `attribute_name` `"?"` at 20. Sketch normalizes only the `std::vector` ctor; the `std::initializer_list` ctor (51–52) is also an entry point. `attribute_name` concern left unaddressed. |
| 4 | `constants.cpp` | No proposal | ACCEPT | Verified: single pure null-guarded predicate (1–11). Justification is code-grounded. |
| 5 | `equivalence.cpp` | P-04 (+T-09, T-06, X-01) | ACCEPT-WITH-CHANGES | `fold_principal_powers` 98–199, `0^0` at 115, shared `CanonBudget` at 201–208, `compare_values` `default: Equal` at 276–280, `compare_rational` returns only −1/0/+1 (27–32) — doc correctly self-corrects the old “:268” claim. `CanonBudget` ambiguity is *resolvable* (by reference, cumulative `used` — `src/internal/poly_canon.hpp:61–63,126–127`, `poly_canon.cpp:30–31`); fresh-per-side would change behavior. T-09’s baseline kinds have no principal-branch kind (U3). |
| 6 | `expression.cpp` | T-15 (+C-05, S-04, S-07) | ACCEPT-WITH-CHANGES | `reject_wrong_payload` 405–408, aborting `*_ref()` 412–465; safe `try_*` gate *before* the ref (692–718) — doc’s two-discipline framing is accurate. Three switch sites verified (229, 471, 560). Proposal does not address `Node::Node(const Node&)` copying cached `depth` (471) against S-04’s recompute rule. |
| 7 | `failure.cpp` | E-01 | ACCEPT | Exact: four-value enum, `"?"` fallback 10–15, T05 comment 20–22. Sketch matches `ERROR_TAXONOMY.md` E-01 verbatim (append `BudgetExhausted`, `NotProven`, `Incomplete`; DEC-35). |
| 8 | `failure_matrix.cpp` | E-02 (+E-01) | ACCEPT-WITH-CHANGES | Stringly lookup 62–67 and silent 256-byte truncation (`append` 21–29, `line_of` 31–48) verified. Sketch’s `static_assert(... == FailureFamily::Count)` is impossible: `FailureFamily` has **no** `Count` sentinel (`include/symmath/core/failure_matrix.hpp:66–71`). Typed key `(family, kind)` loses the normative `(family, reason)` key (header:80) and `nullptr`-reason entries. |
| 9 | `free_symbols.cpp` | No proposal | ACCEPT | Verified: 14-line delegation facade; comment at 7–8 states the single-implementation intent. |
| 10 | `gaussian_value.cpp` | X-01 | ACCEPT-WITH-CHANGES | Unsigned `gaussian_pow` at 65–69 verified; `gauss_pow_negative` removed per `src/internal/gauss_detail.hpp:80`. But “no test pins the facade algebra” is overstated: `tests/gaussian_foundation_test.cpp` pins examples exhaustively (div-by-zero `nullopt`, `i^4`, `0^0=1`, `to_double` non-real `nullopt`). Only the *generated-property* form is missing. |
| 11 | `head.cpp` | T-15 + C-05 | ACCEPT-WITH-CHANGES | Null abort 63–64, fabricated `Rational` identity 30–32, empty `Identifier` 34–36, zero-arg `Apply` fallthrough 75–78 all verified. Sketch for `structural_type()` is type-inconsistent: it returns `NodeIdentity`, so “empty/optional” requires a signature change the sketch does not state. |
| 12 | `identifier.cpp` | No proposal | ACCEPT | Verified: length and `'#'` validated before `memcpy` (13–24); origin-sensitive equality/ordering. Weakness: “boundary tests covered by X-01” is asserted, not evidenced. |
| 13 | `identifier_generator.cpp` | S-06 | ACCEPT-WITH-CHANGES | Unchecked `counter_ + 1` at 33–35 verified. Duplicate-on-wrap is *conditional*, not unconditional: only when `base_length ≤ 11` does the 20-digit `ULLONG_MAX` fit `max_length = 31` (`include/symmath/core/identifier.hpp:31`); longer bases reject in `generate()` after the wrap. |
| 14 | `identifier.hpp` (0 bytes) | S-08 | ACCEPT-WITH-CHANGES | Verified 0 bytes; `identifier.cpp:2` includes `symmath/core/identifier.hpp` via the include path. Guard sketch must be scoped: `src/` legitimately contains detail `.hpp` files (e.g. `src/internal/rat_detail.hpp`), so a blanket “no `src/**/*.hpp` shadows” test would false-positive. |
| 15 | `index.cpp` | No proposal | ACCEPT | Verified: name table + field-wise equality only; extraction contract belongs to `src/algebra/structural.cpp` (comment 21–22). |
| 16 | `integer.cpp` | S-07 + T-12 | ACCEPT-WITH-CHANGES | Static scratch verified: `accumulators` 263–264, `working`/`chunks` 666–668, ESP32-TLS rationale in comments; unbounded `pow` 634–642 verified. S-07 bundles two unrelated changes (global-precision contract vs integer scratch/`pow` budget) under one ID; arena-vs-capacity preservation is unproven (benchmark promised, not done). |
| 17 | `interval.cpp` | T-17 (+T-12, E-01) | ACCEPT-WITH-CHANGES | `nullopt` conflation verified (pow 98–101, div 113–121, sqrt 125–131, intersection 138–144); `IntervalRefusal` name table only, 19–27. Two defects in the doc: (a) `div` masking is **dead code** — `canon_rat_div` returns `nullopt` only for a zero divisor (`src/internal/poly_canon.hpp:219`), already guarded by `other.contains(Rational{})` at 113; (b) the sketch invents refusal values (`NegativeExponent`, `OverBudget`, empty-intersection) that do not exist in the enum (`interval.hpp:18–23`: only `Accepted`, `OrdemInvalida`, `ZeroNoIntervalo`, `RaizNaoPerfeita`). |
| 18 | `machine_precision.cpp` | S-07 | ACCEPT-WITH-CHANGES | Global `g_machine_precision` 49, `set_machine_precision` 80–84, saturating `power_table_lookup` 33–37 verified. Sketch’s `MachinePrecisionConfig { value; bool saturating; }` has no reader: `power_table_lookup` is a free function with no config parameter, so the opt-in wiring is unspecified. |
| 19 | `node_invariants.cpp` | T-06 (+X-06) | ACCEPT-WITH-CHANGES | Generic `"invariante de no violada"` 191–193 verified; deserializer is the only `src/core` caller of `node_invariants_hold` (`serialization.cpp:463`). `RootOf` reading arg 1 before the arity check (60–64) is *safe*, not a risk: `ast_arg_at` returns `Expression()` out of range (`src/internal/ast_args.hpp:44–48`). Sketch’s `rule` as `const char*` contradicts E-02 typed reasons; null-input semantics of the report are unstated. |
| 20 | `node/node_descriptor.cpp` | X-06 | **REJECT** (as stated) | The “Before” premise is false: `tests/core_node_descriptor_test.cpp:66–92` already exhaustively checks, for every descriptor, `properties == getNodeProperties(identity)`, `is_valid_properties(identity, properties)`, `name == node_identity_name(identity)`, and `describe()` round-trip. The proposal duplicates an existing test. Only `hasProperty`↔`getNodeProperties` agreement and flag-combination enumeration are genuinely unpinned (see §22). |
| 21 | `node/node_identity.cpp` | C-05 | ACCEPT-WITH-CHANGES | Count/name/reserved switch duplication verified (14–29, 60–196, 182–200). Sketch invents `kIdentityCount` — no such constant exists. Folding `NodeProperty` into the identity table over-scopes: property logic lives in `node_properties.cpp` per-family functions; the proposal does not show how reserved/`Quantum` handling survives the merge. |
| 22 | `node/node_properties.cpp` | X-06 | ACCEPT-WITH-CHANGES | Table is a genuine single source; `getNodeProperties` bound check (150–153) and `hasProperty(None) == false` (184) verified. The real gap is `hasProperty`↔`getNodeProperties` agreement for all flags (existing test checks only a few `hasProperty` cases). |
| 23 | `nodes.cpp` | T-16 (+T-15, S-04) | ACCEPT-WITH-CHANGES | `HoldKind` as `Rational` child 24–32, `hold_kind_of` masking 34–46, `extended_kind_of` 109–112, `bool_value_of` 290–292, `derivative_term` all-zero shortcut 75–82, `piecewise` odd-count reject 190–193 all verified. Overstatement: `relation_kind_of`/`logic_op_of` already return `std::optional<RelationKind>` — only `extended_kind_of` and `bool_value_of` need `try_*` forms. |
| 24 | `numeric_core.cpp` | E-02 + E-03 | **NEEDS-TEST-FIRST** | `numeric_origin_of` never returns `ArbitraryApproximation` (35–37), `numeric_accepts` bool+string (164–171), `recognize_rational` default-on-invalid-paths (310–325) all verified. But no producer of `ArbitraryApproximation` is identified anywhere — storing origin without a producer that emits it fixes nothing. Prove a producer first (or drop/rename the enum value); `numeric_from_expression` line range is also off (actual 183–282, not 180–260). |
| 25 | `numeric_value.cpp` | No proposal | ACCEPT | Verified: delegation to `internal/text::format_fixed`, empty-string failure policy; `format.cpp:310–314` treats empty as `<numeric-fora-de-range>`. |
| 26 | `proof_origin.cpp` | No proposal | ACCEPT | Verified: exhaustive 7-value table (9–20), append-only. Weakest no-proposal justification in the doc (defect delegated to consumers outside `src/core`), but the TU-local claim is correct. |
| 27 | `rational_value.cpp` | No proposal | ACCEPT | Verified: normalization once in the two-argument ctor (55–78), equality/ordering/hash derived from the normalized pair. Model value type claim holds. |
| 28 | `serialization.cpp` | T-08 + S-04 (+T-15, X-04) | **NEEDS-TEST-FIRST** | Registry duplication verified (two `std::array<FnKind, 29>` at 21–51, matching baseline T-08). Abort-reachability claims need proof: (a) `parse_identifier_payload` pre-checks `'#'` for `User` (233) — only the over-length path reaches `Identifier`’s `reject`; (b) the `depth > 512` guard (239) plus `operand_at_depth_ceiling` (`node_build.cpp:41–45`, `>= 512`) may already prevent the `push_operand` abort the doc asserts — untested. Sketch’s `static_assert(... == kFnKindCount)` invents a constant: `FnKind` has no `Count` sentinel. Tracker credits X-04, but §28’s body never mentions X-04. |
| 29 | `symbol.cpp` | No proposal | ACCEPT | Verified: two null-guarded predicates delegating to `Expression::symbol_identity()`. |
| 30 | `trap.cpp` | S-04 + E-02 | ACCEPT-WITH-CHANGES | Untyped `int` kind (0/1) and `reject(std::string_view)` passing `context.data()` (29–32) verified. Sketch changes `TrapKind` without addressing the `SYMMATH_TRAP(context, kind)` platform-macro signature that consumers define. Temporary-string concern is real only if a hook stores the pointer; `trap` aborts immediately after the hook today. |
| 31 | `format.cpp` | C-06 (+C-01, X-06) | ACCEPT-WITH-CHANGES | Empty `FunctionOf` cases verified: `predicate_label` 545, `dump_assumption_args` 600; string-splitting dedup 882–900 verified; `factor()` call at 744 verified. Corrections: only `predicate_label` falls into `SYMMATH_UNREACHABLE` (the `dump_assumption_args` empty case just prints nothing); on GCC/Clang that macro is `__builtin_unreachable()` — UB, not an abort (`src/internal/unreachable.hpp:23–31`). “Assumption identity” for structured dedup is undefined. `dump_complex_node`/`dump_two_operand_call` duplication claim is uncited. |

**Section verdict counts: ACCEPT 9 · ACCEPT-WITH-CHANGES 19 · NEEDS-TEST-FIRST 2 · REJECT 1** (31 sections).

Distinct-ID verdicts (12 new IDs): all 12 are **ACCEPT-WITH-CHANGES** as gap-filling
or corrected-scope proposals — none is cleanly ACCEPT as written, because of the
collisions, phantom constants, and existing-test duplications below. Reused IDs:
E-01 ACCEPT; E-02, T-06, T-08, T-09, T-12, C-04, S-04, X-01 ACCEPT-WITH-CHANGES;
E-03 NEEDS-TEST-FIRST (only via §24); C-01 consistent as invoked in §31;
T-03, C-03, P-01, T-10, X-03, X-04 are **phantom summary reuses** — they appear
only in the closing summary (and X-04 only in the tracker), with no section
proposing them. Do not cite them as reviewed proposals.

## Problems found

### A. Factually wrong

1. **X-06 §20 premise is false.** “No test … that `is_valid_properties(id,
   getNodeProperties(id))` holds for every identity, or that `describe(id)`
   round-trips `node_identity_name(id)`” — disproved by
   `tests/core_node_descriptor_test.cpp:66–92`. (REJECT as stated; §22 gap remains.)
2. **T-17 `div` masking is dead code.** `interval.cpp:118–119` substitutes
   `Rational{}` on `canon_rat_div` failure, but `canon_rat_div` fails only on a
   zero divisor (`src/internal/poly_canon.hpp:219`) and `div` already returns
   `nullopt` when `other.contains(Rational{})` (113). No wrong-but-ordered
   interval is reachable via this path.
3. **Phantom constants invented in three sketches:** `FailureFamily::Count`
   (§8; enum has no `Count`), `kFnKindCount` (§28; `FnKind` has no `Count`
   sentinel), `kIdentityCount` (§21; no such constant). Each `static_assert`
   as written would not compile.
4. **Serialization abort reachability overstated (§28).** `'#'` is pre-checked
   for `User` payloads (`serialization.cpp:233`); only over-length bodies reach
   `Identifier`’s `reject`. The `push_operand` abort is asserted, not proven,
   against the existing `depth > 512` guard (239) and the `>= 512` ceiling in
   `node_build.cpp:41–45`.
5. **`CanonBudget` ambiguity is resolvable (§5).** `CanonBudget { limit, used }`
   is passed by reference (`src/internal/poly_canon.hpp:61–63,126–127`) and
   `used` accumulates (`poly_canon.cpp:30–31`). The doc’s “not stated in this
   TU” hedge understates the available evidence; proposing a fresh budget per
   side would *change* behavior, not clarify it.
6. **Line-range drift (§2):** `greater`/`less`/`equal` are at 305–327, not
   283–303; `condition_policy_name` at 331–338, not 326–333; `SYMMATH_PREDICATE`
   macro at 178–185. Substance is right; citations are off.
7. **C-06 crash characterization (§31):** only `predicate_label` reaches
   `SYMMATH_UNREACHABLE`; on GCC/Clang that is `__builtin_unreachable()` (UB),
   not an abort. The `dump_assumption_args` empty case silently prints nothing.
8. **Cross-cutting “almost every file” (§ intro):** 10 of 31 `src/core` files
   use `switch (…family…)` — substantial duplication, not “almost every file”.
9. **Registry uniqueness claim (intro + §14 registry):** “New IDs … only new
   IDs introduced by this module doc” reads as global next-free. Against the
   combined snapshot (`ADDENDUM_PER_FILE.md` index), 7 of the 12 new IDs
   collide with other modules’ distinct proposals (see Unification). The
   `include-core` header halves are the same proposals, not collisions — but
   the bare-ID claim as written is false.
10. **T-17 refusal values do not exist.** `IntervalRefusal` has only
    `Accepted`, `OrdemInvalida`, `ZeroNoIntervalo`, `RaizNaoPerfeita`
    (`interval.hpp:18–23`). Negative exponent, over-cap, and empty-intersection
    have no value; the sketch’s names are invented.
11. **S-06 duplicate is conditional (§13).** Wrap-to-zero yields a duplicate
    `base#0` only when `base_length ≤ 11` (20-digit counter fits in
    `max_length = 31`); longer bases reject in `generate()` instead.
12. **§19 `RootOf` “risk” is a non-risk.** `ast_arg_at` returns `Expression()`
    out of range (`src/internal/ast_args.hpp:44–48`); reading arg 1 before the
    arity check is safe.
13. **§23 `try_*` overstatement.** `relation_kind_of`/`logic_op_of` already
    return `std::optional<RelationKind>`; only `extended_kind_of` and
    `bool_value_of` need new fallible forms.
14. **§3 C-04 sketch covers one of two entry points.** The
    `std::initializer_list` ctor (51–52) also needs normalization.

### B. Unproven / unvalidated assertions

- **U1 (T-14):** that “leaf” = `!HasChildren` for every identity, and that
  changing `leaf_count_cost` from node count to leaf count does not disturb
  `best_candidate` ordering in `src/algebra/simplify.cpp` — no measurement or
  pinned expectation is cited.
- **U2 (T-13):** the `Rule` enum omits the negative-literal case of
  `has_positive` (returns `false` on a negative rational literal); breaking
  `greater`/`less`/`equal` to `Result` has no call-site migration evidence.
- **U3 (P-04):** baseline T-09 kinds (`ZeroBase*`, `NonZeroBaseZeroExponent`,
  `Generic`, `Unknown`) have no principal-branch / `exp(I·c·π)` π/2-grid kind;
  `fold_principal_powers` cannot be reduced to `classify_power` as defined.
- **U4 (T-15):** payload-init unification does not address `depth` copying
  (`expression.cpp:471, 560`) vs S-04’s recompute-don’t-copy rule.
- **U5 (S-07 §16):** a caller-owned `Scratch` arena preserving capacity
  reuse (hence the ALLOC-R3/`expand` performance property) is asserted, not
  shown; `mul_magnitude`’s signature/callers are not exhibited.
- **U6 (S-07 §18):** `MachinePrecisionConfig.saturating` has no reader in the
  sketch; `power_table_lookup` takes no config.
- **U7 (E-02/E-03 §24):** no producer of `ArbitraryApproximation` is named.
- **U8 (X-01 §10):** whether `detail::gauss_pow` caps exponent size is
  unvisible from the facade (doc admits this); the property list repeats
  already-pinned examples (`0^0 = 1`).
- **U9 (C-06 §31):** “Assumption identity” for structured dedup is undefined
  (which fields, via `expr_equal`?); `dump` recursion-unbounded claim has no
  depth evidence; `dump_complex_node` duplication is uncited.
- **U10 (E-02 §8):** `(family, kind)` lookup is not shown to be injective
  over `kFailureMatrix` entries (multiple reasons per kind; `nullptr` reasons).
- **U11 (S-04 §30):** `SYMMATH_TRAP` macro signature change impact on platform
  definitions is unaddressed.
- **U12 (T-14):** the proposed `static_assert` “on the report version” for
  `kNodeBase` has no version field in the `FootprintReport` sketch.

### C. Over-engineering / missing alternatives or impacts

- **C-05 (§21)** is the highest-touch proposal (L) and folds property logic
  into the identity table without showing the merge; “land behind X-06” is
  right, but §20’s X-06 is already substantially present — the gating test
  is the §22 gap-fill, not a new conformance test.
- **T-16 (§23)** payload migration for `Hold` changes the serialized form;
  the doc defers to “land with S-04” but gives no before/after serialized
  form and no impact on `node_invariants`’ `hold_mode_is_typed`.
- **T-15 (§6)** unification of three payload switches is presented as
  one increment with no phased before/after for copy vs move vs construct.
- **T-14 (§1):** `FootprintReport.budget_used` reuses `ResourceBudget`, whose
  baseline fields are `nodes`/`iterations`/`depth` — no bytes field; the
  sketch does not reconcile the two.
- **E-02/E-03 (§24)** variant-third-alternative for origin is a layout
  change to `NumericValue` with no producer (U7) — premature.
- Most other sections do include alternatives; the gaps above are the
  exceptions, not the norm.

### D. Files with no analysis or generic concerns

**None missing.** All 31 files have a section with what-it-does, evidence,
and a proposal or explicit no-proposal justification; tracker is 31/31.
Weakest justifications (not missing analysis): §26 `proof_origin.cpp`
delegates entirely to consumers outside `src/core`; §12 `identifier.cpp`
asserts X-01 boundary coverage without evidence; §4, §9, §15, §25, §27, §29
justifications are specific and verified.

## Unification candidates (for the unifier — cite as `ID (module)`)

Bare-ID collisions — **same ID, different proposal** (from
`ADDENDUM_PER_FILE.md` index, spot-verified against `solver.md` registry
lines 69–75 and `calculus.md` “New proposals”):

| Bare ID | Core proposal | Collides with |
|---|---|---|
| T-13 | `AssumptionVerdict` (core §2) | solver §1 `AlgebraicWitness`; calculus `PathScopedTrail` |
| T-14 | `CostVerdict` + `FootprintReport` (core §1) | solver §4 `NumericProjection` |
| T-15 | fallible payload accessors (core §6) | solver §17 `TrigCompleteness` |
| T-16 | typed scalar payloads (core §23) | solver §12 `QuadraticField<Q(√D)>` |
| S-06 | checked `IdentifierGenerator` counter (core §13) | solver §5 classification decision value; calculus definite-integration gate state machine |
| C-05 | single payload-dispatch table (core §21) | solver §6 single residual-zero oracle |
| X-06 | `NodeIdentity` conformance test (core §20) | solver §14 dispatch-order/completeness tests (⚠ gap: registry only, no body); calculus pole/oracle property matrix |

Unique in the snapshot (single `(ID, module)` pair): **T-17, S-07, S-08, C-06,
P-04** — renumbering can leave these, but only after the collided IDs are
renumbered into a single global registry (per `ADDENDUM_PER_FILE.md`’s own
warning: “Do not implement any of these until the IDs are renumbered”).

Same proposal, conflicting shapes across modules (must pick one canonical form):

- **T-14:** core §1 keeps `ComplexityFunction` + additive `evaluate_cost_checked`;
  `include-core.md:290` changes `ComplexityFunction` itself to return
  `CostVerdict` — incompatible.
- **T-13:** core uses `found`/`Rule`; `include-core.md:171–172` uses
  `holds`/`AssumptionRule`.
- **P-04:** core uses `equivalent_checked`; `include-core.md:399` uses
  `equivalent_verdict`.
- **T-15 (§28):** the deserializer’s fallible `Identifier` factory is attributed
  to T-15, but T-15’s sketch (§6) contains no identifier factory — either add
  `try_identifier` to T-15 or mint a new ID. Do not silently extend it.
- **T-06:** §5 (gate report shape) and §19 (`InvariantReport` with
  `const char* rule`) both reuse baseline T-06 (`GateReport`) with different
  shapes; reconcile, and make `rule` a typed enum (E-02).
- **E-02:** §8 (matrix typed lookup), §24 (numeric typed refusal), §30 (trap
  kind) are three different typed-refusal shapes under one baseline ID
  (`GateFailure`). Map each explicitly or split.
- **C-04:** baseline C-04 is sort-before-`unique`/`DistinctSet` for
  `cardano_detail` sites; core §3 applies it to `SymbolAttributes` set
  normalization. Related, not the same fix — unifier to decide whether §3
  keeps C-04 or gets a new ID.
- **S-07:** one ID spanning §16 (integer scratch + `pow` budget) and §18
  (precision global + saturation). Split or keep with two effort tracks.
- **X-06:** core §20 is P1/M, §22 is P2/S for the same ID; solver §14 has
  no proposal body at all (registry only). Unifier should define one
  gap-fill test (§22: `hasProperty` agreement + flag combinations) and
  renumber the other two meanings.
- **Within-core duplication (not collisions, but merge before implementing):**
  T-15 appears in §§6, 11, 23, 28; S-07 in §§6, 16, 18; X-06 in §§19–22, 31;
  C-05 is listed as a cross-cutting umbrella in §§1, 5, 6, 11, 21, 31.
  These are one proposal with multiple anchors — fine, but the tracker’s
  per-section priority/effort differs (e.g. X-06 P1/M vs P2/S). Pick one.

## Open items

1. Renumber the 7 collided bare IDs (T-13, T-14, T-15, T-16, S-06, C-05, X-06)
   into a single global registry; choose canonical names/shapes for T-13,
   T-14, P-04 against `include-core.md` header halves.
2. Append-only extension of `IntervalRefusal` (negative exponent, over-budget,
   empty intersection) before T-17 can be implemented; decide whether
   `build()` inverted-order also moves to `IntervalResult`.
3. Prove or disprove `push_operand` abort reachability from
   `deserialize_expression` (depth fuzz) before S-04 §28 is ACCEPTed; fix the
   `kFnKindCount` phantom (derive the count from the enum, e.g. last `FnKind`
   + 1, or count the registry array itself).
4. Identify a producer of `NumericOrigin::ArbitraryApproximation` or drop
   the origin-storage change in §24.
5. Prove `leaf ⟺ !HasChildren` over all identities (against
   `node_descriptor.cpp:63–66`’s leaf set) and pin `leaf_count_cost` /
   `memory_budget_test` expectations before changing the function.
6. Extend baseline T-09 with a principal-branch kind (or scope P-04’s
   `fold_principal_powers` split to `0^0`/`0^(-1)` only).
7. Reconcile T-06 shapes (§5 vs §19) and E-02 shapes (§8/§24/§30).
8. Scope the §14 S-08 guard to actual `include/symmath/**` basename shadows
   (not every `src/**/*.hpp`).
9. Fill the §22 X-06 gap (`hasProperty` agreement for all flags + flag-
   combination enumeration for the known-bits mask) before C-05 lands.
10. Verify `format(Assumption{FunctionOf})` behavior on the build toolchain
    (UB vs abort) before the C-06 fix, and define “Assumption identity” for
    structured dedup.

*End of review. Output: this file only.*
