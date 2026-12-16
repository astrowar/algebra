# BUGS — known measured defects (rewritten 2026-12-16; read `docs/INDEX.md` first)

Confirmed by reproducible measurement. NOT capability gaps: an honest refusal is not a defect
(house rule); refusal-shaped gaps live in TODO_old / audit reports as informational entries.
Items whose correction needs an owner choice are cross-referenced in `docs/BLOCKING.md` section A.
Corrections landed today are registered in section 3.

## Section 0 — owner triage (DIR-8, 2026-12-16): disposition per item

Binding disposition rule (owner directive, recorded in full in `docs/decisoes_dono_2026-12-16.md`): after reviewing this register, the owner directed that many defects likely result from attempting capabilities beyond the current sound foundation; real limitations are therefore classified as "Not Supported" (honest named refusal), while true defects receive minimal honesty fixes.

Binding rule — every open defect is triaged into three classes:
- **Real limitation → Unsupported:** the case exceeds current sound capability; behavior MUST become a named refusal (NotSupported / resource-limit / domain error with reason). Never expand capacity to mask unsoundness; publish only what was proven.
- **Defect → Fix:** behavior contradicts its OWN declared contract inside an already-supported domain; minimal honesty fix aligning publication with proof; no new semantics.
- **Investigate:** debt without full repro; investigate when the zone is touched.

Full directive text: `docs/decisoes_dono_2026-12-16.md`, Directive 8.

| Item | Class | Disposition |
|---|---|---|
| B-01 (SHC-179) | Real limitation → Unsupported | Bracketing under discontinuity: convert the Rigorous publication into a named refusal. c34 options remain valid as choices OF refusal mechanism. |
| B-02 (SHC-180/O1) | Real limitation → Unsupported | Off-sample mass / subnormal panels: absence or warning instead of Converged+trustworthy=1. Generalized mass guard is the refusal mechanism. |
| B-03 (cluster 104/144/163/113/142/143) | Real limitation → Unsupported | Indeterminates and out-of-domain values are real mathematical limits: harmonize ALL sites to refusal (queued as CLUSTER-harm in TODO). Central-vs-local wiring stays with mesa D4. |
| B-04 (null substitution, SHC-159/153) | Defect → Fix | Parity/abort defect: harmonize to named refusal like the sister face. Queued (BUG-null-subst). |
| B-05 (node_invariants family) | Defect → Fix | Malformed input must be refused (named). The central-vs-local choice stays with mesa D4, but the minimum is refusal under either architecture. |
| B-06 (SHC-169) | Defect → Fix (lean: refusal) | Silent drop never acceptable; typed refusal until full publication is designed. |
| B-07 (SHC-178-i/ii) | Defect → Fix | (i) false verdict without signal → truthful classification after assembly; (ii) assembly ≥ 1e12 is a real numerical limit → typed ResourceLimit refusal (fits DIR-8). |
| B-08 (SHC-173 bare catalog names) | Real limitation → Unsupported (lean) | Parenthesis-less notation is a capacity choice; named refusal + diagnostic. Devotional acceptance only with a demand trigger. |
| B-09 (SHC-174 text integer ceiling) | Real limitation → Unsupported | The 32-bit ceiling stays; add honest diagnostic (reason + column). Parser bignum support deferred behind a trigger. |
| B-10 (SHC-187 symbol escaping) | Defect → Fix | Output must round-trip OR be refused at emission: escaping or refusal for non-grammar-safe names. Silent raw output is insufficient under DIR-8. |
| B-11 (SHC-171 ±0 parity) | Defect → Fix | Internal consistency: the coupling declared in the header must hold. Canon slice; not an expansion. |
| B-12 (SHC-168 bridge single-pass) | Defect → Fix (lean: refusal) | Documentation alone is insufficient: normalize to bounded fixpoint (Gate-1 measured zero pins broken) OR refuse chained applications that leave a stale parameter. |
| B-13 (SHC-158 guard collapse) | Real limitation → Unsupported | Publishing a false hypothesis without signal → refusal/absence for ALL predicates on collapse (flip-ready pin exists; DIR-8 confirms refusal). |
| B-14 (SHC-110 ODE self-consistency) | Defect → Fix (lean: refusal) | Prefer refusal / downgrade-to-unverified OVER publication under questionable residual self-consistency. |
| B-15 (parser.c:439 stale message string) | Defect → Fix | Runtime message lies about the catalog → update to measured truth (sweep message tests first). |
| B-16 (ABSTRATAS-S2b debt) | Investigate | Registered debt without full repro; investigate when the abstract zone is touched. |
| Performance residuals (SER-HANG i–iii) | Real limitation (declared) | Keep as documented cost limits; optimization only with a consumer trigger. |
| working_digits default 16 > clamp 15 | Defect → Fix (minor) | Decide which side holds the original intent and align. |
| O5 (refuted claim) | — | No action; precedent of self-criticism via independent executor measurement. |

## Section 1 — OPEN defects (ordered by measured severity)

### B-01 · SHC-179 — tight bracket near a pole on one side leaks "Converged/Rigorous/trustworthy=1" on an equation with NO root (new S1)
Bracket `[1/3 − 10^−k, 1]` (width ≈ 1, only ONE endpoint near the pole) makes the four-endpoint cap exceed any attainable residue, so `find_root_bracketed` publishes Rigorous with no root existing (k = 16/18/20 measured; f(w) ≈ 3.4e15–5.1e15 ≠ 0, verified with exact Fraction). k ≤ 15 refuses, but only by probabilistic magnitude luck. Symmetric tight brackets close accidentally (the pole lands exactly at mid and is not sampled). Distinct from F1 (different mechanism; F1 fixed in `626c8ea`). Evidence: `tmp/briefs/reports/shc_cycle_034_residual_surfaces_map.md` (options with costs). Correction path: BLOCKING A (owner option choice).

### B-02 · SHC-180/O1 — the mass guard closes instances, not the class: one single non-zero sample disables it (S1/S2)
`nintegrate_black_box` with mass hidden off-sample publishes `Converged 0±1e-15 trustworthy=1` against true value 2e-3 exactly (evals = 5, all zero). Measured by qa-s1fix: Gaussian coefficient −300 → ONE non-zero sample disables the `zero_span/saw_nonzero` guard → publishes 0±1e-15 vs truth 0.10233 (14 orders above the bound); coefficient −2900 (subnormal panel) → 0.03291. Same class as SHC-176 (fixed at its instances in `9b4d7cd`) reached by trivial parameter variation. c34 class verdict: disabling the guards reopens the whole matrix to pre-fix behavior (total parity, ablation). Evidence: shc_cycle_034 + tmp/qa-s1ffre/. Correction path: BLOCKING A.

### B-03 — definedade cluster: indeterminate publications inconsistent across layers (S1 candidate on mainline)
- **SHC-104:** `kMulZero` (src/engine/rules.cpp:102-131) publishes 0·(±∞ / complex-infinity / indeterminate) = 0. The DEC-13(a) guard covers only negative-literal Pow; Extended factors escape. Triple corroboration: sympy (0*oo = nan) · the house itself (`equivalent(mul(0,+inf),0)=FALSE` — the motor REFUSES what the rule PUBLISHES) · reachability via public factories + extreme_for(). Zero tests pin the case. Hardening ~5-10 LOC estimated, but DEC-13 governs the rule.
- **SHC-144/163:** `fold_pow` doubles pow(0,0)→1 and integrate publishes Closed x+C; definite [0,1] → Closed 1. This launders 0⁰≡1, which the oracle itself refuses (equivalent(z00,1)=F; simplify preserves it). Guard-138v2 `carries_div_zero_atom` catches pow(0,−k) but NOT pow(0,0) — asymmetry on the same ∫c dx line. Leg-1 structural compares already-folded sides (bypasses the oracle by leg order). Flip-ready pin `kClusterDefinedLandado`.
- **SHC-113:** simplify publishes 0·x⁻¹→0 without a guard (BUG-21 comment site) while the engine sister refuses and equivalent does not prove even under {nonzero x}. Leak specifically at zero numerator (not S1: correct value at x≠0; target = intra-house inconsistency).
- **SHC-142/143:** `series(log(x²−1) − log(x−1), ·, 0)` publishes `x − x²/2 + O(x³)` because the fold cancels log(-1) − log(-1) BEFORE the coefficient gate sees anything; the contract says "real series" and limits refuses the same expression. Iterated `∫₀¹∫₀ˣ dy/(y−x)dx` publishes ConditionalUnchecked CARRYING log(-1) (staged fallback ignores CAL-001/DEC-55; XDO-03 only catches bases collapsing to literal zero).

Evidence: reports c16/c18/c24/c28 + TSVs. Correction path: BLOCKING A #1 — posture CLOSED by DIR-8 (refusal beats publication): harmonization queued as CLUSTER-harm. c30-b measured that the canonical layer ALREADY encodes the sound policy (`rat_pow_integer` → nullopt) that the engine does not consult: remaining work is contract + wiring, not capacity.

### B-04 · SHC-159/153 — null substitution aborts the process under the default profile; top-level face is silent
Null inside the tree leaks a reject through the pure face of `substitute` → ABORT exit=127 measured under NO_EXCEPTIONS. Null at top level is silent and indistinguishable from a result. Null source → no-op. Sister `replace_part` refuses upfront with a named refusal for the same input (hardening asymmetry registered). Same choke-point for 6 overloads. Evidence: reports c26/c27. Correction dispatchable WITHOUT arbitration (harmonize to the existing named-refusal family): TODO small queue, BUG-null-subst.

### B-05 — node_invariants family: factories/guards lack a second line of defense (robustness; potential S1 in release builds)
- **SHC-044:** rules.cpp :139/:151-152/:197/:206 index args[0]/args[1] UNGUARDED (sister trig_zero:187 guards). Malformed nodes are constructible through public arity-permissive factories (make_fn(kind,{}) / rebuild, nodes.cpp:62-66). Literal RED: assert '__n < size()' rc≠0 (never a value publication); in release without _GLIBCXX_ASSERTIONS it could become a silent out-of-range read = POTENTIAL S1.
- **SHC-105/B05:** special_zero_rule:208 indexes args[0] unguarded (abort rc=127 via public make_fn(Log,{})); **malformed Pow arity-3 publishes `x` DISCARDING args silently** (publication-wrong-value adjacent); node_invariants_hold DETECTS these but the motor does not consult it.
- **SHC-154:** `Index{Position,0}` / `{FromEnd,0}` / negative POD bypasses the validating factory → OOB read order[-1] (assert measured; Release = UB; 3 modes measured); asymmetry vs the local guard the SHC-150 fix gave replace_part.
- **GAP-AW:** rebuild(Rational,{x}) publishes dump-"0" (arg drop → plausible literal value; DEC-56 gradation closest to S1 of the class).
- **SHC-131:** central-detector holes: relational arity (binary EvNot passes VALID); negative Derivative order ({1,-2} passes VALID).
- **Hard data c30-a:** ablating the 2-LOC central null guard in push_operand ⇒ ctest 29/31 plus 2 DISTANT SEGFAULTs (contract_api_shape, usage_scenarios) ⇒ ~18 factories × 20 call sites depend on a 2-LOC choke-point with no second line of defense.

Evidence: reports c07/c16/c21/c26/c30. Correction path: BLOCKING A (mesa D4: central guard reusing detector rules ~40-60+10-20 EST, blast radius 28 rebuilds in 8 TU vs local guards 15-30 EST + permanent divergence).

### B-06 · SHC-169 — `solve_values` silently drops unknowns beyond the first (S2 masking; possibly the most damaging card of the solver zone)
Complete 2×2 system → row size=1 `[3/2]`; y→1/2 vanishes without any channel. The header promises each unknown (verbatim: "cada incógnita"); find_instance delivers two; with_status/status=Values (DEC-15 does not cover the column). Zero pins covered the case. Flip-ready pin exists (tests/solver_systems_multi_test.cpp new runner; option A publish-all / option B typed refusal). Evidence: report c29. Correction path: BLOCKING A (DIR-8 lean = option B).

### B-07 · SHC-178-i/ii — overflow × status-channel classification lies at the borders (S2 class)
(i) ∫₀¹⁰⁰⁰ e^x dx is CONVERGENT but classified Diverged + InvalidArgument due to inf-in-double at the border — a false verdict without signal (excessive refusal that lies about the cause). (ii) ∫₀² 1e12·x → Converged/failure=None with a ZEROED-DEFAULT payload (assembly ≥ 1e12 absent without lowering status — classify-before-assemble at integrate.cpp:404-406; conservative direction, but the status claims more than is marked). Flip-ready pins (`kPrepMesa3Landado`, tests/calculus_integral_series_test.cpp). Evidence: report c33 + qa-s1ffre O-series. Correction path: BLOCKING A (option A post-assembly honest channel / option B typed resource-limit pre-assembly / combined per site).

### B-08 · SHC-173 — a bare catalog name following a factor without "(" becomes product-symbol with NO diagnostic (S1-class dual-read; DEC-49-Q2)
`sin x` → mul(sin,x); `abs -3` → abs−3; `log 10` → log·10. End-to-end through the real adapter: `diff("sin x","x")` publishes "[exato] sin" (parenthesized control gives cos(x), green). Outside documentary coverage (grammar.md does not cover bare forms); ZERO tests pin the behavior (free field for arbitration). Honest dual-read: grammar-consistent = documentary gap vs devotional notation = S1-class (if the user expects the derivative of sin x). Flip-ready pin (ui/tests/test_parser.c; macro SMU_PREP_SHC173_LANDADO). Evidence: report c31. Correction path: BLOCKING A (DIR-8 lean = named refusal + diagnostic).

### B-09 · SHC-174 — text-layer exact-integer ceiling = MinGW LONG_MAX 32-bit: refusal without reason/column (lying diagnostic + reach gap; DEC-49-Q1/Q3)
`2147483647` OK / `2147483648` → INVALID_ARG with NO reason or column; op_eval discards err_cat; UNKNOWN_NAME used incorrectly for numeric overflow. The lib stores bignum natively ⇒ REAL reach gap: scaled coefficients of SHC-146 (the landed p|a₀/q|aₙ theorem requires them) exist today and the text layer cannot express them. DEC-49 Q1/Q3 half-implemented + complete Q0–Q7 table line-by-line (report c31 §3a). Flip-ready pin (ui/tests/test_parser.c). Correction path: BLOCKING A (DIR-8: ceiling stays + honest diagnostic).

### B-10 · SHC-187 — Symbols/Extended emit raw text without escaping → silent divergent reparse (DEC-56 / mesa D17)
Measured with the existing consumer (ui): `symbol("a b")` reparses as MUL(a,b) silently; `"a+b"` → Add; `"(x)"` → name lost; `"complex-infinity"` → SUB. The 3 divergent cases of c31-B3 (+infinity→SYM / indeterminate→SYM / 3+4i→Add/Mul-equivalent=F) HAVE analogs in the lib EMISSION layer reproduced with an independent harness ⇒ the ui boundary is NOT the isolated home of the class. Evidence: report c36. Correction path: BLOCKING A (canonical escaping / typed refusal / document+warning; DIR-8 prefers refusal or escaping over silent raw).

### B-11 · SHC-171 — intra-layer parity broken at ±0 (expr_equal=false × structural_order=0)
Numeric ±0.0 payload: `expr_equal=false` BUT `structural_order=0`, breaking the coupling the header itself declares (equivalence.hpp:52-54 vs equivalence.cpp:123). Dedup-via-order merges ±0; dedup-via-== keeps both ⇒ observable inconsistency depending on the dedup path. Flip-ready pin (`kShc171ParidadeLandada`, tests/equivalence_100_test.cpp). Direct input to SHC-100 canon (c). Evidence: report c30 §3-c (9-pair parity table). Correction path: BLOCKING A (canon slice or standalone ±0 slice).

### B-12 · SHC-168 — vector bridge gr-X03 inherits UNDECLARED single-pass where the solver delivers chained forms (stale-k without channel)
Trig Complete generators publish `x → arccos(1) + 2π·k` with a free parameter; merging {gen, k→1} and applying through the bridge leaves k STALE without any channel (measured in 7 families + synthetic chain + guarded bridge). Honest symmetry: single-pass aligns with Wolfram/sympy parallel semantics (source cited at solve.hpp:10) — the gap is the absence of declaration + collision with the house's fixpoint sister. Gate-1 MEASURED (c29): normalizing to bounded fixpoint ⇒ ctest 31/31 GREEN on the ablated tree, ZERO pins broken; decision residue: node budget (x→x+1 inflates 32 levels uncapped) / oscillation parity in cycles / lockstep of the 3 sisters / additive header text. Flip-ready pins (tests/solver_funnel_c29_test.cpp). Evidence: report c29. Correction path: BLOCKING A (**mesa D6** — numbering distinct from the owner queue where D6 = the exact_sqrt move). DIR-8: documentation alone insufficient → normalize-fixpoint (measured safe) OR refuse chained applications leaving a stale parameter.

### B-13 · SHC-158 — Guarded channel collapse publishes a FALSE hypothesis without signal (S2 masking)
`Positive(x−1)` + `x→1` publishes positive(add(1,mul(-1,1))) = Positive(0), a false hypothesis, WITHOUT signal. Collapse exists only for Nonzero; the generalizable infrastructure (canonical_polynomial) exists but the collapse guard does not generalize; contrast-Nonzero untouched; guard-138v2 symmetry noted. Flip-ready pin (`kShc158ColapsoLandado`). Evidence: report c28. Correction path: BLOCKING A (refusal/absence for ALL predicates on collapse; DIR-8 confirms the refusal stance; linked to cluster/B-03).

### B-14 · SHC-110 — DirectIntegrate/Separable publish self-consistent solutions REFUTED in a known case (severity delegated to owner)
No purity validation of the dependent (sisters SpecialODE/ConstantCoefficients DO validate). Auto-detect classifies y''=y and publishes C₁+C₂x+x²·y/2 with residual_verified=1 — sympy counterexample measured (e^{±x} is not the solution). Formally SELF-CONSISTENT under the house's opaque residual semantics ⇒ the auditor did NOT classify S1 (rule: neither inflate nor soften). If the owner classifies as published-wrong-value ⇒ S1 core-path max priority; if accepting current semantics as contract ⇒ downgrade to missing-validation gap. Evidence: report c17 (base ba34044). Correction path: BLOCKING A (DIR-8 lean: prefer refusal/unverified).

### B-15 · parser.c:439 — runtime MESSAGE string literal "confirmed catalog" stale (runtime output lies; outside the comment-only scope of 175b)
Finding of the [SHC-175b] sweep: NOT a comment (it is a runtime message string); changing it would be a behavior change ⇒ came to the mesa (comment-only respect recorded in 1faec8f). Current catalog state measured by 175b: fn_kind_of accepts 24 names total (16 catalog + ==/!=/</>/and/or/not/O-BigO); the text door produces only NUM/SYM/FN/NEG/ADD/MUL/DIV/POW/EQ/LIST ⇒ Lambda/Apply/Hold/Derivative/RootOf/Extended/Piecewise/Inactive/Complex/Numeric UNREACHABLE by text. Correction path: BLOCKING A minor (update string to measured truth; sweep message tests first).

### B-16 · ABSTRATAS-S2b — rebuild_node loses fn_identity on rewritten children (living debt registered by the front)
Symmetric odd-integrand → 0 gate landed (`adfea56`). Living pendence registered: rebuild_node loses fn_identity on rewritten children. Details in the old register (TODO_old §COR). Classification: registered debt (no full repro at this date) ⇒ investigate when the abstract front touches the zone.

## Section 2 — declared PERFORMANCE residuals (not regressions; honest cost registered)

- **SER-HANG residuals** (arcsin/arccos Taylor lot landed `b5bbdfc`, QA-approved redelivery): (i) products of DISTINCT non-monomial bases remain super-exponential (`((1−x²)²)^k` rc=124 both pre and post; new optimization candidate if a consumer asks); (ii) `tan(x²)` o12 ≈ 97 s even with collection (high-order composite trig families stay heavy); (iii) conservative guards DENY collapse when the base is not strictly positive rational at the point (irrational, zero, negative, centers out of domain) → performance returns to the pre-lot regime (correct honest refusal; declared speed cost). Derived canonical rule: collapse when b(point) strictly positive OR integer exponent; indeterminate branch ⇒ ABSENCE; never a false value. OPEN FOLLOW-UP S5 (documentary): the guard comment describes "constant sign near the point" while the code tests sign AT THE POINT — sufficient for analytic bases; for Fn inside the nest safety comes from the SUBSEQUENT REFUSAL, not a sign proof; align comment or prove the neighborhood (non-blocking; no false case published).
- **working_digits = 16 > own clamp (≤ 15)** ⇒ every default call emits a warning (OBS-a c33; correction requires deciding which side holds the original intent ⇒ BLOCKING A minor).
- **Build time LTO +95% on x86** (neutral on xtensa; MinGW-LTO broken irrelevant — gate is COFF without LTO; SZ-P1 registered).

## Section 3 — FIXED today (2026-12-16; permanent after gate+QA — details/older history in TODO_old §1.1)

| Bug | Fix | Commit(s) | Verdict / permanence |
|---|---|---|---|
| Bisection published an exact-false root when f(mid)=0 exactly (witness-local was the FUNCTION VALUE 0; the lot-original residue gate CERTIFIED the defect because cap ≥ residue) | witness publishes the POSITION (mid) | `626c8ea` (F1) | qa-s1ffre APPROVED (sabotage negctl pins fail 4; verify_ff 16/16 SOUND post / 13/13 UNSOUND pre) |
| Pole-flip: witness RIGOROUS without an existing root (f=1/(x−1/3) → witness ≈1/3, f(w)=6.8e15) | substitution-of-witness in the ORIGINAL equation before labeling ⇒ Bound Unknown + GoalNotReached + InvalidArgument | `9b4d7cd` | PAR permanent (qa-s1fix + qa-s1ffre) |
| Sub-flow quadrature published Converged ±1e-15 with mass outside the bound (Gaussian √(π/10000) → 0±unit) | mass guard zero_span/saw_nonzero on the expression face ⇒ typed absence; fast path preserves literally-zero integrals | `9b4d7cd` | PAR permanent (class residual = O1/B-02 above) |
| SILENT truncation of replace_all/levels (nodes=1023 without signal while rewrite() reported ResourceLimit) + inconsistent domain_error class + false documentary claim | named refusal at the stop-point + canonical class reject_overflow (4 sites) + comment/pin corrected | `9928470` + `5667dad` | PAR permanent (qa-s152 RETURNED → ff APPROVED) |
| replace_part swapped ALL positions of shared NodePtr (violates unique-substitution contract patterns.hpp:150) | position-addressing during traversal + parity Position(n) ≡ FromEnd(size+1−n) ≍ legacy(n−1) + POD-OOB bonus → named refusal (154 intact for arbitration) | `1998ba0` + `70489dc` + sync `4ff1b23` | permanent (qa-s150 APPROVED 50/50) |
| Rational-root theorem INCOMPLETE (p|a₀ only; q|aₙ missing → false 'PROVED' Irreducible for 2x³−x²+2x−1=(2x−1)(x²+1)) + later combinatorial cost of ABSENCES (~250× default-solve) | complete ±p/q via scaled_leading_local + dedup by reduced fraction (set<Rational>; ~11× release-parity) | `8071ab3` + `ce168ed` | PAR permanent (qa-s146 + qa-s146ff APPROVED) |
| 17th argument/item → return -1 without fail() → SYM_ERR_SYNTAX lying about the cause (SYM_ERR_SIZE exists, does not fire) | fail(SYM_ERR_SIZE, "too many arguments/items (limit exceeded)") at the 2 loops (TU sweep confirmed the only 2 sites of the class) | `fe3d516` | permanent (dual-project gate green) |
| format_fixed exact path collapsed magnitudes ≥ floor(U64_MAX/10^d) to ZERO silently (E2E: evaluate_numeric(exp(35)) → ~0.000000 vs 1.586e15; comment "covers up to 1e18" FALSE; generalizes to to_string(d)) | scale guard at origin + comment corrected + parameter generalization | `47ae900` | **PERMANENT** — qa-s186 APPROVED-WITH-NOTES (tmp/orch-integration/qa-s186/VERDICT_qa_s186.md; harness verify_s186.sh ALL PASS): E2E closure, parity between callers, 19-value drift-zero corpus byte-identical, negctl reproduces collapse RED on BASE, sabotage sensitivity proven, hygiene clean. Notes: F-1 weak assertion `shc186_guard_d18_e_drift_zero` (`find("?") \|\| size()>4` cannot fail; its 1e30 case exercises the pre-existing range gate) — hardening queued; F-2 boundary off-by-one sabotage passes delivered suite (harness detects; one added pin recommended at the float-product == 2⁶⁴ window value); F-3/F-4 informational (imprecise ablation pointers; pre-existing rules.cpp warning). Severity label S1-vs-S2 RESERVED TO OWNER (defect evidentially supports S1 class; nothing applied silently). |
| rat_gcd coefficient explosion (products of integer polynomials) | integer primitive post-divrem (anti-coefficient-explosion) | `5df84b7` | permanent (qa-perf APPROVED drift-zero sha256-identical ×4 files) |

## Section 4 — collisions / addenda (informational)

- **SHC-130 addenda (c36):** string collisions MEASURED: symbol("+infinity") ≡ PosInfinity and symbol("indeterminate") ≡ Indeterminate on well-formed nodes (+2 read derivatives, labeled). Related class B-10 (escaping / mesa D17).
- **SAB-B note (qa-s1ffre):** under artificial sabotage B (publishes hi) a c34 suite hangs AFTER detection — artificial binary, nothing to do with source (registered honestly in the verdict).
- **O5 REFUTED (prep lot 3):** the "bound missed 14×" claim does NOT reproduce at HEAD (measured gap 5.35e-16 ≤ bound 1e-15, ratio 0.535 — the bound COVERS the truth; the "14×" was an invalid comparison against TOTAL mass ignoring tail [−∞, 0.45] ≈ 1.36e-13 excluded by domain; the [0,10] variant today returns honest absence — vacuity killed by the landed 176 guard). Registered as precedent of self-criticism via independent executor measurement; hard-pin-green-today in tests/calculus_integral_series_test.cpp.

*End of the bug register. Newly measured defects enter here with sequential B-nn ID (cross-reference SHC card / audit report); permanent corrections migrate to section 3.*