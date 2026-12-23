# R5 — progresso medido (frentes A e B do plano de alocação)

Agente: alloc-r5 · branch v2 · Windows/MinGW g++ · metodologia idêntica às entregas R3/R1
(harness tmp/alloc_bench.cpp — override global new/delete com contadores cumulativo/vivo/high-water;
libs ANTES/DEPOIS construídas da MESMA árvore exceto o diff medido; bytes determinísticos entre
execuções — verificado em ≥2 corridas por binário).

## Metodologia ANTES/DEPOIS por frente

Para isolar cada frente,medi com pares de libs:
- **HEAD (ANTES geral)**: 6b98a8c → lib `tmp/r5_lib_head_now.a`
- **Frente A**: HEAD + memo/scratch de derivação → `tmp/r5_lib_a_only.a`
- **Frente B**: A + scratch de fusão em canon_poly_mul → `tmp/r5_lib_b.a`
- Golden byte-a-byte: `tmp/golden_head.log` ≡ `golden_a.log` ≡ `golden_b.log` (diff limpo nos dois passos).
- Calibração dos pins (corpos exatos de tests/alloc_stress_test.cpp): `tmp/r5_calib.cpp`.

RED-first demonstrado com os binários de teste linkados contra as libs ANTERIORES:
`tmp/r5_pins_red.exe` (A) e `tmp/r5_pins_red_b.exe` (B) FALHAM; greens em `r5_pins_green*.exe`.

## FRENTE A — [R5-ATOMID] Eliminar strings transitórias na derivação de átomos

Cadeia antiga: opaque_atom(:640) → atom_key → args_key/node_key concatenando std::string por
ocorrência → intern. Novo (`src/internal/poly_canon.cpp/.hpp`, commit frente A):

1. **Scratch thread_local ÚNICO** (`atom_key_scratch`, append-only): byte stream injetivo IDÊNTICO
   ao antigo leaf_key/node_key (mesmos prefixos/separadores/campos na mesma ordem); nada
   transitório entra na AST pública; padrão único da casa (mesma disciplina do scratch de R3 em
   core/integer.cpp — docs/plano_alocacao.md R5).
2. **Memo dentro do CanonBudget** (`atom_memo`, armazenamento PLANO — vector linear; nós distintos
   estruturalmente iguais erram a memo mas COLIDEM no internamento — mesmo conteúdo ⇒ mesmo AtomId):
   - âncora `Expression` mantém o nó vivo durante a operação → endereço nunca reutilizado
     (soundness contra falso-hit pós-morte); lifetimes = vida do budget;
   - contabilidade EXATA: `entry.spent` replayado via canon_budget_spend — trajetória de `used` e
     recusas por esgotamento permanecem as pré-R5;
   - profundidade: memo só em derivações iniciadas em depth 0 (todos os sítios), logo kMaxDepth
     nunca diverge entre hits — identidade sozinha é sound;
   - variante unordered_map foi MEDIDA e DESCARTADA: regressão +0.9% churn no factor pelo custo
     dos nós de heap (documentado no header).
3. **mono_single(AtomId)** direto; borda string restrita a casos isolados legítimos
   (canon_atom_key optional<string> = contrato público estável; render/diagnóstico).
4. SEM LOCK (902a475 respeitado; engine single-thread; mutex em forma alguma reintroduzido).

### Tabela ANTES(HEAD)/DEPOIS(A) — tmp/alloc_bench.cpp

| Workload | pico B | churn B | alocs | tempo ms | saída |
|---|---|---|---|---|---|
| expand n192 | 144 484 → 144 484 (=) | 4 042 107 → 4 042 147 (+40) | 222 673 → 222 674 | 585 → 550 | idêntica |
| expand n384 | 308 476 → 308 476 (=) | 26 894 636 → 26 894 676 (+40) | 933 643 → 933 644 | 4623 → 4560 | idêntica |
| **ode lin2 família** | 15 648 → 16 319 (+671) | **417 854 → 410 857 (−1.7%)** | **11 174 → 10 634 (−4.8%)** | 4.0 → 4.0 | idêntica |
| integrate rat | 9 777 → 9 878 (+101) | 155 250 → 156 365 (+0.7%) | 3 806 → 3 831 | 1.5 → 1.6 | idêntica |
| factor g5 | 6 673 → 6 734 (+61) | 32 663 → 32 743 (+0.24%) | 542 → 544 | 0.4 → 0.4 | idêntica |
| simplify rat | 5 353 → 5 454 (+101) | 37 173 → 37 413 (+0.6%) | 817 → 823 | 0.3 → 0.3 | idêntica |
| roots g10 | 8 025 → 8 086 (+61) | 2 955 762 → 2 956 002 (+0.008%) | 104 005 → 104 011 | 1037 → 1071 | idêntica |

Leitura honesta: o ganho REAL está onde átomos se repetem sob UM budget (verificação de resíduo
de EDO: −4.8% alocs). Nos demais workloads o efeito é neutro-levemente-positivo (+0.2..0.7% churn
pelo custo da memo em operações sem repetição de nós — as strings pós-R1 eram quase todas SSO, sem
heap; o que R5-A remove é recomposição recursiva + re-hashing, não storage). Pico +61..671 B =
âncoras mantendo nós vivos durante a operação (troca explícita pico↔churn/tempo, mesma política
das dobras de R3). Tempo sem regressão injustificada (variação entre execuções domina).

### Pins RED→GREEN A (tests/alloc_stress_test.cpp)

| Pin | ANTES (RED, lib sem diff) | DEPOIS (GREEN) | Teto |
|---|---:|---:|---:|
| churn/R5/ode_lin2_bytes | 416 385 B | 409 357 B (**−1.7%**) | 414 000 |
| alloc/R5/ode_lin2_alocs | 11 138 | 10 597 (**−4.9%**) | 11 000 |

## FRENTE B — [R5-SCRATCH] Scratch reusado nos consumidores quentes

Padrão ÚNICO da casa reutilizado (nenhum mecanismo novo por módulo):
- `merge_scratch` (thread_local MonoKey) no laço duplo de `canon_poly_mul`: a fusão ordenada vive
  no buffer reusado; colisão (slot existente no acumulador) custa ZERO alocação; acerto novo
  materializa UMA cópia (era DUAS: fusão + cópia na inserção). Regras documentadas no código:
  single-thread (sem lock), NÃO-reentrância (canon_poly_mul/int_pow/division_step/rat_add_forms
  usam em série — nenhum aninhamento). Semântica idêntica (mesma ordem de comparação via
  atom_key_before, mesmo ponto de falha por expoente estourado).
- Consumers quentes beneficiados TRANSITIVAMENTE (zero edição por módulo): expand/factor/simplify
  (int_pow/canon_poly_mul), camada racional (rat_add_forms/rat_of_product/canon_rat_form_*),
  divisão polinomial (division_step) e a VERIFICAÇÃO DE RESÍDUO de EDO — o caminho
  make_add/residual/nth_derivative de ode_exact.cpp canoniza/simplifica o resíduo pelas mesmas
  máquinas (full_simplify/equivalent/rat_of), logo recebe A (memo) + B (scratch) sem tocar
  src/solver/ode_exact.cpp.

### Tabela ANTES(só A)/DEPOIS(A+B) — alloc_bench

| Workload | pico B | churn B | alocs | tempo ms | saída |
|---|---|---|---|---|---|
| expand n192 | 144 484 → 144 492 (+8) | **4 042 147 → 3 928 851 (−2.8%)** | **222 674 → 208 512 (−6.3%)** | 550 → 522 | idêntica |
| **expand n384** | 308 476 → 308 484 (+8) | **26 894 676 → 26 449 596 (−1.7%)** | **933 644 → 878 009 (−6.0%)** | 4560 → 4473 | idêntica |
| ode lin2 família | 16 319 → 16 351 (+32) | 410 857 → **406 785 (−1.0%)** | 10 634 → **10 287 (−3.3%)** | 4.0 → 3.9 | idêntica |
| integrate rat | 9 878 → 9 910 (+32) | 156 365 → 155 389 (−0.6%) | 3 831 → 3 709 (−3.2%) | 1.6 → 1.4 | idêntica |
| factor g5 | 6 734 → 6 766 (+32) | 32 743 → 32 447 (−0.9%) | 544 → 507 (−6.8%) | 0.4 → 0.4 | idêntica |
| simplify rat | 5 454 → 5 486 (+32) | 37 413 → 37 245 (−0.4%) | 823 → 802 (−2.5%) | 0.3 → 0.3 | idêntica |
| roots g10 | 8 086 → 8 118 (+32) | 2 956 002 → 2 955 554 (−0.015%) | 104 011 → 103 955 | 1071 → 1069 | idêntica |

### Pins RED→GREEN B

| Pin | ANTES (só A, RED) | DEPOIS (GREEN) | Teto |
|---|---:|---:|---:|
| churn/R5/expand384_bytes | 26 452 676 B | 26 007 596 B (**−1.7%**) | 26 300 000 |
| alloc/R5/expand384_alocs | 928 297 | 872 662 (**−6.0%**) | 910 000 |

## Limites documentados (regra do dono sobre bloqueio — nada travou, mas escopo honesto)

- **ODE residual/make_add/nth_derivative**: o custo que RESTA nesse caminho é CONSTRUÇÃO DE NÓS
  AST (make_add/make_mul/differentiate) — pertence a R2 (pool/slab de Node), ADIADO pelo dono até
  benchmarks consolidados. Scratch não remove construção de AST (seria segunda verdade mutável);
  o que coube aqui (máquinas canônicas das provas de resíduo) veio por A+B transitivamente.
  Nenhum edit em src/solver/ode_exact.cpp foi necessário.
- canon_poly_add/sub: o resultado precisa POSSUIR suas chaves (imutabilidade); scratch não removeria
  alocação dessas rotas sem violar o modelo — não forçado.
- Contabilidade de budget em hit-de-memo: replay por entrada única (delta gravado) — equivalente à
  sequência original em toda trajetória não-degenerada; o canto "budget já estourado antes da
  derivação" difere em +1 unidade contabilizada (ambos lados recusam; comportamento observável
  inalterado). Documentado no header.

## Estado de testes

- **ctest completo 17/17 verde** para o estado commitado (frentes A+B) — verificado em worktree
  isolado `tmp/wt-r5b` (checkout limpo do HEAD + apenas os diffs desta entrega), porque a árvore
  compartilhada tinha WIP NÃO-COMPILÁVEL de outro agente (string-centralize, src/algebra/*)
  naquele instante — regra da casa: não committar meio-caminho quebrado POR MIM; meu diff foi
  provado verde isoladamente e commitado sem tocar arquivos dele.
- alloc_stress: 421 verificações, 0 falhas (pins R3+R1+A+B todos verdes).
- Recusas nomeadas intactas (pin n=768 contido e max_nodes seguem verdes no alloc_stress).
- Golden byte-a-byte IDÊNTICO nas duas frentes (golden_head ≡ golden_a ≡ golden_b).
- SEM LOCK: nenhum mutex/shared_mutex reintroduzido (contrato 902a475 respeitado nas duas frentes).

## Commits

- `3ddfbe5` perf(internal): R5-ATOMID — eliminar strings transitórias na derivação de átomos
- `e368c59` perf(internal): R5-SCRATCH — scratch de fusão reusado nos laços quentes de canon_poly_mul
## Fecho integrado (pós-commits da missão politica_strings)

No HEAD integrado `8d471cb` (série F0–F3 do agente string-centralize sobre meus 3ddfbe5/e368c59):
- build compartilhado limpo; **ctest raiz 17/17 verde**;
- `tools/check_internal_strings.sh`: OK — política de strings respeitada (catraca cobre
  poly_canon.{hpp,cpp} sem ocorrências novas);
- alloc_bench contra o estado integrado: churn/alocs/pico IDÊNTICOS à medição isolada da frente
  B (expand n384 26 449 596 B / 878 009 alocs; ODE 406 785 B / 10 287 alocs) — integração sem
  drift; golden byte-a-byte IDÊNTICO (`tmp/golden_final.log` ≡ `golden_head.log`).
