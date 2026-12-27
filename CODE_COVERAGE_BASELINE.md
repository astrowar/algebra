# CODE_COVERAGE_BASELINE — Cobertura, alcançabilidade e código morto

Baseline: HEAD `32b52bad` (2026-12-25). Missão `cobertura.md` (Fase 1).
**Correção de método (2026-12-25):** os números desta versão substituem os
da primeira passada, que misturavam os `.gcda` de todos os builds (o
`gcovr` sem caminho de busca explícito varre a raiz inteira e soma os
contadores) e contavam linhas não-código como executáveis. A medição
abaixo é limpa e reproduzível; o método está registrado para que ninguém
precise redescobrir o erro.

## Configuração e infraestrutura

| Build | Flags | Papel |
|---|---|---|
| `build/` (`host-dev`) | Release, sem cobertura | Build canônico; 41/41 ctest |
| `build-cov` | `--coverage -O0` (Debug) | Cobertura das suítes da lib (41/41) |
| `ui/build-ui-cov` + `build-repl-cov` | `--coverage -O0` (adapter + lib instrumentados) | Cobertura dirigida pelo REPL (`ctest` do adapter, 383/394) |
| `ui/build-adapter` | Release | Referência de comportamento (383/394) |

Ferramentas: `gcovr` 5.0 (`--json`), `gcov`. Medição: apagar todos os
`.gcda` do build, reconstruir (`cmake --build <build> -j8`), rodar o
`ctest` completo do build e só então medir com
`gcovr --json -o out.json -r <pai> .` **dentro do diretório do build**
(caminho de busca = o próprio build; sem isso o `gcovr` soma os `.gcda`
de `build-cov`, `build-repl-cov` e `ui/build-ui-cov` no mesmo arquivo e
infla os percentuais). Linhas executáveis = linhas sem `gcovr/noncode`;
branch coberta = `count > 0`. `tools/cov_report.py` parseia o formato
antigo de `.gcov.json.gz` e não foi usado.

## Resultados medidos

- **Lib-only** (`build-cov`): **81,2% linhas (28.688/35.336), 63,0% branches
  (24.110/38.282)** em `src/`; 81,3% linhas (28.900/35.556) incluindo
  `include/`.
- **Via REPL, só `ctest`** (`ui/build-ui-cov` + `build-repl-cov`):
  `src/` **56,1% linhas (19.440/34.661), 43,5% branches**;
  `ui/` **84,7% linhas (9.568/11.292), 57,6% branches**;
  `src/`+`ui/` combinados **63,1% linhas (29.008/45.953), 47,0% branches**.
- **União lib ∪ REPL** (`src/`): **83,3% linhas (29.471/35.398)** — o REPL
  via `ctest` quase não adiciona linhas além das suítes da lib; a
  cobertura via REPL com drivers extras (490 casos de
  `tools/repl_coverage_test.py` + mutação) é outra medição, registrada em
  `docs/repl_coverage.md` (não reproduzível com o método acima — ver a nota
  de correção lá).
- Os 11 testes que falham no `ctest` do adapter são exatamente os 11
  goldens pré-existentes do build otimizado (mesmo conjunto, confirmado em
  `ui/README.md` "Estado medido") — o build de cobertura reconstruído do
  HEAD é comportamento-idêntico.
- **UI core** (`ui/build`): 9/10 (`test_session`, banner "86 funcs"
  defasado — catálogo atual: 123 funções).

## Cobertura por módulo (linhas; lib-only / via REPL)

| Módulo | Lib-only | Via REPL |
|---|---|---|
| `src/core/` | 2352/2505 (93,9%) | 1503/2466 (60,9%) |
| `src/algebra/` | 4429/5066 (87,4%) | 2966/4928 (60,2%) |
| `src/calculus/` | 7886/9312 (84,7%) | 5461/9103 (60,0%) |
| `src/solver/` | 5135/7124 (72,1%) | 4275/7061 (60,5%) |
| `src/linalg/` | 1321/2426 (54,5%) | 635/2359 (26,9%) |
| `src/numeric/` | 3180/3548 (89,6%) | 1475/3469 (42,5%) |
| `src/inequalities/` | 1018/1299 (78,4%) | 628/1276 (49,2%) |
| `src/engine/` | 855/1302 (65,7%) | 219/1266 (17,3%) |
| `src/internal/` | 2512/2754 (91,2%) | 2278/2733 (83,4%) |

## Piores arquivos (linhas, lib-only)

`linalg/eigen.cpp` 16,9% (95/561) · `engine/rules.cpp` 41,3% ·
`linalg/linear_programming.cpp` 46,5% · `solver/solve.cpp` 51,1% ·
`internal/walk.cpp` 51,3% · `engine/term_apply.cpp` 51,6% ·
`solver/cardano_detail.cpp` 60,2% · `solver/ode_special.cpp` 61,3% ·
`linalg/solve.cpp` 63,4% · `inequalities/analysis.cpp` 69,1% ·
`calculus/differentiate.cpp` 69,8% · `linalg/matrix.cpp` 70,0%.
Via REPL (`ctest` só) os piores são os que o corpus não exerce:
`engine/rules.cpp` 0,0%, `linalg/eigen.cpp` 0,0% (as faces
`eigenvalues`/`eigenvectors`/`charpoly`/`lp_*` existem no REPL desde
`7ea7ba83`, mas nenhum caso do corpus as invoca — ver
`REACHABILITY_ANALYSIS.md`), `linalg/linear_programming.cpp` 0,0%,
`numeric/ode.cpp` 0,0%.

## ROM

Sem medição nova nesta passada. Estado registrado em `docs/size_ledger.md`
(última seção §22, LTO+mold medido em dez/2026; perfil `host-embed`/
`wsl-embed`). A remoção de `pv_trim` é sub-KiB e não justifica uma rodada de
medição ROM isolada; será coberta pela próxima rodada do ledger.

## Limitações da instrumentação

- **ABI staleness**: `build-repl-cov` pré-existente (02:31) era anterior aos
  commits recentes; o adapter novo contra a lib velha produzia 66 falhas
  (segfault em `nonzero()`, `adapter_dsolve.cpp:829`) — artefato de
  desalinhamento, não do código. Reconstruir os dois lados do HEAD atual
  restaurou a paridade (11 falhas). Lição: build de cobertura nunca é
  evidência sem rebuild completo.
- **Busca do `gcovr`**: sem caminho de busca explícito, o `gcovr` varre a
  raiz do projeto e soma os `.gcda` de todos os builds — foi assim que a
  primeira passada produziu "lib 86,5% / REPL 84,7%" (a "via REPL" era a
  união lib ∪ REPL, não o REPL). A medição correta exige `-r <pai> .`
  dentro de cada build.
- `-O0` vs Release: budgets de recursão/tempo podem diferir; as 11 falhas
  idênticas indicam paridade de comportamento nos casos medidos, não prova
  geral.
- `gcovr` função-nível: 0 funções com execução 0 reportadas (funções
  inlined ou só declaradas não aparecem); o censo de mortos foi feito por
  grep de call sites (ver `UNCOVERED_CODE_INVENTORY.md`).

## Re-medição 2026-12-27 (HEAD `7a71daf4`, pós-otimizações de velocidade)

Build `build-asan-cov` (Debug + ASan/UBSan + `--coverage`, GCC 13), `ctest -j12`
com `halt_on_error`: **45/48** — só os 3 failures pré-existentes
(`contract_core` shc024 + KF-1 em 11/12), **zero reports ASan/UBSan**.
Medição: `.gcda` apagados antes do ctest; `gcovr -j12 --gcov-executable gcov-13
--gcov-ignore-parse-errors` dentro do diretório do build (gcovr 5.0 não parseia
o formato de branches do gcov 13 sem a flag; `gcov` do PATH é 11 e lê 0 arquivos).
Linhas executáveis (gcovr JSON 5.0, sem branches no formato emitido):

| Escopo | Cobertura |
|---|---|
| `src/` | **33.824/56.597 = 59,8%** |
| `include/` | 259/2.573 = 10,1% |
| `src/`+`include/` | 34.083/59.170 = 57,6% |
| `tests/` | 14.543/21.468 = 67,7% |

Por módulo (`src/`): algebra 62,5% · calculus 64,3% · core 62,0% · engine 44,5% ·
inequalities 55,5% · internal 57,8% · linalg 45,9% · numeric 62,9% · solver 58,4%.

**Nota de comparabilidade:** o denominador (56.597 linhas executáveis em `src/`)
não é o do baseline 25/dez (35.336) — a medição atual inclui todos os alvos
(exemplos/testes) e headers instanciados por TU no JSON do gcovr 5.0; os
percentuais absolutos desta seção **não** são diretamente comparáveis aos de
25/dez (81,2%). O que é comparável: o método (build isolado, `.gcda` limpos,
ctest completo) e a ausência de regressão de sanitizers. Re-medição limpa em
`build-cov` (sem sanitizers) fica pendente de um build dedicado.
