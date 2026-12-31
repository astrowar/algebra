# Engine bugs: Chapters 11 and 12

Binary identity used for every probe below:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Method: every finding in `docs/book/audits/audit-11-12.md`
(F11-01 to F11-18 and F12-01 to F12-13) was re-verified
against the existing binary with
`printf '...' | timeout 10 ./build/ui/smu_adapter`, in
session-preserving blocks where the finding depended on state
(`format` transitions, `_`). Nothing was built and no source
file (`src/`, `ui/`, `include/`, `tests/`) was edited.

## Verdict: no engine bugs found

All 31 findings were documentation errors — stale banner
revision / catalog count, wrong prose claims about `cot`,
wrong claims about `format` transitions and `_`, or missing
behaviours — and were fixed in
`docs/book/11-trig-hyperbolic.md` and
`docs/book/12-linear-algebra.md` with verbatim re-captures
from the binary. Every re-verified output either is a correct
value (e.g. the `pi/12` radical values, the second
derivatives, the `texp` reciprocal expansions, the general
`eigenvectors([[a,b],[c,d]])` formula) or is an inert /
refused / `ausente` form that the chapters now record as
observed behaviour. No finding was left unfixed because the
binary returns a wrong value, and there is no entry below of
the form "chapter / input / actual output / expected
behaviour" because none qualified.

## Closest calls checked and not recorded as engine bugs

- **F12-02, `format` stickiness after `canonical`.**
  `format linear` / `format 2d` / `format standard` issued
  directly after `format canonical` still print `1/3`, while
  `format pretty` prints `0.33`. This is a transition rule
  of the session printer, already documented as "canonical
  stickiness" in Chapter 16 §16.6.2 (`pretty` is the reset);
  Chapter 12 now states the same rule with a verbatim
  transcript. It is a state-display quirk, not a wrong
  arithmetic value.
- **F11-06, `sec(0)` / `cos(0)^(-1)` inert.** The power form
  `cos(0)^(-1)` is printed back even though `1/cos(0)` is
  `1`. The printed form is correct but unevaluated, in line
  with the chapter's documented treatment of `sec`/`csc`
  unfoldings; no wrong value is produced.
- **F12-03, assignments do not set `_`.** `_` is the last
  *evaluated* result; `A = [[1,2],[3,4]]` leaves `_` unset
  (or at the previous evaluation). Chapter 12 now states
  this rule with verbatim transcripts.
- **Limitations documented, not bugs:** `texp` stopping at
  multiples of `4` (F11-09), pole limits returning
  `ausente ... <unknown>` (F11-12), `solve(sec(x)==1,x)`
  returning a single `<unknown>` solution (F11-13),
  definite `cot`/`csc`/`coth` integrals refused (F11-14),
  `rank`/`inverse` giving `<not-proven>` for transcendental
  entries (F12-12), and `vadd` leaving nested lists as an
  unevaluated `+` (F12-13) are engine-reach limits the
  chapters now record as observed behaviour.
