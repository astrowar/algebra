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

### P2. `x(y+1)` parsed as a function call, not a product — **OPEN** (out of scope)

**File:** `include/algebra/parser.hpp` (`primary()`)

A bare `name` immediately followed by `(` is always parsed as `Apply(name, ...)`.
So `x(y+1)` → `Apply(x, [y+1])`, but spec ET-07 (and the old README) expect
implicit multiplication `Mul(x, Add(y, 1))`. These conflict: the parser cannot
tell a variable from a function name without a symbol table / known-function set.

**Not fixed** — resolving it is a design decision beyond the ET-06 precedence
change. The ET-07 test asserts the *actual* behavior (`Apply`) and documents the
divergence. See README roadmap ("Disambiguate `name(` as function call vs.
implicit product").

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
