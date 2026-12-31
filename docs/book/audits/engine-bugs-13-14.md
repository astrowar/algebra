# Engine bugs: Chapters 13 and 14

Binary identity used for every probe below:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Method: every finding in `docs/book/audits/audit-13-14.md`
(F13-01 to F13-11 and F14-01 to F14-22) was re-verified against
the existing binary with
`printf '...' | timeout 10 ./build/ui/smu_adapter`, in
session-preserving blocks where the finding depended on state
(`assume` accumulation, `intg` hypotheses). Nothing was built
and no source file (`src/`, `ui/`, `include/`, `tests/`) was
edited. Only the chapter files and this file were changed.

## Verdict: one engine bug found

32 of the 33 findings were documentation errors — stale banner
revision / catalog count, wrong prose claims, wrong transcribed
outputs, or missing behaviours — and were fixed in
`docs/book/13-complex.md` and
`docs/book/14-logic-inequalities.md` with verbatim re-captures
from the binary. One finding, F14-12, is a defect in the binary
itself and is recorded below; Chapter 14 §14.7.2 now flags it
as a known bug instead of presenting the `analyze_rational`
survey as complete, but the engine was not fixed.

---

## EB-13-14-1 — `analyze_rational` silently drops a pole when numerator and denominator share a factor with higher denominator multiplicity

- **Chapter:** Ch. 14, §14.7.1–§14.7.2 (audit finding F14-12).
- **Input:**

  ```sh
  printf 'analyze_rational((x^2-1)/(x-1)^2,x)\nclassify_continuity_at((x^2-1)/(x-1)^2,x,1)\nanalyze_rational((x-1)/(x-1)^2,x)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > analyze_rational((x^2-1)/(x-1)^2,x)[exato] list(list(horizontal_asymptote,1))

  > classify_continuity_at((x^2-1)/(x-1)^2,x,1)[exato] infinite

  > analyze_rational((x-1)/(x-1)^2,x)[exato] list(list(horizontal_asymptote,0))
  ```

  Only the horizontal asymptote is reported. The pole is missing
  from the `analyze_rational` output in both cases, although the
  function is singular at `x=1` in both cases.

- **Expected behavior:** after cancelling the common factor
  once, `(x^2-1)/(x-1)^2` is `(x+1)/(x-1)`, which has a pole of
  order `1` at `x=1` (right limit `+infinity`, left limit
  `-infinity`, by the right-then-left convention used elsewhere
  in §14.7.1), and `(x-1)/(x-1)^2` is `1/(x-1)`, likewise a pole
  of order `1` at `x=1`. `analyze_rational` should report that
  pole entry (e.g. `list(pole,1,1,+infinity,-infinity)`) before
  the asymptote entry, as it does for `1/(x-1)^2`, which correctly
  returns `list(list(pole,1,2,+infinity,+infinity),list(horizontal_asymptote,0))`.
  Equal multiplicities correctly give a hole (e.g.
  `(x^2-1)/(x-1)` → `list(hole,list(1,2))`); the drop happens
  only when partial cancellation leaves a denominator factor
  behind. The horizontal asymptote itself is correct in the
  reported outputs (`1` and `0` respectively).

---

## Closest calls checked and not recorded as engine bugs

- **F13-07, `solve(exp(I*x)==1,x)` returns only `x=0`.** The
  result is labelled `[estado-desconhecido] <unknown> x=0`, not
  `<complete>`: the engine explicitly does not claim the full
  periodic family `x = 2*pi*k`. An incomplete, flagged answer
  and a refusal for `exp(x)==-1` / `exp(x)==I`
  (`<transcendental_unsolved>`), not a wrong value. Chapter 13
  now flags it as incomplete instead of implying the
  `exp(x)==1` family covers it.
- **F14-09 / F14-14 / F14-15, `solve`-list and `recurrence`
  refusals.** Cubic / complex-root equation filtering,
  irrational-root second-order forcing, and first-order
  fractional coefficients are refused (untagged or with
  `<characteristic_roots_incomplete>`), while the working cases
  (`[x^2-2==0, x>0]`, `[1,6]` forcing, `[1/2,1]` second order)
  return correct values. Refusals are engine-reach limits, not
  wrong values.
- **F14-18, `assume a < 0` + `intg(1/(x^2-a),x)` refused
  `<negative_parameter_branch>`**, while `x^2+a` unlocks to the
  correct logarithm form. A refusal, not a wrong antiderivative.
- **F13-06, `sqrt(1+I)` in constructor `pow`/`mul`/`add`
  form.** Ugly, but the value is the correct principal root
  (`sqrt((sqrt(2)+1)/2) + sqrt((sqrt(2)-1)/2) * I`); clean
  cases such as `sqrt(3+4*I) = 2+1I` collapse as expected.
- **F13-05 / F13-10 / F14-21, scope refusals.** `abs_c(I^2)`,
  nested `eval`, and `solve(x*y>0,x)` are refused with tags;
  no wrong value is produced. Documented as observed scope.

## RESOLVED — corrections applied after the book phase

- **EB-13-14-1** FIXED: `analyze_rational` (`src/calculus/rational_shape.cpp`)
  classifies by the REDUCED denominator (`horner(q1, root)`) instead of
  `horner(p_orig, root)` — partial cancellation now reports the pole
  (`(x^2-1)/(x-1)^2` → `pole,1,1` before the asymptote).
