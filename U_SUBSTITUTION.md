# U-Substitution — Implementation, Validation & Plan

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

`n = -1` (→ `log`) is **not yet** handled (returns null) — planned for Phase 1.

### 1.4 Where the code lives

- `src/integration_engine/engine.cpp` — `anti_in_u`, `u_subst`, the strategy
  table (`u_subst` sits **before** `by_parts`: an exact `g'·f(g)` product is the
  chain-rule reversal handled directly; `by_parts` would only fail on it).
- `include/algebra/integration_engine/engine.hpp` — public API + design note.
- `tests/integration_engine_tests.cpp` — acceptance tests.

---

## 2. Tests added

`IE-61 … IE-71` in `tests/integration_engine_tests.cpp`:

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
   `1/√(1+u²)→asinh`.
2. **Fractional/negative exponents** — use `exponent_num` in the `Pow` branch
   (U032, and helps the radical cases U029–U031, U033).
3. **Log family + nested log** — U034, U035, U038, U052, U055.
4. **Structural robustness** — simplify the quotient more aggressively; regroup
   factors so `g'` need not be a single top-level factor (U019, U020, U022).
5. **Deep composition** — `exp(exp(...))` etc. (U013, U015, U050, U054); hardest.

---

## 6. Architectural note: avoid hardcoded function names

Function names (`sin`, `cos`, `tan`, `sqrt`, …) are currently hardcoded as string
literals in many places, which makes adding or changing a function a scattered,
error-prone edit. Measured occurrences across `src/`:

```
sin 141   cos 140   sqrt  99   log   83   exp   63   tan   47   abs   41
cosh  37   sinh  35   asin  25   atan  24   acos  12   tanh  13
sec    9   csc    9   cot    8
```

Files with the most literals: the legacy `src/integration/*` modules, then
`src/integration_engine/engine.cpp` (47), `src/derivative/derivative_detail.cpp`
(31), `src/simplify/simplify_elementary.cpp` (25), `src/trig/trig_expand.cpp` (24).

**Direction (decision pending):** introduce a central **function registry** —
one table describing each known function (name → derivative rule, antiderivative
rule, composition/chain behaviour) — that the engine and derivative modules
consult, so that adding a function is (mostly) a single table row rather than
edits scattered across strategies. This directly serves Phase 1 (which adds
atan/asin/asinh) and should be decided **before** adding more hardcoded families.

**Trade-off to weigh:** the registry adds indirection and some size (name strings
+ table), in tension with the engine's size-optimisation goal. A raw table of
function pointers (no `std::function`, no RTTI, no virtuals) keeps it small — the
same discipline already used for the strategy table.

---

## 7. Current git state

Uncommitted on top of `96685a5` (Integration Engine v2):

```
 M include/algebra/integration_engine/engine.hpp   (comment correction)
 M src/integration_engine/engine.cpp               (u_subst + constant factor C)
 M tests/integration_engine_tests.cpp              (IE-61..IE-71)
```

Phase 1 (quotients + inverse-trig/log families) is **not yet started**; the
hardcoding decision (§6) should be settled first.