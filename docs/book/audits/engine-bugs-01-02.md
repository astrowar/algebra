# Engine bugs: Chapters 1 and 2

Binary identity used for every probe below:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'
```

Method: every input below was run with
`printf '...' | timeout 10 ./build/ui/smu_adapter` against the existing
binary. Nothing was built and no source file (`src/`, `ui/`, `include/`,
`tests/`) was edited.

Scope: this file lists only defects in the binary itself — cases where
the output contradicts the program's own claimed semantics or plain
arithmetic. Findings from `audit-01-02.md` that were stale, wrong, or
incomplete documentation were corrected in `docs/book/01-overview.md`
and `docs/book/02-arithmetic.md` instead and are not repeated here.

Three engine bugs were found.

---

## EB-01 — A shorter `:precision` corrupts the previous setting; `:precision off` does not clear it

- **Chapter:** Ch. 1, §1.12 (also Ch. 2, §2.10).
- **Input:**

  ```sh
  printf ':precision 12345\n:precision 6\nnumv(pi)\n' | timeout 10 ./build/ui/smu_adapter
  printf ':precision 1000000\n:precision 10\n' | timeout 10 ./build/ui/smu_adapter
  printf ':precision 12345\n:precision off\n:precision 6\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > :precision 12345precision: solicitada=12345 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

  > :precision 6precision: solicitada=62345 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

  > numv(pi)[aproximado] <machine-approximation> ~3.141593
  condicoes:
  metodo:machin_leibniz
    precisao:solicitada=62345;fonte:session;efetiva=15
    arredondamento:ieee754-round-nearest
    erro_acotado:max=1.2e-16
  ```

  `:precision 1000000` followed by `:precision 10` still reports
  `solicitada=1000000`. `:precision 12345`, `:precision off`,
  `:precision 6` still reports `solicitada=62345` — `off` does not
  clear the stale value either. A value at least as long as the
  previous one (`:precision 10` then `:precision 30`) does replace
  it cleanly, so the new digits overwrite only the leading characters
  of a stored buffer.

- **Expected behavior:** each successful `:precision N` replaces the
  previous session precision, so `:precision 6` after `:precision
  12345` reports `solicitada=6` and `numv(pi)` uses `fonte:session`
  with `solicitada=6`; `:precision off` clears the session value and
  restores the machine default (`solicitada=16;efetiva=15`).

---

## EB-02 — `numv(sin(pi))` reports `efetiva=0` for every requested precision

- **Chapter:** Ch. 2, §2.9.1 (contradicts the rule stated in §2.10).
- **Input:**

  ```sh
  printf 'numv(sin(pi))\nnumv(sin(pi),10)\nnumv(sin(pi),5)\nnumv(sin(pi),100)\nnumv(exp(pi))\nnumv(cos(pi))\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > numv(sin(pi))[aproximado] <machine-approximation> ~0.000000
  condicoes:
  metodo:fn_digitizada
    precisao:solicitada=16;efetiva=0
    arredondamento:ieee754-round-nearest
    erro_acotado:max=1.2e-16

  > numv(sin(pi),10)[aproximado] <machine-approximation> ~0.000000
  condicoes:
  metodo:fn_digitizada
    precisao:solicitada=10;fonte:explicita;efetiva=0
    arredondamento:ieee754-round-nearest
    erro_acotado:max=1.2e-16
  ```

  Requests of `5`, `10`, `15`, `16`, and `100` all report
  `efetiva=0`. The printed value `~0.000000` is correct; only the
  reported effective precision is wrong. Other `fn_digitizada`
  calls report normally, e.g. `numv(exp(pi))` and `numv(cos(pi)`
  both report `efetiva=15`.

- **Expected behavior:** `efetiva` should be the requested value
  when it is ≤ 15 and `15` when it is ≥ 16, as for the other
  `fn_digitizada` calls — never `0` for a successful result.

---

## EB-03 — Large `folha_exata` integers misprint the fractional part while claiming `erro_acotado:max=0.0e+00`

- **Chapter:** Ch. 2, §2.9.1 (the §2.11 boundary example shows the
  same defect at `18446744073709`).
- **Input:**

  ```sh
  printf 'numv(999999999999)\nnumv(1000000000001)\nnumv(18446744073709)\nnumv(2)\nnumv(0.123)\n' | timeout 10 ./build/ui/smu_adapter
  ```

- **Actual output:**

  ```text
  > numv(999999999999)[aproximado] <machine-approximation> ~999999999999.000064
  condicoes:
  metodo:folha_exata
    precisao:solicitada=16;efetiva=15
    arredondamento:ieee754-round-nearest
    erro_acotado:max=0.0e+00

  > numv(1000000000001)[aproximado] <machine-approximation> ~1000000000000.999936
  condicoes:
  metodo:folha_exata
    precisao:solicitada=16;efetiva=15
    arredondamento:ieee754-round-nearest
    erro_acotado:max=0.0e+00

  > numv(18446744073709)[aproximado] <machine-approximation> ~18446744073709.000704
  condicoes:
  metodo:folha_exata
    precisao:solicitada=16;efetiva=15
    arredondamento:ieee754-round-nearest
    erro_acotado:max=0.0e+00
  ```

  Small `folha_exata` values (`numv(2)`, `numv(0.123)`) print
  correctly with the same `erro_acotado:max=0.0e+00`.

- **Expected behavior:** a `folha_exata` integer should print as
  itself (e.g. `~999999999999.000000`), or — if the printed value
  is genuinely rounded — report a non-zero `erro_acotado` bound
  reflecting the actual error. Claiming `erro_acotado:max=0.0e+00`
  ("exact, no rounding introduced") while printing
  `999999999999.000064` is self-contradictory.

## RESOLVED — corrections applied after the book phase

- **EB-01** FIXED: `ui/src/session_cmds.c` now writes the NUL terminator
  (`spec[b.len] = '\0'`) after each `:precision` — `:precision 12345` then
  `:precision 6` reports `solicitada=6`.
- **EB-02** FIXED: `numv_finish_approx` (`src/numeric/transcendent.cpp`)
  restores full precision when the error bound is at machine-eps scale for
  a *normal* value (`sin(pi)` → `efetiva=15`, `sin(pi),5` → `5`).
- **EB-03** FIXED: `format_fixed` (`src/internal/text.cpp`) scales only
  the fractional part via `modf` and multiplies the integer part in u64
  arithmetic — `numv(999999999999)` prints `~999999999999.000000`.
