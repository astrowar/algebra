# Audit: Chapters 7 and 8 against the real REPL binary

Method: every fenced `> ...` transcript in `docs/book/07-sums-products.md`
(215 commands) and `docs/book/08-equations.md` (145 commands) was
re-run with the existing binary via
`printf '...' | timeout 10 ./build/ui/smu_adapter`, block by block
(so intra-block state — bindings, `format`, declared functions,
`dsolve`/`fix` sequences — is preserved), plus fresh single-command
probes for prose-only claims. Nothing was built, and no chapter or
source file was edited.

Binary identity used for all probes:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Verdict: **neither chapter is fully consistent with the binary.**
Most verbatim blocks reproduce exactly (160 blocks matched
block-for-block), but both chapters have a stale banner, and each
has wrong outputs, wrong prose claims, mathematical errors, and
undocumented behaviours, as itemised below. Severity vocabulary:
`wrong-output`, `wrong-claim`, `missing`, `minor`.

---

## Chapter 7 — `docs/book/07-sums-products.md`

### F-07-01 — Banner revision and catalogue count are stale

- **Chapter / section / line:** Ch. 7, §7 (banner block), line 28.
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts | digite ':help'`
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output
- **Proposed fix:** Replace `2d356634` / `137 funcs` with `77cba57d` / `139 funcs` at line 28.

### F-07-02 — `sum(3^k,k,1,4)` is 120, not 121

- **Chapter / section / line:** Ch. 7, §7.4, line 613.
- **Claim:**
  `> sum(3^k,k,1,4)[exato] 121`
- **Actual REPL output:** `> sum(3^k,k,1,4)[exato] 120` (`3+9+27+81=120`; `121` is the `lo=0` value, line 615).
- **Severity:** wrong-output
- **Proposed fix:** Change line 613 from `121` to `120`.

### F-07-03 — Arity columns are the opening parenthesis, not the closing one

- **Chapter / section / line:** Ch. 7, §7.1, lines 130–131.
- **Claim:** "The column number is the position of the closing parenthesis of the call as typed."
- **Actual REPL output:** `sum(k,k,1)` gives `erro[aridade] coluna 4` and `product(k,k,1,10,1)` gives `coluna 8` — the positions of the opening `(` (4th and 8th characters), not of the closing `)` (10th and 17th).
- **Severity:** wrong-claim
- **Proposed fix:** Change "closing parenthesis" to "opening parenthesis" at lines 130–131.

### F-07-04 — Missing: the symbolic polynomial degree boundary is at k^7, not k^6

- **Chapter / section / line:** Ch. 7, §7.3, lines 529–532.
- **Claim:** the chapter "probed here closed powers up to `k^6` … does not assert a degree limit beyond what was captured".
- **Actual REPL output:**
  `> sum(k^7,k,1,n)[exato] 1/8 * n^8 + 1/2 * n^7 + 7/12 * n^6 - 7/24 * n^4 + 1/12 * n^2`;
  `> sum(k^8,k,1,n)[exato] <unevaluated> sum(k^8,list(k,1,n))` (while `sum(k^8,k,1,10)` still expands to `167731333`).
- **Severity:** missing
- **Proposed fix:** Add that symbolic powers close through `k^7` and are `<unevaluated>` from `k^8`, while numeric bounds still expand.

### F-07-05 — Missing: non-symbol dummy tags for expressions and constants

- **Chapter / section / line:** Ch. 7, §7.1, lines 84–85 and 142–148.
- **Claim:** the second argument "must be a variable … never a number, never an expression"; only the number case is documented, as `<variable_expected_got_value>`.
- **Actual REPL output:**
  `> sum(k,k+1,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_operator>`;
  `> sum(I,I,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_constant>`.
- **Severity:** missing
- **Proposed fix:** Add the `<variable_expected_got_operator>` and `<variable_expected_got_constant>` dummy cases next to `<variable_expected_got_value>`.

### F-07-06 — Missing: `Inf` and `INF` are ordinary symbols, like `Infinity`

- **Chapter / section / line:** Ch. 7, §7.7, lines 997–1006 and 1017–1026.
- **Claim:** only `oo`, `inf`, `infinity` are recognised, and capitalised `Infinity` is treated as an ordinary symbol.
- **Actual REPL output:**
  `> sum(k,k,1,Inf)[exato] 1/2 * Inf^2 + 1/2 * Inf`;
  `> sum(k,k,1,INF)[exato] 1/2 * INF^2 + 1/2 * INF`.
- **Severity:** missing
- **Proposed fix:** Add `Inf` and `INF` to the list of unrecognised (symbolic) infinity spellings in §7.7.

### F-07-07 — Missing: symbolic factorial sums/products are `<unevaluated>`

- **Chapter / section / line:** Ch. 7, §7.3.1, lines 581–588.
- **Claim:** the factorial term "expands into gamma values" — shown only for numeric bounds (`sum(k!,k,1,5)`, `product(k!,k,1,5)`).
- **Actual REPL output:**
  `> sum(k!,k,1,n)[exato] <unevaluated> sum(gamma(k + 1),list(k,1,n))`;
  `> product(k!,k,1,n)[exato] <unevaluated> product(gamma(k + 1),list(k,1,n))`.
- **Severity:** missing
- **Proposed fix:** Add that `k!` with a symbolic upper bound stays `<unevaluated>` as `gamma(k + 1)`.

### F-07-08 — Digamma roots of `k^2 + 1` are `±I`, not `1 ± I`

- **Chapter / section / line:** Ch. 7, §7.8, lines 1274–1278.
- **Claim:** the pattern uses "the two complex roots `1 +/- I` of `k^2 + 1`".
- **Actual REPL output:** the printed digamma arguments are indeed `… ± I` (e.g. `polygamma(0,1 + n - I)`), but `1 ± I` are not roots of `k^2 + 1` (its roots are `±I`); `1 ± I` are the shifted arguments at `lo = 1`.
- **Severity:** wrong-claim
- **Proposed fix:** Change "`1 +/- I` … of `k^2 + 1`" to "the roots `±I`, shifted by `lo` (so `1 ± I` at `lo = 1`)`.

### F-07-09 — The "empty product at infinity" sentence conflates a constant product with an empty one

- **Chapter / section / line:** Ch. 7, §7.11, lines 1740–1742.
- **Claim:** "The empty product remains `1` even at infinity in the constant case, as §7.2.1 showed for finite bounds."
- **Actual REPL output:** `> product(1,k,1,oo)[exato] 1` — an infinite constant product, not an empty range (`lo > hi`); the finite empty-product rule of §7.2.1 is a different case.
- **Severity:** minor
- **Proposed fix:** Reword to "`product(1,k,1,oo)` is `1` because the factor is `1`, not because the range is empty."

### F-07-10 — Summary overstates `<direct>` for all `n_sum`/`n_product` results

- **Chapter / section / line:** Ch. 7, §7.16, lines 592–595.
- **Claim:** "`n_sum` and `n_product` share the exact rules but report concrete results as `<direct>` with a `convergencia:verificada` condition."
- **Actual REPL output:** `> n_product(1/(k*k),k,1,infinity)[exato] 0` (line 1954) — no `<direct>` marker and no `condicoes:` block; symbolic `n_` results likewise carry neither.
- **Severity:** minor
- **Proposed fix:** Qualify the bullet to numeric finite bounds only, as §7.13 itself does.

---

## Chapter 8 — `docs/book/08-equations.md`

### F-08-01 — Banner revision and catalogue count are stale

- **Chapter / section / line:** Ch. 8, §8 (banner / `:help` block), line 37.
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts | digite ':help'`
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output
- **Proposed fix:** Replace `2d356634` / `137 funcs` with `77cba57d` / `139 funcs` at line 37.

### F-08-02 — The introduction gives `at`'s argument order backwards

- **Chapter / section / line:** Ch. 8, §8 introduction, lines 23–24 (contradicted by §8.10, lines 1543–1544 and every example there).
- **Claim:** "`at(solution, expr)` takes a solution list produced by `solve` and substitutes it into a fresh expression".
- **Actual REPL output:** `> at(x, solve(x^2-2==0,x))[exato] list(-2^(1/2),2^(1/2))`; reversed, `> at(solve(x^2-2==0,x),x)recusado: entrada invalida para esta operacao <at_sol_not_a_list>`.
- **Severity:** wrong-claim
- **Proposed fix:** Change the introduction to "`at(expr, solutions)` substitutes the solution list into the expression".

### F-08-03 — `_` is not set by a top-level `solve`; the §8.10 `_` transcript fails

- **Chapter / section / line:** Ch. 8, §8.10, lines 1595–1605.
- **Claim:**
  `> solve(x^2-2==0,x)` then `> at(x, _)[exato] list(-2^(1/2),2^(1/2))` and `> _[exato] list((x==-2^(1/2)),(x==2^(1/2)))`.
- **Actual REPL output:**
  `> _erro[nome-desconhecido] coluna 1: '_' has no value yet (nothing evaluated in this session)`;
  `> at(x, _)erro[nome-desconhecido] coluna 7: '_' has no value yet (nothing evaluated in this session)`.
  (`eval(solve(...))` does set `_`; a bare top-level `solve` does not.)
- **Severity:** wrong-output
- **Proposed fix:** Precede the `_` examples with `eval(solve(x^2-2==0,x))`, or use a named binding, as in lines 1588–1592.

### F-08-04 — `fix(_, 0, 1)` in §8.11 does not reproduce `<fix_underdetermined>` as printed

- **Chapter / section / line:** Ch. 8, §8.11, lines 1721–1727 (first line).
- **Claim:** `> fix(_, 0, 1)recusado: operacao nao suportada pelo motor <fix_underdetermined>` (no preceding `dsolve` in the block).
- **Actual REPL output:** fresh session: `> fix(_, 0, 1)erro[nome-desconhecido] coluna 5: '_' has no value yet (nothing evaluated in this session)`; run in chapter order after the preceding blocks, `_` is still the `-x + C1` family, so it gives `> fix(_, 0, 1)[exato] <determined> -x + 1`.
- **Severity:** wrong-output
- **Proposed fix:** Precede the block with `dsolve(D(y,x,2)+y==0,y)` (a two-constant family) before `fix(_, 0, 1)`.

### F-08-05 — `fix(_, pi/2, 0, -1)` in §8.11 does not reproduce `cos(x)` as printed

- **Chapter / section / line:** Ch. 8, §8.11, lines 1756–1762 (and the explanation at lines 1764–1765).
- **Claim:** `> fix(_, pi/2, 0, -1)[exato] <determined> cos(x)`, with `_` said to be the `cos(x)*C1 + sin(x)*C2` family "from the first `fix` capture".
- **Actual REPL output:** fresh session: `erro[nome-desconhecido] … '_' has no value yet`; run in chapter order, `_` is the `exp(-x) * C1` family from the intervening `dsolve`, giving `> fix(_, pi/2, 0, -1)recusado: entrada invalida para esta operacao <fix_non_rational_coefficient>`.
- **Severity:** wrong-output
- **Proposed fix:** Precede this block with a fresh `dsolve(D(y,x,2)+y==0,y)` instead of relying on the first capture's `_`.

### F-08-06 — The `_` lifetime rule in §8.11 is wrong in both directions

- **Chapter / section / line:** Ch. 8, §8.11, lines 1773–1778.
- **Claim:** "an explicit-family `fix` does not establish `_`, so the very next `fix(_, ...)` after one reports that `_` has no value — use `_` immediately after the `dsolve` (or `solve`) that produced the family".
- **Actual REPL output:** after `dsolve(D(y,x,2)+y==0,y)` then `fix(C1*x+C2, 0, 2, 3)`, `_` still gives `cos(x) * C1 + sin(x) * C2` and `fix(_, 0, 1, 0)` gives `cos(x)`; conversely a bare `solve(x^2-2==0,x)` does not set `_` at all (see F-08-03).
- **Severity:** wrong-claim
- **Proposed fix:** State that explicit `fix` leaves a previous `_` untouched, and that only `dsolve` (or `eval(solve(...))`) establishes `_`, not a bare `solve`.

### F-08-07 — `solve(x^2-4>,x)` column is 13, not 14

- **Chapter / section / line:** Ch. 8, §8.12, line 1805.
- **Claim:** `> solve(x^2-4>,x)erro[sintaxe] coluna 14: unexpected token`
- **Actual REPL output:** `> solve(x^2-4>,x)erro[sintaxe] coluna 13: unexpected token`
- **Severity:** wrong-output
- **Proposed fix:** Change `coluna 14` to `coluna 13` at line 1805.

### F-08-08 — `simplify` / `eq` do not recover `3` from `log(8)/log(2)`

- **Chapter / section / line:** Ch. 8, §8.8, lines 1349–1353.
- **Claim:** "To get `3`, simplify the printed value or use `eq` to check a candidate: `eq(log(8)*log(2)^(-1), 3)` is the kind of decision `eq` can make."
- **Actual REPL output:**
  `> simplify(log(8) * log(2)^(-1))[exato] log(8) * log(2)^(-1)` (unchanged);
  `> eq(log(8)*log(2)^(-1),3)[exato] log(8) * log(2)^(-1)==3` (undecided, bare relation).
- **Severity:** wrong-claim
- **Proposed fix:** Delete the `simplify`/`eq` recovery claim, or replace it with a probe that actually decides (none found for this form).

### F-08-09 — The `W`/`Wm1` values are not "the two real solutions", and none is `-1` in disguise

- **Chapter / section / line:** Ch. 8, §8.8.1, lines 1390–1394.
- **Claim:** "The two printed values are the two real solutions of `x==log(x)` (one of them is `x=-1` in disguise: `W(-1)` is not an elementary number)."
- **Actual REPL output:** the printed `x=-W(-1)`, `x=-Wm1(-1)` are correct as `<unknown>` results, but `W(-1)` is complex (the branch point is `-1/e < -1`) and `x = log(x)` / `x = exp(x)` have no real solutions at all (`log(x) < x` for all `x > 0`).
- **Severity:** wrong-claim
- **Proposed fix:** Describe `-W(-1)` / `-Wm1(-1)` as complex branch values with no real solutions, and drop the "`x=-1` in disguise" sentence.

### F-08-10 — The `abs(a)` forms are presented as exact without the real-parameter qualification

- **Chapter / section / line:** Ch. 8, §8.4, lines 752–775.
- **Claim:** "`x^2==a^2` cannot be solved as `x=±a` over the reals, and the engine says so" via `±abs(a)`, presented as "exact and honest" — while §8.3.1 states the engine works over the complex numbers by default.
- **Actual REPL output:** symbolic: `> solve(x^2==a^2,x)[exato] <complete> resultados: 1) x=-abs(a) 2) x=abs(a)`; but with `a=I` bound, `> solve(x^2==a^2,x)` gives `x=I` and `x=0-1I`, i.e. `±a`, not `±abs(a)` (which would be `±1`, not roots).
- **Severity:** wrong-claim
- **Proposed fix:** Qualify the `abs` forms as the engine's real-parameter presentation, not as the complex solution set.

### F-08-11 — §8.12 says "four channels" but tabulates five

- **Chapter / section / line:** Ch. 8, §8.12, lines 1786–1796.
- **Claim:** "Every refusal in this chapter falls into one of four channels", followed by a table with five rows (`erro[sintaxe]`, `erro[aridade]`, `recusado` with a tag, `recusado` bare, `ausente`).
- **Actual REPL output:** none — the count in the prose does not match the table immediately below it.
- **Severity:** minor
- **Proposed fix:** Change "four channels" to "five channels".

### F-08-12 — The trigonometric cubic form is not "`2*cos(2*pi*k/9)`-style"

- **Chapter / section / line:** Ch. 8, §8.3.2, lines 567–570.
- **Claim:** `x^3-3*x+1` "is printed in the trigonometric form `2*cos(2*pi*k/9)`-style".
- **Actual REPL output:** `1) x=2 * cos(2/9 * pi)`, `2) x=2 * cos(8/9 * pi)`, `3) x=2 * cos(14/9 * pi)` — three fixed angles, no index `k`.
- **Severity:** minor
- **Proposed fix:** Replace the "`k`-style" wording with the three fixed values `2/9`, `8/9`, `14/9` of `pi`.

### F-08-13 — Overdetermined systems: the prose justification is garbled

- **Chapter / section / line:** Ch. 8, §8.5.1, lines 877–879.
- **Claim:** "overdetermined is fine as long as the system is consistent in count; inconsistent is decided empty."
- **Actual REPL output:** a consistent overdetermined system is solved (`solve([x+y==3,x-y==1,y==1],[x,y])` gives `x=2, y=1`) and an inconsistent one is proved empty — the deciding factor is consistency, not "count".
- **Severity:** minor
- **Proposed fix:** Reword to "overdetermined systems are decided too: solved if consistent, proved empty if not".

### F-08-14 — Missing: single-variable `solve` accepts `[x]` and list equations accept a bare `x`

- **Chapter / section / line:** Ch. 8, §8.5, lines 799–812 and §8.9, lines 1516–1522.
- **Claim:** the system form is described only as `solve([eq1, ...], [x, y])` with lists on both sides.
- **Actual REPL output:**
  `> solve(x^2-2==0,[x])[exato] <complete> resultados: 1) x=-2^(1/2) 2) x=2^(1/2)`;
  `> solve([x^2-2==0],x)` and `> solve([x^2-2==0],[x])` give the same `<complete>` list; `> solve(x^2-4>0,[x])` gives the same inequality list as with bare `x`.
- **Severity:** missing
- **Proposed fix:** Note that a one-element variable list `[x]` and a list equation with bare `x` are accepted and print the same form.

### F-08-15 — Missing: `!=` is not a relation the parser accepts

- **Chapter / section / line:** Ch. 8, §8.9 (inequality operators listed at line 1458) and §8.12.
- **Claim:** §8.9 covers `>`, `>=`, `<`, `<=`; `!=` is nowhere mentioned as unsupported.
- **Actual REPL output:** `> solve(x!=1,x)erro[sintaxe] coluna 9: '=' alone: use '==' for equations`
- **Severity:** missing
- **Proposed fix:** Add that `!=` is a syntax error; inequalities must be written with `>`, `>=`, `<` or `<=`.
