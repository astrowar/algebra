# Progresso — plano de alocação (docs/plano_alocacao.md)

Agente: impl-alloc (R3 → R1, primeira entrega). Branch v2, MinGW g++ 16.2, -O2.

## Harness

- `tmp/alloc_bench.cpp` → `tmp/alloc_bench.exe`: metodologia do mem-bench (override global
  operator new/delete, cumulativo+vivo+high-water por janela) + TEMPO (chrono) + count_nodes +
  saída dourada completa em arquivo (diff byte-a-byte antes/depois).
- Workloads: expand n=192/384, ODE lin2 família, integrate racional, factor grau5, simplify,
  n_roots grau10. Compilar: `g++ -std=c++23 -O2 -Iinclude tmp/alloc_bench.cpp build/libsymmath.a`.
- Pins RED-first: alvo ctest próprio `alloc_stress` (`tests/alloc_stress_test.cpp`, contador de
  alocações isolado no executável). Antes: `tmp/red_r3.log`.

## R3 — Crescimento amortizado + scratch nos Limbs (COMITADO f828118)

Arquivos: `src/core/integer.cpp`, `include/symmath/core/integer.hpp`, `tests/alloc_stress_test.cpp`,
CMakeLists (apenas meu hunk — outro agente edita o mesmo arquivo).

Mudanças:
1. `Limbs::grow_to` amortizado: reuso por capacidade + dobra geométrica; `cap_` novo字段 no
   padding (sizeof(Limbs)=24 inalterado). Dispatch de cópia PERMANECE por propriedade
   (`heap_words_`) — pin `inline_limbs_dispatch_por_propriedade` intacto.
2. Cópia/atribuição PRESERVAM capacidade do destino quando comporta (laços reaplicando operação
   sobre acumulador: churn vira amortizado).
3. `mul_magnitude` com scratch thread-local (acumuladores) — separado da AST, sem estado público.
4. `divmod` reescrita sobre arrays planos (`compare_padded`/`sub_padded`/`shift_left_one`) com
   scratch thread-local; mesmos resultados bit-a-bit. `bit_at`/`set_bit`/`shift_left_bits` mortos,
   removidos.
5. `to_decimal` por pedaços de base 10^9 (uint64) — substitui d divmods bit-a-bit por ⌈d/9⌉
   passadas lineares sem alocação interna.

### PINs RED→GREEN (alloc_stress; medido)

| Pin | ANTES (RED) | DEPOIS (GREEN) | Teto |
|---|---:|---:|---:|
| to_decimal(pow40) | 1 933 524 | 30 | 50 000 |
| gcd(big,big') | 1 283 | 15 | 400 |
| divmod word única | 56 | 1 | 25 |

### Bench ANTES → DEPOIS R3 (tmp/bench_before.txt vs tmp/bench_after_r3.txt)

| Workload | pico B | churn B | alocs | tempo ms | nós |
|---|---|---|---|---|---|
| expand n192 | 156 160 → 156 604 (+0.3%) | 66 626 880 → 4 583 283 (**−93%**) | 3 394 833 → 222 670 | 1218 → 518 (**−57%**) | 1918 = |
| expand n384 | 332 336 → 332 884 (+0.2%) | 1 018 497 020 → 28 852 812 (**−97%**) | 28 452 902 → 933 643 | 9728 → 4495 (**−54%**) | 17 = |
| ode lin2 | 15 654 → 15 970 (+316 B) | 531 484 → 517 628 (−2.6%) | 12 961 → 12 095 | 4.0 → 4.1 | 16 = |
| integrate rat | 9 392 → 9 708 (+316 B) | 188 730 → 180 730 (−4.2%) | 4 316 → 3 816 | 1.5 → 1.5 | 5 = |
| factor g5 | 6 288 → 6 604 (+316 B) | 45 007 → 39 679 (−11.8%) | 874 → 541 | 0.4 → 0.4 | 11 = |
| simplify rat | 4 360 → 4 676 (+316 B) | 43 349 → 41 557 (−4.1%) | 929 → 817 | 0.3 → 0.3 | 0 = |
| roots g10 | 8 024 → 8 340 (+316 B) | 540 847 171 → 2 973 394 (**−99.5%**) | 21 612 770 → 104 005 | 4339 → 1016 (**−77%**) | 0 = |

- Golden byte-a-byte IDÊNTICO (diff limpo entre tmp/golden_before.log e tmp/golden_after_r3.log).
- Pico: +~316 B constante é a folga da dobra geométrica (teto ~2×) — aceito como troca explícita
  churn↔pico; nos expands o pico ficou estável (+0.2..0.3%).
- ctest: verde exceto `math_ode_target_families` — WIP de OUTRO agente (eds-familias,
  src/solver/ode_exact.cpp modificado na árvore; não é meu território; comunicado via agent_send).
- Recusas nomeadas mantidas (n=768 contido; recusa por max_nodes intacta).

## R1 — Internar chaves de átomo (COMITADO — números abaixo)

Política DECIDIDA (documentada em `src/internal/atom_intern.hpp`):
- Interner GLOBAL thread-safe (`std::shared_mutex`: leituras paralelas, inserção exclusiva);
  ciclo de vida = processo, SEM eviction; ids monotônicos NUNCA reutilizados.
- Strings NÃO entram na AST pública — só interna (`src/internal/`).
- Forma-alvo do dono implementada: entrada do monômio = `MonoEntry { AtomId u32, expoente u32 }`
  (`MonoKey = vector<MonoEntry>`); ordem léxica preservada EXATAMENTE via comparação de conteúdo
  (`atom_key_less` reproduz o operador< histórico das strings) — golden de formatação intacto;
  desempate por id fica morto (chaves únicas na tabela).
- `canon_atom_key` mantém contrato público opcional<string>; `CanonAtoms` segue string-keyed
  (mínimo-change nos consumidores); bordas resolvem id→texto via `atom_key_text`.

Consumidores adaptados mecanicamente (borda string↔id / internamento na construção de MonoKey):
algebra/{factor,expand_factor_detail,rational,simplify_detail,polynomial,trigonometric}.cpp,
calculus/{integrate,series,limit_detail,calc_detail,integ_radical,integ_detail}.cpp,
linalg/{eigen,solve}.cpp, numeric/roots.cpp, internal/trig_identities.cpp,
solver/{solve,solve_detail}.cpp (patches mínimos de compilação coordenados com ode-impl).

### PINs RED→GREEN R1 (bytes de churn; alloc_stress)

| Pin | ANTES pré-R1 (RED) | DEPOIS (GREEN) | Teto |
|---|---:|---:|---:|
| churn/ode_lin2_familia | 516 956 B | 417 038 B (**−19%**) | 470 000 |
| churn/factor_grau5_x20 | 789 440 B | 648 160 B (**−18%**) | 720 000 |

Nota honesta: nº de alocações quase não se move nesses workloads (o que sobra é Node/shared_ptr/
vector da stdlib — fora do escopo R1/R2); os pins de R1 são portanto em BYTES de churn.

### Bench ANTES(pré-R3) → pós-R3 → pós-R1 (tmp/bench_before.txt / bench_after_r3.txt / bench_after_r1.txt)

| Workload | pico (antes→R1) | churn (antes→R1) | alocs (antes→R1) | tempo ms (antes→R1) | nós |
|---|---|---|---|---|---|
| expand n192 | 156 160 → 144 484 (**−7.5%**) | 66 626 880 → 4 042 107 (**−94%**) | 3 394 833 → 222 673 | 1218 → 526 (**−57%**) | 1918 = |
| expand n384 | 332 336 → 308 476 (**−7.2%**) | 1 018 497 020 → 26 894 636 (**−97.4%**) | 28 452 902 → 933 643 | 9728 → 4428 (**−54%**) | 17 = |
| ode lin2 | 15 654 → 15 648 (=) | 531 484 → 417 854 (**−21%**) | 12 961 → 11 174 (−14%) | 4.0 → 4.1 | 16 = |
| integrate rat | 9 392 → 9 777 (+385 B) | 188 730 → 155 250 (**−18%**) | 4 316 → 3 806 (−12%) | 1.5 → 1.5 | 5 = |
| factor g5 | 6 288 → 6 673 (+385 B) | 45 007 → 32 671 (**−27%**) | 874 → 541 (−38%) | 0.4 → 0.4 | 11 = |
| simplify rat | 4 360 → 5 353 (+993 B) | 43 349 → 37 173 (−14%) | 929 → 817 (−12%) | 0.3 → 0.3 | 0 = |
| roots g10 | 8 024 → 8 025 (=) | 540 847 171 → 2 955 762 (**−99.5%**) | 21 612 770 → 104 005 | 4339 → 1018 (**−77%**) | 0 = |

- Golden byte-a-byte IDÊNTICO após R1 (diff limpo: tmp/golden_before.log vs tmp/golden_after_r1.log).
- ctest COMPLETO verde: 17/17 (incluindo math_ode_target_families do outro agente, que ele mesmo fechou).
- Tempo sem regressão injustificada (variação < ±6% entre execuções; expand384 4428 ms na segunda corrida).
- Pico +~400..1000 B nos workloads pequenos = folga da dobra geométrica (R3) amortecida pela economia
  de storage de chaves (R1); nos expands o pico caiu 7% NET contra o pré-R3.