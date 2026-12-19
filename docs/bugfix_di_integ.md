# bugfix_di_integ — definite-integral audit battery, attribution, fixes

**Scope.** Owner report: *"as integrais definidas estao muito bugadas"* (the definite integrals are
very buggy). Mission hypothesis: regression introduced by the eight fresh commits `529bd82..3cd7d6b`
(assume command, sign-decided labels, parametric quadratic denominators, formal substitution, named
refusals). Method: measure first with an independent probe battery + local WolframScript witnesses,
attribute every confirmed bug against a pre-pull worktree (`3cd2b6c`, isolated under `evidence/`, main
tree untouched), fix RED-first, keep house invariants (honest absence / never guess, named refusals,
exact arithmetic, DEC-35 append-only, capability repaired never removed).

Artifacts: `evidence/di_integ/probe.cpp` (78 cases), `evidence/di_integ/probe2.cpp` (32 cases; Real-domain
parametric variants + adversarial placement intervals + half-lines), witnesses in
`evidence/di_integ/witness.wls`, raw outputs `pre_raw.txt` / `post_raw.txt` / `final_all.txt`.

---

## Phase 1 — battery verdicts (per family)

Every case ran through the public API (`integrate` / `integrate_definite`, real headers, one process
per case so a crash/hang localises). Verdict classes: **CORRECT** (published value matches the
independent witness exactly, or an honest refusal where WL also refuses/diverges), **WRONG-LABEL**
(status/label lies), **WRONG-VALUE** (published wrong number), **CRASH**, **HONEST-ABSENCE** (ok).

| Family | Cases | Verdict summary |
|---|---|---|
| A rational poles (PV / non-PV) | A01–A10 | All CORRECT. PV semantics per policy C (declarative `PrincipalValueOnly`); values match WL (`0`, `Log[3/2]`, `-Log[2]` via `(1/2)log(1/2)-(1/2)log(2)`); divergent walls hold (two interior poles, even order under PV). A06 (∫₀¹dx/(x−2)=−log2) refuses `closed_form_not_certified` — no abs-smuggling into logs: HONEST-ABSENCE. |
| B irrational poles | B01–B06 | Divergence walls CORRECT (±√2, ±√5 twins, quartic bisection pin). Converging cases B03/B04/B06 refuse `no_verified_primitive` (no proponent row for x²−irrational): HONEST-ABSENCE, completeness gap, pre-existing. |
| C quartics / irreducible | C01–C04 | C02/C03 Closed exact (`pi/4`, `atan(2)+pi/4`) = WL. C01/C04 honest refusal: HONEST-ABSENCE. |
| D improper (+∞ upper) | D01–D07, N01–N04 | **BUG-B (dead route)**: before the fix EVERY half-line died at `symbolic_bounds_not_rational` although `improper_upper_limit` existed since 9bb5c24. After fix: ∫₁^∞x⁻²=1, ∫₀^∞e^(−x)=1, ∫₁^∞1/(x²+1)=π/4 — all Closed, all matching WL. ∫₁^∞dx/x stays honest absence (limit engine returns `unknown` for log-at-+∞; recorded as gap, not fabricated into Divergent). Lower-infinite bounds unchanged (out of scope). |
| E trig | E01–E09 | sin/cos/tan without π-lattice pole: Closed values match WL. tan on [0,2]: Divergent (DEC-55 wall, π/2 inside) ✓. 1/sin, 1/cos: no proponent row → HONEST-ABSENCE. |
| F exp/log | F01–F05 | e−1, 2log2−1, and the edge-improper ∫₀¹ln x = −1 all Closed EXACT = WL. log(x²−9) over a complex-valued band: named `closed_form_not_certified` ✓ (WL confirms non-real). |
| G/R parametric signs | G01–G22, R01–R15 | Under `AntiderivativeDomain::Real` (what the adapter passes) everything the eight commits claimed does land: atan-family under positive(a), log-family under q>0 / a<0, DEF-REAL Closed label with assumptions travelling in `conditions`; structures verified equal to WL general forms (`(atan(2/√a)−arccot(√a))/√a` etc.). Default Complex domain refuses without guessing — correct fail-closed. Formal-substitution publications carry `ConditionalUnchecked` + `formal_substitution` — honest labels. **BUG-C**: `b != 0` (sign genuinely undecided) was labelled `negative_parameter_branch`, naming a declaration nobody made. **BUG-D**: this whole detector ran on freed memory (see below). |
| I/J controls & placement | I01–I15, J01–J09 | Controls green (CAL-001 wall, removability, DEF-EVAL pins, PV pins). **BUG-A**: ∫₃⁴1/(x²−4)dx published **Divergent** though both roots ±2 lie strictly LEFT of [3,4] — the integral converges to `Log[5/3]/4` (WL). Same false divergence on shifted quadratics ([4,5] of (x−1)(x−3)) and numerator variants. Genuine-pole neighbours (edge pole, sign-flip interval) stay Divergent after the fix. |

Result: **zero WRONG-VALUE, zero CRASH-by-input** … except BUG-D's *nondeterministic* abort
(`std::length_error` in `vector::reserve`, seen right after rebuilds and then stably reproducible
on case G06), plus four WRONG-LABEL classes (false Divergent ×3 intervals + misnamed refusal).

## Phase 2 — attribution against pre-pull (worktree @ 3cd2b6c)

Same probe binaries recompiled against a clean worktree build of `3cd2b6c`:

| Bug | Mechanism (file:line at head) | Attribution |
|---|---|---|
| **A** false Divergent right-of-roots | `src/calculus/integrate.cpp` `quadratic_placement()` — ternaries `(lower_span.is_negative() ? true : …)` / `(upper_span.is_negative() ? false : …)` skipped the exact comparison precisely where it bites; `sqrt_less_or_equal`/`sqrt_greater_or_equal` already own negative-bound logic | **Pre-existing** (SHC-248/DEC-FUT-01 era, d343369/3009ad7). Identical verdict pre/post-pull — NOT from the eight commits. |
| **B** dead improper route | `integrate_definite()`: the `!lower || !upper → SymbolicBounds` gate runs BEFORE `improper_upper_limit`, so `+inf` upper never reaches DEF-INF | **Pre-existing**: born reachable in 9bb5c24, killed by the DEC-FUT-01 gate reorder (3009ad7). Not from the eight commits. |
| **C** `nonzero(b)` labelled `negative_parameter_branch` | `classify_primitive_failure()`: chose NegativeBranch on mere `!has_positive`, i.e. any non-positive declaration including `!=` | **Introduced inside the eight-commit window** (fdfb4cb added the channel, dde483f rerouted causes). Pre-pull had no names at all, so it is new-inaccurate rather than old-worse. |
| **D** UAF in QUAD-PARAM detector | `quadratic_reciprocal_with_parameter()`: `for (const auto& arg : node.args()) stack.push_back(&arg);` — `args()` returns the vector BY VALUE, every stored pointer dangles at end of iteration (same trap previously pinned in `audit_polynomial_base_roots`) | **Introduced by fdfb4cb — one of the eight commits.** This is the regression class matching the owner's screen: nondeterministic refusal names around `assume`/quadratic denominators and intermittent process aborts. |

The eight-commit delta on behaviour itself was otherwise confined to what those commits intended:
formal-substitution publication (G14/G17–G19 flipped refusal → `ConditionalUnchecked`), the new
parametric rows under Real, and the new refusal literals. No silent numeric drift: all shared cases
byte-identical pre vs post.

## Phase 3 — fixes (RED-first, all in `src/calculus/integrate.cpp`)

Pins live in `tests/calculus_pole_audit_test.cpp` (scenarios `diint_*`). Measured RED before each
fix (9 failing checks initially, guards green), full ctest green after: host **13/13**, embed
**13/13**.

1. **FIX-A** (`quadratic_placement`): dropped both inverted ternaries; membership comparisons now go
   straight through the helpers that already handle negative bounds correctly. ∫₃⁴1/(x²−4)dx is
   Closed `(1/4)(log2 − log6 + log5) ≡ Log[5/3]/4` = WL; J02/J03/J08 analogues match WL exactly;
   edge-pole and sign-flip guards still Divergent; under PV opt-in the same poleless interval is
   Closed, not PrincipalValueOnly.
2. **FIX-B** (`integrate_definite`): an upper bound that folds to `+infinity` with a rational lower
   edge now enters the restored DEF-INF branch before the symbolic-bounds refusal; everything else
   (ray-pole gates, public `limit()` tail, DEC-34 folding) stays inside `improper_upper_limit`
   untouched. Restores capability removed by an earlier reorder — houses rule: repair, never delete.
3. **FIX-C** (`classify_primitive_failure`): only an explicit `less(param, 0)` earns
   `negative_parameter_branch`; a predicate that mentions the parameter without deciding its sign
   (e.g. `nonzero`) yields `quadratic_sign_undetermined` — the honest fact and the actionable advice.
4. **FIX-D** (`quadratic_reciprocal_with_parameter`): walk rewritten over a by-value worklist; no
   pointers into temporary vectors. Stability pin: 64 consecutive calls must return the same refusal
   name every time. Post-fix G06 deterministic across repeated runs.

### Semantic decisions taken (fail-closed, owner reviews later)

- **D02 (∫₁^∞ dx/x)**: stays an unnamed honest absence instead of being promoted to `Divergent`,
  because the limit engine answers `unknown` for log at +∞; asserting proven divergence would be
  fabricating a proof. Pin locks "never publishes a number"; a future limit-engine strengthening can
  upgrade it without breaking the pin. Gap registered here, not hidden.
- **FIX-C routing**: `nonzero`-style declarations map to `quadratic_sign_undetermined` (reuse of an
  existing cause whose literal stays truthful) rather than appending a fourth enumerator — DEC-35
  append-only respected trivially (no enumerator renamed/removed/added).
- **Complex-domain default keeps refusing parametric quadratics** while the adapter path (Real)
  resolves them: gating by declared domain is intentional design, left intact.

## Follow-up round — owner ruling: "em caso de duvida, veja como o Mathematica resolve"

Every ambiguous honest-absence case was re-asked to local WolframScript (`evidence/di_integ/witness2.wls`):

| Case | WL canonical resolution | Engine decision |
|---|---|---|
| ∫₀¹dx/(x−2) | `-Log[2]` (abs-aware log) | **FIX-E landed**: Closed via ln\|g\| rewrite; value `log(1)−log(2)` ≡ −ln2 ✓ |
| ∫₋₁¹1/(x²−4)dx | `-ArcTanh[1/2]` ≡ −½ln3 | Closed; `(¼)(ln1−ln3)−(¼)(ln3−ln1)` ✓ numeric identical |
| ∫₀¹1/(x²−4)dx | `-½·ArcTanh[1/2]` ≡ −¼ln3 | Closed ✓ |
| ∫₀¹x/(x²−4)dx | `-½Log[4/3]` | Closed `(½)(ln3−ln4)` ✓ |
| ∫₁²1/(x²−9)dx | `-⅙Log[5/2]` | Closed `(⅙)(ln1−ln5+ln4−ln2)` ✓ |
| ∫₋₁₀⁻⁵1/(x²−4)dx | `Log[14/9]/4` | Closed `¼(ln7−ln3+ln8−ln12)` ✓ |
| log(x²−9) on [0,2] | **complex** `−4+2iπ+6artanh(2/3)+Log[25]` | stays named refusal (guard pin) — the integrand is NOT real there |
| ∫₁^∞ dx/x | Integrate returns **unevaluated** (no declared value) | engine's honest absence MATCHES Mathematica — no change needed |

**FIX-E (tie-break rule)** — in `integrate_definite`, when the FTC value fails certification only
because of logs of negative rational constants at the bounds, each such `log(t<0)` is rewritten as
`log(|t|)` (exact rational fold through the shared canonical layer) and re-submitted to
`is_closed_form`. Guarded fail-closed: integrand must be a REAL RECIPROCAL (`split_reciprocal`),
no free symbols, and the pole gate has already proven no base zero in the closed interval — so F and
the real antiderivative ln|g| differ by a locally constant term and F(b)−F(a) is invariant. Non-Log
Fn nodes are never rebuilt (function identity out of scope → untouched). Soundness walls untouched:
proven interior poles still publish Divergent before any primitive search.

RED-first: pins `diint_wl_tiebreak_log_abs_fecha` + `diint_wl_tiebreak_guardas` failed before the
fix (3 checks), green after; suite now 82 checks. Re-validation: ctest host **13/13**, embed
**13/13**; battery 110/110 exit 0 with no crash; embed size deltas vs previous round:
`libsymmath.a` +1,936 bytes, shipped exes **+0 bytes**.

## Follow-up round 2 — famous-integral inventory + two capability gaps closed

An inventory pass over classic definite integrals (`evidence/di_integ/probe3.cpp` + `witness3.wls`)
confirmed the published values against WL digit-by-digit and corrected one attribution from round 1:
the Γ-family antiderivative **already existed** (LIATE integration by parts publishes
∫x·e^(−x)dx = −e^(−x)(x+1); finite intervals close today, e.g. ∫₀¹x·e^(−x)dx = 1−2/e = WL). The
half-line blocker was only the LIMIT engine (`lim x·e^(−x)@+∞ = unknown`). Two rows landed:

1. **SQ-CIRCLE** — `row_sqrt_circle`: ∫√(1−x²)dx = (x·√(1−x²)+arcsin x)/2 under domain Real.
   Measurement first: the radical prover PROVES this identity raw (probe5: SIM for the monic form;
   the p-generalized arcsin(x/√p) shape is NOT provable today — distinct radical bases — so the row
   is monic and fail-closed: exact p−x² base, positive rational constant term, zero linear term;
   scalar multiples already flow through the pre-existing row_scaled). Definite payoff:
   ∫₀¹√(1−x²)dx publishes `mul(1/4,pi)` — IDENTICAL to the WL witness Pi/4 (the canonical layer
   folds arcsin(1)→π/2). Guard pins keep √(1+x²) and the Complex default as honest absence.
2. **GAMMA-TAIL / log_tail** — limit engine: `exponential_tail` now accepts polynomial factors
   (dominance: n l'Hôpital steps reduce any polynomial against e^{|a|x}; Add-decomposition covers
   integration-by-parts results like −x·e^(−x)−e^(−x)) and a new `log_tail` proves
   log(a·x+b)→+∞ for growing affine arguments at +∞. Consequences, all measured:
   ∫₀^∞ x·e^(−x)dx = 1 and ∫₀^∞ x²·e^(−x)dx = 2 now Closed (= WL 1 and 2); and the round-1 gap
   D02 upgrades from honest absence to **proven Divergent** (∫₁^∞ dx/x), pin strengthened
   accordingly. No previously-resolved case changes: both rules only convert prior Unknowns.

Still open after this round (measured, named): Gaussian ∫₀^∞e^(−x²)=√π/2 (no erf line), Dirichlet
∫₀^∞sin(x)/x=π/2 (non-elementary method), ∫₀¹e^(√x)dx=2 (u-sub √x class), symbolic bounds (e).
Validation: suite 89 checks green; ctest host 13/13 + embed 13/13; full battery 78+32+22 cases exit
0; embed deltas: libsymmath.a +5,552 bytes, shipped exes **+0 bytes**.

## Follow-up round 3 — ERF + symbolic constant bounds (owner order: "inicie por ERF e depois bordas simbolicas")

**ERF (commit 6bc591f).** `FnKind::Erf` existed in the catalog enum with zero rules; the house design
(doc: fn_catalog.hpp) says adding a special function must be ONE table entry — honored exactly:
catalog row (`GaussianExp` derivative shape appended append-only; `NotableAtZero::Zero` activates
erf(0)=0 folding automatically), one parametric-builder case in diff_detail
d/dx·erf(u)=(2π^(−1/2))e^(−u²)u′ (the π cancellation folds through the shared canonical layer —
measured), monic integration line ∫e^(−x²)dx=(√π/2)erf(x) oracle-confirmed at the top, and
`erf_tail` in the limit engine (c·erf(ax+b)→±c; NEW minimal single-owner fact table “known positive
constants” pi>0/e>0 so √π/2 scales survive — no pre-existing tail rule touched).
Results (= WL witnesses, digit-checked): half-line Gaussian `mul(1/2,pow(pi,1/2))` ≡ Sqrt[Pi]/2;
∫₀¹ = `(√π/2)·erf(1)` numerically identical to WL N[...] (17 digits); indefinite matches WL structurally.
Guards: e^(+x²) and non-monic e^(−2x²) stay named absence.

**SYM-BOUND (this commit).** Bounds that fold to the REAL constants pi/e (NodeType Constant slice,
fail-closed: exactly those two atoms) enter the FTC-formal class already demonstrated on the iterated
face (XDO-03): oracle-verified primitive + catalog-pole-risk refusal + canonical edge-collision guard
⇒ F(b)−F(a) published as **ConditionalUnchecked + formal_substitution** — convergence ASSUMED, never
'[exato]', because interval audit demands exact rationals and the engine holds no order facts about
e/pi (encoding them would be fabrication). Measured: ∫₁^e ln x dx publishes EXACTLY `1` and ∫₀^π sin
publishes EXACTLY `2` — both identical to WL, under the honest conditional label. Free-symbol bounds
('a','b') keep `symbolic_bounds_not_rational` (UI pin intact — guard pinned); ±inf paths untouched;
1/(x−3) on [1,e] can never publish Closed/Divergent (pinned).

Validation: suite 102 checks green (RED documented per feature); ctest host 13/13 + embed 13/13;
battery 78+32+22 exit 0; embed libsymmath.a cumulative +13,594 bytes over the round, exes **+0**.

## Validation & size

- Probe battery final run: 110/110 cases classified CORRECT or HONEST-ABSENCE; exit 0; no crash, no
  hang (20 s timeout per case).
- ctest host 13/13, embed 13/13 (both profiles rebuilt from scratch state).
- Size delta (embed profile): `libsymmath.a` 3,461,212 → 3,480,858 (**+19,646 bytes**, mostly object
  sections of touched units); shipped consumers unchanged: `embedded_min.exe` +0,
  `embedded_min.stripped.exe` +0 bytes.