# symmath_ui - projeto STANDALONE da camada de texto (C99 puro + adaptador opcional).
#
# Uso:  cmake -S ui -B ui/build && cmake --build ui/build && ctest --test-dir ui/build
# O adaptive C++ (unica parte fora de C99) e OPCIONAL e OFF por padrao:
#   cmake -S ui -B ui/build -DSMU_BUILD_ADAPTER=ON \
#         -DSYMMATH_INCLUDE=<repo>/include -DSYMMATH_LIB=<caminho libsymmath.a>
# Este projeto NAO edita nem depende do CMakeLists da raiz nem do modules.manifest.

cmake_minimum_required(VERSION 3.13)
project(symmath_ui C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(SMU_BUILD_ADAPTER "compila o adaptador C++ extern \"C\" para a biblioteca" OFF)
option(SMU_SANITIZE "sanitizers no host (fuzz/memoria)" OFF)

if(MSVC)
  add_compile_options($<$<COMPILE_LANGUAGE:C>:/W4> /WX)
else()
  add_compile_options($<$<COMPILE_LANGUAGE:C>:-std=c99>
                      $<$<COMPILE_LANGUAGE:C>:-pedantic>
                      $<$<COMPILE_LANGUAGE:C>:-Wall>
                      $<$<COMPILE_LANGUAGE:C>:-Wextra>
                      $<$<COMPILE_LANGUAGE:C>:-Werror>)
  if(SMU_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

add_library(sym_ui_core STATIC
  src/util.c
  src/parser.c
  src/render_linear.c
  src/render_2d.c
  src/render_result.c
  src/lineedit.c
  src/session.c)
target_include_directories(sym_ui_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(sym_test_engine STATIC test_engine/test_engine.c)
target_include_directories(sym_test_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/test_engine)
target_link_libraries(sym_test_engine PUBLIC sym_ui_core)

enable_testing()

function(smu_test name)
  add_executable(${name} tests/${name}.c)
  target_link_libraries(${name} PRIVATE sym_ui_core sym_test_engine)
  target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
  add_test(NAME ${name} COMMAND ${name})
endfunction()

smu_test(test_parser)
smu_test(test_render)
smu_test(test_render2d)
smu_test(test_lineedit)
smu_test(test_session)
smu_test(test_fuzz)
smu_test(test_portability)
smu_test(test_regressions_c31)   # [cases-c31] regressões-da-camada-de-entrada (aditivo)

# Programa demonstrativo do nucleo com motor de teste (sem biblioteca): util para
# medidas manuais de RAM/pilha/tamanho sem tocar no adaptador.
add_executable(smu_demo examples/demo.c)
target_link_libraries(smu_demo PRIVATE sym_ui_core sym_test_engine)

# ------------------ adaptador opcional (fora do caminho C99) ------------------
if(SMU_BUILD_ADAPTER)
  enable_language(CXX)
  if(NOT DEFINED SYMMATH_INCLUDE OR NOT DEFINED SYMMATH_LIB)
    message(FATAL_ERROR
      "SMU_BUILD_ADAPTER exige -DSYMMATH_INCLUDE=<repo>/include e "
      "-DSYMMATH_LIB=<libsymmath>")
  endif()
  # [CLI-complete 6] banner com a revision do repositorio quando git existe;
  # sem git o macro some e o banner omite a rev (ausencia, nunca inventada).
  find_package(Git QUIET)
  set(SMU_GIT_REV "")
  if(GIT_FOUND)
    execute_process(
      COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
      OUTPUT_VARIABLE SMU_GIT_REV
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET)
  endif()
  add_executable(smu_adapter
    adapter/symmath_adapter.cpp
    adapter/adapter_main.c)
  target_include_directories(smu_adapter PRIVATE ${SYMMATH_INCLUDE})
  target_link_libraries(smu_adapter PRIVATE sym_ui_core ${SYMMATH_LIB})
  if(NOT SMU_GIT_REV STREQUAL "")
    target_compile_definitions(sym_ui_core PUBLIC SMU_REV="${SMU_GIT_REV}")
  endif()
  set_target_properties(smu_adapter PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  add_test(NAME smoke_adapter COMMAND smu_adapter --selftest)

  # [BATCH-ui-fixes / cases-c45] adapter-layer regression pins (CTest obligation: registered via
  # add_test under the same guarded profile; links sym_ui_core + libsymmath like the adapter itself).
  add_executable(test_regressions_c45 tests/test_regressions_c45.cpp adapter/symmath_adapter.cpp)
  target_include_directories(test_regressions_c45 PRIVATE ${SYMMATH_INCLUDE})
  target_link_libraries(test_regressions_c45 PRIVATE sym_ui_core ${SYMMATH_LIB})
  set_target_properties(test_regressions_c45 PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  add_test(NAME test_regressions_c45 COMMAND test_regressions_c45)
endif()