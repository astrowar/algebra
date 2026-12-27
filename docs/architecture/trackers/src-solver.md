# Tracker: `src/solver/` (per-file architectural analysis)

Source of truth for this fragment: `docs/architecture/modules/solver.md`.
One row per file from `find src/solver -type f | sort` (18 files).
A row is `- [x]` only after the file was read completely (large files in
200-line chunks). No production or test code was modified. Pre-existing
working-tree modifications were preserved untouched.

| # | File | LOC | Read | Specific concern | Proposal ID(s) / no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|---|
| 1 | `src/solver/algebraic.cpp` | 233 | - [x] | `AlgebraicNumber::equals` (`algebraic.cpp:129-133`) conflates mathematical identity with isolation witness; magic budgets `kIsolationDepth` / `kSeparationBudget` | T-13 (new) | P1 | S | [§1](../modules/solver.md#1-srcsolveralgebraiccpp) |
| 2 | `src/solver/cardano_detail.cpp` | 857 | - [x] | Unsorted `std::unique` at `:506`, `:559`, `:580`; `even_quartic_roots` `nullopt` erases shape vs sign-unknown vs complex-`y` | C-04 (reused); T-01/T-06 secondary | P0 | S | [§2](../modules/solver.md#2-srcsolvercardano_detailcpp) |
| 3 | `src/solver/cardano_detail.hpp` | 198 | - [x] | `RationalTriedSet` is a set encoded as key-to-itself map (`:33`); `probe_rational_root` takes attempt state as a parameter with no lifetime contract | T-07 (reused) | P0 | S | [§3](../modules/solver.md#3-srcsolvercardano_detailhpp) |
| 4 | `src/solver/numeric.cpp` | 235 | - [x] | Complex witnesses silently dropped (`:153-155`); first-failure aggregation (`:137-142`); `NoBracket` mapped to `InvalidArgument` | T-14 (new); E-04/E-05 secondary | P1 | M | [§4](../modules/solver.md#4-srcsolvernumericcpp) |
| 5 | `src/solver/ode_classify.cpp` | 1553 | - [x] | Detectors mutate `OdeClassificationResult& out` and set redundant `ok` + `reason` (`:755`, `:815`, `:879`); fallback keyed on `!out.ok` | S-06 (new) | P1 | M | [§5](../modules/solver.md#5-srcsolverode_classifycpp) |
| 6 | `src/solver/ode_common.cpp` | 62 | - [x] | `residual_zero_basic` (`:29-34`) proves zero with no `Assumptions` domain and no gate record; `nth_derivative` unbounded loop | C-05 (new) | P1 | M | [§6](../modules/solver.md#6-srcsolverode_commoncpp) |
| 7 | `src/solver/ode_common.hpp` | 63 | - [x] | `residual_zero_basic` declared without a domain parameter (`:48-53`); `integrable_step` returns bare `bool` | C-05 (reused, header part) | P1 | S | [§7](../modules/solver.md#7-srcsolverode_commonhpp) |
| 8 | `src/solver/ode_exact.cpp` | 3435 | - [x] | `publish_basis` (`:1791`) mutates result and returns `bool`; `BinomialProof` `is_pair` union (`:1810`); 17 `ResourceLimit` proof-failure sites; `format()` keys in `cardano_residual_is_zero` | T-11 + T-06 + S-02 (reused); T-02, C-02, E-01 secondary | P1 | L | [§8](../modules/solver.md#8-srcsolverode_exactcpp) |
| 9 | `src/solver/ode_families.cpp` | 850 | - [x] | `fresh_constant_pair` (`:222`) duplicates `ode_common::fresh_constants`; local `residual_zero` wrapper (`:197`); 14 `ResourceLimit` proof-failure sites | C-01 + C-05 (reused) | P1 | S | [§9](../modules/solver.md#9-srcsolverode_familiescpp) |
| 10 | `src/solver/ode_special.cpp` | 1523 | - [x] | Three hand-synced index switches over `RULE_TABLE` (`:100`, `:165`, `:178`); `proof_zero` strength varies by layer without a record | T-08 (reused) + C-05 (reused) | P2 | S | [§10](../modules/solver.md#10-srcsolverode_specialcpp) |
| 11 | `src/solver/ode_special.hpp` | 24 | - [x] | No data model of its own; shape-vs-proof distinction is internal to the `.cpp` (`solve_airy_layer` bool) | No proposal for this header alone: boundary is by-value and the defect is an internal `.cpp` concern covered by §10 / E-01 / E-03 | n/a (no proposal) | n/a (no proposal) | [§11](../modules/solver.md#11-srcsolverode_specialhpp) |
| 12 | `src/solver/recurrence.cpp` | 434 | - [x] | `QuadElem` field arithmetic as free functions threading discriminant `d` (`:143-161`); verification fallback chain collapses to `rule_verified` bool | T-16 (new) | P1 | M | [§12](../modules/solver.md#12-srcsolverrecurrencecpp) |
| 13 | `src/solver/root_isolation.cpp` | 345 | - [x] | `Isolator` mutable `budget_exhausted` flag; one `ResourceLimit` kind for depth/bit/evaluation caps; `half_of` silent fallback | T-12 + E-03 (reused) | P1 | M | [§13](../modules/solver.md#13-srcsolverroot_isolationcpp) |
| 14 | `src/solver/solve.cpp` | 2829 | - [x] | `stuck_dispatch` nested policy branches with no dispatch record (`:348-412`); `ordered_merge` re-derives distinct-vs-occurrence; `RootFinding::partial` translated at six sites | S-03 + T-02 (reused); X-06 (new) | P1 | L | [§14](../modules/solver.md#14-srcsolversolvecpp) |
| 15 | `src/solver/solve_detail.cpp` | 1039 | - [x] | Three overlapping quadratic readers; bare magic caps (`k_max_power_exponent`, `kDegreeSaturation`, five `CanonBudget{4096}` literals); linear-scan dedups | T-04 + T-12 (reused) | P1 | M | [§15](../modules/solver.md#15-srcsolversolve_detailcpp) |
| 16 | `src/solver/solve_detail.hpp` | 246 | - [x] | `DensePoly` alias with no invariants (`:28`); `RootFinding` completeness as bare `bool partial` (`:31-39`); null-as-zero conventions in `RationalEquationForm` | T-01 + T-02 + T-04 (reused) | P0 | L | [§16](../modules/solver.md#16-srcsolversolve_detailhpp) |
| 17 | `src/solver/trig_solve.cpp` | 1010 | - [x] | `gated_family` derives `Complete` from a rational spelling of `value`, not from a proof; completeness proof lives only in comments | T-15 (new) | P1 | M | [§17](../modules/solver.md#17-srcsolvertrig_solvecpp) |
| 18 | `src/solver/trig_solve.hpp` | 25 | - [x] | `optional<SolutionSet>` erases refusal kind (no-match vs budget); default `SolveDomain::Complex` trap | E-02 (reused) | P2 | S | [§18](../modules/solver.md#18-srcsolvertrig_solvehpp) |

## Verification

- Files found by `find src/solver -type f | sort`: **18**.
- Table rows (one per file): **18**, every one with a checked box in the Read column (verify by counting the rows between the header separator and the Verification heading).
- Rows with a missing/empty concern: **none**. The single no-proposal row (§11) carries a code-grounded justification in its Proposal column; its Priority/Effort entries read "n/a (no proposal)".
- New proposal IDs registered here and in `modules/solver.md`: T-13, T-14, T-15, T-16, C-05, S-06, X-06.
- Files left unread: **none**.
- Only `docs/architecture/modules/solver.md` and this tracker were written; no other `docs/architecture/` file (including `FILE_TRACKER.md`) was edited, and no production or test code was modified.
