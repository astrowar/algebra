# Tracker — `src/algebra/` (per-file architectural analysis)

Inventory: `find src/algebra -type f | sort` — 17 files, 12,488 LOC.
Every row below was fully read (chunks for files over 200 lines)
before being marked `[x]`. Module doc:
`docs/architecture/modules/algebra.md`. New proposals registered
here and in the module doc: **T-18, T-19, T-20, T-21, T-22, T-23,
C-07, C-08, S-09, S-10, P-05, X-07** (allocated from the next free
ranges because T-13…T-17, C-05/C-06, P-04, S-06…S-08 and X-06 were
already allocated with different meanings by other module analyses).
All other IDs are reused from `docs/architecture/TYPES_AND_STATES.md`
(T-/S-/C-/P-), `ERROR_TAXONOMY.md` (E-) and
`docs/architecture/TEST_STRATEGY.md` (X-). No file is a no-proposal
file; every row carries a concrete proposal.

| Done | File | LOC | Specific concern | Proposal ID(s) or no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|
| - [x] | src/algebra/arith_fold.cpp | 1002 | Exhaustive family/subtype switches in `normalize_container` (:780) and `fold_exact` (:887) act on only 2–4 heads; `LikeFold.budget{512}` (:133) and `merge_exponent` budget (:281) are unnamed caps with silent canonical/legacy fallback; `fold_product` zero return (:589) and `fold_pow` 0^0 handling (:647) encode zero policy per-function | C-07, S-09, T-09, C-03 | P1 | M | [§1](../modules/algebra.md#1-srcalgebraarith_foldcpp--1002-loc) |
| - [x] | src/algebra/arith_fold.hpp | 238 | `merge_power_factors` takes three positional bools (`preserve_mul_base`, `absorb_unitary_fractions`, `fold_result`, :142) whose order encodes caller identity; parallel-vector scan with `group_from_pow` flag array (:168) | T-18 (new), T-03 | P1 | M | [§2](../modules/algebra.md#2-srcalgebraarith_foldhpp--238-loc) |
| - [x] | src/algebra/complex.cpp | 560 | Three disagreeing caps: depth 8 in `lit_of_depth` (:96), `WalkCtx` budget 2048/depth 128 (:31, :446), `\|k\|<=4096` in `fold_pow` (:229); `*_report` maps non-literal to `NotSupported` with `nullptr` reason (:520, :557); exhaustive `reduce_node` switch (:276) | S-09, E-02, C-07 | P1 | M | [§3](../modules/algebra.md#3-srcalgebracomplexcpp--560-loc) |
| - [x] | src/algebra/expand.cpp | 910 | Four traversals each with exhaustive switch (`:67, :201, :325, :726`); canon cut returns structural-fallback expansion with `FailureKind::None` (`expand_report:507`); `expand_binomial_pow` hard-codes `n>64` (:40) | S-03, C-07, T-12 | P1 | M | [§4](../modules/algebra.md#4-srcalgebraexpandcpp--910-loc) |
| - [x] | src/algebra/expand_factor_detail.cpp | 781 | Three budget accounts (`CanonBudget`, `ScanWorkAccount` 8192 (:68), divisor `1<<20`) collapse to `std::optional` + `bool* truncated`/`const char* abort` out-params (:755); `find_rational_root` conflates no-root and interrupted (:420) | T-20 (new), S-09, E-03 | P1 | M | [§5](../modules/algebra.md#5-srcalgebraexpand_factor_detailcpp--781-loc) |
| - [x] | src/algebra/expand_factor_detail.hpp | 102 | `FactorResult` has no completeness field (:90); `factorize` takes `const char** abort_reason` (:99); `reciprocal` precondition `r!=0` is comment-only (:56) | T-20 (new), S-04 | P1 | S | [§6](../modules/algebra.md#6-srcalgebraexpand_factor_detailhpp--102-loc) |
| - [x] | src/algebra/factor.cpp | 353 | `FactorFail` enum (:66) invented to recover a distinction `ef::factorize` lost; normalize budget cut reported as `InvalidArgument` (:104); `factor_list_report` zero refusal and abort-with-factored success path (:311, :317); `FactorListReport.failure` defaults to `NotSupported` | T-20 (new), E-01, E-05 | P1 | M | [§7](../modules/algebra.md#7-srcalgebrafactorcpp--353-loc) |
| - [x] | src/algebra/groebner.cpp | 1863 | `Coeff` tagged union carries field per value with no prime-match check (:23); `Poly` sortedness invariant is comment-only (:176); `Ctx` first-error + clock state with no RAII (:187); `is_groebner` bare `bool` (:1185); `extract_level` `bool` + `const char** refusal` (:1694) | T-21 (new), T-22 (new), S-10 (new), E-01 | P1 | L | [§8](../modules/algebra.md#8-srcalgebragroebnercpp--1863-loc) |
| - [x] | src/algebra/parity.cpp | 148 | `report.verified=true` after `equivalent(...)` (:117, :122) records no closing identity; five `decompose_fraction` `nullopt` shapes (:29, :45, :54, :58) all report `"parity_form_outside_rational_domain"` (:109); `Neither` unreachable by construction | P-05 (new), T-06, E-02 | P1 | S | [§9](../modules/algebra.md#9-srcalgebraparitycpp--148-loc) |
| - [x] | src/algebra/polynomial.cpp | 1380 | `KFrac` den-never-zero by comment (:187) and `PVoly` (:281) duplicate `RatFn`; three dense representations (`KFrac`, `RationalSlice`, `RatFn`); `sorted_variables` (:141) re-implemented; `budget.limit+1` guards (:363, :1127); `*_report` collapses `nullopt` to `NotSupported`/`nullptr` | T-19 (new), T-04, C-08, E-01 | P1 | M | [§10](../modules/algebra.md#10-srcalgebrapolynomialcpp--1380-loc) |
| - [x] | src/algebra/rational.cpp | 619 | `frontier_of` maps every `Tagged::reason` to `InvalidArgument` (:545); `canon_keys` duplicates `sorted_variables` (:116); `DenominatorShape` built by two paths with no attempt record (:186-245); `rational_equivalent` proof unrecorded (:586) | T-19 (new), E-01, E-02, X-07 | P1 | M | [§11](../modules/algebra.md#11-srcalgebrarationalcpp--619-loc) |
| - [x] | src/algebra/rational_reduce.cpp | 440 | Caps `kMaxExponent`/`kMaxLeaves`/`kMaxBases` (:28-33) reported as `InvalidArgument`/`"outside_polynomial_domain"` (:313) instead of budget exhaustion; certificate failure maps to `InvalidArgument` (:397); two exhaustive switches (:50, :145) | E-01, S-09, C-07 | P1 | M | [§12](../modules/algebra.md#12-srcalgebrarational_reducecpp--440-loc) |
| - [x] | src/algebra/simplify.cpp | 1044 | `choose_searched` discards truncation; `simplify_report` re-runs the search a second/third time to recover `search.truncated` (:790, :1010); `RewriteFunctor` `void* context` cached presets ignore `Assumptions` (:640); BUG-21 zero-numerator convention per-function (:148) | S-03, T-05, C-03, T-09 | P1 | L | [§13](../modules/algebra.md#13-srcalgebrasimplifycpp--1044-loc) |
| - [x] | src/algebra/simplify_detail.cpp | 628 | `rf_from_expr` exhaustive switch (:300); `rf_reduce` three silent-skip stages (:505); `atom_keys_of`/`shared_atoms` (:260) are 4th/5th atom helpers; `collect_atoms` returns `nullopt` for atom-free input (:175) | T-19 (new), C-08, E-02 | P1 | M | [§14](../modules/algebra.md#14-srcalgebrasimplify_detailcpp--628-loc) |
| - [x] | src/algebra/simplify_detail.hpp | 213 | `RatFn` bare struct with no den!=0 invariant (:96); `degree_in` returns `-1` sentinel for absent (:54); `Tagged.reason` is raw `const char*` (:204); render-order convention stated only in prose (:6) | T-19 (new), T-04, E-02 | P1 | S | [§15](../modules/algebra.md#15-srcalgebrasimplify_detailhpp--213-loc) |
| - [x] | src/algebra/structural.cpp | 1013 | `n_evaluate` has three absence shapes (`nullopt` vs `Expression()` for domain/non-finite/not-numeric, :602, :623, :677); fifth `0^0` re-implementation (:624, :672); exhaustive `eval_numeric_node` switch (:931); unbounded `replace_deep` recursion | T-09, E-03, C-07 | P1 | M | [§16](../modules/algebra.md#16-srcalgebrastructuralcpp--1013-loc) |
| - [x] | src/algebra/trigonometric.cpp | 1194 | `addition_formula` `default:` falls through to `quotient_formula` (:89-148); `to_trig_tree` calls `assemble_trig` twice (:826); `rebuild_with` hand-recomputes `Node::depth` with unchecked `uint16_t` cast (:28); `monomial_content` duplicates content extraction (:880) | T-23 (new), C-07, C-08 | P1 | M | [§17](../modules/algebra.md#17-srcalgebratrigonometriccpp--1194-loc) |

## Verification

- Files found (`find src/algebra -type f | sort`): **17**.
- Rows marked `- [x]`: **17** (verified by counting rows; unchecked rows: 0).
- No row has a concern of `—`; no row uses `see module doc` as its analysis.
- No production or test code was modified; only
  `docs/architecture/modules/algebra.md` and this tracker were written.
