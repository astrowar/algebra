# Tracker: `src/internal/` (64 files)

Source inventory: `find src/internal -type f | sort` (64 files, 10,180 LOC,
verified with `wc -l`). A row is checked `- [x]` only after the file was read
completely (chunked reads for files over 200 lines). All 64 rows are checked;
no file was left unread. Pre-existing working-tree modifications
(`src/internal/node_build.cpp`, `src/internal/poly_canon.cpp`, and 26 other
files) were preserved untouched; this tracker is documentation only.

Proposal IDs: reused from `docs/architecture/TYPES_AND_STATES.md` (T-/S-/C-/P-),
`docs/architecture/ERROR_TAXONOMY.md` (E-), `docs/architecture/TEST_STRATEGY.md` (X-);
new IDs T-18, T-19, T-20, T-21, C-07, S-09, P-05, E-06, X-07 are registered in
`docs/architecture/modules/internal.md` (New proposal registry) and defined in
their primary sections there.

| Read | Path | LOC | Specific concern (evidence in modules/internal.md) | Proposal ID(s) or no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|
| - [x] | src/internal/ast_args.cpp | 569 | `finite_real_sign` (153) under unchecked `is_finite_real_term` precondition; duplicate `binder_of` (343) vs `binders.hpp`; exhaustive family/subtype switches | T-21, C-07 | P1 | M | [section 1](../modules/internal.md) |
| - [x] | src/internal/ast_args.hpp | 133 | `finite_real_sign` precondition is documentation-only (62-68); `ast_arg_at` null-masking unenforced arity check | T-21 | P1 | M | [section 2](../modules/internal.md) |
| - [x] | src/internal/atom_intern.hpp | 123 | Process-global function-local static interner, monotonic never-reused IDs, no eviction; `key_of` calls `reject()` on out-of-domain ID | T-19 | P1 | L | [section 3](../modules/internal.md) |
| - [x] | src/internal/binders.hpp | 163 | Exhaustive switch with only Calculus cases working; Sum/Product arity read without guard; duplicate in `ast_args.cpp` | C-07 | P1 | M | [section 4](../modules/internal.md) |
| - [x] | src/internal/canon_flat_map.hpp | 413 | `raw()` exposes mutable backing vector breaking sortedness; `at()` calls `reject()` on missing key; `operator[]` default-constructs | S-04, X-07 | P1 | M | [section 5](../modules/internal.md) |
| - [x] | src/internal/complex_rules.cpp | 225 | Second `Q(i)` arithmetic via `gauss_rat`; `.args()` allocation bypassing `ast_arg_at` (161, 165); exhaustive switch scaffolding | T-20, C-07 | P1 | M | [section 6](../modules/internal.md) |
| - [x] | src/internal/complex_rules.hpp | 21 | No proposal: single fallible `complex_candidate` declaration; defects live in §6/§22 | No proposal: declaration-only header; T-20 migration registered at §6 and §22 | n/a | n/a | [section 7](../modules/internal.md) |
| - [x] | src/internal/conditional_rules.cpp | 249 | `default:` fallthrough to `inverse_composition_rule` with ~20 empty `case` arms (214-240); `bounded_by` linear `expr_equal` scan | T-06, E-02 | P1 | M | [section 8](../modules/internal.md) |
| - [x] | src/internal/conditional_rules.hpp | 41 | No proposal: signatures already carry `Assumptions` + `std::optional`; dispatcher body is §8's defect | No proposal: declaration-only header; §8 proposal changes dispatcher body only | n/a | n/a | [section 9](../modules/internal.md) |
| - [x] | src/internal/dense_rat_poly.cpp | 226 | `RootScanResult` two bools conflate cap/non-integer/fits failures; `poly_gcd_monic` re-implements Euclid loop; `ruffini_deflate` precondition unchecked | T-04, P-05 | P1 | M | [section 10](../modules/internal.md) |
| - [x] | src/internal/dense_rat_poly.hpp | 104 | `Dense` bare alias (32) with empty==zero/leading-nonzero as convention; `RootScanResult` bools (60-61) | T-04 | P1 | M | [section 11](../modules/internal.md) |
| - [x] | src/internal/embedded_eh_shim.cpp | 22 | No proposal: single `extern "C"` link symbol returning honest `nullptr`/`-1`; no state or failure channel | No proposal: growing a real demangler re-introduces the dead-code/profile problems the shim removes | n/a | n/a | [section 12](../modules/internal.md) |
| - [x] | src/internal/exp_rules.cpp | 127 | `exp_arg_add` O(n²) pairwise `expr_equal` fusion; budget spent only in `collect_exp_term`, not fusion loop | T-03 | P2 | M | [section 13](../modules/internal.md) |
| - [x] | src/internal/exp_rules.hpp | 30 | No proposal: signatures correctly carry `CanonBudget&` + `Assumptions`; fusion defect is §13's | No proposal: declaration-only header; T-03 change is internal to the .cpp | n/a | n/a | [section 14](../modules/internal.md) |
| - [x] | src/internal/flat_hash_map.cpp | 106 | Growth-before-probe ordering handles empty table only by statement order; `find` copies value by value | No proposal: append-only single-instantiation (`AtomId`) contract documented; lifetime question is T-19 at §3 | n/a | n/a | [section 15](../modules/internal.md) |
| - [x] | src/internal/flat_hash_map.hpp | 104 | No proposal: deliberately minimal append-only interning table; no-iteration contract is by design | No proposal: replacing with `std::unordered_map` re-introduces per-node heap allocation the header removes | n/a | n/a | [section 16](../modules/internal.md) |
| - [x] | src/internal/fn_catalog.cpp | 89 | Hand-written `kTable` (19) with no `static_assert` tying size to `FnKind` enum; linear scan | T-08 | P0 | S | [section 17](../modules/internal.md) |
| - [x] | src/internal/fn_catalog.hpp | 118 | Flat `FnSpec` (89-106) with sentinel values and no invariant tying `has_primitive` to valid `prim_target` | T-08 | P0 | S | [section 18](../modules/internal.md) |
| - [x] | src/internal/free_symbols.hpp | 169 | `id_in` linear scans make collection O(n²); no budget/depth cap; binder handling split into second phase after switch | C-07, X-01 | P1 | M | [section 19](../modules/internal.md) |
| - [x] | src/internal/gauss_detail.cpp | 93 | `gauss_pow` returns `std::optional` that can never be `nullopt`; `gauss_inv` double-checks infallible divisions | T-20 | P1 | M | [section 20](../modules/internal.md) |
| - [x] | src/internal/gauss_detail.hpp | 81 | Public mutable `Gauss` fields; `im != 0` invariant is a comment, not a type | T-20 | P1 | M | [section 21](../modules/internal.md) |
| - [x] | src/internal/gauss_rat.hpp | 97 | Second `Q(i)` arithmetic; magic `depth >= 8` cap; `expr.args()` bypassing `ast_arg_at` (35) | T-20 | P1 | M | [section 22](../modules/internal.md) |
| - [x] | src/internal/hold_scope.hpp | 26 | No proposal: single predicate, `Inactive` fallthrough documented; only callers iterate real children | No proposal: dispatch table for four `HoldKind` values adds machinery without removing a real risk | n/a | n/a | [section 23](../modules/internal.md) |
| - [x] | src/internal/input_guards.cpp | 53 | `require_*` call `reject()` (abort channel) for caller input; `hi < lo` no-ceiling sentinel invisible at call sites | E-02, S-04 | P1 | S | [section 24](../modules/internal.md) |
| - [x] | src/internal/input_guards.hpp | 50 | No proposal: declarations state the intended contracts accurately; bodies are §24's defect | No proposal: declaration-only header; §24 adds fallible variants there | n/a | n/a | [section 25](../modules/internal.md) |
| - [x] | src/internal/iterate.hpp | 90 | Cycle history `std::vector<Expression>` scanned with `operator==`; `IterateStatus` records no which-budget/how-many | E-03, T-03 | P2 | M | [section 26](../modules/internal.md) |
| - [x] | src/internal/linear_form.cpp | 118 | Magic `depth > 32` cap (36) with no budget parameter; `Mul` convolution discards whole term on degree overflow | T-12 | P2 | S | [section 27](../modules/internal.md) |
| - [x] | src/internal/linear_form.hpp | 41 | No proposal: null-means-absent convention is regression-pinned (SOLV-001); changing to `optional` rewrites every consumer | No proposal: documented contract, no second owner; arithmetic cap is §27's | n/a | n/a | [section 28](../modules/internal.md) |
| - [x] | src/internal/node_build.cpp | 112 | `Node::depth` cached value maintained by hand in three places; `push_operand` aborts, no fallible build path | S-04 | P0 | M | [section 29](../modules/internal.md) |
| - [x] | src/internal/node_build.hpp | 50 | `note_child_depth` undocumented escape hatch making depth invariant caller-memory-dependent | S-04 | P0 | M | [section 30](../modules/internal.md) |
| - [x] | src/internal/nonzero_canon.cpp | 71 | `exact_rational_exponent` calls unbounded `full_simplify` per exponent; `nonzero_item` bypasses canonicalization | T-18, E-06 | P1 | M | [section 31](../modules/internal.md) |
| - [x] | src/internal/nonzero_canon.hpp | 56 | No proposal: constant + declarations state the contract; esp32 mirror is an S-05 owner decision | No proposal: declaration-only header; unbounded `full_simplify` is §31's defect | n/a | n/a | [section 32](../modules/internal.md) |
| - [x] | src/internal/notable_angles.cpp | 178 | Function-local static tables scanned linearly with `Expression` equality; no completeness assertion for rows | X-07 | P2 | S | [section 33](../modules/internal.md) |
| - [x] | src/internal/notable_angles.hpp | 56 | No proposal: three data-only lookup signatures are the correct boundary; completeness is a test | No proposal: declaration-only header; X-07 test registered at §33 | n/a | n/a | [section 34](../modules/internal.md) |
| - [x] | src/internal/poly_canon.cpp | 1866 | One `nullopt` for domain/budget/depth/exponent-cap failures; private `rat_*` second arithmetic; global scratch buffers; shared budget across sides | T-18, E-06, S-09, T-19 | P0 | L | [section 35](../modules/internal.md) |
| - [x] | src/internal/poly_canon.hpp | 373 | `CanonBudget` plain mutable struct, `limit = 4096` magic; `CanonRatForm` den-never-zero unenforced; unused `<map>` include | T-18, S-09, T-12 | P1 | M | [section 36](../modules/internal.md) |
| - [x] | src/internal/poly_divrem.hpp | 75 | Euclidean loop takes no budget; `deg(a) < deg(b)` empty-quotient convention differs per caller | S-09 | P2 | S | [section 37](../modules/internal.md) |
| - [x] | src/internal/positivity.hpp | 126 | Proof-as-bool; header admits `limit_detail` adds `exp(u)` on top, so "provably positive" means two things | T-21 | P1 | M | [section 38](../modules/internal.md) |
| - [x] | src/internal/power_rules.cpp | 185 | `a^0 → 1` (101) without `Nonzero` hypothesis, diverging from `poly_canon` guard; two-call finite-real protocol | T-09, T-21, C-07 | P1 | M | [section 39](../modules/internal.md) |
| - [x] | src/internal/power_rules.hpp | 18 | No proposal: single fallible signature is correct; zero-power divergence is §39's | No proposal: declaration-only header; T-09 change is internal to the .cpp | n/a | n/a | [section 40](../modules/internal.md) |
| - [x] | src/internal/rat_detail.cpp | 498 | `literal_rational_of` unbounded recursion; `rat_half` `value_or(value)` masks division; `decided` hardcoded true (352) | E-02, T-12, X-01 | P1 | M | [section 41](../modules/internal.md) |
| - [x] | src/internal/rat_detail.hpp | 155 | `RatVec`/`RatGrid` bare aliases with no rectangularity invariant; `consistent`/`decided` bools (135-136) | T-04, P-05 | P1 | M | [section 42](../modules/internal.md) |
| - [x] | src/internal/rat_z.cpp | 436 | Second atom-key scheme deliberately maintained by decision; `rational_difference_zero` bool conflates budget with non-zero; linear `integer_power` | C-01, P-05, T-18 | P1 | L | [section 43](../modules/internal.md) |
| - [x] | src/internal/rat_z.hpp | 41 | Public mutable `RatZ` fields; denominator-never-empty invariant maintained only by constructors | P-05, T-04 | P1 | M | [section 44](../modules/internal.md) |
| - [x] | src/internal/simplify_candidate.cpp | 154 | Fresh `CanonBudget fold_budget{256}` (56) uncharged against caller; `Assumptions{}` passed to exp/conditional rules | S-02, S-09 | P1 | M | [section 45](../modules/internal.md) |
| - [x] | src/internal/simplify_candidate.hpp | 21 | No proposal: signature already carries the budget; budget-lease defect is §45's implementation | No proposal: declaration-only header; §45 changes spending, not the signature | n/a | n/a | [section 46](../modules/internal.md) |
| - [x] | src/internal/small_sort.hpp | 33 | No proposal: bounded ROM-05 experiment, O(n²) warning documented, all callers budget-bounded | No proposal: runtime size guard would re-introduce the overhead the experiment exists to avoid | n/a | n/a | [section 47](../modules/internal.md) |
| - [x] | src/internal/special_values.cpp | 563 | Magic caps (50/20/41/2000/32) unnamed; `canonically_is` fresh `CanonBudget{256}` per call; duplicate `rational_integer_power` call | T-12, E-06, X-01 | P1 | M | [section 48](../modules/internal.md) |
| - [x] | src/internal/special_values.hpp | 63 | No proposal: declarations state the fallible contract; caps and uncharged fold are §48's | No proposal: declaration-only header; §48 changes bodies and adds a budget parameter | n/a | n/a | [section 49](../modules/internal.md) |
| - [x] | src/internal/sqrt_detail.cpp | 41 | No proposal: Newton floor with proven upper-bound guess and correction loops; termination is mathematical | No proposal: adding a budget parameter changes a signature whose callers already bound input sizes | n/a | n/a | [section 50](../modules/internal.md) |
| - [x] | src/internal/sqrt_detail.hpp | 28 | No proposal: two declarations are the complete surface; termination argument is §50's | No proposal: declaration-only header from the D6 pure relocation | n/a | n/a | [section 51](../modules/internal.md) |
| - [x] | src/internal/square_collapse.cpp | 169 | O(n²) pair scan with budget spent only after match; `match_squared` pointer-lifetime history (DEC-54) | T-03, X-01 | P2 | M | [section 52](../modules/internal.md) |
| - [x] | src/internal/square_collapse.hpp | 21 | No proposal: signature correctly carries the budget; scan cost is §52's | No proposal: declaration-only header; §52 changes the scan, not the declaration | n/a | n/a | [section 53](../modules/internal.md) |
| - [x] | src/internal/stack_budget.cpp | 28 | No proposal: single-channel depth budget with measured frame sizes; `reserved_bytes` unused is a ledger artefact | No proposal: zero-cost `constexpr` accessor is the intended shape; T-12 work is at §36/§48 | n/a | n/a | [section 54](../modules/internal.md) |
| - [x] | src/internal/stack_budget.hpp | 35 | No proposal: single-owner `constexpr` 512 for both modes, history documented | No proposal: declaration-only header; caps actually live at §36/§48 | n/a | n/a | [section 55](../modules/internal.md) |
| - [x] | src/internal/text.cpp | 203 | `format_fixed` bool+`out` conflates nan/inf/out-of-range; `write_unsigned` returns `0` for three distinct failures | E-02 | P2 | S | [section 56](../modules/internal.md) |
| - [x] | src/internal/text.hpp | 106 | No proposal: boundary contract is the point of the header; bool+`out` shape is §56's | No proposal: declaration-only header; §56 return-shape change is a call-site migration | n/a | n/a | [section 57](../modules/internal.md) |
| - [x] | src/internal/trace.cpp | 78 | Unsynchronized static store; `trace_drain` copies whole vector then clears | No proposal: diagnostic-only, single-thread convention documented; compile-time zero when off | n/a | n/a | [section 58](../modules/internal.md) |
| - [x] | src/internal/trace.hpp | 84 | No proposal: zero-cost-off `TRACE_STEP` macro is the design; static-store race is §58's documented trade-off | No proposal: declaration-only header; diagnostic-only trade-off documented at §58 | n/a | n/a | [section 59](../modules/internal.md) |
| - [x] | src/internal/trig_identities.cpp | 219 | `trig_id_equal` bool conflates budget failure with unproven; `expr_equal` fallback masks stage; load-bearing cascade order untested | P-05, T-06, S-09 | P1 | M | [section 60](../modules/internal.md) |
| - [x] | src/internal/trig_identities.hpp | 68 | `trig_id_equal` bool cannot distinguish unproven from proven-not-equal | P-05 | P1 | M | [section 61](../modules/internal.md) |
| - [x] | src/internal/unreachable.hpp | 38 | No proposal: `context` discarded in GCC/MSVC branches; purpose is fail-loud portability, not diagnostics | No proposal: threading context into a log re-introduces a dependency the header explicitly avoids | n/a | n/a | [section 62](../modules/internal.md) |
| - [x] | src/internal/walk.cpp | 191 | `Hold` handling duplicated between rebuilders; `linear_index` O(n²) returning dangling `const Node*`; `form_seen` linear scan | C-07, T-10, T-03 | P2 | M | [section 63](../modules/internal.md) |
| - [x] | src/internal/walk.hpp | 60 | `linear_index` returns `std::vector<const Node*>` (dangling risk); pre/post visitor depth asymmetry undocumented | T-10 | P2 | S | [section 64](../modules/internal.md) |

## Verification

- Checked rows (`- [x]`): 64
- Files found by `find src/internal -type f | sort`: 64
- Checked rows == files found: yes
- Rows with a placeholder concern: none (no dash placeholders used anywhere in this tracker)
- Rows with a proposal ID or an explicit no-proposal reason: 64 / 64
