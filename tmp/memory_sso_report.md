# Relatório de medição de memória — baseline `f6ec54e` vs árvore atual (SSO-LIMBS)

**Data da medição:** árvore atual com mudanças não commitadas em
`include/symmath/core/integer.hpp`, `src/core/integer.cpp`, `src/core/numeric_core.cpp`,
`tests/core_expression_test.cpp` (refactor SSO-LIMBS: classe `Limbs` com até 2 words inline +
bit de sinal no meta-word).

## Metodologia

- **Baseline:** worktree `tmp/wt-base` no commit `f6ec54e`, buildado em `tmp/build-base`
  (`cmake -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DSYMMATH_ALLOW_EXCEPTIONS=ON`),
  biblioteca `tmp/build-base/libsymmath.a`.
- **Atual:** árvore principal rebuildada, biblioteca `build/libsymmath.a` (mesmas flags,
  `SYMMATH_ALLOW_EXCEPTIONS=ON` nos dois caches).
- **Sonda única** compilada duas vezes contra cada árvore/lib:
  - código: `tmp/probe_memory.cpp`
  - baseline: `g++ -std=c++23 -O2 -Itmp/wt-base/include -Itmp/wt-base/src tmp/probe_memory.cpp tmp/build-base/libsymmath.a -o tmp/probe_base.exe`
  - atual:    `g++ -std=c++23 -O2 -Iinclude -Isrc tmp/probe_memory.cpp build/libsymmath.a -o tmp/probe_cur.exe`
- Contagem de alocações via sobrescrita de `operator new/delete` globais com
  `std::atomic<long long>` (contagem de chamadas `new` e soma de bytes solicitados), zerada
  antes de cada workload. Saídas cruas: `tmp/out_base.txt` e `tmp/out_cur.txt`.
- Nenhum arquivo fora de `tmp/` foi alterado; patch de segurança das mudanças em
  `tmp/sso_backup.patch`.

## (a) sizeof por tipo (bytes, medida)

| Tipo | Baseline (f6ec54e) | Atual (SSO) | Δ |
|---|---:|---:|---:|
| `symmath::Integer` | 32 | **24** | −8 (−25%) |
| `symmath::Rational` | 64 | **48** | −16 (−25%) |
| `symmath::NumericValue` | 72 | **56** | −16 (−22%) |
| `symmath::Expression` | 16 | 16 | 0 |
| `Node` (interno, `expression.hpp`) | 104 | **88** | −16 (−15%) |

Cadeia causal medida: `Integer` −8B ⇒ `Rational` (2 Integers) −16B ⇒ `NumericValue` −16B ⇒
`Node` (que carrega a união com `NumericValue`) −16B. `Expression` é apenas um ponteiro
(16B) e não muda.

## (b) Contagem de alocações por workload (medida)

### W1 — 10.000× `Integer(123456789)` cópia + soma (`acc = acc + c`, `c = base`)

| Métrica | Baseline | Atual (SSO) | Δ |
|---|---:|---:|---:|
| Alocações | 20.001 | **9.966** | −50% |
| Bytes alocados | 159.868 | **119.592** | −25% |

Baseline paga heap para cada cópia do literal (vector de magnitude) e para o resultado da
soma (~2 alocações/iteração); com SSO as cópias de ≤2 limbs são inline e quase só o resultado
da soma segue alocando (9.966 em 10.000 itensões — números medidos, não teóricos).

### W2 — 10.000× construção `Rational(a,b)` small (<2^31) + `canon_rat_div` (`src/internal/poly_canon.hpp`)

| Métrica | Baseline | Atual (SSO) | Δ |
|---|---:|---:|---:|
| Alocações | 7.607.373 | **20.000** | −99,7% (≈380× menos) |
| Bytes alocados | 41.929.620 (~42 MB) | **320.000** | −99,2% (≈131× menos) |

Este é o ganho dominante do refactor: o caminho de normalização/gcd do `canon_rat_div`
tocava muitos `Integer` pequenos intermediários, cada um pagando heap no baseline. Com SSO,
praticamente todo o trabalho intermediário vive inline — 2 alocações por iteração em vez de
~760.

### W3a — 10.000× `Expression number(42)`

| Métrica | Baseline | Atual (SSO) | Δ |
|---|---:|---:|---:|
| Alocações | 40.000 | **10.000** | −75% |
| Bytes alocados | 1.320.000 | **1.040.000** | −21% |

Baseline: 4 alocações por expressão (bloco do nó + buffers do Rational + controle do
`shared_ptr` etc.); SSO elimina os buffers de magnitude, sobrando ~1 por expressão.

### W3b — 10.000× `Expression symbol("x")`

| Métrica | Baseline | Atual (SSO) | Δ |
|---|---:|---:|---:|
| Alocações | 10.000 | 10.000 | 0 |
| Bytes alocados | 1.200.000 | **1.040.000** | −13% |

Símbolos não carregam limbs, então o número de alocações não muda; o byte reduzido vem do
`Node` menor (união com `NumericValue` mais compacta ⇒ blocos de controle/nó menores).

## (c) API de orçamento sobre expressão pequena `1 + x·2`

| Métrica | Baseline | Atual (SSO) | Δ |
|---|---:|---:|---:|
| `estimate_footprint(expr)` | 602 B | **522 B** | −80 B (−13%) |
| `evaluate_cost(node_count_cost(), expr)` | 5 | 5 | 0 |
| `evaluate_cost(leaf_count_cost(), expr)` | 5 | 5 | 0 |

(O custo é semântico e não muda, como esperado; o footprint estimada acompanha a
representação — exatamente o comportamento documentado em `complexity.hpp`.)

## Conclusões (números medidos)

1. **Bytes/tipo caem de forma consistente**: Integer 32→24, Rational 64→48, NumericValue
   72→56, Node 104→88.
2. **Alocações despencam nos workloads dominados por literais pequenos**: W2 (Rational
   canonizado) caiu ~380× em contagem de alocações e ~131× em bytes; W1 caiu 50%; W3a caiu
   75%. O refactor cumpre exatamente a tese comentada no header: "toda constante pequena
   pagava alocação heap" deixou de pagar.
3. **Workloads sem limbs (símbolos) mantêm contagem de alocações e ganham só nos bytes**,
   coerente com o mecanismo.
4. Semântica preservada nas sondas: sinks coincidem entre builds (W1 sink=20000 em ambos;
   footprint/cost idênticos exceto onde muda a representação).

**Referências:** sonda `tmp/probe_memory.cpp`; saídas `tmp/out_base.txt`, `tmp/out_cur.txt`;
baseline `tmp/wt-base` @ `f6ec54e`; libs `tmp/build-base/libsymmath.a` e `build/libsymmath.a`;
backup das mudanças `tmp/sso_backup.patch`.