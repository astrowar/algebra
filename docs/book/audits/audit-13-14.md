# Audit — Chapters 13 and 14 against the real REPL binary

Method: every fenced REPL transcript in `docs/book/13-complex.md` and
`docs/book/14-logic-inequalities.md` was re-run block by block (138 blocks,
726 entries) with the existing binary
(`printf '...' | timeout 10 ./build/ui/smu_adapter`), each block in a fresh
session; nothing was built and no chapter or source file was edited. Prose
claims not present in a transcript, and the behaviours listed in the audit
brief (`I`, `conj`, `abs_c`, complex arithmetic and `==`, `assume`, `solve`
of inequalities, `analyze_rational`, `recurrence`), were probed separately
with fresh sessions.

Result: **neither chapter is fully consistent.** Most transcripts reproduce
verbatim, but the findings below are wrong outputs, wrong claims, internal
inconsistencies, and undocumented behaviours confirmed against the binary.

Severity key: `wrong-output` = a verbatim output differs from the binary;
`wrong-claim` = prose contradicted by the binary; `missing` = a behaviour of
the binary is not documented; `minor` = overbroad or incomplete, but not a
central error.

---

## Chapter 13 — Complex Numbers

### F13-01 — Banner revision and function count are stale

- **Chapter / section / line:** 13, intro banner, line 26.
- **Claim:** `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:** `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output.
- **Proposed fix:** Update the banner to `rev 77cba57d` and `139 funcs`.

### F13-02 — `:help` constants line presented as a one-line transcript

- **Chapter / section / line:** 13, intro, lines 36–38.
- **Claim:** the `:help` text is shown as a single line `> :helpconstantes: pi e i (simbolos; o motor decide valores)`, as if that were the whole response.
- **Actual REPL output:** `:help` prints a multi-line family listing (algebraica, calculo, equacoes, ..., `constantes: pi e i (simbolos; o motor decide valores)`, sessao, ...); typing the quoted line literally gives `erro[sintaxe] coluna 1: unknown session command 'helpconstantes:' (try :help)`.
- **Severity:** minor.
- **Proposed fix:** Label the block as an excerpt of the `:help` listing, or replace it with the full `:help` transcript.

### F13-03 — Negative powers of `I` and `1/I` are undocumented

- **Chapter / section / line:** 13, §13.1.1, lines 57–112.
- **Claim:** `I` is documented only through non-negative powers `I^0`–`I^10` and `I*I`; no negative-power or reciprocal form is shown.
- **Actual REPL output:** `> I^-1[exato] I^(-1)`; `> I^-2[exato] -1`; `> I^-3[exato] I`; `> 1/I[exato] -I`; `> numv(I^-1)[exato] -I` with `metodo:trajetoria_exata_qi`.
- **Severity:** missing.
- **Proposed fix:** Add `I^-1`, `I^-2`, `I^-3`, `1/I`, and `numv(I^-1)` to §13.1.1, noting that `I^-1` stays unreduced as `I^(-1)` bare but `numv` reduces it.

### F13-04 — "`conj` looks at the expression it is given, not at the value" is overbroad

- **Chapter / section / line:** 13, §13.3.2, lines 515–520.
- **Claim:** `conj` is refused for `sqrt(-1)`/`sqrt(4)+I` because "`conj` looks at the expression it is given, not at the value it would reduce to."
- **Actual REPL output:** `> conj(I*I)[exato] -1`; `> conj((1+I)^2)[exato] 0-2I`; `> conj(simplify(sqrt(-1)))[exato] -I` — but `> conj(sqrt(-1))recusado: ... <conjugate_out_of_scope>` and `> conj(expand(sqrt(-1)))recusado: ... <conjugate_out_of_scope>`.
- **Severity:** wrong-claim.
- **Proposed fix:** Restrict the claim to unevaluated `sqrt` calls: arithmetic in `I` reduces before `conj`, but `conj` does not evaluate `sqrt` (use `simplify` first).

### F13-05 — `abs_c` vs `conj` contrast for `I^2` and `2^2*I` is undocumented

- **Chapter / section / line:** 13, §13.4.1, lines 553–623, and §13.4.2, lines 624–670.
- **Claim:** `abs_c` accepts `I*I` (reduces to `-1`) while powers are refused; `conj` is presented as accepting the corresponding powers.
- **Actual REPL output:** `> abs_c(I*I)[exato] 1` but `> abs_c(I^2)recusado: ... <complex_abs_out_of_scope>`; `> abs_c(2^2*I)recusado: ... <complex_abs_out_of_scope>` but `> conj(2^2*I)[exato] 0-4I` and `> conj(I^2)[exato] -1`.
- **Severity:** missing.
- **Proposed fix:** Add `abs_c(I^2)`, `abs_c(2^2*I)` (refused) next to `conj(I^2)`, `conj(2^2*I)` (work) to §13.4.1/§13.4.2.

### F13-06 — General complex `sqrt` returns a `pow` constructor form; clean cases are missing

- **Chapter / section / line:** 13, §13.5, lines 825–850.
- **Claim:** "Square roots of genuinely complex arguments do collapse, in the principal branch," shown only for `sqrt(±I)`, `sqrt(±2*I)`, `sqrt(4*I)`.
- **Actual REPL output:** `> sqrt(1+I)[exato] pow(mul(add(pow(2,1/2),1),1/2),1/2)+pow(mul(add(pow(2,1/2),-1),1/2),1/2)I`; but `> sqrt(3+4*I)[exato] 2+1I` and `> sqrt(-3-4*I)[exato] 1-2I`.
- **Severity:** missing.
- **Proposed fix:** Add `sqrt(3+4*I)`, `sqrt(-3-4*I)` (clean) and `sqrt(1+I)` (constructor `pow` form) to §13.5, qualifying "collapse" by argument shape.

### F13-07 — `solve(exp(x) == ...)` scope is misstated: `== 2` works, `exp(I*x) == 1` is mislabelled

- **Chapter / section / line:** 13, §13.7, lines 976–1103 (exponential-equation block and surrounding prose).
- **Claim:** `solve(exp(x)==1,x)` is the handled exponential case and `solve(exp(x)==-1,x)` is refused `<transcendental_unsolved>` because "the engine has no verified rule for that exponential equation."
- **Actual REPL output:** `> solve(exp(x)==2,x)[exato] <complete> x=2 * I * pi * k + log(2)` with `condicoes: integer(k)`; `> solve(exp(x)==I,x)recusado: ... <transcendental_unsolved>`; `> solve(exp(I*x)==1,x)[estado-desconhecido] <unknown> x=0` (only `x=0`, not the full periodic family).
- **Severity:** wrong-claim.
- **Proposed fix:** Add `solve(exp(x)==2,x)` as working, `solve(exp(x)==I,x)` as refused, and flag `solve(exp(I*x)==1,x)` as returning only `x=0` under `<unknown>`.

### F13-08 — `roots` returns decimal approximations for real irrational roots; `(mult:3)` is undocumented

- **Chapter / section / line:** 13, §13.8, lines 1104–1225.
- **Claim:** `roots` is shown only with exact values, partial `1`/`±1`, or `ausente:`; the `[aproximado]` warning is tied to the complex polynomial `x^2+x+9*I`.
- **Actual REPL output:** `> roots(x^2-2,x)[aproximado] <converged> resultados: 1) -1.41 2) 1.41` with `completude:completa`; `> roots(x^4-4,x)[aproximado] <converged> ... 1) -1.41 2) 1.41` with `completude:parcial`; `> roots((x-1)^3,x)[exato] <converged> 1 (mult:3)`.
- **Severity:** missing.
- **Proposed fix:** Add `roots(x^2-2,x)` (decimal, `completa`) and `roots((x-1)^3,x)` (`mult:3`) to §13.8.

### F13-09 — `numv(abs_c(...))` differs from `numv(abs(...))` and is undocumented

- **Chapter / section / line:** 13, §13.4.3, lines 671–755.
- **Claim:** numerical evaluation of the modulus is shown only as `numv(abs(1+I))` / `numv(abs(3+4*I))` with `metodo:abs_complexo`.
- **Actual REPL output:** `> numv(abs_c(1+I))[aproximado] ~1.414214` (no `<machine-approximation>` tag, no `condicoes:` block); `> numv(abs_c(3+4*I))[aproximado] <machine-approximation> ~5.000000` with `metodo:folha_exata`, not `abs_complexo`.
- **Severity:** missing.
- **Proposed fix:** Add `numv(abs_c(1+I))` and `numv(abs_c(3+4*I))` to §13.4.3, noting the missing tag/`condicoes:` and the `folha_exata` method.

### F13-10 — `eval` cannot be nested; the chapter presents it as an ordinary function

- **Chapter / section / line:** 13, §13.1.1, §13.3.1, §13.4.3 (all `eval(...)` examples are top-level whole lines).
- **Claim:** `eval` is used throughout as a composable wrapper (`eval(I*I)`, `eval(conj(3+4*I))`, `eval(abs(3+4*I))`).
- **Actual REPL output:** `> eval(eval(1+1))recusado: entrada invalida para esta operacao`; `> conj(eval(3+4*I))erro[nome-desconhecido] coluna 6: unknown function name`; `> simplify(eval(I*I))recusado: entrada invalida para esta operacao`.
- **Severity:** missing.
- **Proposed fix:** Add a note that `eval` is a top-level-only command and refuses nesting inside `eval`, `conj`, `simplify`, `abs`, `numv`, etc.

### F13-11 — `numv` digit cap is generalised too strongly from one angle

- **Chapter / section / line:** 13, §13.6, lines 970–974.
- **Claim:** "Asking for more digits does not buy more accuracy here: `numv(exp(2*pi*I/3),30)` still reports `efetiva=14`. The machine ceiling is a property of the method, not of the request."
- **Actual REPL output:** `> numv(exp(2*pi*I/3),6)` reports `precisao:solicitada=6;fonte:explicita;efetiva=6` and `numv(exp(2*pi*I/3),10)` reports `efetiva=10` (only requests above the cap stay at `efetiva=14`).
- **Severity:** minor.
- **Proposed fix:** Scope the sentence to requests above the per-expression cap: smaller explicit requests are honoured, larger ones are capped.

---

## Chapter 14 — Logic, Relations, Assumptions, and Inequalities

### F14-01 — Banner revision and function count are stale

- **Chapter / section / line:** 14, intro banner, line 57.
- **Claim:** `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:** `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output.
- **Proposed fix:** Update the banner to `rev 77cba57d` and `139 funcs`.

### F14-02 — `==` is called left-associative, but the output shows right-nesting

- **Chapter / section / line:** 14, §14.1.3, lines 292–296.
- **Claim:** "`==` is left-associative in the parser, so `x == x == x` parses as `x == (x == x)`."
- **Actual REPL output:** `> x == x == x[exato] ==(x,==(x,x))` — the inner `==` is the second one, i.e. right-nested, not `(x == x) == x`.
- **Severity:** wrong-claim.
- **Proposed fix:** Change "left-associative" to "right-nested" (or "parsed as `x == (x == x)`").

### F14-03 — `assume y > 0` listing omits the earlier `x > 0` hypothesis

- **Chapter / section / line:** 14, §14.4.2, lines 750–775.
- **Claim:** after `assume x > 0`, `x = 3`, `:vars`, the line `assume y > 0` prints `hipoteses:` with only `y > 0`.
- **Actual REPL output:** `> assume y > 0hipoteses: x > 0 / y > 0` (both hypotheses, in order given).
- **Severity:** wrong-output.
- **Proposed fix:** Show both `x > 0` and `y > 0` under the `assume y > 0` listing in §14.4.2.

### F14-04 — `x < 0` block runs after `x > 0` without a reset: listing and `intg` answer differ

- **Chapter / section / line:** 14, §14.5.2, lines 1007–1028.
- **Claim:** `assume x < 0` prints `hipoteses:` with only `x < 0`, and `intg(1/x,x)` becomes `log(-x) + C`.
- **Actual REPL output:** `> assume x < 0hipoteses: x > 0 / x < 0`, then `> intg(1/x,x)[exato] <closed> log(x) + C` (the retained `x > 0` wins; a fresh `assume x < 0` alone does give `log(-x) + C`).
- **Severity:** wrong-output.
- **Proposed fix:** Insert `assume clear` before `assume x < 0` in §14.5.2, or mark the `x < 0` case as a fresh session.

### F14-05 — `diff` block's `assume x > 0` listing omits the earlier `a > 0` hypothesis

- **Chapter / section / line:** 14, §14.5.2, lines 1104–1120.
- **Claim:** after `assume a > 0`, the line `assume x > 0` prints `hipoteses:` with only `x > 0`.
- **Actual REPL output:** `> assume x > 0hipoteses: a > 0 / x > 0` (the `diff` answers themselves are unchanged, as claimed).
- **Severity:** wrong-output.
- **Proposed fix:** Show both `a > 0` and `x > 0` under the `assume x > 0` listing in §14.5.2.

### F14-06 — `:vars` prints `_` with parentheses around the stored `solve` call

- **Chapter / section / line:** 14, §14.6.4, lines 1449–1457.
- **Claim:** `:vars` shows `_ = solve(x^2-4>0,x)`.
- **Actual REPL output:** `> :varsbindings de sessao: q = solve(x^2-4>0,x) / _ = (solve(x^2-4>0,x))`.
- **Severity:** wrong-output.
- **Proposed fix:** Change the `_` line in §14.6.4 to `_ = (solve(x^2-4>0,x))`.

### F14-07 — `refine` does generalise into compound expressions

- **Chapter / section / line:** 14, §14.5.1, lines 914–945.
- **Claim:** `refine` "fires for exactly three shapes" and "does not generalise to compound arguments."
- **Actual REPL output:** under `assume x > 0`: `> refine(abs(x)+1)[exato] x + 1`; `> refine(sqrt(x^2)+1)[exato] x + 1`; `> refine(abs(x)^2)[exato] x^2`; `> refine(2*abs(x))[exato] 2 * x` (the bare-name restriction applies inside `abs`/`sqrt`/`exp(log(...))`, but surrounding expressions are traversed).
- **Severity:** wrong-claim.
- **Proposed fix:** Rewrite §14.5.1 to say the argument inside `abs`/`sqrt`/`exp(log(...))` must be the hypothesised bare name, while `refine` rewrites such subterms inside larger expressions.

### F14-08 — A list with several inequalities plus an equation is not refused

- **Chapter / section / line:** 14, §14.6.3, lines 1383–1432.
- **Claim:** "A list of *only* inequalities is refused, as is any list with two inequalities," and equation-plus-inequality is "the one system form that works."
- **Actual REPL output:** `> solve([x^2-4==0, x>0, x<5],x)[exato] <complete> x=2`; `> solve([x>0],x)[exato] <complete> list((x > 0))` with the usual `condicoes:` block; `> solve([x^2-4==0, x>0, x<1],x)[exato] <complete> sem solucoes (conjunto vazio provado)`.
- **Severity:** wrong-claim.
- **Proposed fix:** Qualify §14.6.3: only-inequality lists of length ≥ 2 are refused, but one inequality, or an equation plus any number of inequalities on the variable, is accepted.

### F14-09 — Equation-plus-inequality filtering is limited to degree ≤ 2 with real roots

- **Chapter / section / line:** 14, §14.6.3, lines 1385–1410.
- **Claim:** "the equation gives candidate values, the inequality keeps the ones that satisfy it" (presented as a general filtering form).
- **Actual REPL output:** `> solve([x^3-1==0, x>0],x)recusado: operacao nao suportada pelo motor` (untagged); `> solve([x^2+1==0, x>0],x)recusado: operacao nao suportada pelo motor` (untagged); `> solve([x^2-2==0, x>0],x)[exato] <complete> x=2^(1/2)`.
- **Severity:** wrong-claim.
- **Proposed fix:** Add a §14.6.3 note that filtering works for linear/quadratic equations with real roots and refuses higher-degree or complex-root equations without a tag.

### F14-10 — An even-order pole need not have both one-sided limits `+infinity`

- **Chapter / section / line:** 14, §14.7.1, lines 1556–1559.
- **Claim:** "A pole of order `2` has both one-sided limits `+infinity`."
- **Actual REPL output:** `> analyze_rational((x^2-1)/x^2,x)[exato] list(list(pole,0,2,-infinity,-infinity),list(horizontal_asymptote,1))`.
- **Severity:** wrong-claim.
- **Proposed fix:** Change the sentence to "an even-order pole has the same sign on both sides (`+infinity,+infinity` or `-infinity,-infinity`)".

### F14-11 — Slant asymptotes are not always printed in constructor form

- **Chapter / section / line:** 14, §14.7.2, lines 1592–1599.
- **Claim:** a `slant_asymptote` is "printed in unexpanded constructor form" and "The engine does not print the slant line in infix form."
- **Actual REPL output:** `> analyze_rational((x^3-3*x^2+2*x)/(x^2+1),x)[exato] list(list(slant_asymptote,-3 + x),list(crosses_asymptote,list(-3)))` (infix `-3 + x`, unlike the `add(1,x)`/`mul(1/2,x)` linear-denominator examples).
- **Severity:** wrong-claim.
- **Proposed fix:** Qualify §14.7.2: linear denominators give `add`/`mul` constructor forms, quadratic denominators give infix forms such as `-3 + x`.

### F14-12 — `analyze_rational` silently drops a pole when numerator and denominator share a factor with higher denominator multiplicity

- **Chapter / section / line:** 14, §14.7.1–§14.7.2, lines 1517–1638.
- **Claim:** `analyze_rational` returns "a `list` of entries, one per feature" (holes, poles, then asymptote), with holes/poles surveyed completely.
- **Actual REPL output:** `> analyze_rational((x^2-1)/(x-1)^2,x)[exato] list(list(horizontal_asymptote,1))` — no pole at `x=1` (the reduced function is `(x+1)/(x-1)`), whereas `> classify_continuity_at((x^2-1)/(x-1)^2,x,1)[exato] infinite`.
- **Severity:** missing.
- **Proposed fix:** Add a §14.7 warning that a shared factor whose denominator multiplicity exceeds the numerator's drops the pole (and any hole) from the `analyze_rational` output.

### F14-13 — `recurrence([1,1],[1,1])` second term has the wrong base

- **Chapter / section / line:** 14, §14.8.1, line 1755.
- **Claim:** the second term is `(1/2 - 1/10 * 5^(1/2)) * (1/2 - 1/10 * 5^(1/2))^n` (coefficient repeated as the base).
- **Actual REPL output:** `> recurrence([1,1],[1,1])[exato] (1/2 + 1/10 * 5^(1/2)) * (1/2 + 1/2 * 5^(1/2))^n + (1/2 - 1/10 * 5^(1/2)) * (1/2 - 1/2 * 5^(1/2))^n` (the second base is the root `1/2 - 1/2 * 5^(1/2)`).
- **Severity:** wrong-output.
- **Proposed fix:** Change the second factor in §14.8.1 to `(1/2 - 1/2 * 5^(1/2))^n`.

### F14-14 — Second-order forcing is not refused in general

- **Chapter / section / line:** 14, §14.8.2, lines 1812–1821.
- **Claim:** "Forcing a second-order recurrence is refused with `<characteristic_roots_incomplete>` in the probes, even when the homogeneous part alone would be fine."
- **Actual REPL output:** `> recurrence([1,6],[1,8],[1,1])[exato] -14/15 * (-2)^n + 21/10 * 3^n - 1/6`; `> recurrence([1,6],[1,8],[1,2])[exato] -4/5 * (-2)^n + 14/5 * 3^n - 2^n`; but `> recurrence([1,1],[0,1],[1,1])recusado: ... <characteristic_roots_incomplete>`.
- **Severity:** wrong-claim.
- **Proposed fix:** Scope §14.8.2: second-order forcing works for rational-root cases such as `[1,6]` and is refused for irrational-root cases such as `[1,1]`.

### F14-15 — `recurrence` does not require integer coefficients or integer initial values

- **Chapter / section / line:** 14, §14.8.3, lines 1855–1862.
- **Claim:** "the initial values must be integers in the probes ... Order three and fractional coefficients are refused ... the engine solves first- and second-order recurrences with integer coefficients and integer initials."
- **Actual REPL output:** `> recurrence([2],[0.5])[exato] 1/2 * 2^n` and `> recurrence([1,6],[0.5,8])[exato] -13/10 * (-2)^n + 9/5 * 3^n` (decimal initials work), but `> recurrence([2],[1/2])recusado: ... <non_rational_initial_value>`; `> recurrence([1/2,1],[0,1])[exato] 4/17 * (17/4)^(1/2) * (1/4 + 1/2 * (17/4)^(1/2))^n - ...` (fractional `c1` works second-order).
- **Severity:** wrong-claim.
- **Proposed fix:** Rewrite §14.8.3: decimal initial values are accepted while fraction-syntax initials (`1/2`, `3/2`) are refused, and fractional first coefficients work in second order but first-order fractional coefficients are refused.

### F14-16 — Complex roots of modulus ≠ 1 use an `arccos` form, not `cos`/`sin` of a rational multiple of `pi`

- **Chapter / section / line:** 14, §14.8.1, lines 1778–1781.
- **Claim:** "the engine chooses the representation by the roots: rational roots as powers, irrational roots as radical powers, complex roots of modulus `1` as `cos`/`sin` in `n`."
- **Actual REPL output:** `> recurrence([1,-2],[0,1])[exato] 2/7 * 7^(1/2) * (2^(1/2))^n * sin(n * arccos(2^(-3/2)))`; `> recurrence([2,-2],[0,1])[exato] (2^(1/2))^n * sin(n * arccos(2^(-1/2)))`.
- **Severity:** missing.
- **Proposed fix:** Add an `arccos` example (`recurrence([1,-2],[0,1])`) to §14.8.1 for complex roots of modulus ≠ 1.

### F14-17 — The "`falso` = nonzero constant difference" pattern does not extend to complex constants

- **Chapter / section / line:** 14, §14.2.2, lines 410–427.
- **Claim:** "Every `falso` in the captures ... differ by a *nonzero constant*" and the practical rule is that a bare relation means the difference is not a constant the engine folds in one step.
- **Actual REPL output:** `> eq(I,-I)[exato] I==-I`; `> eq(1+I,1-I)[exato] 1 + I==1 - I`; `> eq(2*I,4*I)[exato] 2 * I==4 * I` (all mathematically false, all undecided — the constant difference is complex), whereas `> eq(I*I,-1)[exato] <decidido> verdadeiro`.
- **Severity:** wrong-claim.
- **Proposed fix:** Add a §14.2.2 note that `eq` decides `falso` only for real-constant differences and returns the bare relation for distinct Gaussian rationals.

### F14-18 — `assume a < 0` partially unlocks `intg(1/(x^2±a), x)`; the chapter covers only `a > 0`

- **Chapter / section / line:** 14, §14.5.2, lines 1055–1075.
- **Claim:** the quadratic-denominator `intg` refusal is unlocked by `a > 0` for both `x^2 + a` and `x^2 - a`; no `a < 0` case is shown.
- **Actual REPL output:** under `assume a < 0`: `> intg(1/(x*x+a),x)[exato] <closed> 1/2 * (-a)^(-1/2) * (log(abs(x - (-a)^(1/2))) - log(abs(x + (-a)^(1/2)))) + C`, but `> intg(1/(x^2-a),x)recusado: operacao nao suportada pelo motor <negative_parameter_branch>`.
- **Severity:** missing.
- **Proposed fix:** Add an `assume a < 0` example to §14.5.2: `x^2 + a` unlocks (log form), `x^2 - a` is refused `<negative_parameter_branch>`.

### F14-19 — `assume` right-hand side accepts decimals but rejects fraction syntax

- **Chapter / section / line:** 14, §14.4.1, lines 685–720.
- **Claim:** "`<term>` is a number or a single name" (accepted examples: `-1`, `y`, `2`).
- **Actual REPL output:** `> assume x > 2.5hipoteses: x > 2.5` and `> assume x != 0.5hipoteses: x != 0.5`, but `> assume x > 1/2erro[sintaxe] coluna 8: right-hand side must be a number or a name (arithmetic is not part of this slice)`.
- **Severity:** missing.
- **Proposed fix:** Add to §14.4.1 that a decimal literal (`2.5`) is accepted as a number but a fraction expression (`1/2`) is rejected.

### F14-20 — The `-1/2` → `-2^(-1)` spelling depends on the input form

- **Chapter / section / line:** 14, §14.6.2, lines 1368–1382.
- **Claim:** "a bound of `-1/2` comes out as `-2^(-1)`" (stated as a general printing oddity of `solve`).
- **Actual REPL output:** `> solve(x>=-1/2,x)` gives `list((x >= -2^(-1)))`, but `> solve(2*x>=-1,x)` gives `list((x >= -1/2))` and `> solve(x>=-3/2,x)` gives `list((x >= -3 * 2^(-1)))`.
- **Severity:** minor.
- **Proposed fix:** Qualify the §14.6.2 note to the literal input `x >= -1/2` (other forms print `-1/2` or `-3 * 2^(-1)`).

### F14-21 — `solve(x*y>0, x)` has a distinct refusal tag that is undocumented

- **Chapter / section / line:** 14, §14.6.4, lines 1434–1513.
- **Claim:** the multivariate refusal shown is `solve(x*y>0,[x,y])` → `<solve_needs_single_variable>`; no single-variable product case is shown.
- **Actual REPL output:** `> solve(x*y>0,x)recusado: operacao nao suportada pelo motor <sample_sign_not_decidable>`.
- **Severity:** missing.
- **Proposed fix:** Add `solve(x*y>0,x)` → `<sample_sign_not_decidable>` to the §14.6.4 refusal list.

### F14-22 — Wrong cross-reference for "an `assume` survives `:clear`"

- **Chapter / section / line:** 14, §14.1.2, line 260.
- **Claim:** "A binding does not survive `:clear`, but an `assume` does (§14.4.3)."
- **Actual REPL output:** (no REPL output — textual error) the survival example is in §14.4.2 (`assume x > 0` / `clear` / `assume` still lists `x > 0`); §14.4.3 is "What `assume` records is a relation, not a value".
- **Severity:** minor.
- **Proposed fix:** Change the cross-reference in §14.1.2 from §14.4.3 to §14.4.2.

---

## Summary of counts

- Chapter 13: 11 findings (1 wrong-output, 2 wrong-claim, 6 missing, 2 minor).
- Chapter 14: 22 findings (6 wrong-output, 9 wrong-claim, 5 missing, 2 minor).
- Total: 33 findings (7 wrong-output, 11 wrong-claim, 11 missing, 4 minor).

Neither chapter is fully consistent with the current binary; Chapter 13's main
issues are the stale banner, the `conj`/`abs_c` reduction boundary, and
undocumented `roots`/`numv(abs_c)`/`eval` behaviours, while Chapter 14's are
the stale banner, two accumulating-`assume` transcript blocks, the
`refine`/`solve`-list/`analyze_rational`/`recurrence` overstatements, and the
`recurrence([1,1],[1,1])` wrong output.
