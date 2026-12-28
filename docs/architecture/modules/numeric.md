# Module: `src/numeric/` — per-file architectural analysis

## Revalidação 28/dez/2026 (HEAD bb67dd42)

> **Status note — appended 28/dez/2026, append-only.** The analysis below is
> the original 27/dez/2026 document against baseline `0587f932`/`0b1b0750`
> and is **not rewritten**; this note and the per-proposal status blocks
> added under each `### Proposal — …` heading record only what changed by
> HEAD `bb67dd42` (branch `v2`, version `0.5.0`, `CMakeLists.txt:17`).
> Method: documentation only — every claim below was verified by reading
> the current files, `grep`, and `git log --oneline -- <file>`; no builds,
> no source or test changes, no commit/push. Range revalidated:
> `0b1b0750..bb67dd42` (92 commits), including the 19 implementation
> batches and the 17-arbitration consolidation `77c5feac`.
>
> **Verdict counts (11 concrete proposals, one per §1–§11): 0
> IMPLEMENTED, 11 STILL OPEN, 0 SUPERSEDED/OBSOLETE as whole proposals.**
> Several *sub-items* did land and are credited individually below; none
> completes its parent proposal. In particular, the global blocker for
> §1/§4/§5/§7/§8/§9/§11 is still missing: `FailureKind` in
> `include/symmath/core/failure.hpp:38-43` still has exactly four values
> (`None`, `NotSupported`, `InvalidArgument`, `ResourceLimit`) — no
> `BudgetExhausted`, `NotProven` or `SingularityEncountered` (E-01/E-07),
> and no `NumericConvergenceProof`/`TrackedValue`/`BindingSet`/
> `QuadratureAttempt`/`SparsePoly` type exists anywhere in `src/` or
> `include/` (grep, 28/dez).
>
> **Implemented sub-items (not whole proposals).** `results_from_roots_all`
> — `77c5feac`, `src/numeric/result.cpp:82-95` (all roots; §7 only).
> `erfi` to `|x| <= 10` with corrected recurrence — `7534e4a4`,
> `src/numeric/num_detail.cpp:58-95` (`erfi_taylor`, tail bound, ~192
> terms at `|x|=10`), wired at `:319-324`; the old `|x| <= 3`/60-term
> version is gone. BDF1/BDF2/BDF3, Rosenbrock, BVP shooting and
> fixed-step WhenEvent — `6a64218a`, `9063dd99`, `953d4755`/`1996208f`,
> `431745e3`, `cdc6df01`, `0e17a6fb` respectively, all in
> `src/numeric/ode.cpp` (not in `ode_advanced.cpp`, which is unchanged —
> §4 premise partially superseded, E-02 proposal still open).
> `digitize_fn` gained `ArcSinh`/`ArcCosh` (`7534e4a4`) and its stdlib
> table keeps the `static_assert(… == 28)` at `num_detail.cpp:303`;
> `fn_notable_value` delegates to the canonical `internal::fn_spec`
> catalog (pre-baseline `e2cb2a38`) and `rational_of_double`
> (`num_detail.cpp:1640-1652`) derives caps from `machine_precision`
> (pre-baseline `e05cb12e`). These mitigate §2 concerns; they are not the
> C-07 dispatch tables or the single Bernoulli table.
>
> **Refreshed inventory at HEAD `bb67dd42`** (`wc -l`, `find src/numeric
> -type f | sort` — still **11 files**; the per-§ LOC figures below are
> the as-written 27/dez values and are superseded by this table):
>
> | File | LOC (28/dez) | Last touch |
> |---|---|---|
> | `src/numeric/integrate.cpp` | 1,393 | `277e1c1a` (27/dez) |
> | `src/numeric/num_detail.cpp` | 1,667 | `7534e4a4` |
> | `src/numeric/num_detail.hpp` | 157 | `140ac694` (27/dez) |
> | `src/numeric/ode_advanced.cpp` | 200 | `8825d31d` (25/dez) |
> | `src/numeric/ode.cpp` | 2,583 | `431745e3` |
> | `src/numeric/optimize.cpp` | 755 | `431745e3` |
> | `src/numeric/result.cpp` | 153 | `77c5feac` |
> | `src/numeric/roots.cpp` | 1,098 | `90ee5447` (27/dez) |
> | `src/numeric/sum.cpp` | 566 | `afa85b2c` (27/dez) |
> | `src/numeric/transcendent.cpp` | 1,629 | `7534e4a4` |
> | `src/numeric/value.cpp` | 121 | `00ff144b` (26/dez) |
> | **Total** | **10,322** | |
>
> Public headers `include/symmath/numeric/` are now 1,381 LOC in total
> (`ode_advanced.hpp` 222, `ode.hpp` 242, `optimize.hpp` 176,
> `result.hpp` 141, `roots.hpp` 123, `transcendent.hpp` 159,
> `value.hpp` 159, `integrate.hpp` 82, `sum.hpp` 77).
>
> **Per-proposal verdicts** (detail and `file:line` evidence under each
> proposal): §1 S-11 — STILL OPEN; §2 C-07/Bernoulli — STILL OPEN;
> §3 T-25 — STILL OPEN; §4 E-02 — STILL OPEN (premise partially
> superseded: backends in `ode.cpp`, stubs unchanged); §5 P-06/E-01/E-07
> (ode) — STILL OPEN; §6 T-24 — STILL OPEN; §7 proof-bridge — STILL
> OPEN (sub-item `results_from_roots_all` IMPLEMENTED); §8 T-04/P-06 —
> STILL OPEN; §9 P-06 — STILL OPEN; §10 T-24 — STILL OPEN; §11
> E-01/E-05 — STILL OPEN. The cross-cutting findings (proof-as-bool,
> failure kinds invented at the boundary, three family/subtype switches,
> exact/double tracks glued by bools, `long long&` budgets) are likewise
> all still present; see the per-§ blocks.

## Scope and method

Documentation only. No production or test code was modified; pre-existing
working-tree modifications (captured with `git status --short` first) were
preserved untouched. Inventory: `find src/numeric -type f | sort` yields
**11 files, 7,600 LOC** (as written 27/dez; refreshed to **10,322 LOC**
  in the Revalidação note above), all read completely in 200-line chunks
  where needed.
Public headers under `include/symmath/numeric/` were consulted only to ground
boundary claims (result-struct defaults, `Approximation`, `trustworthy()`); the
tracker contains exactly the 11 `src/` files. Proposal IDs are reused from
`docs/architecture/TYPES_AND_STATES.md` (T-/S-/C-/P-),
`docs/architecture/ERROR_TAXONOMY.md` (E-) and
`docs/architecture/TEST_STRATEGY.md` (X-) where they apply. New IDs below start
past the ranges already allocated by the algebra, internal, engine and other
module analyses (T-18..T-23, C-07/C-08, S-09/S-10, P-05, X-07 are taken with
other meanings and are **not** reused here for numeric concepts).

## New proposal IDs registered by this module

| ID | Name | Sections |
|---|---|---|
| T-24 | `TrackedValue` — one value, one `ErrorBound` (magnitude, kind, origin), exact/approximate/complex as variants, not three bools | §6, §10 |
| T-25 | `BindingSet` — symbol-identity-keyed, duplicate-rejecting binding set replacing `vector<pair<Expression, Rational>>` | §3 |
| P-06 | `NumericConvergenceProof` — derived proof record (method, tolerance met, residual/error bound, evaluations, stop cause) replacing `convergence_verified` / `resolved()` / bare `witness` double | §1, §5, §6, §8, §9 |
| E-07 | `SingularityEncountered` — append-only `FailureKind` for poles / non-integrable singularities, distinct from `InvalidArgument` and from resource/proof kinds | §1, §5, §8 |
| S-11 | `QuadratureAttempt` — RAII owner of accumulator, error sum, budget and halt for adaptive quadrature, with explicit inner/outer halt merging | §1 |
| X-08 | Numeric oracle matrix — mpmath/SymPy-reference tolerance matrix for quadrature, ODE, roots, sums and `numv`, asserting refusal *kinds* | §1, §5, §8, §10 |

## Reused proposal IDs (summary)

T-03 `CanonicalKey`/`DistinctSet`, T-04 `Polynomial` invariant wrapper,
T-06 `GateReport`, T-07 attempt scoping, T-10 branding, T-12 `ResourceBudget`,
C-01 single canonicalization entry, C-04 dedup discipline, E-01 split
`ResourceLimit`, E-02 typed refusal enums, E-03 one attempt-failure shape,
E-04 numeric stop reasons are not resources, E-05 `NotSupported` defaults,
P-01 proof as derived report, X-01 property tests, X-02 coverage matrix,
X-04 fuzzing seeds. Where a reused ID is the primary proposal for a file, its
before/after sketch below is specialized to this module rather than copied
from the catalogue.

## Cross-cutting findings (evidence in the sections)

- **Proof is a bool in four different shapes.** `NSumResult::convergence_verified`
  (§9), `RootsResult::complete` from a multiplicity sum (§8),
  `OdeSolution::error_witness` as a bare double (§5), and
  `NumericStatus::Converged` plus `BoundKind` (§1, §6) all answer "did it
  converge?" without recording *which* tolerance, residual or budget gate
  produced the answer. P-06 is the unifying proposal.
- **Failure kinds are invented at the boundary.** `InvalidArgument` is used
  for poles (`integrate.cpp:253,258`), unverified residuals
  (`roots.cpp:1083-1088` area, `find_root_bracketed`), bad anchors and bad
  tolerances interchangeably (`ode.cpp:822-826`); `ResourceLimit` is used
  for `StepTooSmall` (§5) and for "converged but unproven" downgrades
  (§1, §6). E-01 plus E-07 is the fix; the compiler cannot catch either,
  because both kinds are legal everywhere.
- **Three exhaustive family/subtype switches traverse the same tree**
  (`eval_node`, `sample_node`, `gauss_lit` in §2; `numv_leaf`,
  `numv_evaluate_node` in §10). Each switch is correct by construction
  (every subtype listed), so adding a node type is a silent no-op in the
  paths that fall through to `break`/`nullopt` rather than a compile error.
  C-07 (dispatch table) applies here with the same force as elsewhere.
- **Exact and double tracks run side by side and are glued by bools.**
  `NumvTrack` (§10) carries `exact_ok`/`approx_ok`/`complex_ok` plus a
  `const char* method`; `Approximation` (§11, §6) carries a raw `Rational`
  error plus a separate `BoundKind`. T-24 replaces both with one variant
  carrying one bound.
- **Budgets are `long long&` decremented by reference** across scan,
  bisection and Newton loops (§8) and are re-derived per face from
  `limits.max_evaluations` (§1, §5, §6). Exhaustion is recorded as
  `budget_hit`/`stopped` bools that later code re-interprets. T-12/S-11
  address this; see §1 and §8.

---

## 1. `src/numeric/integrate.cpp` (1,101 LOC)

### What it does

Adaptive Simpson quadrature over one or more iterated ranges. The 1D core
(`integrate_kernel`, `integrate.cpp:473`) samples the integrand through a
function-pointer `Sampler`, refines panels recursively in `refine`
(`integrate.cpp:195`) under a `QuadKernel` accumulator, and classifies the
kernel halt in `classify` (`integrate.cpp:246`). Edge singularities are
handled by a geometric cut ladder (`scan_ladder`, `probe_side`) that
certifies integrable tails by geometric extrapolation, and the
multi-dimensional face (`n_integrate_ndim`, `integrate.cpp:1020`) nests
`integrate_kernel` per dimension with a shared `MultiState` budget and
sticky halt. `n_integrate_contour` (`integrate.cpp:1095`) is an explicit
empty refusal.

### Architectural concerns

- **Stop reasons collapse at the boundary (E-04).** `status_to_halt`
  (`integrate.cpp:732`) maps `Converged`, `GoalNotReached`,
  `EvaluationLimit`, `StepTooSmall` and `NotConverged` all to
  `Halt::Budget` in its `default:` (`integrate.cpp:747`, comment admits
  "subclasse de recurso"). An inner dimension that merely failed to meet
  its goal is therefore indistinguishable, after one merge, from a budget
  cut. The same collapse happens the other way in `classify`
  (`integrate.cpp:251-268`): `Halt::Diverged` and `Halt::Singularity`
  both become `FailureKind::InvalidArgument`, which by the house rule is
  for malformed *input*, not for a pole in the integrand.
- **`QuadKernel` is mutable attempt state shared by recursion, not an
  attempt object (T-07/S-11).** `refine` (`integrate.cpp:195`) mutates
  `kernel.acc`, `kernel.err_sum`, `kernel.halt`, `kernel.evaluations`,
  `kernel.saw_nonzero` and `kernel.zero_span` through a reference; the
  SHC-176 mass guard (`integrate.cpp:515-530`) then *re-reads* two of
  those fields after the recursion and downgrades a `Converged` result
  using `ResourceLimit` (`integrate.cpp:525`) for a problem that is
  "no evidence of shape", not a resource event. `mark_failure`
  (`integrate.cpp:162`) classifies by panel position (`a == domain_lo`)
  because the kernel cannot tell *why* a sample was absent.
- **Multi-dimensional merging re-derives severity with a sticky bool
  (S-11).** `run_dimension` (`integrate.cpp:973`) only updates
  `state.halt` when `state.halt == Halt::Ok` (`integrate.cpp:1006-1010`),
  then merges with `status_to_halt` (see above). The comment at
  `integrate.cpp:1002-1005` documents the bug class this guards against
  (budget exhaustion reported as `Diverged`); the guard is correct but
  fragile, because it depends on every inner path having recorded its
  halt before the outer path classifies its own sample failure.
- **Proof is `Converged` plus a warning.** `integrate_kernel` publishes
  `Converged` only after the mass guard, but the result carries no record
  of the achieved tolerance, the number of panels accepted, or the
  extrapolated tail bound (`ScanVerdict.tail` is folded into the error
  without a field). P-06 applies.
- **Caps are literals local to the file (T-12).** `PROBE_LEVELS = 4`,
  `MAX_SCAN_LEVEL = 13`, `EDGE_LEVEL_TOL = 1e-9`, `STALL_LIMIT = 2`,
  `MAX_ITERATED_DIMS = 8` (`integrate.cpp:76-80`, `integrate.cpp:880`)
  are named, which is good, but two of them are explicitly marked as
  un-derived calibration constants pending a binary32 port; they are not
  part of `ResourceLimits`, so a caller cannot raise the ladder depth or
  the dimension cap.

### Proposal — S-11 `QuadratureAttempt` + E-04/E-07 halt split (P1, M)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> `status_to_halt` is verbatim at `integrate.cpp:734-750` (default →
> `Halt::Budget`, comment `subclasse de recurso` at `:749`); `classify`
> still maps `Diverged`/`Singularity` → `InvalidArgument` at `:253-260`;
> no `QuadratureAttempt`, `Halt::GoalNotReached` or `merge_halt` exists
> (`Halt` still 5 values at `:113`, `QuadKernel` at `:115`, mass guard
> downgrading to `ResourceLimit` at `:508-518`). Partial mitigation only:
> `worse_halt`/`halt_rank` (`:717-731`, pre-baseline `f59f2a60`) make
> severity ranking explicit, but `run_dimension` still merges only
> `if (state.halt == Halt::Ok)` at `:1009-1012`. File last touched by
> `277e1c1a` (27/dez, rename `digitize_bound` →
> `digitize_approximate_bound` only). Caps still literals: `:78-88`,
> `MAX_ITERATED_DIMS = 8` at `:709`.

**Before** — `src/numeric/integrate.cpp:732-747` and `:246-268`:

```cpp
Halt status_to_halt(NumericStatus status) {
  switch (status) {
    case NumericStatus::Diverged: return Halt::Diverged;
    case NumericStatus::NonIntegrableSingularity: return Halt::Singularity;
    case NumericStatus::RecursionLimit: return Halt::Depth;
    case NumericStatus::Converged:
    case NumericStatus::GoalNotReached:
    case NumericStatus::EvaluationLimit:
    case NumericStatus::StepTooSmall:
    case NumericStatus::NotConverged:
    default: return Halt::Budget;   // EvaluationLimit/GoalNotReached/NotConverged: subclasse de recurso
  }
}
```

and `classify` sets `result.failure = FailureKind::InvalidArgument;` for
both `Halt::Diverged` and `Halt::Singularity` (`integrate.cpp:253,258`).

**After** (sketch):

```cpp
// Halt is a stop cause, not a resource class. Budget and Depth are the only
// resource causes; GoalNotReached and NotConverged stay distinct (E-04).
enum class Halt { Ok, Diverged, Singularity, Budget, Depth, GoalNotReached };

struct QuadratureAttempt {                 // S-11: owns one attempt end-to-end
  Sampler sample; double tol_total; double total_width;
  Rational domain_lo, domain_hi;
  long long budget; long long max_depth;
  double acc = 0.0; double err_sum = 0.0; long long evaluations = 0;
  Halt halt = Halt::Ok;
  double zero_span = 0.0; bool saw_nonzero = false;
  void charge(long long n);                 // BudgetExhausted is a value, not a bool
  Halt finish() const;                      // mass guard is a gate here, not a post-hoc patch
};

// Inner attempts return Halt; the outer attempt merges explicitly:
Halt merge_halt(Halt outer, Halt inner);    // inner cause wins if it was recorded first
// classify maps Halt -> (NumericStatus, FailureKind) through one table:
 // Budget -> (EvaluationLimit, BudgetExhausted)         [E-01]
 // Depth  -> (RecursionLimit,  BudgetExhausted)         [E-01]
 // GoalNotReached -> (GoalNotReached, NotProven)        [E-01]
 // Singularity / Diverged -> (..., SingularityEncountered) [E-07]
```

`refine` takes `QuadratureAttempt&` (unchanged shape, owned state), and
`integrate_kernel`/`run_dimension` build a fresh attempt per dimension
instead of reusing a `QuadKernel` carrier plus sticky `MultiState.halt`
checks.

**Short-term impact.** One file; the `status_to_halt` default branch is
deleted and `classify` becomes a table lookup. `Halt::GoalNotReached`
replaces the current `Budget` outcome for the mass-guard downgrade
(`integrate.cpp:520-525`), changing the published kind from
`ResourceLimit` to `NotProven` for that path only. **Long-term impact.**
Nested integration stops depending on "inner recorded first" ordering:
`merge_halt` is total and testable, and a caller can distinguish
"too expensive" from "no evidence" from "pole" from the result alone.
**Alternatives.** Keep `Halt::Budget` and encode the distinction in
`reason` strings (rejected: that is the current state and strings drift;
`classify` already cannot recover it). Keep the sticky-bool merge and
only split the enum (rejected: the fragility is in ownership, not just
naming; the next inner path that forgets to record first reintroduces the
measured `Diverged` mislabel). **Risk.** Medium: `classify` feeds the
black-box face too, so kind changes ripple to goldens that pin
`ResourceLimit` for goal failures; migration should batch with E-01 and
keep `ResourceLimit` as a legacy alias value during transition.
**Priority / effort:** P1 / M. See also P-06 (the attempt publishes a
`NumericConvergenceProof`), X-08 (oracle matrix for quadrature).

---

## 2. `src/numeric/num_detail.cpp` (1,332 LOC)

### What it does

Private helpers shared by every numeric face: `digitize_fn` /
`fn_double_2arg` dispatch one- and two-argument special functions to
`double` (Taylor series for Si/Ei, Euler-Maclaurin for zeta, Newton for
Lambert W, recurrence-plus-asymptotics for digamma/trigamma, plus a
28-entry stdlib table), `eval_node` / `eval_exact` evaluate expressions
exactly over `Rational`, `sample_node` / `sample_double` sample them in
`double`, and `gauss_lit` / `eval_gauss` evaluate pure Gaussian literals
in Q(i). Digitization policy (caps, `effective_digits`,
`decimal_unit`, `rational_of_double`) is derived from
`machine_precision`.

### Architectural concerns

- **Three exhaustive family/subtype switches traverse the same tree
  (C-07).** `eval_node` (`num_detail.cpp:825-906`), `sample_node`
  (`num_detail.cpp:1001-1105`) and `gauss_lit` (`num_detail.cpp:1190-1290`)
  each switch on `NodeFamily` then subtype, listing every member and
  falling through to `break`/`std::nullopt`. A new node type therefore
  changes nothing silently: the exact path, the sampling path and the
  Gaussian path can each be independently "correct" while disagreeing
  about what is supported. `numv_leaf`/`numv_evaluate_node` in §10 do the
  same a fourth and fifth time.
- **The Bernoulli table is copied five times (C-01).**
  `kBernoulli[8]` at `num_detail.cpp:80`, `:355`, `:401`; `kBernoulli[6]`
  at `:430`; `kBernoulli[12]` at `:479`. The values are identical
  prefixes, but each copy is a local constant that a future correction
  (the zeta(-9) reflection fix at `:150-160` shows this family is
  error-prone) must be applied to five times, by hand.
- **Caps are file-local literals (T-12).** `120` iterations for Si
  (`num_detail.cpp:24`), `400` for Ei (`:51`), `100` Newton steps for
  Lambert W (`:130,162`), `4096` bit-length caps in `exact_power`
  (`:330`) and `integer_root` (`:360`), `64` exponent cap (`:323`),
  depth `8` in `gauss_lit` (`:1190`), `1000000` harmonic cap (`:190`).
  Several are documented as house policy; none is a `ResourceBudget`
  field, so exhaustion is always a bare `std::nullopt` indistinguishable
  from "not in the table".
- **Exact and sampling traversals duplicate structure with different
  absence semantics.** `eval_node` returns `nullopt` for `Approximate`,
  `Complex` and `Constant` (`num_detail.cpp:872-876`), while
  `sample_node` returns the payload for `Approximate` and `nullopt` for
  `Complex` (`num_detail.cpp:1005-1010`). The two paths share the switch
  shape but not the support set, and the only record of the difference is
  per-case comments.
- **`rational_of_double` rounds twice.** `num_detail.cpp:1310-1325`
  computes `std::trunc(value)` then `std::llround((value - integral) *
  pow(10, digits))`, a double rounding that the caller cannot see; the
  result is then used as an exact `Rational` bound in §5-§6.

### Proposal — C-07 dispatch table + single Bernoulli table (P1, M)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> No dispatch tables: `eval_node` switch at `num_detail.cpp:1163`,
> `sample_node` at `:1337`, `gauss_lit` at `:1512` (depth cap `8` still
> a literal, e.g. `:1519-1525`). Bernoulli table **grew** from 5 to
> **6** local copies: `:137`, `:426`, `:472`, `:520`, `:579`, `:690`
> (sizes 8, 8, 8, 8, 12, 12). Absence-semantics divergence unchanged:
> `eval_node` returns `nullopt` for `Approximate`/`Complex`/`Constant`
> (`:1202-1206`, `Constant` at `:1213`), `sample_node` returns the payload
> for `Approximate` (`:1340`) and `nullopt` for `Complex` (`:1342`); `rational_of_double`
> still truncates then `llround`s (`:1649-1652`, caps only partially
> derived from `machine_precision`). Implemented separately, not this
> proposal: `erfi` to `|x| <= 10` with corrected recurrence —
> `7534e4a4`, `erfi_taylor` at `:58-95`, dispatch at `:319-324`
> (tests `tests/transcendent_test.cpp:672-734`); `digitize_fn`
> `ArcSinh`/`ArcCosh` + stdlib `static_assert` at `:303`.

**Before** — `src/numeric/num_detail.cpp:80` and `:825` (representative):

```cpp
constexpr double kBernoulli[8] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30,
                                  5.0 / 66, -691.0 / 2730, 7.0 / 6, -3617.0 / 510};
// ... repeated at :355, :401, :430 (6 entries), :479 (12 entries) ...
switch (expr.type().family) {
  case NodeFamily::Algebraic:
    switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
      case AlgebraicNodeType::Add: { ... }
      case AlgebraicNodeType::Mul: { ... }
      case AlgebraicNodeType::Pow: return eval_pow_exact(expr, var, point);
      case AlgebraicNodeType::RootOf:
      case AlgebraicNodeType::Count: break;   // silent absence
    }
    break;
  // ... 8 more families, all fall through to std::nullopt ...
}
```

**After** (sketch):

```cpp
namespace num_detail::detail {
  // One Bernoulli table, indexed once; consumers take prefixes.
  constexpr double kBernoulli[] = {1.0/6, -1.0/30, 1.0/42, -1.0/30, 5.0/66,
                                   -691.0/2730, 7.0/6, -3617.0/510,
                                   -43867.0/798, 174611.0/330, 854513.0/138,
                                   -236364091.0/2730};
  static_assert(sizeof(kBernoulli)/sizeof(kBernoulli[0]) == 12);

  // One table per traversal, keyed by (family, subtype), with explicit
  // Absent handlers. Adding a subtype without a table entry is a compile
  // error (static_assert on table size vs NodeFamily/Count), not a silent
  // fall-through. Exact and sampling tables share the key type and differ
  // only in handler signature, so support-set divergence is visible in
  // one diff.
  using ExactHandler  = std::optional<Rational> (*)(const Expression&, const Expression&, const Rational&);
  using SampleHandler = std::optional<double> (*)(const Expression&, const Expression&, const Rational&, const BindingSet*);
  constexpr auto kExactTable  = ...;  // C-07
  constexpr auto kSampleTable = ...;
}
```

**Short-term impact.** Pure refactor of three switches plus five
constant copies; behavior is pinned by existing tests and the zeta
reflection cases. **Long-term impact.** New node types force a decision
at one table per traversal; the Bernoulli correction class (five sites
to fix, one to forget) becomes one edit. **Alternatives.** Keep switches
and add a comment checklist (rejected: the checklist is what produced
the five Bernoulli copies). Generate the tables from `fn_catalog`-style
registry (deferred: C-07's first increment is a hand-built table with a
size `static_assert`, as elsewhere). **Risk.** Low-medium: the switches
are already exhaustive, so the table is a transcription; the main risk
is handler capture differences for `eval_fn_exact`/`sample_fn`, which
need the same argument-count checks.
**Priority / effort:** P1 / M. See also T-12 (caps become named
`ResourceBudget` fields), T-25 (§3).

---

## 3. `src/numeric/num_detail.hpp` (151 LOC)

### What it does

Private header (not public API) declaring the helpers §2 implements:
`FnDigitization` (tri-state `Value`/`Unsupported`/`DomainError`),
`digitize_fn`/`fn_double_2arg`, digamma/trigamma, `fn_notable_value`,
`eval_exact`, `sample_double`/`sample_double_with`, digit conversion
(`rational_of_double`, `rational_to_double`, `exact_power`,
`exact_rational_power`), `equation_as_function`, `free_symbol_ids`,
`eval_gauss`, `effective_digits`, `decimal_unit`.

### Architectural concerns

- **Bindings are an untyped bag.** `sample_double_with`
  (`num_detail.hpp:91-93`) takes
  `const std::vector<std::pair<Expression, Rational>>& bindings` and
  `sample_node` (`num_detail.cpp:948-958`) looks up by `expr_equal`
  against the raw key. Nothing requires keys to be symbols, rejects
  duplicates, or preserves first-wins vs last-wins; `integrate.cpp:921`
  rebuilds the vector on every sample call. `ode.cpp` separately uses
  `vector<pair<Identifier, Expression>>` in `subst_state`
  (`ode.cpp:191-199`) and `optimize.cpp` uses `Replacement` lists
  (`optimize.cpp:39-49`): three binding representations for the same
  concept, with different duplicate and shadowing semantics.
- **The header declares `eval_exact`/`sample_double` with a
  `const Expression& var` sentinel.** Callers pass `Expression()` for
  "no variable" (`optimize.cpp:55`, `ode.cpp:272`), a convention
  documented only in `same_symbol`'s comment (`num_detail.cpp:750-758`).
  The sentinel is load-bearing: passing a null `var` changes which
  symbols are substitutable.
- **`FnDigitization` is the good pattern to copy.** Tri-state with a
  `Status` enum (`num_detail.hpp:26-33`) is exactly the shape the rest
  of the module should use instead of `std::nullopt` conflating domain
  errors with unsupported functions (see §10's `NumvStep`).
- **No invariant on `digits`.** `rational_of_double`,
  `exact_power`, `decimal_unit` and `effective_digits` each clamp or
  reject `digits`/`exponent` ranges independently
  (`num_detail.cpp:323`, `:1310-1320`); the header documents ranges
  per-function but no shared budget type owns them (T-12).

### Proposal — T-25 `BindingSet` (P2, S)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> No `BindingSet` anywhere. Signature unchanged at
> `num_detail.hpp:97-99` (`vector<pair<Expression, Rational>>`);
> `bound_value_of` still scans with `expr_equal`, first match wins, at
> `num_detail.cpp:1282-1287`; `integrate.cpp:923-928` still rebuilds
> the vector per sample call. Three representations persist:
> `ode.cpp:208` / `:236` (`vector<pair<Identifier, Expression>>`),
> `optimize.cpp:74-80` (`Replacement` list in `subst_points`).
> `num_detail.hpp` last touched by `140ac694` (27/dez).

**Before** — `src/numeric/num_detail.hpp:91-93`:

```cpp
std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point,
                                         const std::vector<std::pair<Expression, Rational>>& bindings);
```

and the lookup at `num_detail.cpp:948-952` (`bound_value_of` scans with
`expr_equal`, first match wins, duplicates silently tolerated).

**After** (sketch):

```cpp
// T-25: bindings are keyed by symbol identity, inserted once, in order.
// Duplicate insertion is a construction error (returns nullopt), not a
// silent first-wins; the set is built once per attempt and passed by
// const reference, as integrate.cpp:921 already does per sample.
class BindingSet {
 public:
  static std::optional<BindingSet> from(std::vector<std::pair<Identifier, Rational>> entries);
  std::optional<Rational> at(Identifier id) const;
  std::size_t size() const;
};
std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point, const BindingSet& bindings);
// ode.cpp subst_state and optimize.cpp subst_points take a BindingSet
// adapter instead of their own vector<pair<...>> shapes.
```

**Short-term impact.** One header change plus three call sites; the
`BindingSet` construction cost moves from per-sample to per-attempt in
`integrate.cpp`. **Long-term impact.** Shadowing/duplicates become
unrepresentable, and the "no variable" sentinel can be replaced by an
explicit `std::optional<Identifier>` in the same change without
changing binding semantics. **Alternatives.** Keep the vector and
document first-wins (rejected: the documentation is the bug class; the
vector is used from three modules with three conventions). Key by
`Expression` but sort/dedupe at lookup (rejected: still a scan and
still no invariant at construction). **Risk.** Low: pure value type,
no change to `sample_double` (no bindings) behavior.
**Priority / effort:** P2 / S. See also C-07 (§2), T-12 (digits caps).

---

## 4. `src/numeric/ode_advanced.cpp` (200 LOC)

### What it does

Four advanced ODE faces that currently have no backend: event location
(`locate_ode_events`, `ode_advanced.cpp:90`), boundary-value shooting
(`bvp_shooting`, `:129`), stiffness diagnosis (`stiffness_diagnosis`,
`:166`) and automatic Jacobian (`ode_jacobian`, `:186`). Each validates
structure first (`system_is_declared`, `has_rational_bounds`,
`ode_advanced.cpp:64-86`) and returns a named absence via
`ode_advanced_absence_reason` (`:29`) with `FailureKind::NotSupported`;
`ode_advanced_available` (`:43`) returns `false` for all four faces,
pinned by tests.

### Architectural concerns

- **This file is honest, and that is the point.** No value, coefficient
  or crossing is fabricated; the two-phase contract (structural
  validation then capacity) is documented at the top and followed by all
  four faces. It is the model the rest of the module's stub faces
  (`integrate.cpp:1095`, `roots.cpp` defaults) should copy.
- **Refusal reasons are `const char*` literals scattered across four
  faces (E-02).** `system_absence_reason` (`ode_advanced.cpp:82-88`)
  returns `std::optional<const char*>` with literals
  `"system_without_unknowns"`, `"system_without_variable"`; each face
  adds its own `"empty_event_list"`, `"direction_out_of_range"`,
  `"missing_boundary_conditions"`, `"non_rational_interval_bounds"`.
  The header's `reason` field is a `const char*`, so a caller cannot
  switch on the reason without string comparison, and two faces can
  spell the same defect differently.
- **Validation is duplicated per face.** `has_rational_bounds` and
  `system_absence_reason` are shared, but the per-face loops (event
  direction check `:100-112`, BVP condition/component check
  `:138-154`) re-implement "is this entry well-formed" locally; a new
  face would copy the pattern, not call a validator.
- **Default outcome construction relies on header defaults.** The
  comment at `:90-91` notes `outcome` defaults to "absence explicit
  (NotConverged + NotSupported)" from the header (`ode_advanced.hpp:99`).
  That is exactly the E-05 anti-pattern: a default-constructed outcome
  is indistinguishable from a genuine "not implemented" refusal, and
  the faces must overwrite `failure` on every path (they do, but the
  guarantee is by discipline).

### Proposal — E-02 typed refusal enum (P1, S)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (premise partially SUPERSEDED). No `OdeAdvancedRefusal` enum and no
> `refusal` field: `system_absence_reason` still returns
> `std::optional<const char*>` at `ode_advanced.cpp:82-86`, all four
> faces still assign string literals (`:93-125`, `:134-162`,
> `:170-182`, `:191-197`), header defaults still `NotSupported`
> (`ode_advanced.hpp:99, 151, 180, 204`), and `ode_advanced_available`
> still returns `false` for all four faces (`:43-56`). File untouched
> since `8825d31d` (25/dez); `77c5feac` touched only header comments.
> What **is** superseded: "no backend" — BVP shooting landed in
> `ode.cpp` (`n_ode_solve_bvp`/`run_second_order_bvp`, `cdc6df01`,
> `ode.cpp:2219+`), fixed-step WhenEvent in `0e17a6fb` (`:482-688`),
> plus BDF1-3/Rosenbrock; the `ode_advanced.*` faces do not use them.

**Before** — `src/numeric/ode_advanced.cpp:82-88, 90-112`:

```cpp
std::optional<const char*> system_absence_reason(const OdeSystem& system) {
  if (system.equations.empty() || system.unknowns.empty()) return "system_without_unknowns";
  if (system.variable.is_null()) return "system_without_variable";
  return std::nullopt;
}
// ... each face then does:
outcome.failure = FailureKind::InvalidArgument;
outcome.reason = *missing;                 // string, not a kind
```

**After** (sketch):

```cpp
// E-02: one enum, one name function, one literal per value (the
// IntegrationRefusal pattern). Faces return the enum; the header keeps
// `reason` as a diagnostic string derived from it, never the source.
enum class OdeAdvancedRefusal {
  SystemWithoutUnknowns, SystemWithoutVariable, EmptyEventList,
  NullCondition, DirectionOutOfRange, NonRationalIntervalBounds,
  MissingBoundaryConditions, ComponentOutOfRange, NullBoundaryValue,
  FaceNotImplemented,           // capacity absence (NotSupported)
};
const char* ode_advanced_refusal_name(OdeAdvancedRefusal);

struct OdeEventsOutcome {
  // ... fields ...
  std::optional<OdeAdvancedRefusal> refusal;   // typed, additive
  const char* reason = nullptr;                // diagnostic only, derived
  FailureKind failure = FailureKind::NotProven;  // E-05: no longer NotSupported
};
```

Validation helpers return `std::optional<OdeAdvancedRefusal>`; the four
faces become "validate, then capacity" with no literal strings.

**Short-term impact.** Additive header field; existing `reason` strings
are preserved as diagnostics via the name function, so goldens that pin
strings still pass. **Long-term impact.** A future backend lands by
flipping one `available` check and adding a body; the refusal set stops
growing by string. **Alternatives.** Keep strings and add a test that
enumerates them (rejected as the end state: it pins the anti-pattern).
Change `FailureKind` defaults globally first (rejected as a prerequisite:
E-05 is per-struct and this file is the cheapest first migration).
**Risk.** Low: no behavior change except the default `failure` value
for default-constructed outcomes, which E-05 sanctions.
**Priority / effort:** P1 / S. See also E-05, E-01.

---

## 5. `src/numeric/ode.cpp` (1,167 LOC)

### What it does

Initial-value ODE integration for coupled first-order systems in
canonical form. `coupled_shape` (`ode.cpp:121`) pairs each unknown with
exactly one derivative row; `read_initial` (`:159`) collects one
rational initial value per component at a shared anchor. Three
integrators share `WalkState` and `prepare_walk` (`:419`): fixed-step
RK4 (`run_rk4`, `:455`), adaptive Dormand-Prince/RKF45
(`run_adaptive`, `:822`) with `stepper_attempt` and the `RkFamily`
tables, and Adams PECE (`run_adams`, `:1031`) with RK4 bootstrap.
`interpolate` (`:1145`) evaluates the `Interpolant` by cubic Hermite
when `derivs` is aligned, else linear interpolation.

### Architectural concerns

- **`WalkState` is one struct for three methods (T-07).** It carries
  `tol_abs`/`tol_rel` used only by adaptive (`ode.cpp:330-333`), a
  `witness` used only by adaptive (`:333`), `step_ceiling` used only by
  adaptive, and Adams needs a separate `AdamsRun` history
  (`ode.cpp:960-970`). `prepare_walk` sets all of them unconditionally;
  a field's meaning is method-specific but its type is not. This is the
  same "one state, many regimes" shape as `NumvTrack` (§10).
- **`BoundKind::Unknown` nodes carry a plausible error.** `append_node`
  (`ode.cpp:289-300`) and `append_slope` (`:301-312`) set
  `error = decimal_unit(digits)` when conversion succeeds, with
  `BoundKind::Unknown`. `linear_interpolation` (`:404-414`) then adds
  endpoint errors and `hermite_segment` (`:1119-1140`) adds nodal
  errors, publishing sums of resolution units as if they were bounds.
  `trustworthy()` only checks `bound != Unknown` (`value.hpp:90`), so
  the error field is inert for publication but misleading for any
  consumer that reads it directly.
- **Stop causes collapse into two kinds.** `run_rk4`, `run_adaptive`
  and `run_adams` all map `Stalled`/`StepTooSmall` and cap exhaustion
  to `FailureKind::ResourceLimit` (`ode.cpp:469-478, 837-867,
  1053-1067`), and `run_adaptive` maps both a bad anchor and a
  non-positive tolerance to the same `InvalidArgument`
  (`ode.cpp:822-826`, one `||` condition). A pole that shrinks the step
  below `min_step` and a budget that ran out are indistinguishable;
  the first is E-07 territory, the second is E-01 `BudgetExhausted`.
- **`error_witness` is a bare double (P-06).** `run_adaptive` publishes
  `solution.error_witness = walk.witness` (`ode.cpp:860`), the largest
  scaled local error accepted, with `NumericOrigin::MachineApproximation`
  but no tolerance, method, or evaluation count attached in the same
  record. `run_rk4` and `run_adams` publish neither `origin` nor
  `error_witness`, so the three faces of the same public API differ in
  what proof they carry.
- **`n_ode_solve` returns default-constructed `OdeSolution{}` for
  unsupported methods and shapes (E-05).** `ode.cpp:1076-1090` returns
  `{}` for `difference_order != 0`, unsupported `OdeMethod`, and a
  non-canonical `coupled_shape`, relying on the header default
  `NotSupported` (`ode.hpp:95`). The header default is the only signal
  that distinguishes these three refusals, and it is the same value as
  "not implemented".

### Proposal — P-06 `NumericConvergenceProof` + E-01/E-07 stop-cause table (P1, M)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (concern amplified). No `NumericConvergenceProof`/`OdeStopCause`;
> `error_witness` is still a bare `double` (`ode.hpp:175`), published
> only by `run_adaptive` (`ode.cpp:2012`). The combined
> `!prepare_walk(...) || !read_tolerance(...)` → `InvalidArgument`
> remains at `:1981-1985`; blanket `Converged ? None : ResourceLimit`
> now appears in **seven** runners (fixed `:690`, BDF1 `:1043`, BDF2
> `:1231`, BDF3 `:1458`, Rosenbrock `:1629`, adaptive `:2014`, Adams
> `:2215`) and `BoundKind::Unknown` nodes still carry
> `decimal_unit(digits)` errors (`append_node`/`append_slope` at
> `:302-322`). `WalkState` (`:338-360`, still with `tol_abs`/`tol_rel`/
> `witness` used only by adaptive) is now shared by **more** methods
> than at baseline: BDF1 `6a64218a`, BDF2 `9063dd99`, BDF3
> `953d4755`/`1996208f`, Rosenbrock `431745e3`, WhenEvent `0e17a6fb`
> — capability landed, proof/stop-cause typing did not. Default
> `OdeSolution{}` for unsupported shapes still at `:2468, 2481, 2487-2489`.

**Before** — `src/numeric/ode.cpp:822-826, 837-867`:

```cpp
if (!prepare_walk(walk, initial, range, options, interpolant, shape) || !read_tolerance(options, walk)) {
  solution.status = NumericStatus::NotConverged;    // anchor invalid OR tolerance non-positive
  solution.failure = FailureKind::InvalidArgument;
  return solution;
}
...
if (status == NumericStatus::Converged && walk.current != walk.target)
  status = NumericStatus::EvaluationLimit;          // budget reached
solution.error_witness = walk.witness;              // bare double, adaptive only
solution.failure = status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
```

**After** (sketch):

```cpp
enum class OdeStopCause { ReachedTarget, StepFloor, BudgetExhausted, AttemptCap,
                          BadAnchor, BadTolerance, UnsupportedMethod, ShapeOutOfScope };

struct NumericConvergenceProof {          // P-06, shared by numeric faces
  OdeMethod method; double abs_tol; double rel_tol;
  double max_scaled_local_error;          // was walk.witness, now with its tolerances
  long long accepted_steps; long long rejected_attempts; long long evaluations;
  OdeStopCause stop_cause;
};

// One table: stop cause -> (NumericStatus, FailureKind). StepFloor is a
// singularity-driven stop (E-07); caps are BudgetExhausted (E-01);
// BadAnchor/BadTolerance are InvalidArgument; UnsupportedMethod/Shape
// are NotSupported with a typed refusal (E-02).
OdeSolution result_from_proof(const NumericConvergenceProof& proof);
```

`prepare_walk` and `read_tolerance` return distinct `OdeStopCause`
values instead of a combined `bool`; `run_rk4`/`run_adams` publish a
proof with `max_scaled_local_error` set to the sentinel "no estimator"
rather than omitting the field.

**Short-term impact.** `OdeSolution` gains a proof field (additive);
existing `status`/`failure` values are preserved for the first batch
except `StepTooSmall`, which moves from `ResourceLimit` to the E-07
kind once E-07 lands. **Long-term impact.** The three integrators
become comparable: a caller can ask "was this stopped by the step
floor or by the budget?" without reading `reached`/`steps` heuristics.
**Alternatives.** Keep `error_witness` and document it (rejected: it
is already documented and still cannot distinguish RK4 from adaptive
proofs). Split `WalkState` per method first (deferred: the stop-cause
table is the user-visible fix; state splitting is a follow-up once
`OdeStopCause` exists). **Risk.** Medium: `StepTooSmall` kind change
affects goldens; keep `ResourceLimit` as legacy during E-01 migration.
**Priority / effort:** P1 / M. See also E-01, E-07, T-24 (§6, §10),
X-08.

---

## 6. `src/numeric/optimize.cpp` (272 LOC)

### What it does

Deterministic compass (pattern) search for local minima and maxima.
`run_pattern_search` (`optimize.cpp:143`) sweeps each coordinate with
`±step`, accepting strictly better samples under a scale-aware
acceptance floor (`sweep`, `:94`), halving steps below a resolution
floor, and `assemble_result` (`:183`) publishes an `Estimated`
approximation plus a `ConvergenceNotVerified` warning when converged.
`find_maximum` minimizes `-f` via `extremum_via_negation`
(`:240`); `n_minimize`/`n_maximize` supply zero starts.

### Architectural concerns

- **Convergence is a bool derived from step size, not from the
  objective (P-06).** `assemble_result` receives `converged =
  below_resolution(*state)` (`optimize.cpp:214`), i.e. "all steps fell
  below `resolution_floor()`", and publishes `Converged` with
  `ConvergenceNotVerified` (`:192-195`). Resolution exhaustion is
  neither convergence nor divergence; it is a stop cause, and the
  warning is the only place that says so. `run_pattern_search` returns
  `nullopt` for a non-rational start or unsampleable objective
  (`:151-158`), collapsing "bad input" and "unsampleable" into the same
  absence as `find_minimum`'s default-constructed refusal.
- **The published error is a resolution unit, not a bound (T-24).**
  `coordinate_witness` (`:169-175`) and `assemble_result` (`:187`)
  attach `decimal_unit(digits)` as the `error` of an `Estimated`
  approximation. The file header is explicit that this is "raio de
  resolução" (resolution radius), but the field is the same `Rational
  error` that `roots.cpp` uses for a *proven* half-width. A consumer
  cannot tell which semantics applies from the value.
- **Negation is patched at the boundary, not typed.** `extremum_via_negation`
  (`:240-258`) flips `result.value.value` only when `!result.point.empty()`
  (`:254`), a guard added after the SHC-214 bug where an
  `EvaluationLimit` result published the negated value. The guard is
  correct, but the route (`minimize -f`) is invisible in the result:
  a `Converged` maximum and a `Converged` minimum are identical records.
- **Budget default is dead.** `SearchState::budget` defaults to `100000`
  (`:81`) and is immediately overwritten from
  `options.limits.max_evaluations` (`:147`); the literal documents a
  policy the code never uses (T-12).

### Proposal — T-24 `TrackedValue` / `ErrorBound` for the published point (P1, S)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> No `TrackedValue`/`ErrorBound`/proof field: `OptimizationResult`
> still has `Approximation value` + `failure = NotSupported` default
> (`optimize.hpp:81-86`). `coordinate_witness` still attaches
> `decimal_unit(digits)` as `Estimated` (`optimize.cpp:371-376`);
> `assemble_result` still takes `bool converged` (`:383-396`) derived
> from `below_resolution` at the caller (`:672`); `SearchState::budget`
> default `100000` at `:179` is still immediately overwritten from
> `options.limits.max_evaluations` at `:317`. Partial mitigation only:
> `extremum_via_negation`'s sign flip now runs on every path carrying
> a point (`:703-722`, SHC-214) instead of `Converged`-only, and
> `431745e3` added exact KKT translation for the negated route
> (`translate_negated_kkt_certificate` at `:614`, invoked `:727-737`)
> — neither types the route as a proof flag.

**Before** — `src/numeric/optimize.cpp:169-175, 183-196`:

```cpp
ComplexApproximation coordinate_witness(const Rational& value, long long digits) {
  const Approximation re{value, num_detail::decimal_unit(digits), BoundKind::Estimated};
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}
...
result.status = converged ? NumericStatus::Converged : NumericStatus::EvaluationLimit;
result.failure = converged ? FailureKind::None : FailureKind::ResourceLimit;
```

**After** (sketch):

```cpp
// T-24: a bound carries its kind and origin, so "resolution radius" and
// "proven half-width" are different values, not the same field with a
// comment. Estimated bounds are explicitly not proofs (P-06).
struct ErrorBound {
  Rational magnitude;
  BoundKind kind;                       // Rigorous | Estimated | Unknown
  enum class Origin { Truncation, Rounding, Sampling, Resolution, Extrapolation } origin;
};
struct TrackedValue { Rational value; ErrorBound bound; };   // variant for complex in §10

// assemble_result publishes a NumericConvergenceProof (P-06) with
// stop_cause = ResolutionFloor | BudgetExhausted | StartUnsamplable,
// and value = TrackedValue{..., {decimal_unit(digits), Estimated, Resolution}}.
OptimizationResult assemble_result(const SearchState& state, NumericConvergenceProof proof);
```

`extremum_via_negation` becomes a route flag in the proof
(`proof.route = MaximizeViaNegation`) instead of a post-hoc sign flip
guarded by `point` emptiness.

**Short-term impact.** `Approximation` construction in this file is
replaced by `TrackedValue`; the public `OptimizationResult` gains a
proof field. **Long-term impact.** "Estimated" stops being a free-form
label: every estimated bound states what it estimates and why.
**Alternatives.** Keep `Approximation` and add a comment distinguishing
resolution from proof (rejected: that is the current state; the field
already carries both). Use `BoundKind::Unknown` for the resolution
radius (rejected: the header comment at `:7-12` argues `Estimated` is
the honest label; the fix is origin, not kind). **Risk.** Low: one
face, no downstream `Approximation` change until T-24 migrates.
**Priority / effort:** P1 / S. See also P-06, T-12, X-08.

---

## 7. `src/numeric/result.cpp` (138 LOC)

### What it does

Pure bridges from witness result structs (`FindRootResult`,
`RootsResult`, `NIntegrationResult`, `OptimizationResult`, `NSumResult`)
to the unified `NumericalResult` (`result.hpp:53`). `bridge_component`
(`result.cpp:36-52`) converts one `Approximation` with its status,
failure, iteration count and method; the per-face functions forward
status/failure/warnings, dropping method to `Unspecified` where the
witness does not carry one.

### Architectural concerns

- **The bridge discards proof.** `results_from_roots`
  (`result.cpp:71-80`) publishes only `witness.roots.front()` (real and
  imaginary parts) and drops `multiplicities`, `complete`, and the
  remaining roots; `results_from_find_root` (`:57-69`) publishes each
  component with `NumericalMethod::Unspecified` even when the witness
  came from a bracketed bisection. `NumericalResult` has no field for
  completeness or multiplicity, so the information is lost at the
  bridge, not in the producers.
- **Synthetic fields are invented to fill the shape.** `precision_digits
  = 0` is set in `bridge_component` (`:46`), `result_from_n_integration`
  (`:87`) and `result_from_approximation` (`:130`) with comments that
  digits are "not recoverable from the witness"; `iterations` is set
  to `evaluations` in `result_from_n_integration` (`:88`) and to `0`
  elsewhere. `0` and `Unspecified` therefore mean "bridge did not
  know", which a consumer cannot distinguish from a real zero.
- **`convergence_verified` is flattened into a warning, then the
  warning is duplicated.** `result_from_n_sum` (`:106-118`) pushes
  `ConvergenceNotVerified` when `!witness.convergence_verified`, then
  appends `witness.warnings` wholesale, so a witness that already
  carries the warning produces it twice. The bool is the same P-06
  problem as §9, propagated through a second representation.
- **Method is guessed from the witness type.** `result_from_n_sum`
  (`:113-115`) labels only `SumMethod::WynnEpsilon` as `WynnEpsilon`
  and maps `Direct`/`EulerMaclaurin`/`AlternatingSigns`/`Auto` to
  `Unspecified`, although `NSumResult::method_used` already records the
  effective method. The bridge re-derives a coarser version of a field
  it was given.

### Proposal — bridge from a proof, not from a status (P1, S)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (one sub-item IMPLEMENTED). `results_from_roots_all` landed in
> `77c5feac`: `result.cpp:82-95`, declared `result.hpp:94-102`,
> tested `tests/numeric_result_test.cpp:113-172` — every root, re-then-im.
> The rest is verbatim: `results_from_roots` still publishes only
> `witness.roots.front()` (`:71-80`); `bridge_component` still sets
> `precision_digits = 0` (`:46`); `NumericalResult` fields are still
> non-optional `long long`/`NumericalMethod` (`result.hpp:59-61`);
> `results_from_find_root` still passes `Unspecified` (`:63-66`);
> `result_from_n_sum` still pushes `ConvergenceNotVerified` from the
> bool and then appends `witness.warnings` wholesale (`:125-133`,
> duplication still possible) and still guesses the method — only
> `WynnEpsilon` labelled (`:129-130`); `result_from_n_integration`
> still sets `iterations = evaluations` (`:103`). No proof field.

**Before** — `src/numeric/result.cpp:36-52, 71-80`:

```cpp
NumericalResult bridge_component(const Approximation& component, NumericStatus status,
                                 FailureKind failure, long long iterations,
                                 NumericalMethod method) {
  NumericalResult result;
  if (component.trustworthy()) result.value = component;
  result.residual.reset();
  result.precision_digits = 0;           // digitos nao sao recuperaveis do witness-fonte
  result.iterations = iterations;
  result.method = method;
  result.status = status;
  result.failure = failure;
  return result;
}
...
const ComplexApproximation& first = witness.roots.front();   // only the first root survives
```

**After** (sketch):

```cpp
// E-03 + P-06: the bridge consumes the witness's proof record, not its
// status. Absence of a recoverable field is `std::nullopt`, not 0/Unspecified.
struct NumericalResult {
  std::optional<Approximation> value;
  std::optional<long long> precision_digits;   // nullopt = not recorded
  std::optional<long long> iterations;         // nullopt = not recorded
  std::optional<NumericalMethod> method;       // nullopt = not recorded
  std::optional<NumericConvergenceProof> proof; // completeness/multiplicity live here
  NumericStatus status; FailureKind failure;
};

NumericalResult bridge_component(const Approximation& component,
                                 const NumericConvergenceProof& proof,
                                 NumericalMethod method);
std::vector<NumericalResult> results_from_roots(const RootsResult& witness);  // all roots, proof.complete carried
```

`result_from_n_sum` copies `witness.warnings` once and derives the
`ConvergenceNotVerified` warning from `proof`, never from a bool.

**Short-term impact.** Header change is additive (fields become
optional); callers that read `precision_digits` as a plain `long long`
need a one-line `value_or(0)` migration, or the field stays
non-optional with a sentinel documented as "not recorded".
**Long-term impact.** The unified result stops laundering proof into
status: a bridged root carries its completeness, and `Unspecified`
stops being a guess. **Alternatives.** Keep the bridge and add a
parallel `complete` bool to `NumericalResult` (rejected: another proof
bool, the P-06 failure mode). Drop the bridge and use witness types
directly (rejected: the unified contract is the point of
`include/symmath/numeric/result.hpp`). **Risk.** Medium: header
surface change; mitigate by keeping the old field types as deprecated
accessors for one release.
**Priority / effort:** P1 / S. See also P-06, E-03, E-05.

---

## 8. `src/numeric/roots.cpp` (1,098 LOC)

### What it does

Numeric root finding. `n_roots` scans the Cauchy box on a 1/4 grid
(`run_scan`, `roots.cpp:474`), bisects sign changes with exact rational
arithmetic (`bisect`, `:136`), deflates multiple roots via
`polynomial_gcd`/`polynomial_quotient` (`multiple_root_deflation`,
`:390`), and reports multiplicities by synthetic division
(`multiplicity_of`, `:255`). Degree-2 complex pairs and a Gaussian
lattice scan (`run_gauss_scan`, `:350`) cover conjugate pairs;
`find_root` runs diagonal Newton in Q (`:1001`), and
`find_root_bracketed` (`:1042`) bisects with a residual gate.

### Architectural concerns

- **`CoeffMap` and `GaussCoeffMap` are parallel, uninvarianted maps.**
  `CoeffMap = flat_ordered_map<long long, Rational>`
  (`roots.cpp:211`) and `GaussCoeffMap` (`:290`) are used directly;
  degree is recovered as `coeffs.rbegin()->first` in `poly_value`
  (`:222`), `synth_divide` (`:238`), `multiplicity_of` (`:255`) and
  `gauss_poly_value` (`:306`), and emptiness is tested with
  `coeffs.empty()` in several places. There is no type that knows
  "sparse polynomial, degree = largest present exponent, missing
  coefficients are zero". `cauchy_bound` (`roots.cpp:202-209`) builds a
  dense `densepoly::Dense` from the sparse map, re-checking degree and
  exponent ranges that the type should own.
- **Multiplicity code is duplicated for Q and Q(i).**
  `multiplicity_of` (`:255-275`) and `multiplicity_of_gauss`
  (`:315-340`) are the same Ruffini loop over different coefficient
  rings, with different residue tests (`canon_rat_neg` vs
  `gaussian_neg`). `fill_multiplicities` (`:410-430`) dispatches on
  `root.im` bounds to choose between them and between "approximate
  counts as simple" (`:424`) and the exact proofs.
- **Dedup is by value only, linearly.** `record_root`
  (`roots.cpp:439-444`) scans `state.roots` comparing only
  `root.re.value == value`, ignoring error and bound; the Gaussian
  merge in `n_roots` (`:830-841`) re-scans with both components. Two
  witnesses for the same root with different errors are not
  distinguished, and the scan is O(n^2) on a dense root set.
  `n_roots_system`'s `proved_complete` (`roots.cpp:900-905`) is a bool
  computed as `roots.size() == degree` without multiplicity, which the
  header comment already flags as weaker than the univaried proof.
- **Incomplete results publish as `Converged`.** `n_roots`
  (`roots.cpp:842-849`) sets `result.complete` from the multiplicity
  sum but then publishes `NumericStatus::Converged` and
  `FailureKind::None` when the scan did not stop, adding only
  `reason = "non_gaussian_root_pair"` when incomplete. A caller that
  checks `status` alone sees success; completeness is a string.
  `find_root_bracketed` maps an unverified residual to
  `FailureKind::InvalidArgument` (`:1083-1088` area) because, per its
  comment, no dedicated pole kind exists in the public enum.
- **Budgets are `long long&` decremented by reference everywhere.**
  `bisect` (`:137`), `run_scan` (`:474`), `run_gauss_scan` (`:350`) and
  `newton_component` (`:960`) all take `long long& budget`, decrement
  inline, and report exhaustion via `budget_hit`/`stopped` bools that
  `n_roots` then re-reads (`:855-860`). There is no owner that knows
  how much budget was charged, by whom.

### Proposal — T-04 sparse polynomial + P-06 completeness proof (P1, M)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (file untouched since `90ee5447`, 27/dez). No `SparsePoly`; the
> Q/Q(i) multiplicity loops are still duplicated
> (`multiplicity_of` `:255`, `multiplicity_of_gauss` `:315`),
> `CoeffMap`/`GaussCoeffMap` still `flat_ordered_map` (`:211`, `:278`)
> with degree from `rbegin()`; `record_root` still dedups linearly by
> value only (`:439-444`); `long long& budget` still at `:137, 349,
> 451, 475, 767, 953` with `budget_hit`/`stopped` bools. `n_roots`
> still publishes `Converged`/`None` from `scanned.stopped` and sets
> completeness only by multiplicity sum at `:842-844`, with the
> incomplete cause as the string `"non_gaussian_root_pair"` at
> `:848-849`. `find_root_bracketed` still maps an unverified residual
> to `InvalidArgument` at `:1088` — the comment at `:1074-1075` still
> admits no dedicated pole kind exists. (The SHC-177 residual gate
> itself, `:1063-1083`, is pre-baseline `9b4d7cd3` and remains; only
> its kind typing is open.)

**Before** — `src/numeric/roots.cpp:211-230, 842-849`:

```cpp
using CoeffMap = flat_ordered_map<long long, Rational>;   // [MAP-VECTOR]
Rational poly_value(const CoeffMap& coeffs, const Rational& x) {
  const long long top = coeffs.rbegin()->first;   // degree recovered from the last entry, every time
  ...
}
...
result.complete = !result.roots.empty() && sum_multiplicities(result) == view->first;
result.status = scanned.stopped ? NumericStatus::EvaluationLimit : NumericStatus::Converged;
result.failure = scanned.stopped ? FailureKind::ResourceLimit : FailureKind::None;
if (!result.complete && !scanned.stopped && result.failure == FailureKind::None)
  result.reason = "non_gaussian_root_pair";   // completeness is a string
```

**After** (sketch):

```cpp
// T-04 instantiated for the sparse ring: degree is a field, missing
// coefficients are zero by construction, and Q / Q(i) are one template.
template <class Coeff> class SparsePoly {
  std::map<long long, Coeff> coeffs;   // sorted, trailing zeros trimmed on insert
 public:
  long long degree() const;            // coeffs.rbegin()->first, once, in the class
  Coeff coeff_at(long long) const;     // missing == zero
  std::optional<SparsePoly> deflate(Coeff root) const;   // Ruffini, one implementation
  long long multiplicity(Coeff root) const;
};
using RationalPoly = SparsePoly<Rational>;
using GaussianPoly = SparsePoly<GaussianValue>;

struct RootFinding {                   // P-06 completeness as a derived record
  std::vector<ComplexApproximation> roots;
  std::vector<long long> multiplicities;
  bool complete() const { return !roots.empty() &&
      std::accumulate(multiplicities.begin(), multiplicities.end(), 0LL) == degree; }
  NumericConvergenceProof proof;       // stop cause: BudgetExhausted | NonGaussianPair | ...
};
// n_roots publishes status/failure from proof.stop_cause; "Converged"
// is only reachable when proof.complete() or when the stop is a budget
// cut reported as EvaluationLimit. NonGaussianPair maps to E-01
// NotProven (or Incomplete), never to a string reason.
```

`record_root` becomes `DistinctSet<CanonicalKey>` insertion (T-03),
keyed by the exact witness value; the `long long& budget` parameters
become an `EvaluationBudget` lease (T-12) whose `take(n)` records the
consumer.

**Short-term impact.** One internal type plus a proof field; the Q and
Q(i) multiplicity loops merge into one template. **Long-term impact.**
Degree, multiplicity and completeness stop being recomputed by
convention, and `Converged` without completeness becomes
unrepresentable in the univaried face. **Alternatives.** Keep
`CoeffMap` and add `degree()` helper (rejected: helpers drift, as
`rbegin()->first` already has in four places). Keep `complete` as a
bool and add a typed `IncompleteReason` enum (rejected as the end
state: it is P-06's proof record with the method/tolerance parts
amputated). **Risk.** Medium: `SparsePoly` touches `univariate_view`,
`cauchy_bound` and the Gaussian quadratic path; pin with the existing
root goldens and X-01 deflation properties.
**Priority / effort:** P1 / M. See also T-03, T-12, E-01, E-07, X-08.

---

## 9. `src/numeric/sum.cpp` (422 LOC)

### What it does

Finite and semi-infinite sums and products. Finite intervals use
`accumulate` (`sum.cpp:47`) over `eval_exact`, publishing a
`Rigorous` zero-error result when complete, with a `double`
fallback (`double_accumulation`, `:278`). Semi-infinite sums use
measured tail criteria: `AlternatingSigns` from a strictly alternating
decreasing window (`window_alternating_decreasing`, `:128`) and
`WynnEpsilon` from non-increasing measured ratios
(`measured_ratio_bound`, `:158`), with a cross-check in
`ratio_publication` (`:350`).

### Architectural concerns

- **The proof bool is an input, not a measurement (P-06).**
  `accelerated_sum` calls `ratio_publication(..., options.verify_convergence)`
  and `alternating_publication(..., options.verify_convergence)`
  (`sum.cpp:384-390`), and `estimated_result` stores the parameter
  verbatim as `result.convergence_verified` (`:214`). The caller can
  therefore *request* a verified result for a route whose only
  evidence is a 24-term measured window. The header comment
  (`sum.cpp:16`) claims "convergence_verified exige medição genuína
  acima", but the code passes the option through.
- **`double_accumulation` declares verified convergence for an
  estimated sum.** `sum.cpp:299` sets `convergence_verified = true`
  with `BoundKind::Estimated` and a rounding radius
  (`:293-296`), although the file header reserves verification for
  exact exhaustion and measured semi-infinite criteria. The radius is
  a rounding-error bound, not a convergence proof.
- **Absence constructors hide their kind.** `uncalled_sum`
  (`sum.cpp:192`) and `absent_sum` (`:245`) rely on the header default
  `failure = NotSupported` (`sum.hpp:40`) and set only `status` and a
  `ConvergenceNotVerified` warning; `accelerated_sum` returns
  `uncalled_sum(Diverged)` vs `uncalled_sum(NotConverged)` based on
  `shows_growth` (`:386-389`), a one-term comparison of first vs last
  window magnitude. A growing window is not divergence proof, and
  `NotSupported` is the wrong kind for both.
- **The window size and Wynn order cap are literals** (`kWindowSamples
  = 24`, `kMaxWynnOrder = 12`, `sum.cpp:96, 180`) with no budget type
  and no record of how much of the window was actually used to
  establish the ratio bound.

### Proposal — P-06 `NumericConvergenceProof` with measured gates (P1, S)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (file untouched since `afa85b2c`, 27/dez; LOC grew 422 → 566).
> No `SumProof`/gate record: `estimated_result` still stores the
> caller-supplied `verified` verbatim as `convergence_verified`
> (`sum.cpp:215-220`), fed by `options.verify_convergence` at
> `:498, 521, 533-534`; `double_accumulation` still sets
> `convergence_verified = true` with an `Estimated` rounding radius
> at `:305`. `uncalled_sum`/`absent_sum` still rely on the header
> default `NotSupported` (`:202-209`, `:246-252`; `sum.hpp:40`) and
> `shows_growth` still picks `Diverged` vs `NotConverged` at
> `:519-521, 530`. Caps still literals: `kWindowSamples = 24` at
> `:88`, `kMaxWynnOrder = 12` at `:177`. The Euler–Maclaurin route
> (`:498-499`) is new surface but passes `verify_convergence`
> through the same way.

**Before** — `src/numeric/sum.cpp:209-215, 384-390`:

```cpp
NSumResult estimated_result(SumMethod method, const Rational& center, const Rational& radius,
                            bool verified) {
  NSumResult result;
  result.value = Approximation{center, radius, BoundKind::Estimated};
  result.convergence_verified = verified;   // caller-supplied, not measured
  result.status = NumericStatus::Converged;
  result.failure = FailureKind::None;
  ...
}
...
return ratio_publication(*terms, partials, wynn, *q, options.verify_convergence);
```

**After** (sketch):

```cpp
// P-06: proof is a record of gates, each with the evidence that
// established it. `verify_convergence` becomes a request (may be
// refused), never a value stored as fact.
struct SumProof {
  SumMethod method_used;
  GateResult window_gate;        // T-06: alternating-decreasing or ratio bound, with window size
  GateResult tail_gate;          // Leibniz bound or geometric tail, with q and radius
  GateResult cross_check_gate;   // present only when both routes were applicable
  bool verified() const { return window_gate.proven() && tail_gate.proven() &&
                                 (!cross_check_gate.present() || cross_check_gate.proven()); }
};
struct NSumResult {
  ...
  SumProof proof;                // replaces bool convergence_verified
  // double_accumulation: proof has only a rounding gate; verified()==false
  // by construction, and the result is Estimated, never "verified".
};
```

`estimated_result` takes a `SumProof` built from the measured
`terms`/`q`/`wynn`; `uncalled_sum` takes a stop cause and sets the
kind from E-01 (`NotProven` for unmeasured tails, `BudgetExhausted`
for window exhaustion), never the header default.

**Short-term impact.** `NSumResult` header change (additive field,
bool retained as a derived accessor for one release). **Long-term
impact.** "Verified" becomes checkable: a test can assert
`proof.tail_gate` was established by a ratio bound, not by the
caller's request. **Alternatives.** Keep the bool and rename the
option to `request_verification` (rejected: it renames the bug).
Remove `verify_convergence` entirely (rejected: callers who do not
want verification still need the estimated path; the distinction is
request vs fact, which the proof record captures). **Risk.** Low:
one face, header additive.
**Priority / effort:** P1 / S. See also T-06, E-01, E-05, X-08.

---

## 10. `src/numeric/transcendent.cpp` (1,598 LOC)

### What it does

Digitization of pi (Machin/Leibniz) and e (factorial series) in exact
integer arithmetic with measured truncation and representation error
(`transcendental_digits`, `transcendent.cpp:201`), and `numv_eval`
(`:1587`), a recursive structural evaluator that carries dual exact
and approximate tracks with worst-case error propagation through
`+`, `-`, `*`, `/`, integer/fractional powers, `Complex` nodes and
one/two-argument `Fn` digitization, with per-kind Lipschitz error
bounds (`fn_error_bound`, `:1020`) and named refusals (`NumvRefusal`).

### Architectural concerns

- **`NumvTrack` is three states in one struct (T-24).** It carries
  `exact_ok`/`exact_value`, `approx_ok`/`approx_value`/`approx_error`,
  `complex_ok`/`approx_re`/`approx_im`/`complex_error`, plus a
  `const char* method` (`transcendent.cpp:260-285`). `numv_assemble`
  (`:500-515`) picks a track by checking `complex_ok`, then
  `exact_ok`, then `approx_ok`; `numv_combine` (`:536`) branches on
  `left.complex_ok || right.complex_ok` and on `left.exact_ok &&
  right.exact_ok` independently. A track with both `exact_ok` and
  `complex_ok` is representable but unreachable by construction, and
  `method` is a string witness that `numv_finish_*` copies into the
  result.
- **`numv_combine` treats "not one of the three" as division.**
  The real `switch (op)` at `transcendent.cpp:588` and the complex
  one at `:547` both end in `default:` that performs division
  (including the denominator-near-zero guard at `:632`). Any future
  operator character is silently a division. The exact branch at
  `:593` does the same (`default: return numeric_div(l, r)`).
- **A private rational arithmetic duplicates `canon_rat_*`.**
  `Frac`/`make_frac`/`fadd`/`fsub`/`fmul` (`transcendent.cpp:40-85`)
  re-implement gcd normalization over `Integer`, although the rest of
  the module uses `canon_rat_add/mul/div` as the single rational
  arithmetic (C-01). The duplication is contained (pi/e only), but it
  is a second normalization owner with its own sign convention.
- **Error floors are per-kind constants in two places.**
  `numv_fn_accumulation_floor` (`:1390-1445`) and
  `numv_fn_2arg_zeta_deriv_error` (`:1290-1315`) encode measured
  floors (32 ulps, 64 ulps, truncation steps `1e-7/1e-8/1e-10` for
  k=2 zeta) as literals inside switch cases, with the comment that
  they are measured, not derived. There is no `ErrorBound` type to
  attach them to (T-24).
- **`fn_error_bound`'s default is refuse, which is right, but its
  shape is a switch over every kind (C-07).** The exhaustive listing
  at `transcendent.cpp:1020-1095` correctly refuses unknown kinds;
  the defect is that adding a kind requires editing this switch,
  `numv_evaluate_fn_1arg`'s handling, and the `digitize_fn` table in
  §2 independently.

### Proposal — T-24 `TrackedValue` variant (P1, M)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> No `TrackedValue`/`ErrorBound` variant: `NumvTrack` still carries
> `exact_ok`/`approx_ok`/`complex_ok` plus `const char* method`
> (`transcendent.cpp:293-307`); `numv_combine(char op, …)` at `:536`
> still has three switches whose `default:` performs division
> (`:547, 588, 612`); `Frac`/`make_frac`/`fadd`/`fmul` still
> duplicate rational arithmetic at `:40-85`. Per-kind floors still
> switch-local literals (`numv_fn_accumulation_floor` `:1414+`,
> 32·eps for `Zeta`; `numv_fn_2arg_zeta_deriv_error` `:1247+`).
> `fn_error_bound` remains a `switch (kind)` at `:1036+` with
> `default: return FnErrorBound{true}` (`:1100-1102`) — the
> derivative-bound machinery itself pre-dates the baseline
> (`86169520`, `f9c3a54a`); `7534e4a4` only added `ArcSinh`/`ArcCosh`
> cases (`:1049-1058`) and the `Erfi` case at `:1064` uses
> `hi*hi`. (The `erfi` digitization fix is credited under §2.)

**Before** — `src/numeric/transcendent.cpp:260-285, 588-640`:

```cpp
struct NumvTrack {
  bool exact_ok = true;
  Rational exact_value{};
  bool approx_ok = true;
  double approx_value = 0.0;
  double approx_error = 0.0;   // cota ABSOLUTA pior-caso (witness R5)
  bool complex_ok = false;
  double approx_re = 0.0; double approx_im = 0.0;
  double complex_error = 0.0;  // cota |Delta z| pior-caso
  const char* method = nullptr;
};
...
switch (op) { case '+': ... case '-': ... case '*': ...
  default: { /* division, including near-zero guard */ }   // any other char divides
}
```

**After** (sketch):

```cpp
// T-24: one value, one bound, one origin. Exact is a bound of kind
// Rigorous with magnitude zero; complex is a value with a modulus bound.
struct ErrorBound {
  double magnitude;                 // 0.0 for exact tracks
  BoundKind kind;                   // Rigorous | Estimated | Unknown
  enum class Origin { Truncation, Rounding, Sampling, Derivative, Extrapolation } origin;
};
struct TrackedValue {
  using Value = std::variant<Rational, double, std::pair<double, double>>;  // exact, real, complex
  Value value;
  ErrorBound bound;
  MethodId method;                  // enum, not const char*
};
// numv_combine takes an enum Op { Add, Sub, Mul, Div } -- no default
// division. numv_assemble matches on the variant; the three-way
// priority (complex > exact > approx) becomes the variant's type.
NumvStep numv_combine(Op op, const TrackedValue& left, const TrackedValue& right);
```

`Frac` is deleted in the same change: pi/e reference arithmetic uses
`Rational` + `canon_rat_*` (C-01), and `rounded_double_from_positive_frac`
takes a `Rational`. The per-kind floors become `ErrorBound` values
attached to the digitized track, not switch-local literals.

**Short-term impact.** `NumvTrack` is internal to this TU; the public
`NumvEvaluated` shape is unchanged. **Long-term impact.** Track
transitions (exact+exact stays exact, any approximate leaf poisons
exactness) become type-level, and the "any other operator divides"
trap disappears. **Alternatives.** Keep `NumvTrack` and add an
`assert` on the invariant (rejected: asserts do not survive release
builds and the struct is used in release paths). Keep `Frac` because
it is faster than `canon_rat_*` (deferred: measure first; correctness
of normalization is the invariant that matters). **Risk.** Medium:
`numv_combine` is the heart of `numv_eval`; pin with the existing
numv tests and the zeta/Lambert oracle cases in X-08.
**Priority / effort:** P1 / M. See also C-01, C-07, T-06, X-08.

---

## 11. `src/numeric/value.cpp` (121 LOC)

### What it does

The `n_value` / `n_value_complex` faces and the name functions for
`BoundKind`, `NumericStatus` and `NumericWarning`. `n_value`
(`value.cpp:77`) publishes only exact rational trajectories via
`num_detail::eval_exact` (Rigorous, zero error); `n_value_complex`
(`:97`) tries the real trajectory first, then pure Gaussian literals
via `eval_gauss`, and otherwise returns a named absence. `trusted_value`
(`:72`) returns the value only when the approximation is trustworthy.

### Architectural concerns

- **Out-of-trajectory is `NotSupported`, not "not proven".**
  `n_value` returns `NotSupported` for `Apply` and `Piecewise`
  (`value.cpp:84,86`) with string reasons, and for any expression
  outside exact arithmetic (`:93`); `n_value_complex` does the same
  for non-Gaussian forms (`:117`). These are E-05/E-01 defects: the
  face *supports* the input in principle, it merely cannot prove an
  exact value for it. `NotSupported` should be reserved for faces
  that declare non-support (as in §4).
- **Reasons are string literals, and the two faces differ.**
  `"n_value: fora da aritmetica exata"` vs `"n_value_complex: fora
  da aritmetica exata em Q(i)"` (`value.cpp:93,117`) are diagnostics
  that a caller cannot match programmatically; there is no refusal
  enum for this face (E-02), although `transcendent.cpp` already has
  two (`TranscendentRefusal`, `NumvRefusal`).
- **`digits` is validated but ignored.** Both faces reject
  `digits <= 0` (`:80,100`) and then never use `digits` for the
  exact trajectory, which is exact regardless. The parameter exists
  for API symmetry with approximate faces; keeping it as a silent
  no-op invites callers to believe a precision was requested.
- **The file itself is otherwise a good boundary.** `n_value_complex`
  trying the real trajectory first (goldens bit-for-bit) and the
  explicit `TRACE_STEP` audit channel (`:89-92`) are the right
  disciplines; `trusted_value` gating on `trustworthy()` is the
  P-01 pattern in miniature.

### Proposal — E-01/E-05 kind migration with a typed refusal (P1, S)

> **Status — revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN**
> (file untouched since `00ff144b`, 26/dez). No `NValueRefusal` and
> no `NotProven`: `n_value` still returns `NotSupported` for
> `Apply`/`Piecewise` and for the outside-exact-trajectory path
> (`value.cpp:83-93`); `n_value_complex` still returns
> `NotSupported` at `:117`; `digits` is still validated (`<= 0` at
> `:79-80, 99-100`) and otherwise ignored on the exact trajectory.
> Blocked globally by the unchanged 4-value `FailureKind` enum
> (`include/symmath/core/failure.hpp:38-43`); the Gaussian path
> itself now goes through `num_detail::eval_gauss` (`:109`, backed by
> the `gaussian_value` facade in `num_detail.cpp:1507+`), which does
> not affect the kind migration.

**Before** — `src/numeric/value.cpp:77-93`:

```cpp
Result<Approximation> n_value(const Expression& expression, long long digits,
                              const Assumptions&) {
  if (digits <= 0)
    return Error{FailureKind::InvalidArgument, "n_value: dígitos deve ser positivo"};
  if (is_kind(expression.type(), FunctionalNodeType::Apply))
    return Error{FailureKind::NotSupported, "n_value: ApplyNotSupported"};
  if (is_kind(expression.type(), StructuralNodeType::Piecewise))
    return Error{FailureKind::NotSupported, "n_value: PiecewiseNotSupported"};
  const auto exact = exact_real_trajectory(expression);
  if (!exact)
    return Error{FailureKind::NotSupported, "n_value: fora da aritmetica exata"};
  return Approximation{*exact, Rational(0), BoundKind::Rigorous};
}
```

**After** (sketch):

```cpp
// E-02: one refusal enum for the face; E-01/E-05: "cannot prove an
// exact value" is NotProven/Incomplete, not NotSupported.
enum class NValueRefusal { NonPositiveDigits, ApplyNotSupported,
                           PiecewiseNotSupported, OutsideExactTrajectory,
                           OutsideGaussianTrajectory };
const char* n_value_refusal_name(NValueRefusal);

Result<Approximation> n_value(const Expression& expression, long long digits,
                              const Assumptions&) {
  if (digits <= 0) return Error{FailureKind::InvalidArgument, n_value_refusal_name(NValueRefusal::NonPositiveDigits)};
  if (is_kind(expression.type(), FunctionalNodeType::Apply))
    return Error{FailureKind::NotSupported, n_value_refusal_name(NValueRefusal::ApplyNotSupported)};
  if (is_kind(expression.type(), StructuralNodeType::Piecewise))
    return Error{FailureKind::NotSupported, n_value_refusal_name(NValueRefusal::PiecewiseNotSupported)};
  const auto exact = exact_real_trajectory(expression);
  if (!exact) return Error{FailureKind::NotProven, n_value_refusal_name(NValueRefusal::OutsideExactTrajectory)};
  return Approximation{*exact, Rational(0), BoundKind::Rigorous};
}
```

`digits` is either documented as "precision request, ignored for exact
trajectories" in the header, or dropped from the exact path's contract
(additive-only headers make the former cheaper).

**Short-term impact.** Two kind changes (`NotSupported` to `NotProven`
for the outside-trajectory path) and a new enum; goldens pinning the
kind change with E-01's batch. **Long-term impact.** "Not supported"
and "not proven" stop being interchangeable in the most visible
numeric face, and refusal reasons become matchable. **Alternatives.**
Keep `NotSupported` and add a `reason` string (rejected: current
state). Map outside-trajectory to `Incomplete` instead of `NotProven`
(deferred: `NotProven` fits better, since a candidate exists in
principle; revisit if E-01's migration distinguishes the two for
this face). **Risk.** Low: one file, exact trajectory unchanged.
**Priority / effort:** P1 / S. See also E-01, E-02, E-05.

---

## Verification

- Files found by `find src/numeric -type f | sort`: **11**; read
  completely: **11** (no file left unread).
- Tracker `docs/architecture/trackers/src-numeric.md` has one
  `- [x]` row per file, LOC matching `wc -l`, no row with concern
  placeholder.
- No production or test code was modified. Pre-existing modifications
  captured first with `git status --short` were preserved untouched.
