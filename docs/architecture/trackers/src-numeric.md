# Tracker: `src/numeric/` (per-file architectural analysis)

Source of truth for this fragment: `docs/architecture/modules/numeric.md`.
One row per file from `find src/numeric -type f | sort` (11 files, 7,600 LOC).
A row is `- [x]` only after the file was read completely (large files in
200-line chunks). No production or test code was modified. Pre-existing
working-tree modifications were preserved untouched.

New proposal IDs registered here and in `modules/numeric.md`: **T-24,
T-25, P-06, E-07, S-11, X-08**. All other IDs are reused from
`TYPES_AND_STATES.md` (T-/S-/C-/P-), `ERROR_TAXONOMY.md` (E-) and
`TEST_STRATEGY.md` (X-).

| # | File | LOC | Read | Specific concern | Proposal ID(s) / no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|---|
| 1 | `src/numeric/integrate.cpp` | 1101 | - [x] | `status_to_halt` default collapses GoalNotReached/EvaluationLimit/NotConverged into `Halt::Budget` (`:747`); `classify` maps Diverged and Singularity to `InvalidArgument` (`:253,258`); `QuadKernel`/`refine` mutate shared state and the mass guard downgrades with `ResourceLimit` (`:515-530`); sticky `MultiState.halt` merge (`:1006-1010`) | S-11 (new), E-04, E-07 (new), P-06 (new); T-12, X-08 (new) reused/added | P1 | M | [§1](../modules/numeric.md#1-srcnumericintegratecpp) |
| 2 | `src/numeric/num_detail.cpp` | 1332 | - [x] | Three exhaustive family/subtype switches (`eval_node` `:825`, `sample_node` `:1001`, `gauss_lit` `:1190`) fall through silently on new types; Bernoulli table copied five times (`:80,355,401,430,479`); caps 120/400/100/4096/64/8 are file literals | C-07 reused; T-12 reused | P1 | M | [§2](../modules/numeric.md#2-srcnumericnum_detailcpp) |
| 3 | `src/numeric/num_detail.hpp` | 151 | - [x] | `sample_double_with` bindings are an untyped `vector<pair<Expression, Rational>>` (`:91-93`) looked up by first `expr_equal` match (`num_detail.cpp:948`); three binding representations in the module; `Expression()` var sentinel is load-bearing | T-25 (new) | P2 | S | [§3](../modules/numeric.md#3-srcnumericnum_detailhpp) |
| 4 | `src/numeric/ode_advanced.cpp` | 200 | - [x] | Honest named-absence stubs, but refusal reasons are `const char*` literals (`system_absence_reason` `:82-88`, per-face strings `:100-154`) and default-constructed outcomes rely on header `NotSupported` default; validation duplicated per face | E-02 reused; E-05 reused | P1 | S | [§4](../modules/numeric.md#4-srcnumericode_advancedcpp) |
| 5 | `src/numeric/ode.cpp` | 1167 | - [x] | One `WalkState` for RK4/adaptive/Adams with method-only fields (`:330-333`); `append_node` publishes `decimal_unit` error with `BoundKind::Unknown` (`:289-300`); `StepTooSmall` and caps both map to `ResourceLimit`, bad anchor and bad tolerance share one `InvalidArgument` (`:822-826`); `error_witness` is a bare double, adaptive only (`:860`) | P-06 (new), E-01, E-07 (new) reused/added | P1 | M | [§5](../modules/numeric.md#5-srcnumericodecpp) |
| 6 | `src/numeric/optimize.cpp` | 272 | - [x] | Convergence is `below_resolution(*state)` bool (`:214`) publishing `Converged` + `ConvergenceNotVerified`; `decimal_unit(digits)` published as `Estimated` error (`:169-175,187`); negation flipped post-hoc guarded by `!result.point.empty()` (`:254`); dead `budget = 100000` default (`:81`) | T-24 (new), P-06 (new); T-12 reused | P1 | S | [§6](../modules/numeric.md#6-srcnumericoptimize.cpp) |
| 7 | `src/numeric/result.cpp` | 138 | - [x] | Bridges drop proof: `results_from_roots` publishes only `roots.front()` (`:74-78`) and `precision_digits = 0` / `Unspecified` are invented (`:46,87`); `result_from_n_sum` duplicates the `ConvergenceNotVerified` warning (`:110-115`) and re-derives method coarser than `method_used` | P-06 (new), E-03 reused; E-05 reused | P1 | S | [§7](../modules/numeric.md#7-srcnumericresultcpp) |
| 8 | `src/numeric/roots.cpp` | 1098 | - [x] | `CoeffMap`/`GaussCoeffMap` uninvarianted; degree recovered via `rbegin()->first` in four places; `multiplicity_of` vs `multiplicity_of_gauss` duplicate Ruffini loops (`:255,315`); `record_root` dedups by `re.value` only (`:439-444`); incomplete results publish `Converged`/`None` with string reason (`:842-849`); budgets are `long long&` | T-04 reused; P-06 (new), T-03, T-12 reused; E-01, E-07 (new), X-08 (new) | P1 | M | [§8](../modules/numeric.md#8-srcnumericroots.cpp) |
| 9 | `src/numeric/sum.cpp` | 422 | - [x] | `convergence_verified` is stored from `options.verify_convergence` (`:214,384-390`), not measured; `double_accumulation` sets `convergence_verified = true` for an Estimated rounding radius (`:299`); `uncalled_sum` relies on header `NotSupported` default (`:192`) | P-06 (new); T-06, E-01, E-05 reused; X-08 (new) | P1 | S | [§9](../modules/numeric.md#9-srcnumericsumcpp) |
| 10 | `src/numeric/transcendent.cpp` | 1598 | - [x] | `NumvTrack` is three states (exact/approx/complex) plus a `const char* method` in one struct (`:260-285`); `numv_combine` `default:` performs division (`:547,588,593`); private `Frac` arithmetic duplicates `canon_rat_*` (`:40-85`); per-kind error floors are switch-local literals | T-24 (new); C-01, C-07 reused; X-08 (new) | P1 | M | [§10](../modules/numeric.md#10-srcnumerictranscendentcpp) |
| 11 | `src/numeric/value.cpp` | 121 | - [x] | Outside exact/Gaussian trajectory returns `NotSupported` (`:93,117`) instead of a proof kind, with string reasons; `digits` validated but never used for exact trajectories (`:80,100`) | E-01, E-02, E-05 reused | P1 | S | [§11](../modules/numeric.md#11-srcnumericvalue.cpp) |

## Verification

- Files found by `find src/numeric -type f | sort`: **11**.
- Table rows (one per file): **11**, every one with a checked box in the
  Read column (`grep -c '^| [0-9]* | `src/numeric/.*| - \[x\]'` = 11).
- No row has a placeholder concern; every row cites specific `file:line`
  evidence and a proposal ID or a no-proposal reason (all 11 files have
  proposals; none required a no-proposal justification).
- LOC values match `wc -l` on the 11 files (total 7,600).
