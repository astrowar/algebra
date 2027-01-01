# SymMath v2 — Algebraic extensions: implementation report (Phases A & B)

Spec: `docs/symmath_v2_extensoes_algebricas_exatas.md` (§13 generator, §15.2 checklist).
Status: **Phases A and B implemented. Phases C, D, E explicitly `Unsupported`.**
No commit was made. Pre-existing uncommitted modifications were left untouched
(snapshot: `/tmp/v2_start_status.txt`).

## 1. Inventory findings (as found)

- Kernel: existing `Integer`/`Rational` (`include/symmath/core/integer.hpp`,
  `rational_value.hpp`), dense rational-polynomial helpers in the algebra
  sources, no `Context`/arena/handle system — so `Field`/`Element`/`Number`
  are value types carrying their monic modulus; "same field" = identical
  monic modulus.
- No existing exact algebraic-number code to reuse; `solve`/`at`/`numv` do
  not integrate algebraic numbers (B31/B32 are API-level only).
- Build: fresh `build-v2`, Ninja, Release, `SYMMATH_BUILD_UI=OFF`.

## 2. Files changed (assistant's own)

Production:
- `include/symmath/algebra/algebraic.hpp` — public API (Phase A/B + C/D/E stubs).
- `src/algebra/algebraic_internal.hpp` — shared dense rational-polynomial kernel.
- `src/algebra/algebraic_field.cpp` — Phase A.
- `src/algebra/algebraic_root.cpp` — Phase B.
- `CMakeLists.txt` — two new sources + `symmath_algebraic` test target +
  `symmath_algebraic_harness`.

Tests / generator (host-only SymPy generator is **not** linked into the product):
- `tests/algebraic_field_test.cpp` — suites `algebraic_field` (A01–A74),
  `algebraic_root` (B01–B35).
- `tests/algebraic_harness.cpp` — differential harness consuming JSONL at runtime.
- `tools/gen_algebraic_cases.py` — spec §13 generator.

No production code contains hardcoded spec cases, minimal-polynomial tables,
root lists, or example-specific tables. Test oracles are exact rational
coefficient vectors / intervals, never the CAS's own `simplify`/`eq`.

## 3. Design decisions

- **Proof-based irreducibility.** `make_field` refuses unproven moduli
  (`UnknownIrreducibility` / `BudgetExceeded`) and proved-reducible ones
  (`ReducibleModulus`). Certificates: degree-1, degree-2 discriminant,
  Eisenstein + translated Eisenstein, and modular factorization /
  Hensel lifting / Mignotte bound.
- **Monic-transform factorization.** Hensel lifting is sound only for monic
  inputs, so factorization runs on `F(t) = L^{n-1}·f(t/L)` (monic, `L` = lead
  of `f`) and factors are mapped back by a divisor search on `L` with exact
  division verification. (A pre-transform version missed non-monic small
  factors, e.g. `10591924:110:red`.)
- **Hensel Newton system** allows the cofactor's leading coefficient to evolve
  while the lifted factor stays monic; free variables in singular-but-consistent
  systems are set to 0; every lift is verified by exact division.
- **Real root isolation** uses the squarefree part, Sturm sequences, Cauchy
  bound, rational bisection, integer-aligned initial partition. Embedded
  `Number` = irreducible minpoly + isolating interval, canonical coefficients
  `[0,1]`. `ALG1` serialization round-trips with revalidation.
- **Number arithmetic** only for same minpoly + same embedding, or rational
  coercion; otherwise `Unsupported` (compositum is Phase C).
- **Inversion** first tries a modular inverse (CRT over 31-bit primes +
  rational reconstruction) accepted only after exact verification
  `candidate·a ≡ 1 (mod m)`; falls back to rational extended gcd. This landed
  after the last full green run (see §5).

## 4. Test results

Last full green run (before the modular-inverse optimization):

```
./build-v2/symmath_algebraic algebraic
  suites=2 verificacoes=372 falhas=0          (algebraic_field 268 + algebraic_root 104)

python3 tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 100 > /tmp/alg_cases100.jsonl
./build-v2/symmath_algebraic_harness --input /tmp/alg_cases100.jsonl
  algebraic_harness: cases=120 checks=4700 failures=0
```

Harness families: `eisenstein`, `affine`, `reciprocal`, `random_irreducible`,
degrees 2–12, 20 negative (reducible) fixtures. The 500-case corpus was
generated (`--count 500`, 600 lines) but the harness run timed out at 600 s
— performance, not correctness (a handful of 80-bit-coefficient degree-11/12
cases dominated, driven by Rational-xgcd coefficient growth to ~12k bits;
addressed by the modular inverse, §3).

## 5. PENDING (not yet re-verified after the modular-inverse change)

1. Re-run suites + 100-case harness end-to-end with the new `inv` path:
   ```
   cmake --build build-v2 --target symmath_algebraic symmath_algebraic_harness -j10
   ./build-v2/symmath_algebraic algebraic
   ./build-v2/symmath_algebraic_harness --input /tmp/alg_cases100.jsonl
   ```
   (Build succeeds; the suite run was still progressing when the run was cut.)
2. 500-case harness:
   ```
   ./build-v2/symmath_algebraic_harness --input /tmp/alg_cases500.jsonl
   ```
3. Broader regression (`ctest -R algebraic` and solver/gaussian/core subsets)
   and an ASan/UBSan build of the algebraic target — not run.
4. ROM re-measurement of `embedded_min` after a rebuild (current binary
   predates the algebraic code).

## 6. ROM (baseline, fresh `build-v2` before changes → after)

| artifact | baseline | after | delta |
|---|---|---|---|
| `libsymmath.a` | 10,254,724 | 10,625,510 | **+370,786** |
| `embedded_min` (file) | 1,876,296 | not rebuilt (pending) | — |
| `embedded_min` `.text` | 1,431,536 | 1,431,536 (stale binary) | pending |
| `embedded_min` `.rodata` | 9,736 | 9,736 (stale binary) | pending |

## 7. §15.2 checklist status

- Phases A (exact field arithmetic, norm/trace/minpoly/eval/as_rational,
  budget/edge handling incl. `INT64_MIN`) and B (rootof, isolation, Sturm
  counting, `Number` arithmetic, `ALG1` serialization, Phase C/D/E stubs
  returning `Unsupported`, `expression_integration_supported() == false`):
  implemented and covered by the suites/harness above.
- **Not done / `Unsupported`:** Phase C (composita, `compose_fields`,
  `root_in_box`, `roots_complex`, cyclotomic / roots of unity), Phase D,
  Phase E, and expression-level integration (`solve`/`at`/`numv`).

## Addendum — performance (medido com `perf record`/`perf report`, sudo)

Baseline antes da otimização: 1 caso (grau 2) >30s; 24 linhas do harness
>30s (timeout); 500 casos não concluíam em 600s. O primeiro perfil (gdb)
apontou `inv` -> `modular_inverse` -> `ff_divrem`; o perfil com call graph
(`-g -fno-omit-frame-pointer`) mostrou o custo real: 65% em
`Integer::divmod` via `gcd` no construtor de `Rational`.

### Bugs de correção encontrados no processo de profiling

1. `ff_divrem`/`ff_monic`/`hensel_solve` achavam o inverso modular por
   varredura linear até `p ~= 2^31` (até 2 bilhão de iterações por divisão)
   -> substituído por Euclides (`mod_inv_u32`). Geração de primos por
   divisão de tentativa -> Miller-Rabin determinístico (2, 7, 61).
2. CRT em `modular_inverse`: resíduos indexados por `primes[k]` em vez dos
   primos efetivamente usados quando um primo era pulado; e
   `Mi.to_long_long()` estourava quando `M` (produto de primos) passava de
   int64 -> redução mod `p` antes da conversão. Caminho CRT removido depois:
   com `p_divrem` fraction-free, o `xgcd` era mais rápido que CRT +
   reconstrução racional (medido: 13ms no CRT, mas candidato sempre
   rejeitado por bound insuficiente; o bound correto usa a SOMA
   `bits(a)+bits(m)`, não o `max`).
3. `ff_split_equal_degree` devolvia o bloco não dividido como se fosse
   irredutível ao esgotar 200 tentativas -> agora propaga falha.
4. `factor_with_prime` devolvia `{f}` (irredutível) ao esgotar os
   subconjuntos sem lift -> restaurado como prova (busca exaustiva com
   lifts certificados a `pe > 2*bound` de Mignotte + verificação exata).
   O que estava quebrado era o lift: `bound = Integer{1}.pow(d)` (== 1)
   -> `Integer{2}.pow(d)`; e o teto de 64 iterações do lift linear
   (`pe *= p`) -> 512 (transformadas mônicas com ~150 dígitos exigem
   ~165 iterações). Estes dois itens faziam todo lift ser rejeitado e a
   prova de irredutibilidade depender do default unsound.

### Otimizações (todas com antes/depois medido)

- `p_mul`/`p_add`: convolução/soma com denominador comum (um `gcd` por
  coeficiente de saída, não por produto interno).
- `p_divrem`: pseudo-divisão inteira (fraction-free); `p_divrem_int`
  expõe a forma inteira para o laço do `bezout_s` (sem ida e volta por
  `QPoly`).
- `mul`: `mul_mod` inteiro em vez de `p_mul` + `p_rem` (e avaliava o
  produto duas vezes).
- `inv`: `bezout_s` rastreia só `s` (não `t`), frações inteiras no laço,
  escalonamento do gcd mônico no domínio inteiro; um único Euclidiano
  (antes `p_gcd_monic` + `bezout_s` faziam o Euclidiano duas vezes).
- Sem `Node`/`Expression` temporários: toda a aritmética algébrica é
  `QPoly`/`Integer` puro. `Result<T>` é o variant de erro do projeto;
  `bezout_s` retorna `(s, grau do gcd)`.

### Resultados finais (build-v2, Release)

- Suite A/B: **372 verificações, 0 falhas, 0,13s** (antes: >5 min).
- Harness diferencial, 24 linhas: **940 verificações, 0 falhas, 0,84s**
  (antes: >30s timeout).
- 100 casos (120 linhas, seed 0xA19EB4): **4700 verificações, 0 falhas,
  10,1s** (antes: 56s).
- 500 casos (600 linhas): **23516 verificações, 0 falhas, 45,4s**
  (antes: timeout de 600s).
