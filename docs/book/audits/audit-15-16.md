# Audit — Chapters 15 and 16 against the real REPL binary

Method: every fenced REPL transcript in `docs/book/15-lists-functional.md`
and `docs/book/16-numerical-formats.md` was re-run block by block with the
existing binary (`printf '...' | timeout 10 ./build/ui/smu_adapter`), each
block in a fresh session; nothing was built and no chapter or source file
was edited. Prose claims not in a transcript (catalogues, limits, grid
rules, precision rules, refusal inventories) were probed separately with
fresh sessions. Elided lines in the `:help` excerpts (standalone `...`)
and the intentional `...` abbreviation inside the `ndsolve` line at
16 §16.10.3, line 1356, were not counted as verbatim failures.

Result: neither chapter is fully consistent. Apart from the stale banner
lines and the findings below, the fenced transcripts reproduced verbatim
when each block was run as one fresh session.

Severity key: `wrong-output` = a verbatim output differs from the binary;
`wrong-claim` = prose contradicted by the binary; `missing` = a behaviour
of the binary is not documented; `minor` = overbroad or incomplete, but
not a central error.

---

## Chapter 15 — Lists and Functional Programming

### F15-01 — Banner and function count are stale

- **Chapter / section / line:** 15, intro, line 80.
- **Claim:** banner `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output.
- **Proposed fix:** Update the banner to `rev 77cba57d` / `139 funcs`.

### F15-02 — `[1+2,3*4]` folds to `list(3,12)`, not `list(5,12)`

- **Chapter / section / line:** 15, §15.1.1, lines 117, 130; §15.1.2, lines 221–222; §15.1.5, line 438.
- **Claim:** `> [1+2,3*4][exato] list(5,12)` and the prose repeats "`[1+2,3*4]` folds to `list(5,12)`".
- **Actual REPL output:**
  `> [1+2,3*4][exato] list(3,12)`
- **Severity:** wrong-output.
- **Proposed fix:** Replace every `list(5,12)` for `[1+2,3*4]` with `list(3,12)` (1 + 2 = 3).

### F15-03 — `solve` rule lists are not a `:format` / pretty-printer switch

- **Chapter / section / line:** 15, intro, lines 42–43.
- **Claim:** "`solve` returns a list of rules when the pretty printer is switched off".
- **Actual REPL output:** in all six `:format` modes `solve(x^2-4==0,x)` prints `<complete> resultados:` followed by `1) x=-2` / `2) x=2`; the rule list appears only via a binding or `eval`, e.g. `sol = solve(x^2-4==0,x)` gives `list((x==-2),(x==2))`.
- **Severity:** wrong-claim.
- **Proposed fix:** State that the rule list is obtained by binding `solve` or wrapping it in `eval`, not by any `:format` mode.

### F15-04 — `map` accepted catalogue omits `arccosh` and `arctanh`

- **Chapter / section / line:** 15, §15.3.1, lines 592–594.
- **Claim:** accepted heads are `sin, cos, tan, arcsin, arccos, arctan, sinh, cosh, tanh, arcsinh, exp, log, ln, gamma, abs, floor, sign, erf` (no others).
- **Actual REPL output:**
  `> map(arccosh,[1,2])[exato] list(arccosh(1),arccosh(2))`
  `> map(arctanh,[1,2])[exato] list(arctanh(1),arctanh(2))`
- **Severity:** missing.
- **Proposed fix:** Add `arccosh` and `arctanh` to the accepted `map` head list.

### F15-05 — `map(besselj, ...)` does not give `<map_head_not_in_catalog>`

- **Chapter / section / line:** 15, §15.3.1, lines 592–599.
- **Claim:** refused heads all give `<map_head_not_in_catalog>`.
- **Actual REPL output:**
  `> map(besselj,[1])recusado: entrada invalida para esta operacao <fn_arity_invalid>`
  `> map(BesselJ,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>`
- **Severity:** minor.
- **Proposed fix:** Note that lowercase `besselj` is caught by the arity check (`<fn_arity_invalid>`), unlike capitalised `BesselJ`.

### F15-06 — `apply` checks arity for multi-argument catalogued heads too

- **Chapter / section / line:** 15, §15.4.1, lines 816–820; §15.4.2, lines 929–930.
- **Claim:** "`apply` accepts any name, checking the count only when the head is a known unary function"; a catalogued head validates only the unary count.
- **Actual REPL output:**
  `> apply(diff,[x^2,x])[exato] diff(x^2,x)`
  `> apply(intg,[x^2,x])[exato] intg(x^2,x)`
  `> apply(BesselJ,[x,y])[exato] BesselJ(x,y)`
  `> apply(D,[x^2,x])[exato] D(x^2,x)`
  `> apply(solve,[x^2-1==0,x])[exato] solve((x^2 - 1==0),x)`
- **Severity:** wrong-claim.
- **Proposed fix:** State that `apply` also rebuilds multi-argument catalogued commands (`diff`, `intg`, `D`, `solve`, `BesselJ`), not only unary functions.

### F15-07 — `apply` on constant / symbol heads is undocumented

- **Chapter / section / line:** 15, §15.4.1, lines 882–888.
- **Claim:** only numeric heads are shown, printing quoted (`"2"(1)`, `"1"(1,2)`).
- **Actual REPL output:**
  `> apply(pi,[1])[exato] pi(1)`
  `> apply(e,[1])[exato] e(1)`
  `> apply(x,[1])[exato] x(1)`
  `> apply(-1,[1])[exato] "-1"(1)`
- **Severity:** missing.
- **Proposed fix:** Add that `pi`, `e` and symbol heads build unquoted calls, while numeric heads print quoted.

### F15-08 — `vadd`/`dot` are not "the only" computing list operations

- **Chapter / section / line:** 15, intro, lines 63–64; §15.7.1, lines 1614–1618.
- **Claim:** "the elementwise operations are the named commands `dot` and `vadd`" and "These are the only list-arithmetic operations that compute".
- **Actual REPL output:**
  `> vsub([1,2],[3,4])[exato] list(-2,-2)`
  `> norm([3,4])[exato] 5`
  `> cross([1,2,3],[4,5,6])[exato] list(-3,6,-3)`
- **Severity:** wrong-claim.
- **Proposed fix:** Qualify §15.7.1 to `vadd`/`vsub`/`dot` (plus `norm`/`cross`/`matmul`), or state the claim is only about addition/dot in this chapter's scope.

### F15-09 — `part` Index is not simply "not evaluated": bound integers work

- **Chapter / section / line:** 15, §15.6.3, lines 1402–1405.
- **Claim:** "`The Index is not evaluated`" (only `1+1` is given as evidence); the last five transcript lines (including an unbound `L`) are all `<part_index_not_integer>`.
- **Actual REPL output:** after `L=2`, `> part([10,20,30],L)[exato] 20`; after `L=2.5` the same call gives `<part_index_not_integer>`, after `L=4` `<invalid-argument>`, after `L=0` `<part_index_out_of_range>`; and `part([10,20,30],1e1)` gives `<invalid-argument>`, not `<part_index_not_integer>`.
- **Severity:** wrong-claim.
- **Proposed fix:** State that bindings are substituted into `Index` (arithmetic expressions still are not folded), and that scientific-notation indices give `<invalid-argument>`.

### F15-10 — `part` on unary / negated expressions is not documented

- **Chapter / section / line:** 15, §15.6.2, lines 1368–1371.
- **Claim:** on a non-list expression `part` "selects the left or right subexpression of a binary operation, with `Index` restricted to `1` or `2`" (Chapter 3 is deferred).
- **Actual REPL output:**
  `> part(sin(x),1)[exato] x`
  `> part(-x,1)[exato] -1`
  `> part(x^2,2)[exato] 2`
- **Severity:** missing.
- **Proposed fix:** Add one line noting `part` also selects a unary function's argument (`part(sin(x),1)`) and the coefficient/base of a negation/power.

### F15-11 — `at` refuses non-equation entries beyond inequalities

- **Chapter / section / line:** 15, §15.5.2, lines 1128–1144; §15.5.4, lines 1200–1225.
- **Claim:** the documented `at` refusals for bad rule entries are inequality entries (`<at_rule_not_equation>`), empty/identity `solve` answers and non-lists.
- **Actual REPL output:**
  `> at(x,[x])recusado: entrada invalida para esta operacao <at_rule_not_equation>`
  `> at(x,[[1]])recusado: entrada invalida para esta operacao <at_rule_not_equation>`
- **Severity:** missing.
- **Proposed fix:** Add that any entry that is not an equality (a bare symbol or a nested list) is also `<at_rule_not_equation>`.

### F15-12 — `product` with a list bound is not the `sum` formula

- **Chapter / section / line:** 15, §15.8.2, lines 1728–1735.
- **Claim:** only `sum(k,k,[1,2],3)` is shown for a list bound, with the note that bounds should be treated as scalars.
- **Actual REPL output:**
  `> product(k,k,[1,2],3)[exato] <unevaluated> product(k,list(k,list(1,2),3))`
- **Severity:** minor.
- **Proposed fix:** Add the `product` list-bound example, which stays `<unevaluated>` instead of printing a formula containing the list.

### F15-13 — Summary table misstates the bracket size error as a `<tag>`

- **Chapter / section / line:** 15, §15.10, line 1908.
- **Claim:** bracket lists have refusal tag `<tamanho>` for the 16-item limit.
- **Actual REPL output:**
  `> [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17]erro[tamanho] coluna 1: too many list items (limit exceeded)`
- **Severity:** minor.
- **Proposed fix:** Write the summary row as `erro[tamanho]`, not `<tamanho>`.

---

## Chapter 16 — Numerical Methods, Output Formats and Refusals

### F16-01 — Banner and function count are stale

- **Chapter / section / line:** 16, intro, line 61.
- **Claim:** banner `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output.
- **Proposed fix:** Update the banner to `rev 77cba57d` / `139 funcs`.

### F16-02 — `ndsolve(0,y,x,0,1,3)` transcript duplicates points and omits `1/2`

- **Chapter / section / line:** 16, §16.2.1, line 156.
- **Claim:** the constant trajectory lists `list(2/5,3)` twice and `list(3/10,3)` twice, and omits `list(1/2,3)` (12 entries).
- **Actual REPL output:** 11 entries, `list(list(0,3),list(1/10,3),list(1/5,3),list(3/10,3),list(2/5,3),list(1/2,3),list(3/5,3),list(7/10,3),list(4/5,3),list(9/10,3),list(1,3))`.
- **Severity:** wrong-output.
- **Proposed fix:** Replace the line with the 11-entry constant list above.

### F16-03 — `ndsolve(-y,y,x,0,1,2)` transcript has wrong denominators

- **Chapter / section / line:** 16, §16.2.1, line 183.
- **Claim:** e.g. `list(3/5,109762386875263/1000000000000)`, `list(7/10,1654360527683583/1000000000000)`, `list(4/5,346883244277993/200000000000000)`, `list(9/10,813139982400151/1000000000000)`.
- **Actual REPL output:** `list(3/5,109762386875263/100000000000000)`, `list(7/10,496585618671229/500000000000000)`, `list(4/5,112332322433607/125000000000000)`, `list(9/10,813139982400151/1000000000000000)`.
- **Severity:** wrong-output.
- **Proposed fix:** Replace those four entries with the actual denominators shown above.

### F16-04 — `ndsolve(sin(x),y,x,0,1,0)` transcript has a wrong denominator at `9/10`

- **Chapter / section / line:** 16, §16.2.1, line 206.
- **Claim:** `list(9/10,37839004487179/500000000000000)`.
- **Actual REPL output:**
  `> ndsolve(sin(x),y,x,0,1,0)[exato] ... list(9/10,37839004487179/100000000000000) ...` (all other entries as printed).
- **Severity:** wrong-output.
- **Proposed fix:** Change the `9/10` denominator from `500000000000000` to `100000000000000`.

### F16-05 — The grid is a fixed step of `1/10`, not ten subintervals

- **Chapter / section / line:** 16, §16.2.1, lines 161–164; §16.11, line 1380.
- **Claim:** "The grid is always **ten subintervals**: eleven points, spaced `(b-a)/10` apart"; "The interval length does not change the number of points — it changes the step" (and §16.11 repeats "eleven sampled values on a fixed ten-subinterval grid").
- **Actual REPL output:**
  `ndsolve(-y,y,x,0,0.5,1)` gives 6 points; `ndsolve(-y,y,x,0,2,1)` gives 21 points; `ndsolve(-y,y,x,0,0.09,1)` gives 2 points (`list(0,1),list(9/100,731144987/800000000)`); `ndsolve(-y,y,x,0,0.35,1)` ends with a partial step `list(7/20,704688283132959/1000000000000000)`.
- **Severity:** wrong-claim.
- **Proposed fix:** State that forward integration uses steps of `1/10` plus a final partial step to `b`, so the point count grows with the interval length.

### F16-06 — A reversed interval is a single jump to `b`, not "one step behind"

- **Chapter / section / line:** 16, §16.2.1, lines 209–212.
- **Claim:** "`ndsolve(-y,y,x,1,0,1)` walks backwards with the same step magnitude, giving two points — the starting point and the one step behind it".
- **Actual REPL output:**
  `> ndsolve(-y,y,x,2,0,1)[exato] list(list(2,1),list(0,72387/80000))`
  `> ndsolve(-y,y,x,0.5,0,1)[exato] list(list(1/2,1),list(0,72387/80000))`
- **Severity:** wrong-claim.
- **Proposed fix:** State that any `a > b` call returns exactly two points, `a` and `b`, with the second value one `1/10`-step value regardless of the interval length.

### F16-07 — `ndsolve` numeric-form rules for bounds / initial value are undocumented

- **Chapter / section / line:** 16, §16.2.4, lines 283–315.
- **Claim:** the refusal inventory lists `<ndsolve_arity>`, `<ndsolve_unknown_not_symbol>`, `<step-too-small>` and `<not-converged>` (for `pi` as initial value).
- **Actual REPL output:**
  `> ndsolve(-y,y,x,0,1,1/2)recusado: entrada invalida para esta operacao <not-converged>`
  `> ndsolve(-y,y,x,0,1,1/1)recusado: entrada invalida para esta operacao <not-converged>`
  `> ndsolve(-y,y,x,0,1,0.5)` succeeds; `> ndsolve(-y,y,x,0,pi,1)recusado: ... <not-converged>`
  `> ndsolve(-y,y,2,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_variable_not_symbol>`
- **Severity:** missing.
- **Proposed fix:** Add that bounds and the initial value must be integers or decimals (fractions and constants such as `pi` are `<not-converged>`), and that a non-symbol independent variable gives `<ndsolve_variable_not_symbol>`.

### F16-08 — `ndsolve` is sensitive to session bindings (undocumented)

- **Chapter / section / line:** 16, §16.2.4, lines 283–315.
- **Claim:** refusal reasons are properties of the call itself (e.g. `a*y` gives `<step-too-small>` for an unbound parameter).
- **Actual REPL output:** after `y=1`, `ndsolve(-y,y,x,0,1,1)` gives `<ndsolve_unknown_not_symbol>`; after `a=2`, `ndsolve(a*y,y,x,0,1,1)` succeeds (values for `y' = 2y`).
- **Severity:** missing.
- **Proposed fix:** Add a binding note: binding the dependent variable refuses it, while binding a parameter makes the right-hand side acceptable.

### F16-09 — `eval(1/2+1/3)` is `5/6` / `0.83`, not `5/3` / `1.67`

- **Chapter / section / line:** 16, §16.6.1, lines 870 and 886.
- **Claim:** canonical `eval(1/2+1/3)` prints `5/3`; linear prints `1.67`.
- **Actual REPL output:**
  `> eval(1/2+1/3)[exato] 5/6` (canonical) and `> eval(1/2+1/3)[exato] 0.83` (linear).
- **Severity:** wrong-output.
- **Proposed fix:** Replace `5/3` with `5/6` and `1.67` with `0.83`.

### F16-10 — §16.6.2 transcript omits the `:precision 30` acknowledgement

- **Chapter / section / line:** 16, §16.6.2, line 949.
- **Claim:** `> :precision 30` with no output.
- **Actual REPL output:**
  `> :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)`
- **Severity:** minor.
- **Proposed fix:** Append the acknowledgement to the `:precision 30` line, as in §16.5.2.

### F16-11 — `roots_system` does not generally return complex roots

- **Chapter / section / line:** 16, §16.3.1, lines 357–367.
- **Claim:** `x^4-1` returns all four roots "complex included" and the ordering is only "not always ascending in the complex case", implying complex roots are returned generally.
- **Actual REPL output:**
  `> roots_system([x^2+2],[x])recusado: entrada invalida para esta operacao <goal-not-reached>`
  `> roots_system([x^4+1],[x])recusado: entrada invalida para esta operacao <goal-not-reached>`
  `> roots_system([x^4-2],[x])[exato] list(-2677856359996299/2251799813685248,2677856359996299/2251799813685248)`
  `> roots_system([x^2+4],[x])[exato] list(0+2I,0-2I)`
- **Severity:** wrong-claim.
- **Proposed fix:** State that only integer imaginary parts (`x^2+4`, `x^2-2x+2`) are returned as `0±kI`/`1±I`; irrational imaginary roots (`x^2+2`, `x^4+1`) refuse with `<goal-not-reached>` and quartics such as `x^4-2` return real roots only.

### F16-12 — `roots_system` refusal inventory omits `<goal-not-reached>` and variable-order cases

- **Chapter / section / line:** 16, §16.3.3, lines 417–444.
- **Claim:** "`not-converged` covers three different sins": mismatched variable list, over-determined system, non-polynomial.
- **Actual REPL output:**
  `> roots_system([2],[x])recusado: entrada invalida para esta operacao <goal-not-reached>`
  `> roots_system([0],[x])recusado: entrada invalida para esta operacao <not-converged>`
  `> roots_system([x^2-1],[y,x])recusado: entrada invalida para esta operacao <not-converged>`
  `> roots_system([x^2-1],[x,y,z])[exato] list(-1,1)` (extra variables are ignored)
- **Severity:** missing.
- **Proposed fix:** Add constant-polynomial results (`<goal-not-reached>` for non-zero constants, `<not-converged>` for `0`) and note that variable order matters while extra trailing variables are ignored.

### F16-13 — `roots_system` is sensitive to session bindings (undocumented)

- **Chapter / section / line:** 16, §16.3, passim.
- **Claim:** `roots_system([x^2-2],[x])` returns the two `2^{51}`-denominator roots.
- **Actual REPL output:** after `x=5`, `> roots_system([x^2-2],[x])[exato] list(6219777023951/4398046511104+46341/274877906944I,-6219777023951/4398046511104-46341/274877906944I)`; after `clear` the documented roots return.
- **Severity:** missing.
- **Proposed fix:** Add a binding warning for `roots_system` (clear bindings first), analogous to §15.5.5 for `at`.

### F16-14 — `find_maximum` recognises far more than the documented families, and returns spurious finite values for unbounded cases

- **Chapter / section / line:** 16, intro, lines 29–30; §16.4.1, lines 453–496; §16.4.2, lines 500–535; §16.11, lines 1391–1394.
- **Claim:** `find_maximum` returns a maximum only "for a small, recognisable family" (quadratics, `cos`/`sin`, `1/(x^2+1)`, `-x^4+2x^2`); unbounded functions such as `x^2`, `x`, `x^3` are refused as `<resource-limit>`.
- **Actual REPL output:**
  `> find_maximum(sin(x)^2,x)[exato] 1.00`
  `> find_maximum(2*sin(x),x)[exato] 2.00`
  `> find_maximum(exp(-x^2),x)[exato] 1`
  `> find_maximum(sin(x)+cos(x),x)[exato] 1.41`
  `> find_maximum(tan(x),x)[exato] 13245401.61`
  `> find_maximum(1/x,x)[exato] 8388608`
  `> find_maximum(-exp(x),x)[exato] 0`
- **Severity:** wrong-claim.
- **Proposed fix:** Replace the "small family / unbounded ⇒ `<resource-limit>`" claim with a warning that sampling routes return plausible-looking finite values (including for `tan`, `1/x`, `-exp(x)`) under `[exato]`.

### F16-15 — Two-decimal `[exato]` answers are not unique to `sin(x)`

- **Chapter / section / line:** 16, §16.4.1, lines 492–496.
- **Claim:** "`1.00` for `sin(x)`: the only decimal-looking answer in this section" and it is "exactly `1`".
- **Actual REPL output:**
  `> find_maximum(2*sin(x),x)[exato] 2.00`
  `> find_maximum(-cos(2*x),x)[exato] 1.00`
  `> find_maximum(-x^4+4*x^2,x)[exato] 4.00`
  `> find_maximum(-x^6+2*x^2,x)[exato] 1.09` (true maximum `4/3·√(2/3) ≈ 1.08866`)
- **Severity:** wrong-claim.
- **Proposed fix:** State that several `find_maximum` routes return two-decimal approximations under `[exato]` without a tilde or `[aproximado]`.

### F16-16 — `find_maximum` refuses a bound variable as if it were a number

- **Chapter / section / line:** 16, §16.4.2, lines 513–530.
- **Claim:** `<variable_expected_got_value>` is illustrated only by the literal `2` in the variable position.
- **Actual REPL output:** after `x=1`, `> find_maximum(-x^2+4,x)recusado: entrada invalida para esta operacao <variable_expected_got_value>`; after `clear` it returns `4`.
- **Severity:** missing.
- **Proposed fix:** Add that binding the declared variable produces the same `<variable_expected_got_value>` refusal.

### F16-17 — Effective precision is not `min(solicitada, 15)` (except for `sin(pi/4)`)

- **Chapter / section / line:** 16, §16.5.2, lines 627–630.
- **Claim:** "Effective precision is `min(solicitada, 15)` — except for `fn_digitizada`, which reports `efetiva=14` for `numv(sin(pi/4))`".
- **Actual REPL output:**
  `numv(sin(pi))` reports `efetiva=0`; `numv(cos(pi/2))` reports `efetiva=0`; `numv(sin(pi/4),10)` reports `efetiva=10`; `numv(sin(pi/4),20)` reports `efetiva=14`; `numv(log(pi))` reports `efetiva=15`.
- **Severity:** wrong-claim.
- **Proposed fix:** State that `fn_digitizada` caps `efetiva` at 14 for some arguments and reports `efetiva=0` for exact-zero results such as `sin(pi)` and `cos(pi/2)`.

### F16-18 — The "bare `numv`" rule is wrong in both directions

- **Chapter / section / line:** 16, §16.5.4, lines 765–766 and 793–796.
- **Claim:** bare (no receipt) calls are "exactly the calls whose argument is a single function application on a literal, or a single radical"; the receipt returns when the argument is composite.
- **Actual REPL output:**
  `> numv(sin(1)+cos(1))[aproximado] ~1.381773` (bare)
  `> numv(2*sin(1))[aproximado] ~1.682942` (bare)
  `> numv(gamma(5)+1)[aproximado] ~25.000000` (bare)
  `> numv(floor(1.5))[aproximado] <machine-approximation> ~1.000000` with `condicoes: metodo:fn_digitizada`
  `> numv(abs(-1))[aproximado] <machine-approximation> ~1.000000` with `condicoes: metodo:fn_digitizada`
- **Severity:** wrong-claim.
- **Proposed fix:** Replace the rule with the observed split: compositions of literal-only functions stay bare, while `floor`/`abs`/`sign` and function-of-constant arguments (`sin(pi/2)`) take the `fn_digitizada` receipt.

### F16-19 — `numv` digit validation beyond `0` / negative values is undocumented

- **Chapter / section / line:** 16, §16.5.5, lines 818–830.
- **Claim:** bad digits are illustrated only by `numv(pi,0)` and `numv(pi,-3)` (`<numv_digits_invalid>`).
- **Actual REPL output:**
  `> numv(pi,2.5)recusado: entrada invalida para esta operacao <numv_digits_invalid>`
  `> numv(pi,abc)recusado: entrada invalida para esta operacao <numv_digits_invalid>`
  `> numv(pi,1000001)[aproximado] <machine-approximation> ~3.141593` with `precisao:solicitada=1000001;efetiva=15` (accepted, unlike `:precision`, which caps at `1000000`)
- **Severity:** missing.
- **Proposed fix:** Add that non-integer/non-numeric digit arguments are `<numv_digits_invalid>` and that `numv` has no `1000000` cap.

### F16-20 — `<machine-approximation>` does not appear "exactly when" a `condicoes:` block appears

- **Chapter / section / line:** 16, §16.5.1, lines 557–558 and 588–589.
- **Claim:** the receipt's fields are "always the same four, in the same order" and "The status tag `<machine-approximation>` appears exactly when the conditions block appears".
- **Actual REPL output:**
  `> numv(I)[exato] I` followed by `condicoes:` and only `metodo:trajetoria_exata_qi` — no `<machine-approximation>`, no `precisao` or `erro_acotado` line.
- **Severity:** wrong-claim.
- **Proposed fix:** Qualify §16.5.1 with the `trajetoria_exata_qi` exception (conditions block with a single `metodo:` line and no status tag).

### F16-21 — `cot(x)` is not an unknown name

- **Chapter / section / line:** 16, §16.8.2, line 1146.
- **Claim:** `> cot(x)erro[nome-desconhecido] ... did you mean 'cos'?`
- **Actual REPL output:**
  `> cot(x)[exato] cos(x) * sin(x)^(-1)`
- **Severity:** wrong-output.
- **Proposed fix:** Delete `cot(x)` from the unknown-name examples (it is a working definitional alias; only `map(cot, ...)` is refused).

---

## Cross-chapter inconsistencies

- **C1 (F15-03 / F16-01):** Chapter 15's intro says `solve` returns a rule list when the "pretty printer is switched off", but Chapter 16's own `:format` evidence (§16.6, lines 862–886, verified above) shows `solve` prints numbered `resultados:` in every `:format` mode. The rule list comes from binding/`eval`, not `:format`.
- **C2 (F16-21 / F15-04):** Chapter 16 lists `cot(x)` as unknown, while Chapter 15 correctly shows `apply(cot,[x])` succeeding and only `map(cot, ...)` refusing — `cot` is in the expression catalogue but not in the `map` head catalogue.
- **C3 (F15-08):** Chapter 15's "only `dot`/`vadd`" claim conflicts with the list-arithmetic commands (`vsub`, `norm`, `cross`) that compute list results in the same REPL.

## Summary of findings by severity

- wrong-output: 8 (F15-01, F15-02, F16-01, F16-02, F16-03, F16-04, F16-09, F16-21)
- wrong-claim: 12 (F15-03, F15-06, F15-08, F15-09, F16-05, F16-06, F16-11, F16-14, F16-15, F16-17, F16-18, F16-20)
- missing: 10 (F15-04, F15-07, F15-10, F15-11, F16-07, F16-08, F16-12, F16-13, F16-16, F16-19)
- minor: 4 (F15-05, F15-12, F15-13, F16-10)

Total: 34 findings. Neither chapter is fully consistent.
