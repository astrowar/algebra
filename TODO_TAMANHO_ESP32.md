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

## §S — Alavanca #1 medida: a maquina de stream/locale (auditoria 2026-12-10)

Auditoria pedida: "a lib esta maior que o possivel; ha duplicidade?". Varredura
com ferramenta nova (`tools/link_map.py`, `tools/dup_symbols.py`,
`tools/stream_weight.py` — todos medem artefato real, nao estimativa).

### Medicao do link real (proxy host GCC/MinGW, `-O3 -ffunction-sections`, gc-sections)

Driver minimo SEM iostream chamando parse/simplify/derivative/equals/factor:

| Componente | .text linkado |
|---|---:|
| biblioteca (`libalgebra.a`, sem engine/integracao) | **1 367 KB** |
| runtime externo (libstdc++ + mingw) | **672 KB** |
| **→ do qual: maquina de stream/locale** | **628 KB** |

Objetos externos peso-top: `wlocale-inst.o` 96.6K, `locale-inst.o` 96.0K,
`cxx11-locale-inst.o` 86.5K, `cxx11-wlocale-inst.o` 81.2K, `sstream-inst.o`
49.0K, `istream-inst.o` 27.7K, `ostream-inst.o` 24.3K, shim_facets 42.5K,
codecvt/collate/moneypunct/time_get o resto.

### Cadeia causal (o map e explicito, nao e inferencia)

```
libstdc++.a(ios.o)           <- libalgebra.a(elementary_trig.cpp.obj): std::ios_base::ios_base()
libstdc++.a(sstream-inst.o)  <- libalgebra.a(elementary_trig.cpp.obj): ~basic_ostringstream()
```

A raiz é `Expr::print()` / `Expr::short_print()` **inline em `expr.hpp:217/224`**,
que constroem um `std::ostringstream`. Qualquer TU que chame `.print()` instancia
ostringstream → puxa ios/locale/codecvt/collate/moneypunct/time_get inteiros.
Dentro da própria arvore há **118 call sites** de `.print()`/`short_print()`;
mais 5 TUs que fazem o mesmo por conta propria (`condition_detail_1/2`,
`equality_types_1/2`, `canonicalize_detail`, `simplify_term`, `solve_solvers_1/2/3`,
`systems`). O gate §5 (proibir `<iostream>`) funciona — o problema não é
`<iostream>`, é `<sstream>`/ostringstream no caminho de impressão, exatamente o
item que a §3 marcava como "decisao de API, medir com o alvo na bancada".
**Está medido agora.**

### Experimento controlado (prova de causalidade, fora da arvore)

Duas funções identicas que so differem no backend de texto:

| TU | .text do executavel linkado |
|---|---:|
| `std::ostringstream os; os << x << "/3";` | **946 904 B** |
| `std::string s = "v" + std::to_string(x); s + "/3"` | **159 820 B** |

Δ ≈ **767 KB** de maquina de stream/locale por uso de ostringstream neste
toolchain. No esp-idf os numeros absolutos mudam (libstdc++ do alvo), mas a
classe de custo é a mesma e é a maior sozinha — maior que todas as opcoes de
modulo somadas nesta auditoria.

### Proposta (U-S1: backend de impressao sem streams)

Trocar o backend por um construtor de string proprio, mantendo a API publica
IDENTICA (`print()`, `short_print()`, `Condition::print()`, `to_string(NumValue)`
continuem devolvendo `std::string` com o MESMO texto):
- `detail::expr::Str` (append + `format_double` via `snprintf`/`to_chars` com a
  mesma precisao de hoje — `max_digits10` para reais, `std::to_string` para ints);
- `print_into_impl(std::ostringstream&)` → `print_into_impl(Str&)`: sao headers
  `*_detail` (internos), nada publico muda de assinatura;
- migrar os 6 grupos de TUs acima; `Expr::print()`/`short_print()` deixam de ser
  inline-com-stream e passam a delegar ao builder.

Aceite: suíte de impressao (series PRN + todo o restante) verde **sem uma linha
de teste alterada** (o texto é pinado pela frota existente); gate §5 reforçado
para barrar `<sstream>` em `src`/`include`; medição antes/depois do link do
driver minimo acima gravada aqui. Risco declarado: formatagem de `double`
(`operator<<` vs snprintf) é o unico ponto onde o texto pode divergir — por isso
o aceite é a frota de testes, nao revisao visual.

### Duplicacao no ARQUIVO (medida, com ressalva honesta)

`tools/dup_symbols.py` sobre `build-size-gc/libalgebra.a`: 246 funcoes definidas
em mais de um objeto, **517.6 KB de copia excedente** (texto total das copias
563 KB). Top: `Expr::clone()` 76 copias (567 KB), `~Expr()` 96 copias, NumValue
`operator*`/`/`/`==`/`+`/`-` (13–55 copias cada), `free_variables()` 10 copias,
`too_deep()` 14 copias — tudo funcao **inline definida em header**, compilada em
cada TU.

Ressalva: no link final essas copias são COMDAT e o linker fica com UMA
(verificado: `Expr::clone()` aparece 1x no exe). Ou seja isto infla o `.a` e o
tempo de build, **não** necessariamente o flash. Continua valendo como limpeza
(menos recompilação, arquivo menor para quem distribui binario), mas não entra
como alavanca de ROM — registrado para nao virar fantasma na proxima auditoria.

### U-S1 IMPLEMENTADO (2026-12-10): core sem streams — medido

Backend de texto trocado por `detail::text::Sink` + `format_real`
(`include/algebra/core/text_sink.hpp`, definição em `src/numeric/numeric_detail.cpp`).
`<sstream>`/`ostringstream` saíram da árvore inteira (gate §5 agora barra
`<sstream>`/`<fstream>`/`<iomanip>` junto com `<iostream>`). Texto idêntico:
a única formatação que dependia de stream era Real, e `%.*g` na mesma precisão
é byte-idêntico a `defaultfloat` daquela precisão — verificado em 250 026 valores
(subnormais, denorm_min, max, ±inf, nan, ±0, inteiros como double, 200k sorteados):
zero divergências. Os solvers numéricos pediam precisão 12 e mantêm 12.

| Medição (proxy host GCC/MinGW, gc-sections, sem engine/integração) | antes | depois |
|---|---:|---:|
| exe do driver mínimo `parse+simplify` (.text) | 1 472 708 | **732 352** (−50%) |
| exe do driver com `equals/factor/derivative` (.text) | 2 457 524 | **1 724 208** (−30%) |
| runtime externo linkado | 672 KB | **71.5 KB** |
| objetos locale/codecvt/collate/sstream/istream no link | muitos | **zero** (`grep -c` = 0 no map) |
| `.text` do arquivo EMBEDDED (sem engine) | 1 175 532 | 1 186 372 (+0.9%) |

O +0.9% do arquivo é o próprio Sink/format_real no lugar das chamadas de stream —
troca de ~11 KB de objeto por ~740 KB de link. Aceite: ctest 3/3 (suite 2018/0 +
equality) sem uma linha de teste alterada; gates ownership/line-limit limpos;
build `ALGEBRA_POOL_ALLOC=ON` 3/3.

## §T — Auditoria de INCLUDES: o que mais pesa (2026-12-10, após U-S1)

Método: inventário de todos os `#include <...>` da árvore + A/B medido
(rebuild e comparação de `.text`) + map do link para atribuir objetos externos.

| Include | Arquivos | Veredito medido |
|---|---:|---|
| ~~`<sstream>`~~ | 14 → 0 | **era O vilão** (U-S1 acima): 628 KB de locale/ios no link |
| `<stdexcept>` | 18 | **0 bytes**: removido de todos, `.text` do arquivo idêntico ao byte (1 186 372 antes e depois), compila e suíte verde. Não havia UMA exceção lançada (gate §6 já proíbe); só comentário mencionava. Fica removido por higiene/acoplamento — inclusive de `num_value.hpp`, header de maior transmissão. |
| `<iostream>` | 1 | `src/main.cpp` (frontend demo, isento por design do gate §5) |
| `<iterator>`, `<numbers>`, `<cstdio>` | 2+4+3 | uso legítimo e custo nulo (constantes header-only; `snprintf` em `num_value.hpp`/`numeric_detail.cpp`) |
| `<mutex>` | 1 | só `src/memory/pool_alloc.cpp`, compilado **apenas** com `ALGEBRA_POOL_ALLOC=ON` (default OFF) — `target_sources` dentro do `if`. Não existe no arquivo EMBEDDED nem no Release normal: zero byte, zero mutex. Consumidores: `tests/framework.hpp` (modo RAM-measure) e `tools/algebra_cli.cpp`; nenhum caminho da biblioteca chama. |
| RTTI/vtable | — | zero `virtual`/`typeid`/`dynamic_cast` na árvore: não há typeinfo nem vtable custando flash |

### O que sobrou no link (e por quê) — 71.5 KB externos

- **~33 KB** `string-inst.o`/`cow-string-inst.o`/`sso_string.o`: maquinaria de
  `std::string`. Inerente ao contrato público (`print()`/`explain()` devolvem
  `std::string`). Só cai com mudança de API.
- **~20 KB** cadeia de exceção (`functexcept`→`stdexcept`→`system_error`,
  `eh_*`): aparece porque ESTE build host tem exceções ligadas. No alvo vale
  registrar o fato medido: mesmo com `-fno-exceptions` o arquivo EMBEDDED ainda
  tem **181 refs indefinidas** a helpers do libstdc++ — `__throw_length_error`
  ×111 (crescimento de vector/string), `__throw_bad_function_call` ×23 (guard de
  `std::function` vazio), `__throw_logic_error` ×20, `__throw_out_of_range` ×7.
  Nenhum `__cxa_throw` (nada lança). Duas alavancas candidatas, ambas com decisão
  de dono pendente:
  1. trocar `std::function` por callback tipado/template → elimina as 23 refs e
     as alocações de type-erasure (texto único pós-link: só 2.5 KB, o ganho é
     principalmente symbol/heap e a cadeia de exceção);
  2. shim `abort()` para os helpers no build embarcado (prática comum em port
     bare-metal) → tira a cadeia `functexcept/stdexcept/system_error` do binário.
- **~12.6 KB** o próprio driver de medição.

### Texto pós-link: quem manda de verdade

Simbolos únicos (pós-COMDAT-folding), arquivo EMBEDDED sem engine:
**código próprio 473.5 KB** vs **STL/runtime 96 KB** (`string/vector` 37.9,
`_Rb_tree` 17.0, `std::function` 2.5, outros 38.6). Ou seja: depois do U-S1 não
sobra bloat de include a remover — o tamanho é algoritmo da casa. A duplicação
que resta é a de arquivo (§ acima): ~500 KB de cópias COMDAT por TU
(`string/vector` 1 832 cópias, `_Rb_tree` 513), que o link descarta.

## §U — Camada de relatório: frontend forma as mensagens (2026-12-10)

Decisão do dono: o core produz DADOS, quem emite texto para o usuário é o
frontend (no ESP32, um renderizador próprio; no host, iostream). Medição antes de
 mexer (`tools/text_cost.py`, .text único pós-link):

| Família | .text | % |
|---|---:|---:|
| Algoritmo | 551.7 KB | 96.9% |
| Contrato de valor (`print_into_impl`, `num_key`, `sort_key`/`skey`) | 9.1 KB | 1.6% |
| **Diagnóstico humano** (`explain` 1.8K, `to_string(NumValue)` 1.3K, `render_trace` 1.2K, `describe` 0.5K, `stop_note`, `to_string(Enum)`×12) | 8.4 KB | 1.5% |

Leitura honesta: mover formatação para fora NÃO é alavanca de flash (≈8 KB); é
donatário de código + CPU + portabilidade. O que ficou feito:

### S1 — diagnóstico só quando alguém lê (feito)

* `elementary_tier` coletava `rules_a/rules_b/rules_diff` sempre; agora coleta
  conforme `evidence_mode`.
* `context_rules_pass`: `log_rule` recebe builder (13 sítios) — o texto nasce
  dentro do `if (rule_log)`.
* `ProofRecorder::record` passou a receber `std::string_view` (nota literal não
  aloca mais uma `std::string` por chamada com recording desligado) e ganhou
  `record_built(kind, decisive, build, exprs)` para as notas COMPOSTAS, que são as
  caras (imprimem subárvores).

Medição (tools/ram_probe.cpp, build pool, 4000×6 consultas, evidence off):
mediana 2673 ms → 2621 ms em 5 execuções por estado (**−2%; os intervalos se
sobrepõem**, portanto número modesto de host — o ganho estrutural é que a
formatação deixa de EXECUTAR, visível no código, não no cronômetro).

### BUG que isso revelou (registrado — foi eu que introduzi)

O gate original usava `rec.enabled()`, mas o recorder fica DESLIGADO em
`EvidenceMode::Summary` (default) enquanto o **certificado continua sendo
produzido** — e `Certificate::rewrite_log` é alimentado por aqueles logs. Resultado:
`rewrite_log` vazia no modo default; o teste TAM-21 indexa `[0]` e, em Release,
vira UB/segfault silencioso.

Cadeia de diagnóstico (mantida aqui porque é o método que funcionou):
1. ctest verde era FALSO positivo: binários stale após A/B com `git stash`.
   **Regra nova para a casa: validar com rebuild limpo, não incremental.**
2. ASan (MSVC `/fsanitize=address`, preset novo via generator VS) reportou ZERO
   erros de memória — ou seja, não era corrupção.
3. Build **Debug** (assertions vivas do `std::vector`) deu o assert exato:
   `operator[]` com `__n >= size()` em `vector<std::string>`.
4. `gdb -batch -ex run -ex bt` apontou a linha: `tests/equality_adversarial_ct_tests.cpp:236`.
Correção: o gate passou a ser `evidence_mode != Off` (sem trace E sem certificado),
com comentário explicando por que `rec.enabled()` estava errado. Validação: Debug
391/0 e 2018/0, Release 3/3, ASan sem erro.

Efeito colateral útil encontrado no caminho: `systems_search.hpp` usava
`std::back_inserter` sem `<iterator>` — GCC puxa de graça, **MSVC não compilava**.
Include adicionado.

### S2 — camada de relatório separada e opcional (feito)

`src/report/report_equality.cpp` (explain, render_trace, `to_string` dos enums que
só o frontend usa: TraceStepKind/CertStepKind/VerifyStatus/EvidenceMode) e
`src/report/report_systems.cpp` (Box::print e SystemResult::print_summary, que eram
INLINE no header — cada TU tinha cópia própria; agora out-of-line). Opção
`ALGEBRA_WITH_REPORT` (default ON) exclui as TUs e define `ALGEBRA_NO_REPORT`, sob o
qual os headers caem em stubs vazios — nada falha ao linkar.

Medido (GCC, `-ffunction-sections`, sem integração/engine):
configuração Release-ish: 3 506 504 → 3 457 132 B (.text) = **−48 KB de arquivo**;
EMBEDDED (-Os real): −8.6 KB. No EXECUTIVO a diferença é ZERO para quem não chama
as funções (gc-sections já as descarta) — a opção ajuda quem distribui a lib inteira
ou desliga gc-sections; registrando isso para não superestimar o ganho.

Nota de configuração: com `REPORT=OFF` o ctest NÃO é registrado (a suíte asserta
texto de relatório) — mesma regra de `ALGEBRA_WITH_INTEGRATION`, com mensagem de
status explicitando.

### O que NÃO está aqui (é S3, decisão de API)

Os campos que são DADOS com texto embutido continuam no core:
`EqualityResult::diagnostic`, `Explanation::left_domain/right_domain/summary`
(preenchidos com `DomainInfo::describe()`), `ResourceBudget::stop_note()`,
`SolveResult::roots/method`, `FactorResult::method`, `blocked_detail`. Tirá-los
do core significa trocar o contrato público por eventos estruturados
(enum+operandos) e migrar testes/docs — escopo maior, pedido explícito.

## §V — Estado final do core (2026-12-10, medido do zero após S1/S2)

Comandos: `cmake -DALGEBRA_EMBEDDED=ON -DALGEBRA_WITH_INTEGRATION=OFF
-DALGEBRA_WITH_INTEGRATION_ENGINE=OFF [-DALGEBRA_WITH_REPORT=OFF]` + `make algebra` +
`size -t libalgebra.a`; executivo com `tools/size_probe.cpp` + `tools/link_map.py`;
arquivo por módulo com `tools/size_report.py`.

| Configuração | .text do arquivo | antes desta rodada | Δ |
|---|---:|---:|---:|
| EMBEDDED, sem integração/engine, **report ON** | **1 187 912 B** (1 160 KB) | 1 175 532 | **+1.1%** |
| EMBEDDED, idem, **report OFF** (`ALGEBRA_WITH_REPORT=OFF`) | **1 179 316 B** (1 152 KB) | 1 175 532 | +0.3% |
| Release host (exceções ligadas, não é o alvo) | 3 502 164 B | — | — |

Executivo do consumidor mínimo (sem iostream, gc-sections, host proxy):

| Programa | antes | depois | Δ |
|---|---:|---:|---:|
| `parse`+`simplify` apenas | 1 472 708 B | **732 352 B** | **−50%** |
| + `equals`/`factor`/`derivative` (size_probe) | 2 457 524 B | **1 721 212 B** | **−30%** |
| runtime externo linkado | 672 KB | **171.7 KB** (locale/sstream: ZERO) | −74% |

O +1.1% do arquivo é o preço do próprio backend de texto (Sink + format_real) no
 lugar das chamadas de stream: trocou-se ~12 KB de objeto por ~740 KB de link. É a
troca correta e está registrada como tal para ninguém "reverter por achar estranho".

### Onde estão os bytes hoje (EMBEDDED core, report ON, por módulo)

manipulation 137.1 KB · elementary 134.6 · simplify 120.9 · solve 95.4 · polynomial
86.7 · equality 79.6 · rules 63.3 · systems 60.8 · expr 60.2 · eliminate 54.7 · trig
28.8 · domain 28.6 · matching 27.4 · rewrite 26.8 · derivative 25.2 · parser 24.9 ·
rational 20.0 · funclib 18.4 · condition 12.6 · proof 12.4 · formal 12.1 · canonicalize
11.8 · **report 8.4** · numeric 5.2. Não há dominador: o corte estrutural continua
sendo OPÇÃO DE MÓDULO (engine 150 K fora daqui, integrate legado à parte), não um
alvo único — leitura já registrada na §"Estudo obj × linhas".

No executivo linkado (-O3 host), a atribuição por módulo do map fica: equality 239.7 KB,
simplify 222.3, elementary 205.4, polynomial 194.3, expr 87.8, manipulation 82.1, rules
73.8 — biblioteca = 88.9% do .text linkado; externos 171.7 KB dos quais 50 KB é
`cp-demangle.o` (vim com exceções ligadas; some no `-fno-exceptions` do alvo).
