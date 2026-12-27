# Tracker — `src/inequalities/` (per-file architectural analysis)

Inventory: `find src/inequalities -type f | sort` — 4 files, 2,707 LOC.
Every row below was fully read (200-line chunks for files over 200
lines) before being marked `[x]`. Module doc:
`docs/architecture/modules/inequalities.md`. New proposals
registered here and in the module doc: **T-24, T-25, T-26, P-06**
(next-free globally: the highest allocated IDs anywhere in
`docs/architecture/` are T-23, S-10, C-08, P-05, E-06, X-07).
All other IDs are reused from `docs/architecture/TYPES_AND_STATES.md`
(T-/S-/C-/P-), `docs/architecture/ERROR_TAXONOMY.md` (E-) and
`docs/architecture/TEST_STRATEGY.md` (X-). No production or test
code was modified; pre-existing working-tree modifications were
preserved untouched.

| Done | File | LOC | Specific concern | Proposal ID(s) or no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|
| - [x] | src/inequalities/analysis.cpp | 900 | `combine_product` (:449-472) lumps `NonNegative`/`NonPositive`/`NonZero` into one flag and returns strict `Positive`/`Negative` ignoring weak factors; `Pow` case (:646-676) returns `NonNegative` for `x^(1/2)` without checking the base and decides non-integer exponents by numerator parity only (denominator parity/domain ignored), and returns `Positive` for `x^0` when the base sign is merely `Unknown`; four exhaustive family/subtype switches (:81, :290, :528, :621); `Unknown` conflates `kMaxPower` budget (:669), `Complex` domain (:618) and missing hypothesis; `RelationVerdict` decision implemented twice (:398-412 vs :869-878), `RelationWitness::reason` is `const char*` | T-24 (new), T-09, P-03, T-06, C-07, E-02, T-12, X-01 | P0 | M | [§1](../modules/inequalities.md#1-srcinequalitiesanalysiscpp--900-loc) |
| - [x] | src/inequalities/inequality.cpp | 190 | `make_constraint` (:86-91) builds `InequalityConstraint` with no validation, forcing every consumer to call `is_valid_constraint` separately; `relation_reverse` (:67) / `relation_negate` (:79) fall through to `return Relation::Equal` for out-of-enum input while `relation_symbol`/`relation_to_expression` return `"?"`/`nullopt`; `InequalitySystem` represents only one operator level (lone constraint forced to `And`, :134-137) | T-25 (new), T-04, X-01 | P1 | M | [§2](../modules/inequalities.md#2-srcinequalitiesinequalitycpp--190-loc) |
| - [x] | src/inequalities/transformations.cpp | 530 | `combine_multiplicative` (:234-239) and `power_even_exponent` (:415-422) publish conditions only for strict `Positive`, so `NonNegative`-only premises leave `conditions` empty (= "unconditional") although the rule depended on them (no `nonnegative(...)` predicate in `Assumptions`); ~35 refusals are `const char*` with `NotSupported` used for unproven premises (`sign_premise_missing` :223) and `InvalidArgument` for domain cases (`zero_multiplier_collapse` :158); `RuleOutcome` failure echoes the input into `result` (:30) and `absolute_value_expansion` bypasses the `accepted`/`refused` helpers (:489-491, :502-504, :523-525) | P-06 (new), P-03, T-06, E-02, E-01, E-03, S-02, X-01 | P1 | M | [§3](../modules/inequalities.md#3-srcinequalitystransformationscpp--530-loc) |
| - [x] | src/inequalities/inequality_solve.cpp | 1087 | Internal boundary is `std::optional<const char*>` + `vector*` out-param (`collect_critical_boundaries` :204-211) and `std::optional<std::variant<..., const char*>>` (:459, :534, :577); `failure_kind_for_reason` (:814-827) maps every unlisted literal, incl. `critical_root_not_verified`, to `NotSupported`; `intersect_intervals` (:944-994) returns `nullopt` for both undecidable and proven-empty, so `reduce_inequality_system` claims `empty_proven` from an empty accumulator (:1057-1060); `CriticalBoundary` (:176-182) is two bools, deduplicated twice (:385-395, :685-698), matched by unrigorous `double` probe with `std::size_t(-1)` sentinels (:352-378) | E-02, E-03, E-01, S-03, T-26 (new), T-03, P-02, X-01, X-02, T-12 | P0 | M | [§4](../modules/inequalities.md#4-srcinequalitiesinequality_solve.cpp--1087-loc) |

## Verification

- Files found (`find src/inequalities -type f | sort`): **4**.
- Rows marked `- [x]`: **4** (verified by counting rows; unchecked rows: 0).
- No row has a concern of `—`; no row uses `see module doc` as its analysis.
- Files left unread: **none**.
