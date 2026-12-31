# The symmath REPL — A Practical Guide

*The master documentation of the `smu_adapter` REPL, written in the
REPL's own syntax — the same way one writes in Mathematica, but for
this engine. Every example is a real REPL session, captured from
the binary, with verbatim output.*

## How to read this book

- **Syntax.** Only REPL syntax appears in this book: `diff(f,x)`,
  `intg(f,x,a,b)`, `lim(f,x,a)`, `solve(eq,x)`, `numv(...)`, and so
  on. No C++ API, no library internals. If a function is not in the
  REPL catalog, it does not exist here.
- **Output markers.** `[exato]` means an exact result; `[aproximado]`
  means a machine approximation. Status words such as `<closed>`,
  `<exists>`, `<complete>` and `<determined>` describe *how* the
  result was obtained. `recusado` (refused) and `ausente` (absent)
  are first-class answers: the engine never fabricates a value it
  cannot prove (absence over guess).
- **Catalog.** The banner reports `catalogo confirmado: 138 funcs,
  3 consts`. That count is the authority; names outside it are
  errors, not approximations.
- **Verification.** Every verbatim block was captured with
  `printf '...' | ./build/ui/smu_adapter`. Regression corpora in
  `ui/tests/repl_corpus/` (cases `500`–`505`) pin the behaviours
  described here.

## Chapters

| # | Chapter | Contents |
|---|---------|----------|
| 01 | [Overview](01-overview.md) | Starting the REPL, session state, bindings, formats, `_`, declarations |
| 02 | [Arithmetic](02-arithmetic.md) | Exact integers and rationals, powers, `numv`, approximations |
| 03 | [Algebra](03-algebra.md) | `expand`, `factor`, `simplify`, `cancel`, `apart`, `together`, `texp`, `treduce`, `gcd`, `part`, `groebner` |
| 04 | [Differentiation](04-differentiation.md) | `diff`, formal `D`, declared functions |
| 05 | [Integration](05-integration.md) | `intg` indefinite and definite, conditions, special antiderivatives |
| 06 | [Limits, Series and Taylor](06-limits-series.md) | `lim`, `taylor`, `series`, `O(...)` |
| 07 | [Sums and Products](07-sums-products.md) | `sum`, `product`, zeta and digamma closed forms |
| 08 | [Equations](08-equations.md) | `eq`, `solve`, systems, `at` |
| 09 | [ODEs](09-odes.md) | `dsolve` by class, `fix`, `ode_series`, `logistic` |
| 10 | [Special Functions](10-special-functions.md) | `gamma`, `beta`, `zeta`, `erf`, Bessel, `Si`/`Ci`/`Ei`, `W`, `hypergeometric_2f1` |
| 11 | [Trigonometry and Hyperbolic Functions](11-trig-hyperbolic.md) | `sin`/`cos`/`tan`, `sec`/`csc`/`cot`, inverses |
| 12 | [Linear Algebra and Geometry](12-linear-algebra.md) | `det`, `rank`, `eigenvalues`, `grad`, `jac`, `curl`, `lp_*` |
| 13 | [Complex Numbers](13-complex.md) | `I`, `conj`, `abs_c`, `Q(i)` exactness |
| 14 | [Logic, Assumptions and Inequalities](14-logic-inequalities.md) | `==`, `assume`, `analyze_rational`, `recurrence` |
| 15 | [Lists and Functional Programming](15-lists-functional.md) | `list`, `[a,b]`, `map`, `apply`, `part`, `at` |
| 16 | [Numerical Methods, Formats and Refusals](16-numerical-formats.md) | `ndsolve`, `roots_system`, formats, refusal taxonomy |

## Consistency fixes recorded in this draft

The chapters were audited against the binary, and the following
behaviours were fixed in the engine (and pinned by regression
corpora) rather than documented as quirks:

- `lim(0/0, x, 0)` no longer returns `0`; it is refused
  (indeterminate everywhere). See corpus `505_lim_polos_basico`.
- `lim(x^0, x, inf)` is `1`, not `+infinity`.
- `lim(tan(x), x, pi/2)` is absent (pole detected), not
  `tan(1/2 * pi)`.
- `cot` is now a definitional alias (`cos(x)/sin(x)`), as `sec`
  and `csc` already were.
- `besselj`, `bessely`, `hypergeometric_2f1` and the `harmonic`
  alias are in the catalog (138 functions).

Remaining documented asymmetries that are *by design* (not bugs):
`gcd` of coprime polynomials refuses with `<gcd_absent>` rather
than returning `1` (the unit is deliberately unpublished in both
gcd domains); `simplify` does not cancel fractions — use `cancel`;
`_` is set by evaluations, not by bindings; definite integrals
present some results as two-decimal approximations in the default
format (`:format canonical` shows the exact fraction).
