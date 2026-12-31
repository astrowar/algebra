# Audit of Chapters 5 and 6 against the real REPL binary

**Binary tested:** `./build/ui/smu_adapter` (banner: `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`).

**Method:** every transcript command in `docs/book/05-integration.md` (385 commands in 83 `text` blocks) and `docs/book/06-limits-series.md` (371 commands in 59 `text` blocks) was replayed with `printf '...' | timeout 10 ./build/ui/smu_adapter`, each transcript block in a fresh session (state only within a block, as the books' blocks are written). Prose-only claims and undocumented behaviours were then probed separately for `intg`, `lim`, `taylor`, `series`, `O(...)`, `n_integrate`, `numv`, `eval`, `simplify`, `diff`, `factor`, `eq`, `assume`, `precision`, and `format`.

**Verdict: neither chapter is fully consistent.** The great majority of transcript commands replay exactly as printed, but both chapters carry a stale banner, and targeted probes contradict several generalisations and omit several real behaviours. Findings are grouped by root cause where one behaviour is repeated; each finding gives chapter, section/line, claim, actual REPL output, severity, and a one-line proposed fix.

**Totals: 29 findings — 4 `wrong-output`, 9 `wrong-claim`, 11 `missing`, 5 `minor`.**

---

# Chapter 5 — `docs/book/05-integration.md`

## F1. Stale banner in both chapters (revision and function count)

- **Chapter / Section / line:** Chapter 5, opening (line 46) and §5.13 (line 1636); Chapter 6, opening (line 40).
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:** `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`.
- **Severity:** wrong-output
- **Proposed fix:** Replace every `rev 2d356634` / `137 funcs` banner with `rev 77cba57d` / `139 funcs`.

## F2. §5.2 shape template is not a literal transcript

- **Chapter / Section / line:** Chapter 5, §5.2 (line 158).
- **Claim:** A successful indefinite result has the fixed shape `> intg(f, x)[exato] <closed> <antiderivative> + C`, presented in a transcript block.
- **Actual REPL output:** `> intg(f, x)[exato] <closed> f * x + C` (`f` is treated as a symbol, not as a placeholder).
- **Severity:** minor
- **Proposed fix:** Mark the block as a schema (e.g. `intg(<integrand>, x)`) instead of a literal `> intg(f, x)` transcript.

## F3. §5.8.1: `intg(sin(u), u, 0, pi)` is closed `2`, not formal `si(pi)`

- **Chapter / Section / line:** Chapter 5, §5.8.1 (lines 1012–1017), contradicting §5.4 (line 905).
- **Claim:** Definite Si over `[0, pi]` is formal substitution again: `> intg(sin(u), u, 0, pi)[estado-desconhecido] <formal_substitution> si(pi)` with a `dominio_real_nao_provedo` conditions block.
- **Actual REPL output:** `> intg(sin(u), u, 0, pi)[exato] <closed> 2`; the formal `si(pi)` form is produced only by `> intg(sin(u)/u, u, 0, pi)[estado-desconhecido] <formal_substitution> si(pi)`.
- **Severity:** wrong-output
- **Proposed fix:** Change the §5.8.1 example to `intg(sin(u)/u, u, 0, pi)` (the `sin(u)` version is the closed `2` already given in §5.4).

## F4. §5.8.1: scaled Si/Ci do close when the denominator carries the same scale

- **Chapter / Section / line:** Chapter 5, §5.8.1 (lines 976–995).
- **Claim:** "Scaling the argument breaks the row completely — no scaled Si or Ci is produced" (examples only with a bare `x` denominator).
- **Actual REPL output:** `> intg(sin(2*x)/(2*x), x)[exato] <closed> 1/2 * si(2 * x) + C`, `> intg(cos(2*x)/(2*x), x)[exato] <closed> 1/2 * ci(2 * x) + C`, `> intg(sin(x/2)/(x/2), x)[exato] <closed> 2 * si(1/2 * x) + C`, `> intg(sin(exp(2*x)), x)[exato] <closed> 1/2 * si(exp(2 * x)) + C`; `sin(pi*x)/(pi*x)` still refuses.
- **Severity:** wrong-claim
- **Proposed fix:** Replace "no scaled Si or Ci" with "matched numeric scales `sin(k*x)/(k*x)` close; unmatched or symbolic (`pi`) scales refuse".

## F5. §5.8.3: the `erf`/`erfi` scaling rule is numeric vs symbolic, not "integer vs `pi`/`e`"

- **Chapter / Section / line:** Chapter 5, §5.8.3 (lines 1093–1118).
- **Claim:** "Scaling is selective — integer scalings close, `pi` and `e` scalings do not" and "There is no pattern a reader can safely extrapolate from `2` and `999` closing while `pi` and `e` refuse".
- **Actual REPL output:** `> intg(erf(3*x), x)`, `> intg(erf(1/2*x), x)`, `> intg(erf(-2*x), x)`, `> intg(erf(1.5*x), x)` and `> intg(erfi(3*x), x)` all close, while `> intg(erf(a*x), x)`, `> intg(erf(sqrt(2)*x), x)`, `> intg(erf(2*pi*x), x)` and `> intg(erf(pi/2*x), x)` refuse with `<no_verified_primitive>`.
- **Severity:** wrong-claim
- **Proposed fix:** State the observed rule as "numeric (rational/decimal) scalings close; symbolic scalings (`pi`, `e`, `a`, `sqrt(2)`) refuse".

## F6. §5.11: `derivative(f, list(1))` spacing

- **Chapter / Section / line:** Chapter 5, §5.11 (line 1508).
- **Claim:** `> diff(f(x), x)[exato] derivative(f, list(1))` (with a space after the comma).
- **Actual REPL output:** `> diff(f(x), x)[exato] derivative(f,list(1))`.
- **Severity:** minor
- **Proposed fix:** Remove the space: `derivative(f,list(1))`.

## F7. §5.9.1: `n_integrate` does not always answer in two decimal places

- **Chapter / Section / line:** Chapter 5, §5.9.1 (lines 1307–1309, 1350–1351).
- **Claim:** `n_integrate` "always answers in two decimal places" and supplies "a two-decimal number".
- **Actual REPL output:** `> n_integrate(x, x, 0, 2)[aproximado] <converged> 2` and `> n_integrate(1, x, 0, 1)[aproximado] <converged> 1` (no `.00`), while `> n_integrate(sin(x), x, 0, pi)[aproximado] <converged> 2.00`.
- **Severity:** wrong-claim
- **Proposed fix:** Qualify the claim: integer-valued results print without decimals (`2`, `1`); only non-integral results show two decimal places.

## F8. §5.9.1: `n_integrate` refusals go beyond symbolic/infinite bounds and poles

- **Chapter / Section / line:** Chapter 5, §5.9.1 (lines 1335–1348).
- **Claim:** Its limits are "symbolic bounds and infinite bounds are refused, and a pole inside the interval is an invalid argument".
- **Actual REPL output:** `> n_integrate(x^2, x, 1, 0)recusado: operacao nao suportada pelo motor <not-supported>`, `> n_integrate(x, x, 0, -1)recusado: operacao nao suportada pelo motor <not-supported>`, and `> n_integrate(x, x, 0, 2*pi)recusado: operacao nao suportada pelo motor <not-supported>` (whereas `n_integrate(x, x, 0, pi)` converges as `4.93` with `aviso:boundary-digitized`).
- **Severity:** missing
- **Proposed fix:** Add that reversed bounds, negative upper bounds, and `2*pi` (unlike `pi`) are also refused with `<not-supported>`.

## F9. §5.7.3: `<symbolic_bounds_not_rational>` rationale and "only bounds tag" are wrong

- **Chapter / Section / line:** Chapter 5, §5.7.3 (lines 914–922).
- **Claim:** The tag "is the only one in the chapter tied to the bounds", explained by the engine being unable "to establish that the interval avoids the pole at `0` (and at any other singularity)".
- **Actual REPL output:** `> intg(1/u, u, a, b)[estado-desconhecido] <formal_substitution> log(abs(b)) - log(abs(a))` and `> intg(1/(u-1), u, 0, x)[estado-desconhecido] <formal_substitution> log(abs(-1 + x)) - log(abs(-1))` (formal despite possible poles), while the pole-free `> intg(u^2, u, 0, u)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>` (see F10).
- **Severity:** wrong-claim
- **Proposed fix:** Drop the "only"/pole-avoidance explanation and describe the tag empirically (lower bound `0` with a symbolic upper bound for singular integrands, and bound equal to the dummy variable).

## F10. Bound equal to the integration variable is undocumented

- **Chapter / Section / line:** Chapter 5, §5.7.1 (lines 778–822) and §5.7.3.
- **Claim:** Symbolic bounds are "substituted as written" and the dummy "may differ from the bound symbols" (no statement that a bound must not be the dummy itself).
- **Actual REPL output:** `> intg(u^2, u, 0, u)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>`, likewise `> intg(exp(u), u, 0, u)`, `> intg(sin(u), u, 0, u)`, `> intg(log(u), u, 0, u)` — all refused, even though the same integrands with a different bound symbol (`x`) close or give formal substitution.
- **Severity:** missing
- **Proposed fix:** Add that a bound equal to the integration variable always refuses with `<symbolic_bounds_not_rational>`, so the dummy must differ from the bound symbols.

## F11. §5.12: refusals are not "one of three shapes"

- **Chapter / Section / line:** Chapter 5, §5.12 (lines 1526–1542), §5.7.2 (lines 868–888).
- **Claim:** The engine prints one of three shapes: `<no_verified_primitive>`, `ausente ... <divergent>`, or `<symbolic_bounds_not_rational>`.
- **Actual REPL output:** Untagged refusals `> intg(sin(x), x, 0, oo)recusado: operacao nao suportada pelo motor` and `> intg(1/sin(x), x, 0, 1)recusado: operacao nao suportada pelo motor`, plus `> intg(coth(x), x, 0, 1)recusado: operacao nao suportada pelo motor <closed_form_not_certified>` and `> intg(1/(x*x+a), x)recusado: operacao nao suportada pelo motor <quadratic_sign_undetermined>` (and the §5.9.1/§5.10 tags `<not-supported>`, `<invalid-argument>`, `<intg_range_shape_invalid>`, `<duplicate_range_variable>`, `<iter_range_inverted>`).
- **Severity:** wrong-claim
- **Proposed fix:** Replace "one of three shapes" with a list including untagged refusals and the additional tags above.

## F12. §5.4: definite versions do not always substitute into the indefinite form

- **Chapter / Section / line:** Chapter 5, §5.4 (lines 474–480).
- **Claim:** "Definite versions substitute the bounds into the same forms" (only `tan` is shown).
- **Actual REPL output:** `> intg(1/sin(x), x, 0, 1)recusado: operacao nao suportada pelo motor`, `> intg(1/tan(x), x, 0, 1)recusado: operacao nao suportada pelo motor`, `> intg(cot(x), x, 0, 1)recusado: operacao nao suportada pelo motor`, and `> intg(coth(x), x, 0, 1)recusado: operacao nao suportada pelo motor <closed_form_not_certified>` — although all four indefinite integrals close.
- **Severity:** wrong-claim
- **Proposed fix:** State that substitution works for `tan`/`1/cos` but the reciprocal/hyperbolic definite forms at `0` refuse (untagged, or `<closed_form_not_certified>` for `coth`).

## F13. `cot`/`sec`/`csc` aliases are undocumented, with a different conditions block

- **Chapter / Section / line:** Chapter 5, §5.4 (lines 443–473).
- **Claim:** Only the `1/tan`, `1/sin`, `1/cos` spellings are given for the reciprocal trigonometric functions.
- **Actual REPL output:** `> intg(cot(x), x)[exato] <closed> log(abs(sin(x))) + C` with only `nonzero(sin(x))`, `> intg(sec(x), x)` and `> intg(csc(x), x)` give the same primitives as `1/cos`/`1/sin` (unlike `1/tan`, whose block also lists `nonzero(cos(x))`).
- **Severity:** missing
- **Proposed fix:** Add `cot`/`sec`/`csc` rows and note that `cot` drops the `nonzero(cos(x))` condition present for `1/tan`.

## F14. Several closing rows are undocumented (scaled powers, products, inverse-trig, logs, Gaussians)

- **Chapter / Section / line:** Chapter 5, §5.4 (lines 395–517), §5.6 (lines 615–753), §5.8.3 (lines 1055–1120).
- **Claim:** The sections present their tables as the rows for the family (e.g. only `sin^2`/`cos^2`/`sin*cos`, only unscaled `arcsin`/`arctan`, only unshifted Gaussians).
- **Actual REPL output:** `> intg(sech(2*x), x)recusado: ... <no_verified_primitive>` (vs `sech(x)` closing), `> intg(sin(x)^4, x)[exato] <closed> -1/4 * sin(x)^3 * cos(x) - 3/8 * sin(x) * cos(x) + 3/8 * x + C`, `> intg(exp(x)*sin(x), x)[exato] <closed> sin(x) * exp(x) - 1/2 * exp(x) * cos(x) - 1/2 * sin(x) * exp(x) + C`, `> intg(arccos(x), x)[exato] <closed> arccos(x) * x - (1 - x^2)^(1/2) + C`, `> intg(arctan(2*x), x)[exato] <closed> arctan(2 * x) * x - 1/4 * log(1 + 4 * x^2) + C`, `> intg(log(1+x), x)[exato] <closed> log(1 + x) * x - x + log(abs(1 + x)) + C`, `> intg(exp(-x)/(1 + exp(-x)), x)[exato] <closed> -log(1 + exp(-x)) + C`, and `> intg(exp(-(x+1)^2), x)[exato] <closed> 1/2 * pi^(1/2) * erf(1 + x) + C` (while `exp(-a*x^2)` and `exp(-pi*x^2)` refuse).
- **Severity:** missing
- **Proposed fix:** Add rows for `sech(2*x)` refusing, odd/even trig powers, `exp(x)*sin/cos(x)`, `arccos` and scaled `arcsin`/`arctan`, `log(1+x)`, `exp(-x)/(1+exp(-x))`, and shifted/symbolic Gaussians.

## F15. Symbolic exponent `a` vs known constants `pi`/`e` in definite integrals

- **Chapter / Section / line:** Chapter 5, §5.3 (lines 277–393) and §5.7 (lines 754–877).
- **Claim:** `intg(x^pi, x, 0, 1)` is `<closed>` and the general power rule is presented uniformly (no distinction for a free-symbol exponent).
- **Actual REPL output:** `> intg(x^a, x, 0, 1)[estado-desconhecido] <formal_substitution> 1^(1 + a) * (1 + a)^(-1) - 0^(1 + a) * (1 + a)^(-1)` and `> intg(x^a, x, 1, 2)[estado-desconhecido] <formal_substitution> 2^(1 + a) * (1 + a)^(-1) - 1^(1 + a) * (1 + a)^(-1)`, whereas `> intg(x^pi, x, 0, 1)` and `> intg(x^e, x, 0, 1)` are `<closed>`.
- **Severity:** missing
- **Proposed fix:** Add that a free-symbol exponent (`a`) gives `<formal_substitution>` in definite integrals, while `pi`/`e` exponents give `<closed>`.

## F16. `intg` (and `taylor`) variable-position refusals are undocumented

- **Chapter / Section / line:** Chapter 5, §5.1 (lines 86–153); the `variable_expected_got_*` tags are documented only for `lim` in Chapter 6, §6.1.
- **Claim:** §5.1 discusses only arity for `intg`; §6.8 shows only two `taylor` variable errors (`pi`, `2`).
- **Actual REPL output:** `> intg(x^2, pi)recusado: entrada invalida para esta operacao <variable_expected_got_constant>`, `> intg(x^2, 2)recusado: ... <variable_expected_got_value>`, `> intg(x^2, sin(x))recusado: ... <variable_expected_got_function>`, `> intg(x^2, x+1)recusado: ... <variable_expected_got_operator>`; likewise `> taylor(exp(x), sin(x), 0, 3)recusado: ... <variable_expected_got_function>`.
- **Severity:** missing
- **Proposed fix:** Add the `variable_expected_got_constant/value/function/operator` refusals for the variable position of `intg` and `taylor`, as already done for `lim`.

## F17. §5.14 summary overstates special functions and definite outcomes

- **Chapter / Section / line:** Chapter 5, §5.14 (lines 1688–1707).
- **Claim:** "Special functions appear as antiderivatives, not as integrands" and definite integrals accept `oo`/`inf` "with three outcomes: `<closed>`, `ausente ... <divergent>`, or `recusado`".
- **Actual REPL output:** `> intg(erf(x), x)[exato] <closed> erf(x) * x + exp(-x^2) * pi^(-1/2) + C` and `> intg(W(x), x)[exato] <closed> ... + C` (special functions as integrands), and `> intg(log(u), u, 0, x)[estado-desconhecido] <formal_substitution> log(x) * x - x` (a fourth definite outcome, already in §5.7.3).
- **Severity:** wrong-claim
- **Proposed fix:** Rewrite the summary bullet as "special functions appear both as antiderivatives (`si`/`ci`/`erf`/`erfi`) and, for `erf`/`erfi`/`W`, as integrands" and add `<estado-desconhecido> <formal_substitution>` to the definite outcomes.

## F18. Range forms are not freely mixable; absent range variable gives formal substitution

- **Chapter / Section / line:** Chapter 5, §5.10 (lines 1380–1385).
- **Claim:** "Two forms are equivalent: the bracketed triple `[y, 0, x]` and the pair form `y, [0, x]`" (implying they can be mixed).
- **Actual REPL output:** `> intg(x*y, [x, 0, 1], y, [0, x])recusado: entrada invalida para esta operacao <intg_range_shape_invalid>` and `> intg(x*y, x, [0, 1], [y, 0, x])recusado: entrada invalida para esta operacao <intg_range_shape_invalid>` (only uniform triple or uniform pair forms work); also `> intg(x, [y, 0, 1])[estado-desconhecido] <formal_substitution> x` and `> intg(y, [x, 0, 1])[estado-desconhecido] <formal_substitution> y` when the integrand does not depend on the range variable.
- **Severity:** wrong-claim
- **Proposed fix:** State the two forms are equivalent only when used uniformly (mixing refuses), and add the absent-variable `<formal_substitution>` case.

---

# Chapter 6 — `docs/book/06-limits-series.md`

## F19. §6.1: `complex-infinity` is not the answer whenever one-sided values disagree in sign

- **Chapter / Section / line:** Chapter 6, §6.1 (lines 97–102), §6.3 (lines 395–445).
- **Claim:** "When the two one-sided values disagree in sign, the two-sided answer is `complex-infinity`".
- **Actual REPL output:** `> lim(exp(-1/x), x, 0, 0)ausente: o motor nao produziu resultado matematico <does-not-exist>` (one-sided `0` and `+infinity`), and `> lim(abs(x)/x, x, 0, 1)ausente: ... <unknown>` (finite one-sided values `1` and `-1`, both directions absent).
- **Severity:** wrong-claim
- **Proposed fix:** Restrict the sentence to both sides unbounded in opposite directions; finite disagreement and `0` vs `+infinity` give `ausente` (`<unknown>` / `<does-not-exist>`).

## F20. `lim` accepts `oo`/`-oo`, undocumented

- **Chapter / Section / line:** Chapter 6, §6.1 (lines 166–175) and §6.4 (lines 500–517).
- **Claim:** The point argument is illustrated with `inf`/`-inf` only (`inf` and `-inf` "are points like any other").
- **Actual REPL output:** `> lim(x, x, oo)[exato] <exists> +infinity`, `> lim(x, x, -oo)[exato] <exists> -infinity`, `> lim(1/x, x, oo)[exato] <exists> 0`, `> lim(x, x, oo, 1)[exato] <exists> +infinity`.
- **Severity:** missing
- **Proposed fix:** Add `oo`/`-oo` alongside `inf`/`-inf` for `lim` (as §5.7.2 already does for `intg`).

## F21. `lim` direction accepts evaluated/decimal-integer forms

- **Chapter / Section / line:** Chapter 6, §6.1 (lines 65–84).
- **Claim:** The fourth argument "takes exactly three values: `1`, `-1`, and `0`".
- **Actual REPL output:** `> lim(1/x, x, 0, 1.0)[exato] <exists> +infinity`, `> lim(x^2, x, 2, 1+0)[exato] <exists> 4`, `> lim(1/x, x, 0, 0.0)[exato] <exists> complex-infinity`, while `> lim(1/x, x, 0, 2.0)recusado: ... <limit_direction_invalid>`.
- **Severity:** minor
- **Proposed fix:** Note the direction is evaluated numerically, so `1.0`/`0.0`/`1+0` are accepted (non-integral values still refuse).

## F22. §6.2: `simplify` does not suggest `-1/6` for `(sin(x)-x)/x^3`

- **Chapter / Section / line:** Chapter 6, §6.2 (lines 311–315).
- **Claim:** The decimal `-0.17` is "not the exact `-1/6` that `simplify` and Taylor (§6.11) would suggest".
- **Actual REPL output:** `> simplify((sin(x)-x)/x^3)[exato] (sin(x) - x) * x^(-3)` (no `-1/6`); only `> taylor((sin(x)-x)/x^3, x, 0, 3)[exato] -1/6 + 1/120 * x^2 + O(x^3)` gives `-1/6`.
- **Severity:** minor
- **Proposed fix:** Credit only `taylor` (not `simplify`) with suggesting `-1/6`.

## F23. `taylor` order/centre accept integer-valued decimals and expressions

- **Chapter / Section / line:** Chapter 6, §6.7 (lines 795–822), §6.8.
- **Claim:** `n` is a positive integer; fractions/symbols/constants in the `n` position are refused.
- **Actual REPL output:** `> taylor(exp(x), x, 0, 3.0)[exato] 1 + x + 1/2 * x^2 + O(x^3)`, `> taylor(sin(x), x, 0, 1+1)[exato] x + O(x^2)`, `> taylor(exp(x), x, 1.0, 3)[exato] e + e * (-1 + x) + 1/2 * e * (-1 + x)^2 + O((-1 + x)^3)` (non-integral `2.5` still refuses).
- **Severity:** missing
- **Proposed fix:** Add that integer-valued decimals (`3.0`) and evaluated expressions (`1+1`), and decimal centres (`1.0`), are accepted; only non-integral values refuse.

## F24. The `taylor` order cap of 64 is not specific to `exp`

- **Chapter / Section / line:** Chapter 6, §6.7 (lines 929–934).
- **Claim:** "`taylor(exp(x), x, 0, 64)` works; `taylor(exp(x), x, 0, 65)` is `ausente`" (presented only for `exp`).
- **Actual REPL output:** `> taylor(sin(x), x, 0, 65)ausente: o motor nao produziu resultado matematico`, `> taylor(1/(1-x), x, 0, 65)ausente: o motor nao produziu resultado matematico`, `> taylor(x^2, x, 0, 65)ausente: o motor nao produziu resultado matematico` (all work at order 64).
- **Severity:** missing
- **Proposed fix:** State the 64/65 boundary appears function-independent, not an `exp`-only limit.

## F25. `O(...)`/`taylor` carriers beyond `diff` are undocumented

- **Chapter / Section / line:** Chapter 6, §6.10 (lines 1245–1254) and §6.11.
- **Claim:** After `intg`/`numv` refusals, "The one other command that accepts a `taylor` result is `diff`".
- **Actual REPL output:** `> lim(taylor(exp(x), x, 0, 3), x, 0)[exato] <exists> 1 + O(0)`, `> factor(taylor(exp(x), x, 0, 3))[exato] 1/2 * (x^2 + 2 * x + 2 * O(x^3) + 2)`, `> eq(taylor(exp(x), x, 0, 3), taylor(exp(x), x, 0, 3))[exato] <decidido> verdadeiro`, while `> taylor(taylor(exp(x), x, 0, 3), x, 0, 3)ausente: o motor nao produziu resultado matematico` and `> diff(taylor(exp(x), x, 0, 4), x, 4)recusado: ... <series_differentiate_absent>`.
- **Severity:** missing
- **Proposed fix:** Add that `lim`, `factor`, and `eq` also carry a `taylor` result, `taylor` of a `taylor` refuses, and `diff` refuses when the differentiation order reaches the series order.

## F26. §6.11: spurious `[` before `recusado:` for `D(taylor(...))`

- **Chapter / Section / line:** Chapter 6, §6.11 (line 1343).
- **Claim:** `> D(taylor(exp(x), x, 0, 4), x)[recusado: entrada invalida para esta operacao <differentiate_absent>`.
- **Actual REPL output:** `> D(taylor(exp(x), x, 0, 4), x)recusado: entrada invalida para esta operacao <differentiate_absent>` (no leading `[`).
- **Severity:** wrong-output
- **Proposed fix:** Remove the `[` before `recusado:` on this line.

## F27. §6.12: second `assume` listing omits the accumulated first assumption

- **Chapter / Section / line:** Chapter 6, §6.12 (lines 1495–1517).
- **Claim:** In one session, after `assume a > 0`, the later `> assume x > 0` lists only `hipoteses:\n  x > 0`.
- **Actual REPL output:** `> assume x > 0hipoteses:\n  a > 0\n  x > 0` (assumptions accumulate; `assume` lists all recorded so far, as stated in §6.12 itself).
- **Severity:** wrong-output
- **Proposed fix:** Add the `a > 0` line to the second listing, or split the block into two fresh sessions.

## F28. `taylor(x^(1/2), x, 0, n)` returning bare `O(x^n)` cannot be read as a big-O bound

- **Chapter / Section / line:** Chapter 6, §6.9 (lines 1105–1122) and §6.10 (lines 1180–1195).
- **Claim:** `taylor(x^(1/2), x, 0, 3)` returns the bare remainder `O(x^3)` and §6.10 defines the remainder as containing everything of degree `n` and above.
- **Actual REPL output:** `> taylor(x^(1/2), x, 0, 3)[exato] O(x^3)` and `> taylor(x^(1/2), x, 0, 2)[exato] O(x^2)` — but `x^(1/2)` has degree `1/2 < n` and is not `O(x^n)`; the printed `O` is a degenerate engine answer, not a valid bound.
- **Severity:** minor
- **Proposed fix:** Flag `x^(1/2)` (like `1/x` in §6.9) as an exception to the §6.10 degree reading, not as a genuine `O(x^n)` remainder.

## F29. `lim` embeds under `diff`/`simplify`, undocumented

- **Chapter / Section / line:** Chapter 6, §6.1 (lines 185–213).
- **Claim:** `lim` can sit on the right of an operator, inside `eval`, inside another `lim`, or after `;` (no mention of `diff`/`simplify`).
- **Actual REPL output:** `> diff(lim(sin(x)/x, x, 0), x)[exato] 0` and `> simplify(lim(sin(x)/x, x, 0))[exato] 1`.
- **Severity:** missing
- **Proposed fix:** Add `diff(lim(...), x)` and `simplify(lim(...))` to the embedding examples in §6.1.

---

*End of audit. No chapter or source file was modified; this file is the only output.*
