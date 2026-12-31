# Relatório consolidado — Cobertura e código morto (2026-12-31)

**Repo:** `/home/astro/dev/algebra` (SymMath, C++23)  
**HEAD medido (cobertura):** `2761a8202922ff56c95b7b8414517ff4e3aeaa93` (2026-12-31)  
**Baseline de comparação:** `32b52bad` (2026-12-25), `CODE_COVERAGE_BASELINE.md`  
**Relatórios consolidados (todos presentes, nenhum faltou):**

| Fonte | Caminho | Escopo |
|---|---|---|
| Cobertura | `coverage_report_20261231.md` | Build de cobertura `build-cov-20261231/`, `lcov` 1.14, `ctest` completo |
| Código morto estático | `dead_code_static_20261231.md` | Definições em `src/`+`include/`, refs em `src/tests/examples/ui/docs`, cruzamento `nm` |
| API pública / testes órfãos | `dead_code_api_tests_20261231.md` | `SYMMATH_API` em `include/`, definições, stubs, registro no CMake/`ctest -N` |
| Baseline | `CODE_COVERAGE_BASELINE.md` | `gcovr` 5.0, lib-only, HEAD `32b52bad` |

**Natureza deste documento:** somente leitura. Nenhum código-fonte foi editado, nenhum arquivo foi deletado e nada foi recompilado para produzi-lo. A única saída é este relatório. Divergências entre fontes são explicitadas em §3 e §6, não silenciadas.

---

## 1. Resumo executivo

### 1.1 Cobertura atual vs. baseline

| Métrica (`src/`, mesclado) | Baseline `32b52bad` (lib-only, `gcovr`) | Atual `2761a820` (`lcov`, lib+UI+REPL) | Δ |
|---|---:|---:|---:|
| Linhas | 81,2% (28.688/35.336) | **84,84%** (53.904/63.534) | **+3,64 p.p.** |
| Branches | 63,0% (24.110/38.282) | **68,12%** (49.091/72.061) | **+5,12 p.p.** |
| Funções | não reportado no baseline | 93,83% (4.559/4.859) | — |
| `src/*.cpp` | — | 84,88% linhas; 68,10% branches | — |
| `include/` | 98,7%* (35.556 denominador) | 98,43% (377/383) † | **não comparável** |
| `ui/` | 84,7% (via REPL, `ctest` do adapter) | 87,94% linhas; 64,01% branches | escopo diferente |
| Testes (`ctest`) | 41/41 (lib-only) | **535/535, 0 falhas** (181,81 s, `-j1`) | — |

\* Baseline reporta 81,3% para `src/`+`include/` combinados; o denominador de `include/` atual (383 linhas com registro `DA`) é muito menor que o do baseline (35.556), porque o header principal é compilado via PCH. **Não usar 98,43% como “melhora”.**

† **Delta é indicativo, não like-for-like.** Esta medição inclui UI + corpus do REPL (535 testes contra 41 no baseline lib-only), usa `lcov` + mesclagem por caminho em vez de `gcovr`, e o denominador de `src/` quase dobra (35.336 → 63.534). Parte do ganho é cobertura real nova (ex.: `engine/rules.cpp` 41,3% → 74,36%; `linalg/eigen.cpp` 16,9% → 55,14%), parte é efeito de escopo/ferramenta/crescimento do código. A re-medição de 2026-12-27 (`build-asan-cov`, 59,8% em `src/`) também **não** é comparável por denominador — ver `CODE_COVERAGE_BASELINE.md`.

### 1.2 Conclusões em uma frase por fonte

- **Cobertura:** 535/535 passaram; `src/` a 84,84% de linhas e 68,12% de branches; só 2 arquivos a 0% (ambos esperados) e 1 módulo abaixo de 80% (`localize`, 50,54%).
- **Estático:** quase nenhum código morto interno confirmado — **7 funções de confiança Alta** com 0 referências em código; o resto é API pública/inline não exercida, que **não é código morto**. Zero `#if 0`, zero declarações sem definição confirmadas, zero código inalcançável real.
- **API/testes:** **0 candidatos a código morto confirmados** no escopo público — mas esse escopo é `SYMMATH_API`, então não contradiz os 7 internos do estático (nenhum deles tem declaração em header público). Achados reais: 5 funções livres públicas sem nenhuma referência, 42 fora de `tests/`, 1 stub intencional, e **3 arquivos em disco fora do build** (2 testes + 1 exemplo).

### 1.3 O que este consolidado recomenda, em resumo

1. **Remover após verificação (7 funções, §3.1)** — todas internas, sem chamador; remoção do bloco `src/core/integer.cpp:403–479` é a mais segura.
2. **Adicionar teste (não remover, §3.2)** — 5 livres sem nenhuma referência + 37 só em exemplos/ui + membros de classe e acessores inline; a maioria é pin barato de literal/fábrica.
3. **Manter — NÃO apagar (§3.3)** — stub `LimitMultivariate`, diagnósticos, guards por macro, completude de container e funções com uso interno.
4. **Registrar 3 arquivos órfãos de build (§5, P0)** — incluindo reparar `fn_double` em `tests/algebra_trig_identities_test.cpp` antes de registrar.

---

## 2. Piores módulos e arquivos

### 2.1 Por módulo (`src/`, mesclado)

| Módulo | Arquivos | Linhas | Branches | Baseline lib-only (linhas) | Δ linhas |
|---|---:|---:|---:|---:|---:|
| `src/core/` | 30 | 89,29% (5.522/6.184) | 75,64% | 93,9% | −4,61 p.p. |
| `src/algebra/` | 18 | 85,84% (6.761/7.876) | 70,68% | 87,4% | −1,56 p.p. |
| `src/calculus/` | 25 | 86,92% (15.942/18.341) | 69,82% | 84,7% | +2,22 p.p. |
| `src/solver/` | 16 | 84,20% (9.038/10.734) | 64,91% | 72,1% | **+12,10 p.p.** |
| `src/linalg/` | 7 | 72,55% (2.067/2.849) | 56,53% | 54,5% | **+18,05 p.p.** |
| `src/numeric/` | 10 | 90,12% (5.428/6.023) | 67,18% | 89,6% | +0,52 p.p. |
| `src/inequalities/` | 4 | 85,70% (2.037/2.377) | 66,61% | 78,4% | +7,30 p.p. |
| `src/engine/` | 9 | 79,98% (1.334/1.668) | 66,94% | 65,7% | **+14,28 p.p.** |
| `src/internal/` | 46 | 87,68% (4.706/5.367) | 72,73% | 91,2% | −3,52 p.p. |
| `src/localize/` | 1 | **50,54%** (1.069/2.115) | **35,78%** | *não listado* | — |
| **`src/` total** | **166** | **84,84%** | **68,12%** | **81,2% / 63,0%** | **+3,64 / +5,12 p.p.** |

Os dois únicos módulos abaixo de 80% de linhas são `localize` (um único arquivo, `src/localize/names.cpp`, com denominador grande de nomes/tabelas) e `linalg`. `core` e `internal` caem frente ao baseline *lib-only* — denominadores e ferramenta diferentes, não necessariamente regressão de teste.

### 2.2 Piores 15 arquivos por linhas (`src/`, mesclado)

| # | Linhas | Branches | Arquivo | Observação |
|---:|---:|---:|---|---|
| 1 | 0,00% (0/6) | 0/0 | `src/core/trap.cpp` | **Esperado**: `reject()` chama `std::abort()`. |
| 2 | 0,00% (0/2) | 0/0 | `src/internal/unreachable.hpp` | **Esperado**: caminho `__builtin_unreachable`. |
| 3 | 31,75% (20/63) | 32,76% (19/58) | `src/internal/positivity.hpp` | Pior arquivo “real”. |
| 4 | 50,54% (1.069/2.115) | 35,78% (697/1.948) | `src/localize/names.cpp` | Único módulo <60%; casa com a cauda de `*_name` sem teste (§3.2). |
| 5 | 52,90% (164/310) | 39,17% (94/240) | `src/linalg/linear_programming.cpp` | Subiu de 46,5% no baseline, ainda fraco. |
| 6 | 53,33% (8/15) | 66,67% (4/6) | `src/core/symbol.cpp` | Denominador pequeno. |
| 7 | 55,14% (397/720) | 35,55% (251/706) | `src/linalg/eigen.cpp` | Subiu de 16,9% no baseline (+38,24 p.p.), branches ainda baixas. |
| 8 | 60,23% (53/88) | 50,00% (29/58) | `src/internal/free_symbols.hpp` | Header interno. |
| 9 | 64,84% (59/91) | 44,23% (23/52) | `src/core/head.cpp` | — |
| 10 | 66,32% (63/95) | 48,04% (49/102) | `src/internal/walk.cpp` | — |
| 11 | 67,15% (186/277) | 64,15% (136/212) | `src/algebra/rational_reduce.cpp` | — |
| 12 | 67,18% (174/259) | 56,97% (139/244) | `src/internal/rat_z.cpp` | — |
| 13 | 68,26% (570/835) | 56,42% (699/1.239) | `src/algebra/arith_fold.cpp` | Contém `as_powered_factor` (§3.1, #6) — arquivo exercido, função não. |
| 14 | 73,17% (120/164) | 52,35% (89/170) | `src/engine/term_apply.cpp` | — |
| 15 | 73,21% (82/112) | 48,19% (40/83) | `src/internal/binders.hpp` | — |

Piores por branches (≥20): `positivity.hpp` 32,76% · `eigen.cpp` 35,55% · `localize/names.cpp` 35,78% · `linear_programming.cpp` 39,17% · `head.cpp` 44,23% · `walk.cpp` 48,04% · `binders.hpp` 48,19%.

Arquivos a 0% ou <30%: só os 2 acima. Abaixo de 50%: só mais `positivity.hpp`.

### 2.3 Arquivos sem registro `DA` (37 de 203 em disco)

Não entram nos percentuais e **não são código morto por si**: `lcov` não emitiu `SF`/`DA` (header só de declarações, TU vazia/guarded ou template nunca instanciado). Incluem `src/internal/trace.cpp`/`trace.hpp` (todo o código atrás de `SYMMATH_TRACE`, desligado), `src/internal/embedded_eh_shim.cpp`, `src/core/proof_origin.cpp` (corpo vazio) e 33 headers `*_detail.hpp`/`*_rules.hpp` etc. Lista completa em `build-cov-20261231/coverage_summary.json` (`src_files_no_da_records`).

### 2.4 Arquivos que mais se moveram vs. baseline

`eigen.cpp` +38,24 p.p. (16,9% → 55,14%) · `solver/cardano_detail.cpp` +37,81 p.p. (60,2% → 98,01%) · `engine/rules.cpp` +33,06 p.p. (41,3% → 74,36%) · `solver/ode_special.cpp` +28,37 p.p. · `solver/solve.cpp` +24,56 p.p. · `engine/term_apply.cpp` +21,57 p.p. Atribua com cautela: parte é cobertura real nova (535 testes incluem caminhos que os 41 do *lib-only* não exercia), parte é denominador/ferramenta/crescimento do código.

---

## 3. Tabela consolidada de candidatos a código morto / funções não testadas

### 3.0 Como ler esta seção (deduplicação e evidência cruzada)

- **Deduplicação:** um item aparece uma única vez, na categoria mais forte, mesmo que os dois relatórios estáticos o tenham listado. Ex.: `Matrix::from_function`/`with_entry`, `at_depth`/`every_level`, `is_point`/`is_exact`/`is_generic` aparecem nos dois relatórios estáticos — consolidados aqui uma vez.
- **Coluna Cobertura** usa só evidência de arquivo (o relatório de cobertura não lista cobertura por função individual para estes itens); “arquivo a X%” não prova que a função individual foi ou não executada. Onde a cobertura é 0% esperado (`trap.cpp`, `unreachable.hpp`) isso é dito explicitamente.
- **Confiança** é a do relatório estático (Alta = 0 refs conferidas por `grep -rnw` bruto + sem declaração em header; Média = API não exercida ou instanciada; Baixa = evidência frágil).
- **“Remover” nunca é automático:** exige a verificação final da §5/P1 (incl. chamadores via macro/template/callback e cópias `esp32/` como checagem, sem depender delas).

### 3.1 Remover após verificação — Confiança Alta (7 funções, 4 locais)

| # | Local | Função | Cobertura | Estático | API pública | Confiança / ação |
|---|---|---|---|---|---|---|
| 1–4 | `src/core/integer.cpp:411, 430, 447, 463` | `span_bit_length`, `compare_padded`, `shift_left_one`, `sub_padded` | Arquivo `integer.cpp` não está nos piores; bloco isolado | Namespace anônimo `:403–479` contém **somente** estas 4; 0 refs em código, 0 símbolo no `nm`; substitutas `*_magnitude` (`:195–252`) têm chamadores | Sem declaração em header | **Alta** — remover o bloco inteiro (mais seguro da lista) após grep final. |
| 5 | `src/algebra/polynomial.cpp:474` | `divide_full` | Arquivo não nos piores | Anônimo; wrapper de `divide_full_report` (`:444`), que é o usado (`:782, :795, :823`); 0 refs, 0 símbolo | Sem declaração | **Alta** — remover o wrapper. |
| 6 | `src/algebra/arith_fold.cpp:1055` (+ struct `BasePower`, `:1045`) | `as_powered_factor` | `arith_fold.cpp` 68,26% — arquivo exercido, função não | `namespace symmath::calc_detail`, sem declaração em `arith_fold.hpp`; 0 refs; símbolo `T` presente (linker não descarta função externa nunca chamada); consumidor histórico só na cópia esp32, fora do repo | Sem declaração pública | **Alta** — remover função e tipo. |
| 7 | `src/engine/definitions.cpp:279` | `definition_table` | Arquivo não nos piores | 0 refs, símbolo `T`; o próprio código já tem `REVIEW(contract)[LIKELY]` (`:277–278`): “defined here but declared in no header” | Sem declaração em header (só mencionada num exemplo em `definitions.hpp:135`) | **Alta** — remover **ou** declarar em `definitions.hpp` + teste. Decisão de API, não limpeza automática. |

**Reconciliação com o relatório de API (0 mortos):** os 7 acima são todos internos/sem declaração pública, portanto fora do escopo `SYMMATH_API` daquele relatório. Os dois resultados são compatíveis, não contraditórios.

### 3.2 Adicionar teste — NÃO remover (sem teste / só exemplo-ui / só docs)

Princípio: **ausência em teste não foi tratada como código morto em nenhuma linha.** Todas têm definição e papel simétrico a faces testadas. Se a política for “vitrine em `api_tour` basta”, registrar essa exceção explicitamente para não reabrir o achado.

#### 3.2.1 As 5 sem nenhuma referência em tests/examples/ui

| Função | Header / definição | Cobertura | Estático / API | Confiança |
|---|---|---|---|---|
| `at_depth` | `include/symmath/engine/traversal.hpp:32` (inline) | Header `traversal.hpp` fora dos piores | Estático: só docs. API: 0/0/0; irmã `first_level` testada só via exemplo | **Média** — pin em `tests/engine_*` ou `memory_budget_test`. |
| `every_level` | `include/symmath/engine/traversal.hpp:21` (inline) | idem | Estático: só docs. API: 0/0/0; simétrica de `including_root()` (testada) | **Média** — pin junto com `at_depth`. |
| `finite_sum_status_name` | `include/symmath/localize/names.hpp:229` → `src/localize/names.cpp:253` | `names.cpp` 50,54% — arquivo fraco casa com o achado | API: 0/0/0; simétrica das dezenas de `*_name` cobertas | **Média** — pin de literal. |
| `laplace_refusal_name` | `include/symmath/localize/names.hpp:307` (reexport) → `src/localize/names.cpp:379` | `names.cpp` 50,54% | API: 0/0/0; `names.cpp:392` já registra `REVIEW` sobre contrato ausente no header | **Média** — pin de literal resolve os dois. |
| `property_name` | `include/symmath/localize/names.hpp:470` → `src/localize/names.cpp:718` | `names.cpp` 50,54% | API: 0/0/0; idem | **Média** — pin de literal. |

#### 3.2.2 As outras 37 livres sem referência em `tests/` (mas com uso em exemplos/ui)

Uso em exemplo só compila/imprime (valida só exit code no CTest); uso em `ui/` é uso real do adaptador REPL. Recomendação uniforme: **promover a pin em `tests/`** (ou aceitar explicitamente como exemplo-only), exceto os `*_name` puros, onde basta pin de literal.

| Função | Header / definição | Refs (tests/examples/ui) | Ação sugerida |
|---|---|---|---|
| `apply_at_levels` | `patterns.hpp:441` → `src/engine/patterns.cpp:1116` | —/1/0 | Pin em `engine_patterns`/`engine_map_apply`. |
| `approximation_of` | `solver/numeric.hpp:98` → `src/solver/numeric.cpp:225` | —/1/0 | Pin em `solver_numeric_injection`. |
| `bound_kind_name` | `localize/names.hpp:88` → `names.cpp:52` | —/1/0 | Pin de literal. |
| `bracketed_root` | `solver/numeric.hpp:60` → `src/solver/numeric.cpp:169` | —/2/0 | Pin em `solver_numeric_injection`. |
| `coefficient_arrays` | `linalg/solve.hpp:209` → `src/linalg/solve.cpp:1389` | —/1/0 | Pin em `linalg_*`. |
| `compose_functions` | `engine/composition.hpp:68` → `src/engine/composition.cpp:439` | —/1/0 | Pin em `engine_*`. |
| `compose_series` | `calculus/series.hpp:64` → `src/calculus/series.cpp:945` | —/1/0 | Pin em `calculus_*`. |
| `default_zero_test` | `linalg/solve.hpp:28` → `src/linalg/solve.cpp:1094` | —/1/0 | Pin em `linalg_*`. |
| `derivative_of` | `calculus/differentiate.hpp:187` → `src/calculus/differentiate.cpp:271` | —/1/0 | Pin em `calculus_diff_*`. |
| `evaluation_strategy_name` | `localize/names.hpp:209` → `names.cpp:226` | —/1/0 | Pin de literal. |
| `first_level` | `engine/traversal.hpp:37` (inline) | —/1/0 | Incluir no pin de `at_depth`/`every_level`. |
| `fix_constants_verdict_name` | `localize/names.hpp:236` → `names.cpp:261` | —/0/1 | Usado por `ui/adapter/adapter_dsolve.cpp`; pin de literal. |
| `invariant_violation` | `core/node_invariants.hpp:27` → `src/core/node_invariants.cpp:191` | —/1/0 | Pin em `core_integrity`/`core_node_*`. |
| `is_reserved_function_name` | `core/expression.hpp:588` → `src/core/nodes.cpp:113` | —/0/1 | Usado por `ui/adapter/adapter_ops.cpp`; pin em `core_expression`. |
| `level_spec_equal` | `engine/traversal.hpp:45` → `src/engine/traversal.cpp:6` | —/1/0 | Pin junto das fábricas de nível. |
| `lp_status_name` | `localize/names.hpp:320` → `names.cpp:406` | —/1/1 | Pin de literal. |
| `matrix_power` | `linalg/matrix.hpp:207` → `src/linalg/matrix.cpp:353` | —/1/0 | Pin em `linalg_*`. |
| `matrix_status_name` | `localize/names.hpp:326` → `names.cpp:416` | —/1/0 | Pin de literal. |
| `nest` | `engine/composition.hpp:78` → `src/engine/composition.cpp:445` | —/1/0 | Pin em `engine_*`. |
| `numv_refusal_name` | `numeric/transcendent.hpp:110` → `src/numeric/transcendent.cpp:40` | —/0/2 | Usado pelo adaptador; pin de literal. |
| `pattern_equality_name` | `localize/names.hpp:453` → `names.cpp:677` | —/1/0 | Pin de literal. |
| `pattern_kind_name` | `localize/names.hpp:460` → `names.cpp:686` | —/1/0 | Pin de literal. |
| `polynomial_rules` | `engine/rules.hpp:114` → `src/engine/rules.cpp:619` | —/1/1 | Pin em `engine_*`. |
| `rational_rules` | `engine/rules.hpp:119` → `src/engine/rules.cpp:621` | —/1/1 | Pin em `engine_*`. |
| `rule_delayed` | `engine/definitions.hpp:56` → `src/engine/definitions.cpp:243` | —/2/0 | Pin em `engine_*`. |
| `solve_domain_name` | `localize/names.hpp:519` → `names.cpp:795` | —/1/0 | Pin de literal. |
| `solve_status_name` | `localize/names.hpp:533` → `names.cpp:814` | —/4/2 | Pin de literal (já exercitado, só fora de `tests/`). |
| `special_function_rules` | `engine/rules.hpp:134` → `src/engine/rules.cpp:631` | —/0/1 | Usado pelo adaptador; pin em `engine_*`. |
| `symbol_of` | `core/symbol.hpp:27` → `src/core/symbol.cpp:11` | —/1/0 | Pin em `core_symbols`. |
| `total_order` | `calculus/differentiate.hpp:202` → `src/calculus/differentiate.cpp:302` | —/1/0 | Pin em `calculus_diff_*`. |
| `transformation_rules` | `engine/rules.hpp:148` → `src/engine/rules.cpp:652` | —/1/0 | Pin em `engine_*`. |
| `truncate_to_order` | `calculus/series.hpp:72` → `src/calculus/series.cpp:922` | —/1/0 | Pin em `calculus_*`. |
| `try_matrix` | `linalg/matrix.hpp:153` → `src/linalg/matrix.cpp:291` | —/1/0 | Pin em `linalg_*`. |
| `vector_add` | `linalg/vector_geometry.hpp:94` → `src/linalg/vector_geometry.cpp:427` | —/0/1 | Usado pelo adaptador; pin em `linalg_vector_geometry`. |
| `vector_sub` | `linalg/vector_geometry.hpp:99` → `src/linalg/vector_geometry.cpp:439` | —/0/1 | Usado pelo adaptador; pin em `linalg_vector_geometry`. |
| `zero_kind_name` | `localize/names.hpp:559` → `names.cpp:861` | —/1/0 | Pin de literal. |

> Nota de contagem: o relatório de API lista 37 aqui; `is_debug_stub_build` é o 38º nome “fora de `tests/`” mas está em §3.3 (diagnóstico permanente, sem ação) e, portanto, não entra nesta tabela.

#### 3.2.3 Membros de classe e acessores inline sem chamada externa

| Membro | Header / definição | Uso interno em `src/`? | Confiança / ação |
|---|---|---|---|
| `Matrix::from_function` (static) | `linalg/matrix.hpp:60` → `src/linalg/matrix.cpp:118` | Só a definição | **Média** — `SYMMATH_API`, símbolo `T`, só a declaração em header; fábrica sem teste. **Manter** (API pública); adicionar teste. |
| `Matrix::with_entry` (static) | `linalg/matrix.hpp:116` → `src/linalg/matrix.cpp:161` | Só a definição | **Média** — idem. |
| `is_numeric`/`is_atomic`/`is_algebraic`/`is_functional`/`is_evaluation`/`is_structural`/`is_calculus`/`is_linear_algebra`/`is_logic` | `core/expression_enums.hpp:22–40` (constexpr inline) | Não — só em `docs` | **Média-baixa** — acessores inline de enum; 1 teste por família ou aceitar como superfície documentada. |
| `RationalInterval::is_point` | `core/interval.hpp:75` (inline `SYMMATH_API`) | Não — só em `docs` | **Média** — pin trivial. |
| `NumericValue::is_exact` | `core/numeric_facade.hpp:91` (inline `SYMMATH_API`) | Só comentário em `numeric_core.cpp:96` | **Média** — pin trivial. |
| `SolutionSet::is_generic` | `solver/solve.hpp:155` (inline `SYMMATH_API`) | Não — só em `docs` | **Média** — pin trivial. |
| `Node::arg_begin`/`arg_end` (×2 cada) | `core/expression.hpp:132–135` (inline) | Não | **Média-baixa** — verificar se `Node` é superfície pública ou interna antes de decidir; `arg_data`/`arg_at` são usados. **Não remover** sem essa decisão. |
| `IntegralElementarityDecision::proven_non_elementary` | `calculus/integrate.hpp:330` | 1 ref em `tests` | **Baixa** — já parcialmente exercida; só confirmar cobertura de branch. |
| `node_heap_charge` / `node_heap_discharge` | `core/intrusive_ptr.hpp:49,52` (inline free) | Só o próprio canal de alocação em `include` | **Baixa** — canal de alocação; manter, não é candidato a remoção. |
| `attributes()`, `base()`, `counter()`, `family()` | `core/attributes.hpp:69`, `core/identifier_generator.hpp:36,41`, `core/expression.hpp:283` (inline getters) | Não | **Baixa** — getters triviais; pin barato ou aceitar como superfície documentada. |

#### 3.2.4 Arquivos órfãos de build (não são código morto — são testes/exemplo fora do CMake)

| Arquivo | Situação | Ação |
|---|---|---|
| `tests/algebra_simplify_rational_test.cpp` (1.558 linhas) | Tem `SYM_MATH_REGISTER("algebra_simplify_rational", …)` mas **não está em `SOURCES`** de `math_algebra`; balanço de chaves/parênteses OK | Registrar em `math_algebra`. |
| `tests/algebra_trig_identities_test.cpp` (876 linhas) | Idem, **além disso não compilaria**: `case` fora de `switch` em `fn_double` (`REVIEW(defect)[CONFIRMED]`, linha 27); balanço −2 chaves / +1 parênteses | **Reparar primeiro** (adicionar `switch(kind)` + `default: nan`) e só então registrar. É suíte de goldens trigonométrica, não código morto. |
| `examples/transcendent_digits.cpp` (134 linhas) | `main` retorna `0`/`1` conforme `pi_ok && e_ok`, mas sem `symmath_add_example` nem `add_test` | Registrar como exemplo com `TEST` (como os demais `demo_*`) ou documentar como material offline. |

Negativos verificados (não reabrir sem nova evidência): 136/136 `.cpp` de `src/` estão no CMake (0 órfão em `src/`); 535 nomes de `ctest -N` únicos; nenhum runner `runner_*.cpp` vazio/trivial (4–10 linhas, só `suite_main` + autorregistro); `runner_contract_tests.cpp` em 8 famílias é driver compartilhado intencional; nenhuma declaração pública sem definição genuína (270 hits iniciais da heurística = falsos positivos de `const char*`, templates, multilinha e macros `SYMMATH_FN`/`SYMMATH_PREDICATE`).

### 3.3 Manter — API pública intencional / stub / guard — NÃO apagar

| Item | Local | Por quê manter |
|---|---|---|
| Stub `Operation::LimitMultivariate` | `src/calculus/limit.cpp:243–249` (retorna `NotSupported`); catálogo `src/engine/status.cpp:130` | **Único** `operation_is_stub == true` entre 95 entradas; já pinado (`calculus_limit_api_test.cpp:176`, `noint_multidim_test.cpp:414–416`). É ausência honesta nomeada, não defeito de limpeza. Implementá-lo é tarefa matemática, não de remoção. |
| `is_debug_stub_build()` (sempre `false`) | `src/engine/status.cpp:36`, declarado em `status.hpp:133` | Comentário explícito: “A funcao PERMANECE para diagnosticos de builds futuros parcialmente-stub”; 3 exemplos já imprimem o valor. |
| `canon_flat_map::cbegin`/`cend`/`size_is_zero` | `src/internal/canon_flat_map.hpp:137,142,97` | 0 refs textuais, mas símbolos `W` instanciados no `.a` (uso genérico/probing do stdlib); completude de container, não morto. |
| Guards por macro desligado | `SYMMATH_TRACE` (`src/internal/trace.cpp` etc.), `SYMMATH_NO_IO`, `SYMMATH_NODE_HEAP_BUDGET_BYTES`, `SYMMATH_BUILD_SHARED`, `SYMMATH_TRAP` (`src/core/trap.cpp:27`, nunca definido no repo — gancho de plataforma) | Opt-in intencional via CMake, padrão `OFF`; `trap.cpp` é o padrão `std::abort()`. |
| `failure_matrix` | `include/symmath/core/failure_matrix.hpp` + `src/core/failure_matrix.cpp` | Diagnóstico, não stub: 207 entradas na tabela e as 5 funções de consulta definidas/testadas. |
| Membros com uso interno, sem chamada em tests/examples/ui | `from_normalized` (`src/internal/poly_canon.cpp:217,219`), `neg()` (`interval.cpp:91`), `rules()` (`rules.cpp:545`), `gaussian_value`/`gcd` (chamados sem qualificador, uso intensivo) | Busca por `.nome(` subestima uso interno; não são sem uso. |
| `#define SYMMATH_STUB SYMMATH_EXPORT` | `include/symmath/core/api.hpp:46` | Nunca usada (única ocorrência é a própria definição). **Baixa** — manter se for contrato de ferramenta externa; senão remover. Decisão, não evidência. |
| `src/core/trap.cpp` (0%) e `src/internal/unreachable.hpp` (0%) | — | 0% é o comportamento esperado (ver §2.2); não é candidato a remoção. |
| 37 arquivos sem registro `DA` | ver §2.3 | Declaração/guards/templates não instanciados; não é prova de morto. |

---

## 4. Falhas de teste observadas

### 4.1 Na rodada de cobertura (2026-12-31) — nenhuma

- Build: **363/363 alvos, exit 0**; `ctest`: **535/535 passaram, 0 falhas** (181,81 s, `-j1`), em Debug/`-O0`/`--coverage`, UI on.
- **Nenhuma falha pré-existente e nenhuma induzida por cobertura.** Não há como atribuir falha à instrumentação, porque não houve falha.
- O `build/` canônico **não foi executado** nesta rodada (somente leitura: `ctest -N` para confirmar 535 testes). Portanto a paridade Release ↔ cobertura é evidência neste escopo, não prova geral.
- Ajustes de ferramenta **não são falhas de teste**: `cmake --build --timeout` não existe no CMake 3.30.2 (flag omitida); `lcov` 1.14 exigiu `--rc lcov_branch_coverage=1` para gerar `BRDA` (sem agregado `BRF`/`BRH` — branches calculados de `BRDA`); `genhtml` não aceita `--base-directory` (rodou: 62 MB de HTML em `build-cov-20261231/coverage-html/`).

### 4.2 Falhas históricas (contexto, não desta rodada)

- Baseline `32b52bad`: 41/41 no lib-only; **11 goldens pré-existentes falhando no `ctest` do adapter do REPL** (mesmo conjunto em Release e em cobertura — paridade, não regressão).
- Re-medição 2026-12-27 (`build-asan-cov`, HEAD `7a71daf4`): **45/48**, só os 3 failures pré-existentes (`contract_core` shc024 + KF-1 em 11/12), zero reports ASan/UBSan.
- Falha **potencial, não observada**: `tests/algebra_trig_identities_test.cpp` não compilaria se registrado como está (§3.2.4). O aviso de órfãos do CMake só dispara em reconfiguração; não foi feita reconfiguração nesta auditoria.

---

## 5. Plano priorizado de próximos passos

**P0 — Registrar órfãos de build (bloqueante para confiar no `ctest` como suíte completa)**
1. Reparar `fn_double` em `tests/algebra_trig_identities_test.cpp` (adicionar `switch(kind)` + `default: nan`) e registrar os dois testes órfãos em `math_algebra`; confirmar em reconfiguração que o aviso de `CMakeLists.txt:682–693` some.
2. Registrar `examples/transcendent_digits.cpp` via `symmath_add_example(… TEST …)`.

**P1 — Remover os 7 de Confiança Alta (após verificação final)**
3. Passada final de `grep -rnw` por nome em todo o repo (incl. `ui/` e `esp32/` como checagem, sem depender deles) + verificar chamadores via macro/template/callback antes de remover: bloco `src/core/integer.cpp:403–479`, `divide_full`, `as_powered_factor`+`BasePower`. Rebuild + suíte completa.
4. Decidir `definition_table` (`src/engine/definitions.cpp:279`): declarar em `definitions.hpp` + teste, **ou** remover. Não deixar no estado `REVIEW(contract)[LIKELY]` indefinidamente.

**P2 — Adicionar pins baratos (sem tocar em API)**
5. As 5 sem nenhuma referência (§3.2.1), depois os `*_name` por pin de literal (a maioria das 37 de §3.2.2 e de `names.cpp`), depois fábricas de nível (`at_depth`/`every_level`/`first_level`/`level_spec_equal`) e fábricas de matriz (`Matrix::from_function`/`with_entry`).
6. Decidir o destino de `Node::arg_begin`/`arg_end` (superfície pública ou interna?) e dos acessores `is_*` de `expression_enums.hpp` antes de qualquer remoção.

**P3 — Fechar os buracos de cobertura que importam**
7. `src/localize/names.cpp` (50,54% linhas, 35,78% branches) e `src/linalg/` (`eigen.cpp` 55,14% / 35,55% branches; `linear_programming.cpp` 52,90% / 39,17%); depois `src/internal/positivity.hpp` (31,75%). Cobertura ≠ correção: pins devem asserir valores, não só executar linhas.

**P4 — Higiene e método**
8. Decidir `SYMMATH_STUB` (manter como contrato externo ou remover) e remover `break` após `return` em `switch` exaustivos (`complex.cpp:525+`, `structural.cpp:1043+`, `simplify_detail.cpp:316,319`) — cosmético, Baixa.
9. Rodada de cobertura **like-for-like** com o baseline (mesmo escopo, mesma ferramenta) para transformar o Δ de §1.1 em comparação estrita; habilitar `clang-tidy` só com toolchain que suporte C++23 (o clang-tidy 14 não executou: rejeita `-std=c++23`, PCH do GCC e libstdc++ 13).
10. Varredura futura por **assinatura** (não só por nome) para sobrecargas — a atual funde sobrecargas/membros com o mesmo nome.

---

## 6. Limitações e falsos positivos (leia antes de agir)

### 6.1 Limitações de método

- **Cobertura ≠ correção e ≠ alcançabilidade.** Linha executada não é linha testada assertivamente; drivers extras fora do `ctest` (ex.: os 490 casos de `tools/repl_coverage_test.py` citados no baseline) não foram rodados. A cobertura não prova ausência de código morto.
- **Build de cobertura ≠ Release.** Debug + `-O0` + `--coverage` pode diferir do `build/` canônico (budgets de recursão/tempo, PCH). `nproc=1`: tempos (build ≈ 8 min, `ctest` 181,81 s) não são representativos.
- **Mesclagem de `SF` é obrigatória.** O `lcov` 1.14 emite um registro `SF` por TU (420 registros para 166 arquivos únicos em `src/`); somar registros crus duplica o denominador (ex.: `internal` sairia 59,83% em vez de 87,68%). Os números deste relatório usam o parser mesclado `build-cov-20261231/analyze_coverage.py`.
- **Branches sem `BRF`/`BRH`.** Só há `BRDA`; `lcov --summary` e a visão de branches do `genhtml` não têm dados. Branches aqui são contados de `BRDA` (`taken > 0`).
- **Headers só de declaração / TUs guardados não aparecem** (37 arquivos, §2.3). Cobertura de header subestimada não significa código morto.
- **Varreduras por nome, não por assinatura.** A contagem por nome nu funde sobrecargas e membros com o mesmo nome (`ok`, `format`, `resolved`); “referenciado” pode significar outra sobrecarga. Amostras principais foram conferidas à mão, mas a cobertura é de nome.
- **Estático é heurística, não AST.** 4.432 definições extraídas por varredura textual (comentários/literals limpos); funções geradas por macro (`SYMMATH_FN`, `SYMMATH_PREDICATE`) só aparecem na invocação. `clang-tidy` não executou (toolchain, §5/P4).
- **`nm` prova pouco nos dois sentidos.** Ausência de símbolo ≠ morto (inlining em `-O3` apagou até funções de ligação externa com 1 chamador, ex.: `collected_term`); presença ≠ uso (`as_powered_factor`, `definition_table` têm símbolo `T` sem chamador). Templates/inline geram `W`/nada por TU.
- **Corpus de referência inclui/exclui escolhas.** `docs/` foi reportado separado (menção em documentação ≠ uso); `esp32/` e `build-cov-20261231/` foram excluídos do corpus estático (duplicam código); `build/` foi só lido; o aviso de órfãos do CMake só dispara em reconfiguração, não feita.
- **Escopo da API auditada é `SYMMATH_API`.** “0 mortos” ali não cobre helpers internos — por isso §3.1 e §3.2 são separados.

### 6.2 Falsos positivos já descartados (não reabrir sem nova evidência)

| Falso positivo | Exemplo verificado |
|---|---|
| Inlining `-O3` remove símbolo mesmo com ligação externa | `polynomial.cpp:501` `collected_term`, `:522` `collect_powers`; `integrate.cpp:4806` `integrate_definite_symmetric_odd` |
| Templates/inline em header | 207 `public_header_inline` sem símbolo `T` |
| Função gerada por macro | `SYMMATH_PREDICATE` (`assumptions.cpp:1124–1130`) gera 8–9 funções; `SYMMATH_FN` gera 23 em `expression.cpp:1080–1105` |
| Declaração “sem definição” | 270 hits iniciais da heurística de API = `const char*`, tipos template, multilinha, macros; os 9 restantes conferidos à mão têm definição |
| Código inalcançável / comentado | 26 hits inspecionados = `break` pós-`return` em `switch` + `return` de lambda; 0 blocos de código comentado; 0 `#if 0`; 0 TODO/FIXME de ação |
| Runner “vazio” | 21 `runner_*.cpp` de 4–10 linhas são drivers legítimos (`suite_main` + autorregistro) |
| `api_tour`/exemplo “cobrindo” | Exemplos só validam exit code no CTest; nome só em `api_tour` foi classificado como “sem teste” |

### 6.3 O que este consolidado NÃO afirma

- Não afirma que os 7 itens de §3.1 podem ser apagados sem a verificação de P1 — afirma que são os únicos com evidência de 0 chamadores.
- Não afirma que os 42 nomes livres fora de `tests/` são “morto” ou “seguro” — afirma que são lacuna de teste em API pública definida.
- Não afirma que o Δ vs. baseline é ganho estrito — afirma que é indicativo e não like-for-like (§1.1).

---

## 7. Artefatos de origem

| Artefato | Caminho |
|---|---|
| Este relatório (consolidado) | `/home/astro/dev/algebra/RELATORIO_COBERTURA_E_CODIGO_MORTO_20261231.md` |
| Cobertura | `coverage_report_20261231.md` + `build-cov-20261231/` (build, `coverage.info`, `coverage-html/index.html`, `analyze_coverage.py`, `coverage_summary.json`) |
| Estático | `dead_code_static_20261231.md` (scripts intermediários em `/tmp`, fora do repo) |
| API/testes | `dead_code_api_tests_20261231.md` |
| Baseline | `CODE_COVERAGE_BASELINE.md` (HEAD `32b52bad`) |

*Nenhum código-fonte, teste ou build foi editado, deletado ou recompilado para gerar este consolidado.*
