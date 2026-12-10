# TODO — Tamanho do executável para ESP32

Auditoria 2026-12-08: medições + duplicidades remanescentes, com foco em
reduzir o tamanho do binário para o alvo bare-metal.

## Medições (host arm64, proxyrazoável para o alvo)

| Build | biblioteca (text+data) | `algebra_demo` __TEXT | Δ |
|---|---|---|---|
| Release `-O3` (padrão) | 1.926 KB* | 606 KB | — |
| `ALGEBRA_EMBEDDED=ON` (`-Os` + sections + sem exceções/RTTI) | 1.427 KB* | — | **−26%** |
| + LTO (medido à parte) | — | 459 KB | −24% |

**Re-medição 2026-12-08 (pós engine v2 / u-subst Phases 1–5 / funclib):**

| Config | biblioteca (text+data) |
|---|---|
| `EMBEDDED=ON` completo (integration + engine + funclib) | **1.611 KB** (Δ **+13%** sobre a auditoria: +184 KB de código novo) |
| `EMBEDDED=ON`, `WITH_INTEGRATION_ENGINE=OFF` | 1.575 KB (engine = 35 KB isolado) |
| `EMBEDDED=ON`, `WITH_INTEGRATION=OFF` (legado + engine fora) | **1.220 KB** (legado integration仍是 a alavanca: ~391 KB, ~24%) |

Componentes novos desde a auditoria: `engine.cpp.o` 35.4 KB (text),
`funclib.cpp.o` 18.3 KB (text — registro sempre ligado; se precisar, vira
opção). Proxy host do `algebra_demo` linkeado: __TEXT 913 KB sem
`--gc-sections`/LTO (o toolchain do esp-idf aplica os dois no default).
Leitura para o alvo: numa partição mínima de app (~1.3 MB) o build
completo **não cabe**; `WITH_INTEGRATION=OFF` (1.220 KB) cabe e mantém
parse/simplify/derivative/equality. Próximas alavancas já listadas em §3.

\* KB = 1024 B. No ESP32 (Xtensa/RISC-V + newlib) o ganho tende a ser MAIOR:
`--gc-sections` desliga seções por função e o iostream/locale do esp-idf é
caro — ver item 3 abaixo.

## 1. Feito nesta auditoria

- **Opção `ALGEBRA_EMBEDDED=ON`** no CMake (só no alvo `algebra`; os testes
  mantêm exceções porque um `catch(...)` existe em `integration_tests.cpp`):
  `-Os -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti`.
  Seguro por construção: a biblioteca não lança por contrato (único `throw`
  é o pool build, OFF por padrão) e não há `dynamic_cast`/`typeid` na árvore.
- **Contrato exceptions/RTTI-free cobrado por gate (`check_ownership.sh` §6):**
  `throw`, `dynamic_cast`, `typeid`, `catch (` e `std::exception` falham o gate
  em `src/`+`include/`. Única exceção sancionada: o `throw std::bad_alloc()` do
  caminho `operator new` do pool (`pool_alloc.cpp`), já protegido por
  `#ifdef __cpp_exceptions` (cai em `abort()` sem exceções). Note que o próprio
  `pool_alloc.cpp` usa `std::mutex` (commit b404484) — camada opt-in de heap,
  isenta do gate lock-free (§4) com justificativa no script; o alvo bare-metal
  reconstrói essa camada single-threaded.
- Testes passam com a opção ligada + `-Werror` (2/2, 0 warnings).

## 1b. Gating por módulo — implementado (`ALGEBRA_WITH_INTEGRATION`)

Medição por módulo mostrou `integration` = 25% da biblioteca e folha perfeita
(nada em `src/` chama `integrate()`; nenhum outro header público o inclui).

- `-DALGEBRA_WITH_INTEGRATION=OFF`: remove as 23 fontes do módulo, a declaração
  pública (guard `ALGEBRA_NO_INTEGRATION`, propagado PUBLIC pelo CMake), as 5
  seções de teste de integração e o alvo `algebra_cli` (frontend que o usa).
- `api_gate` continua compilando o header completo (gate inalterado).
- Medido: biblioteca text+data 1.428 KB → 1.067 KB (−25% sobre o embedded;
  **−45% sobre o Release -O3 original**). Testes 2/2 nas duas configs.
- Próximo candidato se precisar de mais: `equality` (106 KB) e `systems`
  (90 KB) — mas verificam dependências antes (equality é usado pelos gates
  de teste; systems pode ser chamado por solve).

## 2. Duplicidades — estado atual (revisão da TODO_DUPRICAO_E_HELPERS.md)

| item do TODO_DUPRICAO | estado hoje |
|---|---|
| Lote 1 (leitores int64 de expoente) | ✅ feito (`as_var_power` etc., 32 call sites) |
| Lote 2 (`num_key`, `gcd_exact`, `pow_map`, `tan`) | ✅ feito |
| Lote 3 (gate exact-leaf, odometer) | ✅ obsoleto/fecho — odometer não existe mais |
| **Lote 4 (esqueleto gaussiano)** | **parcial**: `solve_linear_system` já é compartilhado (`apart_2` → `apart_3`, `integration_rational`); resta só `determinant_of` em `eliminate_resultant.cpp:202` (33 linhas, opera sobre `UExpr` — domínio diferente, unificar tem risco maior que ganho; deixar) |
| gate exact-leaf | restam 2 cópias (`equality_check_1.cpp:178,185`, `equality_rational_tier.cpp:36`) com texto ligeiramente diferente — cosmético, não vale helper |

Conclusão: a duplicação real já foi consumida pelos lotes 1/2/3/5. O que
resta não move o ponteiro do tamanho.

## 3. O que ainda pesa no alvo (por ordem de impacto no ESP32)

1. ~~**`iostream` em headers públicos**~~ — **RESOLTO (2026-12-08)**:
   `num_value.hpp` e `rational_number.hpp` agora incluem só `<ostream>`
   (o `operator<<` permanece; `<iostream>` puxava istream + locale para
   toda TU). Gate `check_ownership.sh` §5: `<iostream>` em `src`/`include`
   falha o build (exceção documentada: `src/main.cpp` é frontend). O que
   ainda pesa e é decisão de API: `<sstream>` nos headers de impressão
   (`Expr::print` retorna string) — trocar por string-builder próprio só
   com o alvo na bancada.
2. **`--gc-sections` + LTO no link final** — decisão do toolchain do
   consumidor (esp-idf já vem com `-ffunction-sections -Wl,--gc-sections`
   no default). Medido à parte: LTO tira mais ~4% sobre o `-Os`.
3. **`std::function`** (5+ sítios: `RewriteCondition`, universos de tier)
   — type-erasure com alocação; custo de tamanho pequeno, custo de heap em
   runtime. Trocar por template só se o profiler do alvo reclamar.
4. **Portabilidade já resolvida**: `__int128` tem fallback
   (`#if defined(__SIZEOF_INT128__)` em `num_value.hpp:113`) — Xtensa/RISC-V
   não têm `__int128` e o build não quebra.

## 4. Não-fazer (registrado para não reabrir)

- Fundir `determinant_of` com `solve_linear_system`: domínios diferentes
  (`UExpr` vs `Rational`), o TODO_DUPRICAO já marcava "ganho menor, risco
  maior".
- Helper para as 2 cópias do gate exact-leaf: texto de diagnóstico diverge
  de propósito (contextos diferentes); unificar é perda, não ganho.
- `std::map`/`std::string` em vez de containers mais leves: é custo de heap
  (runtime), não de flash; só mexer com profiling do alvo.
## Re-medição 2026-12-10 (pós M2-fix/M3/printer/Batch C) — GCC/MinGW proxy host

| Config | biblioteca (.text arquivo) | Δ |
|---|---|---|
| Release normal (`build-gcc`) | ~3.83 MB em todos os TUs do arquivo | — |
| `algebra_demo.exe` (Release, só objetos linkados) | **1.76 MB text** | — |
| `EMBEDDED=ON` (integration legado OFF por padrão) | **1.297 KB×10³ text + 17 KB data ≈ 1,31 MB** | −18% vs a linha de 1.611 acima |
| `EMBEDDED=ON` + engine v2 OFF | **1.148 KB×10³ text** (1 175 532 B) | −29% vs 1.611 |

Nota: os totais acima são .text do arquivo estático (`size -t`, todos os TUs);
um executável real só existe com o toolchain esp-idf (bloqueador de proxy no
host registrado abaixo). Leitura para a partição mínima (~1,3 MB): o EMBEDDED
completo fica NA BORDA; sem o engine cabe com folga mantendo
parse/simplify/derivative/equality/matching.

Mapa por módulo sob EMBEDDED (top, .text): integration_engine 149K,
manipulation 141K, elementary 134K, simplify 123K, solve 93K, polynomial 87K,
equality 84K, rules 65K, systems 61K, eliminate 55K, expr 52K. Não há dominador
único — o corte estrutural passa por OPÇÕES de módulo, não por um alvo só.

### Bloqueador de proxy no host (registrado)

O link de QUALQUER executável contra a lib EMBEDDED em MinGW/GCC 16 falha com
`undefined reference` ao move-ctor de `std::basic_string` sob `-fno-exceptions`
(referenciado fora-de-linha por objetos otimizados; o esp-idf compila seu próprio
libstdc++ com os flags do alvo, então NÃO afeta o alvo real — só a proxies de
host). Consequência: números de executável embarcado exigem toolchain esp-idf;
aqui valem os totais de arquivo/arquivo.

### Alavancas estruturais medidas (decisão do dono — não agendadas)

Seguem o precedent de `ALGEBRA_WITH_INTEGRATION` (gate `*_NO_*` visível, fontes
fora, seções de teste fora):
1. `ALGEBRA_WITH_ELIMINATE=OFF` → **−55K** — VERIFICADO folha: consumers reais
   são só o include-umbrella (`manipulation.hpp`, `solve_2.cpp` — sem chamada) e
   menções em comentário/string do engine; guards triviais.
2. `ALGEBRA_WITH_SYSTEMS=OFF` → **−61K** — consumer interno único: `src/main.cpp`
   (frontend demo, já excepcionado no ownership gate).
3. Família elementar/funclib (134K+18K) — o doc já registra a posição: registro
   sempre ligado; vira opção só se a bancada reclamar.
4. Toolchain do consumidor: `--gc-sections`+LTO já vêm no esp-idf default; LTO
   medido historically tira mais ~4% sobre o `-Os` (§3 item 2) — permanece
   decisão do link final, não da biblioteca.

## Estudo obj × linhas (2026-12-10) — o que explica os 1,3 MB

Método: `.text` por objeto (`size`, build EMBEDDED) cruzado com LOC dos
fontes correspondentes (`wc -l src/<arquivo>.cpp`). Biblioteca: 141 objetos,
1.298 KB .text; fontes do lib ≈ 20K LOC compiladas nesse build → densidade
média **~66 B/linha**.

### Densidade por módulo (B/linha, ordenada)

rules 95 · derivative 82 · funclib 78 · simplify 76 · trig 74 · equality 74 ·
integration_engine 67 · eliminate 67 · systems 65 · manipulation 63 ·
elementary 63 · solve 62 · expr 57 · rewrite 58 · domain 54 · canonicalize 54 ·
proof 51 · polynomial 48 · numeric 56 · matching 47.

### Extremos por ARQUIVO (top text)

| Arquivo | text | LOC | B/linha | caráter |
|---|---:|---:|---:|---|
| equality/equality_poly_tier | 18,0K | 160 | **116** | kernel aritmética exata (coef maps checados) |
| solve/solve_solvers_1 | 19,5K | 178 | **112** | Cardano/Ferrari: temporários NumValue/Rational checados |
| elementary/elementary_tier | 20,7K | 213 | **100** | despacho + regras elementares |
| equality/equality_rational_tier | 18,9K | 213 | 91 | cross-product exato |
| elementary/elementary_rules_1 | 27,9K | 318 | 90 | contexto-regras |
| manipulation/factor | 30,4K | 448 | 69 | fatoração |
| matching/matching_ac | 20,4K | 495 | **42** | sacos/trail (densa em lógica, rala em aritmética) |

### Conclusão (honesta)

1. **Não há bloat escondido**: densidade uniforme 42–116 B/linha, média ~66 —
   o tamanho escala com LARGURA DE FUNCIONALIDADES × o custo da aritmética
   exata, não com código gerado/inchado. O `-Os` já faz sua parte
   (arquivo normal 3,83 MB → EMBEDDED 1,30 MB, −66%).
2. **Os outliers (~90–116 B/linha) são todos kernels de aritmética verificada**
   (equality tiers, solvers, elementary): cada linha de operação NumValue/Rational
   vira vários instrutos — promoção de kinds, checagens de overflow, guards.
   É o PREÇO DO CONTRATO DE HONESTIDADE (sem UB, sem wrap silencioso). Reduzir
   bytes aí significa negociar somsoundness — registro como NÃO-AÇÃO no espírito
   do §4: só mexe se a bancada do alvo reclamar com profiling.
3. **As alavancas continuam estruturais**: opções de módulo (eliminate 55K,
   systems 61K, engine 150K — registrados acima) e gc-sections+LTO do toolchain
   do consumidor. Micro-otimização por arquivo não muda a ordem de grandeza.
