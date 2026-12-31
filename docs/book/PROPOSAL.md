# Proposal: Book Consistency Audit — Findings and Remediation Plan

*Status: draft for review. Produced by eight independent audits
(`docs/book/audits/audit-*.md`), each verifying one pair of chapters
against the real `smu_adapter` binary. No chapter or source file was
modified by the audit itself.*

## Summary

| Audit | Chapters | Findings | wrong-output | wrong-claim | missing | minor |
|-------|----------|----------|--------------|-------------|---------|-------|
| audit-01-02 | 01 Overview, 02 Arithmetic | 24 | 5 | 8 | 6 | 5 |
| audit-03-04 | 03 Algebra, 04 Differentiation | 32 | 11 | 6 | 14 | 1 |
| audit-05-06 | 05 Integration, 06 Limits & Series | 29 | 4 | 9 | 11 | 5 |
| audit-07-08 | 07 Sums & Products, 08 Equations | 25 | 7 | 7 | 6 | 5 |
| audit-09-10 | 09 ODEs, 10 Special Functions | 27 | 5 | 8 | 6 | 8 |
| audit-11-12 | 11 Trig & Hyperbolic, 12 Linear Algebra | 31 | 3 | 8 | 15 | 5 |
| audit-13-14 | 13 Complex, 14 Logic & Inequalities | 33 | 7 | 11 | 11 | 4 |
| audit-15-16 | 15 Lists, 16 Numerical & Formats | 34 | 8 | 12 | 10 | 4 |
| **Total** | **16** | **235** | **50** | **69** | **79** | **37** |

No chapter is fully consistent. The findings fall into four
cross-cutting themes, plus chapter-specific corrections.

## Cross-cutting themes

1. **Stale banners everywhere.** Every chapter embeds the banner
   `sm-ui 0.1 (rev 2d356634) | ... | catalogo confirmado: 137 funcs`.
   The binary now reports `rev b51e5c08` and `139 funcs` (after
   `cot`, `lcm`, and the `degree` work). This alone accounts for
   ~23 findings. Fix mechanically: regenerate banner blocks, or
   mark them as illustrative.
2. **The `_` (last result) lifetime is misdescribed.** Chapters 1,
   8, 9, 12 and 16 contradict each other and the binary on which
   commands set `_`, when it is unset, and whether `fix(_,...)` can
   follow `dsolve`/`fix`. One canonical rule, one example set.
3. **`cot` is no longer an unknown name.** Chapter 11 (and 15/16)
   still present it as absent; it is a definitional alias
   (`cos(x)/sin(x)`) since the `b51e5c08` work. Same for `lcm`,
   `besselj`/`bessely`, `harmonic`, `hypergeometric_2f1`.
4. **Decimal presentation is overstated as "exact".** Several
   chapters quote two-decimal `[exato]` answers (`0.33`, `0.67`,
   `2.08`, `-0.17`) as if exact. The rule is: rationals print at
   two decimals in the default format; `:format canonical` shows
   the fraction. State it once, in Chapter 2, and cross-reference.
5. **"No-op returns input" is now the contract, but chapters still
   describe refusals.** `apart(5)`, `apart(1/(x^2+1))`,
   `factor(1/(x+1))` now return the input untouched; the books
   (Ch. 3, 12, 16) still document refusals. Likewise `gcd` is
   variadic and `degree` accepts rational functions.

## Priority plan

### P0 — Wrong outputs / wrong claims (119 findings)

Fix the chapter (or the engine, where the binary is wrong), in
this order:

- **Engine bugs first.** Any `wrong-output` finding whose cause is
  in the engine (not the chapter) goes through the same
  probe → fix → corpus path used for `lim(0/0)`, `lim(x^0, inf)`
  and `logistic((u<=2), n)`. Candidates flagged by the audits
  include `sum(3^k,k,1,4)` (Chapter 7, reported as 121, should be
  120), `dsolve(homog, v, t)` renaming the variable, and
  `analyze_rational` dropping a shared-factor pole.
- **Chapter corrections.** Re-capture every verbatim block that
  diverges; fix claims about `numv` markers, `ndsolve` grids,
  `ode_series` coefficient order, `texp` expansion limits, and the
  `_` rules.

### P1 — Missing coverage (79 findings)

Add sections, in this order of value:

- Chapter 12: `cross`, `norm`, `dot` (matrix case), `vsub`, third
  LP sense `equal`, general-symbolic `eigenvectors`, 4×4
  `eigenvalues`.
- Chapter 15: `map` catalogue completeness, `apply` arity,
  `vadd`/`dot` as list operations, `part` on bound integers.
- Chapter 10: `gamma`/`harmonic` evaluation ceilings (20),
  `zeta_deriv` digitisation, `Si`/`Ci`/`Ei` exact infinities.
- Chapter 14: `recurrence` with non-integer coefficients,
  second-order forcing, complex roots of modulus ≠ 1.
- Chapter 9: hidden `riccati` and `bessel` dsolve classes.

### P2 — Minor / stale (37 findings)

Banner revisions, cross-reference numbers, transcript line
joining (prompt and output on one line), `canonical` described
as fully parenthesised, `:precision` replacement behaviour.

## Process proposed

1. Work through P0 in chapter order, one pair at a time (2
   agents), each fixing its chapters against the binary and
   adding a regression corpus case when the engine changes.
2. Then P1 additions, same pairing.
3. Then a mechanical pass: banners, cross-references, decimal
   presentation rule.
4. Re-run the full audit on the changed chapters before
   publishing; target zero `wrong-output` findings.

## Appendix — audit files

- `docs/book/audits/audit-01-02.md`
- `docs/book/audits/audit-03-04.md`
- `docs/book/audits/audit-05-06.md`
- `docs/book/audits/audit-07-08.md`
- `docs/book/audits/audit-09-10.md`
- `docs/book/audits/audit-11-12.md`
- `docs/book/audits/audit-13-14.md`
- `docs/book/audits/audit-15-16.md`
