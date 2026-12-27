# Module: `src/calculus/` (23 files, 18,720 LOC)

## Scope and method

This document covers **only** `src/calculus/` (inventory from
`find src/calculus -type f | sort`; all 23 files read completely, in
chunks for files over 200 lines). It does not cover
`include/symmath/calculus/` headers except where a `src/` file's
boundary is defined by them, and it edits no other
`docs/architecture/` file.

Existing proposal IDs are reused where they apply:
`T-01`–`T-12`, `S-01`–`S-05`, `C-01`–`C-04`, `P-01`–`P-03` from
`TYPES_AND_STATES.md`; `E-01`–`E-05` from `ERROR_TAXONOMY.md`;
`X-01`–`X-05` from `TEST_STRATEGY.md`. Three genuinely new
proposals are registered below (§ New proposals) and in
`docs/architecture/trackers/src-calculus.md`: **T-13**, **S-06**,
**X-06**. No other new IDs are invented in this document.

Cross-cutting findings (evidence per file below): (1) the public
faces are inconsistent — `integrate()` is the exemplar
(`IntegrationResult` + `IntegrationRefusal` + `ProofOrigin`, e.g.
`integrate.cpp:3418`), while `differentiate` returns
`Error{FailureKind, const char*}` (`differentiate.cpp:190`),
`limit`/`series`/`sum_product` return result structs whose
`failure` defaults or is set to `NotSupported` for "not proven"
(`series.cpp:688`, `sum_product.cpp:82`, `limit.cpp:250`), and
`diff_detail`/`integ_*` internals are `std::optional<Expression>`
or `bool` everywhere, so callers invent the failure kind;
(2) `FailureKind::ResourceLimit` and `NotSupported` are used for
budget, not-proven, and incomplete cases interchangeably
(`series.cpp:664` vs `series.cpp:688`, `sum_product.cpp:106` —
E-01/E-05); (3) canonical identity is recomputed per file —
`format()` as sort key (`calc_detail.cpp:237`), `format(atom)` as
map key (`integ_closure.cpp:118`), `std::map`/`flat_ordered_map`
keyed by strings vs `CanonPoly`/`AtomId` elsewhere (C-01/T-03);
(4) proof is a `bool` at the oracle boundary
(`calc_detail::confirms_antiderivative`, `calc_detail.cpp:244`)
and at publish gates (`limit_detail.cpp:1346` `publishable_value`,
`integrate.cpp:3099` `verified_primitive`) — T-06/P-01;
(5) caps are local literals with no common type
(`kOrbitCap=8` `integ_closure.cpp:30`, `kMaxDepth=16`
`integrate.cpp:81`, `kMaxOrder=64` `series.cpp:42`,
`kDirectRangeCap=64` `sum_product.cpp:12`, `CanonBudget{4096}`
vs `{1024}` vs `{65536}` — T-12/E-01).

## New proposals registered by this module

### T-13 — `PathScopedTrail` (integration recursion trail, CanonicalKey-backed)

`calc_integ::IntegrationTrail` is `std::vector<Expression>` with a
linear `expr_equal` scan (`integ_detail.hpp:30`,
`integ_detail.cpp:on_trail`), copied by value on every recursive
call (`integrate.cpp:1669,1676,1757`). Path-scoping is
hand-maintained at each `row_*` call site. Before:
`if (calc_integ::on_trail(trail, e)) return std::nullopt;`
(`integrate.cpp:1659`). After (sketch): an RAII `TrailGuard`
pushes a `CanonicalKey` (T-03) on entry and pops on destruction;
`on_trail` becomes a membership query, and depth/budget (T-12)
live in the same scope. Short-term: no behaviour change; the
existing `row_parts` cycle tests pin the same refusals.
Long-term: "visited" is a type invariant, not a copied vector
that can be forgotten. Alternatives: keep vector + document
(disproved by the `arcsin(x)·cosh(x)` spin the comments at
`integrate.cpp:1665` record); global visited set (rejected:
crosses independent calls, T-07 lifetime class). Risk: medium —
key canonicalisation cost on hot rows. **P1 / M.** See also T-03,
T-07, S-03, E-03.

### S-06 — Definite-integration gate pipeline as an explicit state machine

`integrate_definite` (`integrate.cpp:4719`) is an ordered chain
of `if (const auto … = …)` calls with a `bool& inconclusive`
out-parameter (`pole_gate_publication`, `integrate.cpp:4087`,
`4780-4792`). Before: `if (const auto published =
pole_gate_publication(..., algebraic_inconclusive, ...)) return
*published;` then `if (algebraic_inconclusive) return missing(...)`.
After (sketch): `enum class DefiniteGate { NamedTheorems,
Symmetry, HalfLines, SymBound, FTCParametric, PoleGate, AbsSplit,
Primitive, FTC };` each gate returns a `GateOutcome { Status,
IntegrationResult value, FailureKind }`; `PoleGate` returns
`Clear | ProvenPole | Inconclusive` — no out-param. Short-term:
mechanical extraction, gate order preserved byte-for-byte.
Long-term: "why did this stop?" is the gate, not a bool threaded
through two call sites. Alternatives: keep chain + comment (the
current state, which hid the DEC-FUT-01 reordering bug at
`integrate.cpp:4490`); generic S-02 pipeline without the
calculus-specific states (rejected: the states *are* the
soundness order). Risk: medium (gate order is load-bearing).
**P1 / L.** See also S-02, T-06, E-02.

### X-06 — Calculus pole / oracle property matrix

`X-01`/`X-02` cover pure kernels and a solver/ODE matrix, but no
generated property ties the derivation oracle to the pole gates.
Before: pole behaviour is pinned by named examples
(`shc248_*`, `calculus_pole_audit_test`). After (sketch): a
seeded generator over {rational, irrational, transcendental
lattice} × {interior, edge, exterior} × {odd, even, fractional
order} × {removable, genuine} asserting
`differentiate∘integrate` identity where `Closed`, `Divergent`
only on proven poles, and `NotSupported` (E-01 kinds) otherwise.
Short-term: a table test from the existing harness, no new
dependency. Long-term: the `x²/x` removable-pole and
`(r-1)²`-style multiplicity classes become properties.
Alternatives: more named examples (rejected: that is the current
state and each fix added one). Risk: low. **P1 / M.** See also
X-01, X-02, T-06, P-01.

---

## Per-file sections

### 1. `src/calculus/calc_detail.hpp` — 101 LOC

**What it does.** Private header for the calculus-integral-series
helpers shared by `integrate.cpp` and `series.cpp`: exact folding
is delegated to `algebra/arith_fold`, while this header declares
`band_declared`, the duplicate-invalid-log scan, the
proof-only `combine_same_base_powers`, `confirms_antiderivative`,
`affine_shape`, `proportional_scale`, and `is_closed_form`
(`calc_detail.hpp:34-99`). Every signature is
`Expression → bool / optional<…>`, with no result type carrying a
reason.

**Concerns.** (a) `confirms_antiderivative` returns `bool`
(`calc_detail.hpp:66`): the caller (`integrate.cpp:3099`)
cannot tell which of the five proof legs failed, and
`IntegrationResult.origin` is then asserted, not derived (T-06,
P-01). (b) `affine_shape` returns `std::optional<AffineShape>`
(`calc_detail.hpp:78`): "not affine" (degree ≥ 2) and "atom
stranger" and "budget exhausted" collapse into one `nullopt`
that `row_power` and `row_atan_*` must re-interpret (E-03).
(c) `count_literal_invalid_log_nodes` returns a bare count
(`calc_detail.hpp:52`); the ≥ 2 threshold lives separately in
three callers (`integrate.cpp:289`, `limit.cpp:204`,
`series.cpp:440` — ROM-08), so the predicate and the policy can
drift (E-02).

**Proposal T-06 + E-03 (P1 / M).** Before:
```cpp
// calc_detail.hpp:66
bool confirms_antiderivative(const Expression& integrand, const Expression& primitive,
                             const Expression& var);
```
After (sketch): `VerificationReport confirms_antiderivative(...)`
with `GateResult` per leg (`ExprEqual`, `Equivalent`,
`CanonRat`, `Radical`, `PowerBasis`) and
`bool all_proven() const` derived; `affine_shape` returns
`AttemptResult<AffineShape>` (E-03) carrying the failure kind.
Short-term: additive; `integrate.cpp:3099` migrates first, other
callers keep the `bool` via a `proves()` projection.
Long-term: "unverified" becomes a report, not a guess (P-01).
Alternatives: keep `bool` + debug string (rejected: string
drift, E-02). Risk: low — pure refactor of one oracle.

### 2. `src/calculus/calc_detail.cpp` — 397 LOC

**What it does.** Implements the `calc_detail` helpers:
`band_declared` by `expr_equal` scanning of `Assumptions`
(`calc_detail.cpp:34`), the proof-only power combiner
(`combine_same_base_powers`), the five-leg oracle
(`confirms_antiderivative`, `:244`), `affine_shape` over
`canon_polynomial` (`:270`), `pow_domain_real` /
`closed_form_node` (`:295-348`), the shared log scan (`:354`),
and `proportional_scale` over `canon_rational_form` (`:370`).

**Concerns.** (a) `sort_add_children` sorts by `format(a) <
format(b)` (`calc_detail.cpp:237`): presentation string as
canonical key — C-01/T-03, and it is applied to *both* sides of
the oracle (`:256-257`), so a formatting change silently
changes provability. (b) The oracle is a `bool` short-circuit
chain (`:258-268`): first `expr_equal`, then `equivalent`, then
`canon_rat_functions_equal`, then radical, then power-basis —
which leg proved it is unrecorded (T-06). (c)
`pow_domain_real` (`:295`) re-implements the `0^k` matrix that
`limit_detail.cpp:122` and `integrate.cpp:247`-family guards
also re-implement (T-09). (d) `CanonBudget{512}` / `{4096}`
literals (`:270, 260`) with no named policy (T-12).

**Proposal C-01/T-03 + T-06 + T-09 (P1 / M; C-01 portion S).**
Before:
```cpp
// calc_detail.cpp:236-239
return format(a) < format(b);
```
After (sketch): `return canonical_key(a) < canonical_key(b);`
(`CanonicalKey` built once per oracle call, T-03); oracle
returns the `VerificationReport` from §1; `pow_domain_real`
becomes `classify_power(base, exponent)` (T-09) shared with
`limit_detail` and `integrate`. Short-term: key change is
regression-only (the sort is proof-side); `PowerClass` is a
table test (X-01). Long-term: one identity, one `0^k` decision.
Alternatives: keep `format` sort + comment (rejected as end
state, C-01). Risk: low for the sort, medium for the report
migration. **P1 / M** (sort alone **P1 / S**).

### 3. `src/calculus/continuity.cpp` — 111 LOC

**What it does.** Classifies continuity at a point: it calls
`limit()` from both sides, evaluates `f(a)` via
`substitute` + `n_evaluate`, and reduces the three measurements
to `ContinuityClass` via `classify_from_sides`
(`continuity.cpp:50, 78`); `continuity_class_name` is the sole
literal table (`:42`).

**Concerns.** (a) `classify_from_sides` takes three
`Expression`s and returns a bare enum (`:50`): a null side,
a `±∞` side, and a `Jump` are distinguishable only by reading
the body; the caller cannot ask *which* side was unmeasured
(T-05/T-06). (b) `report.failure` is copied from
`report.from_below.failure` / `from_above.failure`
(`:92-98`) — a `LimitResult` failure is propagated without a
gate report, and `report.reason` is a `const char*`
(`:85`) — E-02. (c) `ContinuityClass::Oscillatory` is
declared but never emitted (`:42` comment), while
`limit()` can return `Bounded` — the two vocabularies are not
unified (T-05).

**Proposal T-05/T-06 + E-02 (P1 / M).** Before:
```cpp
// continuity.cpp:50
ContinuityClass classify_from_sides(const Expression& from_below_value,
                                    const Expression& from_above_value,
                                    const Expression& value_at_point);
```
After (sketch): `PublishResult<ContinuityClass>` carrying a
`GateReport` with `BelowMeasured`, `AboveMeasured`,
`SideAgreement`, `ValueAtPoint` gates; `reason` becomes a typed
`ContinuityRefusal` enum with one literal in
`continuity_refusal_name()`. Short-term: additive wrapper over
the existing logic. Long-term: "undetermined because side
missing" is queryable. Alternatives: keep enum + comment
(rejected: the missing-side case is the common path).
Risk: low. **P1 / M.**

### 4. `src/calculus/diff_detail.hpp` — 35 LOC

**What it does.** Private header for the real-derivative kernel:
`diff_core(expression, variable, assumptions) →
std::optional<Expression>` (`diff_detail.hpp:22`) and the
diagnostic `classify_component_block` (`:33`). The header
states that `nullopt` means "outside the rules", never a guess.

**Concerns.** (a) `diff_core`'s `nullopt` conflates
"no rule", "sign hypothesis undeclared", and "integer overflow"
(e.g. `k+1` at `diff_detail.cpp:438`) — the public face must
invent `NotSupported` / `InvalidArgument` (E-02/E-03).
(b) `classify_component_block` takes only
`(expression, variable)` (`:33`) and drops `Assumptions`
("vazias nas portas multivariadas", header comment): the
`SignHypothesisUndeclared` diagnosis is then computed against
empty hypotheses, so `vector_ops` reports a missing-hypothesis
cause for expressions that would derive under the caller's
assumptions (T-06). (c) No `GateReport` type is declared here
at all — the diagnostic enum is the only typed channel.

**Proposal E-03 + T-06 (P1 / S).** Before:
```cpp
// diff_detail.hpp:33
ComponentBlockCause classify_component_block(const Expression& expression,
                                             const Expression& variable);
```
After (sketch): add `const Assumptions& assumptions` (default
`Assumptions{}` at the boundary) and return a `GateReport`
whose first failing gate carries `ComponentBlockCause` plus
`FailureKind`. Short-term: one signature change, `vector_ops`
passes its assumptions. Long-term: diagnosis and derivation
share one hypothesis input. Alternatives: keep two-arg form +
document (rejected: the empty-hypothesis diagnosis is a real
defect, not a convention). Risk: low. **P1 / S.**

### 5. `src/calculus/diff_detail.cpp` — 747 LOC

**What it does.** The formal-derivation kernel: `tidy`,
`diff_sum`, `diff_product`, `diff_power` (rational and
logarithmic forms), `diff_abs` under declared hypotheses,
`catalog_derivative` driven by `internal::fn_catalog`
(`diff_detail.cpp:401-470`), `diff_fn` (FTC/Leibniz,
`ZetaDeriv`, abstract functions), `diff_derivative_atom`, the
public `diff_core` dispatch (`:560`), and the pre-order
diagnostic mirror `classify_node` (`:626`).

**Concerns.** (a) `diff_core` returns `std::optional` only
(`:560`); every `nullopt` from `diff_sum`/`diff_product`/
`diff_power` loses *why* (E-03). (b) `classify_node`
(`:626`) is a second, hand-maintained dispatch that mirrors
`diff_core` ("espelho DIAGNÓSTICO", `:620` comment): the
`rational_slope_of` reuse at `:637` is the only shared piece,
so the two dispatches can drift — the same defect class as the
`format()` key duplication. (c) `diff_abs` returns `nullopt`
without distinguishing "no hypothesis" from "shape not
`q·x`" (`:285-298`) — the `SignHypothesisUndeclared` cause is
reconstructed later by `classify_node` (T-06). (d)
`catalog_derivative`'s `switch` returns `nullopt` for
`DerivShape::None` (`:470`), indistinguishable from a failed
chain rule (E-03).

**Proposal T-06/E-03 (P1 / M).** Before:
```cpp
// diff_detail.cpp:176
std::optional<Expression> diff_power(const Expression& base, const Expression& exponent,
                                     const Ctx& ctx);
```
After (sketch): internal helpers return
`AttemptResult<Expression>` (gate: `RuleExists` /
`SignHypothesis` / `Overflow`); `diff_core` folds attempts
into one `GateReport`; `classify_component_block` is deleted
in favour of reading the report (one dispatch, not two).
Short-term: wrap existing `nullopt` returns, no behaviour
change. Long-term: derivation failures are typed at the point
of failure. Alternatives: keep dual dispatch + tests (rejected:
drift is the defect). Risk: medium (hot path, many call
sites). **P1 / M.**

### 6. `src/calculus/differentiate.cpp` — 383 LOC

**What it does.** Public `differentiate` faces: scalar,
order-`n`, mixed `DiffVar`, user-rewrite, and the
`Result<Expression>` overloads; `apply_order` iterates
`diff_core` with an `expand()` normalisation past 32 nodes
(`differentiate.cpp:48`); `derivative_gap_reason` /
`differentiate_with_reason` provide the named-gap channel, and
`derive_vector` reports per-component blocks (`:370`).

**Concerns.** (a) `Result<Expression> differentiate(..., order)`
returns `Error{FailureKind::NotSupported, "differentiate: fora
das regras de derivação"}` (`:190`) — a free-text reason where
`integrate` uses the typed `IntegrationRefusal` (E-02). The
`const char*` is the only diagnostic and is not a stable
literal table. (b) `try_derivative_orders` /
`try_mixed_partial` take `FailureKind&` out-parameters
(`:285, 330`) — a caller must invent the kind from a `bool`
return, the exact pattern E-03 forbids. (c)
`derivative_gap_reason` returns `std::optional<const char*>`
(`:120`): the gap channel is a string, parallel to
`ComponentBlockCause` — two vocabularies for "why not
differentiable". (d) `apply_order` normalises at
`count_nodes(*next) > 32` (`:60`): a magic threshold with no
named budget (T-12).

**Proposal E-02 + E-03 (P1 / M).** Before:
```cpp
// differentiate.cpp:190
return Error{FailureKind::NotSupported, "differentiate: fora das regras de derivação"};
```
After (sketch): `enum class DifferentiateRefusal { OutsideRules,
FractionalOrder, NegativeOrder, ChainUndetermined, SignHypothesisUndeclared };`
with one `differentiate_refusal_name()` table; `Result`
carries the refusal, and `try_*` readers return
`AttemptResult<std::vector<…>>`. Short-term: additive enum +
one call-site migration. Long-term: derivative refusals are
queryable like integration refusals. Alternatives: keep
strings + tests (rejected: E-02). Risk: low. **P1 / M.**

### 7. `src/calculus/integ_closure.hpp` — 30 LOC

**What it does.** Declares the orbit-closure antiderivative:
`closure_antiderivative(integrand, var) →
std::optional<Expression>` (`integ_closure.hpp:22`), documented
as pure and deterministic, with `nullopt` when the orbit does
not close within `kOrbitCap`.

**Concerns.** (a) The only failure channel is `nullopt`
(`:22`): "orbit did not close", "system inconsistent", and
"derivative undecidable" are indistinguishable to
`integrate_mul_row` (`integrate.cpp:2593`), which then tries
the next row without a record (E-03/S-03). (b) No budget or
strategy identity is exposed — `kOrbitCap` is private to the
`.cpp`, so a caller cannot report "budget exhausted" vs
"family mismatch" (T-12/E-01).

**Proposal E-03 + S-03 (P1 / S).** Before:
```cpp
// integ_closure.hpp:22
std::optional<Expression> closure_antiderivative(const Expression& integrand,
                                                 const Expression& var);
```
After (sketch): return `AttemptResult<Expression>` with
`strategy = "orbit_closure"` and gates
`TranscendentalFamily`, `OrbitClosed`, `SystemConsistent`;
`integrate_mul_row` records the attempt in the S-03 chain.
Short-term: one caller migration. Long-term: strategy
attempts are inspectable. Alternatives: keep `nullopt` +
`TRACE_STEP` (rejected: trace is build-gated, not a result).
Risk: low. **P1 / S.**

### 8. `src/calculus/integ_closure.cpp` — 283 LOC

**What it does.** Builds a finite orbit under differentiation:
`coordinates_of` decomposes terms into `Coord` (a
`flat_ordered_map<std::string, Rational>`, `:28`),
`express_in` solves the exact Gauss system via
`rat_gauss_solve`, `build_closure` iterates to the first linear
dependence (`:186`), and `indeterminate_coeffs` solves for the
primitive as a combination of orbit elements.

**Concerns.** (a) `coordinates_of` keys atoms by
`format(atom)` (`:118`) — the same presentation-as-identity
defect as `calc_detail.cpp:237`, and `Coord` is a second
canonical-key implementation beside `CanonPoly` (C-01/T-03).
(b) `kOrbitCap = 8` and `kElementNodeCap = 300` (`:30-31`)
are local literals; exhaustion returns bare `nullopt`
(`:194, 199`) — E-01/T-12. (c) `indeterminate_coeffs` has a
special-case zero-solution branch (`:240-250`) that returns
`nullopt` for a degenerate orbit: a proof-relevant decision
hidden in a `bool`/`nullopt` (T-06). (d) `split_term` drops
all but the first rational factor (`:90`) — a silent shape
assumption that `coordinates_of` relies on.

**Proposal C-01/T-03 + T-12 + T-06 (P1 / M).** Before:
```cpp
// integ_closure.cpp:118
const std::string key = format(atom);
```
After (sketch): `Coord` keyed by `CanonicalKey`/`AtomId`
(T-03), built once per orbit; `build_closure` returns
`AttemptResult<OrbitClosure>` carrying `BudgetExhausted`
(E-01) vs `OrbitNotClosed`; caps move to a named
`ResourceBudget` (T-12). Short-term: key change is
regression-only (orbit tests pin the same primitives).
Long-term: one identity, typed budgets. Alternatives: keep
`format` keys (rejected: C-01). Risk: medium (Gauss input
ordering must stay deterministic). **P1 / M.**

### 9. `src/calculus/integ_detail.hpp` — 365 LOC

**What it does.** Private header for L7/L8/L9 planning:
`split_improper`, `plan_proper_rational`, `quadratic_antiderivative`,
`liate_rank`, pole-condition and PV contracts
(`has_interior_pole`, `ray_pole_status`, `audit_poles`,
`pv_definite_route`, `deflate_rational_roots`,
`transcendental_pole_verdict` / `_parity`), and the parametric
`ExprPoly` layer (`integ_detail.hpp:1-365`).

**Concerns.** (a) `ProperPlan` carries both `bool quadratic`
and `std::vector<QuadraticPiece> quad_pieces` (`:100`): two
sources of truth for "there is a quadratic tail" (T-10/T-05).
(b) `liate_rank` returns `std::optional<int>` (`:135`): the
`PartsRank` enum exists but the boundary is a bare `int`, so
`pick_liate` must re-check `*rank == Radicate`
(`integrate.cpp:1635`) — an untyped rank (T-10). (c)
`PvRouteOutcome` has only `verdict` + `value` (`:280`): no
gate record for which piece diverged (T-06). (d)
`RationalRootDeflation.budget_hit` is a `bool` (`:330`) that
conflates "probe budget cut" with "no root found" for the
consumer in `deflate_rational_roots`'s caller (E-01).
(e) `has_interior_pole` returns `bool` (`:125`) while
`ray_pole_status` returns a typed enum — two shapes for the
same question (E-03).

**Proposal T-10 + T-06 + E-01 (P1 / M).** Before:
```cpp
// integ_detail.hpp:100
struct ProperPlan {
  std::vector<Expression> terms;
  bool quadratic = false;             // há ≥1 termo quadrático pendente
  std::vector<QuadraticPiece> quad_pieces;
```
After (sketch): drop `quadratic` (derived: `!quad_pieces.empty()`);
`liate_rank` returns `std::optional<PartsRank>`; `PvRouteOutcome`
gains a `GateReport`; `budget_hit` becomes
`FailureKind::BudgetExhausted | None`. Short-term: header-only
changes, one migration each. Long-term: no parallel flags.
Alternatives: keep flags + comments (rejected: the
`quadratic` flag is exactly the drift T-05 warns about).
Risk: low. **P1 / M.**

### 10. `src/calculus/integ_detail.cpp` — 2,561 LOC

**What it does.** The planning engine: `normalize_pair` /
`split_improper` over `CanonPoly`; rational-root probing
(`next_rational_root`, `:162`) and `cover_up` for partial
fractions; INT-02 multi-quadratic tails, square-quadratic and
generic-quartic pieces with local identity proofs
(`prove_multi_identity`, `:461`); `liate_rank`; pole
conditions (`collect_poles`, `:1150`); the PV route
(`pv_term_contribution`, `:2050`); the parametric
`ExprPoly` arithmetic (`read_poly`, `:1250`); and the
transcendental pole mesh with exact π enclosure
(`kPiLo`/`kPiHi`, `:2450`).

**Concerns.** (a) Almost every function returns
`std::optional`/`nullopt` (`:105, 292, 417, 445, 619…`): a
failed `plan_proper_rational` cannot say whether the
factorisation, the cover-up, or the quadratic proof failed
(E-03/S-03). (b) `RootProbe.probe_budget_hit` (`:162`) and
`deflate_rational_roots`'s `budget_hit` conflate budget
exhaustion with "no root" — E-01. (c) `kMaxRootProbes = 1024`,
`kMaxPoleConditions = 16`, `kCanonBudget = 4096` (`:40-42`)
are local literals; `generic_quartic_pieces` reuses
`kMaxRootProbes` for a different budget kind (T-12).
(d) `collect_poles`/`node_has_interior_pole`/`audit_poles`
are three parallel tree walks with overlapping pole criteria
(C-01 duplication risk; mitigated by shared
`all_rational_roots` but not unified). (e) `pv_definite_route`
returns `PvRouteOutcome` with only `verdict`+`value` — the
per-piece verdicts (`:2050`) are discarded (T-06).
(f) `solve_linear_exact` returns `nullopt` for `rank < cols`
(`:619`): underdetermined vs inconsistent is not
distinguished (E-03).

**Proposal E-03 + T-06 + T-12 (P1 / L).** Before:
```cpp
// integ_detail.cpp:162
RootProbe next_rational_root(const DensePoly& poly) {
  ...
  if (++probes > kMaxRootProbes) return RootProbe{std::nullopt, true};
```
After (sketch): planning functions return
`AttemptResult<…>` with strategy + gate (`Factorisation`,
`CoverUp`, `QuadraticProof`, `Budget`); `RootProbe` carries
`FailureKind::BudgetExhausted`; caps become named
`ResourceBudget` fields. Short-term: wrap the L9/L8 entry
points first (`plan_proper_rational`, `split_improper`).
Long-term: "why did partial fractions stop?" is a report.
Alternatives: keep `nullopt` + `TRACE_STEP` (rejected: trace
is build-gated). Risk: high — this is the largest detail
file; migrate per family. **P1 / L.**

### 11. `src/calculus/integ_radical.hpp` — 36 LOC

**What it does.** Declares `radical_forms_equal(left, right,
var, CanonBudget&) → bool` (`integ_radical.hpp:28`), the
proof that two sides agree in
`Q(atoms)[S]/(S^q − b)` for the single radical family
`pow(b, p/q)`.

**Concerns.** (a) `bool` return (`:28`): `confirms_antiderivative`
cannot distinguish "two families", "q > 6", "budget
exhausted", and "collision with `_radical_S`" — all are
`false` (T-06). (b) The `CanonBudget&` is mutated by
reference and shared with the caller (`calc_detail.cpp:267`):
budget lifetime is caller-managed, not scoped (T-07/T-12).
(c) `var` is documented as unused (`:35`) yet required by
signature — a dead parameter that forces every caller to
pass a variable it does not need (boundary noise).

**Proposal T-06 (P1 / S).** Before:
```cpp
// integ_radical.hpp:28
bool radical_forms_equal(const Expression& left, const Expression& right,
                         const Expression& var, CanonBudget& budget);
```
After (sketch): return `GateResult { bool proven; FailureKind
kind; }` (or `AttemptResult<bool>`); take `CanonBudget` by
value (scoped copy) and drop `var`. Short-term: one caller
(`calc_detail.cpp:267`) migrates. Long-term: proof failure
reasons are queryable. Alternatives: keep `bool` + comment
(rejected: the `q > 6` vs collision distinction is exactly
what debugging needs). Risk: low. **P1 / S.**

### 12. `src/calculus/integ_radical.cpp` — 388 LOC

**What it does.** Proves radical identities exactly: collects
the single family (`collect_family`), computes the lcm of
denominators with cap `kMaxDenominator = 6`, substitutes
`S^{p·q/q_i}`, cross-multiplies rational forms, reduces
modulo `S^q = b` (`reduce_mod_radical`, `:250`), and absorbs
scaled bases via `proportional_scale` (`absorb_scaled_bases`,
`:330`).

**Concerns.** (a) `radical_forms_equal` is a chain of
`return false` (`:380-395`): "multiple bases", "different
bases", "no radicals", "q < 2", "symbol collision", and
"budget exhausted" are one `false` (T-06/E-03).
(b) `reduce_step` picks the first hot monomial and recurses
by budget (`:220-260`): termination relies on the budget
spend, not a progress invariant — a `CanonBudget` exhaustion
is reported as `false` (E-01). (c) `absorb_scaled_bases`
tries every target base and returns `nullopt` on any
non-squarefree scale (`:330`): the fallback is silent, so the
caller cannot distinguish "no absorption needed" from
"absorption failed" (E-03). (d) `kMaxDenominator = 6`
(`:35`) is a local literal (T-12).

**Proposal T-06 + E-01 (P1 / M).** Before:
```cpp
// integ_radical.cpp:390
if (!collect_family(left, left_base, left_hits)) return false;      // múltiplas bases
if (!collect_family(right, right_base, right_hits)) return false;   // múltiplas bases
if (!left_base && !right_base) return false;                        // nenhum radical
```
After (sketch): return a `RadicalProof` report with gates
`SingleFamily`, `DenominatorWithinCap`, `SymbolFresh`,
`Budget`, `ReducedToZero`; `absorb_scaled_bases` returns
`AttemptResult<…>` distinguishing `NoAbsorptionNeeded` from
`AbsorptionFailed`. Short-term: report only, same `bool`
projection kept. Long-term: proof failures are diagnosable.
Alternatives: keep `bool` chain (rejected: T-06). Risk: low.
**P1 / M.**

### 13. `src/calculus/integ_trigpow.hpp` — 43 LOC

**What it does.** Declares the power-basis normaliser for the
integration oracle: `power_basis_normalize`,
`hyperbolic_definition_pass`, and
`power_basis_equal(left, right, CanonBudget&) → bool`
(`integ_trigpow.hpp:38`), rewriting `sin/cos/sinh/cosh`
powers via Pythagorean identities and odd peeling.

**Concerns.** (a) `power_basis_equal` returns `bool`
(`:38`): the three attempts (pure basis, hyperbolic
definition, mirrored basis — `integ_trigpow.cpp:420`) are
invisible to `confirms_antiderivative` (T-06).
(b) `power_basis_normalize` and `hyperbolic_definition_pass`
both return bare `Expression` with no change/failure signal:
`integ_closure.cpp:160` must guess whether the pass changed
anything (E-03). (c) `CanonBudget&` by reference again —
shared, caller-managed budget lifetime (T-07).

**Proposal T-06 (P1 / S).** Before:
```cpp
// integ_trigpow.hpp:38
bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget);
```
After (sketch): return `GateResult` naming the attempt that
proved it (`PureBasis | HyperbolicDefinition | Mirrored`);
normalisers return `AttemptResult<Expression>` with a
`changed` flag. Short-term: one caller migration
(`calc_detail.cpp:268`). Long-term: oracle leg identity is
recorded. Alternatives: keep `bool` (rejected: T-06).
Risk: low. **P1 / S.**

### 14. `src/calculus/integ_trigpow.cpp` — 441 LOC

**What it does.** Implements the trig/hyperbolic power-basis
rewrites: `pythagorean_node` (`cos²→1−sin²`, `cosh²→1+sinh²`),
`mirrored_pythagorean_node`, `odd_peel_node`, `product_to_sum`,
`hyperbolic_definition_pass`, and the three-attempt
`power_basis_equal` (`:420`).

**Concerns.** (a) The Pythagorean rule is implemented twice:
here and in `internal/trig_identities.cpp` — the header
comment calls it a "GÊMEO CONSCIENTE" (`:40`) but the two
pipelines can still diverge (C-01/C-02 duplication).
(b) `power_basis_equal` tries A (pure), C (mirrored), then B
(hyperbolic definition) — order is load-bearing but only
documented in comments (`:420`); a `bool` return hides which
attempt proved it (T-06). (c) `mirrored_basis_self_rule`
must never run in the same sweep as the original
(`:250` comment) — an invariant enforced only by call-site
discipline (T-07). (d) `hyperbolic_definition_pass` folds
with `expand` on every rebuild (`:340`): no budget is
consulted, unlike the `CanonBudget` the caller passes to
`power_basis_equal` (T-12).

**Proposal C-02 + T-06 (P1 / M).** Before:
```cpp
// integ_trigpow.cpp:420
bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget) {
  if (basis_forms_equal(left, right, budget)) return true;
  { /* mirrored attempt C */ ... }
  return basis_forms_equal(def_left, def_right, budget);
```
After (sketch): extract the shared Pythagorean rule into
`internal/` (C-02) used by both pipelines; return a
`GateResult` naming the attempt; give
`hyperbolic_definition_pass` a `CanonBudget` it actually
spends. Short-term: extract the rule, keep attempt order.
Long-term: one rule, recorded proof. Alternatives: keep twin
implementations + tests (rejected: C-02). Risk: medium
(pins are byte-identical per attempt). **P1 / M.**

### 15. `src/calculus/integrate.cpp` — 5,167 LOC

**What it does.** The integration engine: a table of `row_*`
proposers (constant, sum, power, reciprocal, rational,
parts, composite, reduction, sqrt-quadratic, erf, …) tried
in order by `integrate_node` / `integrate_mul_row` /
`integrate_pow_row` / `integrate_fn_row`, all gated by
`verified_primitive` (`:3099`) which calls
`confirms_antiderivative`; the public `integrate`
(`:3418`) and `integrate_definite` (`:4719`) with named
theorems, half-line, π/e and parametric FTC gates, pole
gates (`pole_gate_publication`, `:4087`), and
`integrate_iterated` (`:5097`).

**Concerns.** (a) Every `row_*` returns
`std::optional<Expression>` (`:321, 363, 386, 1657…`): a
5,167-line cascade where "no shape match", "oracle rejected",
and "depth/budget exhausted" are the same `nullopt` — S-03/E-03.
(b) `IntegrationTrail` is copied by value at every recursive
call and checked by linear `expr_equal` scan (T-13).
(c) `verified_primitive` is a `bool`-style gate
(`:3099-3130`): three fallback legs (original, collapsed,
expanded) hide which proved it; `resolved` then asserts
`ProofOrigin::VerificationBySubstitution` (`:178`) (T-06/P-01).
(d) `integrate_definite`'s gate chain with `bool& inconclusive`
out-param is S-06 (see registry). (e) `kMaxDepth = 16`
(`:81`) is the only recursion budget; `expand_power_of_sum`
has its own `n > 8` cap and `row_gauss_*` an `n > 20` cap
(T-12). (f) `integrate`'s `missing(FailureKind::NotSupported,
why0)` (`:3442`) is the exemplar typed refusal — but
`integrate_definite` still calls `missing(FailureKind::NotSupported)`
with no refusal at `:3512, 3517, 4127, 4426` (E-02
inconsistency within one file). (g) `half_line_via_primitive`
and the `±∞` split duplicate the "primitive first, then
tail" sequence three times (`:4413, 4484, 4490`) (S-06).

**Proposal S-03 + E-03 + T-13 + S-06 + T-06 (P1 / L).**
Before:
```cpp
// integrate.cpp:2586
std::optional<Expression> integrate_mul_row(const Expression& e, ...) {
  if (const auto combined = row_exponent_combine(...)) return combined;
  ...
  if (const auto closure = calc_integ::closure_antiderivative(e, x)) return closure;
  ...
  return row_identity_candidate(...);
}
```
After (sketch): each `row_*` returns
`AttemptResult<Expression>` with strategy id; `integrate_node`
runs an ordered strategy chain (S-03) recording attempts;
`verified_primitive` returns a `VerificationReport` (T-06);
the trail becomes T-13's `TrailGuard`; `integrate_definite`
becomes S-06's state machine. Short-term: record attempts in
the existing `TRACE_STEP` sites, migrate `row_rational` /
`row_parts` first. Long-term: "why did integrate refuse?"
is answerable from the result. Alternatives: keep cascade +
global "last refusal" (rejected: mutable global, T-07 class).
Risk: high — largest file, gate order is load-bearing.
**P1 / L** (strategy-chain record alone **P1 / M**).

### 16. `src/calculus/limit.cpp` — 288 LOC

**What it does.** Public `limit` face: `apply_point`
dispatches to `finite_limit` / `symbolic_finite_limit` /
`infinite_limit`, `from_point` maps `PointResult` to
`LimitResult` and stamps `ProofOrigin::ExactComputation`
(`limit.cpp:56`), `limit_nested` iterates, `limit_vector`
blocks at the first unresolved component (`:267`), and
`limit_multivariate` returns `NotSupported` (`:250`).

**Concerns.** (a) `from_point` asserts `ExactComputation`
from `status == Exists && failure == None` (`:56`) — origin
is derived from a `bool`-like combination, not a proof
report (T-06/P-01). (b) `blocking_kind` invents
`FailureKind::NotSupported` when a component has no failure
(`:129`) — E-03/E-01. (c) `limit_multivariate` returns a
bare `NotSupported` (`:250`) with no typed refusal, unlike
`integrate`'s `IntegrationRefusal` (E-02). (d)
`limit_detail_carries_duplicate_literal_invalid_log`
(`:204`) duplicates the ≥ 2 threshold policy that
`calc_detail` centralises (ROM-08 — threshold still local).

**Proposal T-06 + E-01/E-02 (P1 / M).** Before:
```cpp
// limit.cpp:56
if (result.status == LimitStatus::Exists && result.failure == FailureKind::None)
  result.origin = ProofOrigin::ExactComputation;
```
After (sketch): `from_point` takes the `GateReport` from
`limit_detail` (T-06) and derives origin from it;
`limit_multivariate` returns a typed `LimitRefusal`
(`MultivariateUndecided`); `blocking_kind` propagates the
component's report. Short-term: one migration. Long-term:
origin is derived, not asserted. Alternatives: keep
status-based derivation (rejected: P-01). Risk: low.
**P1 / M.**

### 17. `src/calculus/limit_detail.hpp` — 124 LOC

**What it does.** Private header for the real-limit kernel:
`EvVal`/`EvStatus` exact evaluation, `RatParts`,
`PointResult` (`LimitStatus`, `value`, `FailureKind`,
`used_cancellation`), `finite_limit`, `symbolic_finite_limit`,
`infinite_limit`, `oscillatory` (`limit_detail.hpp:1-124`).

**Concerns.** (a) `PointResult.failure` defaults to
`FailureKind::None` (`:60`) and `status` defaults to
`Unknown` (`:58`): a default-constructed result is
indistinguishable from a genuine "no rule" — E-05.
(b) `finite_limit` / `symbolic_finite_limit` /
`infinite_limit` all return `PointResult` by value with a
`CanonBudget&` mutated by reference — budget lifetime is
caller-managed (T-07/T-12). (c) `used_cancellation` is a
`bool` feeding condition generation (`:62`): the
cancellation *proof* (which factor divided) is not recorded
(T-06). (d) `EvStatus::Indeterminate` vs `Unsupported`
distinction is local to this file; callers must re-derive it.

**Proposal E-05 + T-06 (P1 / S).** Before:
```cpp
// limit_detail.hpp:58
struct PointResult {
  LimitStatus status = LimitStatus::Unknown;
  std::optional<Expression> value;
  FailureKind failure = FailureKind::None;
  bool used_cancellation = false;
```
After (sketch): default `failure` to a not-proven sentinel
(E-05); `PointResult` gains a `GateReport` (route taken:
`Direct | Cancellation | Pole | LeadingTerm | L'Hôpital`);
`CanonBudget` by value. Short-term: header-only + one
migration of `limit.cpp:56`. Long-term: `PointResult` carries
its proof. Alternatives: keep defaults (rejected: E-05).
Risk: low. **P1 / S.**

### 18. `src/calculus/limit_detail.cpp` — 2,810 LOC

**What it does.** The limit engine: exact `eval_at`
(`:159`) over `CanonPoly` (`split_rat`, `:2450`), pole
routing by multiplicity parity (`pole_route`, `:680`),
principal-part squeezes (`squeeze_sin_linear`,
`squeeze_exp_principal`, `difference_of_reciprocals`,
`leading_quotient_limit` with `kMaxSeriesOrder = 8`, `:1188`),
`publishable_value` (`:1346`), `finite_limit` /
`symbolic_finite_limit` / `lhopital_core`, and the
`infinite_limit` tail cascade (`exponential_tail`,
`arctan_tail`, `erf_tail`, `composite_tail`, `:2600`).

**Concerns.** (a) `eval_pow` re-implements the `0^k` matrix
(`:122-135`: `base.is_zero() && power < 0`, fractional
`0^(+)`) — the third copy of T-09's classification.
(b) `publishable_value` is a `bool` gate (`:1346`) deciding
domain safety; `finite_limit` then returns `nullopt` for
symbolic continuity with no reason (T-06 — the
`publish_basis` pattern). (c) `kMaxCancellationRounds = 32`,
`kMaxPoleMultiplicity = 64`, `kMaxSeriesOrder = 8`
(`:572, 573, 1188`) are local literals (T-12).
(d) The tail cascade is ~20 ordered `if (const auto …)` calls
in `infinite_limit` (`:2600`): strategy identity lives only
in comments (S-03). (e) `has_unbounded_factor` /
`oscillatory` are syntactic detectors returning `bool`
(`:709, 2801`): "Bounded" is asserted from a syntactic
pattern, not a bound proof (T-06).

**Proposal T-09 + T-06 + S-03 + T-12 (P1 / L).** Before:
```cpp
// limit_detail.cpp:129
if (base.value.is_zero() && !exponent->is_negative()) return ev_value(Rational(0));
```
After (sketch): `PowerClass pc = classify_power(base, exponent);`
(T-09) shared with `calc_detail`/`integrate`;
`publishable_value` returns a `GateReport`; the tail cascade
becomes a strategy chain (S-03) recording which tail fired;
caps become a `ResourceBudget` (T-12). Short-term: `PowerClass`
table test (X-01) first. Long-term: limit decisions carry
proofs. Alternatives: keep bool gates (rejected: T-06).
Risk: high — largest limit file, many goldens.
**P1 / L** (`PowerClass` alone **P0 / S**).

### 19. `src/calculus/rational_shape.cpp` — 322 LOC

**What it does.** `analyze_rational(numerator, denominator,
variable)` and the single-ratio overload: reduces to lowest
terms by exact gcd, scans rational roots of `q`
(`scan_rational_roots`), classifies holes vs vertical
asymptotes by one-sided `limit()` calls, and decides
horizontal/slant asymptotes by degree (`rational_shape.cpp:163`).

**Concerns.** (a) `RationalShapeReport.origin` is asserted
`ExactComputation` for every `Analyzed` result (`:190`):
the report does not record which steps were proved by exact
arithmetic vs by `limit()` calls — T-06/P-01. (b)
`RealRootCompleteness` is decided by `residual.size()` and
`scan.aborted` (`:230-255`): a `bool`/`size_t` heuristic
stands in for a constructive count — P-02/T-02. (c)
`refused(...)` sets `origin = Unverified` and `failure`
separately (`:160`): the two fields can disagree, and
`NotARationalRatio` is paired with both `InvalidArgument`
and `NotSupported` (`:173, 197`) — E-02. (d) `CanonBudget{65536}`
(`:165`) is a local literal (T-12); the file re-implements
`dense_from_canon` / `expr_from_dense` conversions that
`limit_detail`/`integ_detail` also carry (C-01).

**Proposal T-06 + P-02 (P1 / M).** Before:
```cpp
// rational_shape.cpp:190
const bool g_trivial = g.size() <= 1;
// ...
report.origin = ProofOrigin::ExactComputation;
```
After (sketch): `RationalShapeReport` gains a `GateReport`
(`Reduction`, `RootScanComplete`, `SideLimits`) and
`RealRootCompleteness` is constructed from the residual's
degree + scan count (P-02), not `residual.size() >= 4`.
Short-term: report only. Long-term: completeness is a count,
not a heuristic. Alternatives: keep enum heuristic
(rejected: P-02). Risk: low. **P1 / M.**

### 20. `src/calculus/series.cpp` — 1,462 LOC

**What it does.** Taylor/Laurent series by repeated public
`differentiate()` + exact `eval_at` (`derivative_terms`),
a polynomial fast path, `collect_powers` to keep trees
linear, `series`/`taylor`, residual handling
(`truncate_to_order`, `compose_series`, `integrate_series`,
`differentiate_series`), and `series_sum` for geometric and
arithmetico-geometric infinite sums (`series.cpp:661,
1238`).

**Concerns.** (a) `kMaxOrder = 64` (`:42`) and
`order > kMaxOrder → ResourceLimit` (`:664`) vs
`order >= kMaxOrder → ResourceLimit` (`:913`): the two
boundaries differ by one and both are `ResourceLimit` for a
budget cut that should be `BudgetExhausted` (E-01/T-12).
(b) `named_refusal` maps `RefusedDivergent`,
`ConvergedConditional`, and `RefusedOutOfFamily` all to
`FailureKind::NotSupported` (`:1262, 1280, 1413`): a
divergent series is indistinguishable from "not implemented"
(E-01). (c) `carries_duplicate_invalid_log` re-implements
the log scan with an expansion-point variant
(`:440-460`) — deliberately not merged with `calc_detail`'s
scan (header comment), so three scan owners exist (C-01).
(d) `SeriesData.failure` defaults are set ad hoc
(`:666, 688, 909`); `integrate_series` /
`differentiate_series` propagate `data.failure` verbatim
(`:905`) — failure lifetime is by convention (T-05).

**Proposal E-01 + T-12 + T-05 (P1 / M).** Before:
```cpp
// series.cpp:664
if (order > kMaxOrder) { data.failure = FailureKind::ResourceLimit; return data; }
```
After (sketch): `FailureKind::BudgetExhausted` for both caps
(append-only E-01), `RefusedDivergent → Divergent` /
`NotProven` kinds in `named_refusal`; `SeriesData` gains a
`GateReport` for the `derivative_terms` abort reason.
Short-term: kind migration only, no behaviour change.
Long-term: series refusals are queryable. Alternatives:
keep `NotSupported` (rejected: E-01/E-05). Risk: low.
**P1 / M.**

### 21. `src/calculus/series_extensions.cpp` — 270 LOC

**What it does.** Additive series faces: `asymptotic_series`
via `x = 1/u` substitution and `series()` (`:22`),
`multivariate_series` by `canon_polynomial` degree filtering
(`:78`), and `radius_of_convergence` by ratio test /
factorial detection (`:188`).

**Concerns.** (a) `asymptotic_series` uses `order > 64 →
ResourceLimit` (`:30`) — a second hard-coded cap beside
`series.cpp:42`'s `kMaxOrder` (T-12/E-01).
(b) `radius_unknown()` returns `FailureKind::NotSupported`
(`:168`) for "not established" — the E-05 costume noted in
the prior module doc; a symbolic coefficient and a
budget-exhausted ratio test are the same refusal.
(c) `multivariate_series` returns `NotSupported` for
non-polynomial input (`:95`) and for `Fn` atoms (`:112`) —
family mismatch vs proof failure conflated (E-03).
(d) `flatten_towers` is a recursive `std::function` lambda
(`:45`): allocation/type-erasure for a purely structural
rewrite, unlike the plain recursions elsewhere (testability
only — see no-proposal note below).

**Proposal E-01/E-05 + T-12 (P1 / S).** Before:
```cpp
// series_extensions.cpp:30
if (order > 64) { data.failure = FailureKind::ResourceLimit; return data; }
```
After (sketch): use `series.cpp`'s `kMaxOrder` via a shared
`ResourceBudget` (T-12) and `FailureKind::BudgetExhausted`;
`radius_unknown()` becomes `NotProven` (E-05) with the
reason in a `GateReport` (T-06). Short-term: kind + cap
migration. Long-term: one order budget. Alternatives: keep
local `64` (rejected: T-12 audit). Risk: low. **P1 / S.**
No separate proposal for `flatten_towers`' `std::function`:
it is local, allocation is bounded by the `series()` call
it feeds, and a plain recursive helper would change nothing
observable — fixing it now would be churn without a defect.

### 22. `src/calculus/sum_product.cpp` — 1,794 LOC

**What it does.** Closed-form sums and products: Faulhaber
polynomial sums, geometric / arithmetico-geometric forms,
telescoping (verified by `canon_rat_functions_equal`),
binomial identities, `p`-series via harmonic numbers,
`digamma`/`quadratic_digamma_sum`, `evaluate_sum` /
`evaluate_product` / `evaluate_sum_multi`, and
`convergence_analysis` (`sum_product.cpp:1-1794`).

**Concerns.** (a) `preserved()`, `evaluated()`,
`divergent()` all set `failure` by convention
(`:82, 95, 106`): `divergent()` is `NotSupported`, so a
proved divergence and an unevaluated sum are the same kind
(E-01). (b) `unknown()` for `convergence_analysis` returns
`NotSupported` (`:1646`): "no test applied" is not a
proof failure and should be `NotProven` (E-05).
(c) `read_geometric` is implemented here *and* in
`series.cpp:1095` (near-identical readers, different
`GeoRead`/`GeometricReading` structs) — duplication
(C-01). (d) `kDirectRangeCap = 64` (`:12`) is a local
literal shared by sum and product by comment only (T-12).
(e) `infinite_sum` is a long cascade of `if (const auto …)`
with `preserved()` as the silent fall-through (`:963-1020`):
which family failed is unrecorded (S-03/E-03).

**Proposal E-01 + S-03 + C-01 (P1 / M).** Before:
```cpp
// sum_product.cpp:103
SumOutcome divergent() {
  SumOutcome o;
  o.status = SumStatus::Divergent;
  o.failure = FailureKind::NotSupported;
  return o;
}
```
After (sketch): `divergent()` → `FailureKind::Divergent`
(append-only, E-01); `unknown()` → `NotProven`;
unify the geometric readers into one `calc_detail` reader
(C-01); `infinite_sum` records the attempted families in a
`GateReport` (S-03). Short-term: kind migration + reader
unification. Long-term: sum refusals are diagnosable.
Alternatives: keep `NotSupported` (rejected: E-01).
Risk: medium (two readers, one family). **P1 / M.**

### 23. `src/calculus/vector_ops.cpp` — 562 LOC

**What it does.** Multivariate calculus on `Expression`
lists: `gradient`, `jacobian`, `hessian` (with Schwarz
symmetry checked by `expand`+`equivalent`),
`divergence`, `curl`, and `classify_critical_point` by
exact leading minors (`vector_ops.cpp:1-562`).

**Concerns.** (a) `DiffComponentOutcome` carries
`Expression value + FailureKind kind + const char* reason +
ComponentBlockCause cause` (`:45`): four parallel channels
for one failure, with `reason = nullptr` for the typed
channel (`:84`) — E-02/E-03. (b) `diff_component` runs
`differentiate` *twice* (once for the value, once via
`differentiate_with_reason` for the cause, `:70-80`): the
diagnostic is a second derivation, so the two can drift
(T-06). (c) `hessian_impl` reduces symmetry to a `bool`
(`:300`) and publishes `ReportedUnverified` with a
`reason` string when it fails — proof-as-bool again (T-06).
(d) `classify_critical_point_impl` returns
`CriticalPointClass::Unverified` for both "derivative
undecidable" and "leading minor non-rational"
(`:430-460`): two proof failures, one class (T-06/P-01).
(e) `normalized_vars` is an identity function (`:28`) —
dead abstraction, no invariant enforced.

**Proposal T-06 + E-02 (P1 / M).** Before:
```cpp
// vector_ops.cpp:70
const auto diff = differentiate(expression, {entry});
if (ok(diff) && !value_of(diff).is_null())
  return DiffComponentOutcome{value_of(diff), FailureKind::None, nullptr, ComponentBlockCause::Unknown};
(void)differentiate_with_reason(expression, entry.variable, Assumptions{}, &specific);
```
After (sketch): one derivation returning a `GateReport`
(T-06) whose `cause` is `ComponentBlockCause`; `reason`
becomes the typed refusal enum; `hessian` symmetry becomes
a `GateResult`. Short-term: delete the second derivation.
Long-term: one derivation, one report. Alternatives: keep
double derivation (rejected: drift). Risk: low. **P1 / M.**

---

## Cross-file proposal summary

| Proposal | Files | Priority | Effort |
|---|---|---|---|
| T-03 / C-01 canonical key | calc_detail, integ_closure, series, sum_product | P1 | M |
| T-06 / P-01 proof as report | all (oracle, limit, vector_ops, integrate) | P1 | L |
| T-09 `PowerClass` | calc_detail, limit_detail, integrate | P0 | S |
| T-12 / E-01 budgets & kinds | series, series_extensions, sum_product, integ_detail, integrate | P1 | M |
| S-03 / E-03 strategy attempts | integrate, integ_*, limit_detail, sum_product | P1 | L |
| T-13 path-scoped trail | integrate, integ_detail | P1 | M |
| S-06 definite gate machine | integrate | P1 | L |
| X-06 pole/oracle property matrix | integrate, limit_detail, integ_detail | P1 | M |
| E-02 typed refusals | differentiate, continuity, vector_ops, limit | P1 | M |
| T-05 / E-05 result defaults | continuity, limit, series, rational_shape | P1 | S/M |


