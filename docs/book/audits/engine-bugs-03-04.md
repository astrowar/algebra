# Engine bugs found while fixing Chapters 3 and 4

Binary tested: `./build/ui/smu_adapter`
(`sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts`),
with `printf '...' | timeout 10 ./build/ui/smu_adapter` in a fresh
session per transcript block. Every finding in
`docs/book/audits/audit-03-04.md` was re-probed against the binary
before the chapter text was changed. The chapter text was corrected
for documentation-only findings. The finding below is an engine
bug: the binary's output is wrong, so it was **not** fixed here
(no source file was edited) and is recorded instead.

## 1. C18 — `groebner` prints complex roots transposed and malformed

- **Chapter:** Chapter 3, §3.16 (`groebner`)
- **Inputs (verified verbatim):**

  ```text
  > groebner([x^2+1], [x])[exato] list(list(==(x,I)),list(==(x,0-1I)))

  > groebner([x^2+4], [x])[exato] list(list(==(x,0+2I)),list(==(x,0-2I)))

  > groebner([x^2+2*x+2], [x])[exato] list(list(==(x,-1+1I)),list(==(x,-1-1I)))
  ```

- **Actual output:** each solution pair is printed as
  `==(x, <value>)` — the `==` operator first, followed by a
  parenthesised `(x, <value>)` pair — instead of the
  `(x == <value>)` form used for real roots, e.g.
  `groebner([x^2-1], [x])` → `list(list((x==-1)),list((x==1)))`.
  The same transposition occurs for two variables:
  `groebner([x^2+1, y^2+1], [x, y])` →
  `list(list(==(x,I),==(y,I)),list(==(x,0-1I),==(y,I)),...)`.
- **Expected behaviour:** the same `(variable==value)` pair form
  as real roots, e.g.
  `groebner([x^2+1], [x])` →
  `list(list((x==I)),list((x==0-1I)))`,
  `groebner([x^2+4], [x])` →
  `list(list((x==0+2I)),list((x==0-2I)))`, and
  `groebner([x^2+2*x+2], [x])` →
  `list(list((x==-1+1I)),list((x==-1-1I)))`.
  The underlying root values are correct; only the printed
  representation is wrong. Chapter 3 §3.16 now flags this
  verbatim and labels it a known display defect; it does not
  present `==(x, ...)` as the normal output form.

## Checked and not engine bugs

The other 31 audit findings were verified as documentation-only
(stale claims, missing behaviour, or audit transcription errors),
not engine bugs, and were fixed in the chapter text:

- In particular, the `sin(y)` term in the audit's
  `texp(sin(3*x))` capture (C19) is an audit transcription
  error: the binary prints
  `(sin(x) * cos(x) + cos(x) * sin(x)) * cos(x) + (cos(x) * cos(x) - sin(x) * sin(x)) * sin(x)`,
  with every term in `x`, verified repeatedly.
- Pass-through behaviours documented as such in the chapters
  (`factor` on non-polynomial input, one-argument `apart`,
  `expand`/`simplify` keeping `y(x)` under `expand`, `D`
  returning `0` for a non-symbol variable, `degree`'s net
  exponent, `treduce` coefficient folding) produce
  mathematically correct values in the forms the chapters
  now describe.
