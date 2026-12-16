# Desempenho de build/testes nesta máquina (medições 2026-12-14)

> **Retired tooling (owner decision).** The whole `tools/` tree (shell/awk/python gates, probes,
> manifests, baselines) and the historical audit records under `docs/audit/**` were deleted. Build
> tooling is CMake-only now and there is no Python in this project. Citations below to those paths
> are HISTORICAL records whose files no longer exist; recover them with `git show <commit>:<path>`.
> The ctest targets that ran them (`api_docs_inventory`, `trace_gate`, `api_surface_signatures`,
> `static_analysis_baseline`, `api_symbol_coverage`, `api_public_markers`, `text_boundary`,
> `module_budget`, `function_length`, `sanitize_wsl`) no longer exist.


Auditoria pedida pelo usuário ("a compilação e os testes estão demorando"). Todas as linhas abaixo
são **medições desta sessão**, não estimativas: build-dirs limpos (`rm -rf` antes), MinGW Makefiles,
GCC 16.2.0 UCRT, cmake 4.3.3, ccache 4.14.2, **20 núcleos lógicos**. Configuração-base usada nas
comparações: `-G "MinGW Makefiles" -DSYMMATH_ALLOW_EXCEPTIONS=ON -DCMAKE_BUILD_TYPE=Debug`,
`cmake --build <dir> -j20`, `ctest --test-dir <dir> -j20`. Suíte = 48 alvos ctest, ~113 TUs.

## Antes (baseline, opções novas OFF)

| Métrica | Valor medido |
|---|---|
| configure + build completo (dir novo, -j20) | **36 s** (re-corrida posterior: 39 s) |
| suíte inteira `ctest -j20` | **67 s** (real total 66,46 s), 48/48 verdes |
| `module_algebra_expand_factor` (binário só, serial) | **59,0 s** |
| `module_numeric_solver` (binário só, serial) | **30,7 s** |
| `module_cross_domain` (binário só, serial) | **14,2 s** |
| os mesmos três sob contenção no `-j20` da suíte | 65,1 s / 37,2 s / 20,1 s |

Diagnóstico que orientou as escolhas: `tests/modules/algebra_expand_factor_test.cpp` tem apenas
354 linhas — o custo NÃO é volume de código de teste, é o trabalho simbólico executado contra a
biblioteca compilada em `-O0` (Debug). Três alvos monolíticos dominavam a suíte; paralelizar sozinho
não derruba o teto.

## Alavanca 1 — `SYMMATH_DEV_OPT=ON` (ADOTADA): `-O2` SÓ nos TUs da lib

`option(SYMMATH_DEV_OPT)` aplica `target_compile_options(symmath PRIVATE -O2)`; TU de teste/examples
continuam nas flags do build-type; o caminho embarcado (`SYMMATH_EMBEDDED_PROFILE`) ignora a opção e
mantém o perfil HY-03 intocado. Semântica do produto inalterada.

| Métrica | Antes | Depois (`-DSYMMATH_DEV_OPT=ON`) | Δ |
|---|---|---|---|
| suíte inteira `ctest -j20` | 67 s | **37,5 s** | −44% |
| `module_algebra_expand_factor` (sob −j20) | 65,1 s | **36,1 s** | −45% |
| `module_numeric_solver` (sob −j20) | 37,2 s | **7,0 s** | −81% |
| `module_cross_domain` (sob −j20) | 20,1 s | **5,5 s** | −73% |
| configure + build completo (dir novo) | 36 s | 41 s | +5 s (custo de compilar otimizado) |
| suite verde | 48/48 | **48/48** | sem regressão numérica/UB observada |

Custo lateral aceito: +5 s no build, binários de teste maiores (lib com código otimizado embutida).

## Alavanca 2 — `CHECK_JOBS` derivado da máquina (ADOTADA)

Antes `set(CHECK_JOBS 6 ...)` fixo. Agora: padrão = núcleos lógicos (`NUMBER_OF_LOGICAL_CORES`),
piso 4, override no cache resistindo a reconfigure. Isolamento medido com os MESMOS binários:

| Suíte | `-j6` (convenção antiga) | `-j20` (padrão novo) |
|---|---|---|
| baseline `-O0` | 74,1 s | **67,4 s** (−9%) |
| com DEV_OPT | 41,8 s | **39,4 s** (−6%) |

Confirma o diagnóstico: paralelizar sozinho dá pouco porque três alvos monolíticos ditam o teto;
combinado com DEV_OPT o efeito real vem da otimização da lib. Evidência de estabilidade: corridas
completas `ctest -j20` consecutivas sem falha por ordem/recursos nos binários válidos (48/48 nas
validações verdes); nenhum `RUN_SERIAL` foi necessário até o momento — se aparecer flakiness,
adicionar `set_tests_properties(<alvo> PROPERTIES RUN_SERIAL TRUE)` ao alvo específico (alvos net_*
leem `tests/data/*.jsonl` só-leitura, sem estado compartilhado).

## Alavanca 3 — `SYMMATH_CCACHE=ON` (ADOTADA, com setup único de máquina)

Motivo: cada agente cria um build-dir novo e recompila os mesmos TUs do zero. Descoberta central
(medida): **o padrão do ccache mete o nome do build-dir na chave** (`hash_dir=true`) — dois dirs novos
com fonte idêntica ficaram com **0/73 hits e 37–44 s**; após `bash tools/setup_ccache.sh`
(`base_dir=<repo>` + `hash_dir=false` na config do usuário):

| Métrica (lib-only, dir NOVO, fontes idênticas) | Padrão ccache | Após setup_ccache.sh |
|---|---|---|
| hits / miss | 0/73 | **73/73 (100%)** |
| wall-time build da lib | 37–44 s | **9 s** |

Par anterior medido também em build completo: 47 s → 16 s (111/112 direct hits). Corrida final de
validação (113 TUs, árvore com edições ao vivo de outro agente): 67/113 hits — os misses são
justamente os TUs cujos fontes estavam sendo editados naquele instante.

Segurança do reuso cross-dir verificado: `src/` e `include/` **não usam `__FILE__`** (grep), logo
nenhum TU depende do caminho absoluto do build-dir. Caveats: (a) a config é global da máquina —
reverter com `bash tools/setup_ccache.sh --reverter`; (b) `max_size` padrão 5 GiB com evição LRU —
acompanhar com `ccache -s`; (c) builds incremental-distortos seguem proibidos para REPORTAR bytes
(regra HY-03).

Variantes TESTADAS e DESCARTADAS por evidência:
- **wrapper `.sh` com `--config-path` gerado pelo CMake**: descartado — o mingw32-make invocou o
  wrapper mas o `ccache.exe` recebeu os flags do gcc diretamente (`unknown option -- I`), build vermelho.
- **configs por diretório pai (`.ccache-dir-conf`)**: descartado — este binário do ccache (4.14.2
  WinLibs POSIX) não carregou o arquivo dos pais (`show-config` mostrou padrões, 0 hits cross-dir).

## Alavanca 4 — particionar os alvos monolíticos (**FEITA — INFRA-TEST-SPEED, 2026-12-16**)

`algebra_expand_factor` permanece o maior resíduo (~36–37 s mesmo com DEV_OPT; o runner inteiro da
suíte fica em ~37 s porque é este alvo que dita o tempo). Dividir
`tests/modules/algebra_expand_factor_test.cpp` em N executáveis permitiria ctest paralelizar dentro
do alvo e derrubar o teto para ~o maior pedaço. Execução adiada por decisão de coordenação (arquivos
`tests/**` sob a janela do `executor-todo-2`; particionamento move código de teste). Regras quando
alguém executar: mover SEM reescrever semântica, nenhum assert/tolerância/golden enfraquecido,
registrar no manifest/`check` os alvos novos, rodar `function_length.py --check` (divisão não pode
criar violação fora da baseline).

**Desfecho (INFRA-TEST-SPEED)**: os dois binários monolíticos (`symmath_contract_tests`,
`symmath_math_tests`) foram substituídos por ONZE executáveis por família/grupo, um por
família `SYM_MATH_REGISTER`, registrados sob os MESMES nomes ctest históricos (`math_<família>`,
`contract_<grupo>` — seletores `ctest -R <family>` inalterados; CTest Obligation atendida).
Medições e prova de contagem (6870 checks preservados, gate completo 31/31 verde nos dois
perfis): tmp/orch-integration/frag-infra-speed.md. O teto individual das suítes pesadas
(`math_solver`, `math_calculus`, `math_algebra`) permanece ditado pela computação das asserções —
o ganho medido está no laço interno: editar UM TU de teste recompila/relinca SOMENTE o executável
da módulo (ex.: engine ponta-a-ponta: edit→build→`ctest -R math_engine` = 3,3 s); builds completos inalterados
(37 s frios). Alvos `--target symmath_math_tests` / `symmath_contract_tests` deixaram de existir.

## Procedimento recomendado para agentes nestes build-dirs (esta máquina, 20 CPUs)

Uma única vez por máquina: `bash tools/setup_ccache.sh`.

```sh
cmake -S . -B tmp/build-<voce> -G "MinGW Makefiles" \
      -DCMAKE_BUILD_TYPE=Debug -DSYMMATH_ALLOW_EXCEPTIONS=ON \
      -DSYMMATH_DEV_OPT=ON -DSYMMATH_CCACHE=ON
cmake --build tmp/build-<voce> -j$(nproc)     # ~16 s com cache quente
ctest --test-dir tmp/build-<voce> -j$(nproc)  # suíte verde em ~37 s
```

Política de disco (dono do projeto, 2026-12-14): o repo não deve gerar >1 GB de dados — usar UM
build-dir de medição reutilizado por agente, `rm -rf` ao concluir, nada de matriz de variantes em
disco. Portões (gtest-like doc gates) continuam válidos: DEV_OPT/ccache não tocam `build-embed` nem
os portões de tamanho/perfil embarcado.
---

# Estado ATUAL (2026-12-15, pós-consolidação da suíte: 31 alvos)

As seções acima foram medidas na era dos **48 alvos ctest** e permanecem válidas como histórico
(especialmente as Alavancas 1–4 e o `setup_ccache.sh`). Esta seção mede o estado vigente e é a que
orienta o dia a dia. Ambiente idêntico: MinGW UCRT GCC 16.2.0, cmake/ctest 4.3.3, ninja 1.13.2,
ccache 4.14.2, **20 núcleos**.

## Onde estão os minutos (medição `--output-junit`, suíte = 31 alvos)

| Métrica | Valor medido |
|---|---|
| tempo SOMADO em série | **265,2 s** |
| wall-time com `ctest -j20` | **71 s** (ganho de paralelismo ~3,7×) |
| configure (dir novo) | **2 s** |
| build completo do zero (`MinGW Makefiles`, `-j20`) | **19 s** |
| rebuild incremental vazio | **1 s** |
| tocar UM `.cpp` → rebuild | **7 s** |
| tocar UM HEADER PÚBLICO → rebuild | **19–22 s** (recompila o projeto inteiro) |
| mesmo header público, Ninja + ccache quente | **7 s**; rebuild vazio **0 s** |

Conclusão medida: **o gargalo NÃO é compilar do zero** (19 s). São os testes — e, dentro deles, dois
alvos monolíticos:

| Alvo | Tempo | Fração |
|---|---:|---:|
| `math_solver` | 69,2 s | 26% |
| `math_algebra` | 65,3 s | 25% |
| `math_cross_domain` | 30,5 s | 12% |
| `trace_gate` | 18,5 s | 7% |
| `math_calculus` | 16,5 s | 6% |
| `api_tour` | 11,0 s | 4% |
| `module_budget` | 9,8 s | 4% |
| `demo_ode_adaptive` | 9,7 s | 4% |
| `api_surface_signatures` | 7,1 s | 3% |
| demais 22 alvos | 38,6 s | 15% |

`math_solver` + `math_algebra` sozinhos = metade do tempo. É a Alavanca 4 (particionar alvos
monolíticos) continua sendo a maior ganho remanescente; hoje ela se materializa nos agregados por
família `symmath_math_tests <familia>`, que rodam tudo em sequência dentro de um processo.

## Camadas de teste (regra vigente — ver `docs/mission_rules.md` §6)

| Camada | Quem roda | Seleção | Meta medida |
|---|---|---|---|
| Rápida | executor, a cada edição | `ctest -R "contract_core\|<familia>"` | segundos |
| Módulo+dependentes | executor, antes de entregar | `ctest -R "<familia>\|<vizinhos>"` | <30 s |
| Completa | ORQUESTRADOR, uma vez por integração, estado mesclado, perfil real | `ctest -jN` sem filtro | 71 s wall |
| Noturna | periódica na principal | HY-03 + sanitizers + cache frio eventual | fora do crítico |

Fora do caminho do executor por definição: `module_budget` (exige rebuild limpo HY-03) e
`trace_gate` (varredura `-fsyntax-only` dos TUs instrumentados nos dois estados do toggle).

## Consequência prática para cabeçalhos públicos

Uma edição aditiva num cabeçalho público recompila o projeto inteiro (19–22 s medido; 7 s com
ccache quente). Com várias frentes ativas, **agrupe mudanças de cabeçalho em lote** em vez de uma
por tarefa, e rode o regen HY-07 uma única vez no fim do lote (`regen_api_inventory` ANTES de
`gen_api_surface`). Isso vale mais que qualquer outra otimização neste repositório.
