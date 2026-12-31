# Engine bugs: Chapters 9 and 10

Method: every finding in `docs/book/audits/audit-09-10.md`
(F-09-01 to F-09-13, F-10-01 to F-10-14) was re-verified against
the existing binary

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

via `printf '...' | timeout 10 ./build/ui/smu_adapter`, in
session-preserving blocks where the finding depended on state
(bindings, `dsolve`/`fix` sequences). Nothing was built and no
source file (`src/`, `ui/`, `include/`, `tests/`) was edited.

## Verdict: one engine bug found

26 of the 27 findings were documentation errors — stale banner
revision / catalogue count, wrong transcribed outputs, wrong
prose claims, or missing behaviours — and were fixed in
`docs/book/09-odes.md` and `docs/book/10-special-functions.md`
with verbatim re-captures from the binary. One finding,
F-09-10, is a defect in the binary itself and is recorded below;
the chapter now flags it as a known bug instead of presenting
the renaming as working.

---

## EB-09-01 — `dsolve(homog, v, <var>)` with `<var> != x` returns a function of the old variable `x`

- **Chapter:** Ch. 9, §9.3.5 (`homog`: `dsolve(homog, F)`).
- **Input:**

  ```sh
  printf 'dsolve(homog,v,t)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'dsolve(homog,v,x)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'dsolve(homog,v,s)\n' | timeout 10 ./build/ui/smu_adapter
  printf 'dsolve(homog,2*v,t)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > dsolve(homog,v,t)[exato] <generic> exp(t^(-1) * x) * C1

  > dsolve(homog,v,x)[exato] <generic> x^1 * C1
  condicoes:
  nonzero(x)

  > dsolve(homog,v,s)[exato] <generic> exp(s^(-1) * x) * C1
  ```

  (`dsolve(homog,2*v,t)` renames correctly, giving
  `log(abs(y * t^(-1)))==log(abs(t)) + C1` with
  `nonzero(v), nonzero(t)`.)

- **Expected behavior:** the trailing argument renames the
  independent variable, so `dsolve(homog, v, t)` should give
  `t^1 * C1` (the $t$-renamed form of the `x` answer above),
  with a `nonzero(t)` condition — the solution of
  $y' = y/t$ with $v = y/t$. Instead the engine prints
  `exp(t^(-1) * x) * C1`, a function of the *old* variable
  `x` with `t` as a parameter, which does not satisfy
  $y' = y/t$ in either variable, and it omits the
  `condicoes:` block that the `x` form carries.

## Closest calls checked and not recorded as engine bugs

- **F-09-03, Cauchy–Euler $x^2 y'' + 2x y' + y = 0$.** The
  binary now solves it correctly with distinct complex
  characteristic roots $-1/2 \pm i\sqrt{3}/2$; the chapter's
  "repeated root $r = -1$" claim was stale, not a bug.
- **F-09-05, `dsolve(riccati, ...)` / `dsolve(bessel, ...)`.**
  Documented behaviours (fourth argument as constant particular
  solution; tag-less refusal of the three-argument form) were
  re-captured and documented; no wrong solution was found.
- **F-10-06, `numv(floor(pi))` error bound.** `6.7e-16` is
  deterministic across repeated runs; the chapter's `4.4e-16`
  was a stale capture, not a wrong value.
- **F-09-08 / F-09-09 / F-10-07 / F-10-08 / F-10-14, cutoffs
  and `<numeric-fora-de-range>` outcomes.** These are engine
  reach limits (route-specific initial values, integer-valued
  `ode_series` coefficients, `gamma` / `harmonic` / `binomial`
  ranges), documented as observed behaviour in the chapters,
  not wrong results.

## RESOLVED — corrections applied after the book phase

- **EB-09-01** FIXED by removal of the family+parameters `dsolve` forms:
  `dsolve` now only accepts the equation form, and the equation form with
  an explicit variable (`dsolve(derivative(y,[1])==y/t, y, t)`) gives the
  correct `C1 * t` with `nonzero(t)`. `solve_homogeneous`'s degenerate
  `F(v) ≡ v` case also now sets `linear.variable`/`linear.unknown`.
