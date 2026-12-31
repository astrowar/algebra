# Engine bugs: Chapters 5 and 6

Binary identity used for every probe below:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Method: every finding in `docs/book/audits/audit-05-06.md` was
re-probed against the existing binary with
`printf '...' | timeout 10 ./build/ui/smu_adapter`, each transcript
block in a fresh session. Nothing was built and no source file
(`src/`, `ui/`, `include/`, `tests/`) was edited.

Scope: this file lists only defects in the binary itself — cases
where the output contradicts the program's own claimed semantics
or plain mathematics, and is presented as an exact result.
Findings from `audit-05-06.md` that were stale, wrong, or
incomplete documentation were corrected in
`docs/book/05-integration.md` and `docs/book/06-limits-series.md`
instead and are not repeated here, except where a chapter flag
now points back to an entry below.

Two engine bugs were found.

---

## EB-05-06-1 — `taylor(x^(1/2), x, 0, n)` returns a bare `O(x^n)` that is not a valid bound

- **Chapter:** Ch. 6, §6.9 (also §6.10's degree reading).
- **Inputs:**

  ```sh
  printf 'taylor(x^(1/2), x, 0, 3)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(x^(1/2), x, 0, 2)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(x^(1/2), x, 0, 4)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(sqrt(x), x, 0, 3)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > taylor(x^(1/2), x, 0, 3)[exato] O(x^3)

  > taylor(x^(1/2), x, 0, 2)[exato] O(x^2)

  > taylor(x^(1/2), x, 0, 4)[exato] O(x^4)

  > taylor(sqrt(x), x, 0, 3)ausente: o motor nao produziu resultado matematico
  ```

- **Expected behavior:** the bare `O(x^n)` must not be printed
  as an `[exato]` expansion of `x^(1/2)`. The function has
  degree `1/2`, which is `< n` for every `n >= 1`, and
  `x^(1/2)` is not `O(x^n)` as `x -> 0` (the ratio
  `x^(1/2) / x^n` is unbounded). The engine should either refuse
  — as it does for the same function spelled `sqrt(x)` — or
  print an expansion that includes the `x^(1/2)` term. Chapter
  6 §6.9 now flags this verbatim as a degenerate answer and
  does not present it as a genuine big-O bound.

---

## EB-05-06-2 — A dense order-64 `taylor` expansion drops the `O(x^64)` remainder

- **Chapter:** Ch. 6, §6.7 (found while verifying the 64/65
  boundary in finding F24; the audit itself only noted that
  order 64 works and order 65 is `ausente`).
- **Inputs:**

  ```sh
  printf 'taylor(exp(x), x, 0, 64)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(exp(x), x, 0, 63)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(1/(1-x), x, 0, 64)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(sin(x), x, 0, 64)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'taylor(x^2, x, 0, 64)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:** `taylor(exp(x), x, 0, 64)` prints the 64
  terms through `x^63` and then stops, e.g. ending

  ```text
  ... + 1/1982608315404440064116146708361898137544773690227268628106279599612729753600000000000000 * x^63
  ```

  with no `O(x^64)` after it; `taylor(1/(1-x), x, 0, 64)` likewise
  ends at `x^63` with no remainder. By contrast
  `taylor(exp(x), x, 0, 63)` ends `... * x^62 + O(x^63)`, and
  sparse order-64 expansions keep the remainder, e.g.

  ```text
  > taylor(x^2, x, 0, 64)[exato] x^2 + O(x^64)
  ```

- **Expected behavior:** order `n` always includes the remainder
  `O(x^n)` (§6.7). A dense order-64 expansion should end
  `... + O(x^64)`, not as a bare finite polynomial, which
  wrongly reads as an exact expansion of `exp(x)` (or
  `1/(1-x)`). Chapter 6 §6.7 now flags this at the boundary
  instead of implying every order-64 expansion carries
  `O(x^64)`.

---

## Checked and not engine bugs

The other audit findings were verified as documentation-only:
stale banner/revision, wrong or missing transcripts, and
generalizations that the binary does not support. Their
corrections are in the chapters. In particular, the behaviors
below are safe limitations, not wrong results, and were
documented as such rather than recorded here:

- Refusals (`<no_verified_primitive>`, `<not-supported>`,
  `<symbolic_bounds_not_rational>`, untagged refusals, and the
  other named tags in §5.12) decline to answer; they do not
  print a wrong value. This covers the scaled `sin(pi*x)/(pi*x)`,
  `erf(pi*x)`, `sech(2*x)`, and `exp(-a*x^2)` refusals, and the
  `n_integrate` reversed/negative/`2*pi` refusals.
- `<estado-desconhecido> <formal_substitution>` results are
  flagged as unverified on the interval; the substituted values
  (e.g. `intg(x^a, x, 0, 1)`, `intg(1/u, u, a, b)`, and the
  absent-range-variable cases in §5.10) are the correct
  substitutions, not asserted as proven.
- `lim` refusals for `abs(x)/x`, `lim` accepting `oo`/`-oo` and
  decimal/integral-valued directions, and `taylor` accepting
  `3.0` / `1+1` orders are input-handling behaviors now
  documented verbatim in Chapter 6.

## RESOLVED — corrections applied after the book phase

- **EB-05-06-1** FIXED: `derivative_rational_terms` (`src/calculus/series.cpp`)
  detects a pole in a derivative at the expansion point and refuses
  (`taylor(x^(1/2), x, 0, 3)` is now `ausente`, like `sqrt(x)`).
- **EB-05-06-2** FIXED: `PK_MAX_ARGS` raised to 128 and `args_push` in
  `ui/src/render_pretty.c` now marks overflow as `bad` (verbatim fallback
  instead of silently dropping the 65th argument) — order 64 ends with
  `+ O(x^64)`.
