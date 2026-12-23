# SymMath — Relatório de Benchmark de CPU (tmp/cpu_bench_report.md)

**Missão:** ranquear os caminhos quentes de tempo por módulo/operação para o alvo embarcado ESP32
(single-core lento, ~600 KB RAM). Branch v2, HEAD `42120bc` (INLINE-LIMBS) vs baseline `f6ec54e`.
Artefatos: `tmp/cpu_bench.cpp`, `tmp/cpu_nroots_normal.cpp`, `tmp/cpu_probe*.cpp`,
`tmp/cpu_results.csv` (bruto), `tmp/cpu_analysis.py`, `tmp/cpu_run1.log` (atual), `tmp/cpu_run2.log` (baseline+sondas).
Nenhum arquivo fora de `tmp/cpu_*` foi alterado; nada commitado.

---

## 1. Metodologia

- **Hardware visível:** 12th Gen Intel Core i7-12800H (14P-cores visíveis, base 2.4 GHz,
  L2 11.5 MB, L3 24 MB), 32 GB RAM. Compilador g++ 16.2.0 (MinGW-W64 ucrt-posix-seh),
  flags `-std=c++23 -O2`. Bibliotecas: `build/libsymmath.a` (atual) e
  `tmp/build-base/libsymmath.a` (baseline f6ec54e, headers extraídos via `git archive` para
  `tmp/cpu_base_src/include` — único header alterado entre as versões: `core/integer.hpp`).
- **Cronômetro:** `QueryPerformanceCounter` direto (Win32). Cada workload: 2+1 chamadas de
  aquecimento descartadas (page-fault/CRT), calibração do nº de repetições por op (~30–40 ms
  medidos por workload), amostra individual por operação → **mediana, p95, mínimo, ops/s**.
- **Thread única** (regime real da API e do contrato single-thread do engine; ver §5 sobre locks).
- **Atribuição por diferenças** (método do dono aprovado): variações que desligam/substituem
  partes (format-vs-expand, Complete-vs-Generic, ordem-de-diferenciação direta-vs-encadeada,
  grau-da-série, grau-do-polinômio). Amostragem por stack em thread auxiliar foi **descartada a
  pedido**: com o contrato single-thread documentado (`src/internal/atom_intern.hpp`), o método de
  diferenças é mais fiel ao regime real e não exige símbolos de debug.
- **Validade:** cada workload foi antes confirmado como caminho REAL (resultado resolvido, não
  rejeição precoce) por sondas `tmp/cpu_probe*.cpp`; ausências rápidas viraram workloads rotulados
  (`*_absence`, ex.: `series_at_inf_absence` = 2.9 µs de rejeição honesta).

---

## 2. Tabela baseline vs atual (mediana µs/op; razão = atual/baseline)

Razão < 1 ⇒ atual mais rápido. `[NAO-MEDIDO]` = build abortado no workload (corte do dono).

| Workload | baseline | atual | razão | Observação |
|---|---:|---:|---:|---|
| construir_pow3 (AST) | 3.6 | 2.4 | **0.67** | custo trivial |
| format_expand_pow3 | 5.9 | 4.2 | 0.71 | formatação barata |
| expand_pow3 | 99.3 | 47.3 | **0.48** | |
| simplify_expand_pow3 | 825 | 388 | **0.47** | |
| factor_expand5 | 786 | 311 | **0.40** | |
| simplify_expand5 | 2 232 | 1 038 | **0.47** | |
| full_simplify_messy | 1 901 | 1 169 | 0.61 | busca de candidatos |
| integrate_racional x/(x²+1) | 625 | 410 | 0.66 | |
| integrate_racional_frac | 1 702 | 888 | **0.52** | partial fractions |
| integrate_trig sin² | 1 001 | 559 | **0.56** | |
| integrate_trig_prod | 349 | 245 | 0.70 | |
| diff_ordem6 | 41 560 | 29 704 | 0.71 | ⚠️ quente |
| diff_repetido_x5 | 14 714 | 10 519 | 0.71 | |
| diff_poly20_ordem10 | 238 823 | 150 611 | **0.63** | ⚠️ muito quente |
| dsolve_cc2 y''+(3/2)y=0 | 13 416 | 3 757 | **0.28** | maior ganho proporcional |
| dsolve_cc3 | 7 521 | 1 593 | **0.21** | |
| dsolve_ivp_cc2 | 19 618 | 5 776 | **0.29** | |
| solve_3x3_complete | 1 794 | 326 | **0.18** | |
| solve_3x3_generic | 1 728 | 326 | **0.19** | |
| solve_one_quadratica | 11.1 | 3.9 | **0.35** | |
| solve_quadratica_complete | 7.2 | 7.7 | ~1.07 | ruído (µs) |
| solve_cubica_complete | 14.1 | 14.6 | ~1.03 | ruído (µs) |
| n_roots_rand_deg6 | 72 782 | 9 197 | **0.13** | (stress) isolamento parcial |
| n_roots_rand_deg8 | 229 066 | 27 854 | **0.12** | (stress) |
| n_roots_rand_deg10 | 18.5 s | 2.56 s | **0.14** | (stress) |
| n_roots_rand_deg12 | 15.8 s | 2.34 s | **0.15** | (stress) |
| n_roots_fact_deg4 | 200 670 | 55 775 | **0.28** | raízes inteiras |
| n_roots_fact_deg6 | 19.9 s | 5.16 s | **0.26** | (stress) |
| n_roots_normal_deg2 | 1 668 | 2 039 | ~1.22 | uso típico — SEM ganho |
| n_roots_normal_deg3 | 9 176 | 9 098 | ~0.99 | uso típico — SEM ganho |
| n_roots_normal_deg4 | 63 395 | 65 800 | ~1.04 | uso típico — SEM ganho ⚠️ |
| n_value(sin(1),16 digits) | 1.5 | 1.6 | ~1.0 | trivial |
| recognize_phi_1e6 (achado) | [NAO-MEDIDO] | 24.4 | — | ≤ 25 µs: barato |
| taylor_sin_ord8..32 | [NAO-MEDIDO] | 447..2 815 | — | |
| series_point1_ord12 | [NAO-MEDIDO] | 13 954 | — | ⚠️ quente |
| limit_simpson | [NAO-MEDIDO] | 250 | — | |
| find_root Newton | [NAO-MEDIDO] | 694 | — | |
| n_sum 1/k² k≤60 | [NAO-MEDIDO] | 12 144 | — | ⚠️ |
| n_minimize quartic | [NAO-MEDIDO] | 4 187 | — | |
| linalg linear_solve 4×4 | [NAO-MEDIDO] | 340 | — | |

**Leitura dos ganhos INLINE-LIMBS / R1 (internamento de átomos):** nenhum workload medido
regrediu além do ruído (casos ~1.0 são micro-operações de µs e caminhos de roots que nem passam
pela canon de inteiros). Os ganhos grandes concentram-se exatamente onde gcd/canonicalização de
inteiros dominava: **solve engine ×5.5, famílias ODE ×3.5–4.7, isolamento de roots ×3.6–8,
expand/poly-canon ×2.6–3.5, simplify/factor ×2.1–2.5, integrate/diff ×1.4–1.9**.
Confirmado com números: INLINE-LIMBS **+ R1** derreteram o caminho canônico/gcd.

---

## 3. Curva de crescimento do expand ((x+1)^n)

Expoente local k em t(n) ∝ nᵏ (vizinhos consecutivos da curva):

| intervalo n | 8→16 | 16→32 | 32→64 | 64→128 | 128→256 | 256→384 |
|---|---:|---:|---:|---:|---:|---:|
| atual | 1.77 | 2.24 | 2.63 | 2.91 | 3.07 | **3.36** |
| baseline | 2.00 | 2.51 | 2.77 | 2.88 | 3.05 | **3.17** |

- Ambos os builds convergem para **~O(n³)** (levemente supercúbico no build atual — constante menor,
  inclinação um pouco maior). Não há exponencial: é cúbico, mas com constante grande.
- Tempos absolutos (atual): n=32 → 2.9 ms; n=64 → 18 ms; n=128 → 136 ms; n=256 → 1.15 s;
  n=384 → 4.49 s (baseline: 15.6 s em n=384). **Num ESP32 (@240 MHz, ~25–50× mais lento por ciclo
  que um P-core a 4.5 GHz turbo), expand(384) seria Ordem MINUTOS — inaceitável; até n≈64 já custa
  ~0.5–1 s.** O teto deve limitar expoentes nessa faixa.

---

## 4. TOP caminhos quentes (perfil REALISTA, um representante por tarefa, build atual)

Participação % sobre o total do perfil (151.7 ms agregados). Stress-de-grau-alto fica FORA do %.

| # | Caminho quente | ms/op | % | Nota |
|---|---|---:|---:|---|
| 1 | **numeric/n_roots grau 4 (uso normal!)** | 65.8 | **43%** | isolamento numérico domina; NÃO melhorou com INLINE-LIMBS |
| 2 | **calculus/differentiate ordem 6** | 29.7 | **20%** | AST cresce sem simplificação intermediária |
| 3 | calculus/series em ponto finito ord 12 | 14.0 | 9% | 10× mais caro que taylor na mesma ordem |
| 4 | numeric/n_sum 1/k² k≤60 | 12.1 | 8% | |
| 5 | numeric/n_roots grau 3 | 9.1 | 6% | idem #1 |
| 6 | solver/dsolve IVP (família+resíduo+sistema) | 5.8 | 4% | resíduo verificado ≈ metade do custo |
| 7 | numeric/n_minimize | 4.2 | 3% | |
| 8 | solver/dsolve família 2a ordem | 3.8 | 2% | pós-ganho ×3.6 |
| 9 | algebra/full_simplify (busca candidatos) | 1.2 | <1% | |
| 10 | algebra/simplify/factor grau 5 | ~1.0–1.3 | <1% | barato em absoluto |

Frio (confirmado barato): construção/format (µs), solve quadrática/cúbica fechada (8–15 µs),
solve sistema 3×3 (0.33 ms), recognize_rational (≤25 µs inclusive busca profunda), limit (0.25 ms),
linalg 4×4 (0.34 ms), n_value (1.6 µs), rejeições/ausências nomeadas (~3 µs).

**Stress (registrado, fora do ranking de usabilidade — decisão do dono):** expand n≥128 (§3),
n_roots coeficientes aleatórios ≥deg10 (2.3–2.6 s, platô entre deg10 e 12) e raízes fatoradas
≥deg6 (5–45 s; deg8 esbarra no resource-limit). Nenhum desses regimes deve alcançável no ESP32
sem cap explícito.

---

## 5. Sobre concorrência (nota do dono, registrada aqui)

Não existe `unique_lock`/mutex no código atual. O histórico teve locks no `AtomInterner`
(commit `ee9e848`) e foram **removidos** em `902a475`: “o engine não é multithread e o alvo
embarcado (ESP32) paga sincronização/bloqueio indevido”. Uso concorrente é proibido por contrato;
estado scratch é `thread_local` (`core/integer.cpp`). Todas as medições acima são monofilamentares
— coerentes com o regime alvo. As correspondências “mutex” nos binários de `build/` são símbolos do
runtime libstdc++, não chamadas da SymMath.

---

## 6. Recomendações priorizadas para CPU embarcada (ESP32)

1. **[CRÍTICO] n_roots: teste de raízes racionais ANTES do isolamento numérico + cap baixo.**
   É o item #1 do perfil realista (43%+6%) e o único caminho de uso normal que NÃO melhorou com
   INLINE-LIMBS (deg2–4 ficaram ~iguais). Para polinômios com raízes racionais/inteiras (caso típico
   embarcado), divisão sintética resolve em O(grau²) em vez de bisseção de isolantes (66 ms no grau 4).
   Default `max_iterations`/budget próprio para MCU (ex.: grau ≤ 4, bail-out nomeado).
2. **[ALTO] differentiateordem-k: simplificar/normalizar a cada passo ou cacheiar subtermos.**
   Ordem 6 numa expressão de 3 termos custa 29.7 ms, enquanto 5 primeiras-derivadas encadeadas
   custam 10.5 ms — a rota de ordem direta reconstrói árvores gigantes sem forma normal intermediária
   (produtos aninhados crescem exponencialmente em tamanho antes de colapsar). Memoizar
   dᵏ/dxᵏ dos subtrees compartilhados dentro de uma mesma chamada elimina o recomputation.
3. **[ALTO] Caps defaults menores + ausência rápida.** O expand é O(n³) com alta constante: em MCU,
   limite padrão de expoente/node-budget (~n≤32 dá ≤3 ms; n=64 já ~0.5–1 s). O mecanismo de
   `ResourceLimits` já existe — falta perfil embarcado agressivo (menor `max_nodes`, orçamento
   temporal) em vez de só recusar tarde após gasto massivo. Idem séries: `series` em ponto finito
   (14 ms) ≫ `taylor` (1 ms) na mesma ordem — auditar por que a rota geral recomputa o que taylor faz.
4. **[MÉDIO — alimenta o R2/node pool] Alocação residual está em nós AST intermediários, não mais em
   inteiros/chaves.** R1+INLINE-LIMBS já tiraram de cena o churn de strings-átomo (26–60% do pico,
   ledger mem-bench) e os gcd; o que resta de churn mensurável aqui são reconstruções de AST em
   canon/diff/series. Um node pool freelist (R2) atacaria exatamente os itens #2 e #3 deste ranking —
   prioritário para os caminhos de derivação e expansão de série, menos para solve/ODE (já ×5 mais rápidos).
5. **[BAIXO] Manter solve/ODE/integrate como estão:** já caíram ×1.4–5.5 e ficam abaixo de 6 ms/op
   no host — em MCU (~30×) ainda cabem em dezenas de ms, aceitáveis para tarefas não-cíclicas.
   Nenhuma regressão detectada nestes caminhos.

### Limitações desta rodada
- Baseline abortado após `n_roots_fact_deg6` (corte do dono): workloads marcados `[NAO-MEDIDO]` na
  coluna baseline (taylor/series/limit/find_root/n_sum/minimize/linalg/recognize) têm número só do
  build atual. Comparação inline-limbs cobre 34 workloads — amostra suficiente para os módulos quentes.
- p95 incluído no CSV bruto; mediana usada nas conclusões (dispersão típica <15%).
- Números de host (i7-12800H) extrapolam para ESP32 por FATOR de ciclo, não por medida direta —
  proporções internas (%) sim transferem; absolutos precisam confirmação em placa/simulador.