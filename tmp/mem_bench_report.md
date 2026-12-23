# Relatório — BENCHMARK de memória por ORIGEM: quem gasta heap na SymMath

**Data:** 2026-12-17 · **Branch:** v2 · **Build medido:** `build/libsymmath.a` (atual, pós-SSO/INLINE-LIMBS/ROM-09)
**Alvo:** ESP32 (~600 KB livres) · **Antecessor:** `tmp/peak_memory_report.md` (mediu QUANTO; este mede QUEM)

---

## 1. Metodologia

Sonda nova `tmp/mem_origin_probe.cpp` (mesma contabilidade do `peak_probe.cpp` anterior, com adições):

- Override global de `operator new/delete/new[]/delete[]` (+ alinhado) com header próprio de 16 B.
- **Registro de ORIGEM**: cada alocação grava `{endereço de retorno (__builtin_return_address(0)), tamanho, id do workload}`; cada **free** grava um evento na MESMA linha do tempo apontando o registro original → reconstrução temporal exata do vivo-por-módulo/função (não só cumulativo).
- `_ReturnAddress()` não existe no MinGW; `__builtin_return_address(0)` funciona e foi validado.
- Simbolização OFFLINE: link com `-static-libstdc++ -Wl,-Map=tmp/build-bench/membench.map`; o ld emite endereços por símbolo já desmandegados; script `tmp/build-bench/analyze.py` resolve RVA→função por busca binária e agrega por workload × tipo de bloco × função.
- Cada workload roda num processo separado (`exe <log> <id_ini> <id_fim>`), eliminando contaminação entre medições. **Zero descartes** em todos os logs (buffer adaptativo até 96M eventos).

**Validação cruzada:** os picos reconstruídos offline batem BYTE A BYTE com os `pico_delta` do `peak_probe.cpp` (2144 / 15550 / 11232 / 9288 / … / 156056) para os workloads em comum, e o "vivo não liberado ao fim" é 0 em tudo.

**Limitação conhecida:** a profundidade 1 de stack coloca boa parte das alocações dentro do libstdc++ (vectores/maps são containers da stdlib); esses blocos são atribuídos pelo TIPO DO ELEMENTO (ex.: `alloc<vector<pair<string,int>>>` ⇒storage de `CanonPoly`). Quando symmath aloca fora de template (ex.: `Limbs::grow_to`, `ode_solve_ivp`), a função exata aparece. Isso basta para identificar os consumidores, pois cada padrão de container mapeia para UMA estrutura do projeto (§4).

Artefatos: `tmp/mem_origin_probe.cpp`, `tmp/build-bench/{mem_origin_probe.exe, membench.map, analyze.py, memlog_*.bin, run_*.out, analysis_core.txt, analysis_expand.txt}`.

Workloads (id → operação): 01 construir polinômio g3 · 02/03 EDO linear 2ª/1ª ordem (`ode_solve_exact`) · 04 `integrate` racional · 05 `differentiate` racional · 06 `factor` grau 5 · 07 `simplify` racional · 08 `solve` cúbico · 09 `n_roots` grau 10 · 10 `linear_solve` 4×4 denso racional · 11 `taylor(sin,12)` · 12 `trig_reduce(sin²+cos²)` · 13–17 **adversarial** `expand((x+1)^n)` com n ∈ {24,48,96,192,384,768} sob limites default (`max_nodes=1024`, `recursion_depth=256`, `memory_budget_bytes=0`).

## 2. Tabela por workload

`cum` = bytes acumulados alocados pela operação (tráfego total); `pico` = delta de vivo (high-water); ambos em bytes pedidos.

| # | Workload | pico vivo | cum | nº alocs | maior bloco único | resultado |
|--:|----------|---------:|----:|--------:|------------------:|-----------|
| 01 | construir polinômio g3 | 2 144 | 3 568 | 73 | 128 | ok, footprint 1 982 B |
| 02 | ode y''+(2/5)y=0 | 15 550 | 530 556 | 12 937 | 384 | família verificada |
| 03 | ode y'+y=x | 11 232 | 454 359 | 9 477 | 2 688 | família ok |
| 04 | integrate racional | 9 288 | 188 026 | 4 296 | 288 | resolvida |
| 05 | diff racional | 6 032 | 24 856 | 658 | 128 | ok |
| 06 | factor (x−1)⁵ | 6 184 | 44 800 | 867 | 720 | ok |
| 07 | simplify racional | 4 256 | 42 848 | 915 | 144 | ok |
| 08 | solve cúbico | 2 144 | 3 248 | 65 | 128 | 3 soluções |
| 09 | n_roots grau 10 | **21 280** | **473 584** | 14 225 | 1 440 | sem raízes reais |
| 10 | linear_solve 4×4 | 5 440 | 17 544 | 428 | 384 | rank 4 |
| 11 | taylor sin ordem 12 | 9 440 | 84 544 | 2 200 | 448 | ok |
| 12 | trig_reduce sin²+cos² | 4 214 | 12 550 | 276 | 144 | ok |
| 13 | expand (x+1)²⁴ | 18 576 | 93 784 | 2 271 | 2 304 | ok |
| 14 | expand (x+1)⁴⁸ | 36 752 | 266 148 | 9 406 | 4 608 | ok |
| 15 | expand (x+1)⁹⁶ | 75 228 | 3 543 440 | 257 352 | 9 216 | ok |
| 16 | expand (x+1)¹⁹² | 156 056 | 62 065 160 | 3 137 297 | 18 432 | ok |
| 17 | **expand (x+1)³⁸⁴** | **332 232** | **945 294 436** | **26 046 432** | **36 864** | ok (footprint 212 508 B) |
| 18 | expand (x+1)⁷⁶⁸ | 158 392 | 1 934 248 276 | 40 147 376 | 36 864 | RECUSADO (max_nodes) |

Leituras-chave:
- **Pior pico individual sob limites default: ~332 KB (expandⁿ384)** — 55% do orçamento ESP32 em UMA operação. Em n=768 o sistema de limites recusa e o pico cai a 158 KB (a recusa acontece ANTES de estourar, mas só por sorte de parameterização: o truncamento é por nós, não por bytes).
- `memory_budget_bytes` default = **0 (desligado)** — nenhum workload é contido por orçamento de memória, apenas por contagem de nós.
- Tráfego cumulativo (churn) é 3 ORDENS DE GRANDEZA acima do pico em toda operação polinomial — relevante para desgaste de heap/fragmentação e tempo, não para pico.

## 3. Ranking dos TOP consumidores ABSOLUTOS (por pico vivo)

| Rank | Workload + caminho de código | Pico | Composição dominantes no instante do pico |
|---|------------------------------|-----:|-------------------------------------------|
| 1 | `expand((x+1)^384)` — `src/algebra/expand.cpp` → `src/internal/poly_canon.cpp` (canon_poly_mul) → `src/core/integer.cpp` (coeficientes bigint) | 332 232 | Node make_shared 48% (160 K) · storage CanonPoly/MonoKey 26% (86 K) · Limbs 12% (41 K) · vector\<NodePtr\> args 11% (37 K) |
| 2 | `expand((x+1)^768)` (caminho de RECUSA — faz o trabalho antes de recusar) | 158 392 | mesmo caminho; buffer/mapas de canon 84%, Limbs 15% |
| 3 | `expand((x+1)^192)` | 156 056 | idem rank 1 |
| 4 | `n_roots` grau 10 — `src/numeric/roots.cpp:148-190` (CoeffMap = map\<ll,Rational\>, cauchy bound) | 21 280 | mapas rb-tree de coeficientes 52% · Node 37% · limbs de Rational 7% |
| 5 | EDO linear 2ª ordem — `src/solver/ode_exact.cpp` (+ residual verification) | 15 550 | Node 67% · vector\<NodePtr\> 16% · mapas canon 14% |
| 6 | `taylor(sin,12)` — `src/calculus/series.cpp` | 9 440 | Node 51% · derivados/diff_detail 33% |
| 7 | `integrate` racional — `src/calculus/integ_*` via poly_canon/rat_detail | 9 288 | Node 60% · mapas string-keyed 28% |
| 8 | EDO linear 1ª ordem — inclui `ode_solve_ivp` alocando direto (`ode_exact.cpp`, 31 KB cum) | 11 232 | outros/mapas 43% · Node 40% |
| 9 | `expand((x+1)^96)` e `^48` | 75 228 / 36 752 | idem rank 1 em escala |
| 10 | `factor`/`simplify` grau 5 — `src/algebra/expand_factor_detail.cpp` (FactorPiece, distinct_atoms `map<string,ll>`:174) | 6 184 / 4 256 | mapas string-keyed + FactorPiece ~64% · Node ~30% |

Por **tráfego cumulativo** (quem passa mais bytes pelo operador new — correlaciona com tempo e fragmentação):

| Rank | Caminho | Cum (workload) | % do tráfego |
|---|---------|---------------:|-------------:|
| 1 | `Limbs::grow_to` + cópias (`src/core/integer.cpp:28,44,73`) nos expands ≥96 | até 1,9 GB | **98%** do expandⁿ384 |
| 2 | Storage de `CanonPoly`/`MonoKey` (mapas string-keyed, `src/internal/poly_canon.hpp:45-48`) | centenas KB–MB | 30–60% em ODE/integrate/factor/simplify |
| 3 | `make_shared<Node>` (`src/internal/node_build.cpp:65`) | ~200 KB por op | 8–30% |
| 4 | `vector<Expression>` temporários (residual verify em ODE, diff chains) | 80–170 KB | 20–44% |
| 5 | `map<ll,Rational>` de coeficientes (`roots.cpp:155,187`) | ~180 KB | 18% do n_roots |

## 4. Padrões dominantes identificados

1. **Nó = 1 alocação `make_shared<Node>`** (`node_build.cpp:65`, única fábrica) + opcional buffer do `vector<NodePtr> args`. Tamanho médio vivo ~150–192 B/nó (sizeof(Node)=192 conforme comentário NODE-UNION em `expression.hpp:84`). Em 11 de 13 workloads core, Node é o MAIOR consumidor no instante do pico (37–78%). É o piso estrutural de todo consumo.
2. **Máquina de chaves-STRING de polinômios** (`MonoKey = vector<pair<string,int>>`, `CanonPoly = flat_ordered_map<MonoKey,Rational>`): cada monômio carrega vetores de pares átomo-NOME(string)+expoente; nomes de átomos são gerados por `args_key`/`atom_key` (`poly_canon.cpp:97-150`) como strings novas. Domina o CUMULATIVO de toda operação que normaliza polinômios (ODE, integrate, factor, simplify, expand): 30–60%. No pico do expandⁿ384 vale ~86 KB (26%).
3. **Aritmética bigint (`Limbs`)**: inteiros ≤64 bits são inline (INLINE-LIMBS ✓), mas coeficientes de expansões/binomiais/gcd estouram rápido o inline e caem em `new uint32_t[count]` + realocation em cascata (`integer.cpp:28-36`): 98% dos 945 MB de tráfego do expandⁿ384, com maior bloco único do benchmark (36 864 B). Vivo no pico pesa pouco (12%), churn pesa MUITO.
4. **`vector<Expression>` temporários**: cadeias de derivação/residual-verification constroem vetores intermediários (44% do diff, 32% cum do ODE lin2).
5. **Diagnóstico/format Strings**: irrelevante para pico (<3% em todos os workloads) — boa notícia, SSO está funcionando.
6. **Linalg simbólico é leve**: linear_solve 4×4 = 5,4 KB pico; o custo é quase todo `Rational`>64 bits (vector\<ull\>). Eigen/LP não testados (fora do escopo desta rodada).

## 5. Recomendações priorizadas para o orçamento de 600 KB

| # | Recomendação | Onde | Impacto estimado |
|---|--------------|------|------------------|
| **R1** | **Internar chaves de átomo**: substituir `string` por id internado (u32 + tabela de internação por operação) em `MonoKey`/`CanonAtoms`. Elimina geração/comparação/liberação de strings por monômio. | `src/internal/poly_canon.{hpp:45,cpp:97-150}` | Pico: −30 a −60 KB nas operações polinomiais pesadas (bucket MonoKey+char ~46–86 KB no pico do expandⁿ384); churn: −20–40% dessas operações |
| **R2** | **Pool/arena de Node com tipos fixos** (slab de ~208 B, destruição em lotes como já faz QV2): elimina cabeçalhos por nó (hoje malloc arredonda + control block do make_shared) e fragmentação. É o maior item de pico em quase TODOS os workloads. | `src/internal/node_build.cpp:65`, `include/symmath/core/expression.hpp:84-126` | Pico: −20–30% em cargas node-heavy → ~65–100 KB no pior caso (332→~240 KB) e proporcional em resultados retidos (expressão de 212 KB → ~160 KB). Custo de refactor ALTO (muda ciclo de vida/`shared_ptr`) |
| **R3** | **Política de crescimento dos Limbs**: capacidade dobrada com reserva amortizada + reuso de buffer scratch nos produtos intermediários (gcd/binômios) em vez de `new`+descarte por produto (`grow_to` chama discard_heap a cada crescimento). | `src/core/integer.cpp:28-76` | Pico: −10–40 KB em expansões extremas; churn/tempo: −80–95% do tráfego de bigint (945 MB → ~50–150 MB no expandⁿ384). Ganho forte de LATÊNCIA no alvo embarcado |
| **R4** | **Ligar `memory_budget_bytes` por default** (ex.: 256 KB) — hoje é 0 (desligado); a contenção adversarial depende só de `max_nodes`, e o pico observado (332 KB) já consome 55% do orçamento com UMA operação. Orçamento ativo garante recusa nominal ANTES de acumular, deixando margem p/ pilha+runtime do ESP32. | `src/engine/limits.cpp` (default_limits) | Garante teto duro configurável; preserva ≥300 KB para todo o resto. Custo ~zero |
| **R5** | **Reuso de scratch em verificações**: residual-verification de ODE e laços de `canon_poly_mul` devem reaproveitar `vector<Expression>`/buffers entre iterações em vez de reconstruir (padrão nº 4 acima). | `src/solver/ode_exact.cpp` (ode_solve_ivp: 31 KB cum diretos), `src/internal/poly_canon.cpp` (canon_poly_mul) | −2–8 KB de pico e −30–50% de churn por operação de solver/cálculo |

**Conclusão de orçamento:** com limites default, o pior caso medido (UMA operação de expansão) atinge 332 KB de pico — cabe em 600 KB, mas sem margem para duas operações simultâneas ou para o runtime FreeRTOS. R1+R3+R4 levariam o pior caso a ~200–250 KB; R2 é o que destrava resultados grandes retidos em memória (expressões de 100–200 KB viram 30% menores). Os três primeiros são localizados; R2 é arquitetural e pode ser adiado.