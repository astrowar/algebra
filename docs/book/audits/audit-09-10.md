# Audit: Chapters 9 and 10 against the real REPL binary

Method: every fenced `> ...` transcript in `docs/book/09-odes.md`
(295 commands in 89 blocks) and `docs/book/10-special-functions.md`
(419 commands in 81 blocks) was re-run with the existing binary via
`printf '...' | timeout 10 ./build/ui/smu_adapter`, block by block
(so intra-block state — bindings, declared functions, `dsolve`/`fix`
sequences — is preserved), plus fresh single-command probes for
prose-only claims and boundary cases. Nothing was built, and no
chapter or source file was edited.

Binary identity used for all probes:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Verdict: **neither chapter is fully consistent with the binary.**
Apart from the findings below, most verbatim transcripts reproduce
exactly. Severity vocabulary: `wrong-output`, `wrong-claim`,
`missing`, `minor`. Totals: **27 findings — 5 wrong-output,
8 wrong-claim, 6 missing, 8 minor.**

---

## Chapter 9 — `docs/book/09-odes.md`

### F-09-01 — Banner revision and catalogue count are stale

- **Chapter / section / line:** Ch. 9, banner block, line 45.
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts | digite ':help'`
- **Actual REPL output:** `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output
- **Proposed fix:** Replace `2d356634` / `137 funcs` with `77cba57d` / `139 funcs` at line 45.

### F-09-02 — The `:help` block stops before the end of the real help

- **Chapter / section / line:** Ch. 9, intro help block, lines 44–62.
- **Claim:** the block ends at `avaliacao: eval(e); linha isolada tambem avalia;` with no ellipsis, as if that were the whole help.
- **Actual REPL output:** after the `avaliacao:` line the real help continues with `lhs == rhs decide equivalencia`, the `funcoes:` line, and the `analise:`, `constantes:`, `sessao:`, `formas com dois-pontos:`, `atalhos:`, `exemplos:` and `nao suportado:` lines.
- **Severity:** minor
- **Proposed fix:** Add an ellipsis / remaining help lines to the block, or mark it explicitly as truncated.

### F-09-03 — Cauchy–Euler `x^2 y'' + 2x y' + y = 0` now solves, and it is not a repeated root

- **Chapter / section / line:** Ch. 9, §9.4.3, lines 833 and 838–839.
- **Claim:** `> dsolve(x^2*D(y,x,2)+2*x*D(y,x)+y==0,y)` gives `parcial: ... <resource-limit>`, and "The first is the repeated root $r = -1$ twice; the engine hits a resource limit instead of printing $(C_1 + C_2 \log|x|)\,x^{-1}$."
- **Actual REPL output:** `> dsolve(x^2*D(y,x,2)+2*x*D(y,x)+y==0,y)[exato] <cauchy-euler> C1 * abs(x)^(-1/2) * cos(1/2 * 3^(1/2) * log(abs(x))) + C2 * abs(x)^(-1/2) * sin(1/2 * 3^(1/2) * log(abs(x)))` with `condicoes: nonzero(x)`. The characteristic equation is $r^2+r+1=0$, roots $-1/2 \pm i\sqrt{3}/2$ — distinct and complex, not $r=-1$ twice.
- **Severity:** wrong-output
- **Proposed fix:** Replace the `parcial:` line with the `<cauchy-euler>` cos/sin-of-log output above and describe it as distinct complex roots.

### F-09-04 — `ode_series` coefficients are lowest-first, not descending

- **Chapter / section / line:** Ch. 9, §9.8, lines 1340–1342; quick reference line 1681; Summary lines 1693–1694 ("the `ode_series` list is highest-power first. Do not confuse them").
- **Claim:** the coefficient list is in **descending** order, highest derivative first.
- **Actual REPL output:** `ode_series([2,0,1],[1,0],[0,5])` gives `1/6 * x^4 - x^2 + 1` (the expansion of $\cos(\sqrt{2}\,x)$, i.e. $y''+2y=0$); `ode_series([1,0,2],[1,0],[0,5])` gives `1/96 * x^4 - 1/4 * x^2 + 1` ($y''+\tfrac12 y=0$); `ode_series([2,1],[1],[0,5])` gives the $e^{-2x}$ expansion, `ode_series([1,2],[1],[0,5])` the $e^{-x/2}$ expansion. The first list entry is the lowest-power coefficient, exactly like `constcoef`. All examples printed in §9.8 are palindromic (`[1,0,1]`, `[1,1]`, `[1,2,1]`, `[0,0,1]`), so the transcripts pass while the stated order is backwards.
- **Severity:** wrong-claim
- **Proposed fix:** Change §9.8, the quick-reference row and the Summary to "lowest power first, like `constcoef`" and add one asymmetric example such as `[2,0,1]`.

### F-09-05 — Hidden classes `riccati` and `bessel` are undocumented; the refusal list is not "the full vocabulary"

- **Chapter / section / line:** Ch. 9, §9.3 intro, lines 395–413; §9.10.1, lines 1559–1561.
- **Claim:** the class signatures are the seven listed, the vocabulary is closed, and an unknown class is refused with "the full vocabulary" `direct,separable,linear,constcoef,exact,homog,bernoulli`.
- **Actual REPL output:** `> dsolve(bessel,1)[exato] <generic> BesselY(1,x) * C2 + BesselJ(1,x) * C1` with `condicoes: greater(x,0)` (and `dsolve(bessel,1,t)` renames the variable, `dsolve(bessel,1/2)` works); `> dsolve(riccati,0,1,1,0)[exato] <generic> (exp(-x) * C1 - exp(-x) * exp(x))^(-1)` and `dsolve(riccati,0,0,1,0)` gives `(-x + C1)^(-1)` — the fourth argument acts as a particular solution (0 and -1 both work for $y'=y+y^2$; 1 gives `<resource-limit>`), while a 3-argument `dsolve(riccati,1,1,1)` gives a tag-less `recusado: entrada invalida para esta operacao`. `parabolic_cylindrical` (already noted in §9.5.3) is likewise absent from the refusal list.
- **Severity:** missing
- **Proposed fix:** Document `dsolve(bessel, nu[, var])` and `dsolve(riccati, A, B, C, particular)` and note that the refusal list omits `riccati`, `bessel` and `parabolic_cylindrical`.

### F-09-06 — `parabolic_cylindrical` rejects non-integer parameters too, not only negatives

- **Chapter / section / line:** Ch. 9, §9.5.3, lines 1053–1055.
- **Claim:** "a negative parameter is refused with `<invalid-argument>`" (implying other numeric parameters work).
- **Actual REPL output:** `> dsolve(parabolic_cylindrical,1/2)recusado: entrada invalida para esta operacao <invalid-argument>` and `> dsolve(parabolic_cylindrical,-1)` likewise, while `dsolve(parabolic_cylindrical,0)` and `dsolve(parabolic_cylindrical,3)` succeed; `dsolve(parabolic_cylindrical,1,2)` gives `parcial: ... <resource-limit>` (a numeric second argument is not treated as an arity error).
- **Severity:** minor
- **Proposed fix:** Say numeric parameters must be non-negative integers (symbols such as `k` are allowed).

### F-09-07 — The §9.9 wrong-argument block has no declaration in the block itself

- **Chapter / section / line:** Ch. 9, §9.9, lines 1469–1474.
- **Claim:** in a fresh reading of the block, `y(z)` and `y(x+1)` give `erro[sintaxe] ... function application must match its declaration`.
- **Actual REPL output:** fresh session: `> y(z)erro[nome-desconhecido] coluna 1: unknown user function 'y': declare it first ...` and `> y(x+1)erro[nome-desconhecido] coluna 1: unknown function name ...` — the quoted `erro[sintaxe]` appears only after a prior `y = function(x)` declaration in the same session.
- **Severity:** minor
- **Proposed fix:** Prepend a `> y = function(x)declared: y = function(x)` line to the block.

### F-09-08 — Initial values inside `dsolve` are route-specific beyond `<direct>` / `<constcoef>`

- **Chapter / section / line:** Ch. 9, §9.7.1, lines 1165–1170; Summary lines 1710–1712.
- **Claim:** `<direct>` families accept initial data at any $x_0$ and `<constcoef>` families only at $x_0=0$ (the section gives no other routes).
- **Actual REPL output:** `dsolve(D(y,x)+x*y==0,y,0,1)[exato] <linear> exp(-1/2 * x^2)` but the same call at $x_0=1$ gives `recusado ... <dsolve_arg_count>`; `dsolve(x^2*D(y,x,2)+x*D(y,x)-y==0,y,1,1,0)[exato] <cauchy-euler> 1/2 * x^(-1) + 1/2 * x` (at $x_0=0$ it gives `<dsolve_arg_count>`); `dsolve(D(y,x,2)+(1-x^2)*y==0,y,0,1,0)[exato] <hermite-eigenfunction> exp(-1/2 * x^2)`; while `dsolve(D(y,x,2)-x*y==0,y,0,1,0)`, the Bessel equation and `dsolve(D(y,x)==y-y^2,y,0,1/2)` give `recusado ... <not-supported>` / `<dsolve_arg_count>`.
- **Severity:** missing
- **Proposed fix:** Add a per-route IVP table (`<linear>` at 0 only, `<cauchy-euler>` at $x_0\neq0$, `<hermite-eigenfunction>` at 0, `<special-ode>`/`<parametric-coefficients>`/`<separable>` refused).

### F-09-09 — `ode_series` coefficients and centres are not "rational" / arbitrary

- **Chapter / section / line:** Ch. 9, §9.8, lines 1400–1403.
- **Claim:** "the coefficients must be rational numbers".
- **Actual REPL output:** `ode_series([1/2,0,1],[1,0],[0,5])` and `ode_series([3/2,0,1],[1,0],[0,5])` give `recusado ... <not-supported>`, while the decimal literals `ode_series([0.5,0,1],[1,0],[0,5])` and `ode_series([1.5,0,1],[1,0],[0,5])` succeed; and `ode_series([1,0,1],[1,0],[1/2,5])`, `...,[pi,5]` and `...,[x,5]` all give `recusado ... <not-supported>` (the centre must be an integer). A one- or three-element third argument gives `recusado ... <ode_series_options_requires_pair>`, which is also undocumented.
- **Severity:** wrong-claim
- **Proposed fix:** Replace the sentence with "coefficients and centre must be integer-valued (decimal literals are converted; fraction literals and non-integer centres are `<not-supported>`)".

### F-09-10 — `dsolve(homog, v, t)` returns a wrong function when the variable is renamed

- **Chapter / section / line:** Ch. 9, §9.3.5, lines 654–656 (the general claim "The optional second argument renames the independent variable").
- **Claim:** renaming the independent variable to `t` works as in the `(v^2+1)/v` example.
- **Actual REPL output:** `> dsolve(homog,v,t)[exato] <generic> exp(t^(-1) * x) * C1` — not a solution of $y'=y/t$ (the $t$-renamed form should be $t^1 * C1$, as `dsolve(homog,v,x)` gives `x^1 * C1`). Other $F$ values (`2*v`, `v+1`, `v^2`, `1/v`) rename correctly.
- **Severity:** wrong-output
- **Proposed fix:** Flag `dsolve(homog, v, <var>)` with `<var> != x` as a known wrong-output case, or remove the general renaming claim for $F(v)=v$.

### F-09-11 — `<special-ode>` results do not bind `_`, so `fix(_,...)` cannot follow them

- **Chapter / section / line:** Ch. 9, §9.7.2, lines 1222–1226 (and §9.6, lines 1115–1123).
- **Claim:** "`_` refers to the last result — the family just produced by `dsolve`".
- **Actual REPL output:** after `dsolve(D(y,x,2)-x*y==0,y)` or `dsolve(bessel,1)`, a following `fix(_,0,1,0)` (or bare `_`) gives `erro[nome-desconhecido] coluna 5: '_' has no value yet (nothing evaluated in this session)`, unlike `<constcoef>`, `<parametric-coefficients>` and `<separable>` results, which do bind `_`.
- **Severity:** missing
- **Proposed fix:** Note that `<special-ode>` (Airy/Bessel) answers do not set `_`; pin such families by typing the family explicitly.

### F-09-12 — Four-argument `fix` on a three-constant family uses an undocumented tag

- **Chapter / section / line:** Ch. 9, §9.7.2, lines 1294–1303.
- **Claim:** supplying one more number for a three-constant family "is read as the variable slot and refused" — illustrated only with a two-argument `fix(C1+C2*x+C3*x^2,0,1,2)` (`<fix_underdetermined>`) and a five-argument explicit-variable form (`erro[aridade]`).
- **Actual REPL output:** `> fix(_,0,1,2,3)recusado: entrada invalida para esta operacao <fix_variable_not_symbol>` (same for `fix(C1+C2*x+C3*x^2,0,1,2,3)`).
- **Severity:** minor
- **Proposed fix:** Add the `<fix_variable_not_symbol>` four-argument case next to the existing two cases.

### F-09-13 — Class forms do not accept initial values, only a trailing variable

- **Chapter / section / line:** Ch. 9, §9.3 intro, lines 394–396 ("an optional trailing independent variable in each case").
- **Claim:** the trailing argument of a class form is the independent variable (no initial-value form is mentioned for class forms).
- **Actual REPL output:** `dsolve(direct,x,2,0,1,2)` and `dsolve(linear,1,1,0,1)` give `ausente: ... <not-proven>`; `dsolve(constcoef,[1,0,1],0,0,1,0)` gives `recusado ... <not-supported>` — initial data after a class form are not accepted, unlike the equation form.
- **Severity:** minor
- **Proposed fix:** State explicitly that class forms take at most one trailing variable name and no initial data.

---

## Chapter 10 — `docs/book/10-special-functions.md`

### F-10-01 — Banner revision and catalogue count are stale (and internally inconsistent with Chapter 9)

- **Chapter / section / line:** Ch. 10, banner block, line 51; prose line 67 (`catalogo confirmado: 138 funcs`).
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 138 funcs, 3 consts | digite ':help'`
- **Actual REPL output:** `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'` (Chapter 9 claims 137 for the same revision — the two chapters disagree with each other and with the binary).
- **Severity:** wrong-output
- **Proposed fix:** Replace `2d356634` / `138 funcs` (lines 51 and 67) with `77cba57d` / `139 funcs`.

### F-10-02 — The `:help` block is elided but presented without a clear end-of-help marker

- **Chapter / section / line:** Ch. 10, intro help block, lines 50–69.
- **Claim:** the block, with a `...` line, ends at the `funcoes:` line.
- **Actual REPL output:** the real help continues after `funcoes:` with the `analise:`, `constantes:`, `sessao:`, `formas com dois-pontos:`, `atalhos:`, `exemplos:` and `nao suportado:` lines.
- **Severity:** minor
- **Proposed fix:** Keep the `...` elision but add a trailing `...` after the `funcoes:` line so the truncation is unambiguous.

### F-10-03 — `numv(zeta_deriv(n, x))` digitises numeric two-argument calls

- **Chapter / section / line:** Ch. 10, §10.6, lines 738–745; quick-reference row line 1712; Summary lines 1743–1744.
- **Claim:** "`numv` refuses all of them", "`neither exact evaluation nor `numv` assigns it a number", "Anyone needing a decimal for `zeta'(2)` cannot obtain it from this REPL", and `zeta_deriv` "never evaluate[s] and never digitise[s]".
- **Actual REPL output:** `> numv(zeta_deriv(1,2))[aproximado] <machine-approximation> ~-0.937548` with a `condicoes:` block (also `numv(zeta_deriv(1,3))` gives `~ -0.198126`, `numv(zeta_deriv(2,2))` gives `~1.989280`, `numv(zeta_deriv(1,1/2))` gives `~-3.922646`). Only the one-argument form and symbolic points refuse (`numv(zeta_deriv(1,x))` gives `<symbol_not_bound>`; `numv(zeta_deriv(1,1))` is refused at the pole).
- **Severity:** wrong-claim
- **Proposed fix:** Qualify §10.6 / the quick reference / Summary: exact evaluation is always inert, but `numv` digitises two-argument numeric calls away from the pole.

### F-10-04 — Trigamma at 1 is not "twice the Riemann zeta value"

- **Chapter / section / line:** Ch. 10, §10.3, lines 486–488.
- **Claim:** "`polygamma(1, 1)` ... coincides with `zeta(2)` — as it should, since the trigamma at `1` is twice the Riemann zeta value."
- **Actual REPL output:** `polygamma(1,1)[exato] 1/6 * pi^2` and `zeta(2)[exato] 1/6 * pi^2` — equal, not a factor of two ($\psi'(1)=\sum_{k\ge1} k^{-2}=\zeta(2)$).
- **Severity:** wrong-claim
- **Proposed fix:** Delete the "twice" clause; say the trigamma at `1` is exactly `zeta(2)`.

### F-10-05 — "Higher orders ... are inert" is false for odd polygamma orders

- **Chapter / section / line:** Ch. 10, §10.3, lines 502–503; quick-reference row line 1709.
- **Claim:** "Higher orders and generic arguments are inert in exact mode and available through `numv`", illustrated only by `polygamma(2,1)`.
- **Actual REPL output:** `> polygamma(1,2)[exato] 1/6 * pi^2 - 1`, `> polygamma(1,3)[exato] 1/6 * pi^2 - 5/4`, `> polygamma(3,1)[exato] 1/15 * pi^4`, `> polygamma(3,1/2)[exato] pi^4`, `> polygamma(5,1)[exato] 8/63 * pi^6`, while the even orders `polygamma(2,1)`, `polygamma(4,1)` and `polygamma(6,1)` stay inert.
- **Severity:** wrong-claim
- **Proposed fix:** Replace the sentence with the observed pattern: odd orders at integers/half-integers evaluate in closed form; even orders $>0$ stay inert.

### F-10-06 — `numv(floor(pi))` error bound is wrong

- **Chapter / section / line:** Ch. 10, §10.15.2, lines 1478–1482.
- **Claim:** `erro_acotado:max=4.4e-16` for `numv(floor(pi))`.
- **Actual REPL output:** `> numv(floor(pi))[aproximado] <machine-approximation> ~3.000000` with `erro_acotado:max=6.7e-16` (deterministic across repeated runs).
- **Severity:** wrong-output
- **Proposed fix:** Change `4.4e-16` to `6.7e-16` in the `numv(floor(pi))` block.

### F-10-07 — `gamma` integers stop at 20, and `numv` has an undocumented `numeric-fora-de-range` outcome

- **Chapter / section / line:** Ch. 10, §10.2, lines 343–345 ("the non-negative integers are all evaluated").
- **Claim:** all non-negative integers (and half-integers generally) are evaluated.
- **Actual REPL output:** `> gamma(20)[exato] 121645100408832000` but `> gamma(21)[exato] gamma(21)` (inert, as are 25 and 30); and `> numv(gamma(17))[aproximado] <numeric-fora-de-range>` — as does `numv(gamma(20))` even though `gamma(20)` itself evaluates exactly. The chapter never mentions `<numeric-fora-de-range>`.
- **Severity:** missing
- **Proposed fix:** Cap the claim at integers $\le 20$ and document `numv(gamma(n))` as `<numeric-fora-de-range>` from $n=17$.

### F-10-08 — Harmonic numbers stop evaluating at 20

- **Chapter / section / line:** Ch. 10, §10.7, lines 770–785.
- **Claim:** small integer harmonic values "come back sometimes as exact rationals and sometimes as the two-decimal bare display" (the largest shown is `harmonic(20)`).
- **Actual REPL output:** `> harmonic(20)[exato] 3.60` but `> harmonic(21)[exato] harmonic_number(21)` — inert for 21–31 — while `numv(harmonic(21))` still gives `~3.645359`.
- **Severity:** missing
- **Proposed fix:** State the exact/bare-display cutoff at $n \le 20$ (inert above, `numv` still works).

### F-10-09 — Non-positive zeta integers are not all "bare decimal"

- **Chapter / section / line:** Ch. 10, §10.5, lines 627–630.
- **Claim:** "the non-positive integers are evaluated in the bare decimal style of §10.1.4".
- **Actual REPL output:** `> zeta(0)[exato] -1/2`, `> zeta(-2)[exato] 0`, `> zeta(-4)[exato] 0`, `> zeta(-6)[exato] 0` (exact), while only the odd negative integers give bare decimals (`zeta(-1)` gives `-0.08`, `zeta(-7)` gives `0.00`).
- **Severity:** wrong-claim
- **Proposed fix:** Say even non-positive integers are exact ($-1/2$ or $0$); only odd negative integers use the two-decimal display.

### F-10-10 — Direct infinities of `si`, `ci`, `ei` evaluate exactly

- **Chapter / section / line:** Ch. 10, §10.11, lines 1105–1106.
- **Claim:** "Exact evaluation is almost entirely inert. `si(0)` is the one closed form captured."
- **Actual REPL output:** `> si(inf)[exato] 1/2 * pi`, `> si(-inf)[exato] -1/2 * pi`, `> ci(inf)[exato] 0`, `> ei(inf)[exato] +infinity`, `> ei(-inf)[exato] 0` (only `ci(-inf)` and `ci(0)`/`ei(0)` stay inert).
- **Severity:** missing
- **Proposed fix:** Add the five direct-infinity evaluations to §10.11 (and note `lim(ci(x),x,inf)` is still `ausente`).

### F-10-11 — `diff` and `intg` have more exact cases than §10.16 states

- **Chapter / section / line:** Ch. 10, §10.16.1, lines 1595–1602; §10.16.2, lines 1605–1606; §10.16.3, lines 1639–1640; Summary lines 1761–1763 ("`intg` is exact only for `erf`").
- **Claim:** exact derivatives are for `erf`, `erfi`, `si`, `ci`, `ei`, `W` and `zeta` (and "every other" function refuses); "`intg(erf(x), x)` has a verified closed form; the other special functions refuse".
- **Actual REPL output:** `> diff(Wm1(x),x)[exato] Wm1(x) * x^(-1) * (1 + Wm1(x))^(-1)`, `> diff(zeta_deriv(1,x),x)[exato] zeta_deriv(2,x)`; and `> intg(erfi(x),x)[exato] <closed> erfi(x) * x - exp(x^2) * pi^(-1/2) + C`, `> intg(W(x),x)[exato] <closed> x * W(x)^(-1) * (1 + W(x)^2 - W(x)) + C` (same shape for `Wm1`).
- **Severity:** wrong-claim
- **Proposed fix:** Add `Wm1` and iterated `zeta_deriv` to the derivative list and `erfi`, `W`, `Wm1` to the exact-integral list.

### F-10-12 — `fix` is Chapter 9, not Chapter 8

- **Chapter / section / line:** Ch. 10, §10.1.3, line 188; §10.14, lines 1380–1381.
- **Claim:** `fix` is "the differential-equation constant-fixer of Chapter 8" / "constants of a `dsolve` family (Chapter 8)".
- **Actual REPL output:** no binary output needed — `dsolve`/`fix` are Chapter 9 (`docs/book/09-odes.md`, §9.7); Chapter 8 is equations/solve.
- **Severity:** wrong-claim
- **Proposed fix:** Change both "Chapter 8" references for `fix` to "Chapter 9".

### F-10-13 — Three functions are each called "the most inert"

- **Chapter / section / line:** Ch. 10, §10.6 line 698 (`zeta_deriv`, "the most inert function"), §10.10 line 969 (`besselj`/`bessely`, "the most inert family"), §10.13 line 1309 (`hypergeometric_2f1`, "the most inert function").
- **Claim:** each of the three is uniquely the most inert in the chapter.
- **Actual REPL output:** all three are inert in exact mode (and, per F-10-03, `zeta_deriv` digitises in two-argument numeric form, unlike the other two).
- **Severity:** minor
- **Proposed fix:** Drop the superlative from two of the three sections (e.g. "one of the most inert").

### F-10-14 — `numv` of a large in-range binomial is `numeric-fora-de-range`, not a decimal

- **Chapter / section / line:** Ch. 10, §10.8, lines 1035–1041.
- **Claim:** "For an in-range call `numv` works, with the `<machine-approximation>` block" (shown for `binomial(10,3)`).
- **Actual REPL output:** `> numv(binomial(100,50))[aproximado] <machine-approximation> <numeric-fora-de-range>` with `erro_acotado:max=2.2e+13` — no `~` value — although exact `> binomial(100,50)[exato] 100891344545564193334812497256` evaluates.
- **Severity:** minor
- **Proposed fix:** Note that very large in-range `numv(binomial(...))` calls return `<numeric-fora-de-range>` instead of a decimal.

---

## Cross-chapter notes

- Both chapters quote the same stale revision `2d356634`, but with different catalogue counts (137 vs 138); the binary reports `77cba57d` / `139 funcs` (F-09-01, F-10-01).
- Chapter 9 prints capitalised `BesselJ`/`BesselY` as `dsolve` *output*; Chapter 10 correctly says the capitalised spellings are parse errors as *input*. This input/output asymmetry is real but neither chapter states it explicitly.
- No chapter is fully consistent. Chapter 9's main risks are the reversed `ode_series` order (F-09-04) and the undocumented `riccati`/`bessel` classes (F-09-05); Chapter 10's main risks are the `zeta_deriv` digitisation (F-10-03) and the incomplete `diff`/`intg` inventory (F-10-11).
