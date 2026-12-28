# Module: `src/linalg/` (per-file architectural analysis)

Scope: documentation only. Inventory from `find src/linalg -type f | sort`:
7 files, 4,380 LOC. All 7 files were read completely (files over 200 lines
in 200-line chunks). The 5 public headers in `include/symmath/linalg/`
(722 LOC) were read as context for boundary evidence and are cited by
`file:line` where relevant, but they are not per-file sections here: the
tracker covers the 7 `src/linalg/` files only. No production or test code
was modified; no other `docs/architecture/` file was edited.

> ## Revalidação 28/dez/2026 (HEAD `bb67dd42`, versão 0.5.0)
>
> Revalidation against the current tree (branch `v2`, HEAD
> `bb67dd42ab7fc731c86aa576765985e2ca869a34`, `CMakeLists.txt:17`:
> `VERSION 0.5.0`), after 19 implementation batches + 17 arbitration
> batches since the baseline HEAD `0587f932`/`0b1b0750` (document
> written 2026-12-27). Method: read the document completely, re-read
> the 7 `src/linalg/` files and the 5 public headers, `grep` for every
> cited pattern, and `git log --oneline -- <file>` / `git show` for
> evidence. Only 4 commits touched this module's files since the
> baseline: `3809eea5` (L-LS `least_squares`, L-DIAG `diagonalize`),
> `0e761d26` (L-GS `gram_schmidt`), `afa85b2c` (renames only in
> `eigen.cpp`), `77c5feac` (L-LIN-RECT `linear_solve_rectangular`,
> A.1-A.16 consolidation). `classify_quadratic_form` landed outside
> this module (`src/calculus/vector_ops.cpp:582`). No source or test
> code was modified and no build was run; this note and the
> per-proposal markers below are append-only — the original 2026-12-27
> analysis is preserved verbatim.
>
> **Refreshed inventory (supersedes the baseline counts in the Scope
> paragraph above for the current tree).** `src/linalg/`: 7 files,
> **4,629 LOC** (baseline 4,380: `eigen.cpp` 1,180, `linear_programming.cpp`
> 632, `lp_detail.cpp` 237, `lp_detail.hpp` 68, `matrix.cpp` 476,
> `solve.cpp` 1,501, `vector_geometry.cpp` 535). Public headers
> `include/symmath/linalg/`: 5 files, **835 LOC** (baseline 722:
> `eigen.hpp` 84, `linear_programming.hpp` 72, `matrix.hpp` 247,
> `solve.hpp` 307, `vector_geometry.hpp` 125).
>
> **Verdict summary.** Proposals revalidated: **7** per-file sections
> (§1-§7), covering 6 distinct proposal families (`T-24` spans §3+§4).
> **Implemented: 0** — no proposal's Before/After was landed; the
> landed faces are additive and inherit the defects below.
> **Still open: 7/7 sections.** **Superseded/obsolete: 1 sub-increment**
> — the §5 T-10 `MatrixIndex` / convert-loops-to-0-based increment,
> superseded by D-14 decision B.14 ("não uniformizar bases; declarar
> as atuais", `docs/DECISOES_PENDENTES.md` §A.3/B.14; bases already
> declared at `matrix.hpp:11,92-100`). The main §5 proposal (C-09)
> remains open, so §5 as a whole stays STILL OPEN. Per-concern detail
> and current `file:line` evidence are in the status marker appended
> to each proposal below.

## Proposal ID registry for this module

Reused from the catalogue docs (`TYPES_AND_STATES.md`, `ERROR_TAXONOMY.md`,
`TEST_STRATEGY.md`): T-02, T-03, T-06, T-07, T-10, T-12, S-01, S-11 (new,
below), C-01, C-09 (new, below), P-01, E-01, E-02, E-03, E-05, X-01, X-02.
T-24 is new (below). IDs T-13 to T-23, C-05 to C-08, S-09/S-10, P-04/P-05
and X-06/X-07 are already allocated with different meanings by other
module analyses and are deliberately not reused here. New IDs are
allocated only from the next free numbers, T-24, C-09 and S-11.

| ID | Status | Name | Sections |
|---|---|---|---|
| T-24 | **new** | `SimplexTableau` invariant wrapper + typed `PivotDecision` | §3, §4 |
| C-09 | **new** | Single `LinalgFold` owner for Q-exact fold helpers | §5, §7 |
| S-11 | **new** | `LinalgOptions` honesty: thread `zero_test`/`limits` or narrow the signature | §2, §6 |

Cross-cutting note (not a substitute for the per-file sections): three
recurring defects span the module and are treated where they live, not
here: (1) result structs defaulting `failure` to `NotSupported`
(`include/symmath/linalg/solve.hpp:67,84,98,112,186`, `eigen.hpp:31`,
`linear_programming.hpp:54`) is E-05; (2) magic budget literals
(`CanonBudget{4096}`, `65536`, `8192`, `64`, `256`) are T-12; (3) `bool`
proof gates hiding which check failed are T-06/P-01.

> **Revalidação 28/dez/2026 — STILL OPEN (all three).** (1) Defaults
> `NotSupported` persist (`solve.hpp:58,78,90,101,128,219,236`,
> `eigen.hpp:32`, `linear_programming.hpp:55`); new faces repeat the
> pattern — `RectangularLinearSolution` (`solve.hpp:128`, `77c5feac`)
> and `DiagonalizationReport` defaults `None` + `const char* reason`
> (`eigen.hpp:56,62`). (2) Magic budgets persist (`eigen.cpp:297,460,
> 484,541`, `solve.cpp:346,525,1278`, `vector_geometry.cpp:91,93,112`).
> (3) `bool` proof gates persist (`eigen.cpp:361-382,403-410`). No
> central gate/budget landed in `3809eea5`/`0e761d26`/`afa85b2c`/`77c5feac`.

---

## 1. `src/linalg/eigen.cpp` (1,117 LOC)

**What it does.** Computes exact eigensystems and characteristic
polynomials. The characteristic polynomial is built by Lagrange
interpolation over `det(tI - A)` evaluated with rational Bareiss
(`charpoly_at`, `charpoly_dense` at `eigen.cpp:55-64, 628-640`); rational
matrices of size at most 2 reuse the solver's `quadratic_roots`
(`eigen.cpp:127-135`), rational matrices of degree at least 3 go through
Ruffini deflation and Cardano/Ferrari residuals (`eigen.cpp:654-978`),
and Rational-or-Symbol matrices of size at most 2 use a parametric path
whose eigenvector candidates must pass a residual proof
(`eigen.cpp:401-560`). `characteristic_polynomial`
(`eigen.cpp:1088-1117`) delegates symbolic determinants to
`determinant()` as the single cofactor owner.

**Architectural concerns (with evidence).**

1. **Proof gate is inconsistent across paths; the origin is asserted,
   not derived.** The parametric and higher-degree paths gate publication
   through `verify_pair`/`assemble_pairs` (`eigen.cpp:429-445`), but the
   rational 1x1 and 2x2 paths publish directly with `failure = None`
   (`eigen.cpp:1012-1020`), with no residual proof. The `finished`
   lambda then sets `origin = ProofOrigin::ExactComputation` from
   `failure == None` alone (`eigen.cpp:1004-1009`) - exactly the
   T-06/P-01 defect: a proof flag derived from a success code, not from
   a gate record.
2. **Proof is a bare `bool` plus an out-parameter.** `residual_proven_zero`
   returns `bool` and mutates a `SquareProof&` (`eigen.cpp:376-382`);
   `vector_proven` and `reduce_modulo_square` also return `bool`
   (`eigen.cpp:403-410, 360-367`). A `false` conflates three different
   causes: residual proved non-zero, denominator not constant, and the
   256-step cap being exceeded (`eigen.cpp:360-367`, last line returns
   `false` after the loop regardless of cause). Callers cannot tell a
   proof failure from budget exhaustion, so E-01 kinds cannot be
   assigned honestly downstream.
3. **Failure-kind misuse.** `unsupported()` (`eigen.cpp:44-49`) maps
   0x0, non-rational degree >= 3 input, and every `attempt_higher_degree`
   failure to `NotSupported`, while only a deflation `Capped` outcome
   gets `ResourceLimit` (`eigen.cpp:622-630, 969-978`). Casus
   irreducibilis, complex degree >= 3 roots and a broken deflation are
   all the same kind as "not implemented". Worse, `charpoly_at`
   (`eigen.cpp:64`) and `two_by_two_pairs` (`eigen.cpp:130`) use
   `rat_determinant(...).value_or(Rational{})`: a failed determinant
   silently becomes 0, feeding a wrong characteristic polynomial
   instead of a refusal.
4. **Attempt-state lifetime workaround.** `deflate_rationals`
   (`eigen.cpp:654-689`) retries a probe with an *empty* `tried` set
   after the restricted probe exhausts (`eigen.cpp:667-679`), because
   the tried set cannot re-discover an already-probed root for pure
   powers `(t - r)^n`. This is the T-07/S-01 lifetime class handled by
   a retry hack rather than by owning the tried set in the probe state;
   it is locally safe only because each retry requires an exact
   synthetic division, but it re-probes roots already excluded.
5. **Occurrence vs distinct is re-implemented by scans.** `finish_higher`
   checks duplicate values with an O(n^2) pairwise scan
   (`eigen.cpp:909-920`) and `rational_entries` deduplicates with
   `find` + `count` over the occurrence list (`eigen.cpp:859-880`).
   `CertifiedRoot` already carries multiplicity, so the scan is a
   T-02/T-03 symptom: the distinctness invariant is checked after the
   fact instead of being structural.
6. **Magic budgets.** `SquareProof::budget{4096}` (`eigen.cpp:293-298`),
   four more `CanonBudget budget{4096}` literals
   (`eigen.cpp:460, 484, 541`), `kSld01ProbeLimit = 64`
   (`eigen.cpp:610`) and the 256-step cap in `reduce_modulo_square`
   (`eigen.cpp:360`) are untyped constants with no exhaustion kind
   attached (T-12).

**Proposal - T-06 `GateReport` + P-01 (proof derived, not asserted),
with E-01/E-05 and T-02/T-12 increments. Priority P1, effort M.**

Before - `src/linalg/eigen.cpp:376-382, 1004-1009, 1012-1020`:

```cpp
bool residual_proven_zero(const Expression& residual, SquareProof& proof) { ... }
auto finished = [](EigenResult r) {
  if (r.failure == FailureKind::None) r.origin = ProofOrigin::ExactComputation;
  return r;
};
result.pairs = two_by_two_pairs(*grid);
result.failure = FailureKind::None;   // published without any residual gate
```

After (sketch):

```cpp
struct EigenGate {  // T-06: one gate, one typed outcome
  enum class Kind { ResidualZero, Multiplicity, Distinctness } kind;
  enum class Outcome { Proven, Refuted, BudgetExhausted, Undecided } outcome;
};
struct EigenProof { std::vector<EigenGate> gates; bool all_proven() const; };

GateResult<EigenProof> verify_pair(const Matrix&, Eigenpair);  // proof is the return value
EigenResult eigensystem(...) {
  auto result = attempt(...);            // every path returns GateResult
  result.origin = result.proof.all_proven() ? ProofOrigin::ExactComputation
                                           : ProofOrigin::Unverified;  // derived, P-01
}
// charpoly_at: propagate std::optional<Rational> upward; no value_or(Rational{})
```

Short-term impact: contained to `eigen.cpp` plus its two public faces;
the parametric/higher-degree paths already produce proofs, so they only
change shape, and the 1x1/2x2 rational paths gain the same gate.
Long-term impact: `SquareProof` becomes the template for a module-wide
gate report, `origin` can never be asserted without a gate record, and
E-01 kinds (`NotProven` vs `BudgetExhausted`) become assignable because
`reduce_modulo_square` returns a typed outcome instead of `bool`.
Alternatives considered: adding a `residual_verified` bool to
`EigenResult` (rejected - the `SymbolicOdeResult` defect: a bool
without gate identity); keeping `bool` but adding a `reason` string
(rejected - E-02: strings are diagnostics, not kinds); fixing only
`charpoly_at`'s `value_or` (accepted as a one-line increment, rejected
as the proposal: it leaves the proof inconsistency untouched).
Risk: medium - the rational 2x2 path is currently trusted by tests that
never see a gate; adding a gate could surface a pre-existing wrong
basis (that is the point, but it needs a test sweep, X-01/X-02). The
`deflate_rationals` retry (`eigen.cpp:667-679`) is left alone except
for recording whether the restricted or retry probe found the root, so
the T-07 behaviour is observable. Priority/effort: **P1 / M**.

> **Revalidação 28/dez/2026 — STILL OPEN (T-06/P-01, E-01/E-05, T-02/T-12).**
> All 6 concerns persist at HEAD `bb67dd42`: `finished` still derives
> `origin` from `failure == None` (`eigen.cpp:992-994`) and the 1x1/2x2
> rational paths still publish `None` ungated (`eigen.cpp:1014,1018`);
> `residual_proven_zero` still returns `bool` + `SquareProof&`
> (`eigen.cpp:376-382`) and `reduce_modulo_square` still caps at 256
> (`eigen.cpp:361-367`); `charpoly_at`/`two_by_two_pairs` still use
> `value_or(Rational{})` (`eigen.cpp:64,130`); the `deflate_rationals`
> empty-`tried` retry persists (`eigen.cpp:654-678`, SHC-210 comment);
> `finish_higher` O(n²) scan (`eigen.cpp:909-917`) and
> `rational_entries` `find`/`count` dedup (`eigen.cpp:859-874`); budgets
> `4096` ×4 (`eigen.cpp:297,460,484,541`), `kSld01ProbeLimit = 64`
> (`eigen.cpp:610`). No `GateReport`/`EigenProof` exists. Only changes
> since baseline: `diagonalize` added (`eigen.cpp:1117-1180`,
> `eigen.hpp:50-84`, `3809eea5`) — a new face that delegates to
> `eigensystem` and inherits this gate defect — and renames only
> (`afa85b2c`).

---

## 2. `src/linalg/linear_programming.cpp` (632 LOC)

**What it does.** The driver for exact rational linear programming. It
parses the program through the canonical polynomial kernel
(`parse_program`, `linear_programming.cpp:161-194`), expands bounded
variables by shift (`x = l + y`) or free-variable split (`x = p - q`)
(`expand_program`, `linear_programming.cpp:318-340`), runs the
two-phase Bland simplex from `lp_detail` (`solve_expanded`,
`linear_programming.cpp:425-448`), and, for symbolic costs, publishes
only when the cost is provably constant on the equality rowspace
(MAT-02, `solve_parametric`, `linear_programming.cpp:552-591`).

**Architectural concerns (with evidence).**

1. **The refusal channel discards its only diagnostic.** `unsupported`
   takes a `const char* reason` and immediately does `(void)reason`
   (`linear_programming.cpp:78-85`). Nine distinct causes - phase 1
   unexpectedly non-optimal (`:433`), phase 1 unexpected in the
   parametric path (`:560`), ambiguous parametric monomial (`:565`),
   cost outside the equality rowspace (`:568`), constancy certificate
   diverging (`:576`), render failure (`:580`), unparseable input
   (`:620`), symbolic bound (`:622`) - all become
   `FailureKind::NotSupported` with `LpStatus::Unknown`. Budget
   exhaustion inside `CanonBudget` parsing is indistinguishable from a
   mathematical refusal, which is E-01 job 1 vs job 2 conflation, and
   E-02's string-is-the-kind anti-pattern in reverse (the string is
   dropped entirely).
2. **Boundary signature promises configuration it ignores.**
   `linear_programming(const LinearProgram&, const LinalgOptions&)`
   (`linear_programming.cpp:610`) names no parameter and never reads
   `zero_test` or `limits`; the simplex is rational-only, so this is
   honest for the kernel but dishonest for the signature. The same
   defect is pervasive in `solve.cpp` and is proposed as S-11 there;
   here it is recorded so the two fixes land together.
3. **Silent zeroing of the rational cost projection.**
   `parse_program` pushes `constant.value_or(Rational{})` into
   `parsed.cost` (`linear_programming.cpp:168-169`) when a cost entry
   is not constant. The value is only used when `fully_rational` is
   true, so this is currently safe by discipline, not by construction:
   the struct carries a plausible-looking zero cost for the symbolic
   path. A future caller reading `parsed.cost` without checking
   `fully_rational` would solve the wrong problem silently.
4. **`read_solution` failure is a fiction the driver must check.**
   `assemble_bounded_optimal` tests `if (!solution) return unsupported`
   (`linear_programming.cpp:360-361`), but `read_solution` in
   `lp_detail.cpp:218-225` always returns a value; the check guards a
   state that cannot occur, while the real failure mode (a tableau
   whose basis is inconsistent) is never detected. See §3/T-24.
5. **Good parts, for the record.** The two-phase structure, the
   double-check of the constancy certificate against the feasible
   point (`linear_programming.cpp:573-578`), and the local `CanonBudget`
   scratch (`linear_programming.cpp:112, 119`) are the correct
   patterns; the proposal below keeps them.

**Proposal - E-02 typed refusal + E-01 kinds (additive), with the
S-11 signature fix. Priority P1, effort M.**

Before - `src/linalg/linear_programming.cpp:78-85, 433, 565-568`:

```cpp
LpResult unsupported(const char* reason) {
  LpResult result;
  result.status = LpStatus::Unknown;
  result.failure = FailureKind::NotSupported;
  (void)reason;   // the only diagnostic is thrown away
  return result;
}
// solve_expanded: if (run_simplex(...) != LpOutcome::Optimal)
//   return unsupported("fase 1 nao concluiu ...");
```

After (sketch):

```cpp
enum class LpRefusal {  // E-02: one canonical literal per value, single name function
  UnparseableInput, SymbolicBound, PhaseOneUnexpected, AmbiguousMonomial,
  CostOutsideRowspace, CertificateDiverged, RenderFailed, BudgetExhausted };
struct LpResult {  // additive fields only
  LpStatus status = LpStatus::Unknown;
  std::optional<LpRefusal> refusal;      // present iff failure != None
  FailureKind failure = FailureKind::NotProven;  // E-05 default; NotSupported reserved
};
LpResult refused(LpRefusal r, FailureKind kind);  // kind derived from r, never from a string
// parse_program: cost becomes std::optional<Rational> per entry; the rational
// path requires every entry present. The zero-projection disappears.
```

Short-term impact: additive header change; all nine `unsupported`
call sites map to one `LpRefusal` value, and `linear_programming`
gains an `LpRefusal` field that existing tests can ignore.
Long-term impact: "why did this LP refuse?" becomes queryable without
reading source; budget exhaustion (retryable with a larger budget) is
distinguishable from a rowspace refusal (not retryable). Alternatives
considered: keeping `const char* reason` on `LpResult` (rejected -
E-02: strings drift and the current code already proves it by
discarding them); mapping everything to `NotSupported` but with a
distinct `status` value per cause (rejected - `LpStatus` is the
solver verdict, not the refusal taxonomy); removing the `LinalgOptions`
parameter here alone (deferred to S-11 so both files change together
and the public header churn happens once). Risk: low - additive only,
no behaviour change except that previously silent zeros in the cost
projection become unrepresentable. Priority/effort: **P1 / M**.

> **Revalidação 28/dez/2026 — STILL OPEN (E-02/E-01 + S-11).**
> `git log --oneline -- src/linalg/linear_programming.cpp` since
> `0587f932` is empty: the file is byte-identical in structure to the
> baseline. `unsupported` still discards `reason` with `(void)reason`
> (`linear_programming.cpp:78-82`), all call sites unchanged
> (`:361,433,560,565,568,576,580,620,622`); the silent zero cost
> projection persists (`linear_programming.cpp:169`); the unnamed
> `LinalgOptions&` is still never read (`linear_programming.cpp:610`);
> `LpResult::failure` still defaults to `NotSupported`
> (`linear_programming.hpp:55`) and no `LpRefusal` exists.

---

## 3. `src/linalg/lp_detail.cpp` (237 LOC)

**What it does.** The exact simplex kernel over rationals: builds the
standard form with slacks and artificials (`build_standard_form`,
`lp_detail.cpp:160-188`), runs Bland's rule with ratio-test pivoting
(`choose_entering`, `choose_leaving`, `pivot`, `run_simplex`,
`lp_detail.cpp:64-197`), removes artificials from the final basis
(`remove_artificials`, `lp_detail.cpp:199-216`), and reads the
solution and objective value (`lp_detail.cpp:218-235`).

**Architectural concerns (with evidence).**

1. **A failed pivot is a silent no-op inside an unbounded loop.**
   `pivot` returns early without touching `basis` when the inverse
   lookup fails (`lp_detail.cpp:104-105`). The comment says a zero
   pivot is "never chosen", but the only enforcement is that
   `choose_leaving` skips non-positive coefficients; if `pivot` ever
   does nothing, `run_simplex`'s `while (true)` (`lp_detail.cpp:189-197`)
   re-selects the same entering/leaving pair and loops forever. There
   is no iteration cap and no `PivotOutcome`, so the failure mode is a
   hang, not a refusal.
2. **Sentinel `-1` for "no column/row" conflates absence with a
   negative index.** `choose_entering` and `choose_leaving` return
   `long long` with `-1` as the no-pivot signal
   (`lp_detail.cpp:64-105`). `choose_leaving` also uses
   `static_cast<std::size_t>(chosen)` after checking `chosen < 0` in
   the same expression (`lp_detail.cpp:92-95`), a pattern that is
   correct today and one refactor away from a huge-index read.
3. **`SimplexTableau` is a bag of parallel vectors with invariants
   only in comments.** `rows` width, `basis` validity, `rhs >= 0` on
   basic rows, `first_artificial` as the artificial cut and
   `n_original` are stated in `lp_detail.hpp:28-36` but nothing
   enforces them; `remove_artificials` drops whole rows and rebuilds
   `basis` by hand (`lp_detail.cpp:199-216`), and `build_standard_form`
   indexes `a[row]`, `rhs[row]` and `senses[row]` without checking
   that the three inputs have the same length (`lp_detail.cpp:163-188`).
   A malformed tableau is a runtime hang or out-of-bounds read, not a
   compile error.
4. **`read_solution` returns an `optional` that cannot be empty.**
   `read_solution` (`lp_detail.cpp:218-225`) always returns a vector
   sized `n_original`; `evaluate_objective` then returns `Rational{}`
   (0) on the impossible `!solution` branch (`lp_detail.cpp:227-232`).
   The `optional` promises a failure mode that does not exist, while
   the real failure mode (a basic column outside the tableau width)
   is unchecked. The driver in §2 tests for this fiction.
5. **State lifetime is manual.** `remove_artificials` mutates the
   tableau in place and rebuilds `kept_rows`/`kept_basis` in two
   parallel vectors (`lp_detail.cpp:200-216`); if a `pivot` inside the
   loop were to fail, the kept lists would silently describe a
   different tableau than `tableau.rows`. This is the T-07 class:
   state that should be rebuilt atomically by a single operation is
   assembled by hand.

**Proposal - T-24 (new): `SimplexTableau` invariant wrapper + typed
`PivotDecision`/`SimplexStep`. Priority P1, effort S.**

Before - `src/linalg/lp_detail.cpp:101-105, 189-197`:

```cpp
void pivot(SimplexTableau& tableau, std::size_t pivot_row, std::size_t entering) {
  const auto inverse = canon_rat_div(Rational{1}, pivot_line[entering]);
  if (!inverse) return;   // silent no-op: run_simplex loops forever
  ...
}
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective) {
  while (true) {          // no cap, no outcome for a failed pivot
    const long long entering = choose_entering(tableau, objective);
    if (entering < 0) return LpOutcome::Optimal;
    const long long leaving = choose_leaving(tableau, static_cast<std::size_t>(entering));
    if (leaving < 0) return LpOutcome::Unbounded;
    pivot(tableau, static_cast<std::size_t>(leaving), static_cast<std::size_t>(entering));
  }
}
```

After (sketch):

```cpp
struct PivotDecision {  // replaces long long -1 sentinels
  std::optional<std::size_t> entering;  // absent = optimal
  std::optional<std::size_t> leaving;   // absent (with entering) = unbounded
};
enum class PivotOutcome { Applied, ZeroPivot, RowWidthMismatch };
class SimplexTableau {   // T-24: invariants enforced at construction
 public:
  static SimplexTableau build(const RatGrid& a, const RatVec& rhs,
                              const std::vector<ConstraintSense>& senses);  // checks sizes
  PivotOutcome apply_pivot(std::size_t row, std::size_t column);  // atomic: no partial state
  RatVec read_solution() const;  // plain value: it cannot fail; basis validity is a class invariant
};
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective, SimplexBudget budget);
  // budget exhaustion -> LpOutcome::BudgetExhausted (E-01), never a hang
```

Short-term impact: local to the simplex kernel and its two callers in
`linear_programming.cpp` (`solve_expanded`, `phase_one_feasible_point`);
`build_standard_form`'s size checks turn out-of-bounds into a refusal.
Long-term impact: a malformed tableau becomes unrepresentable, a
failed pivot becomes a typed outcome instead of a hang, and the
simplex gains a budget that maps to `BudgetExhausted`. Alternatives
considered: adding an iteration counter to `run_simplex` only
(rejected - it bounds the hang without fixing the silent no-op, and
the counter still has no kind); keeping the free functions but
returning `std::optional` from `choose_*` (accepted as the first
increment, rejected as the end state - it does not address the
invariant or the atomic rebuild in `remove_artificials`); making
`read_solution` return `std::nullopt` on an invalid basis (rejected -
that invents the failure mode the current code already pretends to
have, while the invariant wrapper removes the need). Risk: medium -
the Bland termination argument depends on exact pivot behaviour, so
the wrapper must preserve the row operations byte-for-byte; pin the
current tableau traces with X-01 property tests before refactoring.
Priority/effort: **P1 / S** (wrapper + `PivotDecision`); the budget
parameter is **P2 / S**.

> **Revalidação 28/dez/2026 — STILL OPEN (T-24, both parts).**
> `git log --oneline -- src/linalg/lp_detail.cpp` since `0587f932`
> is empty. `pivot` still silently returns on a failed inverse
> (`lp_detail.cpp:101-105`), `run_simplex` still loops `while (true)`
> with no cap or `PivotOutcome` (`lp_detail.cpp:190-195`); `choose_*`
> still return `long long` with `-1` sentinels (`lp_detail.cpp:64,77`);
> `build_standard_form` still indexes `a[row]`/`rhs[row]`/`senses[row]`
> unchecked (`lp_detail.cpp:163-188`); `read_solution` still returns
> an always-filled `std::optional` (`lp_detail.cpp:218-225`) and
> `evaluate_objective` still guards the impossible branch
> (`lp_detail.cpp:227-232`); `remove_artificials` still rebuilds
> `kept_rows`/`kept_basis` by hand (`lp_detail.cpp:199-216`). No
> `SimplexTableau` class, `PivotDecision`, or `SimplexBudget` exists.

---

## 4. `src/linalg/lp_detail.hpp` (68 LOC)

**What it does.** The private header for the simplex kernel in §3:
declares `LpOutcome` (`Optimal`/`Infeasible`/`Unbounded`), the
`SimplexTableau` state, and the five kernel functions consumed by
`linear_programming.cpp`. Its file comment states the scope rule
(MAT-01): the kernel is domain-agnostic and receives already
non-negative standard form; bounded variables are resolved in the
driver.

**Architectural concerns (with evidence).**

1. **The contract is prose, not a type.** Every invariant that
   `lp_detail.cpp` relies on - row width `ncols + 1`, `rhs >= 0` on
   basic rows, artificial columns at indices `>= first_artificial`,
   `n_original` as the decision-column cut (`lp_detail.hpp:28-36`) -
   lives in a comment. The header exposes `std::vector` members
   publicly, so any caller (today: only `linear_programming.cpp`) can
   construct an invalid tableau that the kernel then trusts.
2. **The iteration/budget contract is absent from the signature.**
   `run_simplex(SimplexTableau&, const RatVec&)` (`lp_detail.hpp:48-51`)
   has no budget, no iteration limit and no failure kind other than
   the three `LpOutcome` values. The driver in §2 therefore cannot
   distinguish "phase 1 did not conclude" from a mathematical
   verdict, and maps both to `unsupported` (`linear_programming.cpp:433`).
3. **`read_solution`'s `optional` is a lie by construction**
   (`lp_detail.hpp:60-64`): the implementation always returns a value
   (`lp_detail.cpp:218-225`). A private header is the right place to
   fix this, because the fiction propagates into the driver's
   defensive check (§2 concern 4).
4. **Preconditions are unstated.** `build_standard_form`
   (`lp_detail.hpp:39-44`) documents "decisions already non-negative"
   but does not state that `a`, `rhs` and `senses` must have the same
   number of rows; the implementation assumes it (`lp_detail.cpp:163-188`).

**Proposal - header half of T-24 (new), shared with §3. Priority P1,
effort S.**

Before - `src/linalg/lp_detail.hpp:28-36, 48-51, 60-64`:

```cpp
struct SimplexTableau {
  std::vector<RatVec> rows;              // each row: ncols + 1 entries (last = rhs >= 0 on basis)
  std::vector<std::size_t> basis;        // basic column per row
  std::size_t first_artificial = 0;      // columns >= here are artificial (phase 1)
  std::size_t n_original = 0;            // original decision columns [0, n_original)
};
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective);
std::optional<RatVec> read_solution(const SimplexTableau& tableau);
```

After (sketch):

```cpp
class SimplexTableau {  // T-24: members private; invariants checked in build()/apply_pivot()
 public:
  static SimplexTableau build(const RatGrid& a, const RatVec& rhs,
                              const std::vector<ConstraintSense>& senses);  // size mismatch -> nullopt
  RatVec read_solution() const;          // plain value; invalid basis is unrepresentable
  PivotOutcome apply_pivot(std::size_t row, std::size_t column);
};
struct SimplexBudget { std::size_t iterations; };  // T-12
enum class LpOutcome { Optimal, Infeasible, Unbounded, BudgetExhausted };  // additive
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective, SimplexBudget budget);
```

Short-term impact: the header becomes the single statement of the
kernel contract; `linear_programming.cpp` changes only its two
`run_simplex` call sites and drops the dead `read_solution` check.
Long-term impact: the next simplex consumer (for example a dual or
transportation variant) cannot re-introduce a hand-built invalid
tableau, and budget exhaustion is a first-class outcome rather than
a driver-side `unsupported`. Alternatives considered: documenting
preconditions more thoroughly (rejected - the current comments are
already thorough; they are simply unenforced); adding a free
`validate(tableau)` function (rejected - validation that can be
forgotten is the T-07 pattern); keeping `std::optional<RatVec>` for
backwards compatibility with the private header (rejected - the
header is private to the module, so no external compatibility cost).
Risk: low - private header, one consumer file. Priority/effort:
**P1 / S**.

> **Revalidação 28/dez/2026 — STILL OPEN (T-24, header half).**
> `git log --oneline -- src/linalg/lp_detail.hpp` since `0587f932`
> is empty. `SimplexTableau` is still a public struct of parallel
> vectors with invariants only in comments (`lp_detail.hpp:28-36`);
> `run_simplex` still takes no budget (`lp_detail.hpp:48-51`);
> `read_solution` still returns `std::optional<RatVec>`
> (`lp_detail.hpp:60-64`); `LpOutcome` still has only
> `Optimal`/`Infeasible`/`Unbounded` (`lp_detail.hpp:24`). The
> `build_standard_form` same-length precondition is still unstated
> (`lp_detail.hpp:39-44`).

---

## 5. `src/linalg/matrix.cpp` (476 LOC)

**What it does.** Implements the immutable `Matrix` value type and its
elementwise and product operations: construction by rows, function,
identity and diagonal (`matrix.cpp:78-140`); `at`/`try_at`/`with_entry`/
`block` (`matrix.cpp:142-200`); conversion to and from the tagged AST
node (`matrix.cpp:204-275`); `matmul`, `matvec`, `dot`, `trace`,
`matrix_power` (`matrix.cpp:277-370`); and `matrix_add`, `matrix_sub`,
`matrix_scale`, `matrix_negate`, `commutator` (`matrix.cpp:372-476`).

**Architectural concerns (with evidence).**

1. **1-based presentation leaks into arithmetic.** `entry_or_null`
   converts `row - 1`/`column - 1` at every access (`matrix.cpp:58-60`),
   `build_function` loops `for (long long row = 1; row <= rows; ++row)`
   (`matrix.cpp:95-104`), and `matmul`, `trace` and `matrix_power` all
   iterate 1-based. The public `Matrix::at` is legitimately 1-based
   (header, `matrix.hpp:81-90`), but the internal loops pay the
   conversion and the off-by-one risk on every iteration. This is
   T-10's `MatrixIndex` concern, in its mildest form.
2. **Q-exact folding is duplicated, not shared.** `fold_product`,
   `accumulate_folded` and `exact_rational` live here
   (`matrix.cpp:21-55`) and again, with different semantics
   (`rational_tree_value`, POW-combine), in `vector_geometry.cpp:202-320`.
   `matmul` folds rational terms (`matrix.cpp:293-297`) while `matvec`
   and `dot` use the raw `*`/`+` operators (`matrix.cpp:323-338`):
   the same `Matrix`/`Vector` arithmetic folds in one face and not in
   another, so `dot` and `matmul` disagree on the shape of rational
   results. This is C-01/C-09 canonical-form duplication inside one
   module.
3. **Two construction shapes for fallible state.** `Matrix::diagonal`
   returns `Matrix` directly (`matrix.cpp:129-139`) while every other
   constructor returns `Result<Matrix>`; a 0-entry diagonal produces a
   0x0 matrix without a refusal, and `map_pair` returns `Matrix{}`
   (silently dropping the shape) when either operand is empty
   (`matrix.cpp:414-423`), as does `matrix_scale` for an empty matrix
   (`matrix.cpp:441`). `matrix_add`/`matrix_sub` first check shape, so
   empty+empty is defined, but `matrix_scale` on a 0xN matrix loses the
   column count that `empty()` alone cannot distinguish.
4. **`try_at` conflates two absences.** `try_at` returns `nullopt` both
   when the coordinate is out of range and when the entry itself is a
   null `Expression` (`matrix.cpp:148-155`). Callers such as `minor`
   (`solve.cpp:1295-1310`) dereference `*matrix.try_at(r, c)` without
   checking, relying on the fact that a stored null entry is not
   produced by the constructors; the invariant is implicit.
5. **Positive parts.** `from_rows` validates rectangularity before
   assigning `data_` (`matrix.cpp:78-92`), `matrix_power` guards
   `LLONG_MIN` before negating (`matrix.cpp:351-355`), and
   `to_expression`/`read_matrix_node` preserve the 0x0 shape and the
   tag distinction (`matrix.cpp:204-275`). No proposal touches these.

**Proposal - C-09 (new): single `LinalgFold` owner, with the T-10
`MatrixIndex` increment. Priority P1, effort M.**

Before - `src/linalg/matrix.cpp:21-55, 277-338` and the duplicate in
`src/linalg/vector_geometry.cpp:202-320`:

```cpp
std::optional<Rational> exact_rational(const Expression& expr) { ... }  // matrix.cpp:21
Expression fold_product(const Expression& left, const Expression& right) { ... }  // matrix.cpp:30
// vector_geometry.cpp:202 has a second fold_product with POW-combine semantics
Result<Vector> matvec(const Matrix& matrix, const Vector& vector) {
  const Expression term = entry_or_null(...) * vector[column];   // no fold at all
  accumulator = accumulator.is_null() ? term : accumulator + term;
}
```

After (sketch):

```cpp
// internal/linalg_fold.hpp (new, private): the single Q-exact fold owner
std::optional<Rational> rational_value_of(const Expression&);  // literal Rational only
Expression fold_product(const Expression&, const Expression&); // zero/unit/rational fold + POW-combine
Expression fold_sum(const Expression& accumulator, const Expression& term);
// matrix.cpp and vector_geometry.cpp both call these; matvec/dot use fold_product/fold_sum.
struct MatrixIndex { std::size_t zero_based; };  // T-10: internal loops use it;
                                                 // 1-based only at Matrix::at / from_function
```

Short-term impact: `matvec` and `dot` gain the fold `matmul` already
has, so rational results have one shape across faces; the two
`fold_product` implementations merge into one tested function.
Long-term impact: the POW-combine fix that was applied twice (the
`fold_product` symmetry bugs recorded at `vector_geometry.cpp:257-265`)
becomes impossible to apply to one copy only. Alternatives considered:
extracting only `fold_product` and leaving `accumulate_folded`
duplicated (rejected - the two helpers are used as a pair and drift
together); making `matvec`/`dot` call `fold_product` without a shared
header by copying the function (rejected - that is the current state);
converting all internal loops to 0-based immediately (accepted as a
separate T-10 increment, deferred: it touches every call site and is
orthogonal to the fold duplication). Risk: medium - `matvec`/`dot`
output shapes change for rational inputs (they become folded), which
can break golden expectations; the change is purely presentational
for rationals, but it must be pinned by X-01/X-02 tests first.
Priority/effort: **P1 / M** (C-09); **P2 / S** (T-10 increment).

> **Revalidação 28/dez/2026 — STILL OPEN (C-09); T-10 increment
> SUPERSEDED/OBSOLETE.** `git log --oneline -- src/linalg/matrix.cpp`
> since `0587f932` is empty. `fold_product`/`accumulate_folded`/
> `exact_rational` still live only here (`matrix.cpp:21-55`) and
> duplicated in `vector_geometry.cpp:199` (`fold_product`) / `:26`
> (`rational_tree_value`); `matvec` still accumulates raw `*`/`+`
> (`matrix.cpp:303-320`) and `dot` likewise (`matrix.cpp:321-331`);
> `diagonal` still returns bare `Matrix` (`matrix.cpp:129-139`),
> `map_pair` still returns `Matrix{}` on empty operands
> (`matrix.cpp:414-423`) and `matrix_scale` still drops shape on an
> empty matrix (`matrix.cpp:441-444`); `try_at` still conflates
> out-of-range with a null entry (`matrix.cpp:148-155`). No
> `LinalgFold`/`rational_value_of` exists. **Superseded:** the
> T-10 `MatrixIndex` / convert-internal-loops-to-0-based increment
> — D-14 was decided as B.14 "não uniformizar bases; declarar as
> atuais" (bases already declared, `matrix.hpp:11,92-100`); the
> 1-based loops (`matrix.cpp:97-104,309`) remain by decision, not
> by oversight. The C-09 fold unification itself is unchanged.

---

## 6. `src/linalg/solve.cpp` (1,405 LOC)

**What it does.** The exact linear solver: rational Gauss elimination
with a proven rank verdict (`rat_gauss_solve` wrapper, `solve.cpp:1079-1101`),
LU with partial pivoting (`lu_decompose`, `solve.cpp:1130-1155`), RREF
(`row_reduce`, `solve.cpp:1117-1128`), parametric inversion by
cofactor expansion under a `det != 0` condition (`mat03_*`,
`solve.cpp:344-525`), parametric Gauss-Jordan over the rational-function
body (`sld05_*`/`mat04_*`, `solve.cpp:525-1010`), and the space
completions (`rank`, `minor`, `cofactor`, `adjugate`, `permanent`,
`nullspace`, `columnspace`, `rowspace`, `solve.cpp:1276-1405`).

**Architectural concerns (with evidence).**

1. **`LinalgOptions` is accepted and ignored everywhere.** Every public
   face takes `const LinalgOptions&` and names no parameter:
   `linear_solve` (`solve.cpp:1079`), `row_reduce` (`:1117`),
   `lu_factor` (`:1130`), `inverse` (`:1202`), `determinant` (`:1241`).
   `rank` forwards `options` to `row_reduce` (`solve.cpp:1277`), which
   discards it. The header (`solve.hpp:44-47`) promises an injectable
   `zero_test` and `ResourceLimits`, but the rational paths decide
   pivots structurally and the parametric paths use
   `canon_rat_form_is_zero`; a caller-supplied `zero_test` that
   decides more (or less) than the literal test has no effect. This is
   a boundary signature forcing callers to invent a failure kind:
   they supply a `zero_test` and get the literal behaviour back.
2. **Default-constructed results are indistinguishable from refusals.**
   `linear_solve` returns `LinearSolution{}` when the parametric
   fallback fails (`solve.cpp:1090`), and `lu_solve` returns
   `LinearSolution{}` on a failed factorization, non-rational factors
   and missing factors (`solve.cpp:1159, 1171`). The struct defaults
   `failure` to `NotSupported` (`solve.hpp:67`), so a default result
   reads as "not implemented" when the real cause is "the fallback
   was tried and did not prove". E-05.
3. **Proven singularities are reported as argument errors.**
   `lu_factor` sets `FailureKind::InvalidArgument` when a column is
   singular (`solve.cpp:1146`) and `determinant` sets `InvalidArgument`
   when `rat_determinant` returns `nullopt` (`solve.cpp:1264`). A
   singular matrix is a proved mathematical fact, not a bad argument;
   the `LUFactors` struct has no status field to carry it, so the
   failure kind is overloaded. Compare `rational_inverse`
   (`solve.cpp:300-330`), which correctly reports `Singular` with
   `failure = None`.
4. **Three rational representations, three budget dialects.**
   `DensePoly` (solver-side, used by `eigen.cpp`), `CanonPoly` and
   `CanonRatForm` (internal, used here) coexist, and budgets appear as
   `CanonBudget{4096}` (`solve.cpp:359, 1182`), `kMat03Budget = 8192`
   (`:346`), `kMat03MaxDim = 7` (`:344`) and `kSld05Limit = 65536`
   (`:525`), with `canon->budget.limit` overwritten after
   canonicalization (`solve.cpp:1029`). The `mat03_`/`sld05_`/`mat04_`
   prefixes overlap: `sld05_render_form` is used by `mat04_*`
   (`solve.cpp:865-910`), `mat04_join_nonzero` by `sld05_*`
   (`solve.cpp:820-835`), and `mat03_det` serves both inverse and
   Cramer paths. The naming makes ownership hard to state, which is
   how the `kMat03MaxDim` cap ended up applied to `mat03_det` for
   both a documented <= 3 inverse and a <= 7 Cramer path.
5. **Good parts, for the record.** The MAT-04 rational-function-body
   argument (`solve.cpp:740-762`) is the module's strongest proof
   design, and `mat04_degenerate_verdict` proves inconsistency and
   nullspace bases by substitution (`solve.cpp:844-895`). The proposal
   below keeps both.

**Proposal - S-11 (new): `LinalgOptions` honesty - thread or narrow,
with E-05/E-01 increments. Priority P1, effort M.**

Before - `src/linalg/solve.cpp:1079-1090, 1159-1171, 1146`:

```cpp
LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs, const LinalgOptions&) {
  ...
  if (!coefficients || !values)
    return parametric_linear_system(matrix, rhs).value_or(LinearSolution{});  // NotSupported by default
  ...
}
LUFactors lu_factor(...) {
  if (!work.ok) {
    factors.failure = FailureKind::InvalidArgument;   // proved singularity, not a bad argument
    return factors;
  }
}
```

After (sketch):

```cpp
struct LUFactors {  // additive: a status, like InverseResult's MatrixStatus
  enum class FactorizationStatus { Factored, Singular, Undecided } status = FactorizationStatus::Undecided;
};
// S-11, option A (threading): the parametric gates consult options.zero_test for
// pivot decisions that are not structural, and options.limits bounds the budgets
// instead of kSld05Limit/kMat03Budget literals (T-12).
// S-11, option B (narrowing, if A is too invasive): drop zero_test/limits from the
// signatures that cannot honour them and document that the literal test is the
// contract. Either way, the parameter is no longer accepted-and-ignored.
LinearSolution refused(RefusalCause cause);  // failure set from cause: BudgetExhausted | NotProven, never NotSupported
```

Short-term impact: `lu_factor`'s singular case becomes a status with
`failure = None`; the `value_or(LinearSolution{})` fallbacks become
typed refusals. Long-term impact: the public contract stops lying
about configurability, and budget exhaustion in the parametric paths
becomes distinguishable from a proof failure. Alternatives considered:
threading `zero_test` into `rat_gauss_solve` (rejected - the rational
kernel's pivots are exact and do not need a decision procedure; the
honest fix is to thread it only where a decision is actually made, or
to narrow the signature); keeping `NotSupported` defaults and adding a
`reason` string (rejected - E-05/E-02); splitting `mat03_`/`sld05_`/
`mat04_` naming (deferred - it is cosmetic once the budget and status
contracts are fixed, and renaming alone does not change behaviour).
Risk: medium - option A changes which pivots are accepted when a
custom `zero_test` is supplied, so existing callers that pass the
default see no change, but any caller passing a stricter test could
see different (more conditional) results; that is the intended
contract. Priority/effort: **P1 / M** (S-11 + E-05/E-01 increments).

> **Revalidação 28/dez/2026 — STILL OPEN (S-11 + E-05/E-01).**
> `solve.cpp` grew only by additive faces (`3809eea5`, `77c5feac`);
> no concern was fixed. `linear_solve` still takes an unnamed
> `LinalgOptions&` (`solve.cpp:1084`) and falls back to
> `value_or(LinearSolution{})` (`solve.cpp:1093`); `lu_solve` still
> returns default `LinearSolution{}` on failed/non-rational/missing
> factors (`solve.cpp:1255,1267`); `lu_factor` still reports a proved
> singularity as `InvalidArgument` (`solve.cpp:1242`) and `determinant`
> likewise (`solve.cpp:1360`); `inverse` still uses
> `value_or(InverseResult{})` (`solve.cpp:1308`). `grep` finds no
> `options.zero_test`/`options.limits` read anywhere in `solve.cpp`
> (only the `default_zero_test` definition, `solve.cpp:1067`). Budgets
> unchanged: `kMat03MaxDim = 7` / `kMat03Budget = 8192`
> (`solve.cpp:344-346`), `kSld05Limit = 65536` (`solve.cpp:525`),
> `canon->budget.limit = kSld05Limit` overwrite (`solve.cpp:1034`).
> Partial/additive only: `least_squares` (`solve.cpp:1154-1179`,
> `3809eea5`) forwards `options` to `linear_solve`, which still
> ignores it; `linear_solve_rectangular` (`solve.cpp:1121-1152`,
> `77c5feac`) takes an unnamed `LinalgOptions&` and preserves the
> `NotSupported` default (`solve.hpp:128`). No `FactorizationStatus`,
> no typed refusal.

---

## 7. `src/linalg/vector_geometry.cpp` (445 LOC)

**What it does.** Vector geometry over the shared `Vector` type:
`cross`, `norm_sq`, `norm`, `angle_cos`, `project_onto`, `vector_add`
and `vector_sub` (`vector_geometry.cpp:340-445`). The arithmetic folds
Q-exactly through a private evaluator `rational_tree_value`
(`vector_geometry.cpp:24-189`) and the fold helpers
`fold_product`, `accumulate_folded`, `combine_sub`, `fold_quotient`
(`vector_geometry.cpp:202-330`), following the header's discipline
that a proven-zero norm is a named refusal and an undecided zero
propagates a `Nonzero` condition.

**Architectural concerns (with evidence).**

1. **A second canonical evaluator, by hand.** `rational_tree_value`
   re-implements, as a nested family/subtype switch over every node
   family, the job the canonical kernel already owns
   (`vector_geometry.cpp:24-189`): `Add`/`Mul`/`Pow` evaluation, the
   POW-POW tower collapse (`:69-83`) and a bespoke b-th-root routine
   (`:84-108`). It diverges from the kernel in the places that matter:
   it treats `Pow` of a negative rational base as out of domain while
   `fold_product` separately guards `base_positive`
   (`vector_geometry.cpp:190-196`), and it caps exponents at 64 by
   literal (`:88-91, 109-112`) where the kernel has a budget. This is
   C-01 duplication with a T-12 side effect.
2. **POW-combine dedup is an O(n^2) `expr_equal` scan.**
   `fold_product` flattens both factors and merges same-base powers
   by scanning `out` with `expr_equal` (`vector_geometry.cpp:228-245`).
   Identity is recomputed per comparison instead of being a
   `CanonicalKey` computed once (T-03), and the scan is the same
   shape as the `expr_equal` loops in `matrix.cpp` and `eigen.cpp`.
3. **Zero-decision policy is inconsistent between the two faces that
   need it.** `project_onto` takes `LinalgOptions` and consults
   `options.zero_test(pivot)` (`vector_geometry.cpp:393-404`), but
   `angle_cos` takes no options and hard-codes
   `default_zero_test` (`vector_geometry.cpp:372-385`). A caller who
   injects a stronger zero test gets conditional publication from one
   face and a hard refusal from the other for the same undecided
   pivot. This is the S-11 defect in miniature.
4. **`norm` re-derives what `norm_sq` computed.** `norm` calls
   `norm_sq`, then re-runs `rational_tree_value` on the result to
   decide the perfect-square fold (`vector_geometry.cpp:358-370`).
   The value is computed twice through two different evaluators
   (`folded_dot` then `rational_tree_value`), so a change to one
   evaluator silently desynchronises the other.
5. **Refusal shapes disagree with the rest of the module.**
   `AngleCosResult`/`ProjectionResult` use `FailureKind::None` as the
   default and a `const char* reason` (`vector_geometry.hpp:60-72,
   79-91`), while `solve.hpp`/`eigen.hpp`/`linear_programming.hpp`
   default to `NotSupported`. The two conventions coexist inside one
   module, and the string reasons (`"angle_cos_zero_norm"`,
   `"project_onto_zero_axis"`) are the only record of which gate
   fired - E-02/E-05 again, in a third shape.

**Proposal - C-01 single canonical entry, with T-03, T-12 and S-11
increments. Priority P1, effort M.**

Before - `src/linalg/vector_geometry.cpp:24-34, 88-91, 372-385`:

```cpp
std::optional<Rational> rational_tree_value(const Expression& expr) {
  switch (expr.type().family) {        // ~150 lines re-implementing the kernel
    case NodeFamily::Numeric: switch (...) { ... }
    case NodeFamily::Algebraic: switch (...) { ... }
    ...                               // every family, every subtype
  }
}
// angle_cos has no LinalgOptions, so its zero decision is hard-coded:
const ZeroKind za = default_zero_test(value_of(norm_sq(a)));
```

After (sketch):

```cpp
std::optional<Rational> rational_value_of(const Expression& expr, CanonBudget& budget) {
  // C-01: the canonical entry. canon_polynomial + constant_part, exactly as
  // linear_programming.cpp:128-157 already does; no per-family switch here.
  // POW-POW collapse and b-th roots are kernel decisions, not local ones.
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  return poly && poly->size() == 1 && poly->begin()->first.empty()
             ? std::optional<Rational>{poly->begin()->second} : std::nullopt;
}
struct VectorGeometryOptions { LinalgOptions options; };  // S-11: both faces take it
AngleCosResult angle_cos(const Vector& a, const Vector& b, const LinalgOptions& options = {});
// POW-combine merges on CanonicalKey (T-03), computed once per factor.
// norm() receives the already-computed norm_sq value instead of recomputing it.
```

Short-term impact: `rational_tree_value` and its 150-line switch
disappear; `norm` stops computing `norm_sq` twice. Long-term impact:
there is one answer to "what is the rational value of this tree?",
the exponent caps become a `CanonBudget` (T-12), and `angle_cos` and
`project_onto` share one zero-decision policy. Alternatives
considered: extracting `rational_tree_value` into `internal/` and
sharing it (rejected - that would enthrone the duplicate instead of
removing it, and the kernel already answers the same question);
keeping the switch but adding the missing cases as they are found
(rejected - the switch's purpose is exactly to be exhaustive, and
every new node family silently re-enters the gap); adding an options
parameter to `angle_cos` without the canonical-entry change
(accepted as a one-line increment, rejected as the proposal: it
fixes the policy inconsistency but leaves the second evaluator).
Risk: medium - the POW-POW collapse and the `b <= 64` root caps are
behaviour, not just structure: delegating them to the kernel may
change which normalized vectors fold exactly, so the pins recorded in
the header (`vector_geometry.hpp:4-16`) need property tests (X-01)
before the switch is deleted. Priority/effort: **P1 / M**.

> **Revalidação 28/dez/2026 — STILL OPEN (C-01 + T-03/T-12/S-11).**
> `rational_tree_value` still re-implements the kernel as a
> per-family switch (`vector_geometry.cpp:26-189`), with literal
> caps `b > 64`, `a < -64 || a > 64`, `n < -64 || n > 64`
> (`vector_geometry.cpp:91,93,112`); `fold_product` still merges
> same-base powers by an O(n²) `expr_equal` scan
> (`vector_geometry.cpp:228-245`). `angle_cos` still takes no
> options and hard-codes `default_zero_test`
> (`vector_geometry.cpp:369,378-379`), while `project_onto` consults
> `options.zero_test` (`vector_geometry.cpp:390,400`). `norm` still
> re-runs `rational_tree_value` on `norm_sq`'s result
> (`vector_geometry.cpp:356-365`). Refusal shapes unchanged:
> `AngleCosResult`/`ProjectionResult` default `None` + `const char*`
> `reason` (`vector_geometry.hpp:56-57,75-76`). Additive only:
> `gram_schmidt` (`vector_geometry.cpp:442-535`, `0e761d26`) reuses
> `rational_tree_value` (`:474,490,526`) and adds a third
> `None`+`reason` result (`vector_geometry.hpp:105-111`);
> `77c5feac` only removed the dead local `rat_neg`. No canonical
> entry, no `CanonicalKey`, no budget.

---

## Verification notes

- Files found: 7 (`find src/linalg -type f | sort`); files read:
  7/7, each completely (chunked at 200 lines for files over 200 lines).
- Proposal IDs: new T-24, C-09, S-11 (registered above and in
  `docs/architecture/trackers/src-linalg.md`); reused T-02, T-03,
  T-06, T-07, T-10, T-12, S-01, C-01, P-01, E-01, E-02, E-03, E-05,
  X-01, X-02.
- No file is left unread and no section is a placeholder: every file
  has a proposal (none is a no-proposal file, because every file in
  this module has at least one code-grounded architectural concern).
- Only this module doc and `docs/architecture/trackers/src-linalg.md`
  were written; `FILE_TRACKER.md` and all other module docs were left
  untouched, and no production or test code was modified.

## Revalidation record — 28/dez/2026 (HEAD `bb67dd42`)

Appended only; the sections above are the 2026-12-27 baseline plus
the per-proposal status markers inserted after each Priority/effort
line. Evidence was gathered by reading the code and `git log`/`git
show` only — no build, no source or test change.

| Proposal | Section | Verdict | Decisive current evidence |
|---|---|---|---|
| T-06 `GateReport` + P-01 / E-01, E-05, T-02, T-12 | §1 `eigen.cpp` | **STILL OPEN** | `finished` derives `origin` from `failure == None` (`eigen.cpp:992-994`); ungated 1x1/2x2 `None` (`:1014,1018`); `value_or(Rational{})` (`:64,130`) |
| E-02 typed refusal + E-01 kinds / S-11 | §2 `linear_programming.cpp` | **STILL OPEN** | File untouched since baseline; `(void)reason` (`:78-82`), zero cost (`:169`), unnamed options (`:610`) |
| T-24 `SimplexTableau` + `PivotDecision` | §3 `lp_detail.cpp` | **STILL OPEN** | File untouched; silent `pivot` no-op (`:101-105`), `while (true)` (`:190-195`) |
| T-24 header half | §4 `lp_detail.hpp` | **STILL OPEN** | File untouched; public-vector struct (`:28-36`), budgetless `run_simplex` (`:48-51`) |
| C-09 single `LinalgFold` owner / T-10 increment | §5 `matrix.cpp` | **STILL OPEN** (C-09); T-10 increment **SUPERSEDED** | File untouched; raw `matvec`/`dot` (`:303-331`); T-10 superseded by D-14 B.14 (declare, don't uniformize) |
| S-11 `LinalgOptions` honesty / E-05, E-01 | §6 `solve.cpp` | **STILL OPEN** | `value_or(LinearSolution{})` (`:1093`), singular as `InvalidArgument` (`:1242,1360`); no `options.*` read |
| C-01 single canonical entry / T-03, T-12, S-11 | §7 `vector_geometry.cpp` | **STILL OPEN** | `rational_tree_value` switch (`:26-189`); `angle_cos` hard-codes `default_zero_test` (`:378-379`) |

Counts: **7 sections revalidated — 0 implemented, 7 still open,
1 sub-increment superseded** (the §5 T-10 increment). New faces
since baseline that do not implement any proposal: `diagonalize`
(`eigen.cpp:1117`, `3809eea5`), `least_squares` (`solve.cpp:1154`,
forwards options to an ignoring `linear_solve`), `gram_schmidt`
(`vector_geometry.cpp:442`, `0e761d26`), `linear_solve_rectangular`
(`solve.cpp:1121`, `77c5feac`, unnamed options, `NotSupported`
default). `classify_quadratic_form` landed outside this module
(`src/calculus/vector_ops.cpp:582`).
