# Tracker: `src/linalg/` (per-file architectural analysis)

Source of truth for this fragment: `docs/architecture/modules/linalg.md`.
One row per file from `find src/linalg -type f | sort` (7 files, 4,380 LOC).
A row is `- [x]` only after the file was read completely (large files in
200-line chunks). No production or test code was modified. Pre-existing
working-tree modifications were preserved untouched.

New proposal IDs registered here and in `modules/linalg.md`: **T-24**
(`SimplexTableau` invariant wrapper + typed `PivotDecision`), **C-09**
(single `LinalgFold` owner), **S-11** (`LinalgOptions` honesty: thread
`zero_test`/`limits` or narrow the signature). All other IDs are reused
from `TYPES_AND_STATES.md` (T-/S-/C-/P-), `ERROR_TAXONOMY.md` (E-) and
`TEST_STRATEGY.md` (X-). IDs T-13 to T-23, C-05 to C-08, S-09/S-10,
P-04/P-05 and X-06/X-07 are already allocated with different meanings by
other module analyses and are not reused here.

| # | File | LOC | Read | Specific concern | Proposal ID(s) / no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|---|
| 1 | `src/linalg/eigen.cpp` | 1117 | - [x] | Rational 1x1/2x2 paths publish without residual proof (`:1012-1020`) and `origin` is asserted from `failure == None` (`:1004-1009`); `residual_proven_zero`/`reduce_modulo_square` return bare `bool` conflating proof failure with the 256-step cap (`:360-382`); `unsupported()` maps 0x0, non-rational and broken deflation all to `NotSupported` (`:44-49`) and `charpoly_at` masks a failed determinant as 0 (`:64`) | T-06, P-01, E-01, E-05 reused; T-02, T-12 reused (deflation tried-set, budgets) | P1 | M | [§1](../modules/linalg.md#1-srclinalgeigen.cpp) |
| 2 | `src/linalg/linear_programming.cpp` | 632 | - [x] | `unsupported()` discards its reason string with `(void)reason` (`:78-85`) so nine distinct causes (phase 1, rowspace, certificate, render, budget) all become `NotSupported`; `linear_programming` accepts an unnamed `LinalgOptions` and ignores it (`:610`); `parsed.cost` silently zeroed for non-constant entries (`:168-169`) | E-02, E-01 reused; S-11 (new) for the ignored options; E-03 reused | P1 | M | [§2](../modules/linalg.md#2-srclinalglinear_programming.cpp) |
| 3 | `src/linalg/lp_detail.cpp` | 237 | - [x] | `pivot()` silently returns without touching `basis` on a failed inverse (`:104-105`) inside `run_simplex`'s uncapped `while (true)` (`:189-197`), so a failed pivot hangs instead of refusing; `choose_entering`/`choose_leaving` use `-1` sentinels (`:64-105`); `read_solution` returns an `optional` that cannot be empty (`:218-225`) | T-24 (new), E-01 reused (budget outcome) | P1 | S | [§3](../modules/linalg.md#3-srclinalg_lp_detail.cpp) |
| 4 | `src/linalg/lp_detail.hpp` | 68 | - [x] | `SimplexTableau` invariants (row width, `rhs >= 0`, `first_artificial` cut, `n_original`) exist only in comments while members are public (`:28-36`); `run_simplex` has no budget or iteration contract (`:48-51`); `read_solution`'s `optional` is a lie by construction (`:60-64`); `build_standard_form` preconditions unstated (`:39-44`) | T-24 (new, header half), T-12 reused | P1 | S | [§4](../modules/linalg.md#4-srclinalg_lp_detailhpp) |
| 5 | `src/linalg/matrix.cpp` | 476 | - [x] | Q-exact folding duplicated: `fold_product`/`accumulate_folded`/`exact_rational` here (`:21-55`) vs a second `fold_product` in `vector_geometry.cpp`, while `matvec`/`dot` use raw `*`/`+` with no fold (`:323-338`); 1-based loops leak into arithmetic (`entry_or_null :58-60`, `build_function :95-104`); `map_pair`/`matrix_scale` silently return shape-less `Matrix{}` (`:414-423, :441`); `try_at` conflates out-of-range with null entry (`:148-155`) | C-09 (new), T-10 reused (MatrixIndex), C-01 reused | P1 | M | [§5](../modules/linalg.md#5-srclinalgmatrix.cpp) |
| 6 | `src/linalg/solve.cpp` | 1405 | - [x] | Every public face takes an unnamed `LinalgOptions` and ignores `zero_test`/`limits` (`linear_solve :1079`, `row_reduce :1117`, `lu_factor :1130`, `inverse :1202`, `determinant :1241`); `value_or(LinearSolution{})` fallbacks read as `NotSupported` by default (`:1090, :1159, :1171`); proved singularity reported as `InvalidArgument` (`:1146, :1264`); three rational representations and budget dialects `4096`/`8192`/`65536` (`:344-346, :525, :1182`) | S-11 (new), E-05, E-01 reused; T-12 reused (budgets) | P1 | M | [§6](../modules/linalg.md#6-srclinalgsolve.cpp) |
| 7 | `src/linalg/vector_geometry.cpp` | 445 | - [x] | `rational_tree_value` is a ~150-line family/subtype switch re-implementing the canonical kernel (`:24-189`) with magic exponent caps 64 (`:88-91, :109-112`); POW-combine dedup is an O(n^2) `expr_equal` scan (`:228-245`); `angle_cos` hard-codes `default_zero_test` while `project_onto` honours `options.zero_test` (`:372-404`); `norm` recomputes `norm_sq` through a second evaluator (`:358-370`) | C-01, T-03, T-12 reused; S-11 (new) for the zero-decision inconsistency; C-09 (new) for the fold duplication | P1 | M | [§7](../modules/linalg.md#7-srclinalgvector_geometry.cpp) |

## Verification

- Files found by `find src/linalg -type f | sort`: **7**.
- Table rows (one per file): **7**, every one with a checked box in the
  Read column. Verify with `grep -c '| - \[x\]' docs/architecture/trackers/src-linalg.md`
  (expected: 7) and `find src/linalg -type f | wc -l` (expected: 7).
- Rows with a missing/empty concern: **none**. Every row names a
  code-grounded concern with `file:line` evidence; no concern cell is
  an em-dash placeholder, and no file is a no-proposal file (every file
  in this module has at least one concrete proposal).
- New proposal IDs registered here and in `modules/linalg.md`: T-24,
  C-09, S-11. Reused: T-02, T-03, T-06, T-07, T-10, T-12, S-01, C-01,
  P-01, E-01, E-02, E-03, E-05, X-01, X-02.
- Files left unread: **none** (7/7 read completely, chunked at 200 lines).
- Only `docs/architecture/modules/linalg.md` and this tracker were
  written; no other `docs/architecture/` file (including
  `FILE_TRACKER.md`) was edited, and no production or test code was
  modified.
