# Engine bugs: Chapters 7 and 8

Method: every finding in `docs/book/audits/audit-07-08.md` (F-07-01 to
F-07-10, F-08-01 to F-08-15) was re-verified against the existing
binary

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

via `printf '...' | timeout 10 ./build/ui/smu_adapter`, in
session-preserving blocks where the finding depended on state
(bindings, `dsolve`/`fix`/`eval` sequences). Nothing was built and
no source file was edited.

## Verdict: no engine bugs found

All 25 findings were documentation errors — stale banner revision /
catalogue count, wrong transcribed outputs, wrong prose claims, or
missing behaviours — and were fixed in
`docs/book/07-sums-products.md` and `docs/book/08-equations.md`
with verbatim re-captures from the binary. No finding was left
unfixed because the binary behaves wrongly, and there is no entry
below of the form "chapter / input / actual output / expected
behaviour" because none qualified.

## Closest calls checked and not recorded as engine bugs

- **F-08-10, `solve(x^2==a^2,x)` giving `±abs(a)` for a free `a`.**
  This is the engine's real-parameter presentation for a symbolic
  parameter, not a wrong bound result: with `a=I` bound the engine
  substitutes first and returns `x=I` and `x=0-1I` (`±a`), and with
  `a=-3` bound it returns `x=-3` and `x=3`. The chapter now
  qualifies the `abs` forms as a real-parameter presentation rather
  than the complex solution set.
- **F-08-09, `solve(x==log(x),x)` / `solve(x==exp(x),x)` giving
  `x=-W(-1)`, `x=-Wm1(-1)` in `<unknown>` status.** The values are
  complex branch values (the branch point is `-1/e < -1`); the
  equations have no real solutions, and the engine correctly does
  not claim completeness. The chapter now says this instead of
  calling them "the two real solutions".
- **F-08-03 / F-08-04 / F-08-05 / F-08-06, `_` not set by a bare
  top-level `solve`.** `_` is established by `dsolve` and by
  `eval(solve(...))`, and `fix` neither establishes nor clears a
  previous `_`; the chapter transcripts were given the preceding
  `eval`/`dsolve` lines needed to reproduce them verbatim.
- **Limitations documented, not bugs:** the symbolic `k^8` boundary
  (F-07-04), `<unevaluated>` symbolic factorial sums (F-07-07),
  `Inf`/`INF` as ordinary symbols (F-07-06), and `simplify`/`eq`
  not recovering `3` from `log(8)/log(2)` (F-08-08) are
  engine-reach limits the chapters now record as observed
  behaviour.
