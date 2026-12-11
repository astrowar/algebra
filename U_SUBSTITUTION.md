# U-Substitution — Implementation, Validation & Plan

> **Estado 2026-12-11 (ler antes de usar este documento como guia):** a árvore mudou desde
> que ele foi escrito — módulos moram em `src/core/<módulo>/` e a fronteira (parser, APIs que
> aceitam texto, report) em `src/frontend/<módulo>/`; o build produz `algebra_core` +
> `algebra_frontend`. O módulo de integração legado (`src/integration/`, opção
> `ALGEBRA_WITH_INTEGRATION`) foi DELETADO: só existe o Engine v2
> (`algebra::engine::integrate`). Referências antigas a esses caminhos/opção são históricas.
> Visão corrente: `README.md`, `ARCHITECTURE.md`, `TODO_PRIORITARIO.md`,
> `CORE_TEXT_INVENTORY.md`, `SIZE_PROFILER_BLOATY.md`.

Status of the u-substitution work on **Integration Engine v2** (`algebra::engine`,
`src/integration_engine/engine.cpp`), the 56-test acceptance suite, the current
baseline, the plan to close the gaps, and an architectural note on hardcoded
function names.

> Validation is **oracle-based**: a candidate antiderivative `F` is correct when
> `simplify(F'(x) - f(x))` is structurally zero, or the equality engine does not
> prove `NotEqual` (Equal is a proof, Unknown is accepted). The printed form is
> never the criterion, and results are intentionally left unsimplified. The
> engine **never fabricates**: when it lacks a rule it returns `Unevaluated`,
> never a wrong primitive and never a "non-elementary" claim.

---

## 1. What was built

The engine is a callback table folded by the `first_of` combinator. The
u-substitution strategy (`u_subst`) recognises the chain-rule reversal

```
integral  C · g'(x) · f(g(x)) dx  =  C · F(g(x))        (F' = f)
```

It is a **search**: candidate inner functions `g` are generated from the
integrand, each candidate is tested, and the first that works wins
(try / fail / next, bounded by the engine `budget` — "até esgotar as opções de
u"). On failure the engine moves to the next candidate; when none works it
refuses honestly.

### 1.1 Candidate generation (current increment)

- The integrand must be a product (`Mul`). *(Quotients are the main gap — §4.)*
- Each factor is tried as the composite `f(g)`:
  - an `Apply(name, g)` node → candidate `g` is the **argument**;
  - a `Pow(g, n)` node → candidate `g` is the **base**.
- The *other* factor must be a constant multiple of `g'` (§1.2).

### 1.2 Constant factor C

The non-`f` factor need not be exactly `g'`; it may be `C · g'`. The engine
computes the quotient `factor / g'` and requires it to `simplify` to a `Number`:

| factor / g' | simplifies to | meaning |
|---|---|---|
| `x / (2x)`  | `1/2` | C = 1/2 — accepted |
| `3x / (2x)` | `3/2` | C = 3/2 — accepted |
| `x / (x^2)` | `1/x` | not constant — **refused** |

A non-constant ratio is an honest refusal; `C` is never guessed.

### 1.3 Antiderivative construction (`anti_in_u`)

`F(g)` is built directly for the recognised families:

| family `f(g)`             | `F(g)`              |
|---------------------------|---------------------|
| `exp(g)`                  | `exp(g)`            |
| `sin(g)`                  | `-cos(g)`           |
| `cos(g)`                  | `sin(g)`            |
| `sqrt(g)` = `g^(1/2)`     | `g^(3/2) / (3/2)`   |
| `g^n`                     | `g^(n+1) / (n+1)`   |

`n = -1` (→ `log`) **is handled** (returns `log(g)`); the `Pow` branch reads its
exponent via `exponent_num`, so the parser's unfolded forms (`Neg`, `Number/Number`
`Div`) work too.

### 1.3b Quotients — `u_quotient` (Phase 1)

`Div` integrands are recognised as `integral C·g'(x)/d(g(x)) dx = C·G(g(x))`
for the denominator shapes we can antidifferentiate directly:

| denominator `d(g)`    | `G(g)`      |
|------------------------|-------------|
| `g`                    | `log(g)`    |
| `1 + g²`               | `atan(g)`   |
| `sqrt(1−g²)`           | `asin(g)`   |
| `sqrt(1+g²)`           | `asinh(g)`  |

The numerator must be a constant multiple of `g'` (the same quotient test as on
products); a non-constant ratio is an honest refusal. The whole denominator is
also tried as `g` itself, so e.g. `3x²/(1+x³) → log(1+x³)` needs no shape pattern.

### 1.4 Where the code lives

- `src/integration_engine/engine.cpp` — `anti_in_u`, `u_subst`, the strategy
  hub (`u_subst` sits **before** `by_parts`: an exact `g'·f(g)` product is the
  chain-rule reversal handled directly; `by_parts` would only fail on it).
  The hub is a tiered ladder, simplest → most complex (identities/linearity →
  direct kernels → grouped u-sub via `product_pairs` + reversed-quotient
  recognisers → by-parts → shape rules → registry rows → reductions → trig →
  partial-fraction bridge → identity retry); every recursion re-enters the same
  hub, so no deeper technique outranks a shallower one inside residuals. Full
  map: `GENERAL_FORMULAS_INTEGRATION.md`.
- `include/algebra/integration_engine/engine.hpp` — public API + design note.
- `tests/integration_engine_tests.cpp` — acceptance tests (IE-01…99, GF);
  `tests/hyperbolic_inverse_trig_tests.cpp` — the family-parity matrix
  (HB/HR/HX/RG/IP/ID).

---

## 2. Tests added

`IE-61 … IE-71` in `tests/integration_engine_tests.cpp` (u-substitution over
products), plus `IE-72 … IE-79` (Phase 1 — quotients): log/atan/asin/asinh
quotients, the `n=-1` power case, and an honest quotient refusal
(`x²/(x²+1)` — non-constant ratio). Suite status: **79 IE checks, 0 failures**;

- **C = 1:** `2x·sqrt(x^2+1)`, `2x·(x^2+1)^3`, `2x·exp(x^2)`, `2x·sin(x^2)`, `2x·cos(x^2)`.
- **C ≠ 1:** `x·sqrt(x^2+1)`, `3x·sqrt(x^2+1)`, `x·(x^2+1)^5`, `x·exp(x^2)`, `x·sin(x^2)`.
- **Honest refusal:** `x·sqrt(x^2+1)·cos(x)` (the non-`g'` factor is not a constant
  multiple of `g'`).

Suite status: **100% (71 IE checks, 0 failures)**; ASan + UBSan clean; ownership
gate clean. Size impact under EMBEDDED flags: `engine.cpp` 33 167 → 35 931 B
text (**+2.7 KB, ~8%**).

---

## 3. The acceptance suite (56 tests)

The user-provided **U-Substitution Integration Test Suite** (Levels 1–10,
U001–U056). Every integral is solvable by u-substitution alone (no by-parts, no
partial fractions, no trig identities). Correctness is checked by the derivative
oracle, not by printed form.

### 3.1 Baseline (current engine, before Phase 1)

```
PASS = 21 / 56    UNEVAL = 35    wrong answers = 0    ResourceLimit = 0    parse-fail = 0
```

The engine is **safe but incomplete**: it never fabricates or errs (0 unverified);
it refuses honestly wherever it lacks a rule.

**Passing (21):** U001–U004, U006–U012, U016, U018, U028, U039, U040, U041,
U043, U045, U047, U048 — i.e. power / exp / sin / cos with C=1 and C≠1, plus the
basic complex cases.

**Refused (35):** U005, U013, U014, U015, U017, U019–U027, U029–U038, U042,
U044, U046, U049–U056.

### 3.2 Suite status by level

| Level | Range | Focus | Status |
|---|---|---|---|
| 1 — Trivial | U001–U005 | basic inner+derivative | 4/5 (U005 division) |
| 2 — Linear/poly | U006–U011 | constant factors | 6/6 |
| 3 — Nested | U012–U017 | composition | 2/6 |
| 4 — Trigonometric | U018–U022 | trig composites | 1/5 |
| 5 — Inverse trig | U023–U027 | asin/atan derivatives | 0/5 |
| 6 — Radicals | U028–U033 | fractional powers | 1/6 |
| 7 — Log/exp | U034–U039 | log derivatives | 1/6 |
| 8 — Constant factor | U040–U044 | coefficient normalization | 3/5 |
| 9 — Complex | U045–U050 | complex substitution | 3/6 |
| 10 — Difficult | U051–U056 | deep patterns | 0/6 |

---

## 4. Gap analysis

| Category | Tests (count) | Root cause |
|---|---|---|
| **Division** (integrand is `Div`) | U005, U014, U017, U021, U023–U027, U029–U031, U033, U034–U038, U042, U044, U046, U049, U051–U053, U055, U056 **(27)** | `u_subst` only matches `Mul`, not `Div` |
| **Deep composition** | U013, U015, U050, U054 **(4)** | `exp(exp(...))` nesting |
| **Fractional exponent** | U032 **(1)** | `Pow` branch requires a `Number` exponent; `^(-3/2)` is a `Div` |
| **Structural rigidity** | U019, U020, U022 **(3)** | sign/order of `g'`; `g'` not a single top-level factor |

**Dominant cause: division (27/35).** Many of those also require new families:
`1/u → log`, `1/(1+u²) → atan`, `1/√(1−u²) → asin`, `1/√(1+u²) → asinh`.

> Note: a couple of the suite's *printed* expected values appear to contain typos
> (e.g. U002 shows `(x³+4)⁸/24` but `∫3x²(x³+4)⁷dx = (x³+4)⁸/8`, which is what the
> engine returns and the oracle confirms). Because validation is oracle-based,
> these do not affect correctness; the suite's expected column should be
> reconciled separately.

---

## 5. Plan

1. **Quotients + inverse-trig/log families** → unlocks ~20 tests (biggest win).
   Handle `Div` integrands; add `1/u→log`, `1/(1+u²)→atan`, `1/√(1−u²)→asin`,
   `1/√(1+u²)→asinh`. *(DONE — `u_quotient`, IE-72…IE-79.)*
2. **Fractional/negative exponents** — use `exponent_num` in the `Pow` branch
   (U032, and helps the radical cases U029–U031, U033).
3. **Log family + nested log** — U034, U035, U038, U052, U055.
4. **Structural robustness** — simplify the quotient more aggressively; regroup
   factors so `g'` need not be a single top-level factor (U019, U020, U022).
5. **Deep composition** — `exp(exp(...))` etc. (U013, U015, U050, U054); hardest.

---

## 6. Architectural note: avoid hardcoded function names — **DONE**

The registry exists: **`algebra/funclib`** (`include/algebra/funclib/funclib.hpp`,
`src/funclib/funclib.cpp`). One table, one row per known function:

```
Entry { name, Kind, anti_composed(g), integrate_self(x) }
```

- `anti_composed(g)` — the chain-rule reversal F(g) used by u-substitution;
- `integrate_self(x)` — the direct rule ∫f(x)dx for inner == x.

Plain rows with function pointers (no virtuals/RTTI/`std::function`) — the same
size discipline as the strategy table. The integration engine now consults it:
six of its strategies (exp/sin/cos, hyperbolic, log-self, inverse-trig-self, tan,
cot) collapsed into ONE registry-driven `self_rule`; the trig pair facts
(sec·tan, csc²…) are keyed by `Kind`; `u_subst` builds F(g) from each row's hook;
`u_quotient` maps denominator shapes to registry entries. Remaining string literals
in `engine.cpp` are only the four shape→function lookup KEYS (log/atan/asin/asinh)
— the knowledge of what each function *is* lives in funclib alone.

Adding a function = one row (+ hooks when it has rules). Rows that honestly lack a
rule (sec, csc, atan/asin/acos composition) stay null — declining is the contract.
Tests: FL-01…FL-05 (`tests/funclib_tests.cpp`) + IE-80 (registry-driven ∫asinh(x)).
The new `asinh` row also unlocked ∫asinh(x)dx = x·asinh(x) − √(1+x²).

**Still open:** migrating the LEGACY modules (`src/integration/*`,
`derivative_detail.cpp`, `simplify_elementary.cpp`, `trig_expand.cpp`) off their
own literals — mechanical, do it opportunistically as those files are touched.

---

## 7. Current git state

Committed as `db44e4b` and pushed to `origin/main`; developed on top of
`96685a5`. The changed files were:

```
 M include/algebra/integration_engine/engine.hpp   (comment correction)
 M src/integration_engine/engine.cpp               (u_subst + constant factor C)
 M tests/integration_engine_tests.cpp              (IE-61..IE-71)
```

Phase 1 (quotients + inverse-trig/log families, §5) is **not yet started**; the
hardcoding decision (§6) should be settled first. Sections 8–10 below add a
further test group (U057–U068) and the candidate-ranking direction — **not yet
implemented**.

---

## 8. Costly and Misleading U-Substitution Choices (U057–U068)

A further test group (suite §14) targeting an important CAS problem: picking a
substitution that is mathematically valid but computationally **poor** — one that
inflates the expression, adds nesting, or leaves another substitution to do.
Every integral here is still solvable by u-substitution alone. The goal is to
check that the engine **prioritises the best `u`**, not merely the first one it
finds.

A poor choice of `u` may grow the tree, introduce nested functions, produce
complicated inverse expressions, enlarge intermediate expressions, require extra
simplification, or create excessive recursive transformations.

### 8.1 The tests

| ID | Integral | Preferred `u` | Expected result | Costly alternative |
|----|----------|---------------|-----------------|--------------------|
| U057 | `2x(x^2+1)^7` | `x^2+1` | `(x^2+1)^8/8` | `x^2` → `(u+1)^7` |
| U058 | `6x^2(2x^3+5)^9` | `2x^3+5` | `(2x^3+5)^10/10` | `x^3` |
| U059 | `2x·exp(x^2)·exp(exp(x^2))` | `exp(x^2)` | `exp(exp(x^2))` | `x^2` (needs another subst.) |
| U060 | `4x·exp(2x^2+1)·(exp(2x^2+1)+3)^8` | `exp(2x^2+1)+3` | `(exp(2x^2+1)+3)^9/9` | `2x^2+1` |
| U061 | `2x/((x^2+1)·log(x^2+1))` | `log(x^2+1)` | `log(abs(log(x^2+1)))` | `x^2+1` |
| U062 | `12x^2/((2x^3+1)·log(2x^3+1))` | `log(2x^3+1)` | `2·log(abs(log(2x^3+1)))` | `2x^3+1` |
| U063 | `6x^2·sqrt(2x^3+5)` | `2x^3+5` | `(2/3)(2x^3+5)^(3/2)` | `sqrt(2x^3+5)` |
| U064 | `8x^3/(x^4+1)^(3/2)` | `x^4+1` | `-4/sqrt(x^4+1)` | `1/sqrt(x^4+1)` |
| U065 | `6x^2·cos(2x^3+1)` | `2x^3+1` | `sin(2x^3+1)` | via `sin(2x^3+1)` (inverse route) |
| U066 | `6x^2/(1+(2x^3+1)^2)` | `2x^3+1` | `(1/2)·atan(2x^3+1)` | `atan(2x^3+1)` |
| U067 | `2z·exp(z^2)·exp(exp(z^2))` | `exp(z^2)` | `exp(exp(z^2))` | `z^2` |
| U068 | `2z/(z^2+1)·(log(z^2+1))^7` | `log(z^2+1)` | `(log(z^2+1))^8/8` | `z^2+1` |

U067/U068 use the complex variable `z`; U068 is local on a domain avoiding the
branch cut and singularities.

### 8.2 Baseline (before Phase 1/2; re-measured after)

```
baseline:  PASS = 4 / 12    UNEVAL = 8    wrong answers = 0    ResourceLimit = 0
re-measured (post Phase 1+2+3, tools/usub_probe.cpp):
           PASS = 12 / 12   UNEVAL = 0    wrong answers = 0    ResourceLimit = 0
```

Passing: **U057, U058, U063, U065** at baseline — the engine already prefers the
complete inner expression, so the costly alternatives are never even tried.

Phase 1+2 unlocked five more, all oracle-confirmed:

| Test | Integral | Now returns |
|---|---|---|
| U061 | `2x/((x²+1)·log(x²+1))` | `log(log(x²+1))` — product denominator A·g |
| U062 | `12x²/((2x³+1)·log(2x³+1))` | `2·log(log(2x³+1))` — same, C=2 via GCD cancel |
| U064 | `8x³/(x⁴+1)^(3/2)` | power rule on the exponent → `-4/√(x⁴+1)` form |
| U066 | `6x²/(1+(2x³+1)²)` | `atan(2x³+1)` — Phase 1 shape |
| U068 | `2z/(z²+1)·(log(z²+1))⁷` | `(log(z²+1))⁸/8` — shared ratio probe |

Step 5 (nested composites) closed the rest — **U059/U060/U067 now pass** with the
preferred `u` from §8.1 (`exp(x²)`, `exp(2x²+1)+3`, `exp(z²)`). The blocker was
not candidate generation but ORDER: the chain rule emits `g'` with its factors
permuted (`e^(x²)·(2x)` vs the integrand's `2x·e^(x²)`), so the structural
comparison refused what is the same product. Fix: `same_up_to_factors` in
`engine.cpp` — flatten both sides' `Mul` chains and compare factor multisets
(exactly the commutative identity; no simplification, deterministic, O(n²) over
a handful of factors). Acceptance tests IE-85/IE-86.

The ratio probe is now shared (`constant_ratio` in `engine.cpp`): fold both sides
with `together` (the chain rule emits `g'` unfurled as `1/(x²+1)·(2x)`), compare
structurally, then simplify, then `cancel_checked`'s polynomial GCD when the
quotient stays nested (`(24x⁵+12x²)/(12x⁵+6x²) → 2`). Acceptance tests:
IE-81…IE-84 (product/power denominators + honest refusal).

### 8.3 Notes

- **No explicit candidate ranking yet.** The engine tries candidates and takes the
  first that succeeds. For U057–U065 it happens to pick the good `u` because
  candidate generation produces the complete inner function; the ranking / cost
  function (§9) is what would make this *deliberate* and let the engine penalise a
  valid-but-costly `u` when both are genuine candidates.
- **Suite expected-value typos.** As with U002 (§4), a few printed expected values
  disagree with the integrand as written — e.g. U058 shows `(2x^3+5)^10/20` but
  `integral 6x^2(2x^3+5)^9 dx = (2x^3+5)^10/10`; U063 shows `(1/3)(2x^3+5)^(3/2)`
  but the integral is `(2/3)(2x^3+5)^(3/2)`. Validation is oracle-based (`F'=f`),
  so these do not affect correctness; the engine returns the right result for the
  integrand as written. The expected column should be reconciled.

---

## 9. Substitution Candidate Ranking

The engine should evaluate several candidate substitutions before committing to
one (suite §15). Criteria:

| Criterion | Description |
|-----------|-------------|
| Derivative match | How closely `g'(x)` matches the remaining integrand |
| Expression size | Size of the transformed expression tree |
| Nesting depth | Does the substitution remove nested functions? |
| Operation count | Does it reduce expensive operations? |
| Simplification cost | How hard the resulting normalization is |
| Remaining substitutions | Does it require another substitution? |
| Branch complexity | Does it introduce branch-sensitive functions? |

A possible cost function:

```
C(u) = w1·N + w2·D + w3·O + w4·M + w5·R
```

`N` transformed node count, `D` nesting depth, `O` operation count, `M` estimated
simplification cost, `R` remaining recognisable substitutions. Lower is preferred.

### 9.1 The key ranking rule

Prefer a candidate that yields an **immediate elementary integral** over one that
yields **another nested substitution**. For `integral 2x·exp(x^2)·exp(exp(x^2)) dx`:

- **A:** `u = exp(x^2)` → `integral exp(u) du` (a direct rule). **Prefer.**
- **B:** `u = x^2` → `integral exp(u)·exp(exp(u)) du` (still needs a substitution).

A reduces the problem to a direct rule; B does not.

---

## 10. Additional Assertions & Benchmarking

For U057–U068, beyond `F'(x) = f(x)`, the engine should:

- generate multiple substitution candidates and deduplicate equivalent ones;
- identify the simplest useful inner function;
- consider complete composite expressions;
- avoid unnecessary inverse functions and radical transformations;
- penalise nested substitutions when a direct one exists;
- keep candidate ranking **deterministic**;
- respect resource limits.

### 10.1 Distinction

A costly substitution is **not** necessarily incorrect. The objective is to verify
the engine picks an efficient path when a better candidate exists; correctness
remains `F'(x) = f(x)`. The optimisation goal is to minimise computational cost,
not merely the transformation count.

### 10.2 Benchmarking recommendation (future work)

Record, per test, not only the result but also:

- **nodes generated** (intermediate expression growth);
- **candidates explored** (the engine's `firings` is the current proxy);
- **simplifications performed**.

This detects performance regressions even when the mathematical result stays
correct. The engine currently exposes only `firings` (callback invocations);
node-count and simplification-count metrics are **not yet instrumented**.

**Acceptance criterion:** all of U057–U068 solved by u-substitution alone, with
the selected substitution avoiding unnecessary intermediate complexity.