# Fix P0 #1/#2 — facade `NumericValue`: UB em `numeric_div` e zero silencioso em promoção mista

**Origem:** auditoria read-only da Zona 1 (core + expressão), itens P0 #1 e #2.
**Escopo:** somente `numeric_add/sub/mul/div/neg` (`core/numeric_facade.hpp`,
`src/core/numeric_core.cpp`), seu único consumidor interno
(`src/numeric/transcendent.cpp`, `numv_combine`) e os pins de `tests/core_numbers_test.cpp`.
Os demais P0 da auditoria (declarações `erf/floor/sign`, `operator<<` sob `SYMMATH_NO_IO`,
validação de fábricas, `gaussian_pow`, `rebuild`) ficam para lotes seguintes — não foram tocados.

## 1. Defeitos (RED, medido contra o `build/libsymmath.a` pré-fix)

### #1 — `numeric_div`: dereferência de `nullopt` (UB) quando o operando esquerdo é `MachineReal`

`src/core/numeric_core.cpp` (pré-fix, linhas 133-142): o guard olhava só `right.is_machine()`.
Com `left` MachineReal e `right` exato, caía no caminho exato e executava
`*left.to_rational()` sobre um `nullopt` (por design, `to_rational()` é ausência em
MachineReal). Probe RED:

```
numeric_div(NumericValue::machine(1.5), NumericValue::integer(2))
→ terminate called after throwing an instance of 'std::domain_error'
  what():  Rational: denominador zero
```

UB não determinística: aqui manifestou-se como `domain_error` espúrio do construtor de
`Rational` (valor lixo), não como recusa relacionada aos insumos. O mesmo caminho tinha
`quotient.value_or(Rational{})`, que converteria um `nullopt` de `canon_rat_div` em **zero
silencioso** em vez de ausência.

### #2 — `numeric_add/sub/mul` (e `numeric_div` via `promote_mixed`): zero silencioso fora de `double`

`promote_mixed` devolvia `NumericValue()` (zero **exato**, `kind == Integer`) quando algum
`to_double()` era `nullopt`, e o header afirmava “add/sub/mul nunca falham entre si”.
Probe RED:

```
big = rational(111…1 com 401 dígitos)          // to_double() == nullopt
numeric_add(NumericValue::machine(1.0), big)   // → kind=Integer, to_rational() == 0
```

Um resultado matemático falso, indistinguível de um zero legítimo. `numeric_neg` tinha o
mesmo fallback (`NumericValue{}`), inatingível para MachineReal hoje, mas com a mesma forma.

## 2. Decisão

Unificar as cinco operações em **`std::optional<NumericValue>`** — o canal que
`numeric_div` já usava e que `gaussian_*` / `RationalInterval` já usam. `nullopt` =
ausência nomeada, em exatamente dois casos:

1. denominador zero em `numeric_div` (exato ou MachineReal, em qualquer posição);
2. promoção mista em que algum operando exato está fora do alcance de `double`
   (`to_double()` ausente).

`exato + exato` nunca é `nullopt` (`canon_rat_*` é infalível). Alternativa considerada e
descartada: `reject_overflow` — magnitude fora de `double` é recusa recuperável do chamador
(análoga a `numeric_div` por zero), não erro de programação; abortar o processo seria
regressão de usabilidade, e manter `NumericValue` como retorno obrigaria a inventar um
sentinel novo.

**Breaking change (assumido e documentado, não silencioso):** `numeric_add/sub/mul/neg`
mudam de `NumericValue` para `std::optional<NumericValue>`. Único consumidor interno
(`numv_combine`, ramo exato+exato) foi adaptado; em `add/sub/mul` o `nullopt` é
inalcançável nesse ramo e, defensivamente, vira `NumvRefusal::DivisionByZero` (inalcançável
para `+ - *`, alcançável só para `/` por zero).

## 3. Correção

- `include/symmath/core/numeric_facade.hpp`: assinaturas `std::optional<NumericValue>` para
  as cinco operações; contrato reescrito (removido “nunca falham”, registrado o breaking
  change e a referência a este documento).
- `src/core/numeric_core.cpp`: `promote_mixed` → `std::optional<NumericValue>` (nunca
  `NumericValue()`); `numeric_div` promove sempre que **qualquer** operando é MachineReal,
  com checagem de denominador zero nos dois mundos; caminho exato guarda `to_rational()`
  antes de dereferenciar e devolve `nullopt` quando `canon_rat_div` é `nullopt` (sem
  `value_or(Rational{})`); `add/sub/mul/neg` guardam `to_rational()` defensivamente.
- `src/numeric/transcendent.cpp`: `numv_combine` consome o `optional`.
- Espelho vendorizado `esp32/repl_cardputer_slim/src/lib/` (cópias idênticas pré-fix)
  recebeu os mesmos três arquivos.

## 4. Pins (GREEN)

`tests/core_numbers_test.cpp`, cenário `numeric_core_facade` (prefixo `[AUDIT-P0-#1/#2]`):

| Pin | Esperado |
|---|---|
| `div(machine(1.5), integer(2))` | presente, `0.75` MachineReal |
| `div(machine(1.5), integer(0))` | `nullopt` |
| `div(integer(1), machine(4.0))` | presente, `0.25` MachineReal |
| `neg(machine(2.5))` | presente, `-2.5` |
| `add/sub/mul/div` com operando exato de 401 dígitos + MachineReal (ambas as ordens) | `nullopt` — nunca zero |
| `add/sub/mul/neg` exato+exato (regressão) | presentes, valores exatos |

Verificação: `cmake --build build --target symmath_contract_core` + execução da suíte
(1507 verificações, 0 falhas) e `ctest -R 'contract_core|gaussian'` (2/2). Probe GREEN
pós-fix: `div(machine 1.5, int 2) = 0.75`; `add(machine 1.0, huge) = nullopt`.
