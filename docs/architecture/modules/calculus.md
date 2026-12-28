# Module: `src/calculus/` (24 files, 35,199 LOC at HEAD `bb67dd42`)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, branch `v2`, versão `0.5.0` — `CMakeLists.txt:17`).**
> This revalidation is **documentation-only and append-only**: the original
> 27/dez/2026 analysis below is preserved verbatim; status notes are appended
> under this header box and as a `Revalidação` block at the top of each
> registry proposal (T-13, S-06, X-06) and of each per-file section (§1–§23),
> plus a new §24 for `finite_sum.cpp`, which did not exist at baseline.
> Verified by reading the current code and `git log --oneline 0587f932..HEAD -- <file>`
> only — no builds, no source/test edits, no commit. Baseline for the original
> analysis: `0587f932` / `0b1b0750` (document commit `405ff59f`).
>
> **Result: 26 proposal entries revalidated (23 per-file proposals §1–§23 +
> 3 registry proposals T-13, S-06, X-06) — 0 IMPLEMENTED, 26 STILL OPEN,
> 0 SUPERSEDED/OBSOLETE.** Several entries carry a landed *increment* that
> does **not** close the proposal (listed per section: §8 AtomId-interned
> `Coord`, §15 extracted definite gates, §4 internal `classify_node` taking
> `Assumptions`, §19/§15 typed `IntegrationRefusal` on some definite paths).
> None of the proposed types occurs anywhere in `src/`/`include/` (grep:
> `VerificationReport`, `AttemptResult`, `GateReport`, `GateResult`,
> `CanonicalKey`, `PowerClass`/`classify_power`, `TrailGuard`, `DefiniteGate`,
> `GateOutcome`, `ResourceBudget`, `BudgetExhausted`, `NotProven`,
> `DifferentiateRefusal`, `ContinuityRefusal`, `LimitRefusal` — no hits;
> the only `BudgetExhausted` is the unrelated `AlgebraicComparisonStatus`
> in `include/symmath/solver/algebraic.hpp:114`, and the only `OrbitClosure`
> is the internal struct at `src/calculus/integ_closure.cpp:172`). The
> `FailureKind` enum still has only `None`, `NotSupported`, `InvalidArgument`,
> `ResourceLimit` (`include/symmath/core/failure.hpp:38-43`), so every
> E-01 proposal requiring `BudgetExhausted`/`NotProven`/`Divergent` kinds
> (§10, §12, §20, §21, §22, §23) is blocked on that append-only enum change.
> All 5 cross-cutting findings in the Scope section are also STILL OPEN
> (re-verified: free-text `differentiate.cpp:194` vs typed
> `IntegrationRefusal` at `include/symmath/calculus/integrate.hpp:112`;
> `ResourceLimit`/`NotSupported` still interchangeable at
> `series.cpp:664,935` and `sum_product.cpp:110-113`;
> `format(a) < format(b)` still at `calc_detail.cpp:238`;
> `bool confirms_antiderivative` at `calc_detail.cpp:266` and
> `bool publishable_value` at `limit_detail.cpp:1358`;
> caps still bare literals, e.g. `kMaxDepth = 16` at
> `integrate.cpp:91`, `kMaxOrder = 64` at `series.cpp:42`).
>
> **Revalidated inventory (28/dez/2026, `find src/calculus -type f | sort`,
> `wc -l`): 24 files, 35,199 LOC** (+16,479 vs. the 18,720 baseline).
> `integrate.cpp` 5,167 → 14,575 (+9,408; 52 commits since baseline, incl.
> `row_sech`/`row_sech_squared` `integrate.cpp:482,511`,
> `row_arcsinh_xn` `integrate.cpp:2831`,
> `integrate_over_rectangle` `integrate.cpp:12310`,
> `77c5feac` arbitration A.1–A.16 and `7fae3ed3` arctan a>b);
> `vector_ops.cpp` 562 → 4,603 (+4,041; 14 commits, incl. Gauss cube
> `vector_ops.cpp:949`, Stokes disk `vector_ops.cpp:866`, Lagrange
> `vector_ops.cpp:1160`); `sum_product.cpp` 1,794 → 3,349 (+1,555, 13
> commits); `integ_detail.cpp` 2,561 → 2,747; `limit_detail.cpp` 2,810 → 3,270;
> `series.cpp` 1,462 → 1,524; `integ_trigpow.cpp` 441 → 590;
> `series_extensions.cpp` 270 → 363 (incl. `series_convergence`
> `series_extensions.cpp:316`, `a48c588a` L-SER-CONV);
> `diff_detail.cpp` 747 → 798; `calc_detail.cpp` 397 → 439;
> `continuity.cpp` 111 → 268; `integ_detail.hpp` 365 → 379;
> `limit.cpp` 288 → 292; `limit_detail.hpp` 124 → 127;
> **new file** `finite_sum.cpp` 260 (added `14f44a3f`, L-FS; §24).
> Unchanged since baseline (0 commits, LOC identical):
> `calc_detail.hpp` 101, `diff_detail.hpp` 35, `differentiate.cpp` 383,
> `integ_closure.hpp` 30, `integ_radical.hpp` 36, `integ_trigpow.hpp` 43,
> `integ_radical.cpp` 388, `rational_shape.cpp` 322.
> The still-open list with current `file:line` evidence is appended after
> the Cross-file proposal summary.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** No `TrailGuard`
> or `CanonicalKey` exists (grep: no hits). `IntegrationTrail` is still
> `using IntegrationTrail = std::vector<Expression>` at
> `integ_detail.hpp:31`, `on_trail` still scans by `expr_equal` at
> `integ_detail.cpp:1192`, and copies still happen at every recursive call
> (`integrate.cpp:1573,1581,1778,1785,1835,1868,1896,2445`). The
> `arcsin(x)·cosh(x)` spin note is still recorded at `integrate.cpp:1774`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (partial
> increment, does not close it).** No `DefiniteGate`/`GateOutcome` enum
> exists (grep: no hits) and the chain still runs in
> `integrate_definite_impl` at `integrate.cpp:11853` with the
> `bool& algebraic_inconclusive` out-parameter (`integrate.cpp:11898`,
> `pole_gate_publication` still takes `bool& inconclusive` at
> `integrate.cpp:11220-11224`, `if (algebraic_inconclusive)` still at
> `integrate.cpp:11921`). Increment: the gates were extracted into named
> helpers — `integrate_definite_named_theorems` `:11569`,
> `integrate_definite_symmetric_odd` `:11595`,
> `integrate_definite_half_lines` `:11617`,
> `integrate_definite_sym_bound` `:11722`,
> `integrate_definite_ftc_parametric` `:11800` — but they still return
> `std::optional<IntegrationResult>` and are sequenced by `if` in the
> caller, not a state machine with `GateOutcome`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Pole behaviour
> is still pinned by named examples: `tests/calculus_pole_audit_test.cpp`
> (7,636 LOC, e.g. `test_shc248_gemeo_sqrt2_diverge` at `:119`) and
> `test_shc248_*` scenarios — no seeded generator over lattice × position ×
> order × removable/genuine, and no generated `differentiate∘integrate`
> property (grep for such a test: no hits; the property-motor landing
> `a5096bcf` added no calculus pole matrix). The `x²/x` and `(r-1)²`
> multiplicity classes remain example-pinned, not property-tested.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 101 LOC. `bool confirms_antiderivative(...)` still
> at `calc_detail.hpp:66`, `std::optional<AffineShape> affine_shape(...)`
> still at `:80`, `count_literal_invalid_log_nodes` still at `:52` with the
> `>= 2` threshold still local to three callers
> (`integrate.cpp:358-359`, `limit.cpp:176-177`, `series.cpp:462` own
> expansion-point scan). No `VerificationReport`, `AttemptResult` or
> `GateResult` exists (grep: no hits).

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (439 LOC now;
> 2 commits since baseline: `80178f89`, `cf6b3fac`). `format(a) < format(b)`
> still at `calc_detail.cpp:238`; `bool confirms_antiderivative` still at
> `:266` with the same short-circuit leg chain (now `:276-296`, `CanonBudget{4096}`
> at `:285,291,296`); `pow_domain_real` still at `:359` (not a shared
> `classify_power`); `CanonBudget{512}` literals still at `:322,416`.
> No `VerificationReport`/`PowerClass`/`CanonicalKey` exists.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (268 LOC now;
> 3 commits since baseline). `classify_from_sides(...)` still returns a bare
> `ContinuityClass` at `continuity.cpp:55`; `report.failure` still copied
> from the side reports at `:93,97` and `report.reason` is still a
> `const char*` (`:83,125,132`); `ContinuityClass::Oscillatory` is still
> only a name-table entry marked "reservada: nunca emitida hoje" at `:49`
> (enum at `include/symmath/calculus/continuity.hpp:29`). No
> `PublishResult`/`GateReport`/`ContinuityRefusal` exists.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 35 LOC. `classify_component_block` still takes only
> `(expression, variable)` and drops `Assumptions` (header comment
> "vazias nas portas multivariadas"). Increment only: the internal
> `classify_node` in `diff_detail.cpp:677` now takes
> `const Assumptions&` and propagates it recursively (`:785`); the public
> 2-arg boundary still calls it with `Assumptions{}` at
> `diff_detail.cpp:795`. No `GateReport` declared.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (798 LOC now;
> 5 commits since baseline, incl. `7534e4a4` arcsinh/arccosh derivatives
> at `:409-410`). `std::optional<Expression> diff_core` still at
> `diff_detail.cpp:610`; the diagnostic mirror `classify_node` still exists
> separately at `:677` (now assumption-aware internally, see §4); `diff_abs`
> still returns `nullopt` at `:295`; `catalog_derivative` still returns
> `nullopt` for `DerivShape::None` at `:505`. No `AttemptResult`/`GateReport`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 383 LOC. Free-text refusal still at
> `differentiate.cpp:194` (`Error{FailureKind::NotSupported, "differentiate: fora das regras de derivação"}`),
> repeated at `:211`; `derivative_gap_reason` still returns
> `std::optional<const char*>` at `:125`; `try_derivative_orders`/`try_mixed_partial`
> still take `FailureKind&` out-parameters (`:261,330`); `> 32` normalisation
> threshold still at `:56`. No `DifferentiateRefusal` enum exists.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 30 LOC. `std::optional<Expression> closure_antiderivative`
> still at `integ_closure.hpp:27` (the `.hpp` is unchanged; the `.cpp` is
> §8). No `AttemptResult`/`strategy`/`GateReport` channel.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (partial increment,
> does not close it)** (277 LOC now; 2 commits: `d03c7d9b`, `77c5feac`).
> Increment: `Coord` is now `flat_ordered_map<AtomId, Rational, AtomKeyLess>`
> (`integ_closure.cpp:29`) and keys are interned at `:112`
> (`atom_intern(format(atom))`) — but the identity source is still the
> `format()` string, not a `CanonicalKey` built once per orbit, and
> `build_closure` still returns bare `nullopt` on cap exhaustion
> (`:192` `kElementNodeCap`, `kOrbitCap = 8` still at `:33`,
> `kElementNodeCap = 300` at `:34`). The zero-solution special case is
> still a `nullopt` branch at `:240-250`. No `ResourceBudget`,
> `BudgetExhausted`, or `AttemptResult`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (379 LOC now;
> 2 commits: `a5096bcf`, `277e1c1a`). `ProperPlan` still carries both
> `bool quadratic` and `std::vector<QuadraticPiece> quad_pieces` at
> `integ_detail.hpp:92-93`; `std::optional<int> liate_rank` still at `:127`;
> `PvRouteOutcome` still has only `verdict` + `value` at `:225-228`;
> `RationalRootDeflation::budget_hit` still a `bool` at `:280`;
> `bool has_interior_pole` still at `:145` beside typed `ray_pole_status`
> at `:159`. No `PartsRank` boundary or `GateReport`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (2,747 LOC now;
> 10 commits since baseline). Local caps still bare literals at
> `integ_detail.cpp:56-58` (`kCanonBudget = 4096`, `kMaxRootProbes = 1024`,
> `kMaxPoleConditions = 16`); `RootProbe.probe_budget_hit` still a `bool`
> (`:178`, set at `:196,205`); planning entry points still return
> `std::optional`/`nullopt` throughout (122 `std::optional<Expression>`
> sites in `integrate.cpp` alone); `PvRouteOutcome` per-piece verdicts
> still discarded (`pv_definite_route` at `:2071`); `solve_linear_exact`
> still at `:609` with underdetermined/inconsistent conflated. No
> `AttemptResult`/`ResourceBudget`/`BudgetExhausted`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 36 LOC. `bool radical_forms_equal(..., const Expression& var,
> CanonBudget& budget)` still at `integ_radical.hpp:33-34` — `var` still
> required and unused, budget still by reference. No `GateResult`/`AttemptResult`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Still 388 LOC
> (2 commits: `bc01021f`, `66d7d5a8`). `radical_forms_equal` still a
> `return false` chain at `integ_radical.cpp:358-383` (multiple bases
> `:374-375`, no radicals `:376`, different bases `:378`, `q < 2` `:381`,
> symbol collision `:383`); `kMaxDenominator = 6` still a local literal
> at `:43`. No `RadicalProof` report.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 43 LOC. `bool power_basis_equal(..., CanonBudget& budget)`
> still at `integ_trigpow.hpp:41`; `power_basis_normalize` /
> `hyperbolic_definition_pass` still bare `Expression` returns at `:29,35`.
> No `GateResult` naming the proving attempt.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (590 LOC now;
> 2 commits: `cf6b3fac`, `77c5feac`). The twin Pythagorean rule is still
> duplicated — `pythagorean_node` at `integ_trigpow.cpp:53` beside
> `pythagorean_rule`/`k_pythagorean_table` in `src/internal/trig_identities.cpp:76,87`,
> still labelled "GÊMEO CONSCIENTE" at `integ_trigpow.cpp:26`;
> `power_basis_equal` still returns `bool` at `:556` with A/C/B attempt
> order only in comments; `hyperbolic_definition_pass` still takes no
> budget (`:281`). No shared `internal/` rule or `GateResult`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (14,575 LOC now;
> 52 commits since baseline — the largest growth in the module, but all
> capability additions: `row_sech` `:511`, `row_sech_squared` `:482`,
> `row_arcsinh_xn` `:2831`, arctan a>b `7fae3ed3`, `integrate_over_rectangle`
> `:12310`, symbolic-coefficient limits in `limit_detail`, definite-gate
> refinements). The proposal itself is untouched: every `row_*` still
> returns `std::optional<Expression>` (`integrate_mul_row` at `:2732`,
> `integrate_node` at `:2921`, `row_rational` at `:1692`); the trail is
> still `std::vector<Expression>` copied by value (see T-13);
> `verified_primitive` still returns `std::optional<Expression>` at `:3361`
> and asserts `ProofOrigin::VerificationBySubstitution` without recording
> which of its three legs (original/collapsed/expanded, `:3369-3393`)
> proved it; `kMaxDepth = 16` still at `:91`, `expand_power_of_sum` cap
> `n > 8` still at `:1531`, `row_gauss_*` cap `n > 20` still at `:2246`;
> bare `missing(FailureKind::NotSupported)` still occurs at `:9687,9709,...`
> (73 `missing(FailureKind::NotSupported` sites; the definite path now
> carries `IntegrationRefusal` at `:11814-11827,11921` — partial only).
> See also T-13 and S-06 markers above.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (292 LOC now;
> 2 commits: `028875e2`, `d03c7d9b`). `from_point` still stamps
> `ProofOrigin::ExactComputation` from `status == Exists && failure == None`
> at `limit.cpp:58`; `blocking_kind` still invents `FailureKind::NotSupported`
> at `:129-130`; `limit_multivariate` still returns a bare
> `FailureKind::NotSupported` at `:249-254` with no typed refusal;
> `limit_detail_carries_duplicate_literal_invalid_log` still re-checks the
> `>= 2` threshold at `:176-177`. No `GateReport`/`LimitRefusal`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (127 LOC now;
> 1 commit: `028875e2`). `PointResult` still defaults `status` to
> `LimitStatus::Unknown` and `failure` to `FailureKind::None` at
> `limit_detail.hpp:58-60`, `used_cancellation` still a bare `bool` at
> `:61`; `finite_limit`/`symbolic_finite_limit`/`infinite_limit` still
> take `CanonBudget&` by reference (`:76,95,118`). No `GateReport` and no
> not-proven sentinel default.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (3,270 LOC now;
> 8 commits since baseline, incl. `b8c00a2a` `exp(±1/x)` fix).
> `eval_pow` still re-implements the `0^k` matrix at `limit_detail.cpp:111-135`
> (third copy, with the new non-rational-exponent guard at `:121-124`);
> `publishable_value` still a `bool` gate at `:1358`; local caps still
> literals at `:573-574` (`kMaxCancellationRounds = 32`,
> `kMaxPoleMultiplicity = 64`) and `:1200` (`kMaxSeriesOrder = 8`);
> `oscillatory` still a syntactic `bool` detector at `:3261`. No
> `classify_power`, `GateReport`, or `ResourceBudget`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.** Zero commits
> since baseline; still 322 LOC. `report.origin = ProofOrigin::ExactComputation`
> still asserted for every `Analyzed` result at `rational_shape.cpp:184`;
> `RealRootCompleteness` still decided by `residual.size()` / `scan.aborted`
> heuristic at `:241-254`; `NotARationalRatio` still paired with both
> `InvalidArgument` (`:164,167,179`) and `NotSupported` (`:173,197,311`);
> `CanonBudget{65536}` literals still at `:165,309`. No `GateReport`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (1,524 LOC now;
> 4 commits since baseline). `kMaxOrder = 64` still at `series.cpp:42`;
> the `>` vs `>=` boundary mismatch persists (`:664` `order > kMaxOrder`
> vs `:935` `data.order >= kMaxOrder`), both `FailureKind::ResourceLimit`;
> `named_refusal` still maps `RefusedDivergent` and `ConvergedConditional`
> to `NotSupported` at `:1324,1342` (and `RefusedOutOfFamily` to
> `NotSupported` at `:1475,1482,1491`); the own expansion-point log scan
> `series_count_literal_invalid_log_fn_nodes` still at `:436-462`
> (`>= 2` at `:462`). No `BudgetExhausted`/`Divergent`/`NotProven` kinds
> exist (`failure.hpp:38-43`).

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (363 LOC now;
> 3 commits: `a48c588a`, `cf6b3fac`, `9063dd99`). `order > 64 → ResourceLimit`
> still a hard-coded literal at `series_extensions.cpp:31`; `radius_unknown()`
> still returns `FailureKind::NotSupported` at `:173-175`;
> `multivariate_series` still returns `NotSupported` for non-polynomial
> input (`:102,119,124`). New since baseline, not a proposal closure:
> `series_convergence` at `:316` (L-SER-CONV). `flatten_towers` still a
> `std::function` lambda at `:42-50` — no-proposal note confirmed.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (3,349 LOC now;
> 13 commits since baseline). `divergent()` still sets
> `FailureKind::NotSupported` at `sum_product.cpp:110-113`;
> `preserved()`/`evaluated()` still convention-set `failure` at `:85-106`;
> `convergence_analysis` `unknown()` still `NotSupported` at `:2301-2305`;
> `read_geometric` still duplicated — `GeoRead` reader here at `:299` beside
> the `GeometricReading` reader in `series.cpp:1084,1155`;
> `kDirectRangeCap = 64` still a local literal at `sum_product.cpp:12`.
> No `Divergent`/`NotProven`/`BudgetExhausted` kinds, no `GateReport`.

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

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN** (4,603 LOC now;
> 14 commits since baseline — growth is new capability, not this proposal:
> Gauss cube `vector_ops.cpp:949`, Stokes disk `:866`, Lagrange
> `:1160`, KKT `431745e3`). `DiffComponentOutcome` still carries
> `value + kind + const char* reason + ComponentBlockCause` at `:56-61`;
> `diff_component` still runs a second diagnostic derivation
> `differentiate_with_reason(..., Assumptions{}, ...)` at `:84` (now only
> on the failure path — partial); `hessian_impl` symmetry still a `bool`
> at `:272` publishing `ReportedUnverified` with string
> `"hessian_symmetry_unchecked"` at `:287`;
> `classify_critical_point_impl` still returns `Unverified` for both
> undecidable derivatives and non-rational minors (`:462,477,484,496`);
> `normalized_vars` still the identity function at `:37-39`. No
> `GateReport`-returning single derivation.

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

### 24. `src/calculus/finite_sum.cpp` — 260 LOC (new since baseline; no original proposal)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED —
> new file, not in the original 23-file inventory.** Added `14f44a3f`
> (L-FS, "somas finitas exatas com certificado"). Current shape:
> `finite_sum` at `finite_sum.cpp:205` returns `FiniteSumOutcome`
> (`ClosedExact` / `RefusedOutOfFamily`, `include/symmath/calculus/finite_sum.hpp:21`)
> with `FailureKind` set by convention (`refused()` / `closed()` at
> `:17-37`) — i.e. the same E-01/E-02 pattern the proposals above target,
> but no Before/After, priority or effort was registered for it, so it is
> not counted among the 26 revalidated proposals. It reuses
> `expand`/`equivalent`/`substitute` and `poly_canon` (no second arithmetic
> truth), per its header comment.

## Still-open proposals — consolidated list (28/dez/2026, HEAD `bb67dd42`)

**26 STILL OPEN, 0 IMPLEMENTED, 0 SUPERSEDED/OBSOLETE.** Evidence is the
per-section marker above; the discriminating checks are: no
`VerificationReport`/`AttemptResult`/`GateReport`/`CanonicalKey`/`PowerClass`/
`TrailGuard`/`DefiniteGate`/`ResourceBudget` type exists anywhere in
`src/`/`include/`, and `FailureKind` still has only 4 values
(`include/symmath/core/failure.hpp:38-43`).

1. **T-13 PathScopedTrail** — trail still `std::vector<Expression>`
   (`integ_detail.hpp:31`), linear `expr_equal` scan (`integ_detail.cpp:1192`),
   copies at `integrate.cpp:1573,1778,1835`.
2. **S-06 Definite-gate state machine** — chain still in
   `integrate_definite_impl` (`integrate.cpp:11853`) with `bool&`
   `algebraic_inconclusive` (`:11898`, `pole_gate_publication` `:11220`).
3. **X-06 Pole/oracle property matrix** — still named `shc248_*` examples
   only (`tests/calculus_pole_audit_test.cpp:119,7483`); no seeded generator.
4. **§1/§2 T-06+E-03/C-01+T-09 — calc_detail oracle** —
   `bool confirms_antiderivative` (`calc_detail.cpp:266`),
   `format(a) < format(b)` (`:238`), `pow_domain_real` (`:359`),
   `CanonBudget{512}` (`:322,416`).
5. **§3 T-05/T-06+E-02 — continuity** — bare enum from
   `classify_from_sides` (`continuity.cpp:55`); `Oscillatory` never emitted (`:49`).
6. **§4 E-03+T-06 — diff_detail.hpp** — `classify_component_block` still
   2-arg, `Assumptions{}` at `diff_detail.cpp:795`.
7. **§5 T-06/E-03 — diff_detail.cpp** — `std::optional` `diff_core` (`:610`),
   separate `classify_node` mirror (`:677`).
8. **§6 E-02+E-03 — differentiate** — free-text refusal
   (`differentiate.cpp:194,211`), `FailureKind&` out-params (`:261,330`).
9. **§7 E-03+S-03 — integ_closure.hpp** — bare `std::optional` return
   (`integ_closure.hpp:27`).
10. **§8 C-01/T-03+T-12+T-06 — integ_closure.cpp** — keys still
    `atom_intern(format(atom))` (`:112`); `kOrbitCap = 8` (`:33`).
11. **§9 T-10+T-06+E-01 — integ_detail.hpp** — duplicate `quadratic` flag
    (`:92-93`), `std::optional<int> liate_rank` (`:127`).
12. **§10 E-03+T-06+T-12 — integ_detail.cpp** — `probe_budget_hit` bool
    (`:178`), caps `:56-58`, `optional` cascade throughout.
13. **§11/§12 T-06+E-01 — integ_radical** — `bool radical_forms_equal`
    (`integ_radical.hpp:33-34`, `integ_radical.cpp:358-383`),
    `kMaxDenominator = 6` (`:43`).
14. **§13/§14 T-06+C-02 — integ_trigpow** — `bool power_basis_equal`
    (`integ_trigpow.hpp:41`, `.cpp:556`); Pythagorean rule still twinned
    with `src/internal/trig_identities.cpp:87`.
15. **§15 S-03+E-03+T-13+S-06+T-06 — integrate.cpp** — `row_*` still
    `std::optional` (`:2732,2921`); `verified_primitive` still `optional`
    at `:3361`; `kMaxDepth = 16` (`:91`).
16. **§16 T-06+E-01/E-02 — limit.cpp** — origin asserted from status
    (`:58`), `blocking_kind` invents `NotSupported` (`:130`),
    `limit_multivariate` bare refusal (`:249-254`).
17. **§17 E-05+T-06 — limit_detail.hpp** — `PointResult` defaults
    `Unknown`/`None` (`:58-60`), `CanonBudget&` by reference (`:76,95,118`).
18. **§18 T-09+T-06+S-03+T-12 — limit_detail.cpp** — `eval_pow` `0^k`
    matrix (`:111-135`), `bool publishable_value` (`:1358`), caps `:573-574,1200`.
19. **§19 T-06+P-02 — rational_shape.cpp** — origin asserted (`:184`),
    `residual.size()` heuristic (`:241-254`), `CanonBudget{65536}` (`:165`).
20. **§20 E-01+T-12+T-05 — series.cpp** — `>`/`>=` cap mismatch
    (`:664` vs `:935`), `NotSupported` for divergent (`:1324`).
21. **§21 E-01/E-05+T-12 — series_extensions.cpp** — `order > 64`
    (`:31`), `radius_unknown()` `NotSupported` (`:175`).
22. **§22 E-01+S-03+C-01 — sum_product.cpp** — `divergent()`
    `NotSupported` (`:110-113`), duplicated `read_geometric` (`:299`
    vs `series.cpp:1155`).
23. **§23 T-06+E-02 — vector_ops.cpp** — `DiffComponentOutcome` 4 channels
    (`:56-61`), second derivation (`:84`), `bool symmetric` (`:272`).

Cross-cutting findings (1)–(5) in the Scope section remain open for the
same reasons (see the header box). Capability landings since baseline
that do **not** close any proposal above: `row_sech`/`row_sech_squared`
(`integrate.cpp:482,511`), arctan a>b (`7fae3ed3`),
`row_arcsinh_xn` (`integrate.cpp:2831`, `7534e4a4`),
`integrate_over_rectangle` (`integrate.cpp:12310`),
`symbolic_finite_limit` (`limit_detail.cpp:2579`),
Gauss/Stokes/Lagrange in `vector_ops.cpp` (`:949,866,1160`),
`finite_sum` (`finite_sum.cpp:205`, §24) and `series_convergence`
(`series_extensions.cpp:316`).


