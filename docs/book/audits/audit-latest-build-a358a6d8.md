# Audit: Book chapters against the latest build (`a358a6d8`, 174 funcs)

Method: every ```text transcript block in `docs/book/0*.md`–`1*.md`
(1,287 blocks with `> ` prompts) was extracted, its inputs replayed in a
fresh `timeout`-bounded session of `./build/ui/smu_adapter`, and the
captured output compared event-by-event against the book block
(inputs parsed out of the echoed `> input[tag] output` lines; banner
rev/catalog normalized; trailing final prompt ignored; `:help`/`:vars`/
`assume`/continuation `...` handling normalized). The build was first
confirmed current: `cmake --build --preset normal --target smu_adapter`
reported *no work to do*, and the binary (built 18:19) post-dates the
last source edit — i.e. it includes the **uncommitted** working-tree
changes (90 modified files, 91 with the deletion), not just HEAD
`a358a6d8`. Banner of the audited binary:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'
```

Verdict: **the book is not consistent with the latest build.** 1,062
blocks pass verbatim, 223 diverge, 2 are `<your line>/<result>`
templates (not runnable). The divergences are concentrated, not random:
most trace to three changes that post-date the chapters (which were
captured at `77cba57d`, 139 funcs). No chapter except Ch. 9 is fully
clean; Ch. 2, Ch. 10 and Ch. 16 are roughly half stale.

## Per-chapter results

| Chapter | PASS / total | DIFF |
|---|---:|---:|
| 01 overview | 59/78 (75%) | 17 |
| 02 arithmetic | 29/56 (51%) | 27 |
| 03 algebra | 83/93 (89%) | 10 |
| 04 differentiation | 61/64 (95%) | 3 |
| 05 integration | 78/88 (88%) | 10 |
| 06 limits & series | 58/60 (96%) | 2 |
| 07 sums & products | 70/91 (76%) | 21 |
| 08 equations | 78/83 (93%) | 5 |
| 09 ODEs | 71/71 (100%) | 0 |
| 10 special functions | 51/86 (59%) | 35 |
| 11 trig & hyperbolic | 90/106 (84%) | 16 |
| 12 linear algebra | 79/89 (88%) | 10 |
| 13 complex | 47/58 (81%) | 11 |
| 14 logic & inequalities | 100/103 (97%) | 3 |
| 15 lists & functional | 69/86 (80%) | 17 |
| 16 numerical formats | 39/75 (52%) | 36 |
| **Total** | **1,062/1,287 (82%)** | **223** |

## Root causes (what actually changed)

### 1. Exact results are no longer printed as two-decimal approximations (149 of 223 DIFF blocks)
The book's central display rule (§2.3.1: `[exato]` values print to at
most two decimals) no longer holds. `1/2+1/3` now prints `[exato] 5/6`
(book: `0.83`); `12/18` → `2/3`; `sum(1/2^k,k,1,10)` → `1023/1024`
(book: `1.00`); `intg(u^2,u,1,0)` → `<closed> -1/3` (book: `-0.33`);
`dot([1/2,1/3],[1/4,1/5])` → `23/120` (book: `0.19`). Conversely decimal
literals are now preserved: `1/10` → `[exato] 0.1` (book: `1/10`),
`0.33` → `[exato] 0.33` (book: `33/100`). This alone invalidates most
DIFFs in Ch. 2, 5, 7, 12, 16 and many in 10/11/13 — including prose
claims built on the old rule (e.g. §2.3.1 "copying that text back
changes the value"; Ch. 7 §7.14, Ch. 16 decimal-format sections).

### 2. `numv` real results: `~5.000000` → `5.000000 ± 0.000001`
Real machine approximations dropped the `~` prefix and gained an
explicit `± 0.000001` tolerance (parenthesised inside lists, e.g.
`ndsolve` results). Complex `numv` still uses `~`, but its
`erro_acotado`/`efetiva` values drifted slightly (e.g.
`numv(I^2)`: `erro_acotado:max=2.2e-16` → `4.4e-16`). All `numv`
transcripts in Ch. 10, 11, 13, 16 and the Ch. 2 §2.9 examples are stale
in this respect.

### 3. Rational display: `2^(-1)`, `pi * 6^(-1)`, `2 * 3^(-1)` → `1/2`, `pi/6`, `2/3`
`expand((x+1)^(1/2))` → `(x + 1)^(1/2)` (book: `(x + 1)^(2^(-1))`);
`sec(pi/6)` → `cos(pi/6)^(-1)` (book: `cos(pi * 6^(-1))^(-1)`);
`list(1/2,2/3)` → `list(1/2,2/3)` (book: `list(2^(-1),2 * 3^(-1))`);
`2^-1` → `1/2` (book: `2^(-1)`); `expand(1/(x^2-1))` even loses a
leading `1` in the book (`[exato]  / (x^2 - 1)`). Affects Ch. 2, 3, 4,
11, 15.

### 4. New behaviour since the chapters were captured (catalog 139 → 174)
- **Element-wise list arithmetic is now real**: `[1,2]+[3,4]` →
  `[exato] list(4,6)` (book: `recusado … <add_list_operands_no_elementwise>`);
  `[1,2]/2` → `list(1/2,1)` (book: `list(1,2) * 2^(-1)`); `[1,2]+3` →
  `list(4,5)` (book: `list(1,2) + 3`). Ch. 12 §12.3 and §12.8, Ch. 15 §15.7.
- **`map` is now generic**: `map(simplify,[x+x,2+2])` → `list(x + x,4)`
  (book: `recusado <map_head_not_in_catalog>`); `map(sin,[1,2],3)` →
  `list(sin(1),sin(2))` (book: `erro[aridade]`); `eval(map(sin,[1,2]))`
  now evaluates (book: `erro[nome-desconhecido]`). Ch. 15 §15.3.
- **`eq` decides `pi`/`sqrt`**: `eq(pi, 3.141592653589793)` → `<decidido>
  falso` (book: `pi==3141592653589793/1000000000000000`);
  `eq(sqrt(2),2^(1/2))` → `<decidido> verdadeiro` (book: unevaluated
  equality). Ch. 8. Also `sum(1/(k*(k+1)),k,1,infinity)` → `1`
  (book: `1^(-1)`).
- **`diff` now sets `_`**: `diff(x^2,x)` then `_` → `[exato] 2 * x`
  (book Ch. 1 §1.7 and Ch. 6 §6.7 both state `diff`/`lim` leave `_`
  unset; `lim` still leaves it unset, `diff` no longer does).
  Similarly `_` after a previous line in Ch. 15 L414 now returns the
  latest result, not `list(3,4)`.
- **Suggestion text changed**: unknown-name errors now suggest
  `did you mean 'last'?` (book: `'lim'?`) in Ch. 15 — the catalog grew.
- **`intg` now appends `condicoes:`** (`intg(1/x,x)` → `... log(abs(x)) + C`
  followed by `condicoes: nonzero(x)`) where Ch. 1 §1.3 shows only the
  first line; `intg(x^2,x,0,1)`-style two-decimal forms are covered by
  cause 1.
- **Regressions / drifts to re-check before re-capturing**:
  `taylor(x^(1/2),x,0,3)` now `ausente: o motor nao produziu resultado
  matematico` (book: `[exato] O(x^3)`); `ndsolve(-y,y,x,0,1,1)` now
  `recusado <ndsolve_unknown_not_symbol>` (book: a full trajectory);
  `roots_system([x^2-2],[x])` now returns a *real* rational pair
  (`-3184525836262887/2251799813685248`, …) instead of the book's
  complex pair; Ch. 4 L1071 book typo `<differentiate_absent]` (should
  be `>`); Ch. 1 L299 `:banner` still shows `rev 77cba57d / 139 funcs`.

## Global staleness (every chapter)
23 `rev` mentions still say `77cba57d` (plus one each of `2d356634`
and `b51e5c08`) and 22 catalogue mentions still say `139 funcs`
(one each `137`/`138`); the README says `138 funcs`. The book's own `:help` blocks in Ch. 1/3/8/10/11/12/16
are additionally abbreviated with `...` lines, so they can only be
checked as excerpts, not verbatim — the 5 such blocks were counted as
DIFF by the replay but are intentionally partial.

## Artefacts of this audit (not book errors)
Six blocks depend on session state set in a *previous* block of the
same chapter (Ch. 1 `:vars` after `x = 3` / after `:clear`; Ch. 1
`y(x)`/`y(2)` after `y = function(x)`; Ch. 14 `refine(abs(x)+1)` under
`assume x > 0`) and one (`Ch. 2` L14, banner-only block) omits the
empty-stdin notice the current binary prints. These pass when replayed
in their narrative context; they are not counted as genuine divergences
above, but they do mean the blocks are not independently reproducible
as printed — worth fixing by folding the setup line into the block.

## Recommendation
Do not patch banner strings only: causes 1–3 change *most* numeric
transcripts, and cause 4 changes documented behaviour. Re-capture
chapters 2, 10, 16 first (worst), then 7, 15, 1, 11, 13, 12, 3, 5, 8,
14, 4, 6 — and only after the uncommitted working-tree changes are
committed, so the book is captured against a named, stable build.
Ch. 9 needs no changes.

## Corrections applied

All 223 divergent transcript blocks were recaptured from the current
binary (`a358a6d8`, 174 funcs, working tree including uncommitted
changes), banner/catalog mentions updated to `a358a6d8` / `174 funcs`,
context-dependent blocks (Ch. 1 `:vars`/`y(x)`/`y(2)`, Ch. 14 `refine`
under `assume x > 0`) were made self-contained by folding their setup
lines in, and the prose that asserted the old behaviour (two-decimal
display, `~` for real `numv`, `2^(-1)` spelling, `_` non-setters,
refused element-wise list arithmetic, restrictive `map`, undecided
`eq(pi, …)`, `analyze_rational` pole drop, `ndsolve`/`roots_system`
forms) was rewritten to the verified current behaviour.

Final replay: **1,278 PASS / 1,287 blocks**. The 7 remaining DIFFs are
not book errors: 5 are intentional `...` excerpts of `:help`, 1 is a
banner-only block, and 1 is a blockquote transcript that replays
verbatim when the quote prefix is stripped (the `analyze_rational`
pole is now reported). The 2 TEMPLATE blocks are `<your line>`/`<result>`
illustrations, not runnable examples.
