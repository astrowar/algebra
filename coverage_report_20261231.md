# Relatório de Cobertura — 2026-12-31

- **HEAD medido:** `2761a8202922ff56c95b7b8414517ff4e3aeaa93`
  (`docs(book): corrige revisao do Ch. 2 ...`, 2026-12-31 14:12 -03:00)
- **Baseline de comparação:** `CODE_COVERAGE_BASELINE.md`, HEAD `32b52bad`
  (2026-12-25), medição *lib-only* com `gcovr` — ver §6 sobre
  comparabilidade (escopo e ferramenta diferentes).
- **Build de cobertura:** `build-cov-20261231/` (único diretório de build
  criado; **não apagado**). O `build/` canônico foi usado apenas em leitura
  (`ctest -N` para confirmar o número de testes); nenhum código-fonte foi
  editado e nada foi deletado fora de `build-cov-20261231/`.
- **Ferramentas verificadas:** `gcc`/`g++` 11.4.0 (via `/usr/bin/cc` e
  `/usr/bin/c++`), `gcov` 11.4.0, `lcov`/`genhtml` 1.14, `gcovr` 5.0
  (disponível, não necessário), `cmake` 3.30.2, `ninja` 1.11.1,
  `nproc = 1`.

## Resumo executivo

| Métrica | Resultado |
|---|---|
| Build | 363/363 alvos, `BUILD_EXIT:0` |
| `ctest` | **535/535 passaram, 0 falhas** (181,81 s, `-j1`) |
| `src/` — linhas | **84,84%** (53.904 / 63.534) |
| `src/` — branches | **68,12%** (49.091 / 72.061) |
| `src/` — funções | 93,83% (4.559 / 4.859) |
| `src/*.cpp` apenas | 84,88% linhas (53.323 / 62.818); 68,10% branches |
| Arquivos `src/` a 0% | 2 de 166 com registros DA (os demais 37 em disco sem DA — §5) |
| Arquivos `src/` < 30% | 2; < 50% | 3 |
| Pior módulo | `src/localize/` — 50,54% linhas (35,78% branches) |
| Melhor módulo | `src/numeric/` — 90,12% linhas |

Delta vs. baseline `32b52bad` (lib-only): `src/` **+3,64 p.p. de linhas**
(81,2% → 84,84%) e **+5,12 p.p. de branches** (63,0% → 68,12%).
O delta é **indicativo, não like-for-like**: esta medição inclui a UI e o
corpus do REPL (535 testes, contra 41 no baseline lib-only) e usa
`lcov`+mesclagem por caminho em vez de `gcovr` — o denominador de linhas
de `src/` quase dobra (35.336 → 63.534). Detalhes em §6.

## 1. Método reproduzível

Todos os comandos foram executados a partir de `/home/astro/dev/algebra`.
Ajustes em relação ao roteiro original estão marcados com **⚠ AJUSTE**.

### 1.1 Configuração (sem conflito)

```bash
cmake -S . -B build-cov-20261231 -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS='--coverage -O0' \
  -DCMAKE_EXE_LINKER_FLAGS='--coverage' \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DSYMMATH_BUILD_UI=ON
```

Saída: `Configuring done` / `Generating done`, sem erro. O cache confirma
`CMAKE_CXX_COMPILER=/usr/bin/c++`, `CMAKE_CXX_FLAGS=--coverage -O0`,
`CMAKE_BUILD_TYPE=Debug`, `SYMMATH_BUILD_UI/TESTS/EXAMPLES=ON`.
Aviso pré-existente do CMake (também no build canônico): “Testes fora do
build: `tests/algebra_simplify_rational_test.cpp`,
`tests/algebra_trig_identities_test.cpp`”. `ctest -N` lista **535 testes**,
o mesmo total do `build/` canônico. Não houve conflito de flags, portanto
nenhuma flag foi removida.

### 1.2 Compilação e testes (`.gcda` limpos)

```bash
find build-cov-20261231 -name '*.gcda' -delete   # 0 antes e 0 depois (pré-ctest)
cmake --build build-cov-20261231 -j$(nproc)       # 363/363, BUILD_EXIT:0 (~8 min, -j1)
ctest --test-dir build-cov-20261231 -j$(nproc) --output-on-failure
```

**⚠ AJUSTE — `--timeout`:** `cmake --build --timeout` não existe no
CMake 3.30.2 (“Unknown argument --timeout”, exit 1 na primeira tentativa).
A flag foi omitida e a build foi executada em background com log em
`build-cov-20261231/build.log` (o `ctest` não recebeu `--timeout` por
teste; a duração total foi de 181,81 s). Nenhum outro diretório de build
foi criado.

**⚠ AJUSTE — build em background:** com `nproc=1`, a compilação levou
≈ 8 minutos; foi lançada via `nohup ... &` com logs
`build-cov-20261231/build.log` e `build-cov-20261231/ctest.log`, e
verificada por polling. O `find ... -name '*.gcda' -delete` foi repetido
imediatamente antes do `ctest` (0 arquivos); após o `ctest`, havia
**274 arquivos `.gcda`**.

### 1.3 Captura e HTML

```bash
lcov --capture --directory build-cov-20261231 --base-directory . \
     --rc lcov_branch_coverage=1 -o build-cov-20261231/coverage.info
genhtml --output-directory build-cov-20261231/coverage-html \
        build-cov-20261231/coverage.info
```

**⚠ AJUSTE — branches no `lcov` 1.14:** a primeira captura, sem `--rc`,
produziu `coverage.info` **sem nenhum `BRDA`** (`lcov --summary`:
“branches...: no data found”), porque o `lcov_branch_coverage` vem
desligado por padrão no `/etc/lcovrc`. A tentativa com
`--rc branch_coverage=1` também não surtiu efeito (nome errado).
`--rc lcov_branch_coverage=1` gerou **198.622 registros `BRDA`**
(captura refeita sobre os mesmos `.gcda`, sem zerá-los). Aviso
residual: o `.info` final contém `BRDA`, mas **nenhum agregado
`BRF`/`BRH`** — por isso `lcov --summary` continua reportando
“no data found” para branches e os percentuais de branch deste relatório
são calculados diretamente dos `BRDA` pelo parser da §1.4.

**⚠ AJUSTE — `genhtml`:** `genhtml --base-directory` é opção desconhecida;
o comando final usa apenas `--output-directory`. O `genhtml` rodou sem
erro: 421 entradas, 1.372 arquivos HTML, 62 MB em
`build-cov-20261231/coverage-html/` (índice:
`build-cov-20261231/coverage-html/index.html`). Como o `.info` não tem
`BRF`/`BRH`, o HTML mostra linhas/funções; a visão de branches do
`genhtml` não está disponível — usar as tabelas de branch abaixo.

**Fallback `gcovr`/`gcov` por arquivo: não necessário** — o `lcov`
capturou com sucesso (exit 0, `Finished .info-file creation`).

### 1.4 Análise (parser próprio, dentro do build de cobertura)

O `lcov` 1.14 emite **um registro `SF` por `.gcda`/TU** para headers
incluídos em vários TUs: 8.656 registros `SF` no total, mas só
**451 arquivos únicos**; em `src/`, 420 registros para **166 caminhos
únicos** (`src/internal/ast_args.hpp` aparece 89 vezes, sempre com as
mesmas 7 linhas). Somar os registros crus **duplica o denominador**
(o primeiro parser, sem mesclar, dava `internal` = 59,83% e `src/` =
81,13% — descartado).

O parser final, `build-cov-20261231/analyze_coverage.py`, mescla por
caminho: `DA` somado por número de linha (coberta se soma > 0);
`BRDA` somado por `(linha, bloco, branch)` (coberta se algum `taken > 0`;
`-` ignorado); `FNDA` somada por nome de função. Saídas:
`build-cov-20261231/coverage_summary.json` e
`build-cov-20261231/coverage_analysis.txt`. Números de `genhtml` (89,3%
de linhas sobre **todos** os arquivos, incluindo headers do sistema) não
são usados como headline.

## 2. Testes

```
100% tests passed, 0 tests failed out of 535
Total Test time (real) = 181.81 sec
Label Time Summary: functional = 9.89 sec*proc (39 testes)
                    stress     = 113.03 sec*proc (13 testes)
```

- **Falhas pré-existentes vs. induzidas por cobertura: nenhuma das
  duas.** Não houve falha alguma, portanto não há como atribuir falha à
  instrumentação.
- O baseline registrava 41/41 no *lib-only* e 11 goldens pré-existentes
  falhando no *adapter* do REPL (HEAD `32b52bad`); aqui o escopo é
  diferente (lib + UI + corpus do REPL num único `ctest`, 535 testes) e
  todos passaram em Debug/`-O0`/`--coverage`. Isso é evidência de
  paridade neste escopo, não prova geral de equivalência Release ↔
  cobertura (ver §7).

## 3. Cobertura total

Números **mesclados** (parser da §1.4). “Todos” inclui headers do
sistema (`/usr/include/...`), por isso não é a métrica de interesse.

| Escopo | Arquivos únicos | Linhas | Branches | Funções |
|---|---:|---:|---:|---:|
| **todos** | 451 | 89,26% (95.891/107.423) | 64,64% (84.954/131.417) | 85,47% (36.228/42.385) |
| **`src/`** | **166** | **84,84% (53.904/63.534)** | **68,12% (49.091/72.061)** | **93,83% (4.559/4.859)** |
| `src/*.cpp` | 132 | 84,88% (53.323/62.818) | 68,10% (48.669/71.470) | 95,08% (4.251/4.471) |
| `src/*.hpp` (com DA) | 34 | 81,15% (581/716) | 71,40% (422/591) | 79,38% (308/388) |
| `include/` | 82 | 98,43% (377/383) † | 74,50% (222/298) | 98,67% (296/300) |
| `ui/` | 12 | 87,94% (6.290/7.153) | 64,01% (5.454/8.521) | 96,78% (361/373) |
| `tests/` | 116 | 99,45% (30.360/30.527) | 59,58% (28.942/48.577) | 99,50% (2.773/2.787) |
| `examples/` | 9 | 99,64% (1.114/1.118) | 76,79% (450/586) | 99,29% (140/141) |

† O denominador mesclado de `include/` (383 linhas) é muito menor que o
do baseline (35.556): só contam linhas que aparecem em registros `DA`
de alguma TU (o header principal `expression.hpp` é compilado via PCH).
**Não comparável** ao baseline — não use 98,43% como “melhora”.

## 4. Cobertura por módulo (`src/`)

| Módulo | Arquivos | Linhas | Branches | Baseline lib-only (linhas, `32b52bad`) | Δ linhas |
|---|---:|---:|---:|---:|---:|
| `src/core/` | 30 | 89,29% (5.522/6.184) | 75,64% (5.054/6.682) | 93,9% (2.352/2.505) | **−4,61 p.p.** |
| `src/algebra/` | 18 | 85,84% (6.761/7.876) | 70,68% (6.198/8.769) | 87,4% (4.429/5.066) | −1,56 p.p. |
| `src/calculus/` | 25 | 86,92% (15.942/18.341) | 69,82% (16.494/23.624) | 84,7% (7.886/9.312) | +2,22 p.p. |
| `src/solver/` | 16 | 84,20% (9.038/10.734) | 64,91% (7.824/12.054) | 72,1% (5.135/7.124) | **+12,10 p.p.** |
| `src/linalg/` | 7 | 72,55% (2.067/2.849) | 56,53% (1.438/2.544) | 54,5% (1.321/2.426) | **+18,05 p.p.** |
| `src/numeric/` | 10 | 90,12% (5.428/6.023) | 67,18% (3.905/5.813) | 89,6% (3.180/3.548) | +0,52 p.p. |
| `src/inequalities/` | 4 | 85,70% (2.037/2.377) | 66,61% (1.919/2.881) | 78,4% (1.018/1.299) | +7,30 p.p. |
| `src/engine/` | 9 | 79,98% (1.334/1.668) | 66,94% (826/1.234) | 65,7% (855/1.302) | **+14,28 p.p.** |
| `src/internal/` | 46 | 87,68% (4.706/5.367) | 72,73% (4.736/6.512) | 91,2% (2.512/2.754) | −3,52 p.p. |
| `src/localize/` | 1 | 50,54% (1.069/2.115) | 35,78% (697/1.948) | *não listado no baseline* | — |
| **`src/` total** | **166** | **84,84%** | **68,12%** | **81,2% linhas / 63,0% branches** | **+3,64 / +5,12 p.p.** |

Observações: os dois únicos módulos abaixo de 80% de linhas são
`localize` (um único arquivo, `names.cpp`, com denominador grande de
nomes/tabelas) e `linalg`. `core` e `internal` caem em relação ao
baseline *lib-only* mesmo com escopo maior — denominadores e ferramenta
diferentes (§6), e o baseline *lib-only* usava só `gcovr` sobre `.cpp`
principalmente. `solver`, `linalg` e `engine` sobem muito: no baseline
o corpus do REPL não exercia esses caminhos (ex.: `engine/rules.cpp`
0,0% via REPL no baseline), e aqui o `ctest` de 535 inclui REPL+UI.

## 5. Piores arquivos

### 5.1 Piores 15 por linhas (`src/`, mesclado)

| # | Linhas | Branches | Arquivo |
|---:|---:|---:|---|
| 1 | 0,00% (0/6) | — (0/0) | `src/core/trap.cpp` |
| 2 | 0,00% (0/2) | — (0/0) | `src/internal/unreachable.hpp` |
| 3 | 31,75% (20/63) | 32,76% (19/58) | `src/internal/positivity.hpp` |
| 4 | 50,54% (1.069/2.115) | 35,78% (697/1.948) | `src/localize/names.cpp` |
| 5 | 52,90% (164/310) | 39,17% (94/240) | `src/linalg/linear_programming.cpp` |
| 6 | 53,33% (8/15) | 66,67% (4/6) | `src/core/symbol.cpp` |
| 7 | 55,14% (397/720) | 35,55% (251/706) | `src/linalg/eigen.cpp` |
| 8 | 60,23% (53/88) | 50,00% (29/58) | `src/internal/free_symbols.hpp` |
| 9 | 64,84% (59/91) | 44,23% (23/52) | `src/core/head.cpp` |
| 10 | 66,32% (63/95) | 48,04% (49/102) | `src/internal/walk.cpp` |
| 11 | 67,15% (186/277) | 64,15% (136/212) | `src/algebra/rational_reduce.cpp` |
| 12 | 67,18% (174/259) | 56,97% (139/244) | `src/internal/rat_z.cpp` |
| 13 | 68,26% (570/835) | 56,42% (699/1.239) | `src/algebra/arith_fold.cpp` |
| 14 | 73,17% (120/164) | 52,35% (89/170) | `src/engine/term_apply.cpp` |
| 15 | 73,21% (82/112) | 48,19% (40/83) | `src/internal/binders.hpp` |

### 5.2 Piores por branches (≥ 20 branches, mesclado)

`positivity.hpp` 32,76% · `eigen.cpp` 35,55% · `localize/names.cpp`
35,78% · `linear_programming.cpp` 39,17% · `head.cpp` 44,23% ·
`walk.cpp` 48,04% · `binders.hpp` 48,19% · `free_symbols.hpp` 50,00% ·
`transformations.cpp` 51,22% · `term_apply.cpp` 52,35%.

### 5.3 Arquivos a 0% e < 30%

Só há **2 arquivos** a 0% e os mesmos 2 abaixo de 30%:
`src/core/trap.cpp` (0/6 — `reject()` nunca é chamado no `ctest`,
porque ele chama `std::abort()`; é esperado que fique a 0%) e
`src/internal/unreachable.hpp` (0/2 — caminho `__builtin_unreachable`).
Abaixo de 50% há apenas mais um: `src/internal/positivity.hpp`
(31,75%). Contraste com o baseline, cujos piores *lib-only* eram
`linalg/eigen.cpp` 16,9%, `engine/rules.cpp` 41,3% e
`linalg/linear_programming.cpp` 46,5% — todos subiram (ver §6.2).

### 5.4 Arquivos sem registros `DA` no `.info` (37 de 203 em disco)

Estes **não entram** nos percentuais nem na lista de 0%: o `lcov` não
emitiu `SF`/`DA` para eles (TU vazia/guarded ou header só de
declarações, sem template instanciado). Incluem, por exemplo,
`src/internal/trace.cpp` e `src/internal/trace.hpp` (código todo
atrás de `SYMMATH_TRACE`, desligado), `src/internal/embedded_eh_shim.cpp`,
`src/core/proof_origin.cpp` (corpo vazio) e 33 headers `*_detail.hpp` /
`*_rules.hpp` etc. Lista completa em
`build-cov-20261231/coverage_summary.json`
(`src_files_no_da_records`).

## 6. Delta vs. baseline

### 6.1 Totais e módulos

| Escopo | Baseline `32b52bad` (lib-only, `gcovr`) | Agora `2761a820` (`lcov`, lib+UI+REPL) | Δ |
|---|---|---|---|
| `src/` linhas | 81,2% (28.688/35.336) | 84,84% (53.904/63.534) | +3,64 p.p. |
| `src/` branches | 63,0% (24.110/38.282) | 68,12% (49.091/72.061) | +5,12 p.p. |
| `src/` + `include/` linhas | 81,3% (28.900/35.556) | 84,92% (54.281/63.917) † | — |

† Calculado a partir dos totais mesclados acima; denominadores e
ferramenta diferentes — não é delta estrito.

A re-medição de 2026-12-27 (`build-asan-cov`, HEAD `7a71daf4`, `gcovr`
5.0, `src/` 59,8% — 33.824/56.597) também **não** é comparável:
o próprio baseline adverte que o denominador inclui todos os alvos e
headers instanciados por TU no JSON do `gcovr` 5.0. O que é comparável
nesse registro é o método (build isolado, `.gcda` limpos, `ctest`
completo), que foi seguido aqui.

### 6.2 Arquivos que mais se moveram vs. piores do baseline

| Arquivo | Baseline lib-only | Agora | Δ linhas |
|---|---:|---:|---:|
| `src/linalg/eigen.cpp` | 16,9% (95/561) | 55,14% (397/720) | +38,24 p.p. |
| `src/engine/rules.cpp` | 41,3% | 74,36% (261/351) | +33,06 p.p. |
| `src/solver/solve.cpp` | 51,1% | 75,66% (1.147/1.516) | +24,56 p.p. |
| `src/engine/term_apply.cpp` | 51,6% | 73,17% (120/164) | +21,57 p.p. |
| `src/solver/cardano_detail.cpp` | 60,2% | 98,01% (492/502) | +37,81 p.p. |
| `src/solver/ode_special.cpp` | 61,3% | 89,67% (1.181/1.317) | +28,37 p.p. |
| `src/linalg/solve.cpp` | 63,4% | 81,84% (811/991) | +18,44 p.p. |
| `src/linalg/linear_programming.cpp` | 46,5% | 52,90% (164/310) | +6,40 p.p. |
| `src/internal/walk.cpp` | 51,3% | 66,32% (63/95) | +15,02 p.p. |
| `src/inequalities/analysis.cpp` | 69,1% | 85,70% (1.151/1.343) | +16,60 p.p. |
| `src/calculus/differentiate.cpp` | 69,8% | 77,31% (201/260) | +7,51 p.p. |
| `src/linalg/matrix.cpp` | 70,0% | 84,26% (273/324) | +14,26 p.p. |

Atribua com cautela: parte é cobertura real nova (corpus de 535 testes
inclui os caminhos que o *lib-only* de 41 testes não exercia), parte é
efeito de denominador/ferramenta e de crescimento do código entre
`32b52bad` e `2761a820`.

## 7. Limitações

- **Build de cobertura ≠ Release.** Debug + `-O0` + `--coverage`:
  tempos, orçamentos de recursão e PCH podem diferir do `build/`
  canônico (Release). Os 535/535 passando indicam paridade neste
  escopo, não prova geral. O `build/` canônico **não foi executado**
  nesta rodada (somente leitura).
- **`.gcda` limpos.** Todos os `.gcda` foram apagados antes do
  `ctest`; sem isso, contadores de builds anteriores inflamariam os
  percentuais. A captura foi refeita duas vezes sobre os mesmos
  `.gcda` (a segunda com `lcov_branch_coverage=1`); nenhum reset
  (`lcov -z`) foi feito entre elas.
- **Mesclagem de `SF` é necessária e documentada** (§1.4). Qualquer
  reanálise do `coverage.info` que some registros crus sem mesclar
  reproduzirá denominadores inflados (ex.: `internal` 59,83% em vez de
  87,68%). O `genhtml` já deduplica ao gerar o HTML (421 entradas), mas
  as tabelas deste relatório vêm do parser mesclado.
- **Branches sem `BRF`/`BRH`.** O `lcov` 1.14 gerou apenas `BRDA`;
  `lcov --summary` e a visão de branches do `genhtml` não têm dados.
  Branches aqui são contados a partir de `BRDA` (hit se `taken > 0`),
  incluindo branches de headers unidos de várias TUs.
- **Headers só de declaração / TUs guardados não aparecem** (37
  arquivos, §5.4). Cobertura de header subestimada nesses casos não
  significa código morto: pode ser declaração, guard de build
  (`SYMMATH_TRACE` off) ou template nunca instanciado pelo `ctest`.
- **Cobertura ≠ correção.** Linha executada não é linha testada
  assertivamente; drivers extras fora do `ctest` (ex.: os 490 casos de
  `tools/repl_coverage_test.py` citados no baseline) não foram rodados.
- **`nproc=1`:** tempos (build ≈ 8 min, `ctest` 181,81 s) não são
  representativos de máquinas com mais núcleos; a build de cobertura
  não foi otimizada para velocidade.
- O relatório de cobertura não prova ausência de código morto nem
  alcançabilidade (para isso o baseline remetia a
  `UNCOVERED_CODE_INVENTORY.md` / `REACHABILITY_ANALYSIS.md`).

## 8. Artefatos preservados

| Artefato | Caminho |
|---|---|
| Build de cobertura (não apagado) | `build-cov-20261231/` |
| Log de configure/build | `build-cov-20261231/build.log`, `build_exit.txt` |
| Log do `ctest` | `build-cov-20261231/ctest.log`, `ctest_exit.txt` |
| Tracefile final (com branches) | `build-cov-20261231/coverage.info` (29 MB) |
| Logs `lcov` | `build-cov-20261231/lcov_capture.log`, `lcov_capture_branch.log`, `lcov_capture_branch2.log` |
| HTML | `build-cov-20261231/coverage-html/index.html` |
| Parser + resultados | `build-cov-20261231/analyze_coverage.py`, `coverage_summary.json`, `coverage_analysis.txt` |
| Este relatório | `coverage_report_20261231.md` |

Nenhum código-fonte foi editado. O único arquivo criado fora de
`build-cov-20261231/` é este relatório.
