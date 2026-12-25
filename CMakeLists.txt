cmake_minimum_required(VERSION 3.16)

# Compilador padrão do projeto: GCC 13, quando disponível no PATH. Avaliado ANTES de
# project() e só quando CMAKE_CXX_COMPILER ainda não está definido: um -D explícito
# (cache ou CLI, ex.: clang++ ou MinGW) sempre vence, e sem g++-13 a detecção padrão
# do CMake decide. Build-dirs já configurados mantêm o compilador em cache.
# Host Clang: o clang 14 pega os headers do libstdc++ 13 (C++23 que ele não
# suporta) — usar -nostdinc++ com headers do libstdc++ 11 (precedente em
# build-embed-clang); por isso GCC 13 é o padrão no host.
if(NOT DEFINED CMAKE_CXX_COMPILER)
  find_program(SYMMATH_GXX_13 g++-13)
  if(SYMMATH_GXX_13)
    set(CMAKE_CXX_COMPILER "${SYMMATH_GXX_13}" CACHE FILEPATH "C++ compiler" FORCE)
  endif()
endif()

project(symmath VERSION 0.6.0 LANGUAGES CXX)

# Paralelismo padrão de `cmake --build` sem -j/--parallel: sem CMAKE_BUILD_PARALLEL_LEVEL,
# o default fica a cargo do gerador — Ninja paraleliza, mas Unix Makefiles (preset
# wsl-embed) e MinGW Makefiles compilam em thread única. O valor acompanha os núcleos
# lógicos, com piso 4 (mesmo critério do alvo check) e TETO FORÇADO de 8 jobs;
# um -D explícito no cache resiste a reconfigure. Reconfigurar um build-dir existente
# aplica o valor novo.
cmake_host_system_information(RESULT SYMMATH_NCORES_BUILD QUERY NUMBER_OF_LOGICAL_CORES)
if(NOT DEFINED CMAKE_BUILD_PARALLEL_LEVEL)
  if(SYMMATH_NCORES_BUILD GREATER 8)
    set(SYMMATH_DEFAULT_BUILD_JOBS 8)
  elseif(SYMMATH_NCORES_BUILD GREATER 4)
    set(SYMMATH_DEFAULT_BUILD_JOBS ${SYMMATH_NCORES_BUILD})
  else()
    set(SYMMATH_DEFAULT_BUILD_JOBS 4)
  endif()
  set(CMAKE_BUILD_PARALLEL_LEVEL ${SYMMATH_DEFAULT_BUILD_JOBS} CACHE STRING
      "Paralelismo padrão de cmake --build (sem -j/--parallel)")
endif()

set(CMAKE_CXX_STANDARD 23)   # arbitragem do dono: recursos modernos (variant/conversões) na resolução da bagunça da API
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Opções de build ---------------------------------------------------------
# Exception-free por OBRIGATÓRIO em TODO perfil (decisão do dono, dez/2026): nenhum código
# lança exceção. Entrada inválida vira trap (abort ou gancho SYMMATH_TRAP da plataforma) via
# reject() — erros de usuário são coletados por parâmetro `err` (core/error.hpp) ANTES de
# qualquer chamada que poderia dispará-lo; o trap reserva-se a invariantes de programação.
set(SYMMATH_NO_EXCEPTIONS ON)
option(SYMMATH_EMBEDDED_FLAGS
       "-ffunction-sections/-fdata-sections + --gc-sections (~40%% menos binário)" OFF)
option(SYMMATH_NO_IO
       "Remove operator<< dos headers: saida só por format_into (perfil ESP32, sem iostream)" OFF)
option(SYMMATH_EMBEDDED_PROFILE
       "Perfil completo de flash para ESP32: flags de codigo pequeno + gc-sections" OFF)
# [TOOLS-RETIRED] as duas opções que só existiam para registras gates de shell/python
# (SYMMATH_STRICT_CHECKS -> tools/static_analysis.sh; SYMMATH_SANITIZED_WSL -> tools/sanitize_wsl.sh)
# foram removidas junto com a árvore tools/: não há mais o que habilitar.
# Build de INVESTIGACAO: coletor de tracing estruturado (TRACE_STEP). OFF = release/shipped:
# a macro compila a nada, custo zero (docs/trace_design.md).
option(SYMMATH_PATTERN_MATCH_ENABLED "Enable internal pattern_match module (unification/matching)" OFF)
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
# dir novo erra cache). O script que configurava isso (`tools/setup_ccache.sh`) foi removido com a
# árvore tools/ por decisão do dono: a configuração viva é `ccache --set-config base_dir=<abs>` +
# `hash_dir=false` (reverter: `hash_dir=true`). Wrapper por-build-dir foi testado e descartado:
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
    message(STATUS "ccache ativo: ${SYMMATH_CCACHE_PROGRAM} (configure base_dir/hash_dir uma vez no host para hits entre build-dirs)")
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
  src/core/gaussian_value.cpp   # [Lote-1/§5.0] fachada Q(i) exata (irmã de NumericValue; ver header)
  src/core/attributes.cpp
  src/core/assumptions.cpp
  src/core/proof_origin.cpp     # [SPRINT-2/F1] literais canônicos públicos de ProofOrigin (ponto único)
  src/core/identifier.cpp
  src/core/identifier_generator.cpp
  src/core/integer.cpp
  src/core/numeric_value.cpp
  src/core/numeric_core.cpp
  src/core/machine_precision.cpp          # ponto único da precisão da máquina (config)
  src/core/rational_value.cpp
  src/core/trap.cpp
  src/internal/embedded_eh_shim.cpp
  src/core/format.cpp
  src/core/head.cpp
  src/core/complexity.cpp
  src/core/equivalence.cpp
  src/internal/ast_args.cpp          # helpers de leitura da AST (movidos do header)
  src/internal/gauss_detail.cpp      # aritmética gaussiana (movida do header)
  src/internal/flat_hash_map.cpp     # tabela hash (instanciação explícita AtomId)
  src/internal/input_guards.cpp      # guards de entrada (movidos do header)
  src/internal/nonzero_canon.cpp     # canon de não-nulo (movido do header)
  src/solver/ode_common.cpp          # helpers comuns de EDO (movidos do header)
  src/internal/poly_canon.cpp
  src/internal/fn_catalog.cpp
  src/internal/notable_angles.cpp
  src/internal/linear_form.cpp          # [DESIG-FASE2/REUSE] dono único da leitura afim a·v+b
  src/internal/dense_rat_poly.cpp       # [SPRINT-2] utilitários densos racionais exatos compartilhados (F2/F3)
  src/internal/trig_identities.cpp
  src/internal/conditional_rules.cpp
  src/internal/complex_rules.cpp
  src/internal/simplify_candidate.cpp
  src/internal/square_collapse.cpp
  src/internal/exp_rules.cpp
  src/internal/power_rules.cpp
  src/internal/rat_z.cpp
  src/internal/special_values.cpp
  src/core/node_invariants.cpp
  src/algebra/expand.cpp
  src/algebra/factor.cpp
  src/algebra/expand_factor_detail.cpp
  src/algebra/simplify.cpp
  src/algebra/simplify_detail.cpp
  src/algebra/rational.cpp
  src/algebra/rational_reduce.cpp
  src/algebra/polynomial.cpp
  src/algebra/groebner.cpp          # bases de Groebner exatas (QQ/GF(p), LEX/GRLEX/GREVLEX)
  src/algebra/trigonometric.cpp
  src/algebra/complex.cpp
  src/algebra/structural.cpp
  src/algebra/arith_fold.cpp        # núcleo de dobra exata (fold_exact/fold_sum/fold_product/fold_pow)
  src/algebra/parity.cpp            # [SPRINT-1/F2] parity via substitute+together+equivalent (produto cruzado)
  src/inequalities/inequality.cpp      # [DESIG-FASE1] módulo dedicado de desigualdades (spec do dono)
  src/inequalities/analysis.cpp        # SignAnalysis (§13) + verificação por instanciação
  src/inequalities/transformations.cpp # regras §3/§4/§5/§11 com condições suficientes publicadas
  src/inequalities/inequality_solve.cpp # [INEQ-SOLVE] reduce_inequality: motor de desigualdades movido do adaptador (amostragem exata + isolamento Sturm)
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
  src/calculus/vector_ops.cpp         # [SPRINT-1] N1/N2/N10: gradient/jacobian/hessian/divergence/curl/classify_critical_point (costura pura sobre differentiate)
  src/calculus/integrate.cpp
  src/calculus/limit.cpp
  src/calculus/continuity.cpp      # [SPRINT-1/F2] classify_continuity_at sobre limit+laterais existentes
  src/calculus/rational_shape.cpp   # [SPRINT-2/F2] analyze_rational: assintotas/buracos (S17 cap 11)
  src/calculus/limit_detail.cpp
  src/calculus/series.cpp
  src/calculus/series_extensions.cpp   # [SUM-PROD] asymptotic_series/multivariate_series/order_term
  src/calculus/sum_product.cpp         # [SUM-PROD] Sum/Product nós, evaluate_sum/product, convergência
  src/calculus/calc_detail.cpp
  src/calculus/integ_detail.cpp
  src/calculus/integ_radical.cpp
  src/calculus/integ_trigpow.cpp
  src/calculus/integ_closure.cpp
  src/solver/solve.cpp
  src/solver/numeric.cpp
  src/core/failure.cpp
  src/core/failure_matrix.cpp   # [B1] diagnostico da matriz normativa de motivos (nao linkado sem uso)
  src/core/index.cpp
  src/internal/text.cpp
  src/internal/node_build.cpp
  src/internal/walk.cpp
  src/internal/trace.cpp
  src/internal/sqrt_detail.cpp   # [D6-move] shared exact-sqrt primitives (pure relocation from solver)
  src/internal/stack_budget.cpp
  src/linalg/matrix.cpp
  src/linalg/vector_geometry.cpp     # [SPRINT-1/F1] geometria de vetores: cross/norm/angle_cos/project_onto
  src/linalg/solve.cpp
  src/linalg/eigen.cpp
  src/linalg/linear_programming.cpp
  src/linalg/lp_detail.cpp
  src/internal/rat_detail.cpp
  src/solver/solve_detail.cpp
  src/solver/cardano_detail.cpp
  src/solver/trig_solve.cpp
  src/solver/ode_exact.cpp
  src/solver/ode_classify.cpp   # [P0/ode] classify_ode_equation (antes classify_deq_equation no adaptador)
  src/solver/ode_special.cpp
  src/solver/recurrence.cpp          # [SPRINT-2/F3] solve_linear_recurrence (D1 cap 6)
  src/solver/root_isolation.cpp      # [STORM] isolamento certificado de raizes reais (cadeia de Sturm em Q[x])
  src/numeric/value.cpp
  src/numeric/result.cpp
  src/numeric/roots.cpp
  src/numeric/integrate.cpp
  src/numeric/sum.cpp
  src/numeric/ode.cpp
  src/numeric/optimize.cpp
  src/numeric/num_detail.cpp
  src/numeric/transcendent.cpp            # [TRANSCENDENTES] passo 3 do roadmap: digitação pi/e rotulada (NumericOrigin) com precisão consultada de machine_precision
)

target_include_directories(symmath PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(symmath PUBLIC cxx_std_23)

# A definição viaja com o alvo: quem inclui os headers precisa saber qual modo está compilado.
target_compile_definitions(symmath PUBLIC
  SYMMATH_NO_EXCEPTIONS
  # Perfil embarcado: nem o header declara stream, então nenhum TU puxa iostream por engano.
  $<$<BOOL:${SYMMATH_NO_IO}>:SYMMATH_NO_IO>
  # Toggle de tracing: viaja com o alvo para que testes/consumidores vejam os mesmos modo compilado.
  $<$<BOOL:${SYMMATH_TRACE}>:SYMMATH_TRACE=1>)

if(NOT MSVC)
  # Sem unwind tables nem typeinfo: são os ~15% de .eh_frame/.gcc_except_table medidos com bloaty.
  target_compile_options(symmath PUBLIC -fno-exceptions -fno-rtti)
else()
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

# [ALLOC-R3/R1] Alvo PRÓPRIO dos testes de estresse/churn do plano de alocação: tem main próprio e
# substitui operator new/delete para contar alocações (a contaminação do contador fica neste
# executável, nunca nos alvos de contrato das famílias). Pins RED-first calibrados em
# evidence/probe_r3_calib3.cpp; tetos e números medidos em evidence/alloc_progress.md.
# Exception-free em todo perfil: o operator new de contagem aborta em vez de lançar bad_alloc.
add_executable(symmath_alloc_stress tests/alloc_stress_test.cpp)
target_link_libraries(symmath_alloc_stress PRIVATE symmath)
add_test(NAME alloc_stress COMMAND symmath_alloc_stress)

enable_testing()
# [INFRA-TEST-SPEED] Alvos de teste POR FAMÍLIA/MÓDULO: cada família SYM_MATH_REGISTER linka em seu
# próprio executável, registrado via add_test sob o MESMO nome ctest histórico — os seletores
# `ctest -R <family>` permanecem válidos (Test Execution Efficiency Directive + CTest Obligation:
# seleção sempre pelo ctest; nenhum runner bespoke). Editar um arquivo do módulo M recompila/
# relinca SOMENTE o executável de M; a suíte completa fica reservada ao portão periódico
# (protocolo de dois níveis inalterado).
# [REWRITE-CORE] Poda temporária: os fontes das demais famílias foram apagados no commit 7febeaa
# e só o módulo core foi reescrito até aqui (a partir de docs/tests/core.md). Quem reescrever cada
# família readiciona seu alvo/aqui (R3: nomes ctest estáveis — contract_*/math_* preservados nos
# blocos comentados abaixo para servir de receita).
set(SYMMATH_MODULE_TEST_TARGETS
    # symmath_contract_api_shape      # aguarda reescrita de tests/api_shape_test.cpp
    # symmath_contract_usage_scenarios # aguarda reescrita de tests/usage_scenarios_test.cpp
    # symmath_contract_physics_scenarios # aguarda reescrita de tests/physics_scenarios_test.cpp
    symmath_contract_core
    # symmath_math_algebra            # aguarda reescrita dos tests/algebra_*
    # symmath_math_engine             # aguarda reescrita dos tests/engine_*
    symmath_math_calculus             # 1ª peça da família: pin de regressão da auditoria de polos (ver bloco abaixo)
    # symmath_math_solver             # aguarda reescrita dos tests/solver_* (+ numeric_layer c33/c34, funnel c29)
    # symmath_math_adversarial        # aguarda reescrita (equivalence_100/pegadinhas_20/oracle_sound_c28)
    symmath_math_linalg               # [SPRINT-1/F1] família reativada pela fatia de geometria de vetores (cross/norm/angle_cos/project_onto)
    # symmath_math_cross_domain       # aguarda reescrita (cross_domain/domain_composto/integration_pair)
    )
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
# [REWRITE-CORE] Fontes apagados em 7febeaa — alvo reativado junto com a reescrita da família
# (nomes ctest contract_api_shape/contract_usage_scenarios/contract_physics_scenarios preservados,
# R3; runner compartilhado tests/runner_contract_tests.cpp já restaurado pelo módulo core).

# Grupo core: as nove camadas-core/history tsv (inclui output_serialization_c36, família "core").
# Módulo REESCRITO do zero a partir de docs/tests/core.md (suíte antiga removida em 7febeaa):
# um arquivo por área do guia, tabelas declarativas + loop onde há repetição.
add_executable(symmath_contract_core
  tests/runner_contract_tests.cpp
  tests/core_expression_test.cpp
  tests/core_symbols_test.cpp
  tests/core_numbers_test.cpp
  tests/core_context_test.cpp
  tests/core_format_test.cpp
  tests/core_integrity_test.cpp
  tests/core_domain_contracts_test.cpp     # [ports-domain-contracts] D01/D04/N1 domain holes ported from the retired external verifier
  tests/core_stack_budget_test.cpp
  tests/core_foundation_c30_test.cpp          # [cases-c30] camada-core tsv ciclo-30
  tests/core_failure_matrix_test.cpp          # [B1] pins da matriz normativa de motivos (canais de recusa; tema sem dono entre alvos math_* ativos)
  tests/core_failure_channels_test.cpp        # [B4] pins das irmãs *_report (expand/polynomial_gcd/trig_factor) sobre o canal único
  tests/engine_map_apply_test.cpp             # [MAP/APPLY] Map por elementos de List + Apply troca de cabeca (pins RED-first da missao list/map/apply)
  tests/memory_budget_test.cpp                # [MEM-BUDGET] R4 passo 2 do roadmap: orçamento 256 KB ligado + recusa estruturada nomeada (pins RED-first da sonda evidence/mem_budget_probe)
  tests/transcendent_test.cpp                 # [TRANSCENDENTES] passo 3 do roadmap: numv(pi)/numv(e) digitados com NumericOrigin + precisão consultada (pins RED-first; gate de docs/machine_precision.md §4)
  tests/output_serialization_c36_test.cpp     # [cases-c36] output/serialization layer tsv ciclo-36
  tests/numeric_injection_test.cpp            # [NUMERIC-INJECTION] arbitragem do dono: recursos sob payloads Numeric (raízes/transcendentes)
  tests/interval_arithmetic_test.cpp     # [F5] aritmética intervalar exata: sonoridade, relations, recusas nomeadas
  tests/proof_origin_test.cpp)           # [SPRINT-2/F1] ProofOrigin append-only nos Results (pins P4 insights_fundamentos)
target_link_libraries(symmath_contract_core PRIVATE symmath)
add_test(NAME contract_core COMMAND symmath_contract_core core)
set_tests_properties(contract_core PROPERTIES
                     FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check ${SYMMATH_MODULE_TEST_TARGETS})

# Família solver — REATIVADA pela fatia de injeção Numeric×solve. Alvo ctest histórico `math_solver`
# é âncora R3; suítes solver_* futuras entram neste mesmo add_executable (regra das famílias).
add_executable(symmath_math_solver
  tests/runner_math_solver.cpp            # entry-point LOCAL da família (regra do runner_math_algebra)
  tests/solver_numeric_injection_test.cpp   # [inject] canais estruturais vs portões de decisão
  tests/solver_recurrence_test.cpp        # [SPRINT-2/F3] solve_linear_recurrence (pins D1 cap 6)
  tests/solver_canon_nonzero_test.cpp)    # [CANON-NONZERO-SOLVER] forma canônica nonzero(b) no canal de condições
target_sources(symmath_math_solver PRIVATE
  tests/solver_cardano_test.cpp           # [CARDANO] ramos Trig/Multiple/Real sob Radicals
  tests/solver_exp_family_test.cpp)        # [B3] famílias de injetividade exp (afim/quad/cúbica-p0)
target_link_libraries(symmath_math_solver PRIVATE symmath)
add_test(NAME math_solver COMMAND symmath_math_solver solver)
set_tests_properties(math_solver PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Paridade SymPy: análogos C++ dos testes do SymPy (docs/sympy_parity_tracker.md;
# não-equivalências em FUTURE.md). Família própria: cobre algebra+calculus+solver.
add_executable(symmath_sympy_parity
  tests/runner_sympy_parity.cpp
  tests/sympy_parity_test.cpp)
target_link_libraries(symmath_sympy_parity PRIVATE symmath)
add_test(NAME sympy_parity COMMAND symmath_sympy_parity sympy)
set_tests_properties(sympy_parity PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família algebra — REATIVADA pela fatia F4 (domínio AlgebraicNumber). O alvo ctest histórico
# `math_algebra` é âncora R3; as demais suítes algebra_* seguem na fila de reescrita e entram NESTE
# mesmo add_executable quando forem readicionadas (mesma regra da família calculus).
add_executable(symmath_math_algebra
  tests/runner_math_algebra.cpp
  tests/algebraic_domain_test.cpp)         # [F4] domínio algébrico: radicais puros, igualdade estrutural
target_sources(symmath_math_algebra PRIVATE
  tests/algebra_rational_reduce_test.cpp)  # [ONDA-1/LIB item2] rational_reduce/report — hess Ex6.7 <256B + recusas nomeadas (append-only)
target_sources(symmath_math_algebra PRIVATE
  tests/algebra_groebner_test.cpp)  # bases de Groebner: U/V/E da spec + invariancia/limites (append-only)
target_link_libraries(symmath_math_algebra PRIVATE symmath)
add_test(NAME math_algebra COMMAND symmath_math_algebra algebra)
# Entrada ctest PRÓPRIA da suíte (append-only, molde dos blocos integration_campaign/
# transformation_stress): roda o TU pelo NOME da suíte via filtro argv do suite_main genérico —
# `ctest -R algebra` continua válido (casa os dois) e o gate do portão vê a nova âncora verde.
add_test(NAME math_algebra_rational_reduce COMMAND symmath_math_algebra algebra_rational_reduce)
add_test(NAME math_algebra_groebner COMMAND symmath_math_algebra algebra_groebner)
# engine/patterns: replicação do tutorial Wolfram "Patterns" (headed/named/literal/
# Except/sequências/Repeated/Longest-Shortest), oráculo wolframscript 12.3 (append-only)
target_sources(symmath_math_algebra PRIVATE tests/engine_patterns_test.cpp)
add_test(NAME math_algebra_engine_patterns COMMAND symmath_math_algebra engine_patterns)
# algebra/piecewise_expand: PiecewiseExpand (oraculo 12.3, append-only)
target_sources(symmath_math_algebra PRIVATE tests/algebra_piecewise_expand_test.cpp)
add_test(NAME math_algebra_piecewise_expand COMMAND symmath_math_algebra algebra_piecewise_expand)
# inequalities/reduce_inequality: API publica de desigualdades racionais (append-only)
target_sources(symmath_math_algebra PRIVATE tests/inequalities_reduce_test.cpp)
add_test(NAME math_algebra_inequalities_reduce COMMAND symmath_math_algebra inequalities_reduce)
# algebra_expand_factor: suite de factor() ORFA (91 checks, nunca referenciada no
# CMakeLists — mutantes de factor.cpp sobreviviam porque nenhum teste corria).
# Ligada aqui (append-only) pela campanha de mutacao Phase 10.
target_sources(symmath_math_algebra PRIVATE tests/algebra_expand_factor_test.cpp)
add_test(NAME math_algebra_expand_factor COMMAND symmath_math_algebra algebra_expand_factor)
# consolidation_characterization: pins de caracterizacao do baseline (T0.4) —
# comportamentos que consolidacoes nao podem mudar (append-only)
target_sources(symmath_math_algebra PRIVATE tests/consolidation_characterization_test.cpp)
add_test(NAME math_algebra_consolidation_characterization COMMAND symmath_math_algebra consolidation_characterization)
# algebra/refine_literal: refine sob hipoteses com expoentes na forma do REPL (append-only)
target_sources(symmath_math_algebra PRIVATE tests/algebra_refine_literal_test.cpp)
add_test(NAME math_algebra_refine_literal COMMAND symmath_math_algebra algebra_refine_literal)
# algebra/evaluate_at: evaluate_at_replacements (at() do REPL -> lib) + fábrica coth (P0/small, append-only)
target_sources(symmath_math_algebra PRIVATE tests/algebra_evaluate_at_test.cpp)
add_test(NAME math_algebra_evaluate_at COMMAND symmath_math_algebra algebra_evaluate_at)
# pattern_match REMOVIDO (consolidação T2, audit SC-22): módulo de unificação
# desativado por padrão, sem nenhum consumidor em produção (apenas seu próprio
# teste, também gated). engine/patterns.cpp é o único motor de padrões.
# A opção SYMMATH_PATTERN_MATCH_ENABLED fica declarada por compatibilidade de
# configure, mas já não compila nada.

set_tests_properties(math_algebra_rational_reduce PROPERTIES
                     FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
set_tests_properties(math_algebra PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família linalg — REATIVADA pela fatia SPRINT-1 F1 [LINALG-CROSS]: geometria de vetores
# (include/symmath/linalg/vector_geometry.hpp). Nome ctest `math_linalg` é âncora R3 preservada
# (receita do bloco comentado acima); futuras suítes linalg_* entram NESTE mesmo add_executable.
add_executable(symmath_math_linalg
  tests/runner_contract_tests.cpp          # main genérico suite_main (filtro por argv)
  tests/linalg_vector_geometry_test.cpp    # [SPRINT-1/F1] pins Ex 1.29 + Ex 11.17 + identidade de ortogonalidade
  tests/linalg_subspaces_test.cpp          # rank/permanent/adjudante/nullspace/columnspace/rowspace
  tests/linalg_eigensystem_test.cpp)       # P1: eigensystem em matrizes singulares (A·v == λ·v)
 target_link_libraries(symmath_math_linalg PRIVATE symmath)
add_test(NAME math_linalg COMMAND symmath_math_linalg linalg)
set_tests_properties(math_linalg PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família gaps_refusals — pins dos gaps honestos B1–B3/B5 (docs/gaps.md)
# como contrato de recusa nomeada (ausência honesta ≠ bug).
add_executable(symmath_gaps_refusals
  tests/runner_contract_tests.cpp
  tests/gaps_refusals_test.cpp)
target_link_libraries(symmath_gaps_refusals PRIVATE symmath)
add_test(NAME gaps_refusals COMMAND symmath_gaps_refusals gaps_refusals)
set_tests_properties(gaps_refusals PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família engine_guards — pins P2 dos ramos de guarda de rules/walk/differentiate
# (tetos, ciclo, LevelSpec, ordem negativa, derive_vector bloqueado).
add_executable(symmath_engine_guards
  tests/runner_contract_tests.cpp
  tests/engine_guards_test.cpp)
target_link_libraries(symmath_engine_guards PRIVATE symmath)
add_test(NAME engine_guards COMMAND symmath_engine_guards engine_guards)
set_tests_properties(engine_guards PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família public_diagnostics_smoke — pins de fumaça (TEST_IMPROVEMENT_PLAN P3) para as
# 19 funções públicas sem caller em árvore (diagnósticos *_name, matrix_negate, ...).
add_executable(symmath_public_diagnostics_smoke
  tests/runner_contract_tests.cpp          # main genérico suite_main (filtro por argv)
  tests/public_diagnostics_smoke_test.cpp)
target_link_libraries(symmath_public_diagnostics_smoke PRIVATE symmath)
add_test(NAME public_diagnostics_smoke COMMAND symmath_public_diagnostics_smoke public_diagnostics_smoke)
set_tests_properties(public_diagnostics_smoke PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família machine_precision — pin da missão "precisão da máquina como parâmetro de config":
# alvo próprio (regra das famílias: um executável por família, runner genérico compartilhado).
add_executable(symmath_machine_precision
  tests/runner_contract_tests.cpp          # main genérico suite_main (filtro por argv)
  tests/machine_precision_test.cpp)
target_link_libraries(symmath_machine_precision PRIVATE symmath)
add_test(NAME machine_precision COMMAND symmath_machine_precision machine_precision)
set_tests_properties(machine_precision PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família inequalities — pins da missão desigualdades (spec do dono docs/spec_desigualdades.md):
# mesma receita das famílias (alvo próprio + runner genérico + selector via argv).
add_executable(symmath_inequalities
  tests/runner_contract_tests.cpp          # main genérico suite_main (filtro por argv)
  tests/inequalities_test.cpp)
target_link_libraries(symmath_inequalities PRIVATE symmath)
add_test(NAME inequalities COMMAND symmath_inequalities inequalities)
set_tests_properties(inequalities PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# Família gaussian — pins RED-first dos Lotes 0+1 do plano §5.0 (lotes 0–2 autorizados na sessão):
# ℂ/Q(i) cidadão de
# primeira classe (docs/analise_complex_como_valor.md §5.0). Mesma receita das famílias.
add_executable(symmath_gaussian
  tests/runner_contract_tests.cpp          # main genérico suite_main (filtro por argv)
  tests/gaussian_foundation_test.cpp)
target_link_libraries(symmath_gaussian PRIVATE symmath)
add_test(NAME gaussian COMMAND symmath_gaussian gaussian)
set_tests_properties(gaussian PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

# CENÁRIOS MATEMÁTICOS: [INFRA-TEST-SPEED] os 16 binários module_* historically colapsaram em um
# executável único; o split por família (SYM_MATH_REGISTER families) devolve UM executável POR
# FAMÍLIA, registrado sob o MESMO nome ctest (`math_<família>`). Uma mudança de poucas linhas em
# um módulo recompila/relinca só o executável daquele módulo.
# [REWRITE-CORE] Poda temporária: os sete alvos math_* e seus fontes foram apagados em 7febeaa;
# cada família readiciona seu bloco ao ser reescrita (receita intacta em git show
# 7febeaa~1:CMakeLists.txt; nomes ctest math_<família> são âncoras R2/R3, não renomear).
# Alvos restantes permanecem podados até suas famílias serem reescritas:
# symmath_net_regression / runner_net_regression.cpp também foi apagado — junto com ele a suíte
# tests/corpus_suites_test.cpp sai; o RESTAURO desta frente é apenas esse binário (nomes ctest
# net_corpus/net_regressions são âncoras R3). O gate externo que consumia $<TARGET_FILE:...>
# NÃO volta: ver decisão registrada abaixo.

# Família calculus — primeira peça aterrissada (pin de regressão, não a reescrita da família).
# [UAF-CALC-POLE] AddressSanitizer mediu heap-use-after-free em audit_polynomial_base_roots
# (src/calculus/integrate.cpp): laço ligava referência a node.args()[i], e args() devolve vector POR
# VALOR. O veredito de polo — portão de sonoridade da regressão CAL-001 — era calculado de memória
# liberada. Este alvo fixa esse comportamento; o resto da família continua na fila atrás de
# docs/tests/calculus.md e acrescenta arquivos a ESTE mesmo add_executable.
add_executable(symmath_math_calculus
  tests/runner_math_calculus.cpp        # entry-point LOCAL da família (mesma regra do runner_math_algebra)
  tests/calculus_pole_audit_test.cpp
  tests/numeric_result_test.cpp         # [F2] contrato unificado NumericalResult + pontes witness
  tests/calculus_continuity_parity_test.cpp   # [SPRINT-1/F2] parity + classify_continuity_at (pins P-E/P-F)
  tests/calculus_rational_shape_test.cpp)     # [SPRINT-2/F2] analyze_rational (pins S17 cap 11: Ex 11.13/11.9/11.22/11.19)
target_sources(symmath_math_calculus PRIVATE
  tests/calculus_diff_operation_test.cpp)      # [DIFF-OP] diferenciação como operação de 1a classe (átomos Derivative + FunctionOf)
target_sources(symmath_math_calculus PRIVATE
  tests/calculus_diff_adversarial_test.cpp)    # [DAS-001] bateria adversarial do operador D (§1..§12 da spec do dono; characterization-first)
target_sources(symmath_math_calculus PRIVATE
  tests/comb_integration_test.cpp)             # [COMB-001] integração D×dsolve×faces numéricas ('combine com dsolve e ndsolve'; append-only)
target_sources(symmath_math_calculus PRIVATE
  tests/sprint0_reliability_test.cpp           # [SPRINT-0] defectos RED-first do audit repl_gap_audit (n_integrate borda pi / iter_range_inverted / SolveRefusal)
  tests/calculus_vector_ops_test.cpp)          # [SPRINT-1] pins N1/N2/N10 (GT Wolfram medido + recusas nomeadas; append-only)
target_sources(symmath_math_calculus PRIVATE
  tests/calculus_limit_api_test.cpp)           # [LIMIT-API] porta pública limit: nomes, guardas, forma-equação, Always
target_sources(symmath_math_calculus PRIVATE
  tests/calculus_blocked_cause_test.cpp)       # [ONDA-1/LIB itens 1+3] motivo tipado ComponentBlockCause (OAD-103 intacta) + recusa nomeada diff_order_not_positive_int
target_sources(symmath_math_calculus PRIVATE
  tests/calculus_sum_product_test.cpp)         # [SUM-PROD] Sum/Product, evaluate_sum/product, convergência, séries no infinito/multivariável
target_link_libraries(symmath_math_calculus PRIVATE symmath)
add_test(NAME math_calculus COMMAND symmath_math_calculus calculus)
set_tests_properties(math_calculus PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")

add_dependencies(check ${SYMMATH_MODULE_TEST_TARGETS})

# Goldens do canal de tracing: so existem no build-diagnostico (-DSYMMATH_TRACE=ON). Verificam PASSOS,
# nao só resultados finais. (O gate estático que antes os cobria rotineiramente, SYMMATH_STRICT_CHECKS,
# foi removido junto com tools/ — ver [TOOLS-RETIRED] abaixo.)
# [REWRITE-CORE] tests/trace_steps_test.cpp foi apagado em 7febeaa — alvo comentado até a
# reescrita (nome ctest trace_steps é âncora R3; receita em git show 7febeaa~1:CMakeLists.txt).
if(SYMMATH_TRACE)
  # add_executable(trace_steps_test tests/trace_steps_test.cpp)
  # target_link_libraries(trace_steps_test PRIVATE symmath)
  # add_test(NAME trace_steps COMMAND trace_steps_test)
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
# [REWRITE-CORE] Fontes apagados em 7febeaa: symmath_net_regression + runner_net_regression.cpp
# + corpus_suites/failures_regression/properties/abstract_functions_net somem juntos (receita em
# git show 7febeaa~1:CMakeLists.txt).

# Corpus migrados: os seis runners run_<area>_net e o foreach SYMMATH_NET_AREAS desapareceram —
# os casos vivem em tests/net_corpus.hpp (tabela C++ canônica, sem SYMMATH_NET_DATA_DIR).
#
# [GATE-EXTERNAL-RETIRED] Owner decision: the external verification gate and its JSON Lines machinery
# are GONE — `tools/audit/net_verifiers.sh` and `tools/audit/verify_net_cases.py` were deleted and no
# emit path remains in tests/case_runner.hpp. The project uses no JSON anywhere, so there is nothing
# to restore here: the mathematically portable part of that verifier (domain-hole discrimination
# D01/D04/N1 + witness sampling) was moved into tests/core_domain_contracts_test.cpp and every case
# is now judged IN-PROCESS. Do not reintroduce an external verifier or a --emit flag.
#
# [TOOLS-RETIRED] Owner decision: BUILD TOOLING IS CMAKE-ONLY — there is no Python in this project and
# the whole `tools/` tree (shell/awk/python gates, probes, manifests and baselines) was deleted, together
# with the historical audit records under `docs/audit/**`. Consequently these ctest targets no longer
# exist and are NOT to be revived by rewriting the scripts in another language:
#   api_docs_inventory, trace_gate, api_surface_signatures, static_analysis_baseline,
#   api_symbol_coverage, api_public_markers, text_boundary, module_budget, function_length, sanitize_wsl.
# The structural discipline those gates enforced (doc/API appendix consistency, public-symbol coverage,
# textual-border boundary, per-module flash budget, function length <= 30 lines, sanitizer run) is no
# longer ENFORCED IN-SUITE; it survives only as a documented convention (tests/CONVENTIONS.md). Registers
# that used to report them as green have been marked retired accordingly.

# Exemplos/demos registrados: continuam sendo testes de verdade (saída determinística + autoverificação).
add_test(NAME physics_example COMMAND physics_throw)
# Programa minimo de consumo: exercita o caminho sem iostream e serve de medidor de flash.
add_test(NAME embedded_min COMMAND embedded_min)
# Receita traduzida de sessoes Wolfram: roda como teste porque a SAIDA e parte do contrato
# (declara o que e esqueleto em vez de esconder).
add_test(NAME wolfram_recipes COMMAND wolfram_recipes)
add_test(NAME quartic_oscillator COMMAND quartic_oscillator)

# gc-sections só tem efeito depois que os alvos existem.
# [SIZE-MISSION] Cobertura total: todos os executáveis do build recebem --gc-sections (antes só
# exemplos/alvos de teste listados manualmente; demo_* ficava de fora). Aditivo: nenhum alvo perde flag.
set(SYMMATH_ALL_EXE_TARGETS
    symmath_api_tour physics_throw embedded_min wolfram_recipes quartic_oscillator
    demo_solve_verify demo_integral_quadrature demo_limit_two_routes demo_ode_adaptive)
if(SYMMATH_EMBEDDED_FLAGS)
  target_compile_options(symmath PUBLIC -ffunction-sections -fdata-sections)
  foreach(target IN ITEMS ${SYMMATH_ALL_EXE_TARGETS} ${SYMMATH_MODULE_TEST_TARGETS})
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
  # [SIZE-MISSION] Todos os executáveis ganham cópia .stripped (antes demo_* não entrava na lista;
  # sem ela a medida de flash do demo era reportada ~2x superestimada pela tabela de símbolos COFF).
  foreach(target IN ITEMS ${SYMMATH_ALL_EXE_TARGETS} ${SYMMATH_MODULE_TEST_TARGETS})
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
  # [PROFILE POLICY / docs/size_ledger.md §13] Decimal-digit publication is a FRONTEND responsibility:
  # the library no longer contains ANY libc float-formatting path (the snprintf "%.*f" fallback was
  # removed), so the same honest behaviour now holds in every profile and this definition has no
  # conditional code left to gate. It is kept, inert, because the embedded recipe and every historical
  # measurement recorded in the ledger name it; removing it changes no byte and no behaviour.
  target_compile_options(symmath PUBLIC
    -fno-threadsafe-statics -fno-ident -fno-asynchronous-unwind-tables -fno-unwind-tables
    -DSYMMATH_NO_LIBC_FLOAT
    # [SIZE-MISSION / INT-CS-1] Inline-once suppression: GCC's IPA pass "inline functions called once"
    # expands each single-caller helper into its caller even under -Os, duplicating the body and
    # defeating gc-sections (the standalone copy is then unreferenced but still emitted alongside).
    # Measured on the calculus+solve consumer (docs/size_ledger.md, section CALCULUS+SOLVE OPTIMIZATION):
    # embedded stripped 541710 -> 525326 bytes (-16.0 KiB), byte-identical program output.
    # Purely a code-generation decision: no declaration, no behaviour, no capability changes.
    -fno-inline-functions-called-once
    # [SIZE-MISSION / INT-R2-OZ] -Oz after MinSizeRel's -Os: the size-preferring optimization level
    # shrinks code generation further than -Os (measured on the calculus+solve consumer:
    # embedded stripped 524814 -> 518670 bytes, -6.0 KiB, byte-identical program output; see
    # docs/size_ledger.md section ROUND 2). Later flag wins over -Os because target compile
    # options are appended after configuration flags. Owner directive R2: code-size reduction is
    # the primary objective; any runtime cost of the extra size pass is acceptable.
    -Oz
    # GCC-only flag (Clang 14 rejects it); NO_EXCEPTIONS path already excludes exceptions.
    $<$<AND:$<BOOL:${SYMMATH_NO_EXCEPTIONS}>,$<CXX_COMPILER_ID:GNU>>:-fno-enforce-eh-specs>)
  # Shim EH de link sob NO_EXCEPTIONS: força a resolução de __cxa_demangle ANTES do archive da
  # libstdc++, para que src/internal/embedded_eh_shim.cpp (definição forte) vença cp-demangle.o.
  # Medido (EMBED-EST, docs/size_ledger.md §9.9): −58.880 B nos DOIS binários estáticos
  # (embedded_min 230414→171534; api_tour 983566→924686). Sem o -Wl,-u o membro do shim nem entra
  # no link (archive só é escavado sob demanda). Reversão completa = remover este flag + o shim.
  if(SYMMATH_NO_EXCEPTIONS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(symmath PUBLIC "-Wl,-u,__cxa_demangle")
  endif()
  # [SIZE-MISSION] O perfil embarcado completo passa a aplicar --gc-sections também aos demo_*
  # (coerência com SYMMATH_ALL_EXE_TARGETS acima; antes só a lista curta recebia a flag aqui).
  foreach(target IN ITEMS ${SYMMATH_ALL_EXE_TARGETS} ${SYMMATH_MODULE_TEST_TARGETS})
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
  # Cobertura completa dos alvos JÁ declarados aqui (demo_* incluídos — antes só a lista curta
  # recebia -flto no link; medido no WSL que consumidores de fat-object ainda encolhem, mas o
  # link com -flto é o caminho pleno). Alvos declarados DEPOIS deste bloco ganham -flto no
  # bloco de fechamento no fim do arquivo.
  foreach(lto_target IN ITEMS ${SYMMATH_ALL_EXE_TARGETS} ${SYMMATH_MODULE_TEST_TARGETS})
    if(TARGET ${lto_target})
      target_compile_options(${lto_target} PRIVATE -flto)
      target_link_options(${lto_target} PRIVATE -flto)
    endif()
  endforeach()
endif()

# Linker mold (GNU/Clang, não-MinGW): medido no WSL (GCC 15, ELF) −0,6…−9,9% sobre o GNU ld
# com -flto já ligado (ICF --icf=all medido no-op: tamanhos idênticos com/sem — docs/size_ledger.md
# §22). Exige `ld.mold` no PATH (binário mold standalone + symlink ld.mold → mold); sem ele,
# degrada silenciosamente para o linker padrão com aviso. PUBLIC via symmath: cobre todos os
# executáveis, inclusive os declarados depois deste bloco.
option(SYMMATH_MOLD_LINKER "Usa ld.mold (mold) como linker no perfil embarcado (GNU não-MinGW)" OFF)
if(SYMMATH_MOLD_LINKER AND SYMMATH_EMBEDDED_PROFILE AND NOT MINGW
   AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  find_program(SYMMATH_MOLD_LD NAMES ld.mold)
  if(SYMMATH_MOLD_LD)
    target_link_options(symmath PUBLIC -fuse-ld=mold)
  else()
    message(WARNING "SYMMATH_MOLD_LINKER=ON mas ld.mold nao encontrado no PATH — linkando com o linker padrao")
  endif()
endif()

# --- Face avancada de EDO: alvo PROPRIO da familia "numeric" -----------------------------------
# APPEND-ONLY: nada acima muda. O arquivo-fonte entra pela frente via target_sources (CMake aceita
# adicionar fontes depois do add_library) para nao reescrever a lista central de add_library(symmath),
# que e zona compartilhada — mesma razao pela qual o runner da familia e um executavel proprio.
# Modelado no bloco symmath_math_calculus (precedente recente): runner LOCAL + TU autorregistrado +
# add_test obrigatorio (CTest usage é obrigatorio por decisao do dono 2026-12-16 / INFRA-TEST-SPEED).
# Escopo deste alvo: superficie DECLARADA das lacunas numericas de EDO (eventos/contorno/rigidez/
# jacobiana) + pins dos fatos existentes tocados na triagem. Ver docs/tests/ode_avancado_numerico.md.
target_sources(symmath PRIVATE src/numeric/ode_advanced.cpp)

add_executable(symmath_math_ode_advanced
  tests/runner_math_ode_advanced.cpp          # entry-point LOCAL da familia (padrao runner_math_calculus)
  tests/ode_advanced_contract_test.cpp)
target_link_libraries(symmath_math_ode_advanced PRIVATE symmath)
add_test(NAME math_ode_advanced COMMAND symmath_math_ode_advanced numeric)
set_tests_properties(math_ode_advanced PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
# O alvo `check` roda o ctest inteiro, mas seus DEPENDS decidem o que é CONSTRUÍDO antes dele:
# sem esta linha o novo binário ficaria de fora do build do gate paralelo.
add_dependencies(check symmath_math_ode_advanced)

# --- Familias simbolicas de EDO (solver): alvo PROPRIO da familia "ode_families" -----------------
# APPEND-ONLY: nada acima muda. O fonte entra pela frente via target_sources (mesma receita do bloco
# symmath_math_ode_advanced) para nao reescrever a lista central de add_library(symmath), que e zona
# compartilhada. Precedente estrutural: symmath_math_calculus — runner LOCAL + TU autorregistrado +
# add_test obrigatorio (CTest usage é obrigatorio por decisao do dono 2026-12-16 / INFRA-TEST-SPEED).
# Escopo deste alvo: as familias do roadmap_edo §3 que AINDA nao existiam (exata M dx+N dy, homogenea
# y'=F(y/x), Bernoulli, series de potencias locais, rota de Laplace ausente) + pins de nao-regressao
# das familias ja resolvidas tocadas na triagem. Ver docs/tests/ode_familias_simbolicas.md.
target_sources(symmath PRIVATE src/solver/ode_families.cpp)
target_sources(symmath PRIVATE src/solver/algebraic.cpp)   # [F4] domínio AlgebraicNumber
target_sources(symmath PRIVATE src/core/interval.cpp)      # [F5] aritmética intervalar fechada em Q

add_executable(symmath_math_ode_families
  tests/runner_math_ode_families.cpp         # entry-point LOCAL da familia (padrao runner_math_calculus)
  tests/ode_families_contract_test.cpp
  tests/ode_special_degenerate_test.cpp)     # P1: parâmetros degenerados de ode_special
target_link_libraries(symmath_math_ode_families PRIVATE symmath)
add_test(NAME math_ode_families COMMAND symmath_math_ode_families ode_families)
set_tests_properties(math_ode_families PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
# Sem esta linha o novo binario ficaria fora do build do gate paralelo `check`.
add_dependencies(check symmath_math_ode_families)

# --- Familias-alvo do catalogo EDO (EDO-010): CauchyEuler / Clairaut / Riccati / Autonomous +
# recusas nomeadas Lagrange/OrderReduction/GreenFunction + desdobramento exp(log) na rota linear.
# MESMA receita append-only do bloco acima (runner LOCAL + TU autorregistrado + add_test obrigatorio).
# Pins RED-FIRST escritos antes da implementação; matriz familia→estado em docs/odo_familias.md.
add_executable(symmath_math_ode_target_families
  tests/runner_math_ode_target_families.cpp   # entry-point LOCAL da familia
  tests/ode_target_families_test.cpp)
target_link_libraries(symmath_math_ode_target_families PRIVATE symmath)
add_test(NAME math_ode_target_families COMMAND symmath_math_ode_target_families ode_target_families)
set_tests_properties(math_ode_target_families PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_math_ode_target_families)

# --- [P0/ode] Classificação por equação: classify_ode_equation (antes classify_deq_equation no
# adaptador). MESMA receita append-only (runner LOCAL + TU autorregistrado + add_test obrigatório).
add_executable(symmath_math_ode_classify
  tests/runner_math_ode_classify.cpp
  tests/ode_classify_test.cpp)
target_link_libraries(symmath_math_ode_classify PRIVATE symmath)
add_test(NAME math_ode_classify COMMAND symmath_math_ode_classify ode_classify)
set_tests_properties(math_ode_classify PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_math_ode_classify)

# --- [ODO-OAS] Suíte adversarial OAS-001 + pins da ENUMERAÇÃO AMPLIADA (spec do dono).
# Organização §19: um TU por grupo em tests/ode/** (api/classification/exact/separable/...),
# cada um autorregistrando sua suite via SYM_MATH_REGISTER; runner LOCAL único seleciona por argv.
# Recusa-correta É resultado esperado (§20): cases com expected_failure pinam o canal nomeado.
add_executable(symmath_math_ode_adversarial
  tests/runner_math_ode_adversarial.cpp      # entry-point LOCAL (mesmo padrão dos runners acima)
  tests/ode/api/pins_api.cpp                 # C1: enums ortogonais + regra de ouro (OdeSupportStatus)
  tests/ode/logistic/oas_logistic.cpp        # C2 [ODO-LOGISTIC]: família logística (OAS-04/05)
  tests/ode/riccati/oas_riccati.cpp          # C3: Riccati degeneradas R3/PSY07 + OAS-12/18
  tests/ode/domain/oas_domain.cpp            # C5: domínio/singularidade (OAS-07..10, L3)
  tests/ode/classification/negative/oas_negative.cpp   # C5: falsos positivos §17
)
target_link_libraries(symmath_math_ode_adversarial PRIVATE symmath)
add_test(NAME math_ode_adversarial COMMAND symmath_math_ode_adversarial ode_adversarial)
set_tests_properties(math_ode_adversarial PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_math_ode_adversarial)

# --- [NDSOLVE-PARITY] Par numerico-EDO × NDSolve (spec do dono em docs/reference/ndsolve_spec.md).
# MESMA receita append-only (runner LOCAL + TU autorregistrado + add_test obrigatorio). Pins RED-
# FIRST por item escritos antes da implementação; matriz medida em docs/reference/gap_ode_ndsolve.md.
# GT externo (mpmath/séries) comparado NUMERICAMENTE dentro das bandas rotuladas — nunca textual.
add_executable(symmath_math_ndsolve_parity
  tests/runner_math_ndsolve_parity.cpp       # entry-point LOCAL da família
  tests/ndsolve_parity_test.cpp)             # tolerâncias nomeadas + rótulos de trajetória
target_link_libraries(symmath_math_ndsolve_parity PRIVATE symmath)
add_test(NAME math_ndsolve_parity COMMAND symmath_math_ndsolve_parity ndsolve_parity)
set_tests_properties(math_ndsolve_parity PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_math_ndsolve_parity)

# [SIZE-MISSION] Os dois alvos de família acima são declarados DEPOIS dos blocos de gc-sections/
# strip centrais, então recebem as mesmas opções aqui (antes ficavam sem .stripped e sem
# --gc-sections no link; cobertura agora é completa para todo executável do perfil).
if(SYMMATH_EMBEDDED_FLAGS)
  foreach(target IN ITEMS symmath_math_ode_advanced symmath_math_ode_families symmath_math_ode_target_families)
    if(TARGET ${target})
      target_link_options(${target} PRIVATE "-Wl,--gc-sections")
    endif()
  endforeach()
endif()
if(SYMMATH_EMBEDDED_PROFILE AND STRIP_TOOL)
  foreach(target IN ITEMS symmath_math_ode_advanced symmath_math_ode_families symmath_math_ode_target_families)
    if(TARGET ${target})
      add_custom_command(TARGET ${target} POST_BUILD
                         COMMAND ${STRIP_TOOL} --strip-all "$<TARGET_FILE:${target}>"
                                 -o "$<TARGET_FILE_DIR:${target}>/${target}.stripped${CMAKE_EXECUTABLE_SUFFIX}"
                         COMMENT "gerando ${target}.stripped (é este o número que cabe em flash)")
    endif()
  endforeach()
endif()

# --- Família quântico-1d (ordem do dono): coeficiente paramétrico + funções especiais de EDO ----
# MESMA receita append-only dos blocos ode_* acima: runner LOCAL + TU autorregistrado (SYM_MATH_
# REGISTER "quantico_1d") + add_test obrigatório (CTest usage é obrigatorio por decisao do dono).
# Cobertura: rota ParametricCoefficients (coeficientes simbólicos constantes-em-x), camada Airy da
# classe SpecialODE e autoestados de Hermite — ver docs/quantico_1d.md.
add_executable(symmath_math_quantico
  tests/runner_math_quantico.cpp
  tests/quantico_1d_test.cpp)
target_link_libraries(symmath_math_quantico PRIVATE symmath)
add_test(NAME math_quantico COMMAND symmath_math_quantico quantico_1d)
set_tests_properties(math_quantico PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_math_quantico)

# --- Campanha de integrais indefinidas (ordem do dono) -------------------------------------------
# MESMA receita append-only dos blocos acima: runner LOCAL + TU autorregistrado (SYM_MATH_REGISTER
# "integration_campaign", família calculus) + add_test próprio. Corpus de ~304 casos derivados da
# base canônica docs/reference/integral_tables/pagina_*.md (G&R cap. 2), com GT do oráculo externo
# e pins de caracterização [BUG-INT-nn]/[TODO-INT-nn] — matriz completa em
# docs/reference/tabela_integracao_campanha.md. A suíte NÃO altera src/ nem include/: registra a
# capacidade atual e as recusas vivas, sem corrigir engine nesta missão.
add_executable(symmath_integration_campaign
  tests/runner_integration_campaign.cpp
  tests/integration_campaign_test.cpp)
target_link_libraries(symmath_integration_campaign PRIVATE symmath)
add_test(NAME integration_campaign COMMAND symmath_integration_campaign)
set_tests_properties(integration_campaign PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_integration_campaign)

# --- Estresse das transformações (ordem do dono) -------------------------------------------------
# MESMA receita append-only dos blocos acima: runner LOCAL + TU autorregistrado (SYM_MATH_REGISTER
# "transformation_stress", família calculus) + add_test próprio. Três eixos ordenados pelo dono:
# substituição afim u=a·x+b, escalas globais multiplicativas e payloads complexos Q(i) atravessando
# substitute/diff/integrate/simplify. Pins de caracterização [BUG-STRESS-nn] verdes documentando o
# estado atual; GT via WolframScript (evidence/tstress/gt_out.txt). A suíte NÃO altera src/ nem include/:
# registra a capacidade atual e as recusas vivas das transformações, sem corrigir engine nesta missão.
add_executable(symmath_transformation_stress
  tests/runner_transformation_stress.cpp
  tests/transformation_stress_test.cpp)
target_link_libraries(symmath_transformation_stress PRIVATE symmath)
add_test(NAME transformation_stress COMMAND symmath_transformation_stress)
set_tests_properties(transformation_stress PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_transformation_stress)

# --- Fronteira de cobertura de integrais (Entregável 2 da missão do dono) ---------------------
# MESMA receita append-only: runner LOCAL + TU autorregistrado (SYM_MATH_REGISTER
# "integration_frontier", família calculus) + add_test próprio. Corpus sistemático de 503 formas
# novas ALÉM da tabela campanha (~304): varredura paramétrica afim u=a·x+b; GT Wolfram medido caso
# a caso; pins de caracterização [BUG-COB-nn] verdes das recusas com GT elementar (fila de correção
# priorizada por causa estrutural). Matriz: evidence/fuzzint/matriz_fronteira.tsv; relatório:
# docs/reference/fronteira_cobertura_integracao.md. A suíte NÃO altera src/ nem include/: registra
# a capacidade atual e as recusas vivas, sem corrigir engine nesta missão.
add_executable(symmath_integration_frontier
  tests/runner_integration_frontier.cpp
  tests/integration_frontier_test.cpp)
target_link_libraries(symmath_integration_frontier PRIVATE symmath)
add_test(NAME integration_frontier COMMAND symmath_integration_frontier)
set_tests_properties(integration_frontier PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_integration_frontier)

# --- Regressão dura das potências afins (intg(sin(x*I)^4,x) recusava) ------------------------
# MESMA receita append-only: runner LOCAL + TU autorregistrado (SYM_MATH_REGISTER
# "integration_power_affine", família calculus) + add_test próprio. Produto cruzado
# {sin,cos,sinh,cosh} × potências 2..5 × argumentos afins (racionais, I, simbólicos) com
# resíduo d/dx(F)-f PROVADO — asserções duras (não pins verdes de recusa): qualquer
# regressão em row_power_reduction falha o ctest.
add_executable(symmath_integration_power_affine
  tests/runner_integration_power_affine.cpp
  tests/integration_power_affine_test.cpp)
target_link_libraries(symmath_integration_power_affine PRIVATE symmath)
add_test(NAME integration_power_affine COMMAND symmath_integration_power_affine)
set_tests_properties(integration_power_affine PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_integration_power_affine)

# --- SPRINT-2 remainder da LIB: E6 ranges-lista + n_integrate multidimensional ---------------
# MESMA receita append-only dos blocos acima: runner LOCAL + TU autorregistrado (SYM_MATH_REGISTER
# "noint_multidim", família calculus) + add_test próprio. Pins RED-first medidos antes do fix
# (evidence/s2lib_measure_before*.txt, evidence/s2lib_red_compile.log) contra GT Wolfram aquecido
# (evidence/s2lib_gt.wl). Decisões D-S2L-1..6 registradas em evidence/sprint2lib_progress.md.
add_executable(symmath_noint_multidim
  tests/runner_noint_multidim.cpp
  tests/noint_multidim_test.cpp)
target_link_libraries(symmath_noint_multidim PRIVATE symmath)
add_test(NAME noint_multidim COMMAND symmath_noint_multidim)
set_tests_properties(noint_multidim PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_noint_multidim)

# --- [STORM] Isolamento de raízes REAIS (cadeia de Sturm sobre Q[x]) + contrato de amostragem ---
# MESMA receita append-only dos blocos acima: runner LOCAL + TU autorregistrado (SYM_MATH_REGISTER
# "sturm_isolation") + add_test próprio. RED-first: pins escritos antes da implementação (estado
# prévio medido em evidence/sturm_progress.md; gap uiA corpus 226 <critical_points_not_rational>).
add_executable(symmath_math_sturm
  tests/runner_math_sturm.cpp
  tests/sturm_isolation_test.cpp)
target_link_libraries(symmath_math_sturm PRIVATE symmath)
add_test(NAME math_sturm COMMAND symmath_math_sturm)
set_tests_properties(math_sturm PROPERTIES FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO")
add_dependencies(check symmath_math_sturm)

# --- LTO de fechamento: alvos declarados DEPOIS do bloco SYMMATH_LTO acima ---------------------
# Append-only: mesmo guarda e mesmas flags do bloco principal; só fecha a lacuna dos alvos
# tardios (famílias ODE, campaign, frontier, noint_multidim, sturm). Sem SYMMATH_LTO, no-op.
if(SYMMATH_LTO AND SYMMATH_EMBEDDED_PROFILE AND NOT MINGW
   AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  foreach(lto_target IN ITEMS
              symmath_math_ode_advanced symmath_math_ode_families symmath_math_ode_target_families
              symmath_math_ode_classify symmath_math_ode_adversarial symmath_math_ndsolve_parity
              symmath_math_quantico symmath_integration_campaign symmath_transformation_stress
              symmath_integration_frontier symmath_integration_power_affine symmath_noint_multidim symmath_math_sturm)
    if(TARGET ${lto_target})
      target_compile_options(${lto_target} PRIVATE -flto)
      target_link_options(${lto_target} PRIVATE -flto)
    endif()
  endforeach()
endif()
