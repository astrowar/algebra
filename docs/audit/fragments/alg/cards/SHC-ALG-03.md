# SHC-ALG-03 · trig_reduce/recombine_sums — SEMENTE (iii-c): REGRA GERAL ou PAR-CANÔNICO CASADO?

**Atalho auditado:** `trig_reduce` = `reduce_tree` (half-angle: sin²/cos²/sinh²/cosh², expoente par
≥2) + `recombine_sums` (src/algebra/trigonometric.cpp ~l.175-190).

**Hipótese:** a recominação pós-EQU-001 seria par-canônico casado (só o par sen²+cos²).

**Veredito: REFUTADO — é REGRA GERAL.** `recombine_sums` normaliza como POLINÔMIO canônico sobre os
átomos transcendentes opacos (`canon_polynomial(reduced, …, &registry)`), com adoção somente quando
o COUNT DE NÓS cai estritamente. Não há tabela de pares: aritmética racional exata funde termos
semelhantes de qualquer combinação.

**Evidência (.szwork/shc-alg/p_trigreduce.jsonl):**
| caso | saída | nota |
|---|---|---|
| TR-01/03/04 sen²±cos² ambas orientações | 1 / −cos(2x) / cos(2x) | orientation-independent |
| TR-06/07 ângulos compostos (π·x², 2x) | formas em cos(2·ângulo) | generaliza no argumento |
| TR-08 3 termos s²+c²+tan² | tan²x + 1 | colapso parcial geral |
| TR-09/10 hiperbólicos | cosh(2t) / 1 | mesmo motor |
| TR-11 coeficientes ≠ ±1 (3s²+4c²) | 7/2 + ½cos(2x) | verificado numericamente C12 PASS |
| TR-13 potências 4 | ((1−cos2x)/2)² | sem expansão binomial (documentado) |
| TR-12/TR-14 ímpar / ângulos distintos | fiéis à entrada | ausência honesta |

**Lacunas vizinhas (S5/S3, ausência honesta — nunca valor errado):**
- TR-02/TR-05: `2·sen²x` e `½·sen²x` ficam como `k·((1±cos2x)/2)` — a recomposição só opera em
  ADD top-level; MUL por escalar não recombinante. E `simplify(2·sen²x)` = entrada intacta
  (dbg4): nenhum camada fecha esse loop hoje → identidade padrão `2sin²x ≡ 1−cos2x` NÃO é nem
  simplificada nem provada (ver SHC-ALG-04: equivalent=false também).

**Severidade: OK** (mecânica geral) + lacunas S5 mapeadas (escalar×forma reduzida; potência par ≥4
sem expansão). Sem ablação necessária: o código lido É o método geral; pins individuais intactos
por política candidata-menor documentada.