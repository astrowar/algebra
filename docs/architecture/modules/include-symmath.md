# Module: `include/symmath/` (95 files, 13825 LOC — see tracker for exact per-file LOC)

Public headers only. The code is declarations; the architectural
defects here are *shapes* — result structs that carry `failure` +
loose bools, defaults that lie, and enums that must be edited in N
places.

## (a) Data model (header shapes)

| Shape | Where | Defect |
|---|---|---|
| Result struct with `FailureKind failure` + `bool` flags | `solver/solve.hpp` (`SolutionSet`, `ReductionResult`), `solver/ode_exact.hpp` (`SymbolicOdeResult`, `SymbolicIvResult`), `calculus/series.hpp`, `calculus/limit.hpp`, `linalg/eigen.hpp`, `numeric/result.hpp` | bool flags (`residual_verified`, `determined`, `implicit_form`) do not say which gate produced them. **T-05/T-06.** |
| `failure` default `NotSupported` | `linalg/eigen.hpp:31`, `numeric/*`, `solver/numeric.hpp:36,81`, `calculus/series.hpp:136,190` | "Not implemented" is the *zero value* of a result — a default-constructed result looks like a refusal, which is honest, but it also means "not proven" and "not tried" wear the same default. Distinguish via **E-01** (`NotProven` vs `NotSupported`). |
| `ok` + `reason` enum | `solver/ode_exact.hpp:144` (`OdeClassificationResult`) | Good pattern — `reason` is typed and `ok` is derived in spirit. Extend this pattern to other faces instead of `const char* reason`. **E-02.** |
| Append-only refusal enums | `solver/solve.hpp:52` (`SolveRefusal`), `calculus/integrate.hpp` (`IntegrationRefusal`), `core/proof_origin.hpp` | The house's best pattern. Every new face should get one; `FailureKind` alone is not enough (**E-01/E-02**). |
| `*_report` out-param provenance | `solver/solve.hpp:255-285` (`SolveProvenance`), `core/failure.hpp:71` (`FrontierReport`) | Good, but the lossy sibling (`solve_values`, `find_instance`) remains the first overload. **T-05.** |
| `Operation` / `OdeClass` / `SpecialFunction` registries | `engine/status.hpp`, `solver/ode_exact.hpp` | Single-source name tables (good). `FnKind` (in `core/expression.hpp`) lacks the same discipline — **T-08**. |

## (b) State

No header-level mutable state. `SYMMATH_API` declarations only.
`identifier_generator.hpp` is explicitly stateless. Good.

## (c) Boundaries

- **Additive-only public headers** (house rule, repeated in
  `failure.hpp` and `proof_origin.hpp` comments). All proposals in
  this analysis respect it: new enums/values append, new structs are
  added beside old ones, migrations move callers in batches.
- `symmath.hpp` (83 LOC umbrella) includes everything — no
  modular inclusion discipline, but that is a build/embedded concern
  (gc-sections), not a type-safety one. The esp32 build uses
  `slim_stubs.cpp` instead.
- **esp32 mirror boundary (separate from host headers).**
  `esp32/repl_cardputer_slim/src/lib/inc/symmath/` duplicates the
  public headers. Measured: of 130 `src/` files that have a mirror,
  only **6 are byte-identical** (`identifier.hpp`,
  `identifier_generator.cpp`, `index.cpp`, `numeric_value.cpp`,
  `proof_origin.cpp`, `traversal.cpp`); 124 differ — and the
  differences are *not* just embedded guards: `esp32`'s
  `solve.cpp` uses a different node API (`NodeType::Symbol`,
  `FnKind::EvEqual`) from the host (`identity_of(AtomicNodeType::Symbol)`,
  `relation_kind_of`), i.e. esp32 is a **divergent fork**, not a
  generated mirror. Any type introduced in host headers (T-01…T-12)
  must be decided for esp32 *explicitly* (port, stub, or feature-flag)
  or the fork silently drifts further. See **S-05**. Do not
  hand-sync files; generate or conformance-test (see TEST_STRATEGY).

## (d) Proof / validation contracts

- `ProofOrigin` (7 values, default `Unverified`) is the vocabulary;
  `residual_verified` bools are the de-facto channel. Headers should
  move from bool to `GateReport` (T-06) — this is the header-level
  change that makes all other modules' proof handling uniform.
- `series.hpp:136` comment: "`FailureKind::NotSupported` — motivo
  nominal da recusa/ausência" — the header itself acknowledges the
  kind is nominal, not diagnostic. E-01 fixes the vocabulary.

## (e) Testability

- Headers are testable via the `contract_*` test binaries
  (`tests/`). Every proposed header type should ship with a
  contract test asserting the invariant (e.g. `RootSet` cannot
  construct with `multiplicity == 0`; `VerifiedFamily` cannot
  construct without a `GateReport`).
- The `FnKind` registry `static_assert` (T-08) is a compile-time
  test that runs on every build — the cheapest gate in this set.

## Per-file findings (by sub-directory)

| Sub-directory | Files | Finding | Proposal |
|---|---|---|---|
| `core/` (44) | `expression.hpp` (1441), `failure.hpp`, `failure_matrix.hpp`, `proof_origin.hpp`, `error.hpp`, `trap.hpp`, `node/*`, `assumptions.hpp`, `equivalence.hpp`, `serialization.hpp`, `interval.hpp` | see `core.md` | E-01, T-08, T-06, T-10 |
| `solver/` (7) | `solve.hpp` (exemplar `SolveRefusal`/`SolveProvenance`), `ode_exact.hpp` (best `OdeClassificationResult`), `ode_families.hpp`, `algebraic.hpp`, `numeric.hpp`, `recurrence.hpp`, `root_isolation.hpp` | `SymbolicOdeResult` bool proof; `NotSupported` defaults | T-05, T-06, E-01 |
| `calculus/` (8) | `integrate.hpp` (exemplar), `series.hpp`, `limit.hpp`, `differentiate.hpp`, `rational_shape.hpp`, `continuity.hpp`, `sum_product.hpp`, `vector_ops.hpp` | `IntegrationResult` is the template; others lag | T-05, T-06, E-01 |
| `algebra/` (10) | `parity.hpp` (`verified` bool), `factor.hpp`, `simplify.hpp`, `expand.hpp`, `polynomial.hpp`, `rational.hpp`, `groebner.hpp`, `complex.hpp`, `structural.hpp`, `trigonometric.hpp` | proof bools; no gate report | T-06, C-03 |
| `engine/` (7) | `status.hpp` (exemplar registry), `rules.hpp`, `patterns.hpp`, `composition.hpp`, `limits.hpp`, `definitions.hpp`, `traversal.hpp` | two-field success tests | T-06, T-12 |
| `linalg/` (5) | `eigen.hpp`, `solve.hpp`, `matrix.hpp`, `linear_programming.hpp`, `vector_geometry.hpp` | `NotSupported` default; `ProofOrigin` asserted, not gate-derived | T-06, E-01 |
| `numeric/` (9) | `result.hpp`, `value.hpp`, `integrate.hpp`, `ode.hpp`, `ode_advanced.hpp`, `roots.hpp`, `sum.hpp`, `optimize.hpp`, `transcendent.hpp` | three-field success; `NotSupported` defaults | T-06, E-01 |
| `inequalities/` (4) | `analysis.hpp` (`Sign` good), `inequality.hpp`, `inequality_solve.hpp`, `transformations.hpp` | `resolved()` hides completeness; `reason` string | T-06, E-02 |
| `symmath.hpp` (1) | umbrella | no modular discipline (build concern only) | — |

## Before / after (headers)

```cpp
// BEFORE — include/symmath/solver/ode_exact.hpp:164-176
struct SymbolicOdeResult {
  Expression family;
  bool implicit_form = false;
  std::vector<Identifier> constants;
  bool residual_verified = false;          // which gates? unknown
  ProofOrigin origin = ProofOrigin::Unverified;
};
// AFTER — T-05 / T-06 (sketch, additive)
struct SymbolicOdeResult {
  Expression family;
  ...
  GateReport proof;                        // residual, basis_count, domain — each named
  ProofOrigin origin = ProofOrigin::Unverified;  // derived from proof, not asserted
};
```

**Impacts.** Header changes are additive-only and therefore safe
when sequenced: add `GateReport`/`PublishResult`/`RootSet` types
first, migrate one result struct at a time, keep old fields until
all callers move. **Alternatives:** change `FailureKind` in place
(renumber) — rejected: breaks published literals (DEC-35); change
`SolutionSet` shape — rejected: pinned by goldens; introduce a
parallel "v2" API — rejected: two truths, the exact defect this
analysis exists to remove. **Effort/priority:** T-08 `S`/`P0`;
T-06 `M`/`P1`; E-01 `L`/`P1`; S-05 `L`/`P2` (esp32 decision needed).
