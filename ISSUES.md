# Points of Attention — algebra

> The original numbered issues #1–#7 (flatten_add negation, Pow overflow, decimal
> literals, `to_key_str` precision, dead `node_traits.hpp`, CMake warning flags,
> `replace` double-move) were all resolved and removed from this list on 2026-10-08.

---

## 2026-10-08 — Canonicalization spec: parser fix + `canonicalize`

Driven by `Expression_Tree_Canonicalization_Specification.md` (§2 Expression
Tree, §3 Canonicalization).

### P1. Parser — `-x^2` grouped as `(-x)^2`, not `-(x^2)` — **RESOLVED**

**File:** `include/algebra/parser.hpp`

The old grammar `power = factor ('^' power)?` with `factor = '-' factor | ...`
let the unary minus wrap the base *before* `^` applied, so `-x^2` parsed as
`Pow(Neg(x), 2)` = `(-x)^2`. The spec (ET-06) and standard math convention want
`Neg(Pow(x, 2))` = `-(x^2)` — `^` binds tighter than unary minus.

**Fix:** insert a `unary = '-' unary | power` level between `term` and `power`,
rename the old `factor` to `primary` (minus removed from it), make the exponent
`power = primary ('^' unary)?`, and have `term` consume `unary`. Verified AST:
`-x^2 → Neg(Pow(x,2))`, with `x^2^3`, `x^-2`, `2^-3`, `-x^2*y`, `--x`, `x*-1`
all unchanged. `print()` masks this (both groupings print `-x^2`), so the test
checks the AST, not the print.

### P2. `x(y+1)` parsed as a function call, not a product — **RESOLVED**

**File:** `include/algebra/parser.hpp` (`default_variable_names()`, `primary()`, `parse()`)

A bare `name` immediately followed by `(` is now disambiguated by a variable set:
`name(` is a function call `Apply(name, ...)` only when `name` is **not** in the
variable set; otherwise it is a variable and the `(` becomes implicit
multiplication. The default variable set is `x,y,z,w,a,b,c`
(`default_variable_names()`), so `x(y+1)` → `Mul(x, Add(y,1))` (spec ET-07 met)
while `f(x)` → `Apply(f, [x])`. The set is an optional `parse()` argument, so
callers can override it (e.g. excluding `x` makes it a function).

**Fix:** add `default_variable_names()` + a `variables` member to `Parser`;
`primary()` builds `Apply` only when the name is NOT in the set. ET-07 now
asserts `Mul(x, Add(y,1))`; a new ET-07b asserts the override yields
`Apply(x, [y+1])`.

### Note — `canonicalize` added (spec §3)

**File:** `include/algebra/canonicalize.hpp` (new)

Implements the spec's canonicalization contract: deterministic, idempotent
(`C(C(e)) ≡ C(e)`), semantics-preserving AC standardization for `Add`/`Mul`
(flatten + stable sort), universal identity elimination (`0` in sums, `1` in
products), and double-negation removal. Deliberately **not** expansion (CA-08),
**not** like-term combination (CA-07 — that stays in `simplify`), **no**
`Apply`-arg reordering (CA-10), and **no** conditional rules (CA-11/12: `x/x`,
`sqrt(x^2)` left intact). Acceptance tests CA-01..12 + ordering/idempotence
checks are in `tests/expression_tests.cpp`.

---

## 2026-10-22 — Robustness and hygiene audit (limits, refusals, lifetime, warnings, CI)

No new mathematics. This pass looked for ways the engine can **crash, hang, leak, report a
conclusion it did not prove, or silently stop checking**, and fixed what it found. Every
item below was reproduced on `HEAD` before being fixed; the regression tests are
`ROB-01`…`ROB-07` in `tests/expression_robustness_tests.cpp`.

| # | subsistema | estado | o que estava errado |
|---|---|---|---|
| `R1` | `rewrite` + `equality` | **resolvido** | two `struct ResourceUsage` in `namespace algebra` |
| `R2` | `rewrite/rule.cpp` | **resolvido** | `std::move(*p.release())` leaked one `Expr` per `Pattern` |
| `R3` | `polynomial`, manipulation | **resolvido** | `add_term` overflow guards ignored (`[[nodiscard]]` warnings) |
| `R4` | `polynomial_ops.cpp` | **resolvido** | a zero divisor threw `std::runtime_error` |
| `R5` | `polynomial.hpp` | **resolvido** | `max_monomials = 0` meant *no bound*; only some callers bounded |
| `R6` | `parser`, `expr` | **resolvido** | 50 000 nested parens overflowed the stack (parse and destruction) |
| `R7` | `parser_condition.hpp` | **resolvido** | a second `class Parser` in the same namespace |
| `R8` | `tests` | **resolvido** | expression tests used `assert()`: 28 of 40 files were compiled no-ops |
| `R9` | build | **resolvido** | 35 warnings, no CI, no install rule, no umbrella, orphan duplicate file |
| `R10` | `rational_extract.cpp` | **resolvido** | `together(0)` returned `1`; `together(1/0)` returned `1`; `simplify(0/0)` returned `0` |
| `R11` | `simplify`/`expand`/`factor` | **mitigado** | recursive passes overflowed the stack on deep input; they now refuse first |
| `R12` | `rational_extract.cpp` | **resolvido** | `together(-3)` returned `1`, `together(-x)` returned `1 - x` |
| `R13` | `expr_print.cpp` | **resolvido** | `(-2)^2` printed as `-2^2`, which re-parses to `-4` |
| `R14` | `apart` | **resolvido** | `apart(x/2)` returned `x`: a numeric denominator and the whole part were dropped |
| `R15` | `elementary_types.hpp` | **resolvido** | `RewriteContext` was a struct in one header and an alias in another |
| `R16` | `limits.hpp` | **resolvido** | the depth ceiling was calibrated for optimized builds; ASan frames overflowed inside it |
| `R17` | `polynomial.hpp` | **resolvido** | two positional `int` ceilings, swapped at the call site and silently wrong |
| `R18` | `parser_detail.hpp` | **resolvido** | `struct Parser;` forward-declared in the wrong namespace |
| `R19` | `num_value.hpp` | **resolvido** | the `Real` enumerator shadowed the `Real` alias — 334 `-Wshadow` warnings |
| `R20` | CI | **adicionado** | grep gate for the ownership patterns that only LeakSanitizer used to see |
| `R21` | `expr_print.cpp` | **resolvido** | a `Rational` leaf printed glued: `x^1/2` re-parsed as `x/2`, `2/3^x` as `2/(3^x)` |
| `R22` | CI / toolchain | **ativo** | `format-check` and clang's `-Wshadow` are not blocking jobs yet |
| `R23` | CI / toolchain | **resolvido** | the `static-analysis` job was green because clang-tidy parsed nothing |
| `R24` | `simplify` | **resolvido** | powers were combined with `int` exponents: `simplify(x^2147483647*x)` → `x^-2147483648` |
| `R25` | `solve` | **resolvido** | a term's degree was read as `int` and used to index a dense coefficient vector — `solve(x^2147483648)` segfaulted |
| `R26` | `factor_terms` | **resolvido** | the coefficient GCD restarted whenever it reached 1: `factor_terms(3x²+5x+7)` pulled a factor out of a primitive polynomial |
| `R27` | `simplify` | **resolvido** | a `Neg` inside a product had its sign counted twice: `expand((x+1)²(x-1)²)` denoted x⁴+18x³−62x²+1 |
| `R28` | `expr_print.cpp` | **resolvido** | a sum printed after a folded minus was printed flat: `Add(x, Neg(Add(b,c)))` → `x - b + c`, which re-parses elsewhere |
| `R29` | `simplify` / `flatten_add` | **resolvido** | a minus over a *nested* sum left an opaque signed chunk whose sign was applied again: `a-(b-(c-d))` → `a-b-c-d`; 156 of 1497 probe comparisons were wrong |
| `R30` | `collect` | **resolvido** | `strip_var` dropped a term's `Neg` once its powers were consumed: `collect(-(x²+1), x)` → `x²-1` |
| `R31` | `polynomial` | **resolvido** | the monomial order was not a monomial order, so division stopped on divisors that divide: `polynomial_gcd(x²+2xy+y², x+y)` → `1`, no multivariate fraction cancelled |
| `R32` | `polynomial` | **resolvido** | the GCD loop was sound but not a GCD over `ℚ[x,y]`: `gcd(x²y+xy², x²−y²)` → `1` though both carry `x+y`; now a real content + fraction-field GCD, and `cancel_checked` cancels partial multivariate factors |


### R1. Two different `struct ResourceUsage` in `namespace algebra` — **RESOLVED**

**Files:** `include/algebra/equality/equality_types.hpp`, `include/algebra/rewrite/replace.hpp`

The equality engine's `ResourceUsage { steps, nodes, depth }` and the rewrite engine's
`ResourceUsage { matches, rewrites, rules_tried, passes }` were distinct types with the
same name in the same namespace. Any TU that included both — which is exactly what a
convenience umbrella header does — failed to compile with a redefinition error. The
rewrite-engine one is now `RewriteUsage` (`RewriteResult::usage` likewise). Found by
adding `<algebra/algebra.hpp>`, which the README had promised since the reorganization.

### R2. `Pattern` / `Replacement` leaked one `Expr` per construction — **RESOLVED**

**File:** `src/rewrite/rule.cpp` (`Pattern::Pattern`, `Replacement::Replacement`)

```cpp
auto compiled = rename_tree(*tree, rename);
tree_ = std::move(*compiled.release());   // contents moved, root object never freed
```

`release()` discarded the only handle to the compiled root node, leaking `sizeof(Expr)`
per rule built (the children were moved out correctly, so the leak looked small: 58
allocations across the rewrite suite, and every rule built at startup kept leaking).
Now `tree_ = std::move(*compiled);`. Found by the ASan/UBSan CI job added in this pass —
the leak was invisible to every previous test because nothing tracked allocations.

### R3. Overflow guards whose verdict was thrown away — **RESOLVED**

**Files:** `src/polynomial/polynomial_ops.cpp`, `src/manipulation/apart_1.cpp`,
`apart_3.cpp`, `factor_terms.cpp`, `horner.cpp`, `tests/expression_overflow_tests.cpp`

`polynomial::add_term` returns `false` when a coefficient overflowed — it *is* the
overflow guard — and **19 call sites ignored the return value** (`[[nodiscard]]` produced
19 warnings that had been living in the build log). Ignoring it does not crash anything:
it leaves a partially built map that downstream code reads as a polynomial. Each site now
handles the refusal with the contract its caller expects: `poly_ops::divide` clears the
quotient and returns the remaining dividend (an aborted expansion means "nothing proved",
and the GCD loop reads the empty quotient as "stop"), `apart_1` refuses the decomposition,
`apart_3` leaves the fraction undecomposed, `factor_terms` leaves the sum expanded,
`horner_form` abandons the nesting. The contract is now written in
`include/algebra/polynomial/polynomial_ops.hpp`.

### R4. `polynomial_divide` threw on a zero divisor — **RESOLVED**

**Files:** `src/polynomial/polynomial_ops.cpp`, `include/algebra/polynomial/polynomial_ops.hpp`

`polynomial_divide(parse("x"), parse("x-x"), "x")` aborted the caller with
`polynomial_divide: zero divisor`. A divisor that simplifies to zero is a *mathematical*
refusal, and the engine's stated contract is that incompleteness is reported, never thrown
(only use errors throw). `divide_maps` now returns `std::nullopt` for every refusal —
non-polynomial side, coefficient overflow, zero divisor — `polynomial_divide` returns the
expanded inputs unchanged, and `polynomial_remainder` returns the dividend unchanged.
ROB-06. The remaining `throw` sites that should be statuses (`derivative` of `fact(f(x))`,
`solve_system` beyond 2×2) are tracked in `TODO_CAPACIDAD.md`.

### R5. `max_monomials = 0` meant "no bound", and only some callers passed a bound — **RESOLVED**

**Files:** `include/algebra/core/limits.hpp` (new, aliased as `<algebra/limits.hpp>`),
`src/polynomial/polynomial.cpp`, `src/manipulation/expand.cpp`

The polynomial ceiling existed but was opt-in: `try_to_polynomial(e, out)` defaulted to
`0`, and the guard was `if (max_monomials > 0 && …)`. Consequences measured on `HEAD`:

```
expand((w+x+y+z)^20)    9.8 s, 58 909 chars of output
expand((x+y+z+w)^100)   returned un-expanded after 347 ms of wasted work
```

Now the bound is a property of the library (`kDefaultMaxMonomials` 4096,
`kDefaultMaxPolyDegree` 4096), the `Pow` extraction checks the ceilings **at every step of
binary exponentiation** instead of paying for the full map first, and `expand()` uses a
stricter ceiling (`kMaxExpandMonomials` 1024) plus a distribution budget
(`kMaxExpandSteps` 100 000). Stopping is always safe: what comes back is an un-distributed
power or product, i.e. an **equivalent** expression, never a wrong one. Explicit limits
(the equality tiers, via `ResourceLimits`) are unchanged, so no equality behaviour moved:
the suite is 167/167 as before. Callers must not be able to request unbounded work —
including via `try_to_polynomial(e, out, 0, 0)`, which is why the sentinel is "use the
default" rather than "no bound". The equality tiers keep passing their explicit
`ResourceLimits` and their suite is unchanged (all checks pass, same as before this
change). ROB-01/02/03.

### R6. Deep expressions killed the process — **RESOLVED (parser + lifetime)**

**Files:** `include/algebra/parser/parser.hpp`, `src/parser/parser.cpp`,
`include/algebra/parser/parser_condition.hpp`, `src/parser/parser_condition.cpp`,
`include/algebra/expr/expr.hpp`

`((((x+1)+1)…)`) worked at `n = 5000` and segfaulted at `n = 20000`, inside the parser.
Two independent causes:
- **Parser:** unbounded recursion, no nesting limit. Added a counted `DepthGuard`
  (`kMaxParseDepth` 2000 ≈ 5 frames/level, the same budget as the existing 10 000-term
  token cap) and an optional `max_nesting` argument on `parse` and `parse_condition`.
  Over-nesting is an **input error** and is reported as a parse error, like every other
  malformed input.
- **Lifetime:** `Expr`'s implicitly generated destructor recursed one frame per level, so
  *freeing* a deep tree crashed even when building it succeeded. `~Expr`, `clone()`,
  `free_variables()` and the new public `depth()` are now iterative (worklist), and
  `depth()` is capped by `kMaxReportedDepth`. A 100 000-level tree can now be cloned,
  walked and destroyed, and the whole suite passes under ASan. ROB-04/05.

**Still open:** the transforms (`simplify`, `canonicalize`, `expand`, `derivative`) are
recursively shaped and remain stack-bounded; tracked in `TODO_ROBUSTEZ_E_HIGIENE.md` §3.

### R7. A third `Parser` class in `algebra::detail::parser`, in a different header — **RESOLVED**

**Files:** `include/algebra/parser/parser.hpp` (the expression parser),
`include/algebra/parser/parser_condition.hpp` (the condition parser)

Both headers defined `class Parser` in `algebra::detail::parser`, and
`parser_condition.hpp` *includes* `parser.hpp`. Any TU that included both got a
redefinition error — the same latent trap as R1, invisible because nothing included both.
The condition parser now derives from the expression parser (`Base` alias) and reuses its
`peek`/`expect`/`skip`/`match_name` helpers instead of re-declaring them; the duplicated
`skip_if_name` was removed.

### R8. Expression tests were `assert()`-based — silence is not passing — **RESOLVED**

**Files:** `tests/expression_framework.hpp`, `tests/expression_overflow_tests.cpp`,
`tests/expression_numeric_tests.cpp`

The expression suite checked its results with `assert()`, which `-DNDEBUG` compiles out —
and `Release`/`RelWithDebInfo` define it. The README instructions and CI both build
`Release`, so in exactly the configurations meant to gate a change, part of the expression
suite was checking nothing at all; the
5 `-Wunused-but-set-variable` warnings in `expression_overflow_tests.cpp` were the
symptom (the variables were only ever *read* by an `assert`). The harness gained
`TEST_ASSERT`, which stays live in every configuration and reports through `test::check`
instead of aborting. Also fixed the UB in the overflow block itself: it computed
`NV{-MIN - 1}` (negating `INT64_MIN`), now written `NV{-(MIN + 1)}`.

### R9. Build hygiene: 35 warnings, no CI, no install rule, no umbrella — **RESOLVED**

**Files:** `CMakeLists.txt`, `.github/workflows/ci.yml` (new), `.clang-format` (new),
`include/algebra/algebra.hpp` (new), `pattern_matching_stress_50.cpp` (deleted)

`cmake --build build` emitted 35 warnings (19 × `-Wunused-result`, 5 ×
`-Wunused-but-set-variable`, 4 × `-Wunused-local-typedefs`, 3 × `-Wredundant-move`,
1 × `-Wpessimizing-move`, 2 × "`skey` used but never defined"). All are gone; the project
now carries `ALGEBRA_WARNINGS` (`-Wall -Wextra -Wvla -Wformat=2 -Wcast-qual`) and an
`ALGEBRA_WERROR` option, and CI builds GCC 13 + Clang 16 in Release and Debug with
`-Werror`, runs `ctest`, and runs an ASan+UBSan configuration. Added: an `install` rule
(library + headers, the README already documented consuming the engine from another
project), `<algebra/algebra.hpp>`, and `.clang-format` (the tree is *not* bulk-reformatted
— that stays an isolated commit, so `format-check` is not in the gate yet). Deleted
`pattern_matching_stress_50.cpp` from the repository root: a byte-identical duplicate of
`tests/expression_match_stress_50_tests.cpp` that no build referenced.

**Not enabled yet:** `-Wshadow` (193 pre-existing shadowings — `Real`, `var`, `e`) and
`-Wpedantic` (the `__int128` intermediate in `check_add`/`check_mul` is deliberate and
`#if defined(__SIZEOF_INT128__)`-guarded with a `__builtin_*_overflow` fallback).

### R10. `together(0)` returned `1` — a value-producing pass rewrote zero into one — **RESOLVED**

**Files:** `src/rational/rational_extract.cpp`, `src/manipulation/together.cpp`,
`src/manipulation/cancel.cpp`, `src/manipulation/apart_3.cpp`, `src/simplify/simplify.cpp`

Found by feeding the public API boring inputs after the refusal work:

```
together(0)          -> 1          cancel_checked(2*0) -> 2      apart(0*x)  -> x
together(x+0)        -> x + 1      together(1/0)       -> 1      cancel(1/0) -> 1
simplify(0/0)        -> 0
```

`RationalForm` defaults to `num = 1, den = 1`, and the `Number` case of
`try_to_rational_form` overwrote `num` **only when the value was non-zero** — so a
literal `0` extracted as the rational form \(1/1\). Every literal zero inside an
expression became a one in `together`, `cancel_checked` and `apart`: not a crash, not a
refusal, a **wrong value** returned with a straight face. An empty denominator map (the
zero polynomial, e.g. `1/0`) was then rebuilt as the numerator, and `simplify`'s `0/x → 0`
rule fired on `0/0`.

**Fix:** the zero case extracts to the empty map (the zero polynomial) as the
representation already requires; `together` / `cancel_checked` / `apart` refuse when
`RationalForm::zero_denominator()` (input unchanged, `changed = false`,
`method = "zero denominator"`); and `simplify`'s `0/x → 0` rule no longer fires when the
denominator is zero — `0/0` stays `0/0` (the equality engine already answered `NotEqual`
for both pairs, which is why the suite never saw this).

**The deeper lesson:** 40 test files never called `together("0")`. The suites are dense
where the mathematics is hard and thin where it looks trivial — adversarial *and*
degenerate inputs belong in the gate (ROB-08 now pins all of the above).

### R11. The recursive transforms still crashed on deep input — **MITIGATED (refusal)**

**Files:** `include/algebra/expr/expr.hpp` (`Expr::too_deep`), `include/algebra/core/limits.hpp`
(`kMaxTransformDepth = 4096`), and the entry points of `simplify`, `expand`,
`canonicalize`, `together`, `cancel_checked`, `full_simplify`, `factor`, `collect`,
`horner_form`, `replace`, `coefficient`, `derivative`

R6 removed the crashes in the parser and in tree lifetime, but a probe of 20 000 chained
`+` terms still died in `simplify` (`src/simplify/simplify.cpp:74`, one frame per level —
ASan: `stack-overflow`). The passes themselves are still recursive, and converting them is
a real project.

### R12. `together(-3)` returned `1` — negation accumulated into the same default — **RESOLVED**

**File:** `src/rational/rational_extract.cpp` (the `Neg` case)

R10 was not the whole story. `together(-x) → -x + 1`, `cancel_checked(-x) → 1 - x`,
`apart(-(x^2+1)) → -x^2 + 1`: the `Neg` case did `out = RationalForm{}` (whose default
`num` is the constant 1) and then **emplaced the negated monomials into it**, extracting
\(-e\) as \(1-e\). One assignment (`out.num = {}`) fixes it.

How it was found: not by reading, but by a 12 ms property probe that compares input and
output numerically (details in R14). The default-value trap fired twice in one function;
`RationalForm` should arguably have no default at all and be built through
`zero()/one()/from(num, den)` factories.

### R13. `print()` was not round-trip safe: `(-2)^2` printed as `-2^2` — **RESOLVED**

**Files:** `include/algebra/expr/expr_print.hpp`, `src/expr/expr_print.cpp`

`Expr::print` returned early for `Neg` without ever consulting `parent_prec`, so a
negated base of a `Pow` lost its parentheses: `parse("(-2)^2")` printed `-2^2`, and
re-parsing that string gives `-4` — a value changed by the display surface. This matters
beyond cosmetics: the whole suite asserts against printed strings, and any
print→parse→transform pipeline (or user copy-paste) silently changed meaning.

**Fix:** `Neg` now has a precedence rank (`prec_neg`, tighter than `*`/`÷`, looser than
`^`) and participates in the parenthesization decision. Two derivative-test expectations
were updated from `... * -sin(x)` to `... * (-sin(x))` — the new rendering is the
round-trip-safe one.

### R14. `apart` rewrites values on ordinary inputs — **RESOLVED (2026-10-23)**

**Files:** `src/manipulation/apart_3.cpp` (rewritten), `src/manipulation/apart_1.cpp` (unused)

```
antes                          depois
apart(x/2)              -> x              x / 2
apart((x^2+1)/3)        -> x^2 + 1        (x^2 + 1) / 3
apart(x^2/x)            -> x^2            x
apart(x/2/y)            -> 1 / (2y)       x / 2 / y
apart((x^2-1)/(x-1))    -> -1 / (x - 1)   x + 1
```

A numeric denominator and the whole part of the division are dropped. Previously recorded
only as a capability gap (`apart(1/(x^2 y^2))` returns the input); it is in fact a wrong
value, which is the more serious category.

**Fix.** `apart` now works on the *fraction* rather than on a list of monomials: `as_fraction`
refuses multivariate input (the algorithm is univariate by construction — it used to silently
drop a denominator that was not in the chosen variable), the whole part from polynomial
division is transported into the result (the previous code *computed* the division and threw
the quotient away), the denominator's factor powers are merged before building the system
(`{x, x-1, x-1}` → `{x^1, (x-1)^2}`, since `{x, x-1}` are distinct keys of the same factor),
and the linear-system matrix is built by substituting `var := other_factor` in the basis
polynomials instead of reading positional coefficients of an expression that may not be a
canonical polynomial in `var` (`(2x+1)/(x(x-1))` used to yield a singular matrix).

A bug living inside the fix, found while falsifying the printer gate (`R21`):
`factor_degree` walked the monomial map and returned the **first** positive exponent of
`var` — but the map is sorted by monomial, so `x^2 + x + 1` answered degree **1**. The
partial-fraction system was then too small, hence singular, and `apart` *refused* a
denominator that factors over Q. Returning the maximum exponent instead:

```
apart(1/(x^3-1))     ->  1/3 / (x - 1) + (-1/3x - 2/3) / (x^2 + x + 1)
apart(1/(x^3+1))     ->  1/3 / (x + 1) + (-1/3x + 2/3) / (x^2 - x + 1)
apart(1/(2x^2+5x+2)) ->  -1/3 / (x + 2) + 1/3 / (x + 1/2)
```

Refusals (never a wrong value): multivariate input, unfactorable denominator, degree ≥ 4
factors (closed-form roots need Cardano/Ferrari), non-real root, singular system, coefficient
overflow, and a numeric denominator with no factors. The characterization tests were deleted
in this commit and replaced by exact expectations (`AP apart(...) keeps its value`); `apart`
is back inside the numeric property loop, and the anti-vacuity threshold rose from 250 to 400
comparisons.

**Residual (tracked in `TODO_CAPACIDAD.md` §10):** factors of degree ≥ 4 stay un-decomposed,
and multivariate input is refused instead of decomposed in several variables — both are now
*visible* refusals rather than wrong values.

### R15. `RewriteContext` was both a struct and an alias — **RESOLVED (by the new gate)**

**File:** `include/algebra/elementary/elementary_types.hpp`

R1 and R7 were not the whole class: a *third* collision was waiting, undetected, because
nothing in the build ever compiled the public headers together.
`rewrite/rewrite.hpp` declares `struct RewriteContext { name; max_steps; max_rule_firings; }`
(used by `apply_rules` and seven test sites), while `elementary/elementary_types.hpp` had
`using RewriteContext = EqualityContext;` — a stale placeholder no code used. Any TU that
reached both was ill-formed; `together`+`apart`+`derivative` in one file is a perfectly
ordinary thing for a user to write.

**Fix:** the alias is gone. **Found by:** the generated all-public-headers TU (Gate A), on
its first run.

### R16. The depth ceiling was calibrated for optimized builds only — **RESOLVED**

**Files:** `include/algebra/core/limits.hpp`, `tests/expression_defensive_tests.cpp`

`kMaxTransformDepth = 4096` was chosen from an optimized build. Under
`-fsanitize=address` a pass frame is ~2-3x larger, so a 3000-node chain — comfortably
inside the ceiling — died anyway: `AddressSanitizer: stack-overflow … src/simplify/simplify.cpp:18`.
A guard whose bound is wrong for the build it runs in is not a guard.

**Fix:** the ceiling is now build-dependent (`1500` under ASan/TSan, `4096` otherwise), and
the test fixtures are expressed *relative to* it (`kMaxTransformDepth / 4` wide, `+200`
over the ceiling) so the same assertions are meaningful in every configuration.

### R21. A `Rational` leaf printed itself as something the parser reads differently — **RESOLVED**

**File:** `src/expr/expr_print.cpp`

R13 established that printing is part of the value contract, and its gate (`DEF-04`) went
green. The hole that remained was the `Number` leaf: a `NumValue` holding a `Rational` was
printed **glued**, and re-reading it did not give the tree back.

```
print(x^(1/2))     ->  x^1/2     -> re-parsed:  x^1 / 2      ->  x/2         ✗ value
print((2/3)^x)     ->  2/3^x     -> re-parsed:  2 / 3^x      ->  2/(3^x)     ✗ value
print(sqrt(1/4))   ->  1/2       -> re-parsed:  1 / 2                        ✗ text
print(1/2*x+1/3*x) ->  5/6x      -> re-parsed:  5 / 6 * x                   ✗ text
```

Values changing on the way through the display surface is the R13 class again — and the R14
fix started producing these nodes in bulk, since numerators are now rebuilt from coefficient
maps with rational coefficients. `print_into_impl` now emits a `Rational` the way the parser
builds one — `p / q`, a mul-precedence expression — and parenthesizes it wherever a tighter
operator would swallow part of it:

```
x^(1 / 2)   (2 / 3)^x   1 / 2   5 / 6 * x   (1 / 2)^(-x)
```

The gate: `DEF-04` gained a corpus of forms **built by the engine** (not by the parser),
checked both for `print → parse → print` stability and for value, with the value oracle
substituting structurally (`replace`), not by regex — the printer writes `2x / 3`, and
`2(3/4)` is not something the parser accepts. Falsified by putting the glued form back:
**7 `FAIL: DEF-04`**, two of them value-changing. One numeric-suite expectation moved with
the fix (`5/6x` → `5 / 6 * x`), which is the expected kind of churn.

The value-preservation gate (`VP`/`AP`) did **not** catch this: its corpus has no rational
exponents. Recorded in the backlog: widen the `VP` corpus with rational powers, products and
`Apply`.

### R23. The static-analysis gate was green because it analyzed nothing — **RESOLVED**

**File:** `.clang-tidy`, `.github/workflows/ci.yml`

The job was wired, `.clang-tidy` was written, and the local run reported no findings. It was
also parsing nothing: the compile database is generated by GCC, and clang-tidy could not find
libstdc++, so every TU died on `'cstdint' file not found`. A gate that cannot parse is
indistinguishable from a clean gate unless you count findings.

With the compiler's include paths passed explicitly (`--extra-arg=-isystem/...`, the exact
command is in `.clang-tidy`), the same run reported **105 findings**:

| family | count | what was done |
|---|---|---|
| `bugprone-narrowing-conversions` | 3 | **fixed by changing types** — see R24; the Sylvester builder and `collect` now refuse an exponent that does not fit its index instead of narrowing one |
| `bugprone-use-after-move` | 1 | false positive in `eliminate_3.cpp` (`eqs.swap(tmp)` repopulates the moved-from vector); `NOLINT` with the reason |
| `performance-move-const-arg` | 11 | `std::move` on a trivially copyable or const value — no move happened; removed |
| `clang-analyzer-*` (leaks, divide-by-zero) | ~40 | off with a reason: the analyzer cannot see the `Rational` invariant or the `unique_ptr` handoffs; LeakSanitizer is the gate for that class, and it is not vacuous — it caught R2 |
| `performance-faster-string-find` / `-inefficient-string-concatenation` / `-unnecessary-value-param` / `-inefficient-vector-operation` | 74 | off as a batch, with reasons: hot-path tuning, not a defect class; tracked for a measured change |
| `bugprone-easily-swappable-parameters` / `bugprone-branch-clone` | 104 | already off with reasons (R17 removed the pair that mattered) |

The lesson is about gates, not about clang-tidy: **a gate must be able to report a failure in
front of you before it is trusted to report silence.**

### R24. `simplify` combined powers in an `int` and overflowed into a negative exponent — **RESOLVED**

**File:** `src/simplify/simplify_combine_1.cpp`

Exponents in the tree are `int64`. The power combiner kept them in a
`std::map<std::string, int>`:

```cpp
it->second += static_cast<int>(*p);          // int64 → int, then int + int
```

so the exponent addition was signed overflow — UB, and on this toolchain a wrapped result:

```
simplify(x^2147483647 * x)  ->  x^-2147483648     ✗ negative exponent from positive input
simplify(x^2147483648 * x)  ->  x^-2147483647
expand(x^2147483647 * x)    ->  x^-2147483648     (expand ends in simplify)
collect(x^2147483648*x + x^2, x) -> x^2 + x^-2147483647
```

This sat under `DEF-01/DEF-02`: the inputs are two factors, no exception, no crash — only the
value moved. Found by following the `bugprone-narrowing-conversions` family that clang-tidy
flagged in the Sylvester builder (`eliminate_resultant.cpp` had the same `deg += *ni` shape,
where a wrapped degree would have built the wrong matrix).

Fixed in the three places that index or accumulate exponents:
* the power combiner uses `int64` and a checked add — on overflow the **combine is refused**
  and the product is left alone: `simplify(x^9223372036854775807 * x)` stays
  `x^9223372036854775807 * x`;
* `detail::collect::degree_in` returns **-1** ("not indexable") for an exponent that does not
  fit its degree index, and `collect` then leaves the expanded sum alone instead of grouping
  terms under a negative degree;
* the Sylvester path refuses a `var^k` factor past its matrix bound rather than narrowing it.

The gate: `DEF-08` (6 checks) pins exponents across `simplify`, `expand`, `collect` and the
printer. Falsified by putting the narrowing add back:

```
FAIL: DEF-08 simplify keeps an exponent past INT32_MAX exact — x^-2147483648
FAIL: DEF-08 collect refuses to index an out-of-range exponent — x^2 + x^-2147483647
```

**Residual (not a value defect, tracked in `TODO_DUPRICAO_E_HELPERS.md` §1):** the same
shape still exists at `src/simplify/simplify_term.cpp:83`, where `degree_of` returns
`static_cast<int>(*e)` with no range check. Effect measured is ordering only —
`collect(x^2147483648*x + x^2, "x")` prints `x^2 + x^2147483649`, the largest-degree term
sorted last. The fix belongs with the helper extraction, because the point is to stop
writing that guard fifteen times.

*Residual closed 2026-10-23 with the extraction:* `degree_of` (`simplify_term.cpp`) is
`int64` and saturates, so an exponent past the ceiling orders correctly instead of wrapping;
`collect`'s and `coefficient`'s readers take the shared `detail::expr::as_var_power` /
`detail::polynomial::degree_of_var` readers rather than each writing the range test; and the
public `exponent(e, var)` — which returns `int` — now reports `-1` for an exponent it cannot
represent, the same "not indexable" sentinel `degree_in` uses. `DEF-08` grew to 9 checks to
pin both. See also `R25` and `R26`, the two defects that the differential harness built for
the extraction exposed.

### R25. `solve` indexed a coefficient vector with a wrapped degree — **RESOLVED**

**Files:** `src/solve/solve_detail_1.cpp`, `src/solve/solve_detail_2.cpp`, `include/algebra/solve/solve_detail.hpp`

Found while building the differential harness for the duplication pass (`tools/diff_probe.cpp`):
the pre-refactor binary died on the corpus entry `1073741824 * x^2147483648`, and `gdb` put it
inside `detail::solve::polynomial_coefficients`. Nothing about the input was malformed —
`parse` builds it, `simplify` and `expand` handle it, the tree is two nodes.

`classify_term` read a term's exponent at the tree's width and stored it in a narrower field:

```cpp
struct TermInfo { UExpr coeff; int degree; };        // int, not int64
...
auto ni_int = ni->as_int();                          // int64, correct
if (ni_int && *ni_int >= 2) { r.degree = static_cast<int>(*ni_int); }
```

`x^2147483648` therefore came back with `degree == INT_MIN`. The caller sized its dense
coefficient vector from the maximum degree, which ignored the negative value, and then wrote
to the index anyway:

```cpp
int max_deg = 0;
for (auto& t : terms) max_deg = std::max(max_deg, t.degree);   // INT_MIN loses to 0
coeffs.reserve(max_deg + 1);                                  // one entry
for (auto& t : terms) coeffs[t.degree] = ...;                 // coeffs[INT_MIN] — SIGSEGV
```

`solve(x^2147483647, "x")` did the other half of the same mistake without a guard: a legal
`int` degree, so `reserve(2147483648)` asks for ~17 GB of `unique_ptr`s. `solve` had no degree
ceiling at all — the `kMaxArraySize`/`kMaxPolyDegree` guards that `R17` left in the elimination
and interpolation paths never reached here.

Fixed by reading the degree at the width the tree stores it (`TermInfo::degree` is `int64`, the
three `static_cast<int>` are gone) and stating the ceiling once, where the vector is sized:

```cpp
inline constexpr std::int64_t kMaxSolveDegree = 4096;   // solve_detail.hpp
...
if (max_deg > kMaxSolveDegree)
    throw std::runtime_error{"solve: polynomial degree above the coefficient-vector ceiling"};
```

The throw is the honest degrade path: `solve`'s own `catch (const std::runtime_error&)` turns it
into `Unknown / "not polynomial"` — the same report it gives for a non-polynomial input, which
is what "I will not build that vector" means here. Measured before/after: `x^5-1`, `x^101-1`
and `x^4096` are unaffected (same status and method), `x^2147483647` and
`1073741824 * x^2147483648` go from crash to `Unknown`.

The gate: `DEF-09` (3 checks) — refuse past the ceiling, still solve inside it, and keep the
ceiling reachable from a real input. Falsified by putting the narrowing add back
(`r.degree = static_cast<int>(*ni_int)`): the suite stops with `1 - algebra_tests (SEGFAULT)`.

### R26. `factor_terms` restarted its coefficient GCD and factored a primitive polynomial — **RESOLVED**

**File:** `src/manipulation/factor_terms.cpp`

The GCD of the coefficients was accumulated with a sentinel-in-the-loop test:

```cpp
Rational coeff_gcd{1};
for (const auto& [mon, c] : m) {
    if (c == Rational{0}) continue;
    if (coeff_gcd == Rational{1}) { coeff_gcd = c; }      // "seed", but also "re-seed"
    else { /* gcd */ }
}
```

`coeff_gcd == 1` means two different things: "not seeded yet" and "the GCD is already 1, the
fixed point". Once the running GCD reached 1 — which is the correct answer for any primitive
polynomial — the next coefficient seen replaced it. With the map's ordering, `3x² + 5x + 7`
seeded 3, hit `gcd(3,5) = 1`, then adopted nothing useful and pulled **3** out:

```
factor_terms(3x² + 5x + 7)  ->  3 * (x² + 5/3 x + 7/3)      ✗ rationals out of nothing
factor_terms(6x² + 10x + 15) ->  same family (gcd is 1; the loop disagrees)
```

Nothing crashed and the result is still algebraically equal to the input — which is why no
existing test noticed: the suite only had `6x²+9x`, where the GCD never reaches 1. A GCD is a
lower bound over all the coefficients, never a re-read.

Fixed with an explicit "seeded" flag (the first non-zero coefficient seeds it and keeps its
sign, which is what lets a negative common factor be pulled out) and by routing the
accumulation through `detail::numeric::rational_gcd` — the one rational GCD that refuses when
the result would leave `int64`, previously private to `cancel`. `A04b` (2 checks) pins that a
primitive polynomial comes back with no rational coefficient anywhere.

Falsified by construction: reverting to the `coeff_gcd == 1` test turns `A04b` red on both
cases, and the differential probe shows `factor_terms x = 3 * (x^2 + 5 / 3 * x + 7 / 3)` on the
pre-refactor side and `3 * x^2 + 5x + 7` on the post-refactor side — the single behavioral
difference over the whole corpus.

### R27. A `Neg` inside a product had its sign counted twice — **RESOLVED (2026-10-23)**

**Files:** `src/simplify/simplify_combine_1.cpp` (`collect_factors`, `mul_non_num_parts`);
gate: `tests/expression_value_preservation_tests.cpp`

Adding like terms reads a term as *coefficient × shape*. The two readers disagreed about
where a `Neg` factor belongs:

```cpp
// term_coeff: recursion goes through Neg at any depth
NumValue term_coeff(const Expr& t) {
    case E::Op::Neg: return -term_coeff(*t.lhs);          // the sign IS the coefficient
    case E::Op::Mul: return term_coeff(*t.lhs) * term_coeff(*t.rhs);
}

// shape_of (combine_add_terms): only a LEADING Neg is stripped
if (inner->op == E::Op::Neg) inner = inner->lhs.get();
if (inner->op == E::Op::Mul) mul_non_num_parts(*inner, parts);   // Neg stays inside

// combine_mul_terms::collect_factors: Neg is not a factor it looks at
if (t.op == E::Op::Mul) { … }
```

So for `x² · Neg(2x)`, `term_coeff` returned −2 *and* `shape_of` returned
`x^2 * (-(2x))`; the rebuilt term was `−2 * (x^2 * (-(2x)))` — the sign applied twice.
`term_key` still matched the two summands, so the corruption looked like a successful
combination:

```
simplify(x^2 * -(2x) + x * -(2x))  ->  -2 * (x^2 * (-(2x))) + -2 * (x * (-(2x)))
        input = -72 at x = 3        output = +144
simplify(x*-(2y) + y*-(2x))        ->  -4 * (x * (-(2y)))        +8xy instead of -4xy
```

It is not reachable only through odd input. `expand` builds negative polynomial
coefficients as `Neg(Mul(c, x))`, so any product of two distributed powers feeds this
shape straight into the Add pass:

```
expand((x+1)^2*(x-1)^2) -> x^4 + -8 * (x^2 * (-(2x))) + 2x^3 + 2x^2 + 32 * (x * (-(2x))) + 1
        worth -87 at x = 2, where (x+1)^2(x-1)^2 is 9
```

The corrupted sum is a well-formed tree — it just denotes a different polynomial: its
value is x⁴ + 18x³ − 62x² + 1 (`collect x` reported exactly that), where the input is
x⁴ − 2x² + 1. `(x+1)^2*(x-1)^{2,3}`, `(x+1)^3*(x-1)^2`,
`(x+2)^2*(x-2)^2`, `(x+1)^2*(x-1)^2*(x+2)` and `(2x+1)^2*(x-1)^2` all came out that way.

The same sign reached the derivative table, where it had been *pinned as expected*:
`d/dx(sin x·cos x)` printed `cos(x) * cos(x) - sin(x) * (-sin(x))`, i.e. cos²x + sin²x =
**1**. Four pinned strings (`sin·cos`, `exp·sin·cos`, the quotient over `exp(x)+1`, and
`(sin x)^cos x`) were re-pinned after checking each one against a central-difference
derivative — the old values fail at every sample point, the new ones agree to 1e-4.

Nothing about the defect was local to `simplify`. Any pass that gathers terms hits it, and
the differential harness (`tools/diff_probe.cpp`, whose corpus now carries the shapes
above) shows the blast radius on the same HEAD library versus the fixed one — 122
differing lines out of 1706:

```
collect x ((x+1)^2(x-1)^2)        x^4 + 18x^3 - 62x^2 + 1   ->  x^4 - 2x^2 + 1
horner_form ((x+1)^2(x-1)^2)      ((x + 18) * x - 62) * x * x + 1  ->  (x^2 - 2) * x * x + 1
factor_terms x ((x+1)^2(x-1)^2)   the corrupted sum         ->  x^4 - 2x^2 + 1
d/dx tan(x)                       … - tan(x) * (-sin(x))    ->  … - tan(x) * sin(x)
d/dx sin(x)/cos(x)                (cos²x - sin²x)/cos²x     ->  (cos²x + sin²x)/cos²x
d/dx 2 sin(x) cos(x)              2                         ->  2cos(2x)
```

Every one of those was checked numerically against a central-difference derivative: the
new forms agree at every sample point, the old ones do not. The `collect`/`horner_form`/
`factor_terms` rows are faithful to the corrupted tree — they are what its wrong value
looks like once read as a polynomial.

**Fix:** both readers treat `Neg` as the `-1` factor that `term_coeff` already counts.
`collect_factors` folds it into the coefficient (so `x^2 * -(2x)` and `-(2x) * x^2` now
fold to `-2 * x^3`, `-x * -x` to `x^2`, `x^2 * -(2x) * -(3x)` to `6 * x^4`) and
`mul_non_num_parts` gives it up. What `term_coeff` counts is now exactly what the shape
loses — that is the invariant the pair has to satisfy.

**The gate had a blind spot too.** `value_of` substituted the variable by regexing
`\bx\b` in the printed text; printing renders an implicit product as `2x`, and between
`2` and `x` there is no word boundary, so the `x` survived, evaluation threw, and the
case was *silently skipped*. That is how `(x+1)^2*(x-1)^2` — whose corrupted print is
full of `-(2x)` — escaped the numeric gate while `(x+1)^2*(x-1)^3` was caught. The
substitution now walks the text token by token (a variable may follow a digit, never a
letter, and never continue into an identifier character): over the same 31-input corpus
that compares 520 points instead of 436, and the corpus then gained the nested-`Neg` and
power-product shapes (39 inputs, 680 points).

Falsified by construction: deleting the two `Neg` clauses turns red 10 `simplify`
expectations, 6 `expand` expectations, 4 derivative expectations and 28 numeric point
comparisons (7 (input, transform) pairs).

### R29. A minus over a nested sum was distributed one level, then applied twice — **RESOLVED (2026-10-23)**

**Files:** `src/simplify/simplify_flatten.cpp` (`flatten_add`, new `flatten_negated`,
`negate_term`, `build_sum`), `src/simplify/simplify_low.cpp` (new);
gates: `tests/expression_value_preservation_tests.cpp` (VP-2),
`tests/expression_simplify_low_tests.cpp`

R27 was two readers of one term disagreeing about where a sign lives. The same defect,
reached from plain text with nothing but variables and minus signs:

```
simplify(a - (b - (c - d)))   ->  a - b - c - d      (input a-b+c-d)
simplify(x - (y - (z - w)))   ->  x - y - z - w
simplify(a - ((b - c) - d))   ->  a - b - c + d      (input a-b+c+d)
expand (x+1)(x-1)(x+2)(x-2)   ->  x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2
```

`flatten_add` pulled the minus over the *two children of the top* `Add`/`Sub` and
stopped: the sum nested inside `-(c - d)` came back as one opaque term. A term that
carries its own leading `Neg` is then read exactly the way R27's products were —
`term_coeff` walks into the `Neg` and counts `-1`, while the shape keeps the `Neg`
inside — so the rebuilt sum had the sign twice. And the last line above is the same
thing from the other side: the distributed product reached `simplify` as signed chunks,
so like powers never met, and the printed sum does not re-parse to its own value (that
half is `R28`).

**Fix.** `flatten_add` now walks the whole nest of `Add`/`Sub`/`Neg` through
`flatten_negated`, and every term it emits carries exactly one sign, placed by
`negate_term` (a number is negated, an existing `Neg` is unwrapped, anything else gets
one wrapper). Rebuilding a sum from those terms is `build_sum`, which folds negative
coefficients back into `Sub` chains — it replaces the copy of that fold that was
inlined in `combine_add_terms`. `simplify_low` (below) hoists a `Neg` out of a product
before distributing it over a sum, which is what lets `expand` finish `-(x+1)*(x-1)`.

```
simplify(a - (b - (c - d)))   ->  a - b + c - d
simplify(-(a - (b - c)))      ->  -(a - b + c)
expand (x+1)(x-1)(x+2)(x-2)   ->  x^4 + -5 * x^2 + 4
collect(-(x²+1) … )           ->  see R30, the same shape in another pass
```

**Why the gate had not seen it.** `expression_value_preservation_tests.cpp` evaluates a
transform's output by substituting `x` into the *printed text* and re-parsing. For
`a - (b - (c - d))` there are four variables: the input parsed, the transform ran, and
the case was dropped without ever being compared. The gate now has a second oracle —
**VP-2** — that substitutes `Variable` nodes in the tree and evaluates the constant, over
a corpus of nested-sign shapes × 7 transforms (`simplify`, `canonicalize`, `expand`,
`together`, `collect`, `factor_terms`, `horner_form`) × 3 points.

**Blast radius**, measured with `tools/diff_probe.cpp` (its corpus now carries these
shapes; 72 inputs) over the 9 value-producing transforms above, HEAD library vs fixed:

```
HEAD    156 corrupted values out of 1497 point comparisons
          horner_form 39   collect 36   factor_terms 33   expand 33   simplify 15
fixed      0 corrupted values out of 1497
290 of 1922 printed probe lines change (output shape, not only value)
```

`together`, `apart`, `canonicalize` and `cancel_checked` had no violation on that corpus.
`horner_form` and `factor_terms` inherit everything, since they normalize through
`simplify`.

**Falsified in two halves.** Replacing `flatten_negated` with the old one-level
distribution fails 50+ checks across simplify, expand, collect, together and both value
gates. Restoring it and reverting only the printer (R28) fails the DEF-04 round trips.

### R28. Printing was not a round trip when a minus was folded into a sum — **RESOLVED (2026-10-23)**

**File:** `src/expr/expr_print.cpp`; gate: `tests/expression_defensive_tests.cpp` (DEF-04)

The tree `Add(x, Neg(Add(b, c)))` — what `x + -(b + c)` parses to, and what the
flattening pass builds for `x - (b + c)` — printed as

```
x - b + c          value of the tree: x - b - c
```

The printer folds `Add(lhs, Neg(rhs))` into "`lhs - rhs`", which is right; it then printed
`rhs` with the precedence of the surrounding sum. A unary minus applies to the next
*term*, not to the rest of a sum, so a sum operand needs parentheses. The sibling branch
was right for the opposite reason: `Add(lhs, Sub(...))` is parenthesized because
`a - (b - c)` is not `a - b - c`, while a quotient, product, power or variable may follow a
minus flat. Over the probe corpus, 4 of 210 print→re-parse round trips came back with a
different value at HEAD:

```
-(x^2) + -(2*x^3 + 4*x^2)   printed  -x^2 - 2 * x^3 + 4 * x^2
x + -(y + z) + -(w + v)     printed  x - y + z - w + v
```

**Fix:** print the operand of a folded minus at multiplication precedence. `x + -(b + c)`
now prints `x - (b + c)`; `x - y`, `x - 2 * y`, `x - a / b` are unchanged.

This is the defect that made *assertions* untrustworthy rather than values: every check
in the suite that compares a printed form reads the text, and a printed form that
denotes another expression makes a green assertion meaningless. DEF-04 now checks
signed sums by round trip — print, re-parse, compare the value at a point — rather than
by pinning a string.

### R30. `collect()` dropped the sign of a term whose powers were consumed — **RESOLVED (2026-10-23)**

**File:** `src/manipulation/collect.cpp` (`strip_var`); gate:
`tests/expression_collect_factor_tests.cpp`, VP-2

```
collect(-(x^2+1), x)     ->  x^2 - 1          (input -x^2-1)
collect(-(x^3+x),  x)    ->  x^3 + x
collect(-(x+1)(x-1), x)  ->  (x + 2) * x + 1  (input 1 - x^2)
```

`strip_var` reports "no leftover factor" as `nullptr`, and every caller turns `nullptr`
into `1`. For a term of the shape `Neg(x^2)` the `Neg` *is* the leftover once the power is
unwrapped, so unwrapping returned `nullptr` and the `-1` disappeared instead of being
rebuilt. (`Neg` of a term that is *entirely* `var^d` already returned `-1`, which is why
only sums of terms of different degrees were wrong — and why `-x^2` on its own, which
`parse` builds as `Neg(Pow)`, looked fine: `simplify` runs first and folds it into
`Mul(-1, x^2)`.) `horner_form` and `factor_terms` share the pass and inherited the same
sign loss.

**Fix:** a consumed `Neg` returns `number(-1)`; a leftover other than `1` is re-wrapped in
`Neg`. `-(x^2+1)` → `-x^2 - 1`, `-(x+1)^2` → `-x^2 + -2x - 1`, and a form that is not a
polynomial in `x` (`-(x^2+1)/2`) is refused with its value intact.

### New public API: `simplify_low` (2026-10-23)

**Files:** `include/algebra/simplify/simplify_low.hpp`, `src/simplify/simplify_low.cpp`,
`include/algebra/simplify_low.hpp`; tests: `tests/expression_simplify_low_tests.cpp`

The structural half of `simplify`, as a pass of its own: flat sums with one sign per
term, factors and powers merged, like terms joined and degree-ordered. It does not cancel
across a division, does not rewrite a function call, does not fold constants or trig, and
does not use assumptions — which is what makes it cheap enough to run inside another pass
and small enough to review:

```
simplify_low(x * -(2x))        ->  -2 * x^2
simplify_low(-(a - (b - c)))   ->  -a + b - c
simplify_low(2x + 3 - x - 3)   ->  x
simplify_low((x+1)/(x+1))      ->  (x + 1) / (x + 1)      unchanged, on purpose
```

`expand` runs it before its trailing `simplify`: `simplify(simplify_low(expanded))`. That
is the difference between `x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2` and `x^4 + -5 * x^2 + 4`
— the distributed sum arrives as one flat sum of signed terms, so the like powers meet.
It reuses `flatten_negated`, `build_sum`, `combine_mul_terms` and `combine_add_terms`
rather than adding a sixth walk over a term.

**What it confirms about the design.** R27, R29 and R30 are one defect reported three
times: `term_coeff`, `term_key`, `shape_of`, `mul_non_num_parts` and `strip_var` are five
walks over one term, each deciding on its own where a `Neg` belongs. `simplify_low`
deliberately does not add another one. That consolidation is Lote 5 of
`TODO_DUPRICAO_E_HELPERS.md`, and these three fixes are the argument for doing it.

### R31. The monomial order was not a monomial order, so multivariate division stopped on divisors that divide — **RESOLVED (2026-10-23)**

**Files:** `include/algebra/polynomial/polynomial_detail.hpp`, `src/polynomial/polynomial_detail.cpp`, `src/polynomial/polynomial_from.cpp`; gates: `tests/expression_formula_tests.cpp` (PV), `tools/diff_probe.cpp`

```
polynomial_gcd(x^2+2xy+y^2, x+y)     ->  1        both sides carry x+y
polynomial_gcd(x^2-y^2, x-y)         ->  1
polynomial_divide(x^2+2xy+y^2, x+y)  q = y, r = x^2 + xy     nonzero r for an exact divisor
cancel((x^2-y^2)/(x-y))              ->  unchanged
```

`CoefficientMap` was a `std::map<Monomial, Rational>` with the default `std::less`, and
`leading_monomial` was `rbegin()`. Lexicographic comparison of exponent maps is not
translation invariant: `{y:2} > {x:2}`, but multiplying both by `x` gives
`{x:1,y:2} < {x:3}`. Long division is "divide the leading term of the remainder by the
leading term of the divisor", so an order that flips under multiplication makes "leading
term" meaningless. Dividing `(x+y)²` by `x+y` takes LT `y²`, subtracts `y·(x+y)`, lands on
`x² + xy` whose leading term `x²` is not divisible by `y`, and stops. The identity
`f = q·g + r` still holds — which is why no value oracle said a word — but `q` is not the
quotient, and the Euclid loop reads the stalled step as "nothing in common" and returns 1.
`cancel`, `factor` and the rational tier all read that 1.

**Fix:** `MonomialLess` — graded reverse lexicographic, with the alphabetical order of the
names as the variable priority (`x ≻ y ≻ z`: total degree first; among equal degrees the
monomial with the *smaller* exponent at the alphabetically-last differing variable is the
larger). grevlex is a well order and is translation invariant, so a single divisor is a
Gröbner basis of the ideal it generates: the remainder comes back empty exactly when the
division is exact, which is precisely what `gcd`, `cancel` and `factor` test.

**Measured** (`tools/diff_probe.cpp`, HEAD vs now — 72 corpus inputs, 10 new
divide/gcd/remainder pairs, 1870 comparable printed lines): 91 lines change, and the
semantic part is that **8 of the 10 pairs go from `gcd = 1` to the factor both sides
carry** (`x + y`, `x - y`, `x^2 - 1`, `x * y`), while the 2 genuinely coprime pairs stay
`1`. `cancel_checked` now reports: `(x²-y²)/(x-y) → x + y`, `(x²+2xy+y²)/(x+y) → x + y`,
`(x⁴-1)/(x²-1) → x² + 1`, `(x²y+xy²)/(xy) → x + y` — each with the `NonZero` guard naming
the factor it cancelled — and `(x²+1)/(x+1)` stays untouched.

Presentation moved with it: `from_polynomial` now walks the map backwards, highest monomial
first, so polynomial-shaped output agrees with the direction `combine_add_terms` sorts in —
`together(1/x + 1/y)` → `(x + y) / (x * y)`, `(x+y)^3` → `x^3 + 3 * (x^2 * y) + 3 * (x * y^2) + y^3`.
Four pinned strings followed (two in `expand`, ROB-06, DEF-03) and P03's substring search
became an exact pin.

**Falsification:** reverting only the comparator, with the descending presentation kept,
fails 24 checks: `PV gcd …` answers 1 for `(x+y)²`, `x²-y²`, `(x+y)³`, `2x²+2xy`, and
`PV divide …` returns `q = y` with a nonzero remainder. What does **not** fail is the
identity check `a = q·b + r` evaluated at three points per row — that passes under both
orders. A value oracle cannot see this defect: the arithmetic is correct, the algorithm is
blind. That is the reason the PV suite pins the *answers*, not just the identities.

**Still open, measured with the same probe:** the Euclid loop over multivariate division is
sound but not a GCD algorithm for `ℚ[x,y]` — whatever it returns does divide both sides
(pinned by `PV the gcd divides both sides`), but it misses a factor as soon as one step's
leading term is not divisible:

What R31 left open — the Euclidean *loop* being a sound but incomplete multivariate GCD —
is closed by **R32**: `gcd(x^2*y + x*y^2, x^2 - y^2) → x+y`, `gcd(x^4 - y^4, x^3 - y^3) →
x-y` (the true answer; `x+y` does *not* divide `x^3-y^3`), `gcd(x^2 - y^2, x^2+2xy+y^2) →
x+y`. With R32, a `polynomial_gcd` of `1` now means genuinely coprime (or an overflow
refusal), not "the loop stalled".

### R32. The multivariate GCD is now a real GCD (content + fraction-field gcd) — **RESOLVED (2026-10-23)**

**Files:** `src/polynomial/polynomial_gcd.cpp` (new), `include/algebra/polynomial/polynomial_gcd.hpp` (new), wired into `polynomial_gcd` and `cancel_checked`; gate: `tests/expression_formula_tests.cpp` (PV) + a new robustness probe.

R31 fixed the *order* so a single divisor divides exactly; it did not make the Euclidean
*loop* a GCD over `ℚ[x,y]`. That loop stalls the moment one step's leading term is not
divisible, and the three cases above came back `1` even though a genuine common factor
existed. The fix computes the GCD the way the theory prescribes, over the exact rational
coefficient ring:

- **content**: `content(p)` = the gcd of `p`'s coefficients in the *remaining* variables —
  a strictly smaller problem, recursing down to a field;
- **primitive part**: the primitive parts of `a` and `b` are made coprime-free over the
  *fraction field* `Frac(ℚ[rest])` with the ordinary field Euclidean algorithm (field
division is exact, so it always converges). Gauss's lemma makes that field gcd the
  primitive gcd over the ring; the result is brought back to `ℚ[rest][x]` by clearing
denominators and dividing out the (recursive) content.
- **`gcd = content_gcd · primitive_gcd`**, made monic.

A **verification gate** keeps it *sound* end to end: the candidate is returned only if it
was checked to divide **both** inputs, else the honest answer `1`. That is why the algorithm
cannot over-claim — the probe `gcd(x^3+y^3+z^3, x+y+z) → 1` is correct, because
`x+y+z` does **not** divide `x^3+y^3+z^3` (the remainder is `3xyz`); a weaker loop would
have guessed a factor there.

**Measured** (robustness probe, value-equality + both-sides-divide in every row):

```
gcd(x^2*y + x*y^2, x^2 - y^2)      ->  x + y
gcd((x^2-y^2), x^2+2xy+y^2)        ->  x + y
gcd(x^6-1, x^3-1)                  ->  x^3 - 1
gcd((x^2+x+1)(y-1), (x^2+x+1)(z-2)) ->  x^2 + x + 1   (3-variable primitive factor)
gcd((x+y)^3, (x+y)^2)              ->  (x+y)^2
gcd(x^3+y^3+z^3, x+y+z)            ->  1             (coprime: x+y+z is not a factor)
```

The win propagates to `cancel_checked`, which now cancels a *partial* multivariate factor,
not only a full divisor:

```
cancel_checked((x^2*y+x*y^2)/(x^2-y^2))   ->  x*y / (x - y)    guard x + y
cancel_checked((x^2-y^2)/(x^2+2xy+y^2))   ->  (x - y) / (x + y) guard x + y
```

**Cost, honestly stated.** Correctness is total (polynomial inputs, any number of
variables, exact rationals); the residual limit is *performance*, not correctness. The
fraction-field denominators swell on high-degree/high-variable input, and a step that
leaves the `int64` range is refused — degrading to `1`, never to a wrong factor. That is
the remaining line of `TODO_POLYNOMIAL.md` (coefficient swell), distinct from the still-
separate task of *square-free factorization* for `factor`.


### The defensive gates (what a new commit has to pass now)

Four generated/registered gates, each falsified on purpose to prove it fails when the
defect returns:

### R33. Euclid's GCD looped forever when a division step was refused mid-way — **RESOLVED (2026-12-09)**

**Files:** `src/polynomial/polynomial_ops.cpp`; found by the §2.02 acceptance matrix
(`tests/data/formulas_gerais_2_02.tsv`, cases R07-024 / R12-008 / R12-024 / R12-028).

`detail::poly_ops::divide` had two exit paths with *opposite* meanings that looked alike:

- legitimate termination — the remainder got shorter than the divisor (`monomial_divides`
  fails): quotient complete, remainder returned;
- **aborted** step — the coefficient arithmetic refused (`mul_map`/`sub_map` overflow) after
  some terms were already accumulated: it returned the PARTIAL quotient together with the
  still-unreduced dividend.

`gcd` reads "empty quotient" as nothing-proved and "non-empty quotient" as progress, so the
second path made the Euclidean cycle never lose degree: `a_{n+1} = b_n`, `b_{n+1} = a_n`,
forever. Reproduced on `x^4 + 86x^3 + x^2 + x + 1` against its derivative, where the rational
coefficients overflow mid-division (`q = 48370452512/775549325369115`, remainder identical to
the dividend). Every `apart()` built on such a denominator hung — which is how four integration
cases turned into "the engine is slow" instead of "the engine hangs".

Fix, in the contract's own words: an aborted step reports **nothing proved** — empty quotient,
dividend untouched — exactly as `add_term` overflow already did. `gcd` additionally carries a
hard step cap (§12): a correct run needs O(deg) steps, so the cap bounds a pathological input
instead of turning it into an infinite loop. Measured after the fix: those four cases return in
2–3 ms each (honest refusal or primitive), the whole 386-row matrix finishes with no hang.

Second bug from the same work: the constant monomial. `{var:0}` is NOT the constant — the
empty map is. A map keyed `{x:0}` has degree 0 but size 1, so a coefficient lookup keyed on
map size missed it and a whole column of the #11 linear system came back zero: silent wrong
algebra rather than a crash. The convention now lives in one helper (`mono_pow(var, e)`).

### R17. Two positional `int` ceilings, interchangeable and silently wrong — **RESOLVED**

**Files:** `include/algebra/polynomial/polynomial.hpp`, `include/algebra/rational/rational_extract.hpp`

`try_to_polynomial(e, out, int max_monomials = 0, int max_degree = 0)` — and the same pair in
`try_to_rational_form` — meant R5 (`0` = unbounded) *and* made `(512, 4096)` vs `(4096, 512)`
a legal call. Both numbers look like limits; a transpose at a call site is invisible in review
and changes only "when the tier gives up". The library also had a literal `4096, 512` pair
duplicated in `eliminate_resultant.cpp` and in the rational-tier defaults.

**Fix (by construction).** `algebra::PolyLimits { int monomials; std::int64_t degree; }` in
`<algebra/core/limits.hpp>`, with `PolyLimits::defaults()`, `PolyLimits::rational_tier()` (the
named pair the rational tier always meant) and `normalized()`, which is where "non-positive
means the library ceiling, never unbounded" is encoded once. Every call site now names its
bounds; the compiler rejected all seven positional call sites the moment the type landed,
which is the point.

### R18. A `Parser` forward declaration in the wrong namespace — **RESOLVED**

**File:** `include/algebra/parser/parser_detail.hpp`

clang-tidy (`bugprone-forward-declaration-namespace`) found a third member of the R1/R7/R15
family: `parser_detail.hpp` declared `struct Parser;` at `namespace algebra` scope while the
real type is `algebra::detail::parser::Parser`. The declaration was never referenced as
itself: `parse_primary(Parser& p)` inside `detail::parser` resolved to it only through
enclosing-namespace lookup, so the header declared a function taking a *different* type than
the one the definition takes. It compiled because `parser.hpp` declares the correct one too.
The declaration now sits in the namespace that defines `Parser`.

### R19. `Real` as an enumerator shadowed `Real` as a public alias — **RESOLVED**

**Files:** `include/algebra/numeric/num_value.hpp`, `include/algebra/equality/equality_types.hpp`

`-Wshadow` reported **338 warnings** and had been left off for that reason. 334 of them came
from two single declarations: `NumValue::Kind::Real` and `Constraint::Real`, both shadowing
`using Real = double;` a few lines above them in `namespace algebra`. One renamed enumerator
(`Kind::RealValue`, `Constraint::RealValued`) removed 334 warnings; the remaining four were a
lambda re-declaring its enclosing function's parameters (`matching_ac.cpp`) and two different
locals called `coeffs` in one function (`systems_search.cpp`). `-Wshadow` is now part of the
warning set for GCC (measured 0 across the library, the tests and the API-gate TUs); Clang's
`-Wshadow` is a different, stricter set and is tracked in `TODO_ROBUSTEZ_E_HIGIENE.md`.

### R20. Gates that need no toolchain: the ownership patterns — **ADDED**

**File:** `tests/check_ownership.sh` (blocking CI job)

R2 (a leaked `Expr` per `Pattern`) was visible only under LeakSanitizer, in one preset, after
a build most people don't run. The *pattern* is grep-visible: `x = std::move(*p.release())`
moves the contents out of an owned node and discards the node. The script also rejects raw
`new`/`delete` of engine objects and a defaulted `RationalForm()` (R10/R12's root).
Falsified: adding a file containing `*p = std::move(*p.release())` makes the gate fail with the
offending line; removing it returns it to `ok`.

| Gate | Where | Class it kills | Falsification result |
|---|---|---|---|
| A — one TU with **all** public headers | generated in `CMakeLists.txt`, target `algebra_api_gate` | ODR / redefinition (R1, R7, R15) | re-adding the alias → `error: conflicting declaration ‘using RewriteContext = …’`, build fails |
| B — one TU per documented header | same target; exemptions in `tests/api_isolation.allow.txt` | include-order dependence (5 exemptions, each with a reason) | a new header using an undeclared type → build fails |
| C — value-preservation property (`VP`) | `tests/expression_value_preservation_tests.cpp` | transforms that change values (R10, R12, R14) | re-adding the `Neg` default bug → **28 failing checks** |
| D — contract tables (`DEF-01..09`, 214 checks) | `tests/expression_defensive_tests.cpp` | missing depth refusal, exceptions on degenerate input, dishonest extraction, broken print round trip (R13 and R21), allocator churn, positional ceilings, wrapped exponent arithmetic (R24), a wrapped degree indexing an allocation (R25) | deleting `simplify`'s `too_deep()` guard → DEF-01 fails and the binary aborts; printing rationals glued again → 7 `DEF-04` failures; `r.degree = static_cast<int>(*ni_int)` back in `classify_term` → `algebra_tests (SEGFAULT)` |
| E — static analysis (`clang-tidy`) | `.clang-tidy`, CI job `static-analysis` | the bugprone families the compiler cannot see | after the gate was made non-vacuous (R23): 3 real narrowings, 1 use-after-move, 11 no-op `std::move`s; a `clang-diagnostic-error` must be treated as a gate failure, not as silence |
| F — ownership patterns (`sh tests/check_ownership.sh`) | `tests/check_ownership.sh`, CI job `hygiene` | R2's `std::move(*p.release())`, raw `new`/`delete`, a defaulted `RationalForm()` | adding a file with `*p = std::move(*p.release())` → gate fails on that line |

Gate D also pins the representation of the rational tier directly
(`DEF-03` asserts the coefficient maps, not their printing, and `static_assert` that
`RationalForm` is not default-constructible), churns every owning path for LeakSanitizer
(`DEF-05`), checks the ceiling itself for off-by-one drift (`DEF-06`) and keeps the polynomial
ceilings a named type (`DEF-07`). Gates E and F need no sanitizer and no custom harness —
they run on the plain toolchain, which is why they are cheap enough to run on every push.
### How these were found: a property gate, not more assertions

**File:** `tests/expression_value_preservation_tests.cpp` (new)

656 assertions across 40 files had missed R10, R12 and R13. What caught them is one
invariant the design already promises — *a value-producing transform must not change a
value* — checked numerically against an oracle that uses no engine pass at all (re-print,
replace the variable by a literal, re-parse, evaluate): 436 point comparisons (31 inputs,
5 transforms, 4 generic points, minus poles) over a degenerate-heavy corpus in ~15 ms.
R14 came out of the same probe, and after its fix `apart` is one of the transforms checked.

**Now:** each public entry point asks `e->too_deep()` once and **refuses** —
the expression comes back unchanged, `FactorResult/CancelResult/FullSimplifyResult`
report `changed = false` (with `"depth limit"` as the method), `coefficient` reports "not
found", and `derivative` — which has no "not computed" channel — reports it as an
exception rather than returning a wrong derivative. An over-deep input can no longer take
the process down, and nothing is concluded from an un-run pass. The guard is O(depth of
the ceiling), not O(tree), and it fires only on inputs a human would call pathological:
a 20 000-term **sum** is a few levels deep and still simplifies normally.

## 2026-12-09 — Memory pool: heap corruption, thread race, and two traps found on the way

**Symptom.** With `-DALGEBRA_POOL_ALLOC=ON`, the MinGW suite died deterministically
at check ~36 with `STATUS_HEAP_CORRUPTION` (0xC0000374); MSVC passed. The crash moved
when unrelated code moved — classic heap abuse, not a logic bug.

**Root cause 1 — cross-module allocator mismatch.** The pool overrides global
`operator new/delete` inside the executable. MinGW links `libstdc++` as a DLL, whose
out-of-line `std::string` helpers allocate through the import path but **free through
the CRT**: `RtlFreeHeap <- ucrtbase!_free_base <- libstdc++-6.dll <- std::string
operator+` (gdb backtrace, `elementary_rules_1.cpp` lambda). A pointer born in the
arena died in `free()`. MSVC is immune because its STL is header-only — alloc and
free resolve in the same module either way. **Fix:** CMake now adds
`-static-libstdc++ -static-libgcc` automatically when the pool is enabled on
Windows host builds with GNU/Clang, leaving exactly one allocator pair per binary.

**Root cause 2 — the free list had no synchronization.** `algebra_equality_tests`
spawns worker threads (`equality_adversarial_bg`, `equality_robustness`) that hit
`operator new` concurrently; with the pool active that is a data race on every
toolchain. Every list operation now takes a mutex. Construction uses placement-new
into aligned static storage guarded by `call_once`: the naive
`static std::mutex* m = new std::mutex()` **self-deadlocks**, because its `new`
routes through our own override, which tries to lock the not-yet-constructed mutex
(first allocation ever hangs the process — observed as "tests take minutes").

**Trap 3 — environment, not code.** After the fix, the equality suite still died with
`STATUS_ENTRYPOINT_NOT_FOUND` (0xC0000139) when launched directly, but passed under
gdb. Cause: this machine has two MinGW installs and `/mingw64/bin` (Jul-2024,
60 KB `libwinpthread-1.dll`) precedes `C:\dev\mingw64\bin` (Oct-2024, 72 KB) in PATH.
The exe links the new import library, lazily resolves thread entrypoints against the
old DLL, and dies on first `std::thread`. **Prevention is now automated:** on
Windows+GNU/Clang, CMake probes the compiler driver's directory for the runtime
DLLs (`libwinpthread-1.dll`, `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, …) and copies
them beside every executable POST_BUILD — Windows searches the exe's own directory
first, so PATH order can no longer matter. Verified by running both suites under
the polluted PATH (stale `/mingw64/bin` first): 391/391 and 1891/1891 green.

**Perf verdict.** Correct ≠ fast: interleaved A/B on MinGW shows the full suite
~2–3x slower with the pool on (off ≈ 4.9 s, pool ≈ 10–15 s), while a reuse-friendly
microbench reports 6.2 ns/op pooled vs 42.5 ns/op for `malloc`. The loss is the
linear free-list scan across a 134 MB cache-scattered arena at real workload scale.
Default therefore stays **OFF**; embedded builds still enable it explicitly for
bounded RAM + strict mode. The structural answer (interned symbol ids, contiguous
monomial vectors — see PROFILING.md) may change the calculus later.

## 2026-12-09 — Polynomial GCD: coefficient swell refuses dense inputs from degree ~3

**Tooling:** `tools/gcd_bench.cpp` (target `algebra_gcd_bench`) — the mandatory
regression table from the polynomial-GCD guide (§13, currently 9/9 PASS against
the library) plus a known-answer performance grid: degrees 10–200 × coefficient
magnitude (small ±9 / medium ~1e9 products) × common-factor structure, built as
A=G·U, B=G·V with fixed seed 20261209, verifying both divisibility and the exact
expected monic gcd. Comparison canonicalizes `{"x",0}` vs `{}` keys (same
polynomial, different storage). Refusals are labelled even when the degraded
value coincidentally equals the true answer (coprime pairs → 1 == 1).

**Finding (guide §3 diagnosis).** EVERY grid cell ends in a `GcdStatus::Overflow`
refusal — including degree-10 coprime pairs with |c|≤9. Temporary stderr traces
at each refusal site (removed afterwards; library source untouched by this entry)
pinpointed guarded `safe_mul` failures inside `fr_mul`/`fr_div` during the
classical field-Euclid loop, with operands like `3147222933429026816 × 34688`
and `966031481250000 / 1331000`. Mechanism: Euclid over Frac(ℚ)[x] with NO
intermediate content normalization suffers textbook exponential coefficient
growth within a handful of steps; the int64 guard trips and the checked API
honestly refuses — degrading to the neutral 1.

**Impact.** Every caller of `gcd_multivariate*` (cancel, factor, factor_terms,
product_pairs, apart, solve solvers, integration-engine verification) silently
receives gcd=1 on dense inputs of degree ≥3 whose remainder sequence swells.
The result stays SOUND (never a non-divisor) but useless — cancellation stops
cancelling. The 1891-check suite stays green because its gcd cases are
structured/low-degree, where swell never engages. Baseline timings live in
build-gcc/tmp/gcd_baseline.txt (refusals are fast-fail: 0.1–2.7 ms).

**Fix path (guide §14 order).** Step 1 (profile + baseline) done here. Next:
finite-field arithmetic + §8 modular coprimality fast path (certifies COPRIME
instantly for most refused cells — a proof, not a heuristic); §6 primitive PRS
(integer contents, prem) as the reliable exact kernel for the univariate-in-x
branch, replacing plain field Euclid; §7 subresultant recurrence after that;
§9 CRT modular GCD with degree certification for large shared factors; §12
dispatcher keyed on degree/bit-length/density instead of size alone. The current
Euclid stays as the small-input oracle. Every stage measured with perf_ab.py +
gcd_bench before/after.

**Update (same day — phases §6+§8 landed).** The univariate-over-Q branch now runs
an integer kernel (`polynomial_gcd.cpp`): dense rational view + independent
denominator clearing + content extraction; the §8 modular-coprimality certificate
over 26 probe primes (machine-word F_p[x] Euclid — a good prime whose modular gcd
has degree 0 PROVES coprimality, positive degree proves nothing and falls through);
and the §6 primitive PRS (pseudo-remainder with per-step content division; the final
b^remaining factor omitted per the guide's primitive-only variant) replaces field
Euclid as the exact path. Honesty contract preserved: every step guarded, anything
past ±2^62 refuses as Overflow exactly like before, and the divides-both gate still
runs. Exotic shapes (astronomical/negative exponents) keep the old field_gcd
fallback. Validated: regression table 9/9; property sweep 120/120 completed with
zero failures (divisibility, symmetry, scalar invariance, idempotence, known answer
via disjoint-root U/V construction, cofactor coprimality); MinGW suite 1891/1891 and
equality 391/391. Coprime cells went from "Overflow refused" to proven-Coprime in
0.01–0.7 ms; small-coefficient shared-factor cells now COMPLETE (deg 10: 0.09 ms
where the old code refused). Remaining gap: medium-magnitude shared-factor cells
still refuse — primitive PRS growth needs the §7 subresultant recurrence (next
phase). One real bug caught by the suite during landing: the kernel's result map
initially kept interior zeros from the dense vector ({x,1}:0 terms changed
print()/equality shapes downstream) — now skipped, PV checks green again.

## 2026-12-09 — Lazy evaluation: product_pairs now streams via coroutine generator

Directive: functions that hand back multiple answers should return generators, so consumers
pay only for the answers they read. New `algebra::lazy::generator<T>`
(include/algebra/core/generator.hpp): minimal C++20 coroutine generator — forward iterator
over the promise value slot (mutable refs so producers forward with std::move), move-only
handle destroyed exactly once, no exception path (abort, matching the guarded-degradation
contract and staying valid under embedded -fno-exceptions), template header = zero cost in
TUs that never name it.

`product_pairs(f)` now returns `lazy::generator<ProductPair>`. Enumeration internals
(`enumerate_gen`, `pass_pairs`) stream each verified pair as it survives; cross-pass dedup
moved to YIELD TIME with identical first-wins ordering; per-pass kMaxPairs cap preserved
(the old internal `truncated` flag never crossed the public boundary). Structural win:
passes 2–3 (factor(), factor_terms-per-variable — the expensive ones) execute ONLY while
the consumer keeps iterating, so an early break skips the remaining combos AND every later
pass. `only_product_pair` stops at the second pair — answering "exactly one?" is now O(2)
instead of enumerating and verifying ALL pairs. Engine call sites needed ZERO code change
(their range-for loops inherit laziness and early exit); `collect_product_pairs()` drains
to a vector for tests/tools/demo. The SolveResult dual-vector finding stays deferred: its
roots are cheap closed forms; the lever there is lazy stringification, a separate decision
requiring consumer migration.

Validation: MinGW suite 1891/1891 with the PP section 7/7; MSVC compiles the coroutines
clean (/std:c++20) — suite 1891/1891, equality 391/391, pairs demo rc=0; suite-level
perf_ab x4 pairs: +1.1% median delta (inside the noise band, spreads <=4.7%) with the
behavior gate PASSING — output byte-identical (hash 1edc1cb0...), proving the conversion
preserves observable semantics exactly. Integration probe: small u-sub gains; reject-shaped
inputs unchanged by theory (their consumers drain the whole stream regardless).

## 2026-12-09 — Sanitizer campaign: first-ever Debug run caught an iterator-invalidation bug in apart (fixed)

**Tooling reality.** The local MinGW toolchain ships NO sanitizer runtimes (`-fsanitize=*`
fails at link: `ld.exe: cannot find` libasan/libubsan — only plugin headers exist), and no
clang is installed, so the `sanitize` preset (GNU-make + g++ flags) cannot run here. Added
`tools/sanitize_msvc.cmd`: MSVC `/fsanitize=address`, deploys the VS 18 runtime
(`clang_rt.asan*x86_64*.dll` — NOT the old `asan.dll` name) beside the exes, honors the
CMake fsanitize gate that keeps ALGEBRA_POOL_ALLOC off (ASan intercepts operator new).

**The hunt.** Under Debug+ASan the suite died silently right after the "Value preservation"
header: exit 3 / SIGABRT, NO AddressSanitizer report, no catchable exception, and the
library's own invariant assert (`rational_extract`) never fired despite temporary
instrumentation proving it was compiled in. A purpose-built probe (stage markers flushed
unbuffered + `_CrtSetReportMode` making CRT reports visible + set_terminate/SIGABRT
handlers) plus a PLAIN-Debug control run (no sanitizer — proving ASan innocent) localized
the death to `factor_univariate`'s caller region, where the MSVC STL asserted:
**"can't decrement invalidated vector iterator"**.

**Root cause** (`apart_3.cpp`, present since f633dbc): the duplicate-factor merge loop did
`factors.erase(jt); --jt;` — erase INVALIDATES jt; the legal pattern is consuming erase's
RETURN value (`jt = factors.erase(jt)`). Release strips the _ITERATOR_DEBUG_LEVEL asserts
and the idiom happened to work by accident (scan resumed on the shifted element anyway), so
every prior suite run passed; it aborts deterministically in Debug builds whenever a
denominator has REPEATED factors (x^3 emits three identical [x] factors; corpus item #20
"2/x+3/x^2" was the trigger). Silent UB otherwise — exactly what Debug gates exist to catch.

**Validation (all gates green):** MinGW Release 1891/1891 with BYTE-IDENTICAL output hash
(1edc1cb0... — the fix changes no observable result); MSVC plain Debug suite 1891/1891 +
equality 391/391 (FIRST EVER full-Debug run in this repo — asserts live everywhere);
MSVC Debug+ASan via tools/sanitize_msvc.cmd: suite 1891/1891 + equality 391/391, zero
sanitizer reports; PV reproduction probe completes (PROBE-COMPLETE through corpus item 38).
Every other `.erase(` site in src/tests was scanned for the same anti-pattern: clean.

**Lesson.** The suite had never been run in a Debug configuration; STL/CRT assertions were
dead weight until today, and one latent lifetime bug survived every Release-only gate since
October. Recommendation: keep a plain-Debug run (build-dbg-msvc + the script pattern in
tools/) as a periodic gate — it is cheap (~5 min) and catches iterator-lifetime bugs that
Release structurally cannot see.

## 2026-12-09 — GCD guide integration finished: §9 modular-CRT rung + square-free consumer on the full kernel

**Dispatcher (univariate-over-Q) now runs the guide's ladder end to end:**
§8 modular coprimality certificate → §6 primitive PRS → **§9 CRT reconstruction
with §9.5 certification** (smallest observed modular degree bounds the true
degree; a candidate matching that degree AND dividing both inputs is proven) →
honest refusal otherwise. New `kCrtPrimes`: six adoption-checked primes spanning
2^17..2^21 — four layers cover the whole int64 coefficient range through
centered residues (M ~ 2^76 > 2·2^63); accumulators live in Int128 under a 2^100
width-ceiling guard that refuses rather than wraps; γ = gcd(lc A, lc B) scaling
per §9.2; unlucky-prime filtering restarts the CRT when a good prime shows a
lower degree per §9.3; bad primes skip each lc tested separately (§9.3).

**Bound lift:** kernel guards moved from ±2^62 to the full int64 range with
INT64_MIN edges handled explicitly (igcd walks absolute values in Int128; the
final sign flip refuses instead of negating INT64_MIN). The lift alone flips
nothing (PRS intermediates run ~deg·C² ≈ 4e20 at the medium tier — past ANY
int64), which is precisely why §9 was the missing rung: the true gcd stays
small while intermediates explode, and machine-word F_p[x] gcds never swell.

**Consumer integration (§14):** `square_free_split` (apart_1.cpp — the guide's
gcd(P,P') item) upgraded from the legacy leading-term Euclid, whose silent
degradation to 1 masqueraded as "square-free", to `gcd_multivariate_checked`
with honest nullopt → documented single-factor fallback. cancel.cpp and
solve_solvers_2.cpp already used the checked variant; audit found no other
value-only callers in hot paths.

**Measured effect (known-answer bench; BOTH toolchains agree cell-for-cell on
the same seed):** deg-20/50/100 medium shared-factor cells went from Overflow
refused to Common-ok at 0.58–8.4 ms; the property sweep gained a 1e9 magnitude
tier that deliberately pushes PRS intermediates past the guard so the §9 rung
runs on real trials: 120/120 completed, zero refusals, zero failures (plus the
regression table 9/9).

**Validation matrix:** MinGW Release suite 1891/1891 with byte-identical output
hash (1edc1cb0...); MSVC Release, plain Debug (asserts live) and Debug+ASan all
1891/1891 + equality 391/391; probes clean. Remaining guide items are opt-in by
measurement: §10 heuristic GCD and §11 half-GCD stay dormant until benchmarks
justify them (degrees here rarely exceed a few hundred; half-GCD overhead would
dominate below ~1000).

## 2026-12-10 — M2 portou as tabelas PM e encontrou o limite do backtracking entre posições

A suíte `tests/expression_match_pm_tests.cpp` (M2 de
`TODO_PATTERN_MATCHING_AVANCADO.md`) portou 48 linhas fixas da spec externa
(S7/S8/S10). **43 pinna-verdes**; as 5 positivas abaixo ficam DEFERRED com o gap
exato — expectativa NUNCA rebaixada:

| ID | Sujeito ~ padrão | Esperado | Engine |
| --- | --- | --- | --- |
| PM-205 | `f(x+y,y)` ~ `f(a+b,a)` | MATCH (a=y,b=x) | NO_MATCH |
| PM-207 | `f(x+y+z,x+z)` ~ `f(a+b,a)` | MATCH (a=x+z,b=y) | NO_MATCH |
| PM-209 | `f(x*y*z,x*z)` ~ `f(a*b,a)` | MATCH (a=x*z,b=y) | NO_MATCH |
| PM-211 | `f(x+y+z,y+z,x)` ~ `f(a+b,a,b)` | MATCH (a=y+z,b=x) | NO_MATCH |
| PM-272 | `f(x+y+z,z+y,x)` ~ `f(a+b,a,b)` | MATCH (a=y+z,b=x) | NO_MATCH |

**Causa raiz (lida no código, não presumida)**: o backtracking finito existe E
funciona dentro de cada nó AC (`ac_bag_match`, snapshot/rollback por partição),
mas ele está **confinado ao próprio nó**. Em `f(<AC>, <sub>)` a recursão posicional
de `ac_aware_match` (ramo Apply: argumentos par a par) commita as escolhas do
primeiro argumento antes de ver o segundo: em PM-205, `a` casa `{x}` no primeiro
saco, o segundo argumento `y` contradiz `a=x`, e NÃO há rollback atravessando a
fronteira entre irmãs. A classe cobre também captures compartilhados entre
posições diferentes (PM-211/272).

**Escopo do conserto (registrado como follow-up M2-fix)**: trilhar as escolhas
entre posições irmãs — trail/snapshot global por match (estilo CSP: undo log com
bindings + grupos consumidos), ou equivalently candidatar as partições dos sacos
com propagação de constraints dos irmãos antes do commit. O orçamento de
partição já existente limita a busca; nenhuma métrica nova é necessária.

### Resolution — M2-fix landed (2026-12-10): trail + continuations close the crossing

The fix went through TWO iterations; both failures are recorded because the first
one is the instructive one:

1. **Continuations alone over-matched**: `ac_bag_match` kept its copy-per-candidate
   design (`b2`) and committed into the shared map only AFTER the chain closed —
   downstream obligations (the siblings) observed a map WITHOUT the pending
   candidate, so `f(x+y,z) ~ f(a+b,a)` matched with `a` invisibly bound
   (PM-206 flipped to a false positive). Root cause: a copy-based trial cannot be
   observed by obligations living outside the copy's frame.
2. **Trail + continuation (landed)**: ONE shared binding map plus an undo log of
   added keys (captures only ever ADD or verify-without-touch, so the log is a
   complete rollback). Every choice point marks, retries on failure, and keeps
   the trail intact only when the whole chain below succeeded. Apply args and
   binary nodes became obligation chains; a bag's base case runs `after`, so a
   later sibling's failure re-enters the mask loop with the next partition.

Evidence: PM tables 48/48 green (PM-205/207/209/211/272 flip to MATCH with the
spec witnesses; every negative stays negative); expression suite 1997/0; equality
binary green; ctest 3/3. The witness discipline (re-instantiate → ac_equivalent)
is verified per positive row in the suite itself.

**Nota ao M3**: a primeira forma da cadeia binária do M2-fix rodava a continuação
externa logo após o lhs — ANTES de matching o rhs (guardas viam candidatos com
capturas do rhs por bind). Corrigido para uma cadeia única lhs→rhs→after; as
suítes pré-guarda não o detectavam porque verificações rígidas cobriam o defeito
quando não há guardas — foi exatamente o portão condicional (S11) que expôs.

## 2026-12-10 — Dois defeitos de valor achados ao auditar tamanho: chave estrutural não injetiva, e estouro em sqrt_extract

Ambos vieram de uma auditoria de *tamanho* (`tools/module_bytes.py`) que levou à leitura
do código em vez de só medir. Nenhum dos dois era sobre bytes.

### D1. `skey()` não era injetiva — três decisões do simplificador usavam a chave como prova

**Sintoma (medido, não estimado).** `sqrt`-family de respostas erradas:

| entrada | respondia | deveria |
|---|---|---|
| `fsinx/sin(x)` | `1` | continuar |
| `5/n5` | `1` | continuar |
| `1/fsinx + 5/sin(x)` | `6 / fsinx` | continuar |
| `sin(fsinx) - sin(sin(x))` | `0` | continuar |
| `cos(fsinx) + cos(sin(x))` | `2 * cos(fsinx)` | continuar |
| `2^fsinx / 2^sin(x)` | `1` | continuar |

**Causa.** `src/simplify/simplify_term.cpp::skey` emitia o nome da variável **nu** e o
número como `"n" + num_key`, então a variável `n5` tinha a chave do número `5`; e o caso
`Apply` concatenava `"f" + nome +` as chaves dos filhos **sem separador nem aridade**, então
a variável `fsinx` tinha a chave de `sin(x)`. A chave é lida como identidade em três sítios:
`a/a → 1` (`simplify.cpp`), fusão de frações por denominador (`simplify_combine_2.cpp`) e
o cache canônico dos argumentos em `simplify_elementary.cpp`. Uma colisão ali vira resposta
errada, não lentidão.

**Conserto.** `src/simplify/simplify_key.cpp` (TU nova): codificação estilo S-expression —
tag por nó (`n(`, `v(`, `neg(`, `add(`/`sub(`/`mul(`/`div(`/`pow(`, `app(<arity>:<nome>)`),
operands delimitados (parêntese no unário, vírgula no binário) e **nomes com prefixo de
comprimento** (`v(4:x)`), porque identificador é alfanumérico hoje mas nome de função
chega por `define_function()` sem essa promessa. Um único buffer append na recursão: o corpo
antigo montava um `std::string` novo por nó e encadeava `operator+` cinco vezes.

**Validação.** Seção `KEY` (`tests/expression_keys_tests.cpp`): as seis entradas acima
pinadas, **mais** as cancelamentos legítimos que continuam válidos (`n5/n5`→1,
`sin(x)/sin(x)`→1, `sqrt(2)/sqrt(2)`→1, `(x+y)/(x+y)`→1) — desligar a regra em vez de
consertar a chave passaria nas seis e perderia essas quatro —, mais a verificação direta de
injetividade nos pares que colidiam. Suíte 89/89 com `-Werror`.

### D2. `sqrt_extract` calculava `n·d` sem guarda — estouro silencioso e fator errado

**Sintoma.** `sqrt(7000000000000000000/3)` respondia `512 * sqrt(9739898400461) / 3`. O
valor real de √(7e18/3) é ≈1.5275e9; o respondido é ≈5.3e8 — fora por ~3×.

**Causa.** O caminho racional usa a identidade `sqrt(n/d) = sqrt(n·d)/d` e chama
`pull(n * d)`. Com n=7e18 e d=3 o produto passa de `int64_max`: overflow com sinal é UB, e
GCC materializou um fator qualquer. Nenhuma teste cobria racionais nessa magnitude.

**Conserto.** Guarda explícita antes do produto (`n > kMax / d` → `std::nullopt`): recusa é a
degradação honesta — o radical fica insimplificado em vez de virar outro número. Mesma política já registrada nas recusas de
dever/grau e limites (DEF/R24/R25).

**Validação.** Seção `SX` (`tests/expression_sqrt_extract_tests.cpp`): as duas entradas que
estouravam ficam intactas, e as que cabem continuam extraindo (`sqrt(8)`→`2*sqrt(2)`,
`sqrt(4611686018427387904/2)`→`1073741824*sqrt(2)`, `sqrt(1/4)`→`1/2`). Suíte 89/89.

### Lição registrada

As duas falhas estavam em funções cujo *tamanho* era irrelevante e cuja correção é hipótese de
identidade/aritmética. Medir bytes não encontra nada aqui; ler o código, sim. É o mesmo padrão de
R31 (resposta pinada, valor igual) — o oráculo de valor só pega quando a expressão tem uma
variável; aqui os operandos eram constantes, então o valor “batia” dentro do próprio erro.

## 2026-12-10 — D3 (ABERTO): `cancel_checked` responde 0 para fraides com coeficiente 2^62 + constante pequena

**Sintoma.** `(4611686018427387904*x + 3)/(4611686018427387904*x + 3)` → **`0`**, com
`changed=1`, `method="gcd_cancel"` e `gcd_complete=1`. O valor correto é `1`. Ou seja: o
resultado não só erra como **declara completude** — a bandeira que existe justamente para
distinguir "reduzido de verdade" de "algo recusou" fica verde.

**Delimitação experimental** (mesma forma, variando o coeficiente):

| entrada | resposta |
|---|---|
| `(1e6·x+3)/(...)`, `(2^31·x+3)/(...)`, `(2^40·x+3)/(...)`, `(2^56·x+3)/(...)` | `1` ✓ |
| `(2^62·x+3)/(2^62·x+3)` | **`0`** ✗ |
| `(2^62·x+1)/(2^62·x+1)` | `1` ✓ |
| `(2^62·x)/(2^62·x)` (sem constante) | `1` ✓ |
| `(9223372036854775805·x+3)/(...)` | **`0`** ✗ |

O padrão (só casa quando coeficiente ≥ ~2^62 **e** há constante ≠ 1) aponta para um produto
intermediário em `int64` sem guarda no caminho gcd/divisão — `2^62 · 3 = 1,38·10^19` passa de
`INT64_MAX`. Suspeitos: `detail::poly_ops::divide` e/ou a normalização de `Rational` chamada
por `from_polynomial`; `src/manipulation/cancel.cpp:59-61` divide num/den pelo gcd e só
então simplifica.

**Estado:** NÃO CONERTADO neste incremento. Registrado porque (a) é da mesma classe de D1/D2 —
uma aritmética que estoura silenciosamente e depois mente sobre ter completado —, (b) tem
repro determinístico e delimitação acima, e (c) o teste correspondente foi deixado de fora da
suíte de propósito (`tests/expression_gcd_concept_tests.cpp`, comentário em GEC-09) para não
abençoar a resposta errada; a linha volta quando o conserto chegar.

**Classe:** muda o valor em borda numérica; gate de valor não pega porque não há variável
envolvida (mesmo cego-point registrado em D1).

---

## 2026-12-11 — Auditoria de tamanho com Bloaty: registry de símbolos custa 1 MB de imagem; link EMBEDDED bloqueado por `-Os` + GCC 16.2

Medido no host MinGW/UCRT64 (GCC 16.2.0) com `bloaty` 1.1 compilado do fonte
(`SIZE_PROFILER_BLOATY.md` é o relatório completo, com comandos reproduzíveis). Dois itens
abertos saíram daí:

### A. `symbol_registry()` coloca ~1,05 Mi **zeros** em `.data`, não em `.bss` — ABERTO

`nm -S --size-sort build-gcc/algebra_demo.exe` isola um único símbolo como dono da seção:

```
000000014017e220 000000000010cd00 D _ZZN7algebra6detail15symbol_registryEvE3reg   # 1 101 056 B
```

`objdump -h` mostra `.data$_ZZN…reg` com flags `ALLOC, LOAD, DATA` e `.bss` de tamanho 0;
`tools/bin_sections` confirma por outro caminho (`.data`: `%zero 100.0%`, maior run de zeros
1088 KB). Resultado: **~35% do arquivo de todo executável que linka a lib** são bytes de
imagem que carregam zeros para RAM. O comentário em `include/algebra/expr/symbol_store.hpp`
(≈linhas 90–93) já nomeava exatamente esse risco ("…instead of .bss — 1 MB of flash on ESP32");
no host a intenção não se realiza.

Testado e NÃO resolvido por sintaxe: `static SymbolRegistry reg;` local → `.data$…`;
com `-fno-threadsafe-statics` → idem; variável `inline SymbolRegistry g_symbol_registry;`
em namespace scope → idem (GCC trata o tipo como não-constant-initializable aqui). Arrays de
namespace scope *puros* caem em `.bss`; o struct agregado, não. Comprovando que é configurável:
`ALGEBRA_LTO=ON` faz `.data` −99.9% (o registro vai para `.bss`) e o demo cai de 3 103 410 B
para **1 280 825 B** (−58.7%), `.text` −45.2%.

Próximos passos registrados em `SIZE_PROFILER_BLOATY.md` §2/§8: medir a colocação no ELF do
esp-idf antes de mexer no tipo; split do registro em arrays separados se o alvo repetir; gate
de CI sobre `%zero` por seção (`tools/bin_sections` já imprime).

### B. EMBEDDED não linka no host — causa é `-Os`, não `-fno-exceptions` — ABERTO (toolchain)

Bisseção por flag em `src/derivative/derivative_detail.cpp`: só `-Os` referencia
`_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEC4EOS4_`; `-O0/-O1/-O2/-O3`, com ou sem
`-fno-exceptions`, não referenciam. O símbolo **não existe** em `libstdc++.a`,
`libstdc++.dll.a`, `libstdc++exp.a` nem `libsupc++.a` (`nm --defined-only` → 0 ocorrências), e
reproduz fora desta árvore em seis linhas (`std::string s(sv); …; return std::move(s);` + uso).
Portanto: codegen do GCC 16.2 chamando um ctor inline que ninguém emite — vale relatório
upstream. Consequência prática neste host: a biblioteca EMBEDDED compila, mas **nenhum**
executável linka (`algebra_demo`, `algebra_tests`, …). Como `-O2` não conserva o tamanho
(`.text` do archive: 2 689 KB com `-O2`+flags embedded vs **863 KB** com `-Os`, −68%), a decisão
é contornar o bug por plataforma e manter `-Os`, não trocar o nível de otimização.

---

## 2026-12-11 — Parser dereferenciava UExpr NULL quando o interner RECUSA — **RESOLVED**

**File:** `src/parser/parser_detail.cpp` (`parse_primary`)

Achado ao validar o perfil de registry pequeno (`ALGEBRA_TINY_REGISTRY=ON`, teto de 64
símbolos — ver `SIZE_PROFILER_BLOATY.md` §2): com o registry cheio, `algebra::parse()`
**retornava uma árvore** em vez de recusar, e o crash aparecia depois, em `print()`:

```
$ ./probe   # intern 64 nomes -> registry cheio
  parse("zz_unknown")     -> NULL (recusa correta)
  parse("zz_unknown+1")   -> tree ... Segmentation fault
#0 algebra::detail::expr::print_into_impl(...)
```

**Causa:** `Expr::variable()` / `Expr::apply()` recusam devolvendo um `UExpr` **nulo**, mas
o código atribuía esse nulo dentro de um `std::optional<UExpr>` e seguia adiante. Nas linhas
`term()`/`expr()` de `<algebra/parser/parser.hpp>` vem `std::move(*left)` sem checar —
dereference de ponteiro nulo, produzindo um nó malformado (op válido, `extra` inválido) que
só explode no print. O caminho de nome-sozinho escapava porque ali o `return std::nullopt`
já vinha de outra verificação.

**Correção:** testar valor E ponteiro nos dois pontos de fábrica (`apply`, `variable`) e no
ramo do fatorial:

```cpp
if (!result || !*result) { p.fail("cannot intern '" + std::string(name) + "' (...)"); return std::nullopt; }
```

Nota de armadilha (foi exatamente o que fez a primeira tentativa de conserto não compilar nada):
`!result` num `std::optional` testa **has_value()**, que é verdade imediatamente após uma
atribuição mesmo quando o `unique_ptr` dentro é nulo — GCC eliminou a checagem como
inalcançável em `-O1..-O3` (confirmado compilando o TU em `-O0/-Os`, onde o literal da
mensagem aparece, e em `-O1..-O3`, onde não aparece).

**Verificação:** as seis formas de expressão acima passam a devolver `<null REFUSAL>` sem
crash; `ctest` verde em `build-gcc` (default) e `build-size-tiny` (93/94 — só o gate
pré-existente `hygiene.line_limits` de `tools/bin_sections.cpp` falha). Contrato "recusa
honesta, nunca fabricação" volta a valer no caminho de recusa.

---

## 2026-12-11 — Módulo de integração legado REMOVIDO da árvore (só fica o Engine v2)

**Removido:** `src/integration/` (24 TUs + `integration_detail.hpp`),
`include/algebra/integration/{integration,integration_types}.hpp`, as cinco seções de
teste (`tests/integration_{,100_,table_coverage_,adversarial_,adversarial_80_}tests.cpp`),
`tools/integ_probe.cpp`, e do build: a opção `ALGEBRA_WITH_INTEGRATION`, os macros
`ALGEBRA_NO_INTEGRATION` / `ALGEBRA_ACCEPT_OBSOLETE_INTEGRATION`, o alvo condicionado
`algebra_cli` e as entradas obsoletas em `tests/stl_budget_allow.txt` e
`tests/string_budget_allow.txt`. `tests/check_line_limits.sh` perdeu a única exclusão que
tinha — agora mede a árvore inteira.

**Por quê:** o módulo estava OFF por default desde 2026-12-08 e já era substituído pelo
Engine v2; mantê-lo atrás de um `#error` custava leitura, orçamento congelado e um gate
excluído. `algebra::engine::integrate` passa a ser O `integrate()` da biblioteca.

**CLI preservado (portado):** `tools/algebra_cli.cpp` usava a API legada
(`IntegrationContext`, `r.primitive`, `validity_conditions`). Foi portado para o Engine v2
(`engine::integrate(e, var)` → `Result{status, antiderivative, verified, firings}`) com um
`status_text()` local; o comando `i` imprime verificação e firings no lugar das condições de
validade (o engine não tem essa lista — ele VERIFICA derivando). Exemplo real:

```
int: integral of sin(x) dx = -cos(x)   [verified, 15 firings]
int: integral of 1 / (x^2 - 1) dx = -1 / 2 * log(x + 1) + 1 / 2 * log(x - 1)   [verified, 49 firings]
```

**Defeito pré-existente achado no caminho (corrigido):** `tools/algebra_cli.cpp` tinha duas
linhas corrompidas em `do_solve` — uma chamada truncada (`e->print().c_str(` sem fechar) e um
`\n` literal dentro de string. Nunca foi compilado porque o alvo só existia sob
`ALGEBRA_WITH_INTEGRATION=ON` (OFF): código morto que só quebraria em quem ligasse o módulo.
É argumento a favor de não manter módulos "de reserva" — nem o compiler os exercita.

**Verificação:** 93/94 em Release, Debug endurecido (`_GLIBCXX_DEBUG` + assertions + stack
protector) e registry pequeno (`ALGEBRA_TINY_REGISTRY=ON`); único failure é o gate
pré-existente `hygiene.line_limits` de `tools/bin_sections.cpp`. Gates de strings/STL/limites
rodam limpos com as entradas obsoletas removidas. Docs atualizadas (`README.md`,
`ARCHITECTURE.md`) para não referenciar mais a opção antiga.

---

## 2026-12-11 — Fecho da sessão: gates todos verdes, documentação sincronizada

**Estado verificado:** `ctest -N` = **96** testes, **100% passando** em Release, Debug puro e
`ALGEBRA_TINY_REGISTRY=ON`; tier completo com `ALGEBRA_STRESS=1` = **2 766 checagens, 0 falhas**
(expression 2 295 / equality 391 / numeric 80); 7 gates hygiene verdes; tree limpa.

**O gate `hygiene.line_limits` que falhava durante a sessão:** não era regressão de código —
era violação real de política (`tools/bin_sections.cpp`, 257 linhas > 200, sem entrada no
allow-list). A causa raiz foi minha: o arquivo chegou como NÃO-RASTREADO e meu commit com
`git add -A` o codificou no histórico enquanto eu o classificava como "pré-existente" commit após
commit. Corrigido pelo caminho certo — dividido em `bin_sections_image.{hpp,cpp}` (parser PE/COFF
+ ELF, amostragem) e `bin_sections.cpp` (relatório flash-vs-RAM), saída idêntica conferida —
em vez de congelar orçamento no allow-list.

**Integração:** as seções do Engine v2 continuam cobertas (`expression.quick.integration_engine`:
127 checagens; `expression.quick.formula_matrix`: `solved=142 declined=46 wrong=0`). O legado foi
deletado por decisão registrada antes. As 109 deferências que persistem com stress são
motivo-a-motivo impressas pelo framework ("needs unevaluated Integral/Derivative nodes") e estão na
fila de `TODO_PRIORITARIO.md` §Próximo incremento, item 6.

**Documentação:** `README.md` (layout por camadas, alvos, gates), `API.md` (umbrella
`core.hpp`, tabela de identidade de símbolos, dispatch por id no `funclib`), `ARCHITECTURE.md`
(mapa de módulos + convenção de diretório), `PROFILING.md` (achados medidos),
`TODO_TAMANHO_ESP32.md` (marco do que morreu/com o que substituiu), `CORE_TEXT_INVENTORY.md`
(status dos passos 1–2), e banner de supersessão nos planos históricos que citavam caminhos ou a
opção removidos.
