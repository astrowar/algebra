# Auditoria de API pública / testes órfãos — SymMath (C++23)

**Data:** 2026-12-31 · **Escopo:** `include/symmath/**/*.hpp`, `src/`, `tests/`, `examples/`, `ui/`, `CMakeLists.txt` e `build/` (somente leitura). **Não houve edição de código, exclusão nem compilação/rebuild.** A única inspeção de build foi `ctest -N --test-dir build` e leitura de `build/CTestTestfile.cmake` / `build/CMakeCache.txt` (Release; `SYMMATH_BUILD_TESTS=ON`, `SYMMATH_BUILD_EXAMPLES=ON`, `SYMMATH_BUILD_UI=ON`).

> **Conclusão em uma linha:** não há candidato a código morto confirmado. Há **2 testes e 1 exemplo em disco fora do build**, **5 funções livres públicas sem nenhuma referência em testes/exemplos/ui** e **42 funções livres sem referência em `tests/`** (37 delas cobertas só por exemplos/ui), e **um único stub declarado** (`LimitMultivariate`, intencional). Ausência em teste não foi tratada como código morto.

---

## 1. Método e limitações (leia antes de usar os números)

| Item | Método |
|---|---|
| Declarações públicas | Varredura de `SYMMATH_API` em `include/symmath/**/*.hpp` (1.257 ocorrências parseadas; 1.262 linhas brutas de `grep`, incluindo a definição da macro em `core/api.hpp:40` e um comentário). Ocorrências indentadas foram tratadas como **membros de classe**; colunas 0 como **funções livres**. |
| Definições | Busca de definições em `src/**/*.cpp` e `src/**/*.hpp`, com verificação manual dos candidatos restantes. Foram tratados explicitamente os geradores por macro `SYMMATH_FN` (`src/core/expression.cpp:1080-1105`, 23 funções) e `SYMMATH_PREDICATE` (`src/core/assumptions.cpp:1124-1139`, 9 funções), tipos de retorno como `const char*` e `std::vector<…>` e assinaturas multilinha. |
| Referências | Busca por nome (word-boundary) em `tests/**/*.cpp` (116 arquivos), `examples/*.cpp` (10) e `ui/adapter/*.cpp`, `ui/inc/**/*.h`, `ui/tests/*` e `ui/tools/*.c` (excluindo `ui/build*`). Para membros de classe, busca por `.nome(`, `->nome(` e `::nome(`. |
| Stubs / matriz | Leitura direta de `include/symmath/engine/status.hpp` + `src/engine/status.cpp` (`kOperationRegistry`) e de `include/symmath/core/failure_matrix.hpp` + `src/core/failure_matrix.cpp` + `src/localize/names.cpp`. |
| Registro de testes | `grep` de `symmath_add_test_family` / `add_executable` / `add_test` em `CMakeLists.txt` e `ui/CMakeLists.txt`, cruzado com `ctest -N --test-dir build` (535 testes). |

**Limitações assumidas:**

1. **Nível de nome, não de assinatura.** Se um nome tem 3 sobrecargas e 1 é referenciada, o nome conta como “referenciado”. Sobre­cargas principais foram conferidas à mão em amostras (ver §1.1, nota): `expand(…, Modulus)`, `expand_all_report`, `differentiate_with_reason`, `integrate_definite`, `limit_multivariate`, `solve_linear`, `gauss_theorem_paraboloid` e `stokes_theorem_paraboloid` têm chamadas reais em `tests/`.
2. **Runners e `check()` subestimam cobertura data-driven.** Arquivos como `tests/integration_frontier_test.cpp` (503 formas em laço, só 4–5 `check(`) e os `runner_*.cpp` (4–10 linhas, só `suite_main`) são legítimos; ver §2.3.
3. **O aviso de órfãos do CMake (`CMakeLists.txt:682-693`) só dispara em reconfiguração.** Não foi feita reconfiguração; a lista de órfãos foi calculada por diferença disco × `SOURCES`, e `build/` pode estar defasado em relação ao disco.
4. Referência em `api_tour.cpp` é referência fraca: o exemplo imprime resultados e só valida o código de saída no CTest (nenhum `check(`). Nomes cobertos só por `api_tour` são classificados como “sem teste” nesta auditoria.

---

## 2. API pública: contagens agregadas

| Métrica | Valor |
|---|---|
| Headers públicos (`include/symmath/**/*.hpp`) | 105 |
| Ocorrências `SYMMATH_API` parseadas | 1.257 |
| — funções livres (coluna 0) | 892 ocorrências / **784 nomes únicos** (inclui `operator…`) |
| — membros de classe (indentadas) | 365 ocorrências / **188 nomes únicos** |
| Funções livres não-operador conferidas para uso | 774 nomes |
| Definições `src/*.cpp` no `CMakeLists.txt` (raiz + `symmath_localize`) | **136/136** arquivos do disco (0 órfão de build em `src/`) |
| Entradas no catálogo `Operation` (`src/engine/status.cpp`, `kOperationRegistry`) | 95 (mais a sentinela `OperationCount`) |
| Stubs declarados (`operation_is_stub == true`) | **1** — `LimitMultivariate` |
| Entradas em `kFailureMatrix` (`include/symmath/core/failure_matrix.hpp`) | 207 (Calculus 72, Inequalities 47, Algebra 38, Engine 26, Numeric 17, Solver 4, Linalg 3) |
| Funções livres públicas **sem nenhuma referência** em tests/examples/ui | **5** |
| Funções livres públicas **sem referência em `tests/`** | **42** (5 acima + 37 só em exemplos/ui) |
| Membros de classe sem chamada `.`/`->`/`::` em tests/examples/ui | 15 nomes (ver §1.4) |
| Declarações públicas sem definição genuína (após verificação manual) | **0** |
| Candidatos a código morto confirmados | **0** |

Distribuição das 774 funções livres não-operador por corpus de referência:

| Referências | Nomes |
|---|---|
| `tests/` apenas | 362 |
| `tests/` + `examples/` + `ui/` | 142 |
| `tests/` + `ui/` | 135 |
| `tests/` + `examples/` | 93 |
| `examples/` apenas | 27 |
| `ui/` apenas | 6 |
| `examples/` + `ui/` | 4 |
| **nenhum** | **5** |
| **Total** | **774** (732 em `tests/`, 42 fora de `tests/`) |

---

## 3. (a) Públicas sem referência: “sem teste”, não “mortas”

### 3.1 As 5 sem referência em nenhum corpus

| Função | Header | Definição | Refs tests / examples / ui | Stub? | Classificação / recomendação |
|---|---|---|---|---|---|
| `at_depth` | `include/symmath/engine/traversal.hpp:32` | inline no próprio header | 0 / 0 / 0 | Não | **Sem teste.** Fábrica trivial de `LevelSpec` (irmã de `first_level`, que é testada via `examples/api_tour.cpp:547`). Adicionar pin em `tests/engine_*` ou `tests/memory_budget_test.cpp`; não remover. |
| `every_level` | `include/symmath/engine/traversal.hpp:21` | inline no próprio header | 0 / 0 / 0 | Não | **Sem teste.** Simétrica de `including_root()` (usada em `tests/memory_budget_test.cpp:338` e `examples/api_tour.cpp:540`). Cobrir junto com `at_depth`. |
| `finite_sum_status_name` | `include/symmath/localize/names.hpp:229` | `src/localize/names.cpp:253` | 0 / 0 / 0 | Não | **Sem teste.** Conversão enum→texto diagnóstica, simétrica das dezenas de `*_name` cobertas por `api_tour`/testes. Pin de literal em `core_failure_*`/`public_diagnostics_smoke`. |
| `laplace_refusal_name` | `include/symmath/numeric/transcendent.hpp:110` — declaração reexportada em `include/symmath/localize/names.hpp:307` | `src/localize/names.cpp:379` | 0 / 0 / 0 | Não | **Sem teste.** Idem; note que `src/localize/names.cpp:392` já registra um `REVIEW` sobre contrato ausente desta função no header — pin de literal resolve os dois. |
| `property_name` | `include/symmath/localize/names.hpp:470` | `src/localize/names.cpp:718` | 0 / 0 / 0 | Não | **Sem teste.** Idem (`Property` enum). |

Justificativa da classificação: as 5 são faces públicas **simétricas** de faces já testadas (fábricas de nível e conversores `*_name`), com definição presente. Nada indica desuso interno estrutural nem duplicata — indica lacuna de teste.

### 3.2 As outras 37: sem teste em `tests/`, mas com uso em exemplos/ui

Exemplos só “cobrem” no sentido de compilar e imprimir; ui é uso real de produção (adaptador REPL). Recomendação uniforme: **promover a pin em `tests/`** (ou aceitar explicitamente como “exemplo-only” se for só vitrine), exceto os `*_name` puros, onde basta um pin de literal.

| Função | Header | Definição | Refs (tests / examples / ui) | Stub? | Recomendação |
|---|---|---|---|---|---|
| `apply_at_levels` | `include/symmath/engine/patterns.hpp:441` | `src/engine/patterns.cpp:1116` | — / 1 / 0 | Não | Pin em `engine_patterns`/`engine_map_apply`. |
| `approximation_of` | `include/symmath/solver/numeric.hpp:98` | `src/solver/numeric.cpp:225` | — / 1 / 0 | Não | Pin em `solver_numeric_injection`. |
| `bound_kind_name` | `include/symmath/localize/names.hpp:88` | `src/localize/names.cpp:52` | — / 1 / 0 | Não | Pin de literal. |
| `bracketed_root` | `include/symmath/solver/numeric.hpp:60` | `src/solver/numeric.cpp:169` | — / 2 / 0 | Não | Pin em `solver_numeric_injection` (existe em 2 exemplos). |
| `coefficient_arrays` | `include/symmath/linalg/solve.hpp:209` | `src/linalg/solve.cpp:1389` | — / 1 / 0 | Não | Pin em `linalg_*`. |
| `compose_functions` | `include/symmath/engine/composition.hpp:68` | `src/engine/composition.cpp:439` | — / 1 / 0 | Não | Pin em `engine_*`. |
| `compose_series` | `include/symmath/calculus/series.hpp:64` | `src/calculus/series.cpp:945` | — / 1 / 0 | Não | Pin em `calculus_*`. |
| `default_zero_test` | `include/symmath/linalg/solve.hpp:28` | `src/linalg/solve.cpp:1094` | — / 1 / 0 | Não | Pin em `linalg_*`. |
| `derivative_of` | `include/symmath/calculus/differentiate.hpp:187` | `src/calculus/differentiate.cpp:271` | — / 1 / 0 | Não | Pin em `calculus_diff_*`. |
| `evaluation_strategy_name` | `include/symmath/localize/names.hpp:209` | `src/localize/names.cpp:226` | — / 1 / 0 | Não | Pin de literal. |
| `first_level` | `include/symmath/engine/traversal.hpp:37` | inline no próprio header | — / 1 / 0 | Não | Incluir no pin de `at_depth`/`every_level`. |
| `fix_constants_verdict_name` | `include/symmath/localize/names.hpp:236` | `src/localize/names.cpp:261` | — / 0 / 1 | Não | Usado por `ui/adapter/adapter_dsolve.cpp`; pin de literal em `ode_*`. |
| `invariant_violation` | `include/symmath/core/node_invariants.hpp:27` | `src/core/node_invariants.cpp:191` | — / 1 / 0 | Não | Pin em `core_integrity`/`core_node_*`. |
| `is_debug_stub_build` | `include/symmath/engine/status.hpp:133` | `src/engine/status.cpp:36` (sempre `false`) | — / 3 / 0 | Não (diagnóstico) | Sem ação: constante por construção; 3 exemplos já imprimem o valor. |
| `is_reserved_function_name` | `include/symmath/core/expression.hpp:588` | `src/core/nodes.cpp:113` | — / 0 / 1 | Não | Usado por `ui/adapter/adapter_ops.cpp`; pin em `core_expression`. |
| `level_spec_equal` | `include/symmath/engine/traversal.hpp:45` | `src/engine/traversal.cpp:6` | — / 1 / 0 | Não | Pin junto das fábricas de nível. |
| `lp_status_name` | `include/symmath/localize/names.hpp:320` | `src/localize/names.cpp:406` | — / 1 / 1 | Não | Pin de literal. |
| `matrix_power` | `include/symmath/linalg/matrix.hpp:207` | `src/linalg/matrix.cpp:353` | — / 1 / 0 | Não | Pin em `linalg_*`. |
| `matrix_status_name` | `include/symmath/localize/names.hpp:326` | `src/localize/names.cpp:416` | — / 1 / 0 | Não | Pin de literal. |
| `nest` | `include/symmath/engine/composition.hpp:78` | `src/engine/composition.cpp:445` | — / 1 / 0 | Não | Pin em `engine_*`. |
| `numv_refusal_name` | `include/symmath/numeric/transcendent.hpp:110` | `src/numeric/transcendent.cpp:40` | — / 0 / 2 | Não | Usado pelo adaptador; pin de literal. |
| `pattern_equality_name` | `include/symmath/localize/names.hpp:453` | `src/localize/names.cpp:677` | — / 1 / 0 | Não | Pin de literal. |
| `pattern_kind_name` | `include/symmath/localize/names.hpp:460` | `src/localize/names.cpp:686` | — / 1 / 0 | Não | Pin de literal. |
| `polynomial_rules` | `include/symmath/engine/rules.hpp:114` | `src/engine/rules.cpp:619` | — / 1 / 1 | Não | Pin em `engine_*`. |
| `rational_rules` | `include/symmath/engine/rules.hpp:119` | `src/engine/rules.cpp:621` | — / 1 / 1 | Não | Pin em `engine_*`. |
| `rule_delayed` | `include/symmath/engine/definitions.hpp:56` | `src/engine/definitions.cpp:243` | — / 2 / 0 | Não | Pin em `engine_*`. |
| `solve_domain_name` | `include/symmath/localize/names.hpp:519` | `src/localize/names.cpp:795` | — / 1 / 0 | Não | Pin de literal. |
| `solve_status_name` | `include/symmath/localize/names.hpp:533` | `src/localize/names.cpp:814` | — / 4 / 2 | Não | Pin de literal (já exercitado, só fora de `tests/`). |
| `special_function_rules` | `include/symmath/engine/rules.hpp:134` | `src/engine/rules.cpp:631` | — / 0 / 1 | Não | Usado pelo adaptador; pin em `engine_*`. |
| `symbol_of` | `include/symmath/core/symbol.hpp:27` | `src/core/symbol.cpp:11` | — / 1 / 0 | Não | Pin em `core_symbols`. |
| `total_order` | `include/symmath/calculus/differentiate.hpp:202` | `src/calculus/differentiate.cpp:302` | — / 1 / 0 | Não | Pin em `calculus_diff_*`. |
| `transformation_rules` | `include/symmath/engine/rules.hpp:148` | `src/engine/rules.cpp:652` | — / 1 / 0 | Não | Pin em `engine_*`. |
| `truncate_to_order` | `include/symmath/calculus/series.hpp:72` | `src/calculus/series.cpp:922` | — / 1 / 0 | Não | Pin em `calculus_*`. |
| `try_matrix` | `include/symmath/linalg/matrix.hpp:153` | `src/linalg/matrix.cpp:291` | — / 1 / 0 | Não | Pin em `linalg_*`. |
| `vector_add` | `include/symmath/linalg/vector_geometry.hpp:94` | `src/linalg/vector_geometry.cpp:427` | — / 0 / 1 | Não | Usado pelo adaptador; pin em `linalg_vector_geometry`. |
| `vector_sub` | `include/symmath/linalg/vector_geometry.hpp:99` | `src/linalg/vector_geometry.cpp:439` | — / 0 / 1 | Não | Usado pelo adaptador; pin em `linalg_vector_geometry`. |
| `zero_kind_name` | `include/symmath/localize/names.hpp:559` | `src/localize/names.cpp:861` | — / 1 / 0 | Não | Pin de literal. |

### 3.3 Membros de classe sem chamada externa

Busca por `.nome(`, `->nome(` e `::nome(`. 15 nomes únicos sem chamada em tests/examples/ui:

| Membro | Header | Definição | Uso interno em `src/` | Classificação |
|---|---|---|---|---|
| `attributes()` | `include/symmath/core/attributes.hpp:69` | inline no header | — | Sem teste (getter trivial). |
| `base()` | `include/symmath/core/identifier_generator.hpp:36` | inline no header | — | Sem teste (getter trivial). |
| `counter()` | `include/symmath/core/identifier_generator.hpp:41` | inline no header | — | Sem teste (getter trivial). |
| `family()` | `include/symmath/core/expression.hpp:283` | inline no header | — | Sem teste (getter trivial). |
| `from_function` (static) | `include/symmath/linalg/matrix.hpp:60` | `src/linalg/matrix.cpp:118` | Só a definição | Sem teste (fábrica). |
| `from_normalized` (static) | `include/symmath/core/rational_value.hpp:79` | `src/core/rational_value.cpp` | Sim (`src/internal/poly_canon.cpp:217,219`) | Sem teste, **não morto** (uso interno). |
| `gaussian_value` (friend) | `include/symmath/core/gaussian_value.hpp:102` | `src/core/gaussian_value.cpp` | Sim, intensivo (`src/numeric/roots.cpp`, `src/numeric/num_detail.cpp`) | **Não é sem uso**: função livre amigável, chamada sem qualificador. |
| `gcd` (friend) | `include/symmath/core/integer.hpp:374` | `src/core/integer.cpp` | Sim | Idem a `gaussian_value`. |
| `is_exact()` | `include/symmath/core/numeric_facade.hpp:91` | inline no header | Só comentário em `src/core/numeric_core.cpp:96` | Sem teste. |
| `is_generic()` | `include/symmath/solver/solve.hpp:155` | inline no header | — | Sem teste. |
| `is_point()` | `include/symmath/core/interval.hpp:75` | inline no header | — | Sem teste. |
| `neg()` | `include/symmath/core/interval.hpp:99` | `src/core/interval.cpp:83` | Sim (`src/core/interval.cpp:91`) | Sem teste direto, **não morto**. |
| `rules()` | `include/symmath/engine/rules.hpp:88` | inline no header | Sim (`src/engine/rules.cpp:545`) | Sem teste direto, **não morto**. |
| `with_entry` | `include/symmath/linalg/matrix.hpp:116` | `src/linalg/matrix.cpp:161` | Só a definição | Sem teste (fábrica). |
| `node_count_cost` | `include/symmath/algebra/simplify.hpp:87` | `src/algebra/simplify.cpp` | — | Artefato de parse: é o valor inicializador de um campo `ComplexityFunction cost = node_count_cost();`, não um método a testar isoladamente. |

---

## 4. (b) Declarações sem definição: **nenhuma genuína**

A heurística inicial (padrão simples de tipo de retorno) sinalizou 270 nomes livres; todos eram falsos positivos por `const char*`, tipos template (`std::vector<…>`, `std::optional<…>`), assinaturas multilinha ou macros. Após detecção melhorada + inspeção manual, restaram 9 candidatos livres — **todos definidos**:

| Função | Header | Definição encontrada | Observação |
|---|---|---|---|
| `gauss_theorem_paraboloid` | `include/symmath/calculus/vector_ops.hpp:914` | `src/calculus/vector_ops_theorems.cpp:2702` | Assinatura multilinha. |
| `stokes_theorem_paraboloid` | `include/symmath/calculus/vector_ops.hpp:1017` | `src/calculus/vector_ops_theorems.cpp:3171` | Assinatura multilinha. |
| `numeric_origin_of` | `include/symmath/core/numeric_facade.hpp:209` | `src/core/numeric_core.cpp:18` | |
| `solve_linear` | `include/symmath/solver/solve.hpp:235` | `src/solver/solve.cpp:2667` | |
| `sin`, `cos`, `tan`, `arcsin`, `arccos`, `arctan`, `arcsinh`, `arccosh`, `arctanh`, `erf`, `floor`, `ceiling`, `conj`, `sign`, `sinh`, `cosh`, `tanh`, `exp`, `log`, `gamma`, `abs`, `si`, `ei` (23) | `include/symmath/core/expression.hpp:957-1105` | `src/core/expression.cpp:1083-1105` | Gerados por `SYMMATH_FN` (macro em `expression.cpp:1080`). |
| `real`, `complex`, `imaginary`, `integer`, `positive`, `nonzero`, `negative`, `nonnegative` (8) | `include/symmath/core/assumptions.hpp` | `src/core/assumptions.cpp:1132-1139` | Gerados por `SYMMATH_PREDICATE` (macro em `assumptions.cpp:1124`). |
| `RuleResult`, `ZeroKind`, `bool`, `long`, `deprecated` | `engine/rules.hpp:56`, `linalg/solve.hpp:30`, `engine/composition.hpp:35`, `core/complexity.hpp:16`, `engine/patterns.hpp:313` | — | Não são funções: são `using` aliases (`RuleFunction`, `ZeroTest`, `ExpressionPredicate`, `ComplexityFunction`) e um `[[deprecated]]` sobre `match_q` — artefatos do extrator. |

Para membros, os 36 nomes sinalizados pela heurística são construtores/destrutores/`operator=` defaulted fora de linha (`IntegrationResult`, `LimitResult`, `Matrix`, `Rational`, …), aliases `using` e métodos `() const { … }` inline no header (`failed()`, `exact()`, `is_finite()`, `items()`, `rows()`, `valid()`, …). **Nenhum membro ficou sem definição após a inspeção.**

---

## 5. (c) Definições em `src/` sem declaração pública

- **No nível de arquivo: nenhum órfão.** 136/136 `src/**/*.cpp` estão listados em `CMakeLists.txt` (135 no alvo `symmath` + `src/localize/names.cpp` no alvo `symmath_localize`). As 67 headers de `src/**/*.hpp` são detalhes privados (`*_detail.hpp`, `src/internal/*`), com `target_include_directories(symmath PRIVATE src)` — por desenho, não são API.
- **No nível de função: os nomes sem declaração pública são helpers internos**, verificados na amostra: helpers em `namespace {` aninhado (`abs_derivable` em `src/calculus/diff_detail.cpp:279`, `absent_root` em `src/numeric/roots.cpp:80`, `solve_linear_exact` em `src/calculus/integ_detail.cpp:568`, `gosper_solve_linear` em `src/calculus/sum_product.cpp:2795`), construtores de tipos internos (`Node`, `NodeArgsStorage`, `Limbs`) e definições de métodos qualificados `Type::nome()` correspondentes a declarações de classe no header. **Não foi encontrado padrão de “face pública esquecida”** (função em `src/<módulo>/` sem header correspondente, com assinatura pública); se existir, está escondida por colisão de nome com helper interno e exige análise por assinatura, fora do escopo desta varredura por nomes.

---

## 6. (d) Stubs declarados vs implementados

### 6.1 Catálogo `Operation` — 95 entradas, 1 stub

| Item | Evidência |
|---|---|
| `declared_operations()`, `operation_name()`, `operation_is_stub()` | Declarados em `include/symmath/engine/status.hpp:139-153`; definidos em `src/engine/status.cpp:169-187` a partir da fonte única `kOperationRegistry` (com `static_assert` de ordinal). |
| Único stub (`stub == true`) | `Operation::LimitMultivariate` (`src/engine/status.cpp:130`). Definição em `src/calculus/limit.cpp:243-249`: retorna `LimitResult` com `failure = FailureKind::NotSupported` e comentário de GAP documentado. Testado: `tests/calculus_limit_api_test.cpp:176` (espera `NotSupported`) e `tests/noint_multidim_test.cpp:414-416` (`operation_is_stub(LimitMultivariate) == true`). |
| Fail-closed | `operation_is_stub` devolve `true` para valores fora do registro, incluindo a sentinela `OperationCount` (`status.cpp:181-186`); pin em `tests/memory_budget_test.cpp:371-375`. |
| `is_debug_stub_build()` | Sempre `false` (`status.cpp:34`); a própria documentação do header diz “atualmente false”. Não é stub de código, é diagnóstico permanente. |
| `SYMMATH_STUB` | Definida apenas em `include/symmath/core/api.hpp:46`; **nunca usada** em nenhum header/`src/`. Vestígio de convenção, sem efeito. |

### 6.2 `failure_matrix` — diagnóstico, não stub

| Função | Declaração | Definição | Refs |
|---|---|---|---|
| `failure_matrix_lookup` (3 sobrecargas) | `include/symmath/core/failure_matrix.hpp:627,638,647` | `src/core/failure_matrix.cpp:29,36,42` | `tests/core_failure_channels_test.cpp:37`, `tests/core_failure_matrix_test.cpp`, `tests/calculus_*`, `tests/gaussian_foundation_test.cpp`, … |
| `failure_family_name` | `include/symmath/core/failure_matrix.hpp:620` | `src/core/failure_matrix.cpp:23` | `src/localize/names.cpp:2352` e testes via `for_each_*`. |
| `failure_matrix_as_text` | `include/symmath/localize/names.hpp:575` | `src/localize/names.cpp:2348` | Biblioteca `symmath_localize` (não o núcleo). |
| `for_each_failure_matrix_entry`, `failure_matrix_entry_count` | `include/symmath/core/failure_matrix.hpp:663,676` | inline/template no header | `tests/calculus_blocked_cause_test.cpp:47`, `tests/numeric_result_test.cpp:499`, … |

A tabela `kFailureMatrix` tem **207 entradas** (contadas por regex sobre o header; `FailureDetail::None` marca linhas de canal tipado, conforme a regra 4 do próprio header). Nenhuma das 5 funções acima é stub.

---

## 7. Testes e exemplos em disco vs registro

### 7.1 `tests/` — 116 arquivos `.cpp`, 114 registrados

| Origem | Quantidade |
|---|---|
| `*_test.cpp` no disco | 90 |
| `runner_*.cpp` no disco | 21 |
| `tests/ode/**/*.cpp` no disco | 5 (`pins_api`, `oas_logistic`, `oas_riccati`, `oas_domain`, `oas_negative`) |
| Famílias `symmath_add_test_family` (`CMakeLists.txt:409-637`) | 28, com 114 fontes únicas registradas |
| Suites individuais extras (`symmath_add_suite`, linhas 636-647) | 12 — reutilizam os binários `math_algebra`/`math_solver` com filtros diferentes (intencional) |
| `add_test` direto: `alloc_stress`, `support_matrix_generated`, `support_profile_generated` | 3 |
| Helpers header-only (`tests/*.hpp`) | 6 (`harness.hpp`, `case_runner.hpp`, `corpus_suites.hpp`, `expr_parser.hpp`, `localize_util.hpp`, `net_corpus.hpp`) — não são executáveis, por desenho |

**Orfãos de build (2):**

| Arquivo | Situação | Classificação |
|---|---|---|
| `tests/algebra_simplify_rational_test.cpp` (1.558 linhas) | Tem `SYM_MATH_REGISTER("algebra_simplify_rational", "algebra", …)` (linha 1559) mas **não está em `SOURCES`** de `math_algebra`. Balanço de chaves/parênteses OK. | **Órfão de build** — provavelmente omissão na lista de fontes. Adicionar a `math_algebra`. |
| `tests/algebra_trig_identities_test.cpp` (876 linhas) | Tem `SYM_MATH_REGISTER("algebra_trig_identities", "algebra", …)` (linha 877) mas **não está em `SOURCES`**. O arquivo tem `case` fora de `switch` e balanço de chaves −2/parênteses +1, com marcador `REVIEW(defect)[CONFIRMED]` em `fn_double` (linha 27) — **não compilaria**. | **Órfão de build pendente de reparo** — corrigir `fn_double` (adicionar `switch(kind)` + `default: nan`) e só então registrar. Não é código morto: é suíte de goldens trigométrica. |

**Duplicatas:** nenhuma fonte aparece em mais de uma família, exceto `tests/runner_contract_tests.cpp`, usado em **8 famílias** (`math_linalg`, `gaps_refusals`, `engine_guards`, `public_diagnostics_smoke`, `machine_precision`, `inequalities`, `gaussian` + `contract_core`). Isso é intencional: é o driver compartilhado `suite_main`, e cada binário filtra as suítes por `argv`. Os 535 nomes de `ctest -N` são únicos (0 duplicata).

### 7.2 Runners vazios/triviais: nenhum

Os 21 `runner_*.cpp` têm 4–10 linhas e só fazem `return symmath::testing::suite_main(argc, argv);` — o trabalho está nos `*_test.cpp` que se autorregistram via `SYM_MATH_REGISTER` (`tests/harness.hpp:132-134`). `tests/runner_math_ndsolve_accuracy.cpp` (4 linhas, 0 `check(`) é o caso extremo da heurística, mas é idêntico em estrutura aos demais. A contagem de `check(` por arquivo subestima suítes data-driven (`integration_frontier_test.cpp`: 503 formas; `integration_campaign_test.cpp` idem). **Nenhum arquivo de teste foi classificado como vazio/trivial.**

### 7.3 Exemplos — 10 em disco, 9 registrados, 1 órfão

Registrados (9): `api_tour` (manual, `CMakeLists.txt:350,358`) + 8 via `symmath_add_example` (linhas 363-370): `quartic_oscillator`, `embedded_min`, `wolfram_recipes`, `physics_throw`, `demo_solve_verify`, `demo_integral_quadrature`, `demo_limit_two_routes`, `demo_ode_adaptive` — todos com `TEST`, logo entram no CTest.

**Órfão (1):**

| Arquivo | Situação | Classificação |
|---|---|---|
| `examples/transcendent_digits.cpp` (134 linhas) | `main` calcula `pi_ok && e_ok` e retorna `0`/`1` (linha 134), mas não há `symmath_add_example` nem `add_test`. | **Órfão de build** — registrar como exemplo com `TEST` (como os demais `demo_*`) ou documentar como material offline. |

Nota: os exemplos registrados só validam **exit code** no CTest (nenhum `FAIL_REGULAR_EXPRESSION`); `api_tour`, `quartic_oscillator` e `wolfram_recipes` imprimem sem `check(` — são tours, não testes de asserção. Os 4 `demo_*` computam um `ok` interno e retornam `0`/`1`.

### 7.4 `ctest -N` e `ui/` — 535 testes, conferência cruzada

| Bloco | Quantidade | Origem |
|---|---|---|
| Raiz (exemplos + famílias + suites individuais + `alloc_stress` + 2 gerados) | 52 (Testes #1–#52) | `CMakeLists.txt` |
| `ui/` não-corpus | 15 (#53–#77) | `ui/CMakeLists.txt`: 11 `smu_test` C (`test_parser`…`test_regressions_c31`) + 4 `smu_adapter_test` C++ (`test_regressions_c45`, `test_universal_expr`, `test_session_expansion`, `test_roundtrip_pretty`) |
| `ui/` corpus REPL | 458 (#78–#535) | `file(GLOB … tests/repl_corpus/*.in.txt)` em `ui/CMakeLists.txt:428` — confere com 458 `.in.txt` no disco. |
| **Total** | **535** | Nomes únicos: 535. |

`ui/tests/` no disco tem 15 arquivos (`*.c`/`*.cpp` + `harness.h` + `test_adapter_main.cmake`); os 15 executáveis acima os cobrem. `ui/examples/demo.c` vira `smu_demo` (sem `add_test`, é ferramenta manual). Nenhum arquivo de teste `ui/` ficou fora do `ui/CMakeLists.txt` (a lista de 11+4 foi conferida nome a nome).

---

## 8. Classificação agregada (não confundir “sem teste” com “morto”)

| Classificação | Quantidade | Itens |
|---|---|---|
| **Sem teste** (funções livres, nenhuma referência) | 5 | `at_depth`, `every_level`, `finite_sum_status_name`, `laplace_refusal_name`, `property_name` (§3.1). |
| **Sem teste em `tests/`** (mas com uso em exemplos/ui) | 37 | Tabela §3.2. Risco baixo: a maioria é vitrine ou uso real pelo adaptador. |
| **Sem chamada externa** (membros) | 15 nomes | §3.3; vários usados internamente em `src/` (`from_normalized`, `neg`, `rules`, `gaussian_value`, `gcd`). |
| **Stub intencional** | 1 operação | `LimitMultivariate` → `NotSupported` documentado; único `true` no catálogo. |
| **Órfão de build** | 3 arquivos | `algebra_simplify_rational_test.cpp`, `algebra_trig_identities_test.cpp` (com reparo pendente), `examples/transcendent_digits.cpp`. |
| **Candidato morto** | **0 confirmados** | Nenhuma função pública com definição + zero referências + zero uso interno foi confirmada. Remover qualquer face pública exige decisão de API (freeze/append-only), não evidência desta varredura. |

---

## 9. Recomendações (priorizadas, sem ação neste relatório)

1. **Registrar os 2 testes órfãos**: corrigir `fn_double` em `tests/algebra_trig_identities_test.cpp` (switch + default) e adicionar os dois arquivos a `math_algebra` em `CMakeLists.txt`. Confirmar em reconfiguração que o aviso de `CMakeLists.txt:682-693` some.
2. **Registrar `examples/transcendent_digits.cpp`** via `symmath_add_example(… TEST …)`, como os demais exemplos.
3. **Promover os 42 nomes “sem teste em `tests/`”** a pins: as 5 sem nenhuma referência primeiro, depois os `*_name` (pin de literal é barato) e as fábricas `LevelSpec`. Ou, se a política for “vitrine em `api_tour` basta”, registrar explicitamente essa exceção para não reabrir o achado.
4. **Não remover** nenhuma das faces listadas em §3 sem decisão de API: todas têm definição e papel simétrico a faces testadas; a evidência disponível é de lacuna de teste, não de código morto.
5. **Não “corrigir” `LimitMultivariate`** como stub a remover: é ausência honesta nomeada, já pinada. Implementá-lo é tarefa matemática (existência simultânea), não de limpeza.
6. Se o escopo futuro for por assinatura (não por nome), repetir a varredura com casamento de assinatura header↔`src/` — esta auditoria é deliberadamente name-level (§1, limitação 1).

---

*Gerado por varredura somente-leitura (scripts em `/tmp`, fora do repo). Nenhum arquivo de código, teste ou build foi alterado; o único arquivo criado é este relatório.*
