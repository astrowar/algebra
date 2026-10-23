# ALL_TESTS_CATALOG.md — Complete Test Inventory

Every test in the repo, file by file, for two purposes:
1. **Duplicate detection** — the same expression/pair is asserted in many
   places; Section 4 maps every cross-file recurrence.
2. **Undiscovered modules** — Section 6 maps each `include/algebra/*.hpp`
   to the tests that exercise it, and lists what is untested.

> Companion file: `MATCHING_TESTS_CATALOG.md` already contains the full
> 180-row breakdown of the pattern-matching suites (#1–#30, PM-001–100,
> S01–S50). This file covers *everything else* and cross-references it.

**Scope:** 2 test binaries, 50 `.cpp` files (plus the API-gate TUs CMake generates), 3 shared harness headers.
`expression_tests.cpp` and `equality_tests.cpp` are drivers (`main`), not
tests. All 48 real test files are wired into `CMakeLists.txt`.

---

## 1. Module inventory

### 1a. `algebra_tests` — expression engine (19 files)

| File | run_*() | IDs / ranges | # checks | Status |
|---|---|---|---|---|
| `expression_tests.cpp` | (driver) | — | 0 | main only |
| `expression_evaluate_tests.cpp` | run_evaluate | — | 4 | |
| `expression_simplify_tests.cpp` | run_simplify, run_sqrt_fold, run_domain_guards | (unlabeled) | ~74 | R27 + R29 groups added (2026-10-23) |
| `expression_simplify_low_tests.cpp` | run_simplify_low | SL | 47 | new 2026-10-23: the structural pass, R29 |
| `expression_expand_tests.cpp` | run_expand | E6-03/06/11 | 30 | R27 + R29 groups added (2026-10-23) |
| `expression_match_tests.cpp` | run_match | #1–#30 | 30 | see MATCHING_CATALOG A |
| `expression_derivative_tests.cpp` | run_derivative | (unlabeled) | ~57 | |
| `expression_factorial_tests.cpp` | run_factorial | (unlabeled) | 14 | |
| `expression_numeric_tests.cpp` | run_numeric | (unlabeled) | 16 | `TEST_ASSERT` (live under `NDEBUG`) |
| `expression_overflow_tests.cpp` | run_overflow | E2-01..E2-10 | ~14 | |
| `expression_collect_factor_tests.cpp` | run_collect_factor | E6-07/08/09/12 | 18 | R30 group added (2026-10-23) |
| `expression_solve_tests.cpp` | run_solve | E9-01..E9-06 | ~25 | |
| `expression_tree_tests.cpp` | run_tree | ET-01..07, 07b, ET-pre | 12 | |
| `expression_canonicalize_tests.cpp` | run_canonicalize | CA/CAN/DOM/PROP | ~28 | |
| `expression_systems_tests.cpp` | run_systems | S-01..S-29 | 29 | |
| `expression_trig_tests.cpp` | run_trig | TR-01..TR-10 | 16 | |
| `expression_formula_tests.cpp` | run_formula | A/S/T/P/D (27) + **PV** (R31) | 100 | matches 27-row CSV; A04b (R26) and the PV multivariate-division suite (R31) added 2026-10-23 |
| `expression_simplify_100_tests.cpp` | run_simplify_100 | EX01-01..EX10-10 | 100 | 47/100 pass (2026-10-14) |
| `expression_match_200_tests.cpp` | run_match_200_p0 | PM-001..PM-100 | 100 | see MATCHING_CATALOG B–F |
| `expression_match_stress_50_tests.cpp` | run_match_stress_50 | S01–S50 | 50 | see MATCHING_CATALOG G–K |
| `expression_robustness_tests.cpp` | run_robustness | ROB-01..08 | 50 | new 2026-10-22 |
| `expression_value_preservation_tests.cpp` | run_value_preservation | VP, VP-2, AP | 20 | property gate; AP pins the R14 fix, VP-2 the R29/R30 class (2026-10-23) |
| `expression_defensive_tests.cpp` | run_defensive | DEF-01..09 | 222 | new 2026-10-22; DEF-07 (PolyLimits) e DEF-04 (R21) added 2026-10-23; DEF-08 (R24) and DEF-09 (R25) added 2026-10-23; DEF-04 gained the R28 signed-sum round trips |

### 1b. `algebra_equality_tests` — equality engine (22 files)

| File | run_*() | IDs / ranges | # checks | Phase |
|---|---|---|---|---|
| `equality_tests.cpp` | (driver) | — | 0 | main only |
| `equality_structural_tests.cpp` | run_structural | EQ-29 | 2 | P1 |
| `equality_canonical_tests.cpp` | run_canonical | EQ-01..04,23,29 · PL-01 · **CT-01..03** | ~13 | P1/2 |
| `equality_polynomial_tests.cpp` | run_polynomial | EQ-05..10,27,28 · PL-02,11 | ~19 | P3 |
| `equality_domain_tests.cpp` | run_domain | **CT-09..20** · PL-08 · RF-17 | ~18 | P2 |
| `equality_rational_tests.cpp` | run_rational | RF-01..RF-20 | ~16 | P4 |
| `equality_policy_tests.cpp` | run_tier_boundary, run_policy_rp, run_context_consistency, run_other_numeric, run_equals_wrapper | EQ-24 · RP-01..08 · PL-04 | ~25 | P4 |
| `equality_budget_tests.cpp` | run_budget | 6A (reasons/budget/usage) | ~15 | P6A |
| `equality_explain_tests.cpp` | run_explain | PT-01..PT-12 + renderer | ~16 | P6B |
| `equality_trace_tests.cpp` | run_trace | 6C (traces) | ~13 | P6C |
| `equality_certificate_tests.cpp` | run_certificate | 6D (certs) | ~18 | P6D |
| `equality_robustness_tests.cpp` | run_robustness | 6E (RB-01..24) | ~11 | P6E |
| `equality_adversarial_ps_tests.cpp` | run_adversarial_ps | PS-01..PS-28 | 28 | Adv §4 |
| `equality_adversarial_ct_tests.cpp` | run_adversarial_ct | **TAM-01..32** (renamed from CT-) | 32 | Adv §5 |
| `equality_adversarial_cw_tests.cpp` | run_adversarial_cw | CW-01..CW-14 | 14 | Adv §6 |
| `equality_adversarial_cp_tests.cpp` | run_adversarial_cp | CP-01..CP-12 | 12 | Adv §7 |
| `equality_adversarial_bg_tests.cpp` | run_adversarial_bg | BG-01..BG-18 | 18 | Adv §9 |
| `equality_adversarial_ns_tests.cpp` | run_adversarial_ns | NS-01..NS-10 | 10 | Adv §8 |
| `equality_adversarial_mt_tests.cpp` | run_adversarial_mt | MT-01..MT-20 | 20 | Adv §10 |
| `equality_adversarial_rm_tests.cpp` | run_adversarial_rm | RM (per method) | ~18 | Adv §11 |

**Harness headers (3):** `framework.hpp` (shared `test::check`),
`expression_framework.hpp` (expect_* helpers), `equality_framework.hpp`
(+ `equality_adversarial.hpp` for the Phase 6 adversarial `Query`/verify
helpers). Not counted as tests.

**Grand total (measured 2026-10-23):** **986 reported assertions** — `algebra_tests` prints 606,
`algebra_equality_tests` prints 380 — grouped under the IDs in the table above. The +71 over
the R27/R29/R30 measurement is the PV suite (R31, multivariate division and GCD). The
per-file numbers count IDs/rounds, so they sum lower than the emitted lines.
(pattern-matching alone = 180 of them). Re-measured after the R27/R29/R30 commit: the
tables that report through failure counters (`expect_simplify` / `expect_expand` /
`expect_derivative` / `expect_low`) do not emit an `ok:` line each — they still fail the
suite when they break, and the `ok:` line count above includes the 11 R30 `collect`
pins and the 6 new DEF-04 round trips, which do emit one.

---

## 2. Per-file inventory

### `expression_evaluate_tests.cpp` — Evaluate (4)

| # | Input | Expected |
|---|---|---|
| 1 | `1+1` | `2` |
| 2 | `2*3+4` | `10` |
| 3 | `-(-(-1))` | `-1` |
| 4 | `2--1` | `3` |

### `expression_simplify_tests.cpp` — Simplify + sqrt + domain guards (~74)

**Zero/One identities (14):** `x+0→x`, `0+x→x`, `x-0→x`, `0-x→-x`,
`0*x→0`, `x*0→0`, `1*x→x`, `x*1→x`, `-1*x→-x`, `x*-1→-x`,
`x^0→1`, `x^1→x`, `1^5→1`, `0^3→0`.

**Constant folding (6):** `2+3→5`, `2-3→-1`, `2*3→6`, `-(-1)→1`,
`-(-(-1))→-1`, `2--1→3`.

**Like terms / polynomial order (4):** `2+x+x+x*x→x^2+2x+2`,
`3x+2x+x*x→x^2+5x`, `0*x+x→x`, `1*x+0→x`.

**Mul combining (4):** `(2x)(4x)→8x^2`, `3x*x→3x^2`, `2x*x→2x^2`,
`5*(2x)→10x`.

**Neg factors inside a product — R27 (10):** `x^2*-(2x)→-2x^3`, `-(2x)*x^2→-2x^3`,
`x^2*-(2x)*-(3x)→6x^4`, `-x*-x→x^2`, `x^2*-(2x)+x*-(2x)→-2x^3-2x^2`,
`x^3*-(2x)+x^3*-(2x)→-4x^4`, `x*-(2y)+y*-(2x)→-4xy`, `-x*-y+x*y→2xy`,
`x*-(x+1)+2x*-(x+1)→-3·x(x+1)`, `x*-(a/b)+2x*-(a/b)→-3·x(a/b)`.
These are pinned *values*, not shapes: `term_coeff` and `shape_of` used to disagree
about the nested `Neg`, so the same sign was applied twice (`ISSUES.md` R27).

**A minus over a nested sum — R29 (11):** `a-(b-(c-d))→a-b+c-d`, `a-((b-c)-d)→a-b+c+d`,
`a-(b-c-d)→a-b+c+d`, `-(a-(b-c))→-(a-b+c)`, `-(x+(y+z))→-(x+y+z)`, `1-(x+(y+z))→-x-y-z+1`,
`x-(y-(z-w))→x-y+z-w`, `2-(1-(1-(1-x)))→x+1`, `x+-(b+c)→x-b-c`, `x+-(b-c)→x-b+c`,
`3-(x-1)-(x-1)→-2x+5`. The same double-sign rule as R27, reached with nothing but
variables and minus signs: the flattening distributed the minus one level down and left
the inner sum opaque with its own `Neg` inside (`ISSUES.md` R29).

**Fractions / a→a (5):** `3/(x+3)→3/(x+3)`, `x/(x+3)→x/(x+3)`,
`(x+3)/(x+3)→1`, `3/(x+3)+x/(x+3)→1`, `1/(x+3)+2/(x+3)→3/(x+3)`.

**Assumptions (7 + 1 contradiction):**
- `sqrt(x/y)` (no asm) → `sqrt(x/y)`
- `sqrt(1/x)` (no asm) → `sqrt(1/x)`
- `sqrt(x/y)` (y>0 only) → `sqrt(x/y)` *(partial asm must not fire)*
- `1/sqrt(x) - sqrt(1/x)` (x>0) → `0`
- `sqrt(x/y)` (x≥0 ∧ y>0) → `sqrt(x)/sqrt(y)`
- `sqrt(1/x^2)` (x≠0) → `1/abs(x)`
- `log(x/y)` (x>0 ∧ y>0) → `log(x)-log(y)`
- `x` with `x>0 ∧ x<0` → **throws** (contradictory)

**sqrt constant folding (7):** `sqrt(64)→8`, `sqrt(1)→1`, `sqrt(0)→0`,
`sqrt(2)+sqrt(4)→2+sqrt(2)`, `sqrt(9)*2→6`, **`sqrt(4^2)→4`**,
**`sqrt((-4)^2)→4`** *(WL parity: {4,4})*.

**Domain guards (5):** `E3-01 (1/x)/(1/x)` stays Div; `x/x→1`;
`E3-05 0*(1/x)` stays; `E4-12 x-x→0`; `x*y-x*y→0`.

### `expression_expand_tests.cpp` — Expand (30)

Distribution (7): `(2x)(4x)→8x^2`, `5x(x+1)→5x^2+5x`, `(x+1)^2`,
`(x+y)(x-y)→x^2-y^2`, `2(x+y)→2x+2y`, `(x+1)(x+2)`,
`(x-1)(x+1)(x^2+1)+1→x^4`.
Integer powers: `(x+1)^2`, `(x+y)^3`, `(x+1)^0→1`, `(x+1)^1`.
Structural: **E6-03** `(x+y+z)^2` all 6 monomials; **E6-06** `(x+1)^-1`
unchanged; **E6-11** `(x+1)^20` expands without overflow.
Products of powers — **R27** (6): `(x+1)^2(x-1)^2→x^4-2x^2+1`, `(x+2)^2(x-2)^2→x^4-8x^2+16`,
`(x+1)^2(x-1)^3`, `(x+1)^3(x-1)^2`, `(x+1)^2(x-1)^2(x+2)`, `(2x+1)^2(x-1)^2` — each
pinned to the value-correct expansion; before the fix the same inputs denoted a different
polynomial (`(x+1)^2(x-1)^2` came out as x⁴+18x³−62x²+1, `ISSUES.md` R27).
Signs out, like terms merged — **R29** (11): `a-(b-(c-d))→a-b+c-d`, `1-(x+(y+z))→-x-y-z+1`,
`x-(y-(z-w))→x-y+z-w`, `-(x^2+1)→-x^2-1`, `-(x+1)(x-1)→-x^2+1`, `-(x+1)(x+2)→-x^2-3x-2`,
`-(2x+1)(x-1)→-2x^2+x+1`, `-(x+y)^2→-2xy-x^2-y^2`, `x*-(x+1)+2x*-(x+1)→-3x^2-3x`,
`(x+1)(x-1)(x+2)(x-2)→x^4-5x^2+4`, `(x^2+x+1)(x^2-x+1)→x^4+x^2+1`. Before the fix the last
one printed `x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2`: like powers in separate signed chunks,
a sum that does not re-parse to its own value (`ISSUES.md` R28/R29).

### `expression_simplify_low_tests.cpp` — simplify_low, the structural pass (46, new 2026-10-23)

The structural half of `simplify` as an API of its own — flat sums, one sign per term,
factors and powers merged, like terms joined — pinned by shape and by value.

- **a minus moves out of a product (11):** `x*-(2x)→-2x^2`, `-(2x)*x^2→-2x^3`,
  `-(x)*-(-3)→-3x`, `-(-x)*y→x*y`, `2a*(-3b)·(-4c)→24abc`, `x*-(-y)→xy`,
  `(-x)^2·(-y)→-x^2y` (a power keeps its own sign), `x·-(a/b)→-((a/b)·x)`.
- **a minus over a nested sum — R29 (7):** `-(a-(b-c))→-a+b-c`, `-(2+(3-x))→x-5`,
  `a-((b-c)-d)→a-b+c+d`, `a+(-b-(-c-d))→a-b+c+d`, `x-(b+(c-d))→x-b-c+d`,
  `x+-(y+z)→x-(y+z)`.
- **factors and like terms merge (11):** `x*x^2→x^3`, `x^2*(2x)*3x→6x^4`, `x*-(2y)+y*-(2x)→-4xy`,
  `x^2*-(2x)→-2x^3`, `2x+3-x-3→x`, `x^4+2x^3-x^2+4-2x^3+4x^2→x^4+3x^2+4`,
  `(x+1)*(x-1)*(x+2)*(x-2)` untouched (distribution is `expand`'s job), `x*y*2*x→2x^2y`,
  `3x+3-3x→3`, `(x+1)*(x-1)` kept as a product.
- **it stops where a simplifier would start (13):** `sin^2+cos^2`, `tan·cos`,
  `(x+1)/(x+1)`, `exp(x)·exp(-x)`, `x/x`, `sqrt(x^2)`, `2+3`, `-(-x)`, `x^0`, `x·(x+1)/(x+1)`,
  `(-x)^2` — every one comes back unchanged.
- **value preservation, idempotence, depth refusal (4 measured checks):** the whole corpus
  evaluated at four points before and after the pass (structural substitution, so a form
  like `2x` cannot be skipped as it was under the regex oracle in R27); `low(low(e)) ==
  low(e)` printed; an over-`kMaxTransformDepth` tree is refused.

### `expression_derivative_tests.cpp` — Derivative (~57)

Four strings were re-pinned on 2026-10-23: `sin(x)cos(x)`, `exp·sin·cos`,
`(sin(x²)+cos(x³))/(exp(x)+1)` and `(sin x)^cos x` had been pinned to outputs whose sign
was applied twice — `d/dx(sin x·cos x)` = 1 rather than cos 2x. Each new string was checked
against a central-difference derivative before pinning (`ISSUES.md` R27).

- **Basic (20):** d/dx of `x,5,y,x^2,x^3,3x^2,x^2+2x+1,x^3+2x^2-5x+7`,
  product `x*x, x*y, y∂x*y`, quotient `1/x`, trig/exp/log
  `sin, cos, exp, log, sin(x^2), exp(x^2), sqrt(x), sin(exp(x))`.
- **Advanced (33):** deep chains — `sin(x^3+2x)`, `exp(sin(x^2))`,
  `log(exp(x^2+1))`, `sin(cos(exp(x)))`, `sqrt(sin(x^2)+1)`,
  `(x^2+1)(x^3-2x)`, `(x^2+1)/(x^3+1)`, `sin*cos`, `exp*sin*cos`,
  `sin(x^2)*exp(x^3)`, `log(sin)`, `log(sin(exp(x)))`,
  `sqrt(exp(sin(x^2)))`, `sin(x^2+sin(x))`, `exp(x^2 sin(x))`,
  `sin(exp(log(x)))`, `(sin+cos)^4`, `(x^2+sin(x))^5`,
  `(sin(x^2)+exp(x))^3`, `sqrt((x^2+1)^3)`, `sin(sin(sin(x)))`,
  `exp(exp(exp(x)))`, `log(log(log(x)))`, `sqrt(sqrt(sqrt(x)))`,
  `sin(exp(sqrt(log(x^2+1))))`, `(sin(x^2)+cos(x^3))/(exp(x)+1)`,
  `sin*sin*sin`, `(x^2+1)(x^3+1)(x^4+1)`, `exp(sin(cos(log(x^2+1))))`,
  `sin(exp(x^2))*log(sqrt(x^3+1))`.
- **General power rule (4):** `x^x`, `(x+1)^x`, `x^(x^2)`,
  `sin(x)^cos(x)`.

*(See project memory: "34-case advanced derivative benchmark".)*

### `expression_factorial_tests.cpp` — Factorial (14)

Folding: `5!→120`, `0!→1`, `1!→1`, `3!→6`, `6!→720`. In-expression:
`5!*2→240`, `5!+3!→126`, `5!-3!→114`, `2*5!→240`, `3!^2→36`
*(power binds before fact)*, `6!/3!→120`. Evaluate: `5!+1→121`,
`4!*3→72`. Derivative: `d/dx(5!+x)→1`.

### `expression_numeric_tests.cpp` — Rational + Real (16, via `assert`)

Rational arithmetic + compare + int-construction (7), algebra with
Rational leaves incl. fractional coeff `1/2*x+1/3*x→5/6x` (3),
Real arithmetic + derivative (6). **Note:** uses raw `assert()`, not the
`test::check` harness — no per-line `ok:`/`FAIL` reporting.

### `expression_overflow_tests.cpp` — NumValue int64 overflow (~14)

Normal regression (1); **E2-01** add-overflow (×2), **E2-02**
sub-overflow (×2), **E2-03** mul-overflow (×3), **E2-08**
negate-MIN + normal neg (×2), **E2-09** MIN/-1 + normal div (×2),
**E2-04** div-by-zero (1), **E2-10** exact/real separation (1),
compound `+=` overflow (1).

### `expression_collect_factor_tests.cpp` — Collect + Factor (18)

Collect: **E6-07** `x*y+x*z→x*(y+z)`, `x*y+w`. Factor: **E6-08**
`x^2-1→(x-1)(x+1)` diff-of-squares, **E6-09** `sin(x)` unchanged,
quadratic `x^2-5x+6→(x-2)(x-3)`, **E6-12** round-trip
`expand(factor(x^2-1))→x^2-1`, `x^2-2` unchanged (irrational).

**A minus in front of a term — R30 (11):** `-(x^2+1)→-x^2-1`, `-(x+1)→-x-1`,
`-(x^2+x+1)→-x^2-x-1`, `1-(x^2+1)→-x^2`, `-(x^3+x)→-x^3-x`, `-(x+y)→-y-x`,
`-(x+1)(x-1)→-x^2+1`, `-(x+1)^2→-x^2-2x-1`, `-(x^2+1)*2→-2x^2-2`, `-2(x^2+1)→-2x^2-2`,
`-(x^2+1)/2` refused with its value kept. `strip_var` reported "no leftover" as `nullptr`
and callers read that as `1`, so a term's `Neg` disappeared once its powers were consumed
(`ISSUES.md` R30); `horner_form` and `factor_terms` inherit the pass and had the same loss.

### `expression_solve_tests.cpp` — Equation solver (~25)

Linear (4): `2x+6→-3`, `3x-9→3`, `x-5→5`, `-4x+12→3`.
Quadratic int roots (7): `x^2-5x+6`, `x^2-4`, `x^2+2x+1`, `2x^2-8`,
`x^2-9x+20`, `x^2+5x+6`, `3x^2-12`. Irrational (1): `x^2-2`.
No-real (1): `x^2+1`. Cubic rational (3): `x^3-6x^2+11x-6`,
`x^3+x^2-4x-4`, `x^3-2x^2-5x+6`. Cubic partial (1): `x^3-1`.
Quartic partial (1): `x^4-1`. Verify-root (1).
**Phase E (5):** E9-01 Finite+expr_roots, E9-03 root, E9-04 All,
E9-05 None, E9-06 Unknown(sin).

### `expression_tree_tests.cpp` — Expression tree (12)

**ET-01** `2x+3` structure; **ET-02** `(x+2)y`; **ET-03** `x^2^3`
right-assoc; **ET-04** `f(x,y,z)` Apply; **ET-05** `x+y !~ y+x`;
**ET-06** `-x^2` (− binds looser than ^); **ET-07** `x(y+1)` = product
[x is a var]; **ET-07b** `x(y+1)` = call [x not a var]; **ET-pre** (4):
`x^-2`, `2^-3`, `-x^2*y`, `--x`.

### `expression_canonicalize_tests.cpp` — Canonicalization (~28)

AC stable form: **CA-01** x+y~y+x, **CA-02** assoc, **CA-03** x*y~y*x,
**CA-04** mul-assoc, **CA-05** x+0~x, **CA-06** 1*x~x, **CA-07** x+x !~ 2x
*(not in contract)*, **CA-08** stays factored, **CA-09** idempotence (×5),
**CA-10** `f(x,y) !~ f(y,x)`, **CA-11** x/x !~ 1, **CA-12** `sqrt(x^2) !~ x`.
Ordering **CA-ord** (×5). Phase-D sign: **CAN-09** x-x~0, **CAN-10** 0-x~-x,
**CAN-11** (-1)x~-x, **CAN-14** f(x+y,z)~f(y+x,z). Domain safety:
**DOM-02** 0*(1/x)!~0, **DOM-03** x^0!~1, **DOM-06** (x^2-1)/(x-1)!~x+1,
**PROP-09** (x/x)-(x/x)!~0, **DOM-07** FP reassociation hazard.
Property: **PROP-06** value-preserving, **PROP-07** 500-deep idempotent,
**PROP-08** no aliasing corruption, **PROP-10** print/parse round-trip.

### `expression_systems_tests.cpp` — Integer/Diophantine systems (29)

**S-01..S-08** condition grammar (Eq, Lt, Not, And>||, Or, True/False,
worked-example parse, `parse()` rejects conditions).
**S-09** worked example complete (3 sols), **S-10** fixpoint boxes,
**S-11** re-verify, **S-12** determinism, **S-13..S-18** classical systems
(quadratic, 2-linear, x/2==3, disjunction, Ne-branch, inequality-bound,
parity-no-sol), **S-19** `x^2==2` NoSolutions, **S-20** `x^2+y^2==-1`,
**S-21** contradictory, **S-22** unbounded→Indeterminate, **S-23**
sin→Unsupported, **S-24** real→Unsupported, **S-25** unlisted-var throws,
**S-26** x/y→Unsupported, **S-27** budget→ResourceLimit, **S-28**
solution-cap, **S-29** `!x==3` → x≠3.

### `expression_trig_tests.cpp` — Trig rewrite (16)

**Reduce TR-01..TR-10:** `2tan(x)/(1+tan^2)→sin(2x)`, `2tan(3x)/…→sin(6x)`,
`sin^2+cos^2→1`, `2sin cos→sin(2x)`, `sin cos→sin(2x)/2`,
`tan*cos→sin`, `1/(1+tan^2)→cos^2`, `tan→tan`, `2tan(y)/…→sin(2y)`,
`sin^2-cos^2→-cos(2x)`.
**Expand (5):** `sin(2x)`, `cos(2x)`, `tan(2x)`, `tan`, `sin`.
**Round-trip (1):** expand then reduce recovers `sin(2x)`.

### `expression_formula_tests.cpp` — Formula manipulation (100 emitted: 27 CSV + 71 PV)

*(A01-A08, S01-S05, T01-T05, P01-P05, D01-D04 = 27, matching the 27-row CSV; + A04b = 29;
+ the PV multivariate-division suite = 100 emitted, see below.)*
**Algebra A01-A08:** expand, expand, factor, factor_terms, together,
apart, cancel_checked (guard), horner_form. A04b (2 checks, R26): a
primitive polynomial keeps no rational coefficient after factor_terms.
**Simplify S01-S05:** like-terms, sin^2+cos^2, refine(abs, x>0),
refine(sqrt(x^2), x≥0), x/x.
**Trig T01-T05:** trig_expand(sin(x+y)), trig_reduce(2sin cos),
full_simplify(2tan/(1+tan^2)→sin2x+guard), full_simplify(2tan(3x)→sin6x),
neg (different args ≠ sin2x).
**Polynomial P01-P05:** coefficient, coefficient_list, polynomial_gcd,
polynomial_remainder, is_polynomial. P03 stopped being a substring search once the
presentation order became deterministic (R31): it pins `x - 1`.

**Polynomial layer PV (71 checks, R31, 2026-10-23)** — the suite that pins the *answers*
of the multivariate layer, because a value oracle cannot see this defect:
- 12 pairs × quotient+remainder pin (12) and gcd pin (12). Ten divide exactly
  (`x^2+2xy+y^2 / x+y → q = x+y, r = 0, gcd = x+y`, `(x+y)^3 / x+y`, `x^4-1 / x^2-1`,
  `x^2*y+x*y^2 / x*y`, `x^2-y^2+x-y / x-y`, `x^2*y+x^2-y-1 / x^2-1`, `x^3+y^3 / x+y`,
  `x+y / y+x`, …); the two coprime rows keep `gcd = 1` with a real nonzero remainder, so
  the suite fails if the layer starts claiming factors that are not there.
- the identity `a = q·b + r`, evaluated by structural substitution at 3 points per row (36)
  — passes under the broken order too, which is exactly why the pins above exist;
- the counter that the identity really compared the table (1, threshold 12×3);
- `PV the gcd divides both sides` (1): the returned gcd is a common divisor, checked by
  taking remainders — soundness for the case where the loop stalls halfway;
- `cancel_checked` on 5 multivariate fractions (5) plus the `NonZero` guard naming the
  cancelled factor (4): `(x^2-y^2)/(x-y) → x+y` guard `x-y`, `(x^4-1)/(x^2-1) → x^2+1`
  guard `x^2-1`, `(x^2y+xy^2)/(xy) → x+y` guard `x*y`, and `(x^2+1)/(x+1)` untouched.
**Domain D01-D04:** x/x vs 1 SameDomain→NotEqual, vs 1 CommonDomain→Equal,
log(xy) vs log x+log y ≠Equal, 0*(1/x) vs 0→NotEqual.

### `expression_simplify_100_tests.cpp` — 100-case roadmap (100)

*(47/100 pass as of 2026-10-14; EX02-04 & EX03-08 fixed same day.)*

- **EX01** arithmetic/signs (10): 7+8, 12-19, (-3)(-4), 5(3+0), (-2)^3,
  (-2)^4, 3(4-2), 0-(x+1), -(x-y), x+(-x).
- **EX02** like-terms/normalize (10): x+x+x, 4x-7x, x^2+3x^2, 3xy+2yx,
  xy-yx, 2x+3y-x, 5x^2-2x^2+x, 3(2x), 2x*3y, x*x*x.
- **EX03** powers/monomials (10): x^2 x^3, (x^2)^3, x^2 y x, 2^5, 10^0,
  x^2 x, x^3 x^2 y, (-x)^2, (-x)^3, 2x^2 3x^3.
- **EX04** rational arithmetic (10): 1/2+1/3, 3/4-1/2, 2/3*9/4,
  (2/3)/(4/5), x/2+x/3, 1/x+2/x, 3/x-1/x, x/(2y)+x/(2y), 2x/(3x),
  (x+1)/(x+1).
- **EX05** sqrt/radicals (10): sqrt(25), sqrt(144), sqrt(0)+x,
  sqrt(4)+sqrt(9), **sqrt(8)→2sqrt(2)**, **sqrt(18)→3sqrt(2)**,
  **sqrt(2)sqrt(2)→2**, sqrt(3)^2, sqrt(x^2)→abs(x), sqrt((-x)^2).
- **EX06** abs w/ assumptions (10): abs(x) x≥0, abs(x) x<0, abs(-x) x≥0,
  **abs(x)^2→x^2**, sqrt(x^2) x≥0, sqrt(x^2) x≤0, abs(xy) x,y≥0,
  abs(xy) x<0∧y>0, **sqrt(x)sqrt(x)→x**, sqrt(x^2+2x+1) x≥-1.
- **EX07** trig elementary (10): sin(0), cos(0), tan(0), sin(-x), cos(-x),
  tan(-x), sin^2+cos^2, 1-sin^2, 1-cos^2, sin^2+cos^2+y.
- **EX08** trig reductions (10): 2sin cos, sin cos, cos^2-sin^2, 2cos^2-1,
  1-2sin^2, sin(x+y)+sin(x-y), cos(x+y)+cos(x-y), sin^2-cos^2,
  2tan/(1+tan^2), 2tan(3x)/(1+tan(3x)^2).
- **EX09** exp/log (10): exp(0), log(1), exp(log(x)) x>0, log(exp(x)),
  exp(x)exp(y), exp(x)/exp(x), exp(x)exp(-x), log(xy) x,y>0,
  log(x/y) x,y>0, log(x^2) x>0.
- **EX10** cross-domain (10): sqrt(x/y), sqrt(1/x^2), 1/sqrt(x)-sqrt(1/x),
  abs(x)/x x>0, abs(x)/x x<0, sqrt(x^2)/x x>0, sqrt(x^2)/x x<0,
  log(x)-log(y), tan(x)cos(x), 1/(1+tan(x)^2).

### `expression_match_200_tests.cpp` (100) & `expression_match_stress_50_tests.cpp` (50)

Full 150-row breakdown in **`MATCHING_TESTS_CATALOG.md`** B–K.
Here only the ID maps:
- `match_200` P0 = S1 PM-001..020, S2 PM-021..040, S3 PM-041..060,
  S5 PM-061..080, S6 PM-081..100. (S4 = reserved PM-061..080 range.)
- `match_stress_50` = A S01..010, B S11..020, C S21..030, D S31..040,
  E S41..050.

### `expression_robustness_tests.cpp` — ROB-01..08 (50)

Not math: checks that the engine **degrades instead of exploding or lying** — the
counterpart of `TODO_ROBUSTEZ_E_HIGIENE.md`. Deterministic ceilings, no wall-clock
assertions (they fail on ASan/Debug runners).

- **ROB-01** polynomial extraction ceiling: `(x+y+z+w)^30` (5456 monomials) is refused by
  the default `kDefaultMaxMonomials` (4096), accepted when the caller asks for 1M, and
  `(x+y+z+w)^20` (1771) still fits.
- **ROB-02** `expand()` stays inside its ceiling: `(x+1)^500`, `(x+y+z+w)^50`,
  `x*(x+1)^300` come back quickly with a `Pow` node still standing, output < 40 000 chars;
  `(x+1)^100` (101 terms) still expands.
- **ROB-03** distribution budget: a product of 20 copies of `(x+y+z+w)` stays under
  200 000 chars and still holds an undistributed product (full expansion would be 2²⁵ terms).
- **ROB-04** parser nesting: 50 000 nested parens are a **reported parse error** (both
  `parse` and `parse_condition`), 5 000 nested terms parse fine.
- **ROB-05** deep-tree lifetime: `depth()` of a 100 000-level tree is exact
  (`kMaxReportedDepth`-capped), `free_variables()` and `clone()` are iterative, and the
  copy is destroyed without recursing.
- **ROB-06** refusals are reported, not thrown: divisor `x-x` → inputs unchanged, remainder
  = dividend; normal division/remainder unchanged.
- **ROB-07** the ceilings in `<algebra/limits.hpp>` are positive and consistently ordered,
  and stay below the parser's own nesting cap.
- **ROB-08** (24 checks) zero and undefined shapes keep their value: `together` /
  `cancel_checked` / `apart` on `0`, `2*0`, `0*x`, `x+0`, `1/0`, `0/0`, `x/(x-x)` must
  return the right value and never invent one; `simplify(0/0)` stays `0/0` while
  `simplify(0/y)` still folds to `0`; a zero denominator reports `changed = false`.
  This is the regression guard for `ISSUES.md` 2026-10-22 R10 — `together(0)` used to
  return `1`.

Runs clean under ASan+UBSan (`ci.yml` sanitizer job) — that is what caught the
`Pattern`/`Replacement` leak (`ISSUES.md` 2026-10-22, R2).

### `equality_structural_tests.cpp` (2)

**EQ-29** identical trees→Structural; identical call trees→Structural.

### `equality_canonical_tests.cpp` (~13)

EQ-01 x+y~y+x, EQ-02 assoc, EQ-03 x+0, EQ-04 x*1, **EQ-23** f(x+y)~f(y+x)
unregistered→Unknown / registered→Equal, double-neg, mixed AC, triple
product, **PL-01** re-run determinism.
**IEEE gate: CT-01/02/03** (Exact control vs IEEE754 Unknown) +
identical-still-Structural + diagnostic carries "IEEE 754".
⚠️ `CT-01..03` here = IEEE gate; **unrelated** to adversarial `CT-01..32`.

### `equality_polynomial_tests.cpp` (~19)

EQ-05 x*x~x^2, EQ-06 (x+1)^2, EQ-07 (x+y)(x-y), EQ-08 2x+3x, EQ-27
x(y+z), EQ-28 x^0~1, like-terms x+x~2x, div-by-const, **PL-11** 1/3+1/6~1/2,
Real-leaf gate (2.5x vs 5/2x→Unknown). NotEqual: **EQ-09** x^2+1 vs x^2+2
(+witness), **EQ-10** x^2 vs x (+witness, +x>0 context), distinct free vars,
multivariate. **PL-02** tier-bound (×3). Graceful: huge-degree, coeff
overflow.

### `equality_domain_tests.cpp` (~18)

**CT-09** (x^2-1)/(x-1) vs x+1 SameDomain→NotEqual (witness x=1,
"left undefined"), **CT-12** x/x vs 1 (witness x=0), **PL-08** x/x CommonDomain→Equal,
**CT-19** log(xy) vs log x+log y→NotEqual (canary, all-negative witness),
**CT-10** (x^2-1)/(x-1) CommonDomain→Equal, **CT-11** x≠1 context (×2),
**CT-13** x≠0 context (×2), **CT-20** sqrt structural, identical-guard
Equal, `1/x vs 1/y`→NotEqual, **RF-17** 1/x^2 vs x^-2→Unknown,
`1/0 vs 1`→NotEqual, witness-respects-context, `guard_implied_by_context`
(×5 unit checks).

### `equality_rational_tests.cpp` (~16)

**RF-01** (x^2-1)/(x-1) CommonDomain→Equal + guard x-1≠0, **RF-02** x/x→Equal
+ x≠0, **RF-03** x/x x≠0→Equal, **RF-04** 1/x+1/y vs (x+y)/xy→Unknown,
**RF-05** (x+1)/x~1+1/x, **RF-06** 1/(1/x)~x, **RF-07** (x^2-1)/(x-1) x≠1,
**RF-10** (x/x)*0→NotEqual, **RF-11** 1/(1/x) vs x→NotEqual, **RF-13**
1/x vs 2/x, **RF-14** (x+1)/x vs 1/x CommonDomain, **RF-15** x/x x>0,
**RF-16** 1/x vs 1, **RF-18** f(x)/f(x) unregistered→Unknown, **RF-19**
sqrt(x)/sqrt(x)→Equal (P5), **RF-20** degree bound→Unknown.
(RF-08/09/12 = SameDomain witnesses, checked in CT-09/CT-12/1/x-1/y above.)

### `equality_policy_tests.cpp` (~25)

**Tier boundary:** EQ-24 f(x) vs g(x)→Unknown, 1/x vs 1 CommonDomain→NotEqual
(+witness), x*sqrt(x) vs x^(3/2)→Unknown, (x^2-1)/(x-1) SameDomain vs
CommonDomain pair, StructuralOnly x+y vs y+x→Unknown.
**RP-01..08:** max_tier bound (×2), RP-03 IEEE gate, RP-04 inconsistent ctx,
RP-05 (via CT-09), RP-06 re-run determinism, RP-07 coeff overflow→Unknown.
**Context consistency (PL-04):** Positive∧Negative, NonNeg∧Negative,
NonZero∧Zero, inconsistent-beats-structural, redundant-consistent,
`validate()` unit checks (×4). **Other numeric:** Rational AC, Real AC
Exact/IEEE. **equals() wrapper:** default Canonical Equal.

### `equality_budget_tests.cpp` (6A, ~15)

Decisive-no-reason + usage always populated; deterministic stage-1 charges
0 grid; x/x charges domain-only; exp(x) charges value-grid-only (+ast peak).
Reason codes: IEEE→UnsupportedSemantics, Real-leaf→UnsupportedSemantics,
contradictory→InvalidContext, 1/x^2 vs x^-2→UnprovenDomain, f vs g→UnprovenDomain,
StructuralOnly→InsufficientProofMethods, 1/(x-x) CommonDomain→EmptyDomain.
Budget exhaustion: max_search_states=0→ResourceLimit (+diagnostic note);
abs(x) full budget→Equal / zero-step→ResourceLimit; sqrt grid refused.
Determinism + request-locality of counters (×2); `to_string(UnknownReason)`.

### `equality_explain_tests.cpp` (6B, PT-01..12 + renderer)

**PT-01** structural explanation, **PT-02** x+y canonical, **PT-03**
assoc no-polynomial-claim, **PT-04** (x+1)^2 polynomial, **PT-05**
(x+y)(x-y), **PT-06** x^2+1 vs x^2+2 exact witness values, **PT-07** x^2 vs x
witness not 0/1, **PT-08** (x^2-1)/(x-1) left-undefined, **PT-11** x/x
left-undefined, **PT-09** (x^2-1)/(x-1) CommonDomain cross-product,
**PT-10** x≠1 guard discharged, **PT-12** x/x CommonDomain cross-product.
Renderer (4): verdict/policy/domains/values, polynomial verdict,
Unknown + deterministic, carried-conditions.

### `equality_trace_tests.cpp` (6C, ~13)

Evidence modes Off/Summary/Detailed + trace-mode independence. Structural
decisive + interning; canonical 2×Transform + decisive; polynomial 2×Extract
+ identity; polynomial NotEqual ValueWitness; rational CrossMultiply; domain
witness; budget-stop ResourceStop; tier-bound diagnostic; truncation (RB-12);
elementary named-rule decisive; theory-gap diagnostic-incomplete.

### `equality_certificate_tests.cpp` (6D, ~18)

Certificate existence (decisive/Unknown/Off). Verify re-derivation:
structural, canonical, polynomial, rational, domain-witness,
polynomial value-witness, rational value-witness, elementary
(×8 → Verified). Tamper→Rejected: witness, recorded value, witness-side,
coefficient map, rational form, canonical snapshot, flipped claim,
cross-query, narrowing context (RB-18). Unsupported: elementary-honest,
Unknown-result, unknown schema, unknown semantics. Real-leaf never
certificates (×3). Deterministic verification.

### `equality_robustness_tests.cpp` (6E, ~11)

**RB-03** bounded poly expansion (tight→Unknown, full→NotEqual),
**RB-04** overflow 2^78 caught, **RB-20** 1000-deep→Unknown / 100-deep→Equal,
cancellation degree-400, **RB-01** deterministic trace+usage,
**RB-21** multithread per-thread budgets, **RB-24** StructuralOnly no-cert,
strict-certified elementary→Unsupported, perf baseline (x+y+z)^30,
nested power-of-power →Equal+Verified.

### `equality_adversarial_ps_tests.cpp` (PS-01..28)

PS-01..06 decisive Equals (verify), PS-07..09 NotEquals (verify, incl.
x>0 witness, all-vars assigned), PS-10..13 conservative U / domain-hole N /
CommonDomain-never-N, PS-14..18 original-domains-across-policies
(x/x, (x^2-1)/(x-1), context x≠1), PS-19..22 conditional identities
(1/x^2, sqrt(x^2)~abs(x) honest-Unsupported, sqrt(x^2) vs x N,
abs(x) x≥0), PS-23..26 rule-boundaries (log, sin^2 vs 1-cos^2 U,
sin2x cos2x U), PS-27..28 trig-closure (2tan→sin2x CommonDomain E,
SameDomain U).

### `equality_adversarial_ct_tests.cpp` (TAM-01..32)

Renamed `CT-`→`TAM-` (2026-10-14) to clear the 3-way prefix collision —
this is certificate-tampering, distinct from the tier files' `CT-`
(canonical CT-01..04, domain CT-09..20, which keep the label).
TAM-01/02 flip claim, TAM-03/04 changed root expr, TAM-05/06 policy/context
binding, TAM-07 dropped-context, TAM-08 function-registry, TAM-09 IEEE
(a/b), TAM-10..12 polynomial map, TAM-13..15 rational form, TAM-16 guard
deleted, TAM-17 both-defined, TAM-18 witness out-of-domain, TAM-19/20
witness violations, TAM-21..27 rewrite-step mutations (honest Unsupported),
TAM-28 method-tag, TAM-29/30 N/A (no serialization), TAM-31 unknown version→Unsupported,
TAM-32 same-shape-different-content.

### `equality_adversarial_cw_tests.cpp` (CW-01..14)

CW-01..03 value-witness relocation on x^2+1 vs x^2+2, CW-04 witness at pole,
CW-05/06 domain-witness policy-bound, CW-07 synthetic witness at x=1,
CW-08 domain-witness as-recorded, CW-09 partial valuation, CW-10 N/A
(exact rationals only), CW-11 context violation, CW-12 log(0) pole,
CW-13 recorded-value lie, CW-14 empty witness (1/0).

### `equality_adversarial_cp_tests.cpp` (CP-01..12)

CP-01 context-dropped, CP-02 sign-branch, CP-03 sign-prover pos≠nneg,
CP-04 domain-hole discharge (×2), CP-05 function-registry, CP-06
contradictory ctx, CP-07 assumption-order, CP-08 duplicate-assumption,
CP-09 parser var/fn split (×2), CP-10/11 policy flips, CP-12 both-sides-undefined.

### `equality_adversarial_bg_tests.cpp` (BG-01..18)

BG-01 zero-search, BG-02 structural-no-budget, BG-03 elementary budget,
BG-04 inclusive limit (+0), BG-05 trace-trunc-no-cert-affect, BG-06 AST
budget, BG-07/09 deep-chain (neg 10000/100, f-chain), BG-08 poly budget,
BG-10 verify-under-budget, BG-11 N/A (no interrupt), BG-12 10000 cheap-U,
BG-13 two-threads, BG-14 trunc-deterministic, BG-15 poly zero-search,
BG-16 default-mode, BG-17 Off-mode, BG-18 N/A (no serialization).

### `equality_adversarial_ns_tests.cpp` (NS-01..10)

NS-01/02 IEEE gate (×2), NS-03/04 exact rationals, NS-05 decimal-token,
NS-06 N/A (one 0^0 convention), NS-07/08 int64 range-bound (×2),
NS-09 witness-at-pole refused, NS-10 N/A (no serialization).

### `equality_adversarial_mt_tests.cpp` (MT-01..20)

Randomized (xorshift32, seeded) mutation invariants: MT-01 reorder/paren,
MT-02 top-level sum comm, MT-03 distributivity, MT-04 identity perturb,
MT-05 cancel-a-factor never-N, MT-06 scale num/den, MT-07 coeff+1,
MT-08 elementary normalization visible, MT-09 arguments-not-permuted (×2),
MT-10 symmetry r(a,b)=r(b,a), MT-11 transitivity, MT-12 determinism,
MT-13/14 N/A (no serialization), MT-15 all-N samples verify, MT-16
per-method self-verify (a–e), MT-17 budget-ladder, MT-18 rational 2-policy,
MT-19 bijective rename, MT-20 evidence-mode independence.

### `equality_adversarial_rm_tests.cpp` (RM, per method)

Per-method regression: **Structural** (re-verify, flip-claim→R, narrower-ctx
re-verify), **Canonical** (×3), **Polynomial** (re-verify, coeff→R, narrower,
degree-budget→R), **Rational** (re-verify, sign→R, fresh-ctx, degree-budget→R),
**ElementaryIdentity** (honest Unsupported, tampered-log, ctx-dropped),
**DomainWitness** (re-verify, flip-side→R, CommonDomain→R),
**Replay** determinism (×3).

---

## 3. Where each file's harness comes from

| Harness | Files using it |
|---|---|
| `framework.hpp` (`test::check`) | all (shared failure counter) |
| `expression_framework.hpp` | all 17 expression test files |
| `equality_framework.hpp` | all 21 equality test files |
| `equality_adversarial.hpp` | the 8 `equality_adversarial_*` files |

---

## 4. Cross-file DUPLICATE / overlap analysis

The same pair/expression is asserted from many angles (status → method →
certificate → trace → explanation → adversarial). **By design**, but the
concentration is high — this is the dup-scan surface.

> ID note: the adversarial cert-tampering IDs were renamed `CT-`→`TAM-`
> (2026-10-14). In the `adv→` columns below they're still shown as `CT-`
> for continuity with this snapshot; the tier files' `CT-09..20`
> (domain) are a different, still-live `CT-` family.

| Subject (pair) | Appears in (file → ID) | Distinct angle each time? |
|---|---|---|
| **`x/x` vs `1`** | simplify→`x/x→1`; canon→CA-11(≠)/PL-08; poly→PL-02; domain→CT-12/CT-13; rational→RF-02/03/11; policy→tier-bound; budget→6A; explain→PT-11; trace→6C; cert→6D/PT-09; adv→PS-14/15, CW-05/06, CT-13/14, CP-04, RM, BG-01/13, MT-05/15/17 | ~**20** refs |
| **`(x^2-1)/(x-1)` vs `x+1`** | domain→CT-09/10/11; rational→RF-01/07; policy→RP-01..06/8+tier; explain→PT-08/09/10; trace→6C; cert→6D; adv→PS-16/17/18, CW-07/08, CT-05/06/16, CP-04/07/10, RM-DW, MT-05/18, NS?, formula→A07, canon→DOM-06 | ~**25** refs — the single most-repeated subject |
| **`x+y` vs `y+x`** | struct→EQ-29; canon→EQ-01/PL-01/CT-01; poly→PL-02; policy→PL-04×4/structural-only; budget→6A; explain→PT-02/03; trace→6C; cert→6D; robust→RB-01/21/24; adv→PS-01, NS-02, BG-05/14/16/17, CT-09a, CP-06/08, MT-12/20; expr-canon→CA-01/09; expr-match→PM-008/009 (structural matcher) | ~**25** refs |
| **`(x+1)^2` vs `x^2+2x+1`** | poly→EQ-06; explain→PT-04; trace→6C; cert→6D; adv→PS-03, CT-01/03/10/11/12/28/32, BG-10/14, MT-11/12/16c/17, RM-Poly; expr-expand→(x+1)^2 | ~**20** refs |
| **`x^2+1` vs `x^2+2`** (NotEqual) | poly→EQ-09; budget→6A; explain→PT-06; trace→6C; cert→6D; robust→6E; adv→PS-07, CT-02, CW-01/02/03, MT-15, BG-15 | ~**15** refs |
| **`abs(x)` vs `x` (x>0)** | budget→6A; trace→6C; cert→6D; robust→6E; adv→PS-22, CT-07/21..27, CP-01/02, BG-03/04, RM-El, MT-08 | ~**15** refs (elementary-tier keystone) |
| **`sqrt(x^2)` vs `x` / `abs(x)`** | adv→PS-20/21, MT-08/15/16e; expr-simplify→EX05-09/10, EX06-05/06; expr-canon→CA-12 | ~**8** refs |
| **`1/x` vs `1` / `1/x+1`** | tier-bound→1/x vs 1; cert→6D; adv→BG-01/13, MT-15/17, CW-04, NS-09, CP-12; policy→(via witness) | ~**10** refs |
| **`f(x)` vs `g(x)`** (unregistered→Unknown) | canon→EQ-23; policy→EQ-24; budget→6A; trace→6C; cert→6D; adv→PS-10, BG-12, MT-20 | ~**8** refs |
| **`log(x*y)` vs `log(x)+log(y)`** | domain→CT-19; rational→RF-04; adv→PS-23/24, CP-05, CT-08; expr-simplify→assumption rule; formula→D03 | ~**9** refs |
| **`2*tan(x)/(1+tan(x)^2)` vs `sin(2x)`** | trig→TR-01; simplify_100→EX08-09; formula→T03; adv→PS-27/28 | ~**5** refs |
| **`sin(x)^2+cos(x)^2→1`** | simplify_100→EX07-07; formula→S02; trig→TR-03; adv→CT-27 (appended-lie seed) | ~**4** refs |

**Net:** the 5 "keystone" subjects (x/x, (x²-1)/(x-1), x+y, (x+1)², x²+1)
account for the bulk of the equality-engine's ~230 checks. They are not
blind duplicates — each file asserts a *different* property of the same
pair (status, method, witness, certificate, trace, explanation, tamper).
**Action:** not worth de-duplicating; instead the ID *labels* collide (next).

---

## 5. ID-namespace collisions ⚠️

These are the real foot-guns for the dup/coverage scan — the **same
prefix means different things in different files**:

| Prefix | Meaning A | Meaning B | (C) | Risk |
|---|---|---|---|---|
| **`CT-`** | ~~IEEE canonical gate CT-01/02/03~~ → relabeled **CT-01..04** (the duplicated `CT-03` was split) in `equality_canonical_tests.cpp` | domain-analysis tier — `equality_domain_tests.cpp` **CT-09..20** | ~~adversarial cert-tampering CT-01..32~~ → **renamed `TAM-01..32`** | **RESOLVED (2026-10-14)** — tampering suite is now `TAM-`; only one `CT-` family remains (canonical CT-01..04 + domain CT-09..20) |
| **`S-`** | integer/Diophantine systems — `expression_systems_tests.cpp` **S-01..29** | pattern-matching stress — `expression_match_stress_50_tests.cpp` **S01..50** (no dash) | formula simplify — `expression_formula_tests.cpp` **S01..S05** (no dash) | **MED** — dash vs no-dash saves the systems/stress pair; formula S01-05 is distinct |
| **`EQ-`** | canonical tier — `equality_canonical_tests.cpp` **EQ-01..04,23,29** | polynomial tier — `equality_polynomial_tests.cpp` **EQ-05..10,27,28** | — | **LOW** — contiguous numbering, 2 files, one "tier" concept |
| **`PL-`** | scattered "phase-level" refs across 4 files (PL-01 canon, PL-02 poly, PL-04 policy, PL-08 domain, PL-10/11 poly) | — | — | **LOW** — not a single series, just an ad-hoc tag |
| **`T-` vs `TR-`** | formula trig — `expression_formula_tests.cpp` **T01..05** | trig rewrite table — `expression_trig_tests.cpp` **TR-01..10** | — | **LOW** — similar, different suites |
| **`E2-`** | overflow — `expression_overflow_tests.cpp` **E2-01..10** | (none) | — | **LOW** — unique |
| **`E6-` / `E9-`** | expand / collect-factor / solve — expression side | — | — | **LOW** — unique to expression engine |
| **`EX01..10`** | simplify-100 roadmap | — | — | **LOW** — unique, self-contained |
| **`PM-` / `#`** | match_200 **PM-001..100** vs 30-case **`#1..30`** | — | — | **LOW** — distinct |

**Recommendation:** if you want a clean dup-scan, the one prefix worth
renaming is **`CT-`** in `equality_adversarial_ct_tests.cpp` (e.g. to `TC-`
or `ADV-CT-`), since it collides with *two* other `CT-` families.

---

## 6. Module coverage map (include/algebra/*.hpp)

**Legend:** 🟢 direct test coverage · 🟡 exercised only transitively (no
dedicated test) · 🔴 no test references it.

### 6a. Directly tested (🟢)

| Public op | Header(s) | Test evidence |
|---|---|---|
| `parse` / condition | `parser.hpp`, `parser_condition.hpp`, `parser_detail.hpp` | every file; `S-01..S-08` |
| `simplify` (+assumed) | `simplify.hpp` | simplify_tests, formula, simplify_100 |
| `simplify_low` | `simplify_low.hpp`, `simplify/simplify_low.hpp` | expression_simplify_low_tests (46, new 2026-10-23) |
| `canonicalize` | `canonicalize.hpp` | expression_canonicalize_tests |
| `expand` | `expand.hpp` | expand_tests, formula A01 |
| `factor` / `factor_terms` | `factor.hpp`, `factor_terms.hpp` | collect_factor, formula A03/A04 |
| `collect` | `collect.hpp` | collect_factor |
| `derivative` | `derivative.hpp` | derivative_tests, numeric |
| `solve` / `verify_root` | `solve.hpp` | solve_tests |
| `solve_systems` / condition | `systems.hpp`, `condition.hpp` | systems_tests |
| `trig_expand` / `trig_reduce` | `trig_expand.hpp`, `trig_reduce.hpp`, `trig.hpp` | trig_tests, formula T01-02 |
| `together` / `apart` | `together.hpp`, `apart.hpp` | formula A05/A06 |
| `cancel_checked` | `cancel.hpp` | formula A07, PV (R31 multivariate) |
| `horner_form` | `horner.hpp` | formula A08 |
| `refine` | `refine.hpp` | formula S03/S04 |
| `full_simplify` | `full_simplify.hpp` | formula T03/T04/T05 |
| `coefficient` / `_list` | `coefficient.hpp` | formula P01/P02 |
| polynomial ops (gcd/rem/divide) | `polynomial_ops.hpp` | formula P03-P05, **PV (R31)** |
| `MonomialLess` (grevlex order) | `polynomial_detail.hpp` | PV (R31) — pins the leading-term order through `from_polynomial` + gcd/divide answers |
| `check_equality` / `equals` / tiers | `equality.hpp`, `equality_check.hpp`, `equality_types.hpp` | all equality files |
| proof `verify_result`/`verify_certificate` | `proof_verify.hpp` | certificate, adversarial |
| `replace` | `replace.hpp` | canonicalize PROP-06 |
| `prove_positive/nonnegative` | `elementary_sign.hpp` | adversarial CP-03 |

### 6b. Internal — exercised only transitively (🟡, no dedicated test)

`simplify_combine.hpp`, `simplify_term.hpp`, `simplify_flatten.hpp`,
`simplify_detail.hpp`, `simplify_context.hpp`, `simplify_elementary.hpp`,
`rewrite_common.hpp`, `elementary.hpp`, `elementary_tier.hpp`,
`elementary_rules.hpp`, `elementary_trig.hpp` — reached through
`simplify()`/the equality elementary tier; `simplify_flatten.hpp`
(`flatten_negated`, `negate_term`, `build_sum`) and `simplify_combine.hpp`
(`combine_mul_terms`, `combine_add_terms`) are also the machinery under
`simplify_low()`.
`polynomial.hpp`, `polynomial_from.hpp`, `polynomial_witness.hpp`,
`equality_poly_tier.hpp` — through the polynomial tier.
`polynomial_detail.hpp`'s `MonomialLess` (the grevlex comparator, R31) is now directly
pinned by the PV suite (via `from_polynomial` presentation + the gcd/divide answers), though
its `add_term`/overflow machinery is still reached only through the tier. `rational.hpp`, `rational_number.hpp`, `rational_form.hpp`,
`rational_extract.hpp`, `rational_witness.hpp`, `equality_rational_tier.hpp`
— through the rational tier. `domain.hpp`, `domain_analyze.hpp`,
`domain_detail.hpp`, `domain_eval.hpp`, `domain_witness.hpp`,
`domain_coerce.hpp` — through the domain tier.
`solve_detail.hpp`, `solve_solvers.hpp`, `systems_linear.hpp`,
`systems_bounds.hpp`, `systems_search.hpp`, `systems_normalize.hpp` —
through solve/solve_systems.
`proof_recorder.hpp` — through trace tests. `resource_budget.hpp`,
`num_value.hpp`, `expr_core.hpp`, `expr_eval.hpp`, `expr.hpp`,
`expr_print.hpp`, `numeric.hpp` — through every file.

### 6c. 🔴 NOT covered by any test — candidate gaps

| Module | What it is | Why it matters |
|---|---|---|
| **`simplify_pi.hpp`** | symbolic-π folding in simplify | **Zero test references** (confirmed by grep). No test exercises π at all. |
| **`canonicalize_detail.hpp`** | internals of `canonicalize` | No direct test — only via the CA-01..12 black-box suite. |

**Observations for the "undiscovered modules" check:**
- The equality *tiers* are only black-box tested (status/method/trace/
  certificate). There is no dedicated unit test for the internal helpers
  (`rational_extract`, `polynomial_from`, `domain_witness`,
  `polynomial_witness`, `rational_witness`) — a fault there is only caught
  if it changes a black-box verdict.
- **`simplify_pi.hpp` is the one clear gap**: no test anywhere touches
  `Pi`/π-folding. If that module does real work, it is untested.
- Every public op has ≥1 test **except** `simplify_pi`.
- The pattern-matcher (`matching.hpp`) is covered by the 180-row matching
  suites — well covered, see `MATCHING_TESTS_CATALOG.md`.

---

## 7. Quick verdicts

- **True duplicate (same file asserting the same thing twice):** none
  found. Overlap is all *cross-file, different-property* (intentional).
- **Label collisions — RESOLVED (2026-10-14):** the 3-way `CT-` collision is
  gone — the adversarial cert-tampering suite was renamed to `TAM-`, the
  canonical file's duplicated `CT-03` was split into `CT-01..04`, and the
  formula header's stale "23" was corrected to 27. Only the tier-family
  `CT-` (canonical CT-01..04 + domain CT-09..20) remains, one consistent scheme.
- **Formula count — no longer a discrepancy:** `expression_formula_tests.cpp`
  has **27** checks and `FORMULA_MANIPULATION_TEST_MATRIX.csv` has **27**
  rows (A01-08, S01-05, T01-05, P01-05, D01-04) — they agree; the old "23"
  figure was a stale comment, now fixed in the test header. As of 2026-10-23
  (R31) the file also carries the 71-check **PV** multivariate-division suite, so it
  emits 100 checks in total.
- **Untested module:** `simplify_pi.hpp` (and internal tier helpers are
  black-box-only).

*Generated 2026-10-14. Sources: all 38 test `.cpp` files + 3 harness
headers in `tests/`; 81 module headers in `include/algebra/`;
`CMakeLists.txt`; existing `MATCHING_TESTS_CATALOG.md`.*


### `expression_value_preservation_tests.cpp` — VP / VP-2 / VP-DEFECT (20)

A property gate, not an example table: for every transform × every input in a
degenerate-heavy corpus, the printed input (variable replaced by a literal) and the
printed output are evaluated by an oracle that calls **no** engine pass, and must agree
numerically at x ∈ {0.5, 1.37, 2.11, −1.7}.

- **VP** the corpus really was compared (≥ 400 point comparisons — the gate cannot go
  vacuous silently), and no transform moved a value.
- **VP-2 … (R29, R30)** a second oracle for inputs in **several variables**: it substitutes
  `Variable` nodes in the tree and evaluates the constant, because the text oracle above
  replaces one variable at a time in the *printed* form and a multi-variable case is
  silently dropped. Corpus of nested-sign shapes (`a-(b-(c-d))`, `-(x+(y+z))`, `-(x^2+1)`,
  `-(x+1)(x-1)`, `x+-(b+c)`, …) × 7 transforms (`simplify`, `canonicalize`, `expand`,
  `together`, `collect`, `factor_terms`, `horner_form`) × 3 points, ≥ 400 comparisons.
  Against the pre-fix library this oracle reports **156 corrupted values out of 1497**
  (`horner_form` 39, `collect` 36, `factor_terms` 33, `expand` 33, `simplify` 15); against
  the fixed library, 0 (`ISSUES.md` R29, R30).
- **VP-DEFECT … (R14)** characterization tests pinning `apart`'s current wrong outputs —
  they fail when the defect is fixed, and must be deleted in that commit.
- **VP round trip** printed forms survive print→parse (`(-2)^2`, `(-x)^2`, `-(x+1)`,
  `-x^2`), and for constant forms the value is preserved too.

680 numeric comparisons in ~12 ms; this gate found `together(-3) -> 1`,
`cancel_checked(-x) -> 1 - x` and the `(-2)^2 → -2^2` printer defect that 656 existing
assertions had missed (`ISSUES.md` R12, R13, R14). On 2026-10-23 the corpus gained the
nested-`Neg` and power-product shapes (31 → 39 inputs) and the substitution stopped
regexing `\bvar\b`: an implicit product prints as `2x`, where `\b` does not match between
the digit and the letter, so those cases were silently *skipped* — `expand((x+1)^2*(x-1)^2)`
corrupted values straight through the gate (`ISSUES.md` R27).


### `expression_defensive_tests.cpp` — DEF-01..09 (222)

Contract gates rather than examples: each block guards a class of defect the audit found.

- **DEF-01** an over-deep tree (`kMaxTransformDepth + 200`) is refused at *every* public
  entry point: `simplify`, `expand`, `canonicalize`, `together`, `collect`, `horner_form`,
  `replace` return it unchanged; `factor` / `cancel_checked` report `"depth limit"`;
  `full_simplify` reports no change; `coefficient` reports not-found; `derivative` names the
  ceiling in its exception instead of running the stack out.
- **DEF-02** 117 calls over a degenerate matrix (`0`, `1`, `-1`, `x-x`, `1/0`, `0/0`, `-x`,
  `x^0`, `0^0`, `x/2`, `-x/y`, `x^2/x` × 9 transforms): no exception ever escapes the library.
- **DEF-03** rational-form extraction is checked on the **coefficient maps**, not their
  printing: `0` → num empty / den 1; `-3` → -3 (no phantom +1); `-x` → exactly one monomial
  with coefficient -1 and no constant term; `1/0`, `0/0` → `zero_denominator()`. The block
  also `static_assert`s that `RationalForm` is **not default-constructible** (the default of
  `1/1` was the structural cause of R10/R12), checks the `zero()/one()/constant()/from()`
  factories, and calls `invariant()` on every extraction (12 checks).
- **DEF-04** print/parse round trip: `print(parse(print(e))) == print(e)` over 16 forms, printed
  constants re-parse to the same value, and a corpus of forms the **engine** builds (Rational
  `Number` nodes the parser never produces: `x^(1/2)`, `(2/3)^x`, `sqrt(1/4)`, `1/(x^3-1)`) is
  checked for print stability and for value, the value oracle substituting structurally
  (`replace`) rather than by regex. Printing rationals glued was not round-trip safe: `x^1/2`
  re-parsed as `x/2` and `2/3^x` as `2/(3^x)` (R21). Falsified by printing them glued again:
  **7 `FAIL: DEF-04`**, two of them value-changing. On 2026-10-23 it gained the **R28**
  signed sums: `x + -(b+c)`, `x + -(b-c)`, `a + -(b-(c-d))`, `-(x^2) + -(2x^3 + 4x^2)`,
  `x + -(y+z) + -(w+v)`, `x - (b+c+d)` must survive print→re-parse with their value — the
  tree `Add(x, Neg(Add(b,c)))` used to print `x - b + c`. Falsified by printing the operand
  of a folded minus at sum precedence again: **5 `FAIL: DEF-04`**, all value-changing.
- **DEF-05** allocation churn (parse/clone/simplify/derivative/cancel/factor/equality/deep
  trees × 400) for LeakSanitizer in the sanitizer preset.
- **DEF-06** the ceiling has no off-by-one drift: at the ceiling → processed; past it →
  refused; wide-but-shallow (`kMaxTransformDepth / 4`) → processed. Fixtures are written
  relative to the ceiling because it is build-dependent (ASan: 1500, optimized: 4096).
- **DEF-07** the polynomial ceilings are a named type: `PolyLimits{}` equals the library
  ceilings, a zero field normalizes to the ceiling (never to unbounded, R5), the rational
  tier's pair is named, and a tight ceiling refuses `(x+y+z+w)^30` instead of expanding it.
  Falsified by setting the default to `0`: the first DEF-07 check fails.
  (R21's print fix also moved one numeric-suite expectation, `5/6x` → `5 / 6 * x` —
  the expected kind of churn when the printer stops lying.)
- **DEF-08** exponent arithmetic never wraps: `simplify`/`expand` keep `x^2147483647 * x` at
  `x^2147483648`, an exponent that cannot fit is refused (`x^INT64_MAX * x` stays a product),
  `collect` refuses to index an out-of-range exponent but still collects within range, and a
  large exponent round-trips through the printer. R24: the power combiner used `int`, so the
  addition overflowed into `x^-2147483648`. Falsified by restoring the narrowing add: three
  `FAIL: DEF-08` with the wrapped exponent in the message.

### Toolchain gates (no harness, no sanitizer)

- `sh tests/check_ownership.sh` — greps the patterns that caused real defects: a
  move/copy from `unique_ptr::release()` (R2 leaked one `Expr` per `Pattern` this way), raw
  `new`/`delete` of engine objects, and a defaulted `RationalForm()` (R10/R12). Blocking CI
  job `hygiene`. Falsified: adding `*p = std::move(*p.release())` fails the gate on that line.
- `.clang-tidy` (CI job `static-analysis`) — `bugprone-*` + `performance-*` plus three
  modernize/readability checks, with the two noisy exclusions justified in the file. Measured
  clean over all 71 library TUs and the tests with clang-tidy 14; on its first run it found
  R18 (a `struct Parser;` forward declaration in the wrong namespace) and four unannotated
  `__int128 → int64` narrowings, now annotated in place.

### Compile-time API gates (target `algebra_api_gate`, generated by CMake)

83 generated translation units: one that includes **every** public header (ODR /
redefinition class) and one per documented header (must be includable alone, with
`tests/api_isolation.allow.txt` recording the five deliberate parent-first sub-headers and
the reason for each). A new header is covered automatically on the next configure.
