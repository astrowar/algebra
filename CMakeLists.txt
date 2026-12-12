cmake_minimum_required(VERSION 3.16)
project(symmath VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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
  src/core/literal.cpp
  src/core/integer.cpp
  src/core/format.cpp
  src/core/node_invariants.cpp
  src/core/equivalence.cpp
  src/core/failure.cpp
  src/core/head.cpp
  src/core/identifier_generator.cpp
  src/core/complexity.cpp
  src/core/index.cpp
  src/solver/solve.cpp
  src/solver/numeric.cpp
  src/calculus/differentiate.cpp
  src/calculus/integrate.cpp
  src/calculus/limit.cpp
  src/calculus/series.cpp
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
  src/engine/traversal.cpp
  src/engine/patterns.cpp
  src/engine/rules.cpp
  src/engine/status.cpp
)

target_include_directories(symmath PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(symmath PUBLIC cxx_std_17)

add_executable(symmath_demo examples/demo.cpp)
target_link_libraries(symmath_demo PRIVATE symmath)

add_executable(symmath_api_tour examples/api_tour.cpp)
target_link_libraries(symmath_api_tour PRIVATE symmath)

# Exemplo de fisica: formulacao do problema + conferencia externa da resposta
add_executable(physics_throw examples/physics_throw.cpp)
target_link_libraries(physics_throw PRIVATE symmath)

option(SYMMATH_SANITIZED_WSL "Registra o teste de sanitizacao ASan/UBSan/LSan no WSL" OFF)

enable_testing()
add_executable(symmath_api_test tests/api_shape_test.cpp)
target_link_libraries(symmath_api_test PRIVATE symmath)
add_test(NAME api_shape COMMAND symmath_api_test)

 # Testes de cenários de uso: fluxos completos, não forma de contrato.
add_executable(symmath_usage_test tests/usage_scenarios_test.cpp)
target_link_libraries(symmath_usage_test PRIVATE symmath)
add_dependencies(symmath_usage_test symmath_api_test)   # garante o harness compilável
add_test(NAME usage_scenarios COMMAND symmath_usage_test)

# Cheques de consistência doc/API: o apêndice D precisa estar regenerado e todo símbolo
# público declarado precisa ser exercitado por algum teste.
find_program(BASH_EXECUTABLE bash)
if(BASH_EXECUTABLE)
  add_test(NAME api_docs_inventory
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/regen_api_inventory.sh --check)
  add_test(NAME api_docs_prose_gaps
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/regen_api_inventory.sh --gaps)
  # Sanitização real só existe em Linux; roda opcionalmente para não encarecer o suite diário.
  if (SYMMATH_SANITIZED_WSL)
    add_test(NAME sanitize_wsl
             COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/sanitize_wsl.sh)
    set_tests_properties(sanitize_wsl PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  endif()

  add_test(NAME static_analysis_baseline
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/static_analysis.sh)
  set_tests_properties(static_analysis_baseline PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  add_test(NAME physics_example
           COMMAND physics_throw)
  add_test(NAME api_symbol_coverage
           COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/api_coverage.sh)
  set_tests_properties(api_docs_inventory api_docs_prose_gaps api_symbol_coverage
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()
