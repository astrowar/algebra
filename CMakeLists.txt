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
       "-ffunction-sections/-fdata-sections + --gc-sections (~40% menos binário)" OFF)
option(SYMMATH_STRICT_CHECKS
       "Roda clang-tidy com baseline no ctest (~12 s; use antes de push)" OFF)
option(SYMMATH_SANITIZED_WSL
       "Registra o teste de sanitização ASan/UBSan/LSan no WSL" OFF)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(symmath
  src/core/expression.cpp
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
  src/core/format.cpp
  src/core/head.cpp
  src/core/complexity.cpp
  src/core/equivalence.cpp
  src/core/node_invariants.cpp
  src/algebra/expand.cpp
  src/algebra/factor.cpp
  src/algebra/simplify.cpp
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
  src/calculus/differentiate.cpp
  src/calculus/integrate.cpp
  src/calculus/limit.cpp
  src/calculus/series.cpp
  src/solver/solve.cpp
  src/solver/numeric.cpp
  src/core/failure.cpp
  src/core/index.cpp
)

target_include_directories(symmath PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(symmath PUBLIC cxx_std_17)

# A definição viaja com o alvo: quem inclui os headers precisa saber qual modo está compilado.
target_compile_definitions(symmath PUBLIC
  $<$<BOOL:${SYMMATH_NO_EXCEPTIONS}>:SYMMATH_NO_EXCEPTIONS>)

if(SYMMATH_NO_EXCEPTIONS AND NOT MSVC)
  # Sem unwind tables nem typeinfo: são os ~15% de .eh_frame/.gcc_except_table medidos com bloaty.
  target_compile_options(symmath PUBLIC -fno-exceptions -fno-rtti)
elseif(SYMMATH_NO_EXCEPTIONS AND MSVC)
  target_compile_options(symmath PUBLIC /GR-)
endif()

# --- Executáveis ------------------------------------------------------------
add_executable(symmath_demo examples/demo.cpp)
target_link_libraries(symmath_demo PRIVATE symmath)

add_executable(symmath_api_tour examples/api_tour.cpp)
target_link_libraries(symmath_api_tour PRIVATE symmath)

# Exemplo de física: formulação do problema + conferência externa da resposta
add_executable(physics_throw examples/physics_throw.cpp)
target_link_libraries(physics_throw PRIVATE symmath)

enable_testing()

# Alvo `check`: roda a suíte em paralelo sem exigir flag no comando. Cada teste paga ~0,4 s só de
# inicialização de processo, então paralelizar vale mais que otimizar qualquer teste individual.
# (CTestConfig.cmake NÃO seria lido em execução local — só em fluxo CDash — por isso o alvo.)
set(CHECK_JOBS 6 CACHE STRING "Número de testes simultâneos no alvo check")
add_custom_target(check
                COMMAND ${CMAKE_CTEST_COMMAND} -j${CHECK_JOBS}
                DEPENDS symmath_api_test symmath_usage_test physics_throw
                WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
                COMMENT "Rodando a suíte com $CHECK_JOBS jobs em paralelo",
                USES_TERMINAL)


# A suíte de contratos compila nos DOIS modos: as verificações de entrada inválida usam EXPECT_REJECT,
# que mede o lançamento quando há exceção e registra a limitação quando não há.
add_executable(symmath_api_test tests/api_shape_test.cpp)
target_link_libraries(symmath_api_test PRIVATE symmath)
add_test(NAME api_shape COMMAND symmath_api_test)

add_executable(symmath_usage_test tests/usage_scenarios_test.cpp)
target_link_libraries(symmath_usage_test PRIVATE symmath)
add_test(NAME usage_scenarios COMMAND symmath_usage_test)

# Cheques de consistência doc/API: apêndice D regenerado e todo símbolo público exercitado.
find_program(BASH_EXECUTABLE bash)
if(BASH_EXECUTABLE)
  add_test(NAME api_docs_inventory
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/regen_api_inventory.sh --check)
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
  add_test(NAME api_symbol_coverage
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/api_coverage.sh)
  set_tests_properties(api_docs_inventory api_surface_signatures api_symbol_coverage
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
  foreach(target IN ITEMS symmath_demo symmath_api_tour physics_throw symmath_usage_test)
    if(TARGET ${target})
      target_link_options(${target} PRIVATE "-Wl,--gc-sections")
    endif()
  endforeach()
endif()