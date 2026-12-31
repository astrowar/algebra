# Engine bugs: Chapters 15 and 16

Binary identity used for every probe below:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Method: every finding in `docs/book/audits/audit-15-16.md`
(F15-01 to F15-13 and F16-01 to F16-21) was re-verified against
the existing binary with
`printf '...' | timeout 10 ./build/ui/smu_adapter`, in
session-preserving blocks where the finding depended on state
(`ndsolve` / `roots_system` / `find_maximum` bindings). Nothing
was built and no source file (`src/`, `ui/`, `include/`,
`tests/`) was edited.

Scope: this file lists only defects in the binary itself —
cases where the output is a wrong value, not merely stale or
incomplete documentation. The other 31 findings were
documentation errors and were corrected in
`docs/book/15-lists-functional.md` and
`docs/book/16-numerical-formats.md` with verbatim re-captures
from the binary. Where a defect below is also shown in a
chapter, the chapter now states the observed behaviour as a
defect/warning rather than as correct semantics.

Three engine bugs were found.

---

## EB-15-16-01 — Reversed `ndsolve` interval takes a single `1/10` step, whatever the distance

- **Chapter:** Ch. 16, §16.2.1 (finding F16-06).
- **Input:**

  ```sh
  printf 'ndsolve(-y,y,x,2,0,1)\nndsolve(-y,y,x,0.5,0,1)\nndsolve(1,y,x,2,0,0)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > ndsolve(-y,y,x,2,0,1)[exato] list(list(2,1),list(0,72387/80000))

  > ndsolve(-y,y,x,0.5,0,1)[exato] list(list(1/2,1),list(0,72387/80000))

  > ndsolve(1,y,x,2,0,0)[exato] list(list(2,0),list(0,1/10))
  ```

  Every `a > b` call returns exactly two points, `a` and `b`,
  and the second value is the value after one `1/10` step
  from `y0` — `72387/80000` for `y' = -y`, `y0 = 1`, in all
  three cases above, and `1/10` for `y' = 1`, `y0 = 0`.

- **Expected behavior:** integrating backwards from `a` to
  `b` should take steps of `1/10` (or a final partial step)
  from `a` down to `b`, so `ndsolve(-y,y,x,2,0,1)` should
  return about twenty points ending near `e^{2}`, and
  `ndsolve(1,y,x,2,0,0)` should end at `-2` (the integral of
  `1` from `2` to `0`), not at `1/10`.

---

## EB-15-16-02 — `find_maximum` returns finite “maxima” for functions with no maximum

- **Chapter:** Ch. 16, intro; §16.4.1; §16.4.2; §16.11 (finding F16-14).
- **Input:**

  ```sh
  printf 'find_maximum(tan(x),x)\nfind_maximum(1/x,x)\nfind_maximum(-exp(x),x)\nfind_maximum(x^2,x)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > find_maximum(tan(x),x)[exato] 13245401.61

  > find_maximum(1/x,x)[exato] 8388608

  > find_maximum(-exp(x),x)[exato] 0

  > find_maximum(x^2,x)recusado: entrada invalida para esta operacao <resource-limit>
  ```

  `tan(x)` and `1/x` are unbounded above, and `-exp(x)` has
  supremum `0` which is never attained, so none of the
  first three functions has a maximum. The engine nevertheless
  prints a finite value under `[exato]` — a sampling artefact,
  apparently depending on the search range. (Unbounded
  functions such as `x^2` are refused as `<resource-limit>`,
  so the treatment of unbounded inputs is inconsistent.)

- **Expected behavior:** `find_maximum` should refuse
  `tan(x)`, `1/x` and `-exp(x)` (for example with
  `<resource-limit>`, as for `x^2`, `x` and `x^3`), rather
  than reporting a finite maximum value that does not exist.

---

## EB-15-16-03 — `roots_system` returns spurious complex roots when the variable is bound

- **Chapter:** Ch. 16, §16.3 (finding F16-13).
- **Input:**

  ```sh
  printf 'roots_system([x^2-2],[x])\nx=5\nroots_system([x^2-2],[x])\nclear\nroots_system([x^2-2],[x])\n' | timeout 10 ./build/ui/smu_adapter
  printf 'x=1\nroots_system([x^2-2],[x])\n' | timeout 10 ./build/ui/smu_adapter
  printf 'x=2\nroots_system([x^2-2],[x])\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)

  > x=5[exato] 5

  > roots_system([x^2-2],[x])[exato] list(6219777023951/4398046511104+46341/274877906944I,-6219777023951/4398046511104-46341/274877906944I)

  > clear

  > roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)
  ```

  The same spurious complex pair is returned after `x=1` and
  after `x=2` as well — independent of the bound value.
  `x^2-2` has two real roots; the complex pair is not a
  substitution of any bound value into the polynomial.

- **Expected behavior:** a session binding of the declared
  variable should not change the roots of the polynomial:
  either the binding is ignored for the formal variable
  (as `solve` ignores bindings for its variable, Ch. 15
  §15.5.5), returning the two real approximations, or the
  call is refused. Returning complex roots for `x^2-2` is
  wrong in both readings.

---

## Cross-reference (not a new entry)

- **F16-17, `numv(sin(pi))` / `numv(cos(pi/2))` reporting
  `efetiva=0`.** This is the same defect already recorded
  as EB-02 in `docs/book/audits/engine-bugs-01-02.md`
  (reported there for `sin(pi)`); here it is re-verified for
  `cos(pi/2)` as well, with `erro_acotado:max=1.1e-15`
  alongside `efetiva=0`. It is not duplicated as a new
  entry. The Ch. 16 §16.5.2 text was corrected to state the
  observed `efetiva` behaviour, including the `sin(pi/4)`
  cap at `14` for requests of `15` or more, which is
  recorded as a method limit, not a separate bug.

## Closest calls checked and not recorded as engine bugs

- **F16-11 / F16-12, `roots_system` refusing `x^2+2` /
  `x^4+1` with `<goal-not-reached>` and returning only the
  real roots of `x^4-2`.** Incomplete, but no wrong value
  and no completeness claim is printed; a reach limit,
  now documented in §16.3.1.
- **F16-05, the fixed `1/10` grid with a final partial
  step.** A design choice, now documented in §16.2.1; only
  the reversed-interval case (EB-15-16-01) is wrong.
- **F16-15, two-decimal `find_maximum` answers such as
  `1.09` for `-x^6+2*x^2` (true maximum ≈ `1.08866`).**
  Approximations under `[exato]`, now documented as such
  in §16.4.1; no wrong claim remains in the chapter.
- **F15-09 / F16-08 / F16-16, binding sensitivity of
  `part`, `ndsolve` and `find_maximum`.** Session-binding
  effects that the chapters now document explicitly
  (bound integer indices, bound parameter `a`, bound
  variable refusal); only `roots_system` (EB-15-16-03)
  returns a value that is wrong under every reading.

## RESOLVED — corrections applied after the book phase

- **EB-15-16-01** FIXED by the `ndsolve` redesign (range-ascending,
  anchor-anchored walk, `requested_steps`).
- **EB-15-16-02** FIXED: `find_minimum` (`src/numeric/optimize.cpp`) probes
  neighbors at 1e-9 after convergence and refuses `ResourceLimit` when a
  neighbor is unevaluable (domain boundary) or strictly better (beyond
  the acceptance floor) — `tan(x)`, `1/x`, `-exp(x)` now refuse like `x^2`.
- **EB-15-16-03** FIXED: `roots_system` added to the designator table in
  `ui/src/session_expand.c`, so session bindings no longer expand inside
  `roots_system([x^2-2],[x])` — the real roots are returned after `x=5`.
