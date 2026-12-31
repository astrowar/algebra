# Audit of Chapters 3 and 4 against the real REPL binary

**Binary tested:** `./build/ui/smu_adapter` (banner: `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts`).

**Method:** every transcript command in `docs/book/03-algebra.md` (464 commands) and `docs/book/04-differentiation.md` (406 commands) was replayed with `printf '...' | timeout 10 ./build/ui/smu_adapter`, each transcript block in a fresh session (state only within a block, as the books' blocks are written), and every prose-only claim was probed separately. Targeted probes for undocumented behaviour were also run for `expand`, `factor`, `simplify`, `cancel`, `apart`, `together`, `texp`, `treduce`, `gcd`, `numerator`, `denominator`, `degree`, `coefficient`, `collect`, `part`, `groebner`, and `diff` / `D` / `derivative`.

**Verdict: neither chapter is fully consistent.** Chapter 3 has 25 transcript mismatches (24 substantive + one truncated `:help` excerpt); Chapter 4 has 64 transcript mismatches (57 systematic `[recusado:` bracket artefacts + 7 substantive). Both chapters also contain prose claims and omissions contradicted by, or missing from, the binary. Findings are grouped by root cause where one behaviour is repeated; each finding gives chapter, section/line, claim, actual REPL output, severity, and a one-line proposed fix.

**Totals: 32 findings — 11 `wrong-output`, 6 `wrong-claim`, 14 `missing`, 1 `minor`.**

---

# Chapter 3 — `docs/book/03-algebra.md`

## C1. `factor(1/0)` passes through instead of refusing

- **Chapter / Section / line:** Chapter 3, §3.1 (line 111), §3.1.1 (line 188), §3.3 (line 426).
- **Claim:** `factor(1/0)` is refused with `<outside_polynomial_domain>`.
- **Actual REPL output:** `> factor(1/0)[exato] 0^(-1)` (likewise `> factor(x/0)[exato] x * 0^(-1)` and `> factor(0/0)[exato] 0 * 0^(-1)`).
- **Severity:** wrong-output
- **Proposed fix:** Replace every `factor(1/0)` refusal example with the pass-through `0^(-1)` (and `factor(x/0)` → `x * 0^(-1)`).

## C2. `factor` does not refuse non-polynomial inputs; it returns them normalised

- **Chapter / Section / line:** Chapter 3, §3.3 Input (lines 308–309), §3.3 Refusals (lines 426–430), §3.3 Interactions (line 440), §3.5 table (line 593).
- **Claim:** `factor` refuses anything that is not a polynomial, with `<outside_polynomial_domain>` (e.g. `factor(1/x+1)`, `factor((x^2-1)/(x-1))`).
- **Actual REPL output:** `> factor(1/x+1)[exato] x^(-1) + 1`; `> factor((x^2-1)/(x-1))[exato] (x^2 - 1) * (x - 1)^(-1)`; `> factor(sin(x))[exato] sin(x)`; `> factor(x^(1/2))[exato] x^(2^(-1))`.
- **Severity:** wrong-output
- **Proposed fix:** Rewrite §3.3 as "no `<...>` refusal for non-polynomial input: `factor` returns the normalised input unchanged", and fix the §3.5 row and Interactions accordingly.

## C3. One-argument `apart` passes through on failure instead of refusing

- **Chapter / Section / line:** Chapter 3, §3.8 Refusals (lines 831–857), §3.8 Interactions (line 887), §3.7 (line 769).
- **Claim:** One-argument `apart` refuses with `<no_unique_symbol>`, `<variable_absent_from_denominator>`, `<pole_shape_unsupported>`, `<denominator_base_not_matched>`, or `<numerator_not_univariate>` (12 transcript examples).
- **Actual REPL output:** `> apart(5)[exato] 5`; `> apart(1/(x^2+1))[exato] (x^2 + 1)^(-1)`; `> apart(1/((x-1)^2))[exato] (x - 1)^(-2)`; `> apart(1/(x+1)+1/(x-1))[exato] (x + 1)^(-1) + (x - 1)^(-1)`; `> apart(sin(x)/x)[exato] sin(x) * x^(-1)` (all 12 one-argument examples pass through; only `<not_rationalizable>` still refuses in one-argument form, and the two-argument form still refuses as claimed).
- **Severity:** wrong-output
- **Proposed fix:** Move the refusal table to the two-argument form `apart(expr, variable)` and describe one-argument `apart` as a lenient fallback that returns the normalised input when it cannot split it.

## C4. `<no_unique_symbol>` is no longer observed; two-argument tags differ from the one-argument claims

- **Chapter / Section / line:** Chapter 3, §3.8 Refusals (lines 831–835, 864–866), §3.18 Quick reference (line 1845).
- **Claim:** `<no_unique_symbol>` is the tag for a one-argument `apart` that cannot tell which symbol to use (e.g. `apart(5)`, `apart(1/(x*y))`).
- **Actual REPL output:** `> apart(5,x)recusado: entrada invalida para esta operacao <variable_absent_from_denominator>`; `> apart(1/(x*y),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>`; `> apart((x+y)/(x*y),x)recusado: entrada invalida para esta operacao <numerator_not_univariate>`; no probe produced `<no_unique_symbol>`.
- **Severity:** wrong-claim
- **Proposed fix:** Delete `<no_unique_symbol>` from §3.8 and the Quick reference, and document the two-argument tags actually returned.

## C5. `degree` accepts negative and rational (Laurent) exponents and returns a net exponent

- **Chapter / Section / line:** Chapter 3, §3.12 Output/Refusals (lines 1249–1260), §3.1.1 (line 192).
- **Claim:** `degree(1/x,x)`, `degree(x^-1,x)`, `degree((x^2)/(x),x)`, and `degree(1/0,x)` refuse with `<degree_not_polynomial>`, and `degree` "does not cancel first".
- **Actual REPL output:** `> degree(1/x,x)[exato] -1`; `> degree(x^-1,x)[exato] -1`; `> degree((x^2)/(x),x)[exato] 1`; `> degree(1/0,x)[exato] 0`; also `> degree(1/(x^2-1),x)[exato] -2` and `> degree((x+1)^-1,x)[exato] -1`.
- **Severity:** wrong-output
- **Proposed fix:** Redefine `degree` as the net (highest-minus-lowest) integer exponent of the variable, allowing negative exponents and quotients, and move the `<degree_not_polynomial>` examples to non-integer exponents such as `x^a` / `x^pi`.

## C6. `treduce` folds numeric coefficients into the double-angle form

- **Chapter / Section / line:** Chapter 3, §3.9.2 (lines 974–977).
- **Claim:** "`treduce(2*sin(x)^2)` gives `2 * 1/2 * (1 - cos(2 * x))`" and "`treduce(2*cos(x)^2)` gives `2 * 1/2 * (1 + cos(2 * x))`" — coefficients are not folded.
- **Actual REPL output:** `> treduce(2*sin(x)^2)[exato] 1 - cos(2 * x)`; `> treduce(2*cos(x)^2)[exato] cos(2 * x) + 1`; `> treduce(3*sin(x)^2)[exato] 3/2 * (1 - cos(2 * x))`.
- **Severity:** wrong-output
- **Proposed fix:** Replace the "coefficients are not folded" paragraph with the folded outputs above (the only unfolded case probed was the `1/2` coefficient).

## C7. `gcd` is variadic, not exactly two arguments

- **Chapter / Section / line:** Chapter 3, §3.10 Input (lines 1011–1014), §3.18 Quick reference (line 1848).
- **Claim:** `gcd` takes exactly two arguments; `gcd(8,12,16)` refuses with `<gcd_arity>`.
- **Actual REPL output:** `> gcd(8,12,16)[exato] 4`; `> gcd(12,18,30)[exato] 6`; `> gcd(2*x,4*x,6*x)[exato] x` (only one argument, `gcd(12)`, refuses with `<gcd_arity>`).
- **Severity:** wrong-output
- **Proposed fix:** Change §3.10 to "`gcd` takes two or more arguments (one argument refuses with `<gcd_arity>`)" and update the Quick reference row.

## C8. The `simplify(x+x)` explanation generalises wrongly

- **Chapter / Section / line:** Chapter 3, §3.4 (lines 502–512).
- **Claim:** "`x + x` is left alone while `x + x + x` becomes `3 * x` — the like-term combining fires on three summands, not on two."
- **Actual REPL output:** `> simplify(2*x+2*x)[exato] 4 * x`; `> simplify(x^2+x^2)[exato] 2 * x^2`; `> simplify(sin(x)+sin(x))[exato] 2 * sin(x)` (two summands combine; only bare-symbol duplicates `x + x` / `y + y` are left alone).
- **Severity:** wrong-claim
- **Proposed fix:** Restrict the claim to bare-symbol duplicates and give the `2*x+2*x` / `x^2+x^2` counterexamples.

## C9. `together` does combine some constant-denominator terms

- **Chapter / Section / line:** Chapter 3, §3.7 (lines 725–738).
- **Claim:** "`together` does not combine terms whose denominators are mere constants."
- **Actual REPL output:** `> together(x/2+x/3)[exato] 5/6 * x`; `> together(2*x/3+4*x/3)[exato] 2 * x`; `> together(1/2+1/3)[exato] 0.83` (only terms in different variables, e.g. `x/2+y/3`, are left uncombined).
- **Severity:** wrong-claim
- **Proposed fix:** Qualify the claim to different variables and add the same-variable counterexamples.

## C10. The empty-numerator display quirk is not `together`-specific

- **Chapter / Section / line:** Chapter 3, §3.7 (lines 749–755), §3.2.
- **Claim:** The ` / (x^2 - 1)` empty-numerator display is presented as a `together` behaviour.
- **Actual REPL output:** `> expand(1/(x^2-1))[exato]  / (x^2 - 1)`; `> expand(1/(x^2+1))[exato]  / (x^2 + 1)`; `> cancel(1/(x^2-1))[exato]  / (x^2 - 1)`; `> factor(1/(x^2-1))[exato]  / (x^2 - 1)`.
- **Severity:** missing
- **Proposed fix:** Move the empty-numerator quirk to a cross-cutting note covering `expand`, `cancel`, `factor`, and `together` for unit numerators over binomials/trinomials.

## C11. `expand` behaviour beyond the printed cases is undocumented

- **Chapter / Section / line:** Chapter 3, §3.2 (Output and "What `expand` does not do").
- **Claim:** The section implies `expand` only distributes powers of sums/products and leaves `2^(x+1)`-type and cancelling quotients untouched.
- **Actual REPL output:** `> expand(2^(x+1))[exato] 2^x * 2`; `> expand(x^2/x)[exato] x`; `> expand((x+1)^-3)[exato] (x^3 + 3 * x^2 + 3 * x + 1)^(-1)`; `> expand((x+1)^(1/3))[exato] (x + 1)^(3^(-1))`.
- **Severity:** missing
- **Proposed fix:** Add examples for exponential-of-a-sum splitting, quotient cancellation, and negative-integer powers beyond `-2`.

## C12. `factor` with negative leading coefficients and complex coefficients is undocumented

- **Chapter / Section / line:** Chapter 3, §3.3, §3.3.1.
- **Claim:** The section does not state what `factor` does with negative leading coefficients or complex coefficients.
- **Actual REPL output:** `> factor(-x^2+1)[exato] -(x - 1) * (x + 1)`; `> factor(-2*x-2)[exato] -2 * (x + 1)`; `> factor(I*x^2+1)[exato] I * x^2 + 1`; `> factor(x^4+4)[exato] x^4 + 4`; `> factor(x^6+1)[exato] x^6 + 1`.
- **Severity:** missing
- **Proposed fix:** Document the negative-sign pull-out and that complex/irreducible cases such as `I*x^2+1`, `x^4+4`, and `x^6+1` are returned unchanged.

## C13. `gcd` on constants, zero, and rational coefficients is undocumented

- **Chapter / Section / line:** Chapter 3, §3.10.
- **Claim:** Only integer and polynomial `gcd` cases are described.
- **Actual REPL output:** `> gcd(pi,pi)[exato] pi`; `> gcd(e,e)[exato] e`; `> gcd(0,x^2-1)[exato] x^2 - 1`; `> gcd(1/2*x,x)[exato] x`; `> gcd(12.5,5)recusado: entrada invalida para esta operacao <gcd_absent>`.
- **Severity:** missing
- **Proposed fix:** Add a paragraph for identical constants, zero against a polynomial, rational polynomial coefficients, and decimal inputs refusing with `<gcd_absent>`.

## C14. `numerator`/`denominator` reject non-polynomial whole expressions

- **Chapter / Section / line:** Chapter 3, §3.11 (lines 1180–1190).
- **Claim:** "A whole expression has denominator `1` and numerator itself", with no polynomial restriction stated.
- **Actual REPL output:** `> numerator(sin(x))recusado: entrada invalida para esta operacao <fraction_part_absent>`; `> numerator(exp(x))recusado: entrada invalida para esta operacao <fraction_part_absent>`; `> numerator(pi)[exato] pi`.
- **Severity:** missing
- **Proposed fix:** State that the whole expression must be a polynomial (or constant), otherwise `<fraction_part_absent>`, with `sin(x)` as the example.

## C15. `coefficient` has undocumented refusal tags and decimal-integer behaviour

- **Chapter / Section / line:** Chapter 3, §3.13.
- **Claim:** The only refusal tags documented are `<coefficient_arity>`, `<coefficient_variable_not_symbol>`, and `<coefficient_absent>`.
- **Actual REPL output:** `> coefficient(x^2,x,1.5)recusado: entrada invalida para esta operacao <coefficient_power_not_integer>`; `> coefficient(1/x,x,-1)recusado: entrada invalida para esta operacao <coefficient_absent>` (likewise `x^-1`); `> coefficient(sin(x),x,0)[exato] sin(x)`; `> coefficient(x^2,x,2.0)[exato] 1`.
- **Severity:** missing
- **Proposed fix:** Document `<coefficient_power_not_integer>`, that negative powers always refuse, the `sin(x)` power-0 oddity, and that decimal-integer powers such as `2.0` are accepted.

## C16. `collect` refuses non-symbol variables (contrary to "only arity")

- **Chapter / Section / line:** Chapter 3, §3.14 Refusals (lines 1405–1410).
- **Claim:** "`collect` … never raises a `<...>` refusal tag in these probes."
- **Actual REPL output:** `> collect(x^2+2*x,5)recusado: entrada invalida para esta operacao <collect_variable_not_symbol>`; `> collect(2*x+2*y,x)[exato] 2 * x + 2 * y` (no common-factor extraction); `> collect(1/x+2/x,x)[exato] x^(-1) + 2 * x^(-1)` (negative powers not combined).
- **Severity:** missing
- **Proposed fix:** Replace "Only arity/syntax" with the `<collect_variable_not_symbol>` refusal and the no-extraction / no-negative-power-combination examples.

## C17. `part` on function calls and decimal-integer indices is undocumented

- **Chapter / Section / line:** Chapter 3, §3.15.2 (lines 1480–1484), §3.15 Refusals.
- **Claim:** On a non-list expression the Index selects a left/right subexpression of the outermost operation, with `1` or `2`.
- **Actual REPL output:** `> part(sin(x),1)[exato] x`; `> part(sin(x),2)recusado: entrada invalida para esta operacao <invalid-argument>`; `> part(x^2,1)[exato] x`; `> part([10,20],1.0)[exato] 10`.
- **Severity:** missing
- **Proposed fix:** Document that function calls have exactly one part (the argument), powers return base/exponent, and integer-valued decimals such as `1.0` are accepted indices.

## C18. `groebner` accepts `==` equations and prints malformed complex roots

- **Chapter / Section / line:** Chapter 3, §3.16 Input (lines 1575–1577) and Output.
- **Claim:** The first list contains polynomial *expressions* "set to zero implicitly, not `==` equations", and solutions are printed as `(variable == value)`.
- **Actual REPL output:** `> groebner([x-1==2], [x])[exato] list(list((x==3)))`; `> groebner([x^2+1], [x])[exato] list(list(==(x,I)),list(==(x,0-1I)))`; `> groebner([x^2+4], [x])[exato] list(list(==(x,0+2I)),list(==(x,0-2I)))`; `> groebner([x^2-1], [x, x])recusado: entrada invalida para esta operacao <groebner_absent>`.
- **Severity:** wrong-output
- **Proposed fix:** State that `==` equations are accepted and solved as equations, and flag the malformed `==(x, I)` printing for pure-imaginary/shifted complex roots (and the duplicate-variable refusal).

## C19. `texp` handles hyperbolic functions and `sec` undocumented

- **Chapter / Section / line:** Chapter 3, §3.9.1.
- **Claim:** `texp` expands `sin`/`cos`/`tan` only (the Output examples are trigonometric).
- **Actual REPL output:** `> texp(sinh(x+y))[exato] sinh(x) * cosh(y) + cosh(x) * sinh(y)`; `> texp(cosh(x+y))[exato] cosh(x) * cosh(y) + sinh(x) * sinh(y)`; `> texp(sec(x+y))[exato] (cos(x) * cos(y) - sin(x) * sin(y))^(-1)`; `> texp(sin(3*x))[exato] (sin(x) * cos(x) + cos(x) * sin(x)) * cos(x) + (cos(x) * cos(x) - sin(x) * sin(y)) * sin(x)`.
- **Severity:** missing
- **Proposed fix:** Add hyperbolic `sinh`/`cosh` and `sec` examples to §3.9.1 (note the `sin(3*x)` output as printed by the binary).

## C20. `treduce` scaled arguments, odd powers, and multiple variables are undocumented

- **Chapter / Section / line:** Chapter 3, §3.9.2.
- **Claim:** Only unscaled `sin(x)`/`cos(x)` squares are shown, and the text implies powers are rewritten.
- **Actual REPL output:** `> treduce(sin(2*x)^2)[exato] 1/2 * (1 - cos(2 * 2 * x))`; `> treduce(sin(x)^3)[exato] sin(x)^3`; `> treduce(sin(x)^2+sin(y)^2)[exato] -1/2 * cos(2 * y) - 1/2 * cos(2 * x) + 1`; `> treduce(csc(x))[exato] sin(x)^(-1)`.
- **Severity:** missing
- **Proposed fix:** Add examples for scaled arguments, odd powers left untouched, multi-variable sums, and `csc`/`sec` normalisation.

## C21. `cancel`/`together` forms for non-polynomial and higher-power terms are undocumented

- **Chapter / Section / line:** Chapter 3, §3.6, §3.7.
- **Claim:** `cancel` is described only for rational expressions in polynomials; `together`'s output is described as a single fraction.
- **Actual REPL output:** `> cancel(sin(x)/x)[exato] sin(x) * x^(-1)`; `> cancel(x/x^2)[exato] x^(-1)`; `> together(1/x^2+1/x)[exato] (x^2 + x) * x^(-3)`; `> together(sin(x)/x+1/x)[exato] (sin(x) * x + x) * x^(-2)`.
- **Severity:** missing
- **Proposed fix:** Add `cancel(sin(x)/x)` and the `A * B^(-1)` (not `A / B`) forms produced by `together` for squared denominators and function numerators.

## C22. Chapter 3 `:help` excerpt is unmarked truncation

- **Chapter / Section / line:** Chapter 3, §3.1 (lines 20–25).
- **Claim:** The `:help` block shows only the header and the `algebraica:` line, presented as a capture.
- **Actual REPL output:** `> :help` prints the full 19-line help; the first two lines match the book, the remaining 17 lines (calculo, equacoes, listas, edo, …) are omitted without a truncation marker.
- **Severity:** minor
- **Proposed fix:** Mark the block as an excerpt (e.g. append `…`) or paste the full `:help` output.

## C23. Quick reference inherits the stale `factor`/`apart`/`degree`/`gcd`/`collect` claims

- **Chapter / Section / line:** Chapter 3, §3.18 Quick reference (lines 1837–1857).
- **Claim:** `factor` refuses with `<outside_polynomial_domain>`; `apart` refuses with `<no_unique_symbol>`; `gcd` takes two arguments; `degree` takes "a polynomial"; `collect` refuses "arity only".
- **Actual REPL output:** As in C1–C5, C7, and C16: `factor`/`apart` (one-argument) pass through, `degree(1/x,x)` returns `-1`, `gcd(8,12,16)` returns `4`, and `collect(x^2+2*x,5)` refuses with `<collect_variable_not_symbol>`.
- **Severity:** wrong-claim
- **Proposed fix:** Regenerate the Quick reference table from the corrected §§3.3, 3.8, 3.10, 3.12, and 3.14.

---

# Chapter 4 — `docs/book/04-differentiation.md`

## D1. Stale banner: revision and function count

- **Chapter / Section / line:** Chapter 4, opening (line 38).
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:** `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts`.
- **Severity:** wrong-output
- **Proposed fix:** Update the banner line to rev `77cba57d` and `139 funcs`.

## D2. Every `recusado:` transcript carries a spurious leading `[`

- **Chapter / Section / line:** Chapter 4, all 57 refusal lines (first at §4.1.2, lines 186, 207–240, etc.).
- **Claim:** Refusals print as e.g. `> D(sin(x))[recusado: entrada invalida para esta operacao <derivative_missing_variable>` and `> diff(sin(x),x,0)[recusado: … <diff_order_not_positive_int>`.
- **Actual REPL output:** `> D(sin(x))recusado: entrada invalida para esta operacao <derivative_missing_variable>`; `> diff(sin(x),x,0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>` (bare `recusado:`, exactly as Chapter 3 prints it; the tags and phrasing themselves are correct).
- **Severity:** wrong-output
- **Proposed fix:** Strip the leading `[` from all 57 `recusado:` lines in Chapter 4 (tags are otherwise correct).

## D3. `expand`/`simplify` of a declared derivative keep `y(x)`, not `y`

- **Chapter / Section / line:** Chapter 4, §4.2.1 (lines 284–296), §4.2.3 (line 387).
- **Claim:** "For a declared function all three containers agree" — `expand(D(y,x))`, `simplify(D(y,x))`, and `expand(diff(y,x))` all give `derivative(y,list(1))`.
- **Actual REPL output:** `> expand(D(y,x))[exato] derivative(y(x),list(1))`; `> simplify(D(y,x))[exato] derivative(y(x),list(1))`; `> expand(D(D(y,x),x))[exato] derivative(derivative(y(x),list(1)),list(1))` (only top-level `D(y,x)` collapses to `derivative(y,list(1))`; this also contradicts Chapter 3 §3.2, where `expand(f(x))` preserves the application).
- **Severity:** wrong-output
- **Proposed fix:** Change the §4.2.1/§4.2.3 declared-function examples to `derivative(y(x),list(1))` and drop the "all three containers agree" claim.

## D4. `cot` is in the catalogue and differentiates

- **Chapter / Section / line:** Chapter 4, §4.10.1 (lines 1091, 1112), §4.12.3 (lines 1370, 1377).
- **Claim:** "`asin`, `acos`, `atan`, and `cot` are not in the confirmed catalogue — typing them is an unknown-function error", including `> diff(cot(x),x)erro[nome-desconhecido] …`.
- **Actual REPL output:** `> cot(x)[exato] cos(x) * sin(x)^(-1)`; `> diff(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)`; `> D(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)` (only `asin`/`acos`/`atan` are unknown).
- **Severity:** wrong-output
- **Proposed fix:** Remove `cot` from both unknown-name lists, add `cot(x) = cos(x) * sin(x)^(-1)`, and give its (unsimplified) derivative.

## D5. `D` with a non-symbol second argument returns `0` instead of refusing

- **Chapter / Section / line:** Chapter 4, §4.1.2 (lines 229–240), §4.12.3 (lines 1348–1354).
- **Claim:** "The second argument must be a plain variable. A constant, a number, a function call, or a compound expression is refused" (examples shown only for `diff`).
- **Actual REPL output:** `> D(x^2,pi)[exato] 0`; `> D(x^2,2)[exato] 0`; `> D(x^2,sin(x))[exato] 0`; `> D(x^2,x+1)[exato] 0`; `> D(sin(x),pi)[exato] 0` — whereas `diff` refuses each with a `variable_expected_got_*` tag.
- **Severity:** wrong-claim
- **Proposed fix:** Split §4.1.2 into "`diff` refuses a non-symbol variable; `D` returns `0` for any non-symbol second argument".

## D6. `D(f, x, 0)` is not the subject for declared functions

- **Chapter / Section / line:** Chapter 4, §4.1.2 (lines 202–225), §4.7.1.
- **Claim:** "only `0` is accepted by `D` … where it means 'the subject itself'" (unqualified).
- **Actual REPL output:** `> D(sin(x),x,0)[exato] sin(x)` but, after `y = function(x)`, `> D(y,x,0)recusado: entrada invalida para esta operacao <differentiate_absent>` and `> D(y(x),x,0)recusado: entrada invalida para esta operacao <differentiate_absent>`; `> D(D(y,x),x,0)[exato] derivative(y,list(1))`; `> D(x,x,0)recusado: entrada invalida para esta operacao <function_status_undeclared>`.
- **Severity:** wrong-claim
- **Proposed fix:** Qualify order `0` to explicit expressions and state that `D(y,x,0)` for a declared function refuses with `<differentiate_absent>`.

## D7. Decimal-integer orders are accepted

- **Chapter / Section / line:** Chapter 4, §4.1.2, §4.7.1.
- **Claim:** The order "must be a positive integer for `diff`, and a non-negative integer for `D`", with `1.5` refusing.
- **Actual REPL output:** `> diff(sin(x),x,2.0)[exato] -sin(x)`; `> D(sin(x),x,2.0)[exato] -sin(x)`; `> D(sin(x),x,0.0)[exato] sin(x)`; `> diff(sin(x),x,0.0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>`.
- **Severity:** missing
- **Proposed fix:** Add that integer-valued decimals (`2.0`, `0.0`) are accepted as orders, while non-integral decimals still refuse.

## D8. `coth`, `sech`, `csch`, and `ln` derivatives are omitted

- **Chapter / Section / line:** Chapter 4, §4.10.1 (lines 1070–1085), §4.10.2.
- **Claim:** The trigonometric/hyperbolic table lists only `sin`, `cos`, `tan`, `sec`, `csc`, `sinh`, `cosh`, `tanh`, and §4.10.2 lists `log` but not `ln`.
- **Actual REPL output:** `> diff(coth(x),x)[exato] sinh(x) * sinh(x)^(-1) - cosh(x) * sinh(x)^(-2) * cosh(x)`; `> diff(sech(x),x)[exato] -cosh(x)^(-2) * sinh(x)`; `> diff(csch(x),x)[exato] -sinh(x)^(-2) * cosh(x)`; `> diff(ln(x),x)[exato] x^(-1)` (`ln(x)` prints as `log(x)`).
- **Severity:** missing
- **Proposed fix:** Add `coth`/`sech`/`csch` to §4.10.1 and note `ln` as an alias of `log` in §4.10.2.

## D9. Generalised powers and higher orders of special functions are undocumented

- **Chapter / Section / line:** Chapter 4, §4.4.2, §4.10.3.
- **Claim:** Only `x^x` (both base and exponent the variable) and `zeta` orders 1–2 are shown.
- **Actual REPL output:** `> diff((x+1)^x,x)[exato] (x + 1)^x * (log(x + 1) + x * (x + 1)^(-1))`; `> diff(zeta(x),x,3)[exato] zeta_deriv(3,x)`; `> diff(zeta(2*x),x,2)[exato] zeta_deriv(2,2 * x) * 4`; `> diff(ei(x),x,2)[exato] exp(x) * x^(-1) - exp(x) * x^(-2)`; `> diff(ci(x),x,2)[exato] -sin(x) * x^(-1) - cos(x) * x^(-2)`.
- **Severity:** missing
- **Proposed fix:** Add a base-plus-exponent example and the `zeta` order-3 / scaled second-order and `ei`/`ci` second-derivative examples.

---

*End of audit. No chapter or source file was modified; this file is the only output.*
