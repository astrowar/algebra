# Fragment — BATCH alg-abort (SHC-195 + SHC-196 + owner ESP32 narrowing), ONE gate, ONE QA cycle

Executor: exec-alg-abort. Base at dispatch: `fdbcbe0`. Scratch: `tmp/exec-alg-abort/`.
Language: English per docs/mission_rules.md. Severity classification reserved to owner/QA; this
batch implements reporting honesty and bounded work only, no policy decisions.

## Members and commits (sub-step commit policy honored; each logically atomic-revertable)

| member | card | commit | paths staged (explicit, re-checked per file) |
|---|---|---|---|
| 1 | SHC-195 interruption-honesty channel for factor() | `a6ca9fa` | include/symmath/algebra/factor.hpp, src/algebra/expand_factor_detail.{hpp,cpp}, src/algebra/factor.cpp, tests/algebra_expand_factor_test.cpp |
| 2 | SHC-196 budget guard for rational-root divisor enumeration | `6301d5d` | src/algebra/expand_factor_detail.cpp, tests/algebra_expand_factor_test.cpp |
| 3 | Owner ESP32 narrowing of kMaxFactorDegree/kMaxRootCandidates to long (+ test-function length hygiene) | `59c8a94` | src/algebra/expand_factor_detail.cpp, tests/algebra_expand_factor_test.cpp |
| gate follow-up | api_symbol_coverage corpus fix (orchestrator finding 1) | `5a69217` | tests/api_shape_test.cpp |
| gate follow-up | both factor_report overloads exercised (orchestrator finding 1 completion) | `f87a3ae` | tests/api_shape_test.cpp |

Zero public surface change beyond the additive DES12-F siblings `factor_report(Expression)` /
`factor_report(Expression, Assumptions)` returning the existing `FrontierReport` type (no new
public class invented; precedent pattern reused). Protections honored: src/calculus/integ_detail.cpp
untouched by this batch; simplify.cpp indeterminate sites and engine rules untouched; no stop
condition was hit.

## Member 1 — SHC-195 [RED → GREEN]

RED (pristine `fdbcbe0` library, probe `tmp/exec-alg-abort/probe_red.cpp`, evidence
`red_evidence.txt`): W-A09 factor(1.024e19·x²−9) returns the input although (3200000000x−3)(3200000000x+3)
factors exactly; W-A11 factor((x−4000000000)²) expanded returns the input in 0.2 ms; W-A13
factor(x²+963761198399x−963761198400) returns the input in ~6 ms. No report channel existed
(factor.hpp declared pure APIs only; verified by grep).

GREEN (`green_m1_evidence.txt`, probe `probe_green_m1.cpp`): all three audit cases plus a degree-ceiling
case now return FrontierReport with FailureKind::ResourceLimit and named literals
`coefficient_outside_long_long` / `root_candidate_cap_exceeded` / `degree_ceiling_exceeded`;
normalization absence names `outside_polynomial_domain` (InvalidArgument); completed scans of
irreducible inputs stay class-L (failure None). Pure-API byte identity pre/post fix proven by
diffing rendered outputs on the audit case set (`base_results.txt` vs `post_m1_full.txt`: empty diff).

Byte-identity constraint: existing successful calls unchanged — the reason channel is an optional
out-parameter (default nullptr) mirroring the existing `bool* truncated` convention; control flow
and every legacy return value untouched (suite green, drift-zero corpus below).

## Member 2 — SHC-196 [RED → GREEN]

RED (`red_m2_evidence.txt`, probe `probe_red_m2.cpp` under timeout wrapper): k²x²−9 ladder top
(coefficient 1e18) spins 6201 ms consuming no CanonBudget unit and reports failure=None
(completed search). Additional measured discovery during the fix: the pinned ALG-BUDGET adversarial
golden ∏(2^ix−3^i) already hid a 7473 ms hidden divisor spin pre-fix (constant term 3³⁶; probe
`probe_multifactor8.cpp`) — the exact defect class, previously invisible to budget accounting.

Design decision (discover-don't-assume, measurement-driven): charging the SHARED CanonBudget
(kDefaultBudget 65536) was measured to refuse previously-completing pinned cases, because strict
legacy nesting order forces a full q-list drain (≥262144 trial divisions for leading coefficient
2³⁶) before p advances. Therefore the enumeration runs LAZILY INTERLEAVED with candidate testing
(`DivisorCursor` emits divisor pairs in exactly the legacy triangular order, one unit of a dedicated
declared account per trial division) against its own ceiling `kDivisorEnumerationUnits = 2^20`
(TU-local constant; tunable policy knob reserved to owner). Consequences:

- Completed scans byte-identical (emission order preserved ⇒ root discovery order unchanged).
- Interrupted scans yield structured named refusal `divisor_enumeration_over_budget` through the
  ALG-BUDGET-PARTIAL truncation channel plus the SHC-195 abort-reason channel.
- Documented divergence class (unpinned, strictly more correct): a true root that exists behind
  what would formerly have been a cap abort is now discovered before crossing. The W-A13 audit case
  therefore COMPLETES post-fix with the exact factorization (x−1)(x+963761198400), independently
  proven by audit ABL-2; its pin was migrated from refusal to completed-scan reconstruction with
  rationale recorded in the commit message. The cap keeps verdict-equivalence over generated
  prefixes (prefix sizes never exceed final list sizes) and its literal `root_candidate_cap_exceeded`
  is preserved by a crafted deterministic pin (1440x²+x−720720; discriminant non-square so no root
  precedes the crossing).

GREEN (`green_m2_evidence.txt`): SPIN-1e18 goes from 6201 ms reported-as-complete to ~51 ms named
refusal; CONTROL x²−5x+6 unchanged; LADDER-1e12 keeps factoring (ceiling covers it). Multifactor8
golden restored (8 entries; runtime improves from the hidden 7.5 s spin). Suite algebra-expand-factor:
174 checks, 0 failures.

Drift-zero reference (owner directive, cycle-40 corpus): probe `probe_drift_zero.cpp` mirrors the
cycle-40 rational-root families (curated A/B boundary cases + random integer C-family + random
rational D-family; xorshift seed 20261216 identical to tmp/briefs/c40/scratch/probe_c40_rrt.cpp)
routed through factor()/factor_list(); compiled against the pristine pre-batch library and the
post-batch library: 250 cases, EMPTY diff (`drift_pre.tsv` vs `drift_post.tsv`). Cycle-40's solver
probe path itself (cardano_detail) is untouched by this batch by construction.

## Member 3 — owner ESP32 narrowing [behavior-identical refactor]

`kMaxFactorDegree` (512) and `kMaxRootCandidates` (4096) narrowed from `long long` to `long` in
src/algebra/expand_factor_detail.cpp anonymous namespace. Use-site type analysis performed before
narrowing (both use sites enumerated by repo-wide grep):

- kMaxRootCandidates: single use site in `candidate_cap_crossed` casts explicitly to std::size_t;
  value 4096 fits both widths identically; no implicit conversion path exists. Safe.
- kMaxFactorDegree: single use site in `to_dense` compares against a `long long position`; usual
  arithmetic conversions promote `long` to `long long` identically under LP64 and ILP32 (long long
  strictly higher rank than long); both operands signed, hence no unsigned-comparison trap. Safe.

No use-site semantics changed, so nothing was kept at `long long` for safety reasons. rr()/Rational
helpers legitimately keep 64-bit coefficient width and were NOT touched. Public surface unchanged
(TU-local constants; zero references outside the translation unit). Evidence: build warning-free,
suite 174/0, goldens and SHC-195 pins unaffected. Note for the queued consolidated sweep: the other
16 `constexpr long long` small ceilings in src/ remain out of scope here as directed.

## Negctl checks (guard weakened locally, pins proven failing, then restored)

- Negctl-1 (SHC-196 ceiling): `kDivisorEnumerationUnits` set to SIZE_MAX temporarily → suite failed
  exactly the 3 enumeration-ceiling CONTRACT checks ("SHC-196 enumeration-ceiling ..."), restoring
  afterwards returned 174/0. Restored via git checkout; grep confirms `1u << 20` back in place.
- Negctl-2 (SHC-195 wall literal): `coefficient_outside_long_long` literal weakened temporarily →
  suite failed exactly the W-A09/W-A11 named-reason CONTRACT checks; restore returned 174/0.
- Member 3 has no guard to weaken; its contract is behavior identity, evidenced by the drift-zero
  corpus and suite green.

## Gate results (once, after all members; targeted per owner efficiency directive b2c5e75-era rule)

- Pristine snapshot extraction of HEAD (`tmp/exec-alg-abort/gate`, isolates concurrent-executor
  uncommitted working-tree state):
  - ALLOW_EXCEPTIONS=ON: build rc=0, zero C++ warnings/errors; targeted ctest
    `-R "math_algebra|contract|api_|function_length|module_budget|text_boundary|embedded_min"`:
    14/14 passed (includes api_symbol_coverage 610/610, api_surface_signatures, module_budget,
    function_length rc=0, embedded_min).
  - ALLOW_EXCEPTIONS=OFF (NO_EXCEPTIONS embedded path): build rc=0, ZERO compiler warnings; same
    targeted ctest filter: 14/14 passed.
  - Earlier FULL ctest run (pre-directive, exceptions profile): all suites green except
    function_length, which failed solely due to a concurrent executor's committed
    tests/core_format_test.cpp:126 hunk (HARDEN-s186 family, outside this batch's zone); that
    violation was resolved by its owner shortly after and live `function_length.py --check` is rc=0.
- tools/function_length.py --check: rc=0 on live tree; baseline-diff attribution proves this batch
  adds ZERO new violations (an early 46-line test function of mine was split into helpers in 59c8a94
  before landing).
- Repo-wide golden/reference/task-list proof: per-commit name-only listings of all five commits show
  hits = 0 for golden/corpus/reference/cases_/docs-TODO patterns (loop output recorded in session);
  staging was path-explicit throughout; agents.txt and src/calculus/integ_detail.cpp (concurrent
  executor territory) never staged by this batch.
- API appendix order note consumed: canonical sequence inventory-first (D), surface-last (E); both
  checks green on the snapshot without any regeneration action from this batch.

## Module budget delta declaration (directive 6)

- Artifact: libsymmath.a; Target: symmath (+ downstream test executables); Toolchain: winget UCRT
  mingw64 bin/c++.exe (MinGW Makefiles generator); Flags: CMake default (no CMAKE_BUILD_TYPE set for
  the measurement builds; probes additionally compiled -O1 separately, not part of the library).
- Measured deltas (pristine fdbcbe0 build vs batch HEAD build, same configuration):
  - expand_factor_detail.cpp.obj .text: 102088 B → 103904 B (+1816 B)
  - factor.cpp.obj .text: 58492 B → 59952 B (+1460 B)
  - libsymmath.a archive size: 37953190 B → 37963048 B (+9858 B, includes debug/relocation noise)
  - module_budget.sh --check: PASS on both profiles at package time.
- Runtime effect: worst-case rational-root scan bounded to O(2^20) trial divisions per stage plus the
  CanonBudget candidate horizon; measured audit hazard case drops from seconds-scale spin to tens of
  milliseconds with a named refusal. Ordinary-path overhead: negligible (cursor bookkeeping only).

## Open items for owner/QA (nothing blocking)

1. `kDivisorEnumerationUnits = 2^20` is a declared policy knob: raising/lowering it trades off
   largest-enumerable coefficient (~1.1e12 today) against worst-case host/embedded time. Reserved to
   owner per severity/policy reservation.
2. The W-A13-class divergence (root behind former cap now discovered) changes pure factor() output on
   previously-incomplete inputs from identity-fallback to exact factorization; strictly more correct
   and unpinned, but flagged explicitly for the adversarial reviewer.
3. multifactor8 golden still completes in ~4.4 s (down from hidden 7.5 s): remaining cost is
   per-stage q-list climbs inherent to the legacy nesting order; a future performance card could
   relax ordering under a completeness argument. Not in scope here.