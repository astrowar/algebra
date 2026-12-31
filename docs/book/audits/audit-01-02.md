# Audit: Chapters 1 and 2 against the real REPL binary

Method: every verbatim output and behavioural claim below was checked with
`printf '...' | timeout 10 ./build/ui/smu_adapter` against the existing
binary. Nothing was built, and no chapter or source file was edited.

Binary identity used for all probes:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Verdict: **neither chapter is fully consistent with the binary.** Chapter 1
is broadly correct on session mechanics but has stale banner data, several
wrong transcripts, and two material behavioural errors (the `_` rule and
`:precision` replacement). Chapter 2 is arithmetically accurate on almost
every worked example, but its banner/catalogue count is wrong and stale,
and it overstates several `numv` guarantees.

Severity vocabulary used below: `wrong-output`, `wrong-claim`, `missing`,
`minor`. Each finding gives chapter, section/line, claim, actual REPL
output, severity, and a one-line proposed fix.

---

## Chapter 1 — `docs/book/01-overview.md`

### F-01 — Banner revision and catalogue count are stale everywhere

- **Chapter / section / line:** Ch. 1, §1.1, §1.2, §1.4.3, §1.16 — lines 22,
  49, 52–53, 70, 98, 111, 274, 1146.
- **Claim:** the build reports revision `2d356634` and a confirmed catalogue
  of `138 funcs, 3 consts`.
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'`
- **Severity:** wrong-output
- **Proposed fix:** Replace every `2d356634` / `138 funcs` with `77cba57d` /
  `139 funcs`, or state explicitly that the transcripts predate the current binary.

### F-02 — §1.2 transcripts for no-newline input, empty stdin, and empty lines do not match byte-for-byte

- **Chapter / section / line:** Ch. 1, §1.2 — lines 98–103, 111–117, 128–136.
- **Claim:** a final line without a trailing newline is followed by two blank
  lines; the empty-stdin prompt is printed as a bare `>`; empty lines appear
  as two bare `>` lines followed by `1+2[exato] 3` with no prompt on the
  result line.
- **Actual REPL output:** `printf '1+2'` ends with `> 1+2[exato] 3\n\n` (one
  blank line, no final prompt); empty stdin ends with `> \n` plus a trailing
  blank line; `printf '\n1+2\n'` gives `> \n> 1+2[exato] 3\n\n> \n` (every
  prompt is `> `, including on the result line).
- **Severity:** minor
- **Proposed fix:** Re-capture the three §1.2 blocks verbatim, preserving the
  `> ` prompt and the exact blank lines.

### F-03 — Multi-line continuation with the `...` prompt and `erro[delimitador]` are undocumented

- **Chapter / section / line:** Ch. 1, §1.1–§1.3 — lines 30–44, 196–200.
  The chapter says "one mathematical line at a time" and lists only the error
  families `sintaxe`, `nome-desconhecido`, `aridade`, `tamanho`.
- **Claim:** an unbalanced input is an ordinary per-line error, and the error
  families are the four listed above.
- **Actual REPL output:**
  `> (1+2... ` then `> )[exato] 3`; at end of input:
  `> erro[delimitador] coluna 1: end of input with '(' still open (input line 1, column 1)`.
  The same continuation happens for `[[1,2],` / `[3,4]]` and `sin(` / `1)`.
- **Severity:** missing
- **Proposed fix:** Add a short paragraph documenting the `...` continuation
  prompt, its effect on `:hist` (each physical line is recorded separately),
  and the `delimitador` error family.

### F-04 — Wrong error column for a missing right-hand side

- **Chapter / section / line:** Ch. 1, §1.6 — line 509.
- **Claim:** `x =` gives `erro[sintaxe] coluna 5: assignment requires a right-hand side`.
- **Actual REPL output:** `> x =erro[sintaxe] coluna 4: assignment requires a right-hand side`
- **Severity:** wrong-output
- **Proposed fix:** Change `coluna 5` to `coluna 4` at line 509.

### F-05 — The reserved-name rule is overstated: `i` and `function` can be bound

- **Chapter / section / line:** Ch. 1, §1.6 — lines 489–498.
- **Claim:** "Catalog functions, constants, and session commands are
  reserved", exemplified with `pi`, `sin` and `_`.
- **Actual REPL output:**
  `> i=1[exato] 1` (then `numv(i)` gives `~5.000000` after `i=5`);
  `> function=7[exato] 7`, and then `> function(x)[exato] 7 * x`.
  (`pi`, `sin`, `e`, `I`, `sqrt`, `det`, `help`, `clear` are indeed refused.)
- **Severity:** wrong-claim
- **Proposed fix:** Qualify the claim: `i` and `function` are bindable, and
  `i` is not reserved despite `:help` listing it under `constantes: pi e i`.

### F-06 — The `_` rule is wrong as a general statement: some "named engine commands" do set `_`

- **Chapter / section / line:** Ch. 1, §1.7 — lines 575–585; repeated in
  §1.17, lines 1219–1222.
- **Claim:** ordinary expression lines set `_`, but "lines that invoke the
  named engine commands do not", with the listed examples presented as the
  rule.
- **Actual REPL output:**
  `> dsolve(D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C1` then `> _[exato] exp(-x) * C1`;
  `> analyze_rational(1/(x-1),x)…` then `> _` returns the same list;
  `> recurrence([1],[1])[exato] 1` then `> _[exato] 1`.
  (The chapter's listed non-setters — `diff`, `simplify`, `expand`, `solve`,
  `numv`, `intg`, `lim`, `eq`, `list`, `texp` — were verified correctly.)
- **Severity:** wrong-claim
- **Proposed fix:** Replace the blanket rule with the verified set of
  non-setters and state that `dsolve`, `analyze_rational` and `recurrence`
  do set `_`.

### F-07 — First §1.9 `:vars` omits `_`, and declaration spacing is not normalised

- **Chapter / section / line:** Ch. 1, §1.9 — lines 678–685 and 737.
- **Claim:** after `y = function(x)` and `y`, `:vars` shows only
  `y = function(x)`; "`y=function( x )` declares exactly as `y = function(x)`
  does, and `:vars` always shows the normalised form."
- **Actual REPL output:** after `y = function(x)` then `y`, `:vars` shows
  `y = function(x)` **and** `_ = y`; after `y=function( x )`, `:vars` shows
  `y = function( x )` (inner spacing preserved).
- **Severity:** wrong-output
- **Proposed fix:** Add the missing `_ = y` line to the first §1.9 `:vars`
  block and delete/replace the normalisation claim.

### F-08 — §1.16 canonical example ignores the `x = 3` binding, and its `:vars` spacing is wrong for the spaced input shown

- **Chapter / section / line:** Ch. 1, §1.16 — lines 1159, 1168.
- **Claim:** in the continuous session, after `:format canonical`,
  `(1+x)*x` prints `mul(add(1,x),x)`; `:vars` shows `_ = (((3)+1) * 2)`.
- **Actual REPL output:**
  `> (1+x)*x[exato] 12` (because `x` is still bound to `3`);
  with the spaced input `x + 1` shown in the transcript, `:vars` shows
  `_ = (((3) + 1) * 2)`.
- **Severity:** wrong-output
- **Proposed fix:** Change the §1.16 result to `12` (or clear/rebind `x`
  before the format example) and use the spaced stored form for the spaced input.

### F-09 — `canonical` is not "the fully parenthesised, prefix-tree form" for all outputs

- **Chapter / section / line:** Ch. 1, §1.11 — line 802.
- **Claim:** `canonical` gives the fully parenthesised prefix-tree form.
- **Actual REPL output:** in `canonical` mode, `1/2` still prints `1/2`,
  `pi` still prints `pi`, `sin(x)` still prints `sin(x)`, `[[1,2],[3,4]]`
  still prints `list(list(1,2),list(3,4))`, and `det([[1,2],[3,4]])` still
  prints `-2`; only composite arithmetic such as `(1+x)*x` becomes
  `mul(add(1,x),x)`.
- **Severity:** wrong-claim
- **Proposed fix:** Qualify the description: `canonical` renders composite
  arithmetic operations as prefix trees, but leaves literals, symbols, calls
  and lists in their usual form.

### F-10 — Repeated `:precision` does not reliably replace the previous value

- **Chapter / section / line:** Ch. 1, §1.12 (and §2.10) — lines 864–930.
  The chapter treats each successful `:precision N` as replacing the setting.
- **Claim:** setting a new precision supersedes the old one (e.g. after
  `:precision 10`, a later `:precision 30` / `:precision off` fully replaces
  it; the same-length examples given do work).
- **Actual REPL output:**
  `:precision 12345` then `:precision 6` gives
  `precision: solicitada=62345 …`; `:precision 1000000` then `:precision 10`
  still gives `precision: solicitada=1000000 …` and `numv(pi)` reports
  `precisao:solicitada=1000000;fonte:session;efetiva=15`.
  (The new digits overwrite only the first characters of the previous value.)
- **Severity:** wrong-claim
- **Proposed fix:** Document that a shorter `:precision` value corrupts the
  previous setting instead of replacing it (or fix the parser buffer), and
  warn readers to use `:precision off` first.

### F-11 — Cross-references to §1.13 should be to §1.15

- **Chapter / section / line:** Ch. 1 — lines 44, 417, 857.
- **Claim:** "Section 1.13 summarises exactly what survives what" (line 44);
  §1.13 "demonstrates" that `:clear` keeps history/format/precision
  (line 417); `:format` survives `:clear` "Section 1.13" (line 857).
- **Actual REPL output:** none — §1.13 is `:width`/`:height`; the
  survival table and demonstrations are in §1.15.
- **Severity:** minor
- **Proposed fix:** Change the three §1.13 references to §1.15.

### F-12 — `eval` does not always print the same result as the standalone line

- **Chapter / section / line:** Ch. 1, §1.8 — lines 655–665.
- **Claim:** "`eval(e)` evaluates the single expression `e` and prints the
  same result a standalone line would."
- **Actual REPL output:** standalone `numv(pi)` prints the full `condicoes:`
  block, but `> eval(numv(pi))[aproximado] ~3.141593` prints the short form
  with no `condicoes:` block (and `eval(diff(x^2,x))` does set `_`, unlike
  `diff` alone).
- **Severity:** wrong-claim
- **Proposed fix:** Qualify the claim: `eval` is value-equivalent but may
  drop the `condicoes:` block of `numv` and always sets `_`.

### F-13 — Bare `==` equivalence lines are undocumented

- **Chapter / section / line:** Ch. 1, §1.3/§1.8 — no example of a bare
  `lhs == rhs` line (only `eq`/`solve` and the `:help` line).
- **Claim:** not made; the chapter does not show what a bare `==` line does.
- **Actual REPL output:**
  `> 1==1[exato] <decidido> verdadeiro`; `> 1==2[exato] <decidido> falso`;
  `> x==x[exato] <decidido> verdadeiro`; `> x==1[exato] x==1`.
- **Severity:** missing
- **Proposed fix:** Add one paragraph showing bare `==` decision lines and
  the undecided case `x==1`.

### F-14 — Several transcripts split prompt and output onto separate lines, contrary to the actual joining

- **Chapter / section / line:** Ch. 1, §1.5 — lines 308–325; §1.9 `:vars`
  blocks (e.g. lines 680–685).
- **Claim:** the blocks present, e.g., `> :version` on one line and
  `sm-ui 0.1 (C99 core; engine via interface)` on the next, as a capture.
- **Actual REPL output:** `> :versionsm-ui 0.1 (C99 core; engine via interface)`
  on a single line (likewise `> :varsbindings de sessao:`).
- **Severity:** minor
- **Proposed fix:** Re-join those prompt/result pairs onto single lines, as
  in the §1.4 examples.

---

## Chapter 2 — `docs/book/02-arithmetic.md`

### F-15 — Banner catalogue count is wrong and disagrees with Chapter 1

- **Chapter / section / line:** Ch. 2, §2.1 — line 15.
- **Claim:** `sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts`.
- **Actual REPL output:**
  `sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts`.
  Chapter 1 claims `138 funcs`, so the two chapters also disagree with each
  other.
- **Severity:** wrong-output
- **Proposed fix:** Use the same current banner (`77cba57d`, `139 funcs`) in
  both chapters.

### F-16 — Wrong `numv` cross-references and omission of the `numeric` alias in §2.1

- **Chapter / section / line:** Ch. 2, §2.1 — lines 26–27; §2.3.1 — line 291.
- **Claim:** `[aproximado]` is "only ever produced when you ask for it
  explicitly, with `numv` (see §2.8)", and "use `numv` (§2.8)".
- **Actual REPL output:** `numv` is §2.9, not §2.8 (which is the constants
  section); `> numeric(pi)[aproximado] <machine-approximation> ~3.141593`
  produces the same marker, so "only … with `numv`" omits the alias.
- **Severity:** minor
- **Proposed fix:** Change both cross-references to §2.9 and write
  "`numv`/`numeric`" in the §2.1 bullet.

### F-17 — Decimal-literal range rule is incomplete: the scaled mantissa and scale must fit in `int64`

- **Chapter / section / line:** Ch. 2, §2.2.1 — lines 140–142; §2.4 —
  lines 298–300.
- **Claim:** decimal literals are exact rationals; the only range example is
  `9e18` accepted / `1e19` refused, "because the former fits and the latter
  does not".
- **Actual REPL output:**
  `> 9223372036854775807.0recusado: … <decimal_fora_do_alcance> coluna 1`
  (value itself fits, scaled numerator `…8070` does not);
  `> 0.1234567890123456789recusado: … <decimal_fora_do_alcance> coluna 1`;
  `> 1e-19recusado: … <decimal_fora_do_alcance> coluna 1`, while
  `> 9.223372036854775807e18[exato] 9223372036854775807` and
  `> 1e-18[exato] 0.00` are accepted.
- **Severity:** missing
- **Proposed fix:** State the rule as: the unscaled mantissa integer and the
  power-of-ten scale must both fit in `int64`, not merely the displayed value.

### F-18 — "`numv` always marks itself `[aproximado]`" is false, including against §2.9.1 itself

- **Chapter / section / line:** Ch. 2, §2.12 — lines 1142–1145.
- **Claim:** "`numv` is the only way to see more decimals, and it always
  marks itself `[aproximado]`."
- **Actual REPL output:**
  `> numv(I)[exato] I` with `condicoes: metodo:trajetoria_exata_qi`;
  `> numv(3+4*I)[exato] 3 + 4 * I`;
  `> numv((1+I)^2)[exato] 2 * I` (all shown in §2.9.1, lines 833–843).
- **Severity:** wrong-claim
- **Proposed fix:** Delete "always": `numv` returns `[exato]` for
  Gaussian-integer trajectories, as §2.9.1 already shows.

### F-19 — No criterion for short vs. full `numv` output, the method list is incomplete, and `efetiva=0` contradicts §2.10

- **Chapter / section / line:** Ch. 2, §2.9.1 — lines 728–754; §2.10 —
  lines 912–913.
- **Claim:** the `metodo:` list (line 750) covers the routes, and "requested
  ≤ 15 becomes effective as requested".
- **Actual REPL output:**
  `numv(sin(1))` is short (no block), but `numv(sin(pi))` is full with
  `metodo:fn_digitizada` and `precisao:solicitada=16;efetiva=0`
  (`numv(sin(pi),10)` gives `efetiva=0` too); `numv(sqrt(pi))` uses
  `metodo:potencia_fracionaria`, which is not in the line-750 list
  (only `potencia_fracionaria_principal` is).
- **Severity:** wrong-claim
- **Proposed fix:** State that the short/full choice and `efetiva=0` for
  `sin(pi)` are exceptions, and add `potencia_fracionaria` to the method list.

### F-20 — `erro_acotado:max=0.0e+00` does not mean the printed large integer is exact

- **Chapter / section / line:** Ch. 2, §2.9.1 — lines 801–804.
- **Claim:** read `erro_acotado:max=0.0e+00` as "exact, no rounding
  introduced", e.g. for `folha_exata`.
- **Actual REPL output:**
  `> numv(999999999999)[aproximado] <machine-approximation> ~999999999999.000064`
  with `metodo:folha_exata` and `erro_acotado:max=0.0e+00`;
  `> numv(1000000000001)[aproximado] … ~1000000000000.999936` (same claim).
- **Severity:** wrong-claim
- **Proposed fix:** Limit the "exact" reading to small `folha_exata` values,
  or note that large integers above roughly 10^12 may misprint the fractional
  part despite `erro_acotado:max=0.0e+00`.

### F-21 — The `numv` large-integer range boundary is never stated

- **Chapter / section / line:** Ch. 2, §2.11 — lines 1053–1078.
- **Claim:** `numv(10^10)` works, `numv(10^18)` and `numv(2^100)` report
  `<numeric-fora-de-range>`.
- **Actual REPL output:** the boundary is `18446744073709`:
  `> numv(18446744073709)[aproximado] … ~18446744073709.000704` but
  `> numv(18446744073710)[aproximado] … <numeric-fora-de-range>`.
- **Severity:** missing
- **Proposed fix:** State the exact `numv` integer bound 18446744073709 in
  §2.11 instead of only the two distant examples.

### F-22 — Implicit multiplication: a function name without parentheses is a symbol, not a call

- **Chapter / section / line:** Ch. 2, §2.7 — lines 541–577.
- **Claim:** juxtaposition multiplies, e.g. `2sin(1)`, `sin(x)cos(x)`; the
  only trap shown is `x(x+1)`.
- **Actual REPL output:** `> sin x[exato] sin * x` — `sin` without `()` is
  treated as an ordinary symbol, not `sin(x)`; likewise `2^2 3` gives `12`
  and `x 2` gives `x * 2`.
- **Severity:** missing
- **Proposed fix:** Add `sin x` → `sin * x` as a juxtaposition trap in §2.7.

### F-23 — The `I` arithmetic is understated as "only `I^2 = -1`"

- **Chapter / section / line:** Ch. 2, §2.8 — lines 660–670.
- **Claim:** "`I` is the only one of the three that has an exact arithmetic
  rule in this chapter, `I^2 = -1`."
- **Actual REPL output:**
  `> I^3[exato] -I`; `> I^4[exato] 1`; `> 2*I[exato] 0+2I`;
  `> I^2+1[exato] 0`; `> I-I[exato] 0` (while `I+I` does stay `I + I`).
- **Severity:** missing
- **Proposed fix:** Extend §2.8 with the `I^3`, `I^4`, `2*I` and `I^2+1`
  examples, noting the `I+I` non-folding as the exception.

### F-24 — Negative integer-literal asymmetry is not mentioned

- **Chapter / section / line:** Ch. 2, §2.2.1 — lines 107–117.
- **Claim:** "The largest accepted literal is `9223372036854775807`; one more
  is refused … with a column number."
- **Actual REPL output:**
  `> -9223372036854775807[exato] -9223372036854775807` but
  `> -9223372036854775808recusado: … <integer_fora_do_alcance> coluna 2`
  (column 2, not column 1; the negative bound is the same magnitude).
- **Severity:** minor
- **Proposed fix:** Add one sentence that the bound applies to magnitude, so
  `-9223372036854775808` is also refused, at column 2.
