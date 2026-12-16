cmake_minimum_required(VERSION 3.16)
project(symmath VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Opções de build ---------------------------------------------------------
# O modo embarcado troca o mecanismo de erro (exceção -> trap) e compacta o link; nenhum dos dois
# muda a API pública, apenas como entrada inválida se manifesta em tempo de execução.
# Requisito do projeto: exception-free por OBRIGATÓRIO. Exceções existem apenas como opção de
# diagnóstico em host (SYMMATH_ALLOW_EXCEPTIONS); no caminho embarcado a entrada inválida vira trap
# (abort ou gancho SYMMATH_TRAP da plataforma).
option(SYMMATH_ALLOW_EXCEPTIONS
       "Habilita lançamentos para diagnóstico em host (NÃO é o caminho embarcado)" OFF)

if(NOT SYMMATH_ALLOW_EXCEPTIONS)
  set(SYMMATH_NO_EXCEPTIONS ON)
else()
  set(SYMMATH_NO_EXCEPTIONS OFF)
endif()
option(SYMMATH_EMBEDDED_FLAGS
       "-ffunction-sections/-fdata-sections + --gc-sections (~40%% menos binário)" OFF)
option(SYMMATH_NO_IO
       "Remove operator<< dos headers: saida só por format_into (perfil ESP32, sem iostream)" OFF)
option(SYMMATH_EMBEDDED_PROFILE
       "Perfil completo de flash para ESP32: flags de codigo pequeno + gc-sections" OFF)
option(SYMMATH_STRICT_CHECKS
       "Roda clang-tidy com baseline no ctest (~12 s; use antes de push)" OFF)
option(SYMMATH_SANITIZED_WSL
       "Registra o teste de sanitização ASan/UBSan/LSan no WSL" OFF)
# Build de INVESTIGACAO: coletor de tracing estruturado (TRACE_STEP). OFF = release/shipped:
# a macro compila a nada, custo zero (docs/trace_design.md).
option(SYMMATH_TRACE
       "Build de diagnostico: coleta passos de derivacao via trace_drain() (nao e o caminho embarcado)" OFF)
# Builds de DESENVOLVIMENTO/TESTES em host: otimiza SÓ os TUs da biblioteca. Medição desta sessão
# (docs/build_performance.md): a lib em -O0 deixa os testes simbólicos pesados em dezenas de segundos;
# -O2 só na lib derruba esse tempo sem tocar TUs de teste. O CAMINHO EMBARCADO nunca usa isto:
# SYMMATH_EMBEDDED_PROFILE mantém seu próprio perfil de tamanho (regra HY-03) e esta opção é ignorada
# quando ele está ligado. Semântica do produto inalterada; suite 100% verde medido.
option(SYMMATH_DEV_OPT
       "Host/dev: compila a lib com -O2 (testes mais rápidos); ignorado no perfil embarcado" OFF)
# Cache de compilação entre build-dirs distintos: cada agente costuma criar um build-dir novo e
# recompilar os mesmos ~113 TUs do zero. Com ccache encontrado, os objetos são herdados do cache
# (medido: build da lib ~9 s com hits contra ~35-40 s sem). Degrada silenciosamente para compile
# direto se o launcher não existir (ou se o usuário passar -DSYMMATH_CCACHE_EXECUTABLE=/caminho/
# absoluto — em instalações winget o binário pode NÃO estar no PATH).
# IMPORTANTE (medido): o ccache só acerta entre build-dirs distintos com a config da máquina
# ajustada (`base_dir` + `hash_dir=false`; padrão true mete o nome do build-dir na chave e todo
# dir novo erra cache). Rode UMA vez `bash tools/setup_ccache.sh` — explica o que muda e como
# reverter (docs/build_performance.md §ccache). Wrapper por-build-dir foi testado e descartado:
# o mingw32-make mangia aspas/barra ao invocar script .sh.
option(SYMMATH_CCACHE
       "Use ccache como compiler launcher se encontrado; sem ele, degrada silenciosamente" OFF)
if(SYMMATH_CCACHE)
  if(SYMMATH_CCACHE_EXECUTABLE)
    find_program(SYMMATH_CCACHE_PROGRAM ${SYMMATH_CCACHE_EXECUTABLE} NO_DEFAULT_PATH)
  else()
    find_program(SYMMATH_CCACHE_PROGRAM NAMES ccache)
  endif()
  if(SYMMATH_CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${SYMMATH_CCACHE_PROGRAM}")
    message(STATUS "ccache ativo: ${SYMMATH_CCACHE_PROGRAM} (rode tools/setup_ccache.sh uma vez para hits entre build-dirs)")
  else()
    message(STATUS "ccache NAO encontrado — compilando direto (degradacao silenciosa)")
  endif()
endif()

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(symmath
  src/core/expression.cpp
  src/core/nodes.cpp
  src/core/symbol.cpp
  src/core/constants.cpp
  src/core/attributes.cpp
  src/core/assumptions.cpp
  src/core/identifier.cpp
  src/core/identifier_generator.cpp
  src/core/integer.cpp
  src/core/numeric_value.cpp
  src/core/rational_value.cpp
  src/core/trap.cpp
  src/internal/embedded_eh_shim.cpp
  src/core/format.cpp
  src/core/head.cpp
  src/core/complexity.cpp
  src/core/equivalence.cpp
  src/internal/poly_canon.cpp
  src/internal/fn_catalog.cpp
  src/internal/notable_angles.cpp
  src/internal/trig_identities.cpp
  src/core/node_invariants.cpp
  src/algebra/expand.cpp
  src/algebra/factor.cpp
  src/algebra/expand_factor_detail.cpp
  src/algebra/simplify.cpp
  src/algebra/simplify_detail.cpp
  src/algebra/rational.cpp
  src/algebra/polynomial.cpp
  src/algebra/trigonometric.cpp
  src/algebra/complex.cpp
  src/algebra/structural.cpp
  src/engine/composition.cpp
  src/engine/definitions.cpp
  src/engine/limits.cpp
  src/engine/patterns.cpp
  src/engine/rules.cpp
  src/engine/status.cpp
  src/engine/traversal.cpp
  src/engine/term_apply.cpp
  src/calculus/differentiate.cpp
  src/calculus/diff_detail.cpp
  src/calculus/integrate.cpp
  src/calculus/limit.cpp
  src/calculus/limit_detail.cpp
  src/calculus/series.cpp
  src/calculus/calc_detail.cpp
  src/calculus/integ_detail.cpp
  src/calculus/integ_radical.cpp
  src/calculus/integ_trigpow.cpp
  src/calculus/integ_closure.cpp
  src/solver/solve.cpp
  src/solver/numeric.cpp
  src/core/failure.cpp
  src/core/index.cpp
  src/internal/text.cpp
  src/internal/node_build.cpp
  src/internal/walk.cpp
  src/internal/trace.cpp
  src/internal/sqrt_detail.cpp   # [D6-move] shared exact-sqrt primitives (pure relocation from solver)
  src/internal/stack_budget.cpp
  src/linalg/matrix.cpp
  src/linalg/solve.cpp
  src/linalg/eigen.cpp
  src/linalg/linear_programming.cpp
  src/linalg/lp_detail.cpp
  src/internal/rat_detail.cpp
  src/solver/solve_detail.cpp
  src/solver/cardano_detail.cpp
  src/solver/trig_solve.cpp
  src/solver/ode_exact.cpp
  src/solver/ode_special.cpp
  src/numeric/value.cpp
  src/numeric/roots.cpp
  src/numeric/integrate.cpp
  src/numeric/sum.cpp
  src/numeric/ode.cpp
  src/numeric/optimize.cpp
  src/numeric/num_detail.cpp
)

target_include_directories(symmath PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(symmath PUBLIC cxx_std_17)

# A definição viaja com o alvo: quem inclui os headers precisa saber qual modo está compilado.
target_compile_definitions(symmath PUBLIC
  $<$<BOOL:${SYMMATH_NO_EXCEPTIONS}>:SYMMATH_NO_EXCEPTIONS>
  # Perfil embarcado: nem o header declara stream, então nenhum TU puxa iostream por engano.
  $<$<BOOL:${SYMMATH_NO_IO}>:SYMMATH_NO_IO>
  # Toggle de tracing: viaja com o alvo para que testes/consumidores vejam os mesmos modo compilado.
  $<$<BOOL:${SYMMATH_TRACE}>:SYMMATH_TRACE=1>)

if(SYMMATH_NO_EXCEPTIONS AND NOT MSVC)
  # Sem unwind tables nem typeinfo: são os ~15% de .eh_frame/.gcc_except_table medidos com bloaty.
  target_compile_options(symmath PUBLIC -fno-exceptions -fno-rtti)
elseif(SYMMATH_NO_EXCEPTIONS AND MSVC)
  target_compile_options(symmath PUBLIC /GR-)
endif()

# Dev-opt SÓ na biblioteca (PRIVATE): TU de teste/examples seguem nas flags do build-type;
# somente os objetos de symmath ganham -O2/-O3. Perfil embarcado fica intocado.
if(SYMMATH_DEV_OPT AND NOT SYMMATH_EMBEDDED_PROFILE)
  if(MSVC)
    target_compile_options(symmath PRIVATE /O2)
  else()
    target_compile_options(symmath PRIVATE -O2)
  endif()
endif()

# --- Executáveis ------------------------------------------------------------
# EMBED-EXAMPLES-GUARD: exemplos que imprimem são artefatos HOST — o perfil EMBEDDED define
# SYMMATH_NO_IO por construção (option :24, propagada :126) e "examples fora do profile mínimo" é
# verdade estrutural, não disfarce de demo silencioso. O antigo symmath_demo (examples/demo.cpp,
# que quebrava sob NO_IO via operator<< para Rational) foi FUNDIDO em symmath_api_tour — alvo único
# de tour executável, medido OK sob os quatro flags canônicos HY-03 porque usa só format/std::string.
# Não readmitir um exemplo host-only ao profile embarcado sem reescrever sua saída.
add_executable(symmath_api_tour examples/api_tour.cpp)
target_link_libraries(symmath_api_tour PRIVATE symmath)
# Smoke test do tour: documentação viva que também valida que a superfície responde sem crash.
add_test(NAME api_tour COMMAND symmath_api_tour)

# Exemplo de física: formulação do problema + conferência externa da resposta
add_executable(quartic_oscillator examples/quartic_oscillator.cpp)
target_link_libraries(quartic_oscillator PRIVATE symmath)

add_executable(embedded_min examples/embedded_min.cpp)
target_link_libraries(embedded_min PRIVATE symmath)

add_executable(wolfram_recipes examples/wolfram_recipes.cpp)
target_link_libraries(wolfram_recipes PRIVATE symmath)

add_executable(physics_throw examples/physics_throw.cpp)
target_link_libraries(physics_throw PRIVATE symmath)

# Demos de uso real (missão "simplificar"): fluxos completos verificados dentro do próprio
# executável (rc != 0 se qualquer conferência falhar) — registrados no ctest como demo_*.
# HOST-ONLY por construção (imprimem): NÃO entram nos loops de perfil embarcado abaixo.
add_executable(demo_solve_verify examples/demo_solve_verify.cpp)
target_link_libraries(demo_solve_verify PRIVATE symmath)
add_test(NAME demo_solve_verify COMMAND demo_solve_verify)

add_executable(demo_integral_quadrature examples/demo_integral_quadrature.cpp)
target_link_libraries(demo_integral_quadrature PRIVATE symmath)
add_test(NAME demo_integral_quadrature COMMAND demo_integral_quadrature)

add_executable(demo_limit_two_routes examples/demo_limit_two_routes.cpp)
target_link_libraries(demo_limit_two_routes PRIVATE symmath)
add_test(NAME demo_limit_two_routes COMMAND demo_limit_two_routes)

add_executable(demo_ode_adaptive examples/demo_ode_adaptive.cpp)
target_link_libraries(demo_ode_adaptive PRIVATE symmath)
add_test(NAME demo_ode_adaptive COMMAND demo_ode_adaptive)

enable_testing()
# [INFRA-TEST-SPEED] Alvos de teste POR FAMÍLIA/MÓDULO: cada família SYM_MATH_REGISTER linka em seu
# próprio executável, registrado via add_test sob o MESMO nome ctest histórico — os seletores
# `ctest -R <family>` permanecem válidos (Test Execution Efficiency Directive + CTest Obligation:
# seleção sempre pelo ctest; nenhum runner bespoke). Editar um arquivo do módulo M recompila/
# relinca SOMENTE o executável de M; a suíte completa fica reservada ao portão periódico
# (protocolo de dois níveis inalterado).
set(SYMMATH_MODULE_TEST_TARGETS
    symmath_contract_api_shape
    symmath_contract_usage_scenarios
    symmath_contract_physics_scenarios
    symmath_contract_core
    symmath_math_algebra
    symmath_math_engine
    symmath_math_calculus
    symmath_math_solver
    symmath_math_adversarial
    symmath_math_linalg
    symmath_math_cross_domain)
# Alvo `check`: roda a suíte em paralelo sem exigir flag no comando. Cada teste paga ~0,4 s só de
# inicialização de processo, então paralelizar vale mais que otimizar qualquer teste individual.
# (CTestConfig.cmake NÃO seria lido em execução local — só em fluxo CDash — por isso o alvo.)
# O padrão acompanha a máquina (núcleos lógicos), com piso 4: nproc=20 medido nesta máquina deu
# suíte inteira em 67 s (-j20) contra teto dominado pelos 3 alvos monolíticos; jobs altos demais
# só contendem RAM/CPU nos bins pesados. Overrides explícitos no cache resistem a reconfigure.
cmake_host_system_information(RESULT SYMMATH_NCORES QUERY NUMBER_OF_LOGICAL_CORES)
if(NOT DEFINED CHECK_JOBS)
  if(SYMMATH_NCORES GREATER 4)
    set(SYMMATH_DEFAULT_CHECK_JOBS ${SYMMATH_NCORES})
  else()
    set(SYMMATH_DEFAULT_CHECK_JOBS 4)
  endif()
  set(CHECK_JOBS ${SYMMATH_DEFAULT_CHECK_JOBS} CACHE STRING
      "Número de testes simultâneos no alvo check")
endif()
add_custom_target(check
                COMMAND ${CMAKE_CTEST_COMMAND} -j${CHECK_JOBS}
                DEPENDS ${SYMMATH_MODULE_TEST_TARGETS} physics_throw wolfram_recipes quartic_oscillator symmath_api_tour
                WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
                COMMENT "Rodando a suíte com $CHECK_JOBS jobs em paralelo",
                USES_TERMINAL)


# A suíte de CONTRATOS compila nos DOIS modos: as verificações de entrada inválida usam EXPECT_REJECT,
# que mede o lançamento quando há exceção e registra a limitação quando não há.
#
# [INFRA-TEST-SPEED] SPLIT por grupo ctest histórico (antes: um executável consolidado único,
# missão "simplificar"). Os grupos mantêm seus nomes de ctest (`contract_<grupo>`); cada executável
# leva o main genérico (runner_contract_tests.cpp) + apenas os TUs daquele grupo, que seguem se
# autorregistrando via SYM_MATH_REGISTER em tests/harness.hpp (filtro argv = nome do grupo).
add_executable(symmath_contract_api_shape
  tests/runner_contract_tests.cpp
  tests/api_shape_test.cpp)
target_link_libraries(symmath_contract_api_shape PRIVATE symmath)
add_test(NAME contract_api_shape COMMAND symmath_contract_api_shape api_shape)
set_tests_properties(contract_api_shape PROPERTIES
                     FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_contract_usage_scenarios
  tests/runner_contract_tests.cpp
  tests/usage_scenarios_test.cpp)
target_link_libraries(symmath_contract_usage_scenarios PRIVATE symmath)
add_test(NAME contract_usage_scenarios COMMAND symmath_contract_usage_scenarios usage_scenarios)
set_tests_properties(contract_usage_scenarios PROPERTIES
                     FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_contract_physics_scenarios
  tests/runner_contract_tests.cpp
  tests/physics_scenarios_test.cpp)
target_link_libraries(symmath_contract_physics_scenarios PRIVATE symmath)
add_test(NAME contract_physics_scenarios COMMAND symmath_contract_physics_scenarios physics_scenarios)
set_tests_properties(contract_physics_scenarios PROPERTIES
                     FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Grupo core: as nove camadas-core/history tsv (inclui output_serialization_c36, família "core").
add_executable(symmath_contract_core
  tests/runner_contract_tests.cpp
  tests/core_expression_test.cpp
  tests/core_symbols_test.cpp
  tests/core_numbers_test.cpp
  tests/core_context_test.cpp
  tests/core_format_test.cpp
  tests/core_integrity_test.cpp
  tests/core_stack_budget_test.cpp
  tests/core_foundation_c30_test.cpp   # [cases-c30] camada-core tsv ciclo-30 (aditivo)
  tests/output_serialization_c36_test.cpp)   # [cases-c36] output/serialization layer tsv cycle-36 (additive)
target_link_libraries(symmath_contract_core PRIVATE symmath)
add_test(NAME contract_core COMMAND symmath_contract_core core)
set_tests_properties(contract_core PROPERTIES
                     FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check ${SYMMATH_MODULE_TEST_TARGETS})

# CENÁRIOS MATEMÁTICOS: [INFRA-TEST-SPEED] os 16 binários module_* historically colapsaram em um
# executável único; o split por família (SYM_MATH_REGISTER families) devolve UM executável POR
# FAMÍLIA, registrado sob o MESMO nome ctest (`math_<família>`). Uma mudança de poucas linhas em
# um módulo recompila/relinca só o executável daquele módulo.
add_executable(symmath_math_algebra
  tests/runner_math_tests.cpp
  tests/algebra_expand_factor_test.cpp
  tests/algebra_simplify_rational_test.cpp
  tests/algebra_trig_structural_test.cpp
  tests/algebra_trig_identities_test.cpp
  tests/algebra_part_substitute_c27_test.cpp)
target_link_libraries(symmath_math_algebra PRIVATE symmath)
add_test(NAME math_algebra COMMAND symmath_math_algebra algebra)
set_tests_properties(math_algebra PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_math_engine
  tests/runner_math_tests.cpp
  tests/engine_matching_test.cpp
  tests/engine_rewriting_test.cpp
  tests/engine_runtime_test.cpp)
target_link_libraries(symmath_math_engine PRIVATE symmath)
add_test(NAME math_engine COMMAND symmath_math_engine engine)
set_tests_properties(math_engine PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_math_calculus
  tests/runner_math_tests.cpp
  tests/calculus_derivative_limit_test.cpp
  tests/internal_fn_catalog_test.cpp
  tests/calculus_integral_series_test.cpp
  tests/deriv_limit_pegadinhas_test.cpp
  tests/series_limits_c35_test.cpp   # [cases-c35] deltas séries/convergência tsv ciclo-35 (aditivo)
  tests/sr14_pow_reciprocal_flip_test.cpp   # [SR-14] flip Pow(base,-k) split-reciprocal (prod-change)
  tests/calculus_coverage_series_limits_test.cpp)
target_link_libraries(symmath_math_calculus PRIVATE symmath)
add_test(NAME math_calculus COMMAND symmath_math_calculus calculus)
set_tests_properties(math_calculus PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_math_solver
  tests/runner_math_tests.cpp
  tests/numeric_solver_test.cpp
  tests/numeric_layer_c33_test.cpp   # [cases-c33] camada-numérica tsv ciclo-33 (aditivo)
  tests/numeric_layer_c34_test.cpp   # [cases-c34] superfícies-residuais tsv ciclo-34 (aditivo)
  tests/solver_solve_test.cpp
  tests/solver_systems_multi_test.cpp
  tests/solver_ode_exact_test.cpp
  tests/solver_quartic_factor_test.cpp
  tests/special_functions_test.cpp
  tests/solver_funnel_c29_test.cpp)   # [cases-c27..c29] tsvs ciclos 27-29 (aditivo)
target_link_libraries(symmath_math_solver PRIVATE symmath)
add_test(NAME math_solver COMMAND symmath_math_solver solver)
set_tests_properties(math_solver PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_math_adversarial
  tests/runner_math_tests.cpp
  tests/equivalence_100_test.cpp
  tests/pegadinhas_20_test.cpp
  tests/oracle_sound_c28_test.cpp)
target_link_libraries(symmath_math_adversarial PRIVATE symmath)
add_test(NAME math_adversarial COMMAND symmath_math_adversarial adversarial)
set_tests_properties(math_adversarial PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_math_linalg
  tests/runner_math_tests.cpp
  tests/linalg_test.cpp)
target_link_libraries(symmath_math_linalg PRIVATE symmath)
add_test(NAME math_linalg COMMAND symmath_math_linalg linalg)
set_tests_properties(math_linalg PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_executable(symmath_math_cross_domain
  tests/runner_math_tests.cpp
  tests/cross_domain_test.cpp
  tests/domain_composto_test.cpp
  tests/integration_pair_suites_test.cpp)
target_link_libraries(symmath_math_cross_domain PRIVATE symmath)
add_test(NAME math_cross_domain COMMAND symmath_math_cross_domain cross_domain)
set_tests_properties(math_cross_domain PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check ${SYMMATH_MODULE_TEST_TARGETS})

# Goldens do canal de tracing: so existem no build-diagnostico (-DSYMMATH_TRACE=ON), como
# STRICT_CHECKS fora da execucao diaria. Verificam PASSOS, nao só resultados finais.
if(SYMMATH_TRACE)
  add_executable(trace_steps_test tests/trace_steps_test.cpp)
  target_link_libraries(trace_steps_test PRIVATE symmath)
  add_test(NAME trace_steps COMMAND trace_steps_test)
endif()

# Testes de física/mathematics como consumidor externo agora vivem nos alvos por grupo
# symmath_contract_physics_scenarios (ver bloco acima).

# [INFRA-TEST-SPEED] O split familiar substitui a consolidação anterior: cada arquivo de teste
# segue existente em tests/ (layout achatado, ver CONVENTIONS §7) e se autorregistra
# (SYM_MATH_REGISTER), mas agora linka no executável DA SUA FAMÍLIA (tabela acima). O portão de
# tamanho (module_budget --check) continua medindo os OBJETOS DA BIBLIOTECA por módulo do
# manifesto — nada ali muda com o split dos executáveis.

# --- Rede de testes da missão "rede" -------------------------------------------------------
#
# Frentes 1/3/5 (suítes C++ diretas: regressão dos achados, propriedades matemáticas, funções
# abstratas) viraram o binário consolidado symmath_net_regression; as frentes JSON Lines foram
# migradas para tabelas C++ (net_corpus.hpp). NENHUM destes alvos entra no alvo embarcado
# (embedded_min) nem nos portões de módulo.
add_executable(symmath_net_regression
  tests/runner_net_regression.cpp
  tests/corpus_suites_test.cpp
  tests/failures_regression_test.cpp
  tests/properties_test.cpp
  tests/abstract_functions_net_test.cpp)
target_link_libraries(symmath_net_regression PRIVATE symmath)
add_test(NAME net_regressions COMMAND symmath_net_regression regressions)
set_tests_properties(net_regressions PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
# Corpus tabelado (tests/net_corpus.hpp): uma entrada ctest para as seis famílias históricas
# (equivalence/solve/calculus/series/algebra/holdout) — o executável seleciona pelo filtro "corpus".
add_test(NAME net_corpus COMMAND symmath_net_regression corpus)
set_tests_properties(net_corpus PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_net_regression)

# Corpus migrados: os seis runners run_<area>_net e o foreach SYMMATH_NET_AREAS desapareceram —
# os casos vivem em tests/net_corpus.hpp (tabela C++ canônica, sem SYMMATH_NET_DATA_DIR).

# Verificador EXTERNO independente (SymPy/mpmath >=50 dígitos): ÚNICO gate de verificação externa —
# roda o binário consolidado em --emit (todas as famílias das tabelas C++) e julga todas as linhas.
# Sai não-zero se houver DEFECT ou expectativa-ruim; GAP/UNKNOWN são reportados sem falhar
# (ausência é comportamento legítimo da casa). Antes eram seis runners JSONL; hoje há UMA tabela
# canônica em tests/net_corpus.hpp e UM caminho de emissão.
# BASH_EXECUTABLE precisa ser descoberto ANTES do if abaixo: num configure FRESCO a variável
# ainda estaria vazia e o teste nunca seria registrado (silenciosamente consertado só no segundo
# configure, quando o find_program daqui embaixo já populou o cache — bug observado em configure limpo).
find_program(BASH_EXECUTABLE bash)
find_program(PY_VERIFY_EXECUTABLE NAMES python3 python)
if(BASH_EXECUTABLE AND PY_VERIFY_EXECUTABLE)
  add_test(NAME net_external_verify
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/audit/net_verifiers.sh
                   $<TARGET_FILE:symmath_net_regression>
                   ${PY_VERIFY_EXECUTABLE}
                   ${CMAKE_SOURCE_DIR}/tools/audit/verify_net_cases.py)
endif()

# Cheques de consistência doc/API: apêndice D regenerado e todo símbolo público exercitado.
# (BASH_EXECUTABLE já foi descoberto acima, antes do bloco net_external_verify.)
if(BASH_EXECUTABLE)
  add_test(NAME api_docs_inventory
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/regen_api_inventory.sh --check)
  # [OBS-TRACE-LINALG] gate: flag OFF evapora os args de TRACE_STEP — sem este gate um call site
  # mal tipado do canal de trace nunca e exercitado pelo ctest diario (defeito nasceu assim).
  add_test(NAME trace_gate
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/trace_gate.sh ${CMAKE_SOURCE_DIR})
  set_tests_properties(trace_gate PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  add_test(NAME api_surface_signatures
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/gen_api_surface.sh --check)
  # Análise estática custa ~12 s por varredura completa; fica fora da execução diária e
  # roda explicitamente (-DSYMMATH_STRICT_CHECKS=ON ou tools/static_analysis.sh).
  if(SYMMATH_STRICT_CHECKS)
    add_test(NAME static_analysis_baseline
             COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/static_analysis.sh)
    set_tests_properties(static_analysis_baseline
                         PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  endif()
  add_test(NAME physics_example COMMAND physics_throw)
  # Programa minimo de consumo: exercita o caminho sem iostream e serve de medidor de flash.
  add_test(NAME embedded_min COMMAND embedded_min)
  #Politica de tamanho (decisao registrada): o portao global de flash foi REMOVIDO; a disciplina
  #agora e absoluta por modulo � tools/module_budget.sh --check mede cada modulo em build-embed
  #com teto de MAX_KB KiB (padrao 200). O script size_budget.sh permanece como ferramenta de
  #medicao manual, fora do ctest.
  # Receita traduzida de sessoes Wolfram: roda como teste porque a SAIDA e parte do contrato
  # (declara o que e esqueleto em vez de esconder).
  add_test(NAME wolfram_recipes COMMAND wolfram_recipes)
  add_test(NAME quartic_oscillator COMMAND quartic_oscillator)
  add_test(NAME api_symbol_coverage
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/api_coverage.sh)
  # Marca de superfície pública: o que o usuário consome precisa ser visível no CÓDIGO, não só
  # nos apêndices gerados (é o que ferramenta externa consegue rastrear).
  add_test(NAME api_public_markers
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/mark_api.sh --check)
  # Fronteira da borda textual: formatação vive só em src/internal/text.cpp.
  add_test(NAME text_boundary
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_text_boundary.sh)
  # Portões estruturais: orçamento por módulo (<= MAX_SHARE% do total) e comprimento de função
  # (>30 linhas = violação; >15 = aviso). Debt conhecido vive nas baselines ao lado dos scripts.
  add_test(NAME module_budget
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/module_budget.sh --check)
  set_tests_properties(module_budget PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(NAME function_length
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/function_length.py --check)
    set_tests_properties(function_length PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  endif()
  set_tests_properties(api_docs_inventory api_surface_signatures api_symbol_coverage
                       api_public_markers text_boundary
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

  # Sanitização real só existe em Linux; opt-in para não encarecer a execução diária.
  if(SYMMATH_SANITIZED_WSL)
    add_test(NAME sanitize_wsl COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/sanitize_wsl.sh)
    set_tests_properties(sanitize_wsl PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  endif()
endif()

# gc-sections só tem efeito depois que os alvos existem.
if(SYMMATH_EMBEDDED_FLAGS)
  target_compile_options(symmath PUBLIC -ffunction-sections -fdata-sections)
  foreach(target IN ITEMS symmath_api_tour physics_throw embedded_min
                          wolfram_recipes quartic_oscillator ${SYMMATH_MODULE_TEST_TARGETS})
    if(TARGET ${target})
      target_link_options(${target} PRIVATE "-Wl,--gc-sections")
    endif()
  endforeach()
endif()

# Tabela de símbolos não vai para flash: em COFF ela ocupa mais que o próprio código (medição: 155 KB
# de arquivo, 69 KB de seções). O perfil embarcado produz `.stripped` ao lado de cada alvo porque é
# ESSA medida que representa o que caberia no ESP32 — reportar o arquivo bruto superestima em ~2x.
find_program(STRIP_TOOL strip)
if(SYMMATH_EMBEDDED_PROFILE AND STRIP_TOOL)
  foreach(target IN ITEMS symmath_api_tour physics_throw embedded_min
                          wolfram_recipes quartic_oscillator ${SYMMATH_MODULE_TEST_TARGETS})
    if(TARGET ${target})
      add_custom_command(TARGET ${target} POST_BUILD
                         COMMAND ${STRIP_TOOL} --strip-all "$<TARGET_FILE:${target}>"
                                 -o "$<TARGET_FILE_DIR:${target}>/${target}.stripped${CMAKE_EXECUTABLE_SUFFIX}"
                         COMMENT "gerando ${target}.stripped (é este o número que cabe em flash)")
    endif()
  endforeach()
endif()

# Perfil embarcado completo (ESP32): reúne o que reduz flash sem alterar comportamento observável.
#
# Cada flag é decisão de tamanho, não preferência:
#   -fno-threadsafe-statics          remove proteção de inicialização estática por chamada (alvo single-thread);
#   -fno-ident                      corta a seção .comment com identidade do compilador;
#   -fno-asynchronous-unwind-tables / -fno-unwind-tables: sem exceções, tabela de desempilhamento é peso morto;
#   -fno-enforce-eh-specs           nada a verificar quando não há lançamentos.
# Semântica inalterada; muda apenas o que o linker conserva.
if(SYMMATH_EMBEDDED_PROFILE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  # SYMMATH_NO_LIBC_FLOAT tira o snprintf de conversão de float: sem ele, __gdtoa e a família
  # __pformat_emit_* (~10 KB no binário medido) deixam de ser puxadas para o firmware. Fora do intervalo
  # coberto por aritmética inteira o formatador passa a devolver "não sei" em vez de imprimir dígito.
  target_compile_options(symmath PUBLIC
    -fno-threadsafe-statics -fno-ident -fno-asynchronous-unwind-tables -fno-unwind-tables
    -DSYMMATH_NO_LIBC_FLOAT
    $<$<BOOL:${SYMMATH_NO_EXCEPTIONS}>:-fno-enforce-eh-specs>)
  # Shim EH de link sob NO_EXCEPTIONS: força a resolução de __cxa_demangle ANTES do archive da
  # libstdc++, para que src/internal/embedded_eh_shim.cpp (definição forte) vença cp-demangle.o.
  # Medido (EMBED-EST, docs/size_ledger.md §9.9): −58.880 B nos DOIS binários estáticos
  # (embedded_min 230414→171534; api_tour 983566→924686). Sem o -Wl,-u o membro do shim nem entra
  # no link (archive só é escavado sob demanda). Reversão completa = remover este flag + o shim.
  if(SYMMATH_NO_EXCEPTIONS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(symmath PUBLIC "-Wl,-u,__cxa_demangle")
  endif()
  foreach(target IN ITEMS symmath_api_tour physics_throw embedded_min
                          wolfram_recipes quartic_oscillator ${SYMMATH_MODULE_TEST_TARGETS})
    if(TARGET ${target})
      target_link_options(${target} PRIVATE "-Wl,--gc-sections")
    endif()
  endforeach()
endif()

# D2 Fase 1 (docs/TODO.md §MED-SZ-P1 §§6-7): LTO opt-in NO PERFIL EMBARCADO apenas. Guard GNU-não-MinGW
# (link COFF comprovadamente quebra — docs/TODO.md §MED-SZ-P1-risks (antes lto_report §3.2)); goldens byte-idênticos sob LTO (§3.1);
# module_budget fica inválido sob LTO (objetos = IR), portões seguem no build não-LTO (§5.1).
option(SYMMATH_LTO "LTO incremental no perfil embarcado (GNU não-MinGW)" OFF)
if(SYMMATH_LTO AND SYMMATH_EMBEDDED_PROFILE AND NOT MINGW
   AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(symmath PRIVATE -flto)
  foreach(lto_target IN ITEMS symmath_api_tour physics_throw embedded_min
                              wolfram_recipes quartic_oscillator ${SYMMATH_MODULE_TEST_TARGETS})
    if(TARGET ${lto_target})
      target_compile_options(${lto_target} PRIVATE -flto)
      target_link_options(${lto_target} PRIVATE -flto)
    endif()
  endforeach()
endif()