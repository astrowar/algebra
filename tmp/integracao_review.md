# Revisão de integração — rodada de consolidação (PASSO 5 do roadmap)

**Data:** dez/2026 · **Branch:** v2 · **Árvore FINAL:** `c19424c` (HEAD local, push NÃO feito)
**Baseline da rodada ("ANTES"):** `6814bef` — último estado de código anterior ao passo 2
(MEM-BUDGET); materializado em worktree `tmp/wt_round_base`, lib idêntica em flags
(Release `-O3 -DNDEBUG`, g++ 16.2 MinGW ucrt) em `tmp/build-round-base/libsymmath.a`.
**Escopo (ordem do dono, `docs/arbitragem_rodada_consolidacao.md §ordem`):** RAM, CPU,
determinismo e regressões da rodada INTEIRA (passos 2–4: memory budget 256 KB, digitação de
transcendentes, airy scaling) + critérios permanentes + dívidas registradas.

## Resumo executivo

1. **RAM: custo nulo da rodada.** Em todos os 10 workloads representativos, pico/churn/nº de
   alocações são **byte-a-byte IDÊNTICOS** entre a árvore inicial da rodada e a FINAL (nos dois
   perfis: budget ON por default e OFF explícito). Nenhuma das três entregas aumentou heap.
2. **CPU: sem regressão de algoritmo.** Ratio mediana BASE→FINAL com budget desligado ≈
   **1.00–1.02** nos workloads principais (expand n192/n384, roots grau10, ODE, integrate, diff).
   Com o budget LIGADO (shipping default), há sobrecoleta mensurável do gate pré-alocação:
   **+5…+13%** nos caminhos quentes e até **×2,1 em expand intermediário (n24–n64)**; p95 de
   expand n192 sobe 75 ms→137 ms. Decisão do dono recomendada: aceitar (custo do R4 aprovado) ou
   faturar amostralmente — registrado abaixo, NÃO corrigido nesta missão.
3. **Determinismo provado por repetição:** goldens do engine em 3 execuções consecutivas
   (perfil default) + 2 (perfil nobudget) → diffs vazios; BASE vs FINAL → goldens idênticos.
4. **Regressões: nenhuma.** ctest raiz **21/21**, ui/build-adapter **127/127**,
   `tools/check_internal_strings.sh` verde.
5. **Critérios permanentes: 4/4 atendidos com evidência medida** (§5), com uma observação de
   cobertura do gate de memória (§1.3) aberta para decisão.
6. **Dívidas registradas:** estresse R2 (adiado por arbitragem) e o caso conhecido-pendente do
   dono informado durante esta revisão (`dsolve …+0*x*y==0`).

---

## 1. RAM — tabela ANTES/DEPOIS (pico / churn / alocações)

**Metodologia:** `tmp/int_alloc_ext.cpp` — metodologia IDÊNTICA a `tmp/alloc_bench.cpp`
(override global `operator new/delete` com header de 16 B, cumulativo+vivo+high-water por janela,
count_nodes, saída dourada em arquivo), com acréscimos exigidos pela missão: E1
`n_value_complex` (trajetória Q(i)), E2 `solve_one` COM filtro de desigualdade (DESIG-FASE3),
E3 `differentiate` ordem 6. Binários: `tmp/int_alloc_final.exe` (FINAL), `tmp/int_alloc_base.exe`
(BASE 6814bef). Bruto: `tmp/int_golden_{base_1,final_1,final_2,final_3,…}.log`, stdout capturado
nesta seção. Tempo µs do alloc harness NÃO é métrica de CPU (§2 manda).

| Workload | ANTES 6814bef pico_B | DEPOIS c19424c pico_B | churn_B (ambos) | alocs (ambos) | Δ |
|---|---:|---:|---:|---:|---|
| W_expand_n192 | 144 492 | 144 492 | 3 928 851 | 208 512 | **0** |
| W_expand_n384 | 308 484 | 308 484 | 26 449 596 | 878 009 | **0** |
| W_ode_lin2_familia | 16 351 | 16 351 | 400 769 | 10 103 | **0** |
| W_integrate_racional | 9 910 | 9 910 | 153 005 | 3 631 | **0** |
| W_factor_grau5 | 6 054 | 6 054 | 31 511 | 495 | **0** |
| W_simplify_racional | 5 486 | 5 486 | 37 245 | 802 | **0** |
| W_roots_grau10 | 8 118 | 8 118 | 41 145 726 | 3 457 117 | **0** |
| E_nvalue_complex_qi | 1 806 | 1 806 | 697 | 11 | **0** |
| E_solve_desig_filter | 3 838 | 3 838 | 17 525 | 368 | **0** |
| E_diff_ordem6 | 130 518 | 130 518 | 4 137 509 | 137 441 | **0** |
| fim_vivo (residual) | 1 550 | 1 550 | — | — | **0** |

Perfil `--nobudget` na FINAL (desligamento explícito documentado): mesmas cifras exatas.

**Confronto com os docs:** `docs/memoria_embarcada_es32.md` registra baselines da era pré-SSO
(`f6ec54e`, ex.: expand n192 = 178 884 B, EDO lin2 = 17 574 B, integrate = 10 848 B, factor g5 =
7 400 B, simplify = 4 936 B). Os números absolutos atuais já incorporam as melhorias SSO/R3
anteriores à rodada; o que ESTA revisão prova é que os passos 2–4 não adicionaram um único byte
de heap nem uma única alocação em nenhum caminho representativo.

### 1.1 Picos vs orçamento de 256 KB

Todos os picos ≤ 21 KB nas operações "normais" (folga ≥ 12× sob o budget). O adversarial
expand n=384 atinge pico real de 308 KB — ver §1.3.

### 1.2 Churn dominante

`W_roots_grau10` (41 MB cumulativos) e `W_expand_n384` (26 MB) seguem sendo os maiores
consumidores de tráfego; inalterados pela rodada.

### 1.3 OBSERVAÇÃO de integração (aberta, NÃO corrigida aqui)

O expand adversarial n=384 roda com budget LIGADO e produz saída **idêntica** ao perfil OFF
(sem recusa `MemoryBudget`), apesar do pico vivo real de 308 KB > 256 KB e do footprint estimado
do resultado ×2 ≈ 415 KB (> orçamento). Ou seja: a cobrança pré-alocação existe nos núcleos de
composição (`fixed_point`/`nest_while`/`fold_left`/`rewrite_to_stable`) mas **não cobre este
caminho do expand/Limbs** — lacuna de cobertura entre onde se cobra e onde mora o churn. Levar ao
dono como decisão (extender cobertura × documentar escopo do R4); nada foi alterado nesta missão
para preservar a integridade dos números comparativos.

## 2. CPU — QPC, thread única, mediana/p95 (metodologia `tmp/cpu_bench.cpp`)

**Artefatos:** `tmp/int_cpu_bench.cpp` (cpu_bench original + flag `--nobudget` via define),
linhas CSV rotuladas `round_base` / `final_nobudget` / `final_default` em `tmp/cpu_results.csv`
(bruto completo; cópia pré-existente preservada em `tmp/cpu_results_backup_pre_step5.csv`),
logs `tmp/int_cpu_{base,final_nb,final}.log`.

Mediana µs/op (p95 entre parênteses); ratio = FINAL/BASE:

| Workload | ANTES 6814bef | FINAL nobudget | ratio nb | FINAL default (shipping) | ratio def |
|---|---:|---:|---:|---:|---:|
| expand_pow3 | 9.9 (10.6) | 10.0 (11.1) | 1.01 | 11.3 (12.0) | 1.14 |
| simplify_expand5 | 216.6 | 219.2 | 1.01 | 230.4 | 1.06 |
| expand_curve_n24 | 248.1 | 256.6 | 1.03 | 525.4 | **2.12** |
| expand_curve_n48 | 1 251.6 | 1 275.0 | 1.02 | 2 501.9 | **2.00** |
| expand_curve_n64 | 2 515.6 | 2 540.2 | 1.01 | 5 246.3 | **2.09** |
| expand_curve_n192 | 71 900 (74 888) | 71 448 (73 845) | **1.00** | 81 044 (136 988) | 1.13 (p95 1.83) |
| expand_curve_n384 | 708 403 (718 325) | 731 038 (763 888) | 1.03 | 744 171 (808 542) | 1.05 |
| n_roots_rand_deg10 | 831 072 | 871 472 | 1.05 | 843 243 (844 372) | 1.02 |
| dsolve_cc2 (família+resíduo) | 724.3 | 725.6 | 1.01 | 781.9 | 1.08 |
| dsolve_cc3 | 333.3 | 354.2 | 1.06 | 357.5 | 1.07 |
| dsolve_ivp_cc2 | 1 096.7 | 1 101.7 | 1.00 | 1 113.2 | 1.02 |
| integrate_racional | 81.8 | 78.7 | 0.96 | 79.0 | 0.97 |
| integrate_trig_sin2 | 111.4 | 111.9 | 1.00 | 112.7 | 1.01 |
| diff_ordem6 | 6 878.6 | 7 391.4 | 1.07 | 7 250.1 (12 134.7) | 1.05 |
| diff_poly20_ordem10 | 32 300.6 | 32 339.2 | 1.00 | 35 028.4 | 1.08 |
| solve_one_quadratica | 0.9 | 0.9 | 1.00 | 0.9 | 1.00 |
| linalg_solve_4x4 | 65.2 | ~67.5 | ~1.03 | 66.6 | 1.02 |

(Tabela completa: 58 workloads × 3 builds no CSV.)

**Leitura:**
- **Algoritmo:** sem regressão — ratios nobudget ≈ 1 nos workloads principais; integrate levemente
  mais rápido (ruído/aquecimento). Nada em `tmp/cpu_*` foi commitado.
- **Gate MEM-BUDGET (custo do shipping default):** overhead visível só com budget ON:
  +5…+13% nos quentes e **~×2 em expand intermediário n24–n64** (cobrança estimada×2 por forma
  adotada em cada iteração de composição); p95 de expand n192 piora de ~75 ms para ~137 ms.
  É o preço medido do requisito R4(1) (checagem PRÉ-alocação). Opções para o dono: (a) aceitar
  como custo de segurança embarcada; (b) faturamento amostral (a cada k iterações) mantendo
  garantia de teto; (c) documentar expesso para desktop e manter estrito só no alvo embarcado.
  Decisão pendente — nada alterado nesta missão.

## 3. Determinismo — mesma entrada ⇒ mesma saída

| Verificação | Resultado |
|---|---|
| Goldens engine FINAL (perfil default) × 3 execuções | diffs **vazios** (byte-a-byte) |
| Goldens engine FINAL (perfil nobudget) × 2 | diffs vazios |
| Goldens BASE × 2 | diffs vazios |
| Goldens BASE vs FINAL (mesma máquina, mesma sessão) | **idênticos** — resultados matemáticos invariados na rodada |

Conteúdo conferido nos goldens: `n_value_complex(3+4i)` → re/im `rigorous error=0 exact=1`
(aproximação JAMAIS promovida a exato); `solve([x²−2==0, x>0])` → `complete, size=1, √2` com
prova (filtro DESIG-FASE3 estável). UI: corpus repl 127 testes including casos digitados das
frentes 3/4 (69/101/110–114) reproduzidos pelo runner determinístico.

## 4. Regressões — portões completos da árvore FINAL

| Portão | Resultado | Log |
|---|---|---|
| ctest raiz completo | **21/21 Passed** (contract_core, math_quantico, gaussian 3.6 s, alloc_stress, inequalities, machine_precision, ode families/advanced/target…) | `tmp/int_ctest_root.log` |
| ui/build-adapter ctest | **127/127 Passed** | `tmp/int_ctest_ui.log` |
| `tools/check_internal_strings.sh` | **OK — política respeitada (20 arquivos-interno sob catraca)** | stdout desta missão |

Nenhuma regressão encontrada. Goldens preservados (passos 3–4 já haviam verificado ±1 byte e
corpus 101 atualizado COM justificativa registrada no INDEX — aprovação do dono).

## 5. Critérios permanentes do dono — verificação um a um

| Critério | Veredito | Evidência medida |
|---|---|---|
| **Determinismo** | ✓ | §3: 3× goldens idênticos por perfil; BASE==FINAL; ui corpus estável |
| **Exatidão** (nunca perder exatidão silenciosamente) | ✓ | `NumericOrigin{Exact,…}` + recusa honesta fora de Q/Q(i): golden mostra `bound=rigorous exact=1` somente para trajetórias exatas; pins td01–td09 (transcendentes, `bdf3f2f`) verdes dentro de 21/21; suítes gaussian/machine_precision verdes |
| **Memória controlada** | ✓* | Budget 256 KB LIGADO por default, recusa estruturada `ResourceLimit/MemoryBudget` testada (suíte `memory_budget` em contract_core; `alloc_stress` 3.81 s passed); desligamento explícito funciona (perfil `--nobudget` medido). *Obs. de cobertura aberta: §1.3 — gate não dispara no caminho expand n=384 adversarial |
| **Compatibilidade** | ✓ | §1: heap idêntico; §3: goldens byte-idênticos BASE↔FINAL; §4: 148/148 testes verdes; guard de strings verde |

## 6. Dívidas registradas (fila pós-revisão — NADA corrigido aqui)

1. **[ADIADO POR ARBITRAGEM] Teste de estresse R2 (node pool/slab)** — NÃO implementado. Quando
   o item for reaberto (P3), o estresse exigido pelo dono cobre: DAG compartilhado, destruição
   iterativa, refs concorrentes, lifetime entre operações e falhas de alocação. Registrado agora
   formalmente como dívida do marco (item do dono pendente de registro, confirmado nesta revisão).
2. **[CONHECIDO-PENDENTE — reportado pelo dono DURANTE esta revisão]**
   `dsolve(D(y,x,2)+0*x*y==0,y)` publica `[exato] <constcoef> exp(0 * x) * C1 + exp(0 * x) * C2 * x`
   quando deveria dobrar para `C1 + C2*x` (exp(0)=1 + descarte do termo de coeficiente zero antes
   da classificação — precedente `q_drop_zero_terms`/EDO-2A). Não consertado nesta missão para
   preservar a integridade dos números medidos; na fila pós-revisão. Nota: o passo 4 (airy scaling)
   pinou este caso como "CAS separado confirmado" na面 de RECUSA/detecção — a dobra canônica
   `exp(0)=1` permanece devedora.
3. **[OBSERVAÇÃO DE COBERTURA — decisão do dono]** Gate de memória não cobre caminho do expand
   adversarial (§1.3): pico real 308 KB passa sob budget 256 KB sem recusa porque a cobrança
   pré-alocação vive nos núcleos de composição, não no percurso Limbs/poly do expand.
4. **[CUSTO DO GATE — decisão do dono]** Overhead medido do budget ligado: §2 (~×2 em expand
   intermediário, +5–13% nos quentes, p95 n192 +83%).
5. **[PROPOSTA EM ABERTO]** Recalibração `estimate_footprint`/sonda de pico como gate de CI
   (conforme `docs/memoria_embarcada_es32.md §Recomendações.3` — segue não autorizada).

### Confirmação do dono registrada durante a revisão (Airy)

Normalização confirmada pelo dono: `y = C₁·Ai(−∛(−k)·x) + C₂·Bi(−∛(−k)·x)`, condição `k≠0`;
`k=0` ⇒ soluções independentes `C₁ + C₂·x` ("evita singularidade artificial"). Orientação
registrada: **preservar a expressão original até que regras de simplificação de potências
garantam equivalência de ramos** — consistente com o ramo canônico já fixado no passo 4
(`pow(K,1/3)` permanece nó EXATO sem avaliação; raiz principal; `docs/quantico_1d.md §PASSO 4`).

---

## Artefactos desta missão (tudo em `tmp/`, nada commitado)

| Arquivo | Conteúdo |
|---|---|
| `tmp/int_alloc_ext.cpp/.exe(s)` | harness RAM estendido (alloc_bench + E1/E2/E3 + `--nobudget`) |
| `tmp/int_cpu_bench.cpp` + 3 binários | harness CPU com flag budget-off |
| `tmp/int_golden_*.log` | saídas douradas p/ diff (base/final × perfis × repetições) |
| `tmp/cpu_results.csv` | linhas `round_base`/`final_nobudget`/`final_default` (backup prévio preservado) |
| `tmp/int_ctest_root.log`, `tmp/int_ctest_ui.log`, `tmp/int_cpu_*.log` | logs brutos dos portões |
| `tmp/wt_round_base/`, `tmp/build-round-base/` | worktree+build do baseline 6814bef |

**Veredito para a decisão do dono (marco "versão estável do Numeric Core"):** a rodada consolidada
(passos 2–4) introduz ZERO regressão de RAM/CPU-algorítmico/determinismo/compatibilidade contra o
próprio início da rodada; custos do gate de memória são reais e quantificados (§2/§6.4) e a única
lacuna funcional encontrada é cobertura do gate (§6.3), ambas decisões de escopo, não defeitos de
integração. Condições pendentes antes do push: decisão sobre §6.3/§6.4 e colocação do §6.2 na fila.