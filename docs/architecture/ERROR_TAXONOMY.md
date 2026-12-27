# ERROR TAXONOMY — Proposed Failure Taxonomy and Gate/Reason Reporting

## Current state (measured)

`FailureKind` (`include/symmath/core/failure.hpp:38-44`) has exactly
four values:

```cpp
enum class FailureKind { None, NotSupported, InvalidArgument, ResourceLimit };
```

Usage counts in `src/` (pattern scan, all 279 files):

| Kind | Uses | Notes |
|---|---:|---|
| `ResourceLimit` | 120 | 40 in `src/solver/`, 28 in `src/engine/`, 17 in `include/symmath/core/failure_matrix.hpp` (literals) |
| `NotSupported` | 226 | Includes result-struct defaults (`eigen.hpp:31`, `numeric.hpp:36`, `series.hpp:136`) — "not implemented" as the zero value. |
| `InvalidArgument` | many | Reasonable use. |
| `None` | — | Success. |

The house rule (in `failure.hpp:1-10` and the audit overview) is
good: absence over guess, `nullopt` for absence, structured result
for budget limits. The failure is that **`ResourceLimit` is doing
four jobs**:

1. **Budget cut** — work was cut by a cap (`kOrbitCap`, `kMaxPower`,
   trial limit in `find_roots`). Honest, recoverable by retrying
   with a larger budget.
2. **Not proven** — a candidate exists but the verification gate
   did not close. `ode_exact.hpp:12` *defines* this as
   "`ResourceLimit` = 'não provei dentro do orçamento'" and
   `publish_basis` (`ode_exact.cpp:1791`) uses it for a failed
   residual check. This is a *proof* failure, not a resource one.
3. **Incomplete** — a partial result was published
   (`RootFinding::partial`, `SolveStatus::Generic`). Completeness
   was not established, but nothing was cut.
4. **Catch-all** — any `bool` gate that returned false somewhere
   upstream, with the `reason` string as the only diagnostic
   (`inequality_solve.cpp:815` maps a null `reason` to
   `NotSupported`; `factor.cpp:104` uses `FrontierReport` +
   `reason`).

Downstream, jobs 1–4 are indistinguishable. A caller that wants
to retry with a bigger budget cannot tell whether it *should*.
A caller that wants to know "is this result complete?" cannot
tell from `failure` alone. This is the single most consequential
taxonomy defect in the repo: it is how the `characteristic_basis`
multiplicity bug surfaced as a *refusal* in `dsolve` instead of a
wrong answer — honest, but undiagnosable.

## E-01 — Split `ResourceLimit` (append-only)

```cpp
// AFTER (sketch) — existing values unchanged, new values appended
enum class FailureKind {
  None, NotSupported, InvalidArgument, ResourceLimit,   // legacy; kept for ABI/golden stability
  BudgetExhausted,   // a resource cap cut the work (retryable with a larger budget)
  NotProven,         // a candidate exists; a verification gate did not close
  Incomplete,        // partial result published; completeness not established
};
```

**Migration.** `ResourceLimit` remains a legal value during
migration; new call sites use the specific kinds; existing sites
migrate in batches (solver first — it has 40 uses). The
`failure_matrix.hpp` literal table must be extended in the same
batch (its own rule: literals pass through the matrix first).
`failure_kind_name()` gains three literals. **Do not renumber** —
DEC-35 append-only discipline, as with `ProofOrigin` and
`SolveRefusal`.

**Short-term impact.** No behaviour change if `ResourceLimit` is
kept as a legacy alias value; callers see new kinds only where
sites were migrated. **Long-term.** "Too expensive" vs "not true"
vs "partial" become queryable; retry logic and UI refusal text
can branch on kind instead of parsing `reason`. **Alternatives.**
(1) Encode only in `reason` strings — rejected: that is the
current state (`failure_matrix.hpp` exists precisely because
strings drift); (2) add a parallel `ProofStatus` enum per result —
rejected: duplicates the taxonomy per module and per-result
flags already exist (`residual_verified`); (3) remove
`ResourceLimit` outright — rejected: breaks pinned goldens and
the additive-only rule. **Effort/priority:** L / P1.

## E-02 — Gate/reason reporting: typed reasons, not `const char*`

Current: `FrontierReport.reason` is a `const char*`
(`failure.hpp:71-83`); `differentiate` returns
`Error{NotSupported, "differentiate: fora das regras…"}` with a
free-text reason (`differentiate.cpp:194`); `inequality_solve`
maps a null reason to a kind. The typed-refusal pattern already
exists (`IntegrationRefusal`, `SolveRefusal`, `OdeClassificationReason`)
— generalize it:

```cpp
// AFTER (sketch)
struct GateFailure { GateId gate; FailureKind kind; /* typed */ RefusalReason reason; };
struct GateReport { std::vector<GateResult> gates; };   // T-06
```

**Rules.** (1) New faces get a typed `*_Refusal` enum with one
canonical literal per value in a single `*_refusal_name()`
function (the `IntegrationRefusal` pattern). (2) `reason` strings
are diagnostics, never the kind: a function must not *derive* a
kind from a null/non-null string (the `inequality_solve.cpp:815`
anti-pattern). (3) `FrontierReport` keeps `const char* reason`
for compatibility but gains a `GateReport` field for new code.
**Effort/priority:** S / P1 (per face), M / P1 (overall).

## E-03 — One attempt-failure shape

Today an attempt can fail as: `bool` (gate), `std::nullopt`
(strategy), `optional<Expression>` (candidate), `Error` (face),
`FrontierReport` (algebra face), `*_report` out-param
(provenance), or a bare `FailureKind` field. Propose one
attempt-level shape:

```cpp
struct AttemptResult<T> {
  std::optional<T> value;          // present iff the attempt produced a candidate
  GateReport gates;                // why not proven / why cut
  FailureKind kind;                // BudgetExhausted | NotProven | Incomplete | NotSupported | ...
};
```

Public faces keep their result structs (additive-only); internal
strategy chains (S-03) use `AttemptResult`. **Effort/priority:**
M / P1 (with S-03).

## E-04 — Numeric stop reasons are not resources

`Halt::Budget` currently absorbs `EvaluationLimit`,
`GoalNotReached`, and `NotConverged` (`numeric/integrate.cpp:747`,
comment admits it). Split into distinct `Halt` values (they are
already distinct concepts in the comment) and map only the
budget one to `BudgetExhausted`. Also add `ProofOrigin::NumericConvergence`
(append-only) so numeric convergence is not reported as
`VerificationBySubstitution` — numeric proof is error-bounded,
not exact. **Effort/priority:** M / P1.

## E-05 — `NotSupported` defaults

Result structs defaulting `failure` to `NotSupported`
(`eigen.hpp:31`, `series.hpp:136,190`, `numeric.hpp:36,81`)
make a default-constructed result indistinguishable from a
genuine "not implemented" refusal. After E-01, defaults should be
`NotProven` (nothing was proven yet) or `Incomplete` (nothing was
published yet), with `NotSupported` reserved for faces that
declare non-support. **Effort/priority:** S / P1 (per struct).

## Impact / alternatives summary

| Proposal | Priority | Effort | Risk |
|---|---|---|---|
| E-01 split `ResourceLimit` | P1 | L | Low if `ResourceLimit` kept as legacy; goldens unaffected |
| E-02 typed refusal enums | P1 | S/M | Low; additive |
| E-03 `AttemptResult` | P1 | M | Medium; internal only |
| E-04 numeric `Halt` split | P1 | M | Low |
| E-05 `NotSupported` defaults | P1 | S | Low; per-struct |

**What static analysis cannot catch:** `FailureKind::ResourceLimit`
is a perfectly legal assignment everywhere — the compiler cannot
know that a failed residual check is not a budget event. Only a
type that *requires* a gate (T-06) or a kind that *cannot* be
used for proof failures (E-01, enforced by convention + review,
not by the type system) prevents the confusion. E-01 is therefore
a *discipline* proposal with a type *vocabulary*, not a
compile-time guarantee — the honest version of the guarantee is
T-06's `GateReport`, which makes "not proven" a field, not a
kind guess.
