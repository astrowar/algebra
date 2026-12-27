# Tracker — `src/calculus/` (per-file architectural analysis)

Inventory: `find src/calculus -type f | sort` — 23 files, 18,720 LOC.
Every row below was fully read (chunks for files over 200 lines)
before being marked `[x]`. Module doc:
`docs/architecture/modules/calculus.md`. New proposals registered
here and in the module doc: **T-13**, **S-06**, **X-06**. All other
IDs are reused from `TYPES_AND_STATES.md` (T-/S-/C-/P-),
`ERROR_TAXONOMY.md` (E-) and `TEST_STRATEGY.md` (X-).

| Done | File | LOC | Specific concern | Proposal ID(s) or no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|
| [x] | src/calculus/calc_detail.hpp | 101 | `confirms_antiderivative` returns `bool` (calc_detail.hpp:66); `affine_shape` nullopt conflates shape/budget; log-scan threshold lives in 3 callers | T-06, E-03 | P1 | M | modules/calculus.md#1-srccalculuscalc_detailhpp--101-loc |
| [x] | src/calculus/calc_detail.cpp | 397 | `sort_add_children` sorts by `format(a) < format(b)` (calc_detail.cpp:237); 5-leg oracle is a bool short-circuit chain (:244-268); `pow_domain_real` re-implements the 0^k matrix | C-01, T-03, T-06, T-09 | P1 | M | modules/calculus.md#2-srccalculuscalc_detailcpp--397-loc |
| [x] | src/calculus/continuity.cpp | 111 | `classify_from_sides` takes 3 Expressions → bare enum (:50); `reason` is `const char*` (:85); `Oscillatory` declared, never emitted | T-05, T-06, E-02 | P1 | M | modules/calculus.md#3-srccalculuscontinuitycpp--111-loc |
| [x] | src/calculus/diff_detail.hpp | 35 | `classify_component_block` drops `Assumptions` (:33) — diagnosis against empty hypotheses; `diff_core` nullopt conflates no-rule / sign-hypothesis / overflow | E-03, T-06 | P1 | S | modules/calculus.md#4-srccalculusdiff_detailhpp--35-loc |
| [x] | src/calculus/diff_detail.cpp | 747 | `diff_core` is optional-only (:560); `classify_node` (:626) is a second hand-maintained dispatch that can drift from `diff_core` | T-06, E-03 | P1 | M | modules/calculus.md#5-srccalculusdiff_detailcpp--747-loc |
| [x] | src/calculus/differentiate.cpp | 383 | `Result` overload returns `Error{NotSupported, const char*}` (:190); `try_derivative_orders`/`try_mixed_partial` use `FailureKind&` out-params; `apply_order` magic threshold 32 (:60) | E-02, E-03, T-12 | P1 | M | modules/calculus.md#6-srccalculusdifferentiatecpp--383-loc |
| [x] | src/calculus/integ_closure.hpp | 30 | `closure_antiderivative` returns only `std::optional<Expression>` (:22) — orbit-not-closed vs inconsistent vs undecidable indistinguishable | E-03, S-03 | P1 | S | modules/calculus.md#7-srccalculusinteg_closurehpp--30-loc |
| [x] | src/calculus/integ_closure.cpp | 283 | `coordinates_of` keys atoms by `format(atom)` (:118); `kOrbitCap=8` / `kElementNodeCap=300` (:30-31) exhaustion returns bare nullopt | C-01, T-03, T-12, T-06 | P1 | M | modules/calculus.md#8-srccalculusinteg_closurecpp--283-loc |
| [x] | src/calculus/integ_detail.hpp | 365 | `ProperPlan` has both `bool quadratic` and `quad_pieces` (:100); `liate_rank` returns bare `int` (:135); `PvRouteOutcome` has no gate record; `budget_hit` is a bool (:330) | T-10, T-06, E-01 | P1 | M | modules/calculus.md#9-srccalculusinteg_detailhpp--365-loc |
| [x] | src/calculus/integ_detail.cpp | 2561 | Almost every function returns `std::optional`/`nullopt` — factorisation vs cover-up vs quadratic-proof failures indistinguishable; `RootProbe.probe_budget_hit` (:162) conflates budget with no-root; `kMaxRootProbes` reused for different budget kinds | E-03, T-06, T-12 | P1 | L | modules/calculus.md#10-srccalculusinteg_detailcpp--2561-loc |
| [x] | src/calculus/integ_radical.hpp | 36 | `radical_forms_equal` returns `bool` (:28); `CanonBudget&` mutated by reference; `var` documented unused but required by signature | T-06 | P1 | S | modules/calculus.md#11-srccalculusinteg_radicalhpp--36-loc |
| [x] | src/calculus/integ_radical.cpp | 388 | `radical_forms_equal` is a chain of `return false` (:380-395) — multiple bases vs q>6 vs collision vs budget all one value; `absorb_scaled_bases` fallback is silent | T-06, E-01 | P1 | M | modules/calculus.md#12-srccalculusinteg_radicalcpp--388-loc |
| [x] | src/calculus/integ_trigpow.hpp | 43 | `power_basis_equal` returns `bool` (:38) — which of the 3 attempts proved it is hidden; normalisers return bare `Expression` with no change signal | T-06 | P1 | S | modules/calculus.md#13-srccalculusinteg_trigpowhpp--43-loc |
| [x] | src/calculus/integ_trigpow.cpp | 441 | Pythagorean rule is implemented twice (here and `internal/trig_identities.cpp`); `power_basis_equal` attempt order is load-bearing but only in comments; `hyperbolic_definition_pass` ignores the caller's budget | C-02, T-06 | P1 | M | modules/calculus.md#14-srccalculusinteg_trigpowcpp--441-loc |
| [x] | src/calculus/integrate.cpp | 5167 | 5,167-line `std::optional` cascade — no shape / oracle-rejected / depth-exhausted are one nullopt; trail copied by value with linear `expr_equal` scan; `integrate_definite` gate chain uses `bool& inconclusive` out-param; several `missing(NotSupported)` calls carry no refusal (:3512, :3517, :4127) | S-03, E-03, T-13, S-06, T-06, E-02 | P1 | L | modules/calculus.md#15-srccalculusintegratecpp--5167-loc |
| [x] | src/calculus/limit.cpp | 288 | `from_point` asserts `ProofOrigin::ExactComputation` from `status == Exists && failure == None` (:56); `blocking_kind` invents `NotSupported` (:129); `limit_multivariate` returns bare `NotSupported` (:250) | T-06, E-01, E-02 | P1 | M | modules/calculus.md#16-srccalculuslimitcpp--288-loc |
| [x] | src/calculus/limit_detail.hpp | 124 | `PointResult.failure` defaults to `None` and `status` to `Unknown` (:58) — default result indistinguishable from no-rule; `CanonBudget&` lifetime is caller-managed; `used_cancellation` is a bool | E-05, T-06 | P1 | S | modules/calculus.md#17-srccalculuslimit_detailhpp--124-loc |
| [x] | src/calculus/limit_detail.cpp | 2810 | `eval_pow` re-implements the 0^k matrix (:122-135); `publishable_value` is a bool gate (:1346); `kMaxCancellationRounds`/`kMaxPoleMultiplicity`/`kMaxSeriesOrder` are local literals; ~20 `if` tail strategies in `infinite_limit` with identity only in comments | T-09, T-06, S-03, T-12 | P1 | L | modules/calculus.md#18-srccalculuslimit_detailcpp--2810-loc |
| [x] | src/calculus/rational_shape.cpp | 322 | `RationalShapeReport.origin` asserted `ExactComputation` for every `Analyzed` result (:190); `RealRootCompleteness` decided by `residual.size()` heuristic (:230-255); `refused` pairs `NotARationalRatio` with both `InvalidArgument` and `NotSupported` | T-06, P-02 | P1 | M | modules/calculus.md#19-srccalculusrational_shapecpp--322-loc |
| [x] | src/calculus/series.cpp | 1462 | `order > kMaxOrder` vs `order >= kMaxOrder` differ by one and both are `ResourceLimit` (:664 vs :913); `named_refusal` maps divergent / conditional / out-of-family all to `NotSupported` (:1262, :1280, :1413); three log-scan owners exist | E-01, T-12, T-05 | P1 | M | modules/calculus.md#20-srccalculusseriescpp--1462-loc |
| [x] | src/calculus/series_extensions.cpp | 270 | `order > 64` hard-coded cap (:30) duplicates `series.cpp`'s `kMaxOrder`; `radius_unknown()` returns `NotSupported` for not-established (:168); `flatten_towers` `std::function` — no separate proposal: local, bounded allocation, no observable defect (see module doc §21) | E-01, E-05, T-12 | P1 | S | modules/calculus.md#21-srccalculusseries_extensionscpp--270-loc |
| [x] | src/calculus/sum_product.cpp | 1794 | `divergent()` sets `failure = NotSupported` (:106) — proved divergence indistinguishable from unevaluated; `unknown()` returns `NotSupported` (:1646); geometric reader duplicated in `series.cpp`; `infinite_sum` cascade hides which family failed | E-01, S-03, C-01 | P1 | M | modules/calculus.md#22-srccalculussum_productcpp--1794-loc |
| [x] | src/calculus/vector_ops.cpp | 562 | `DiffComponentOutcome` carries value + kind + `const char* reason` + cause (:45); `diff_component` derives twice (:70-80); `hessian_impl` symmetry is a bool → `ReportedUnverified` with string reason; `normalized_vars` is an identity function (:28) | T-06, E-02 | P1 | M | modules/calculus.md#23-srccalculusvector_opscpp--562-loc |

## Verification

- Files found (`find src/calculus -type f | sort`): **23**.
- Rows marked `[x]`: **23** (verified by counting table rows whose first cell is a checked box; unchecked rows: 0).
- Rows with concern `—`: **none**.
- Rows with a no-proposal reason instead of an ID: **none** —
  every file has at least one (reused or new) proposal ID.
  The single non-proposal note is the `flatten_towers`
  `std::function` in `series_extensions.cpp` (§21 of the module
  doc), which is a sub-item of a file that otherwise has
  proposals (E-01/E-05/T-12).
- Pre-existing modifications (from the initial `git status
  --short`) were preserved: only the two files above were
  written; no production/test code was modified, and nothing
  was committed or reverted.
