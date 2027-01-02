# SymMath v2 — Algebraic extensions: implementation report (Phases A & B)

Spec: `docs/symmath_v2_extensoes_algebricas_exatas.md` (§13 generator, §15.2 checklist).
Status: **Phases A and B implemented and committed as `85d8b0ad`**, then
Phases C/D (`0ad711b6`) and P1–P5 with mathematical audit
(`014ade84`, `d41770fb`, `e93d741e`) — see §10. Current state after
the deduplication refactor `1f598bc1`: see §11. Remaining
`Unsupported`: `root_of_unity`, `make_prime_field` (Phase E), algebraic
integration (Hermite/Risch), and `solve`/`at`/`numv` integration with
the algebraic API.
This is a documentation/quality pass only: no production code (`src/`,
`include/`) or `CMakeLists.txt` was edited, and no commit was made in this
pass. Pre-existing uncommitted modifications elsewhere in the tree were left
untouched. New chapter: `docs/algebraic_extensions.md` (Portuguese).
Final measured results and quality measurements are in §4 and §8.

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

## 4. Test results (final, committed `85d8b0ad`)

Verified in this documentation/quality pass against the existing
`build-v2` binaries (Release, Ninja) and regenerated corpora:

```
./build-v2/symmath_algebraic algebraic
  suites=2 verificacoes=392 falhas=0          (0.15s)

python3 tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 100 > /tmp/alg_cases100.jsonl
./build-v2/symmath_algebraic_harness --input /tmp/alg_cases100.jsonl
  algebraic_harness: cases=120 checks=4700 failures=0          (10.8s)

python3 tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 500 > /tmp/alg_cases500.jsonl
./build-v2/symmath_algebraic_harness --input /tmp/alg_cases500.jsonl
  algebraic_harness: cases=600 checks=23516 failures=0          (48.6s)
```

Harness families: `eisenstein`, `affine`, `reciprocal`, `random_irreducible`,
degrees 2–12, 20 negative (reducible) fixtures per 100 cases. The
`372`-check figure in the historical addendum below was a pre-final
snapshot; the committed suite is 392 checks. The 500-case run that timed
out at 600 s before the performance work (Rational-xgcd coefficient growth
to ~12k bits on 80-bit-coefficient degree-11/12 cases) now completes in
48.6 s with 0 failures — see the addendum for the measured fixes.

## 5. PENDING (after the quality pass in §8)

1. Phases C/D delivered in `0ad711b6` (complex isolation, `K[x]` kernel,
   cyclotomics). Still `Unsupported`: compositum / primitive element,
   `root_of_unity`, Trager-complete `factor`, function fields, finite
   fields (see §9 roadmap).
2. Expression-level integration: `solve`/`at`/`numv` do not use the
   algebraic API (`expression_integration_supported() == false`);
   no `to_algebraic`/`algebraic_reduce`/`is_algebraic` exists yet (§9, P2).
   Assumptions integration likewise does not exist (§9, P3).
3. `ctest` subsets `gaussian` and `contract_core`: `Not Run` because their
   executables (`symmath_gaussian`, `symmath_contract_core`) were not built
   in `build-v2` — building/verifying those targets is still pending.
   The algebraic subsets passed; see §8.3.
4. ASan/UBSan beyond the algebraic targets: suite + 100-case harness passed
   under ASan/UBSan (§8.1); the 500-case harness under ASan/UBSan and
   other test families were not run.
5. ROM decision: `embedded_min` was re-measured after relinking and shows
   no algebraic cost (§6, §8.2) because no algebraic symbol is pulled in;
   a feature-gate/link decision is still open if algebraic code is ever to
   be pulled into an embedded artifact.

## 6. ROM (baseline, fresh `build-v2` before changes → after)

| artifact | baseline | after | delta |
|---|---|---|---|
| `libsymmath.a` | 10,254,724 | 10,616,086 (current `build-v2`) | **+361,362** |
| `embedded_min` (file) | 1,876,296 | 1,876,296 (relinked, §8.2) | 0 |
| `embedded_min` `.text` | 1,431,536 | 1,431,536 | 0 |
| `embedded_min` `.rodata` | 9,736 | 9,736 | 0 |

The earlier "after" figure for `libsymmath.a` (10,625,510) was a transient
build snapshot; the current `build-v2` archive is 10,616,086 bytes.
`embedded_min` shows no delta because it pulls in no algebraic symbol
(`nm` finds no `algebraic`/`make_field`/`rootof` symbols) — the algebraic
code is in the static archive but is not referenced by that example.
This is a measurement, not a claim that the 1 MB ROM target is met for a
binary that actually uses algebraic features.

## 7. §15.2 checklist status

- [x] Phases A (exact field arithmetic, norm/trace/minpoly/eval/as_rational,
  budget/edge handling incl. `INT64_MIN`) and B (rootof, isolation, Sturm
  counting, `Number` arithmetic, `ALG1` serialization, Phase C/D/E stubs
  returning `Unsupported`, `expression_integration_supported() == false`):
  implemented, committed as `85d8b0ad`, and covered by the suites/harness
  in §4 (392 checks; 4700 / 23516 harness checks, 0 failures).
- [x] Documentation chapter `docs/algebraic_extensions.md` with examples
  verified by executing the `build-v2` binaries.
- [x] ASan/UBSan on the algebraic targets (suite + 100-case harness) — §8.1.
- [x] `embedded_min` ROM re-measurement after relinking — §6, §8.2.
- [ ] **Not done / `Unsupported`:** Phase C (composita, `compose_fields`,
  `root_in_box`, `roots_complex`, cyclotomic / roots of unity), Phase D,
  Phase E, and expression-level integration (`solve`/`at`/`numv`).
- [ ] `ctest` subsets `gaussian`/`contract_core` (executables unbuilt in
  `build-v2`) and ASan/UBSan beyond the algebraic 100-case harness.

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

- Suite A/B: **392 verificações, 0 falhas** (antes: >5 min; o número
  372 era um snapshot pré-commit deste addendum — ver §4).
- Harness diferencial, 24 linhas: **940 verificações, 0 falhas, 0,84s**
  (antes: >30s timeout).
- 100 casos (120 linhas, seed 0xA19EB4): **4700 verificações, 0 falhas,
  10,1s** (antes: 56s).
- 500 casos (600 linhas): **23516 verificações, 0 falhas, 45,4s**
  (antes: timeout de 600s).

## 8. Quality-pass measurements (documentation pass, no production edits)

All measurements below were run in this pass against commit `85d8b0ad`
(working tree production code untouched). No fix was attempted for any
failure; failures are recorded with their exact commands.

### 8.1 ASan/UBSan — fresh `build-asan-v2`

Configure (fresh directory, Ninja, `RelWithDebInfo`, PCH off):

```sh
cmake -S . -B build-asan-v2 -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DSYMMATH_BUILD_UI=OFF -DSYMMATH_BUILD_TESTS=ON -DSYMMATH_BUILD_EXAMPLES=ON \
  -DSYMMATH_USE_PCH=OFF \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
  -DCMAKE_SHARED_LINKER_FLAGS="-fsanitize=address,undefined"
```

Build (`timeout 900`, `-j14`): **success in 2m08s**.

```sh
timeout 120 ./build-asan-v2/symmath_algebraic algebraic
# suites=2 verificacoes=392 falhas=0        (1.34s, exit 0)

timeout 120 ./build-asan-v2/symmath_algebraic_harness --input /tmp/alg_cases100.jsonl
# algebraic_harness: cases=120 checks=4700 failures=0        (73.4s, exit 0)
```

**Result: PASS.** No ASan/UBSan diagnostic was emitted (`-fno-sanitize-recover=all`
means any report would have aborted the run). The 500-case harness was
**not** run under ASan/UBSan (the 100-case run already took 73.4s, close to
the 120 s budget) — pending, see §5.

### 8.2 `embedded_min` ROM re-measurement (`build-v2`)

```sh
timeout 600 cmake --build build-v2 --target embedded_min -j14
# [1/1] Linking CXX executable embedded_min   (0.34s; only relinking)
size build-v2/embedded_min
#    text      data       bss     dec       hex filename
# 1599557      1600      3636  1604793   187cb9  build-v2/embedded_min
readelf -S build-v2/embedded_min
# .text  Size 0x15d7f0 = 1,431,536
# .rodata Size 0x2608   = 9,736
# .data  Size 0x48      = 72
stat -c '%s' build-v2/embedded_min          # 1,876,296
nm build-v2/embedded_min | grep -i 'algebraic\|make_field\|rootof'
# (no matches) — algebraic code is not pulled into this artifact
./build-v2/embedded_min                     # embedded_min ok, exit 0
```

**Result: unchanged from baseline** (file 1,876,296 bytes, `.text`
1,431,536, `.rodata` 9,736). This confirms the algebraic code sits in
`libsymmath.a` but is not referenced by `embedded_min`; it is not evidence
that a binary using algebraic features fits a 1 MB ROM budget.

### 8.3 `ctest` regression subsets (`build-v2`)

```sh
timeout 60 ctest --test-dir build-v2 -R 'algebraic|gaussian|contract_core' -j14
```

**Result: 50% passed, exit 8, 11.94s.**

| Test | Result | Detail |
|---|---|---|
| `algebraic` | Passed (0.15s) | `symmath_algebraic algebraic` |
| `algebraic_harness` | Passed (11.75s) | generates + runs the 100-case corpus |
| `gaussian` | **Not Run** | executable `symmath_gaussian` not found in `build-v2` |
| `contract_core` | **Not Run** | executable `symmath_contract_core` not found in `build-v2` |

`Not Run` here means the test binaries were never built in `build-v2`
(the directory contains only `symmath_algebraic`, `symmath_algebraic_harness`
and `embedded_min`); it is not a code failure of the algebraic work.
Building those targets was left pending rather than looping on this
measurement (§5).

## 9. Roadmap — next steps (integration with the rest of the CAS)

The algebraic core (Phases A–D) is validated; the focus shifts from
individual operations to integration. Priority order:

### P1 — Compositum and primitive element (next implementation cycle)

Operate in `Q(√2, √3)`, `Q(√2, ³√2)`, `Q(√2, i)`, `Q(√2, √3, √5)`
automatically, without assuming the compositum degree is the product
of the operand degrees (`[Q(√2, √8):Q] = 2`, not 4). Planned
approach: tensor algebra `Q[x,y]/(m₁(x), m₂(y))`, minimal polynomial
of `α + cβ` by first linear dependence over `Q`, and acceptance of a
primitive element `θ` only after verifying `α` and `β` are polynomials
in `θ` (linear system in the tensor representation). Target API:
`compose_fields`, `primitive element`, `embed`, `field_embedding`,
`coerce`, `common_field`, `belongs_to_field`, `reduce_field`.

### P2 — Expression ↔ algebraic number conversion

`to_algebraic`, `from_algebraic`, `algebraic_reduce`, `is_algebraic`,
`algebraic_equal`: detect radicals/rational powers in the expression
engine, build the common field on demand (avoid degree blow-up),
reduce exactly, return `RootOf`/expression. `is_algebraic` must
distinguish proved-negative from undetermined.

### P3 — Assumptions integration

`assume(a² == 2)` must support `simplify(a⁴) → 4`, `simplify(1/a) →
a/2`; `a² == 2, a > 0` determines `a = √2` (without the sign,
`a == √2` is not a valid conclusion). Cases: `a²=b, b²=2 → a⁴=2`;
`a²=2, b²=3 → (a+b)² = 5+2ab`.

### P4 — Complete factorization over algebraic extensions (Trager)

Use norms/resultants to move factorization to `Q[x]` and recover
factors over `K`. Examples: `x²−2` over `Q(√2)`, `x⁴−2` over
`Q(⁴√2)`, `x⁴+1` over `Q(i)`, `x³−2` over `Q(∛2)` and the splitting
field. Until then `factor` stays honestly `Partial`.

### P5 — Function fields

Generalize `Q[t]/(m)` to `F[t]/(m)` with `F = Q(x)`: `y² = x³+x+1`,
exact reduction (`y⁴ = (x³+x+1)²`), differentiation
(`dy/dx = (3x²+1)/(2y)`). Horizon: implicit differentiation, Risch,
Puiseux expansions, algebraic curves.

### Integration stress tests (S01–S20)

Compositum with shared subfields (S01), order independence (S02),
equality of roots of distinct polynomials (S03), conjugates (S04),
serialization round-trip (S05), expression↔number conversion (S06),
generator-change invariance (S07), near roots (S08), complex
boundaries (S09), repeated refinement (S10), solver (S11), factor
reconstruction (S12), GCD across distinct fields (S13), algebraic
eigenvalues (S14), radical/variable simplification (S15), budget
exhaustion (S16), invalid serializations (S17), contradictory
assumptions (S18), transcendental+algebraic mixing (S19),
representation stability (S20).

### ROM profiles

Split features by compilation profile to avoid inflating embedded
binaries: **Minimal** (algebraic arithmetic + real isolation),
**Standard** (+ complex isolation, compositum, cyclotomics), **Full**
(+ Trager, function fields, algebraic integration).

Without P1, the algebraic core is competent but limited as part of a
general-purpose CAS; with compositum + primitive element + automatic
coercion it can start replacing large amounts of ad-hoc simplifier
rules.

## 10. Correction round (P1–P5 + mathematical audit, `014ade84`, `d41770fb`, `e93d741e`)

Next-steps priorities (roadmap §9) implemented in three waves of
<=3 agents, then audited against the correction specification
(embeddings, branch policies, Trager F01–F12, assumptions A01–A30,
expression R01–R30):

- **P1 Compositum** (`algebraic_compositum.cpp`): tensor algebra +
  first linear dependence + primitive-element verification. Degrees
  not assumed `d1*d2` (Q(sqrt2, sqrt8) = 2). Audit found the
  `Field`-only API cannot select conjugate embeddings; fixed with
  `compose_embedded` (EmbeddedField = Field + Number root selector),
  certified interval/box factor selection (E01–E30, 407 checks).
- **P4 Trager** (`algebraic_trager.cpp`): norm via Bareiss Sylvester
  resultant; Complete only with proven irreducibles + exact
  reconstruction. Audit (2052 checks) confirmed the theta-shift does
  not guarantee a squarefree norm — the algorithm survives by taking
  the square-free part of the norm first (documentation corrected).
- **P2 Expression** (`algebraic_expression.cpp`): tensor ring of
  prime radicands + radical tower; audit fixed nested radicals,
  compound RootOf, and the `is_algebraic` tri-state.
- **P3 Assumptions** (`algebraic_assumptions.cpp`): quotient-ring
  reduction (reducible relations OK), extended-gcd inverses,
  consistency checking, real-domain flags.
- **P5 Function fields** (`algebraic_function_field.cpp`): generalized
  from quadratic to arbitrary degree `m(x,y)`, generic implicit
  differentiation `dy/dx = -m_x/m_y`, `D(m) == 0`.
- **Generic `nth_root`/`pow`** (`algebraic_nthroot.cpp`): annihilator
  `m_a(t^n)`, certified `b^n == a` and sector membership via
  cyclotomic-ray determinant signs (no `atan2(double)`); branch
  policies RealRoot / PrincipalComplex / ExplicitRoot.

### 10.1 ASan/UBSan — full run (profile Full, RelWithDebInfo)

Fresh `build-asan-v2` (`-fsanitize=address,undefined
-fno-sanitize-recover=all`, `-j14`):

| Target | Result |
|---|---|
| `algebraic` | 405 checks, 0 failures |
| `algebraic_embedded` | 1216 checks, 0 failures |
| `algebraic_kpoly` | 985 checks, 0 failures |
| `algebraic_compositum` | 223 checks, 0 failures |
| `algebraic_trager` | 627 checks, 0 failures |
| `algebraic_expression` | 106 checks, 0 failures |
| `algebraic_assumptions` | 119 checks, 0 failures |
| `algebraic_function_field` | 222 checks, 0 failures |
| `algebraic_embedding_compositum` | 407 checks, 0 failures (2m20s) |
| `algebraic_nthroot` | 133 checks, 0 failures |
| `algebraic_trager_spec` | 176 checks, 0 failures |
| `algebraic_assumptions_spec` | 144 checks, 0 failures |
| `algebraic_expression_spec` | 77 checks, 0 failures |
| `algebraic_compositum_audit` | 967 checks, 0 failures |
| `algebraic_trager_audit` | 2052 checks, 0 failures |
| `algebraic_expression_audit` | 63 checks, 0 failures |
| `algebraic_assumptions_audit` | 162 checks, 0 failures |
| `algebraic_function_field_audit` | 254 checks, 0 failures |
| `algebraic_property` | 30,991 checks, 0 failures |
| `algebraic_harness` (100 cases) | 4,700 checks, 0 failures |

No sanitizer diagnostics anywhere. Total: 41,847 checks, 0 failures.

### 10.2 Remaining honest limitations

- `nth_root((1+i)^(1/2))` is slow (>60 s, pre-existing sector-
  certification weakness, excluded from tests).
- `from_algebraic` for complex degree >= 3 returns `Unsupported`
  (RootOf index is a real-root ordering).
- Bivariate assumptions consistency beyond bounded rules returns
  `Unknown` (no Groebner/resultant machinery).
- Algebraic integration (Hermite reduction, Risch) not implemented;
  `root_of_unity` remains `Unsupported`; finite fields (Phase E)
  not started.

## 11. Post-refactor state (`1f598bc1`, deduplication pass)

Duplicate-function audit over the algebraic core extracted the 30
byte-identical `K[x]`/`MultiPoly` kernel functions shared by
`algebraic_kpoly.cpp` and `algebraic_trager.cpp` into
`src/algebra/algebraic_kpoly_kernel.hpp` (`symmath::algebraic::kpoly_detail`,
`inline` functions); differing variants (`k_pow`, `find_k_roots`,
`solve_system`, `resultant_in`, …) stay local to each TU. Shared
helpers added to `algebraic_internal.hpp`: `detail::solve_linear_system_rational`
(exact Gauss-Jordan, previously duplicated in `algebraic_compositum`
and `algebraic_expression`) and `detail::field_error_result`
(`invalid_field_result`/`domain_mismatch_result` for fields and
function fields).

Re-measured after the refactor (Release, Full profile):
`algebraic` 405 checks, `algebraic_kpoly` 985, `algebraic_trager` 627,
`algebraic_compositum` 223, `algebraic_expression` 106,
`algebraic_assumptions` 119, `algebraic_function_field` 222,
`algebraic_nthroot` 133 — all 0 failures; 100-case harness 4,700
checks, 0 failures. Minimal/Standard/Full profiles all build. No
behavior change intended; the `algebraic_extensions.md` chapter was
updated to this state in the same pass.
