# Audit — Chapters 11 and 12 against the real REPL binary

Method: every fenced REPL transcript in `docs/book/11-trig-hyperbolic.md`
and `docs/book/12-linear-algebra.md` was re-run, block by block, with the
existing binary (`printf '...' | timeout 10 ./build/ui/smu_adapter`);
nothing was built and no chapter or source file was edited. The shown
lines of the abbreviated `:help` blocks (marked with a standalone `...`
in the chapters) were checked individually; the elided lines are not
counted as verbatim failures. Prose claims that are not in a transcript
were probed separately.

Result: neither chapter is fully consistent. Apart from the stale
banner lines and the single stale `cot(x)` transcript in §11.12, every
fenced transcript reproduced verbatim; the findings below are the
remaining wrong outputs, wrong claims, internal inconsistencies, and
undocumented behaviours.

Severity key: `wrong-output` = a verbatim output differs from the
binary; `wrong-claim` = prose contradicted by the binary;
`missing` = a behaviour of the binary is not documented;
`minor` = overbroad or incomplete, but not a central error.

---

## Chapter 11 — Trigonometric and Hyperbolic Functions

### F11-01 — Banner and function count are stale, and inconsistent inside §11.1

- **Chapter / section / line:** 11, §11.1, lines 137 and 140–141.
- **Claim:** banner `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs, 3 consts`, and prose: "`Catalogo confirmado` is the authority: 138 functions".
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output.
- **Proposed fix:** Update the banner to `rev 77cba57d` / `139 funcs` and replace `138 functions` with `139 functions`.

### F11-02 — §11.12 lists `cot(x)` as an unknown name

- **Chapter / section / line:** 11, §11.12, line 1950.
- **Claim:** `> cot(x)erro[nome-desconhecido] ... did you mean 'cos'?` (and the line-1947 list of "absent names").
- **Actual REPL output:** `> cot(x)[exato] cos(x) * sin(x)^(-1)`
- **Severity:** wrong-output.
- **Proposed fix:** Delete `cot(x)` from the absent-names list and transcript in §11.12; move it to the working definitional-alias names.

### F11-03 — §11.1 contradicts itself on `cot`

- **Chapter / section / line:** 11, §11.1, lines 114 and 208–210.
- **Claim:** the outcome table lists `cot(x)erro[...]` as "not in the catalog", and the closing paragraph says "`sec` and `csc` as shorthand for reciprocals and `cot` as a name that does not exist", immediately after §11.1's own correct `cot(x)` / `cot(pi/2)` / `diff(cot(x),x)` transcript.
- **Actual REPL output:** `> cot(pi/2)[exato] 0` and `> diff(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)`
- **Severity:** wrong-claim.
- **Proposed fix:** Change the outcome-table row and the closing paragraph to describe `cot` as a working definitional alias, like `sec`/`csc`.

### F11-04 — Stale "no `cot`" claims in §11.4, §11.6, §11.8, Quick reference and Summary

- **Chapter / section / line:** 11, §11.4 lines 708–709, §11.6 lines 1037–1038, §11.8 lines 1256–1258, Quick reference line 2075, Summary lines 2092–2094.
- **Claim:** "`coth` is a real catalog name here, whereas `cot` is not"; the `1 + cot^2 = csc^2` identity is written "with `1/tan` in place of the missing `cot`"; `diff(1/tan(x),x)` "is the derivative that `diff(cot(x),x)` would have given if `cot` existed"; the Quick reference and Summary list `cot` as absent / `erro[nome-desconhecido]`.
- **Actual REPL output:**
  `> cot(x)[exato] cos(x) * sin(x)^(-1)`
  `> treduce(1+cot(x)^2)[exato] 1 + (cos(x) * sin(x)^(-1))^2`
  `> diff(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)`
- **Severity:** wrong-claim.
- **Proposed fix:** Rewrite those four places to say `cot` now works as a definitional alias (while still noting `treduce` does not prove `1 + cot(x)^2 = csc(x)^2`).

### F11-05 — The §11.2.1 notable-values table omits the whole `pi/12` family and other evaluated angles

- **Chapter / section / line:** 11, §11.2.1, lines 289–308 and 351–376.
- **Claim:** the table is the set of evaluated values ("Every entry in that table was captured verbatim"), and the surrounding text presents the rest of the `pi/12` multiples as inert.
- **Actual REPL output:**
  `> sin(pi/12)[exato] (6^(1/2) - 2^(1/2)) * 1/4`
  `> cos(pi/12)[exato] (6^(1/2) + 2^(1/2)) * 1/4`
  `> tan(pi/12)[exato] 2 - 3^(1/2)`
  `> cos(4*pi/3)[exato] -1/2`
  `> cos(5*pi/3)[exato] 1/2`
  `> tan(5*pi/4)[exato] 1`
  `> tan(7*pi/4)[exato] -1`
  `> sin(-pi/6)[exato] -1/2`
  `> sin(5*pi/2)[exato] 1`
- **Severity:** missing.
- **Proposed fix:** Add the `pi/12`, `5*pi/12`, `7*pi/12`, `11*pi/12` radical values and the extra `cos(4*pi/3)`, `cos(5*pi/3)`, `tan(5*pi/4)`, `tan(7*pi/4)`, `sin(-pi/6)` entries to the table.

### F11-06 — `sec`/`csc`/`cot` at evaluated inner values are undocumented (partial and non-evaluation cases)

- **Chapter / section / line:** 11, §11.2.1, lines 457–490.
- **Claim:** only `sec(pi/2)`, `csc(pi/2)`, `sec(pi/4)`, `csc(pi/4)` are shown as unfolded-and-unevaluated.
- **Actual REPL output:**
  `> sec(0)[exato] cos(0)^(-1)`
  `> sec(pi)[exato] cos(pi)^(-1)`
  `> csc(pi)[exato] sin(pi)^(-1)`
  `> cot(pi/6)[exato] cos(pi * 1/6) * 2`
  `> cot(pi/3)[exato] 1/2 * sin(pi * 1/3)^(-1)`
  `> cot(pi)[exato] -0^(-1)`
  `> cot(2*pi)[exato] 0^(-1)`
- **Severity:** missing.
- **Proposed fix:** Add a short paragraph noting that `sec`/`csc` do not evaluate even when `sin`/`cos` do, and that `cot` partially evaluates via `sin` while leaving `cos` inert.

### F11-07 — `intg(cot(x),x)` and `intg(cot(x)^2,x)` are not documented

- **Chapter / section / line:** 11, §11.9, lines 1464–1480 and 1540–1616.
- **Claim:** the cotangent integral is presented only as `intg(1/tan(x),x)`, with two `condicoes:` (`nonzero(sin(x))`, `nonzero(cos(x))`).
- **Actual REPL output:**
  `> intg(cot(x),x)[exato] <closed> log(abs(sin(x))) + C` with only `condicoes: nonzero(sin(x))`
  `> intg(cot(x)^2,x)[exato] <closed> -x - cos(x) * sin(x)^(-1) + C` with only `condicoes: nonzero(sin(x))`
- **Severity:** missing.
- **Proposed fix:** Add `intg(cot(x),x)` and `intg(cot(x)^2,x)` next to `intg(1/tan(x),x)`, noting the single-condition difference.

### F11-08 — `texp` for the reciprocal functions is not documented

- **Chapter / section / line:** 11, §11.7, lines 1113–1230.
- **Claim:** `texp` is documented only for `sin`, `cos`, `tan`, `sinh`, `cosh`, `tanh`.
- **Actual REPL output:**
  `> texp(cot(x+y))[exato] (cos(x) * cos(y) - sin(x) * sin(y)) * (sin(x) * cos(y) + cos(x) * sin(y))^(-1)`
  `> texp(sec(2*x))[exato] (cos(x) * cos(x) - sin(x) * sin(x))^(-1)`
  `> texp(csc(2*x))[exato] (sin(x) * cos(x) + cos(x) * sin(x))^(-1)`
  `> texp(coth(x+y))[exato] (cosh(x) * cosh(y) + sinh(x) * sinh(y)) * (sinh(x) * cosh(y) + cosh(x) * sinh(y))^(-1)`
  `> texp(sech(x+y))[exato] (cosh(x) * cosh(y) + sinh(x) * sinh(y))^(-1)`
- **Severity:** missing.
- **Proposed fix:** Add a `texp` subsection for `cot`, `sec`, `csc`, `coth`, `sech`, `csch` (sums and doubles).

### F11-09 — `texp` stops expanding at multiples of 4 and above

- **Chapter / section / line:** 11, §11.7.1, lines 1140–1173.
- **Claim:** `texp` expands multiples, illustrated by `2*x` and the recursing `3*x` case, with no stated limit.
- **Actual REPL output:**
  `> texp(sin(4*x))[exato] sin(4 * x)`
  `> texp(cos(4*x))[exato] cos(4 * x)`
  `> texp(tan(4*x))[exato] tan(4 * x)`
  `> texp(sinh(4*x))[exato] sinh(4 * x)`
  `> texp(sin(5*x))[exato] sin(5 * x)`
- **Severity:** missing.
- **Proposed fix:** State explicitly that `texp` expands `2*x` and `3*x` (and sums) but leaves `4*x` and higher multiples normalised only.

### F11-10 — Taylor order needed for the `x^5` coefficient is overstated

- **Chapter / section / line:** 11, §11.10.1, lines 1785–1821.
- **Claim:** "A reader who wants the `x^5` coefficient must ask for order `7` or higher."
- **Actual REPL output:** `> taylor(sin(x),x,0,6)[exato] x - 1/6 * x^3 + 1/120 * x^5 + O(x^6)`
- **Severity:** wrong-claim.
- **Proposed fix:** Replace "order `7` or higher" with "order `6` or higher".

### F11-11 — Taylor series for reciprocals and inverse hyperbolic functions are missing; `arccosh` is `ausente`

- **Chapter / section / line:** 11, §11.10.1, lines 1785–1821.
- **Claim:** the Taylor list covers only `sin`, `cos`, `tan`, `sinh`, `cosh`, `tanh`, `arcsin`, `arctan`.
- **Actual REPL output:**
  `> taylor(cot(x),x,0,5)[exato] x^(-1) - 1/3 * x - 1/45 * x^3 + O(x^5)`
  `> taylor(sec(x),x,0,6)[exato] 1 + 1/2 * x^2 + 5/24 * x^4 + O(x^6)`
  `> taylor(arcsinh(x),x,0,5)[exato] x - 1/6 * x^3 + O(x^5)`
  `> taylor(arctanh(x),x,0,5)[exato] x + 1/3 * x^3 + O(x^5)`
  `> taylor(arccosh(x),x,0,5)ausente: o motor nao produziu resultado matematico`
- **Severity:** missing.
- **Proposed fix:** Add the `cot`/`sec`/`csc`/`coth`/`sech`/`csch`, `arcsinh` and `arctanh` Taylor series and note that `taylor(arccosh(x),x,0,5)` is `ausente`.

### F11-12 — Limits beyond the documented list: working inverses and `ausente` poles

- **Chapter / section / line:** 11, §11.10, lines 1714–1784.
- **Claim:** "The standard limits are all decided" (the 11 listed limits).
- **Actual REPL output:**
  `> lim(arcsin(x)/x,x,0)[exato] <exists> 1`
  `> lim(arctan(x)/x,x,0)[exato] <exists> 1`
  `> lim(arcsinh(x)/x,x,0)[exato] <exists> 1`
  `> lim(cot(x),x,0)ausente: o motor nao produziu resultado matematico <unknown>`
  `> lim(csc(x),x,0)ausente: o motor nao produziu resultado matematico <unknown>`
  `> lim(tan(x),x,pi/2)ausente: o motor nao produziu resultado matematico <unknown>`
  `> lim(sec(x),x,pi/2)ausente: o motor nao produziu resultado matematico <unknown>`
- **Severity:** missing.
- **Proposed fix:** Add the inverse-function limits and state that pole limits (`cot`, `csc`, `tan`, `sec` at the pole) return `ausente ... <unknown>`, not a value or refusal.

### F11-13 — `solve` cases for `sec`/`csc`/`cot`, hyperbolic functions, and more complete/branch-limited cases are missing

- **Chapter / section / line:** 11, §11.11, lines 1822–1938.
- **Claim:** `sin`, `cos` and `tan` equations are solved, in three grades, illustrated only by `sin(x)==1/2`, `cos(x)==0`, `tan(x)==1`, `sin(x)==1`, `cos(x)==1/2`, `sin(x)==0`, `sin(x)==a`, `cos(x)==...`, `sin(x)==2`.
- **Actual REPL output:**
  `> solve(tan(x)==2,x)[exato] <complete> x=arctan(2) + pi * k`
  `> solve(tan(x)==a,x)[estado-desconhecido] <branch-limited> x=arctan(a) + pi * k`
  `> solve(sec(x)==1,x)[estado-desconhecido] <unknown> x=0`
  `> solve(csc(x)==1,x)recusado: operacao nao suportada pelo motor`
  `> solve(cot(x)==1,x)recusado: operacao nao suportada pelo motor`
  `> solve(sinh(x)==1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>`
  `> solve(cosh(x)==1,x)[estado-desconhecido] <unknown> x=0`
- **Severity:** missing.
- **Proposed fix:** Add the extra `<complete>` cases (`sin/cos` of `±1`, `±1/2`, `tan(x)==0`, `tan(x)==-1`, `tan(x)==2`) and the `sec`/`csc`/`cot`/`sinh`/`cosh` statuses.

### F11-14 — "Definite integrals with rational bounds evaluate" is overbroad

- **Chapter / section / line:** 11, §11.9.2, lines 1617–1713.
- **Claim:** "Definite integrals with rational bounds evaluate."
- **Actual REPL output:**
  `> intg(cot(x),x,0,1)recusado: operacao nao suportada pelo motor`
  `> intg(csc(x),x,0,1)recusado: operacao nao suportada pelo motor`
  `> intg(coth(x),x,0,1)recusado: operacao nao suportada pelo motor <closed_form_not_certified>`
- **Severity:** wrong-claim.
- **Proposed fix:** Qualify the claim to the `sin`/`cos`/`tan`/`sec`/`sinh`/`cosh`/`tanh` examples shown, and note that `cot`, `csc` and `coth` definite integrals are refused even with rational bounds.

### F11-15 — `numv(arctanh(-1))` also refuses; the "only one" domain-violation claim is incomplete

- **Chapter / section / line:** 11, §11.5.2, lines 926–985.
- **Claim:** the `arctanh(1)` refusal "is the only one of the three domain violations in this section that refuses rather than digitising complexly".
- **Actual REPL output:**
  `> numv(arctanh(-1))recusado: operacao nao suportada pelo motor <magnitude_outside_double>`
  `> numv(arccos(-2))[aproximado] <machine-approximation> ~3.141593+~-1.316958I` (with the usual `condicoes:` block)
- **Severity:** minor.
- **Proposed fix:** Add `numv(arctanh(-1))` to the refusal examples and reword "only one" to refer to the `arctanh` pole at `±1` as a class.

### F11-16 — Radical inner values do not invert through `arcsin`/`arccos`

- **Chapter / section / line:** 11, §11.3.2, lines 616–691.
- **Claim:** compositions evaluate "only when the inner call evaluates to a value the outer call knows", illustrated only by `1/2`, `1/4 * pi` and `1/3 * pi` cases.
- **Actual REPL output:**
  `> arcsin(sin(pi/12))[exato] arcsin((6^(1/2) - 2^(1/2)) * 1/4)`
  `> arccos(cos(pi/12))[exato] arccos((6^(1/2) + 2^(1/2)) * 1/4)`
  `> cos(arcsin(1/2))[exato] cos(1/6 * pi)`
- **Severity:** minor.
- **Proposed fix:** Add the `pi/12` examples showing that a radical inner value stays inert under `arcsin`/`arccos`.

### F11-17 — Second derivatives of the inverses and of `sec`/`csc`/`coth`/`csch` are missing

- **Chapter / section / line:** 11, §11.8.1, lines 1336–1432.
- **Claim:** higher orders are illustrated only by `sin`/`cos`, `arctanh`, `tan` and `sech`.
- **Actual REPL output:**
  `> diff(arcsin(x),x,2)[exato] (1 - x^2)^(-3/2) * x`
  `> diff(arccos(x),x,2)[exato] -(1 - x^2)^(-3/2) * x`
  `> diff(arcsinh(x),x,2)[exato] -(1 + x^2)^(-3/2) * x`
  `> diff(csc(x),x,2)[exato] 2 * sin(x)^(-3) * cos(x) * cos(x) + sin(x)^(-2) * sin(x)`
  `> diff(coth(x),x,2)[exato] cosh(x) * sinh(x)^(-1) - sinh(x) * sinh(x)^(-2) * cosh(x) - sinh(x) * sinh(x)^(-2) * cosh(x) + cosh(x) * 2 * sinh(x)^(-3) * cosh(x) * cosh(x) - cosh(x) * sinh(x)^(-1)`
- **Severity:** missing.
- **Proposed fix:** Add a second-derivative table for `arcsin`, `arccos`, `arctan`, `arcsinh`, `arccosh`, `arcsinh`-family and `sec`/`csc`/`coth`/`csch`.

### F11-18 — Square integrals `intg(tan(x)^2,x)` and `intg(tanh(x)^2,x)` are missing

- **Chapter / section / line:** 11, §11.9.1, lines 1540–1616.
- **Claim:** squares are documented for `sin`, `cos`, `sec`, `csc`, `sech`, `sinh`, `cosh`.
- **Actual REPL output:**
  `> intg(tan(x)^2,x)[exato] <closed> -x + tan(x) + C` with `condicoes: nonzero(cos(x))`
  `> intg(tanh(x)^2,x)[exato] <closed> x - tanh(x) + C`
- **Severity:** missing.
- **Proposed fix:** Add `intg(tan(x)^2,x)` and `intg(tanh(x)^2,x)` to the squares subsection.

---

## Chapter 12 — Linear Algebra and Geometry

### F12-01 — Banner is stale

- **Chapter / section / line:** 12, intro, line 26.
- **Claim:** banner `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output.
- **Proposed fix:** Update the banner to `rev 77cba57d` / `139 funcs`.

### F12-02 — `format linear` / `2d` / `standard` after `canonical` do not restore two-decimal presentation

- **Chapter / section / line:** 12, §12.2, lines 223–231.
- **Claim:** "`format linear`, `format pretty`, `format 2d`, and `format standard` keep the two-decimal presentation; only `canonical` restores the fraction." The chapter's own transcript even shows `format linear` followed by `1/60`, contradicting the prose.
- **Actual REPL output:**
  After `format canonical` then `format linear`: `> 1/3[exato] 1/3`
  After `format canonical` then `format 2d`: `> 1/3[exato] 1/3`
  After `format canonical` then `format standard`: `> 1/3[exato] 1/3`
  After `format canonical` then `format pretty`: `> 1/3[exato] 0.33`
- **Severity:** wrong-claim.
- **Proposed fix:** State that only `pretty` reliably returns to two-decimal presentation after `canonical`; `linear`/`2d`/`standard` leave the `canonical` fraction in place when issued directly after it.

### F12-03 — `_` does not work "the same way" as a binding after an assignment

- **Chapter / section / line:** 12, §12.1, lines 147–152.
- **Claim:** "A matrix bound in the session behaves exactly like a matrix written out ... and `_` (the last result, Chapter 1) works the same way."
- **Actual REPL output:**
  After `A = [[1,2],[3,4]]` alone: `> _erro[nome-desconhecido] coluna 1: '_' has no value yet (nothing evaluated in this session)`
  After `1+1` then `A = [[1,2],[3,4]]`: `> _[exato] 2` (the previous evaluation, not the matrix)
- **Severity:** wrong-claim.
- **Proposed fix:** Clarify that assignments do not set `_`; `_` is the last *evaluated* result and may be a scalar from an earlier line.

### F12-04 — §12.2.1 shows five of the six decimal/fraction commands; a mixed entry also poisons the call

- **Chapter / section / line:** 12, §12.2.1, lines 296–327.
- **Claim:** six commands (`eigenvalues`, `eigenvectors`, `charpoly`, `rank`, `permanent`, `inverse`) accept the decimal spelling and refuse the fraction, but the transcript shows pairs for only five; the text implies decimal entries are what matters.
- **Actual REPL output:**
  `> eigenvectors([[1/2,0],[0,1]])recusado: entrada invalida para esta operacao <not-supported>`
  `> eigenvectors([[0.5,0],[0,1]])[exato] list(list(1,0),list(0,1))`
  `> rank([[0.5,1/2],[1,1]])recusado: entrada invalida para esta operacao <not-proven>`
- **Severity:** missing.
- **Proposed fix:** Add the `eigenvectors` decimal/fraction pair and note that a single fraction entry anywhere in the matrix triggers the refusal.

### F12-05 — "There is no `vsub`" is false

- **Chapter / section / line:** 12, §12.8, line 962.
- **Claim:** "`vadd` is addition only. There is no `vsub`".
- **Actual REPL output:**
  `> vsub([1,2],[3,4])[exato] list(-2,-2)`
  `> vsub([x,y],[1,2])[exato] list(x - 1,y - 2)`
  `> vsub([1,2],[3])recusado: entrada invalida para esta operacao <vsub_dim_mismatch>`
- **Severity:** wrong-claim.
- **Proposed fix:** Add a `vsub` subsection (with `vsub_arity`, `vsub_requires_lists`, `vsub_dim_mismatch`) next to `vadd`.

### F12-06 — `cross` and `norm` are undocumented and absent from the vocabulary table

- **Chapter / section / line:** 12, intro table line 17 and §12.8, lines 905–975.
- **Claim:** Vectors are `dot`, `vadd` only.
- **Actual REPL output:**
  `> cross([1,2,3],[4,5,6])[exato] list(-3,6,-3)`
  `> cross([1,2],[3,4])recusado: entrada invalida para esta operacao <cross_requires_list3>`
  `> norm([3,4])[exato] 5`
  `> norm([x,y])[exato] (x * x + y * y)^(1/2)`
  `> norm(5)recusado: entrada invalida para esta operacao <vector_required>`
- **Severity:** missing.
- **Proposed fix:** Add `vsub`, `cross` and `norm` to the vocabulary table and give them a §12.8 subsection.

### F12-07 — `dot` with two matrices is not mentioned

- **Chapter / section / line:** 12, §12.8, lines 918–947.
- **Claim:** `dot` is presented only for vector–vector and matrix–vector (either order).
- **Actual REPL output:**
  `> dot([[1,2],[3,4]],[[5,6],[7,8]])recusado: entrada invalida para esta operacao <dot_element_not_scalar>`
  `> dot([[1,2]],[[3,4]])recusado: entrada invalida para esta operacao <dot_element_not_scalar>`
- **Severity:** missing.
- **Proposed fix:** Add the matrix–matrix refusal `<dot_element_not_scalar>` to the `dot` dimension-check list.

### F12-08 — The `abs` refusal tag for bare `divergence`/`curl` arguments is not `<not-supported>`

- **Chapter / section / line:** 12, §12.10, lines 1284–1288.
- **Claim:** "`abs` is refused by every vector-calculus command ... with `<not-supported>` for `grad`, `jac`, `hess`, `divergence`, and `curl`".
- **Actual REPL output:**
  `> divergence(abs(x),[x])recusado: entrada invalida para esta operacao <vector_field_not_a_list>`
  `> curl(abs(x),[x,y,z])recusado: entrada invalida para esta operacao <vector_field_not_a_list>`
  `> divergence([abs(x),y],[x,y])recusado: entrada invalida para esta operacao <not-supported>`
- **Severity:** minor.
- **Proposed fix:** Qualify the claim: `abs` inside a field list gives `<not-supported>`; a bare scalar `abs(...)` field gives `<vector_field_not_a_list>`.

### F12-09 — A third LP sense, `equal`, is omitted

- **Chapter / section / line:** 12, §12.12, lines 1440–1447 and 1551–1556 (and Summary).
- **Claim:** "The senses are a list of bare tokens ... `at_most` for `≤` and `at_least` for `≥`." and "Only `at_most` and `at_least` are senses".
- **Actual REPL output:**
  `> lp_minimize([1,1], [[1,1]], [4], [equal])[exato] list(list(4,0),4)`
  `> lp_minimize([1,1], [[1,1],[1,0]], [4,1], [at_most,equal])[exato] list(list(1,0),1)`
  `> lp_minimize([1], [[1]], [-1], [equal])recusado: entrada invalida para esta operacao <infeasible>`
- **Severity:** wrong-claim.
- **Proposed fix:** Add `equal` (=) as a third sense in §12.12 and in the Summary.

### F12-10 — LP shape tags beyond cost/senses dimensions are missing

- **Chapter / section / line:** 12, §12.12, lines 1529–1560.
- **Claim:** the shape checks "distinguish the dimensions of the three lists from each other", illustrated only by `lp_senses_dim_mismatch` and `lp_cost_dim_mismatch`.
- **Actual REPL output:**
  `> lp_maximize([1], [[1]], [2,3], [at_most])recusado: entrada invalida para esta operacao <lp_rhs_dim_mismatch>`
  `> lp_minimize(1, [[1]], [2], [at_most])recusado: entrada invalida para esta operacao <lp_cost_requires_list>`
  `> lp_minimize([1], [[1]], 2, [at_most])recusado: entrada invalida para esta operacao <lp_rhs_requires_list>`
  `> lp_minimize([1], [1], [2], [at_most])recusado: entrada invalida para esta operacao <matrix_row_not_a_list>`
- **Severity:** missing.
- **Proposed fix:** Add `<lp_rhs_dim_mismatch>`, `<lp_cost_requires_list>`, `<lp_rhs_requires_list>` and the matrix-shape tags to the §12.12 shape-check list.

### F12-11 — General-symbolic `eigenvectors` and 4×4 diagonal `eigenvalues` are missing

- **Chapter / section / line:** 12, §12.7.1–12.7.2, lines 729–874.
- **Claim:** `eigenvectors` is illustrated with diagonal, defective and one `[[a,b],[0,a]]` case; the 3×3 successes are presented as the shape boundary.
- **Actual REPL output:**
  `> eigenvectors([[a,b],[c,d]])[exato] list(list(b,1/2 * (a + d - ((a + d) * (a + d) - 4 * (a * d - b * c))^(1/2)) - a),list(b,1/2 * (a + d + ((a + d) * (a + d) - 4 * (a * d - b * c))^(1/2)) - a))`
  `> eigenvalues([[1,0,0,0],[0,2,0,0],[0,0,3,0],[0,0,0,4]])[exato] list(1,2,3,4)`
  `> eigenvectors([[1,1,0],[0,1,1],[0,0,1]])[exato] list(list(1,0,0))`
- **Severity:** missing.
- **Proposed fix:** Add the general `[[a,b],[c,d]]` eigenvector formula, a 4×4 diagonal example, and the defective 3×3 single-vector case.

### F12-12 — Transcendental entries in `rank`/`inverse` give `<not-proven>`, not the symbolic-entry tags

- **Chapter / section / line:** 12, §12.5, lines 526–536 and §12.6, lines 571–583.
- **Claim:** `rank` of a symbolic matrix is `<rank_conditions_unverified>` and `inverse` of a symbolic matrix is `<inverse_conditions_unverified>`, with no distinction for non-symbolic non-numeric entries.
- **Actual REPL output:**
  `> rank([[sin(x),0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>`
  `> inverse([[pi,0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>`
  `> rank([[a,0],[0,1]])recusado: entrada invalida para esta operacao <rank_conditions_unverified>`
- **Severity:** minor.
- **Proposed fix:** Note that bare symbols give the `*_conditions_unverified` tags while `sin`/`pi`/`sqrt` entries give `<not-proven>`.

### F12-13 — `vadd` on nested lists is not elementwise

- **Chapter / section / line:** 12, §12.8, lines 945–975.
- **Claim:** `vadd` requires two lists of the same length and adds them elementwise.
- **Actual REPL output:** `> vadd([[1,2]],[[3,4]])[exato] list(list(1,2) + list(3,4))`
- **Severity:** minor.
- **Proposed fix:** Add a note that `vadd` distributes only over scalars; nested lists are left as an unevaluated `+` inside the result.

---

## Summary of findings by severity

- wrong-output: 3 (F11-01, F11-02, F12-01)
- wrong-claim: 8 (F11-03, F11-04, F11-10, F11-14, F12-02, F12-03, F12-05, F12-09)
- missing: 15 (F11-05, F11-06, F11-07, F11-08, F11-09, F11-11, F11-12, F11-13, F11-17, F11-18, F12-04, F12-06, F12-07, F12-10, F12-11)
- minor: 5 (F11-15, F11-16, F12-08, F12-12, F12-13)

Total: 31 findings. Neither chapter is fully consistent.
