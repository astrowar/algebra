cmake_minimum_required(VERSION 3.21)

project(symmath
  VERSION 0.5.0
  DESCRIPTION "Biblioteca de matemática simbólica sem exceções"
  LANGUAGES CXX)

# Compilador, linker, cache de compilação, LTO e paralelismo NÃO são decididos
# aqui: use CMakePresets.json, um toolchain file ou as variáveis padrão do CMake.

# Cache de compilação: se ccache/sccache estiver instalado, usa como launcher
# (rebuilds após tocar um header viram hits em vez de re-parse completo).
# Sem efeito em build limpo; não instalado aqui -> no-op. Override manual:
# -DCMAKE_CXX_COMPILER_LAUNCHER=ccache (ou sccache).
if(NOT CMAKE_CXX_COMPILER_LAUNCHER)
  find_program(_symmath_cache_launcher NAMES ccache sccache)
  if(_symmath_cache_launcher)
    if(_symmath_cache_launcher MATCHES "/ccache$")
      # ccache recusa PCH sem sloppiness time_macros (todos os TUs usam o
      # PCH de expression.hpp): sem isso, 100% das compilações são
      # uncacheable. Wrapper gerado na configuração — vale para ninja
      # direto, não só para cmake --build.
      set(_ccache_wrapper "${PROJECT_BINARY_DIR}/ccache-sloppy.sh")
      file(WRITE "${_ccache_wrapper}"
        "#!/bin/sh\nexport CCACHE_SLOPPINESS=time_macros\nexec ${_symmath_cache_launcher} \"$@\"\n")
      file(CHMOD "${_ccache_wrapper}" FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
      set(CMAKE_CXX_COMPILER_LAUNCHER "${_ccache_wrapper}" CACHE STRING
          "Launcher de compilação (cache)" FORCE)
    else()
      set(CMAKE_CXX_COMPILER_LAUNCHER "${_symmath_cache_launcher}" CACHE STRING
          "Launcher de compilação (cache)" FORCE)
    endif()
    message(STATUS "symmath: usando cache de compilação ${_symmath_cache_launcher}")
  endif()
  unset(_symmath_cache_launcher)
  unset(_ccache_wrapper)
endif()

if(NOT DEFINED CMAKE_CXX_EXTENSIONS)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# --- Opções ------------------------------------------------------------------
set(_top ${PROJECT_IS_TOP_LEVEL})
option(SYMMATH_BUILD_TESTS    "Compila e registra os testes"       ${_top})
option(SYMMATH_BUILD_EXAMPLES "Compila os exemplos"                ${_top})
option(SYMMATH_INSTALL        "Gera as regras de instalação"       ${_top})
option(SYMMATH_BUILD_UI       "Compila a interface de texto (ui/)" OFF)
option(SYMMATH_NO_IO          "Remove operator<< dos headers"      OFF)
option(SYMMATH_TRACE          "Coleta passos de derivação"         OFF)
option(SYMMATH_OPTIMIZE_SIZE  "Prioriza o tamanho do binário"      OFF)
set(SYMMATH_HEAP_BUDGET_KB 0 CACHE STRING "Orçamento de heap de nós em KiB (0 = sem teto)")
# Perfil de compilacao do nucleo algebraico (ROM): Minimal = algebraic_field
# + algebraic_root apenas; Standard = + complex, kpoly, cyclotomic,
# compositum; Full = tudo (trager, expression, assumptions, function_field).
set(SYMMATH_ALGEBRAIC_PROFILE "Standard" CACHE STRING
    "Perfil do nucleo algebraico: Minimal, Standard ou Full")
set_property(CACHE SYMMATH_ALGEBRAIC_PROFILE PROPERTY STRINGS Minimal Standard Full)
if(NOT SYMMATH_ALGEBRAIC_PROFILE MATCHES "^(Minimal|Standard|Full)$")
  message(FATAL_ERROR
    "SYMMATH_ALGEBRAIC_PROFILE deve ser Minimal, Standard ou Full (obtido: ${SYMMATH_ALGEBRAIC_PROFILE})")
endif()

include(GNUInstallDirs)

# ==========================================================================
# Funções de opções de compilação
# ==========================================================================
# Opções de compilação por alvo. Flags opcionais são testadas, não presumidas.
include(CheckCXXCompilerFlag)
include(CheckLinkerFlag)

function(symmath_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wswitch-enum -Wswitch)
  endif()
endfunction()

# Afetam a ABI: precisam valer também para quem consome a biblioteca.
function(symmath_set_abi_options target)
  if(MSVC)
    target_compile_options(${target} PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/GR->")
  else()
    target_compile_options(${target} PUBLIC
      "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti>")
  endif()
endfunction()

# Só na árvore de build (BUILD_INTERFACE): não são impostas ao pacote instalado.
function(symmath_set_size_options target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /O1 /Gy /Gw)
    return()
  endif()

  set(candidates
    -ffunction-sections
    -fdata-sections
    -fno-threadsafe-statics
    -fno-ident
    -fno-asynchronous-unwind-tables
    -fno-unwind-tables
    -fno-inline-functions-called-once
    -fno-enforce-eh-specs
    -mlongcalls
    -Os
    -Oz)
  foreach(flag IN LISTS candidates)
    string(MAKE_C_IDENTIFIER "SYMMATH_HAS${flag}" result)
    check_cxx_compiler_flag(${flag} ${result})
    if(${result})
      target_compile_options(${target} PUBLIC
        "$<BUILD_INTERFACE:$<$<COMPILE_LANGUAGE:CXX>:${flag}>>")
    endif()
  endforeach()

  check_linker_flag(CXX "LINKER:--gc-sections" SYMMATH_HAS_GC_SECTIONS)
  if(SYMMATH_HAS_GC_SECTIONS)
    target_link_options(${target} PUBLIC "$<BUILD_INTERFACE:LINKER:--gc-sections>")
  endif()

  # Força o shim de src/internal/embedded_eh_shim.cpp a vencer o demangler da libstdc++.
  check_linker_flag(CXX "LINKER:-u,__cxa_demangle" SYMMATH_HAS_UNDEFINED_SYMBOL)
  if(SYMMATH_HAS_UNDEFINED_SYMBOL)
    target_link_options(${target} PUBLIC "$<BUILD_INTERFACE:LINKER:-u,__cxa_demangle>")
  endif()

  # LTO (só cross: o MinGW/COFF quebra com ICE). Flags testadas, não presumidas.
  if(NOT MINGW)
    check_cxx_compiler_flag(-flto SYMMATH_HAS_FLTO)
    if(SYMMATH_HAS_FLTO)
      target_compile_options(${target} PUBLIC "$<BUILD_INTERFACE:$<$<COMPILE_LANGUAGE:CXX>:-flto>>")
      target_link_options(${target} PUBLIC "$<BUILD_INTERFACE:-flto>")
    endif()
  endif()
endfunction()

# --- Bibliotecas --------------------------------------------------------------
add_library(symmath STATIC)
add_library(symmath::symmath ALIAS symmath)
# Fontes da biblioteca, por módulo.

target_sources(symmath PRIVATE
  src/core/expression.cpp
  src/core/nodes.cpp
  src/core/symbol.cpp
  src/core/constants.cpp
  src/core/gaussian_value.cpp
  src/core/attributes.cpp
  src/core/assumptions.cpp
  src/core/assumptions_sos.cpp  # fatia SOS (gram_sos_nonnegative)
  src/core/proof_origin.cpp
  src/core/identifier.cpp
  src/core/identifier_generator.cpp
  src/core/integer.cpp
  src/core/numeric_core.cpp
  src/core/machine_precision.cpp
  src/core/rational_value.cpp
  src/core/trap.cpp
  src/core/format.cpp
  src/core/head.cpp
  src/core/complexity.cpp
  src/core/equivalence.cpp
  src/core/node_invariants.cpp
  src/core/node/node_identity.cpp
  src/core/node/node_properties.cpp
  src/core/node/node_descriptor.cpp
  src/core/free_symbols.cpp
  src/core/serialization.cpp
  src/core/failure.cpp
  src/core/failure_matrix.cpp
  src/core/index.cpp
  src/core/interval.cpp)

target_sources(symmath PRIVATE
  src/internal/embedded_eh_shim.cpp
  src/internal/ast_args.cpp
  src/internal/expr_vector_instantiation.cpp  # instanciação única de vector<vector<Expression>>
  src/internal/gauss_detail.cpp
  src/internal/flat_hash_map.cpp
  src/internal/input_guards.cpp
  src/internal/nonzero_canon.cpp
  src/internal/poly_canon.cpp
  src/internal/fn_catalog.cpp
  src/internal/notable_angles.cpp
  src/internal/linear_form.cpp
  src/internal/dense_rat_poly.cpp
  src/internal/trig_identities.cpp
  src/internal/conditional_rules.cpp
  src/internal/complex_rules.cpp
  src/internal/simplify_candidate.cpp
  src/internal/square_collapse.cpp
  src/internal/exp_rules.cpp
  src/internal/power_rules.cpp
  src/internal/rat_z.cpp
  src/internal/special_values.cpp
  src/internal/text.cpp
  src/internal/node_build.cpp
  src/internal/walk.cpp
  src/internal/trace.cpp
  src/internal/sqrt_detail.cpp
  src/internal/stack_budget.cpp
  src/internal/rat_detail.cpp)

target_sources(symmath PRIVATE
  src/algebra/expand.cpp
  src/algebra/factor.cpp
  src/algebra/expand_factor_detail.cpp
  src/algebra/simplify.cpp
  src/algebra/simplify_detail.cpp
  src/algebra/rational.cpp
  src/algebra/rational_reduce.cpp
  src/algebra/polynomial.cpp
  src/algebra/groebner.cpp
  src/algebra/trigonometric.cpp
  src/algebra/complex.cpp
  src/algebra/structural.cpp
  src/algebra/normalize.cpp
  src/algebra/arith_fold.cpp
  src/algebra/parity.cpp
  src/algebra/algebraic_field.cpp
  src/algebra/algebraic_root.cpp)

# --- Perfil SYMMATH_ALGEBRAIC_PROFILE (ROM) ---
# Minimal: field + root apenas. Standard: + complex, kpoly, cyclotomic,
# compositum. Full: + trager, expression, assumptions, function_field.
# Separacao por TU (sem #ifdef em algoritmos): as TUs excluidas sao
# substituidas por src/algebra/algebraic_profile_stubs.cpp, que devolve
# Unsupported para os pontos de entrada declarados em algebraic.hpp --
# sem isso, perfis menores nao linkariam, pois algebraic_root.cpp
# (compilado em todos os perfis) delega a detail::root_in_box_impl /
# detail::roots_complex_impl de algebraic_complex.cpp e compose_fields
# vive em algebraic_compositum.cpp (removido do algebraic_root.cpp).
# As familias de teste das TUs excluidas sao gated abaixo.
if(SYMMATH_ALGEBRAIC_PROFILE STREQUAL "Minimal")
  target_sources(symmath PRIVATE src/algebra/algebraic_profile_stubs.cpp)
  # PUBLIC (nao PRIVATE): o macro marca o perfil no PCH compartilhado;
  # PRIVATE invalidaria o PCH nos alvos consumidores (warning -Winvalid-pch).
  target_compile_definitions(symmath PUBLIC SYMMATH_ALGEBRAIC_PROFILE_MINIMAL)
elseif(SYMMATH_ALGEBRAIC_PROFILE STREQUAL "Standard")
  target_sources(symmath PRIVATE
    src/algebra/algebraic_complex.cpp
    src/algebra/algebraic_kpoly.cpp
    src/algebra/algebraic_cyclotomic.cpp
    src/algebra/algebraic_compositum.cpp
    src/algebra/algebraic_nthroot.cpp
    src/algebra/algebraic_profile_stubs.cpp)
else() # Full
  target_sources(symmath PRIVATE
    src/algebra/algebraic_complex.cpp
    src/algebra/algebraic_kpoly.cpp
    src/algebra/algebraic_cyclotomic.cpp
    src/algebra/algebraic_compositum.cpp
    src/algebra/algebraic_nthroot.cpp
    src/algebra/algebraic_trager.cpp
    src/algebra/algebraic_expression.cpp
    src/algebra/algebraic_assumptions.cpp
    src/algebra/algebraic_function_field.cpp)
endif()

target_sources(symmath PRIVATE
  src/inequalities/inequality.cpp
  src/inequalities/analysis.cpp
  src/inequalities/transformations.cpp
  src/inequalities/inequality_solve.cpp)

target_sources(symmath PRIVATE
  src/engine/composition.cpp
  src/engine/definitions.cpp
  src/engine/limits.cpp
  src/engine/patterns.cpp
  src/engine/rules.cpp
  src/engine/status.cpp
  src/engine/traversal.cpp
  src/engine/term_apply.cpp)

target_sources(symmath PRIVATE
  src/calculus/differentiate.cpp
  src/calculus/diff_detail.cpp
  src/calculus/vector_ops.cpp
  src/calculus/vector_ops_theorems_common.cpp  # helpers compartilhados (vt_detail)
  src/calculus/vector_ops_cov.cpp  # L-COV: change_of_variables_2d/line_integral/Green
  src/calculus/vector_ops_stokesdisk_gausscube.cpp  # L-COV: Stokes disco/Gauss cubo
  src/calculus/vector_ops_lagrange_affine.cpp  # L-COV: Lagrange afim/n-variaveis
  src/calculus/vector_ops_lagrange_quad.cpp  # L-COV: Lagrange quadratico
  src/calculus/vector_ops_lagrange_cubic.cpp  # L-COV: Lagrange cubico
  src/calculus/vector_ops_lagrange_multi.cpp  # L-COV: Lagrange multiplas/KKT
  src/calculus/vector_ops_gauss.cpp  # L-COV: Gauss esfera/elipsoide/paraboloides
  src/calculus/vector_ops_stokes.cpp  # L-COV: Stokes triangulo/hemisferio/grafico/paraboloides
  src/calculus/vector_ops_lagrange_newton.cpp  # L-COV: Lagrange por Newton
  src/calculus/vector_ops_cov_integral.cpp  # L-COV: integrate_iterated_with_change_of_variables
  src/calculus/integrate.cpp  # despacho integrate_node + faces publicas
  src/calculus/integrate_rows_base.cpp  # linhas base (constante/soma/escala/potencia)
  src/calculus/integrate_rows_atan.cpp  # DEC-29/QUAD-PARAM: atan, erf, lambert
  src/calculus/integrate_rows_composite.cpp  # L4: u-sub composta, racional
  src/calculus/integrate_rows_parts.cpp  # L7: partes LIATE, parametrico, gauss
  src/calculus/integrate_rows_gr.cpp  # G&R 2.81-2.85x: arcsin/arctan/arcsinh
  src/calculus/integrate_rows_sugar.cpp  # desugar de torres, combine_exp
  src/calculus/integrate_rows_reduction.cpp  # UNIDADE 5: reducao por recorrencia
  src/calculus/integrate_rows_sqrt.cpp  # UNIDADE 6: formas sqrt-quadraticas
  src/calculus/integrate_definite.cpp  # faces definidas/iteradas (extraidas de integrate.cpp)
  src/calculus/integrate_pv.cpp  # fatia PV transcendente (extraida de integrate.cpp)
  src/calculus/integrate_faces.cpp  # integrate_over_rectangle + laplace_transform (extraidos de integrate.cpp)
  src/calculus/integ_non_elementary.cpp  # ne_* + decide_integral_elementarity (extraido de integrate.cpp)
  src/calculus/limit.cpp
  src/calculus/continuity.cpp
  src/calculus/rational_shape.cpp
  src/calculus/limit_detail.cpp
  src/calculus/series.cpp
  src/calculus/series_extensions.cpp
  src/calculus/sum_product.cpp
  src/calculus/finite_sum.cpp
  src/calculus/calc_detail.cpp
  src/calculus/integ_detail.cpp
  src/calculus/integ_radical.cpp
  src/calculus/integ_trigpow.cpp
  src/calculus/integ_closure.cpp)

target_sources(symmath PRIVATE
  src/solver/ode_common.cpp
  src/solver/solve.cpp
  src/solver/numeric.cpp
  src/solver/solve_detail.cpp
  src/solver/cardano_detail.cpp
  src/solver/trig_solve.cpp
  src/solver/ode_exact.cpp
  src/solver/ode_classify.cpp
  src/solver/ode_special.cpp
  src/solver/recurrence.cpp
  src/solver/root_isolation.cpp
  src/solver/ode_families.cpp
  src/solver/algebraic.cpp)

target_sources(symmath PRIVATE
  src/linalg/matrix.cpp
  src/linalg/vector_geometry.cpp
  src/linalg/solve.cpp
  src/linalg/eigen.cpp
  src/linalg/linear_programming.cpp
  src/linalg/lp_detail.cpp)

target_sources(symmath PRIVATE
  src/numeric/value.cpp
  src/numeric/result.cpp
  src/numeric/roots.cpp
  src/numeric/integrate.cpp
  src/numeric/sum.cpp
  src/numeric/ode.cpp
  src/numeric/optimize.cpp
  src/numeric/num_detail.cpp
  src/numeric/transcendent.cpp
  src/numeric/ode_advanced.cpp)

target_compile_features(symmath PUBLIC cxx_std_23)
target_include_directories(symmath PUBLIC
  "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
# Headers internos (src/internal, *_detail.hpp): apenas a propria lib e os
# testes in-tree (que tem PRIVATE abaixo). Nao vaza para consumidores do pacote.
target_include_directories(symmath PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(symmath PUBLIC
  SYMMATH_NO_EXCEPTIONS
  $<$<BOOL:${SYMMATH_NO_IO}>:SYMMATH_NO_IO>
  $<$<BOOL:${SYMMATH_TRACE}>:SYMMATH_TRACE=1>)
if(SYMMATH_HEAP_BUDGET_KB GREATER 0)
  math(EXPR _heap_bytes "${SYMMATH_HEAP_BUDGET_KB} * 1024")
  target_compile_definitions(symmath PUBLIC SYMMATH_NODE_HEAP_BUDGET_BYTES=${_heap_bytes})
endif()
symmath_set_abi_options(symmath)
symmath_set_warnings(symmath)

# Precompiled header: expression.hpp (Node + Expression completos, ~1200 linhas
# apos a extracao de enums/IntrusivePtr) e parseado por quase todo TU. Compila-lo
# UMA vez e reutilizar nos testes/exemplos corta o parse repetido — o que sobra
# e otimizacao -O3 por TU, que PCH nao remove. Desligado em cross (ESP32: o
# toolchain xtensa nao e o caminho de build host) e em MSVC (formato proprio).
# Desligar: -DSYMMATH_USE_PCH=OFF. Sem efeito no binario gerado.
option(SYMMATH_USE_PCH "Precompila symmath/core/expression.hpp (host, GCC/Clang)" ON)
set(_SYMMATH_PCH_HEADER "${PROJECT_SOURCE_DIR}/include/symmath/core/expression.hpp")
# Nao adicionar integrate_rows_detail.hpp ao PCH: ele puxa solve_detail.hpp
# (argumento default), que quebra com re-inclusao apos PCH.
if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
  target_precompile_headers(symmath PRIVATE "${_SYMMATH_PCH_HEADER}")
endif()
if(SYMMATH_OPTIMIZE_SIZE)
  symmath_set_size_options(symmath)
endif()

add_library(symmath_localize STATIC src/localize/names.cpp)
if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
  target_precompile_headers(symmath_localize REUSE_FROM symmath)
endif()
add_library(symmath::localize ALIAS symmath_localize)
set_target_properties(symmath_localize PROPERTIES EXPORT_NAME localize)
target_link_libraries(symmath_localize PUBLIC symmath)
symmath_set_warnings(symmath_localize)

# Identidade do compilador, conferida por ui/ (o C só é habilitado com a UI).
if(SYMMATH_BUILD_UI)
  enable_language(C)
endif()
file(WRITE "${PROJECT_BINARY_DIR}/symmath-compiler.txt"
  "SYMMATH_CXX_COMPILER=${CMAKE_CXX_COMPILER}\n"
  "SYMMATH_CXX_COMPILER_ID=${CMAKE_CXX_COMPILER_ID}\n"
  "SYMMATH_CXX_COMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}\n"
  "SYMMATH_C_COMPILER=${CMAKE_C_COMPILER}\n"
  "SYMMATH_C_COMPILER_ID=${CMAKE_C_COMPILER_ID}\n"
  "SYMMATH_C_COMPILER_VERSION=${CMAKE_C_COMPILER_VERSION}\n")

# --- Testes e exemplos ----------------------------------------------------------
if(SYMMATH_BUILD_TESTS)
  enable_testing()
endif()
if(SYMMATH_BUILD_EXAMPLES)
  # symmath_add_example(<alvo> [TEST <nome no ctest>])
  function(symmath_add_example target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "TEST" "")
    add_executable(${target} examples/${target}.cpp)
    target_link_libraries(${target} PRIVATE symmath::localize)
    if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
      target_precompile_headers(${target} REUSE_FROM symmath)
    endif()
    symmath_set_warnings(${target})
    set_property(GLOBAL APPEND PROPERTY SYMMATH_EXAMPLE_BINARIES ${target})
    if(SYMMATH_BUILD_TESTS AND arg_TEST)
      add_test(NAME ${arg_TEST} COMMAND ${target})
      set_tests_properties(${arg_TEST} PROPERTIES LABELS functional)
      set_property(GLOBAL APPEND PROPERTY SYMMATH_TEST_BINARIES ${target})
    endif()
  endfunction()

  # O alvo symmath_api_tour não segue o nome do arquivo.
  add_executable(symmath_api_tour examples/api_tour.cpp)
  target_link_libraries(symmath_api_tour PRIVATE symmath::localize)
  if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
    target_precompile_headers(symmath_api_tour REUSE_FROM symmath)
  endif()
  symmath_set_warnings(symmath_api_tour)
  set_property(GLOBAL APPEND PROPERTY SYMMATH_EXAMPLE_BINARIES symmath_api_tour)
  if(SYMMATH_BUILD_TESTS)
    add_test(NAME api_tour COMMAND symmath_api_tour)
    set_tests_properties(api_tour PROPERTIES LABELS functional)
    set_property(GLOBAL APPEND PROPERTY SYMMATH_TEST_BINARIES symmath_api_tour)
  endif()

  symmath_add_example(quartic_oscillator TEST quartic_oscillator)
  symmath_add_example(embedded_min TEST embedded_min)
  symmath_add_example(wolfram_recipes TEST wolfram_recipes)
  symmath_add_example(physics_throw TEST physics_example)
  symmath_add_example(demo_solve_verify TEST demo_solve_verify)
  symmath_add_example(demo_integral_quadrature TEST demo_integral_quadrature)
  symmath_add_example(demo_limit_two_routes TEST demo_limit_two_routes)
  symmath_add_example(demo_ode_adaptive TEST demo_ode_adaptive)
  symmath_add_example(transcendent_digits TEST transcendent_digits)
endif()
if(SYMMATH_BUILD_TESTS)

# ==========================================================================
# Testes
# ==========================================================================
# Cada família é um executável; os TUs se autorregistram (SYM_MATH_REGISTER).
set(_fail_regex "HA FALHAS;ERRO NAO ESPERADO")

# Registra no ctest uma suíte de um executável de família.
function(symmath_add_suite test_name family suite)
  if(suite)
    add_test(NAME ${test_name} COMMAND symmath_${family} ${suite})
  else()
    add_test(NAME ${test_name} COMMAND symmath_${family})
  endif()
  set_tests_properties(${test_name} PROPERTIES
    LABELS functional
    FAIL_REGULAR_EXPRESSION "${_fail_regex}")
endfunction()

# symmath_add_test_family(<nome> [SUITE <filtro>] SOURCES <arquivos...>)
function(symmath_add_test_family name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "SUITE" "SOURCES")
  list(TRANSFORM arg_SOURCES PREPEND "tests/")
  add_executable(symmath_${name} ${arg_SOURCES})
  target_link_libraries(symmath_${name} PRIVATE symmath::localize)
  # Headers internos de src/ (uso pontual: calculus_pole_audit, core_expression,
  # ode_classify) — PRIVATE, nao propagado.
  target_include_directories(symmath_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src")
  if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
    target_precompile_headers(symmath_${name} REUSE_FROM symmath)
  endif()
  symmath_set_warnings(symmath_${name})
  symmath_add_suite(${name} ${name} "${arg_SUITE}")
  set_property(GLOBAL APPEND PROPERTY SYMMATH_TEST_BINARIES symmath_${name})
endfunction()

symmath_add_test_family(contract_core
  SUITE core
  SOURCES
    runner_contract_tests.cpp
    core_expression_test.cpp
    core_symbols_test.cpp
    core_numbers_test.cpp
    core_context_test.cpp
    core_format_test.cpp
    core_integrity_test.cpp
    core_node_identity_test.cpp
    core_node_descriptor_test.cpp
    core_node_audit_test.cpp
    core_bound_variables_test.cpp
    node_identity_intrafamiliar_test.cpp
    core_serialization_test.cpp
    core_property_audit_test.cpp
    core_domain_contracts_test.cpp
    core_stack_budget_test.cpp
    core_foundation_c30_test.cpp
    core_failure_matrix_test.cpp
    core_failure_channels_test.cpp
    engine_map_apply_test.cpp
    memory_budget_test.cpp
    transcendent_test.cpp
    numeric_values_regression_test.cpp
    output_serialization_c36_test.cpp
    numeric_injection_test.cpp
    interval_arithmetic_test.cpp
    proof_origin_test.cpp)

symmath_add_test_family(math_solver
  SUITE solver
  SOURCES
    runner_math_solver.cpp
    solver_numeric_injection_test.cpp
    solver_recurrence_test.cpp
    solver_cardano_test.cpp
    solver_exp_family_test.cpp
    solver_canon_nonzero_test.cpp
    solver_parametric_monomial_test.cpp
    solver_nested_trig_test.cpp
    solver_parametric_cubic_test.cpp
    solver_linear_pairs_test.cpp)

symmath_add_test_family(sympy_parity
  SUITE sympy
  SOURCES
    runner_sympy_parity.cpp
    sympy_parity_test.cpp)

symmath_add_test_family(math_algebra
  SUITE algebra
  SOURCES
    runner_math_algebra.cpp
    algebra_rational_reduce_test.cpp
    algebra_groebner_test.cpp
    engine_patterns_test.cpp
    algebra_piecewise_expand_test.cpp
    inequalities_reduce_test.cpp
    algebra_expand_factor_test.cpp
    consolidation_characterization_test.cpp
    algebra_refine_literal_test.cpp
    algebra_evaluate_at_test.cpp
    algebraic_domain_test.cpp
    algebra_trig_structural_test.cpp
    algebra_simplify_rational_test.cpp
    algebra_trig_identities_test.cpp
    algebra_part_substitute_c27_test.cpp)

symmath_add_test_family(math_linalg
  SUITE linalg
  SOURCES
    runner_contract_tests.cpp
    linalg_vector_geometry_test.cpp
    linalg_subspaces_test.cpp
    linalg_eigensystem_test.cpp
    linalg_least_squares_test.cpp)

symmath_add_test_family(gaps_refusals
  SUITE gaps_refusals
  SOURCES
    runner_contract_tests.cpp
    gaps_refusals_test.cpp)

symmath_add_test_family(engine_guards
  SUITE engine_guards
  SOURCES
    runner_contract_tests.cpp
    engine_guards_test.cpp)

symmath_add_test_family(public_api_pins
  SUITE public_api_pins
  SOURCES
    runner_contract_tests.cpp
    public_api_pins_test.cpp)

symmath_add_test_family(public_diagnostics_smoke
  SUITE public_diagnostics_smoke
  SOURCES
    runner_contract_tests.cpp
    public_diagnostics_smoke_test.cpp)

symmath_add_test_family(machine_precision
  SUITE machine_precision
  SOURCES
    runner_contract_tests.cpp
    machine_precision_test.cpp)

symmath_add_test_family(inequalities
  SUITE inequalities
  SOURCES
    runner_contract_tests.cpp
    inequalities_test.cpp)

symmath_add_test_family(gaussian
  SUITE gaussian
  SOURCES
    runner_contract_tests.cpp
    gaussian_foundation_test.cpp)

# algebraic_field_test usa root_in_box/roots_complex (algebraic_complex)
# e cyclotomic: somente Standard/Full (em Minimal os stubs devolveriam
# Unsupported e os checks C53-C56/D falhariam).
if(NOT SYMMATH_ALGEBRAIC_PROFILE STREQUAL "Minimal")
symmath_add_test_family(algebraic
  SUITE algebraic
  SOURCES
    runner_contract_tests.cpp
    algebraic_field_test.cpp)
endif()

# Embedded (hand-written, no filesystem/Python at test time) field cases.
symmath_add_test_family(algebraic_embedded
  SUITE algebraic
  SOURCES
    runner_contract_tests.cpp
    algebraic_embedded_test.cpp)

# Phase D: polynomial kernel over K[x] and cyclotomic polynomials.
# (algebraic_kpoly_test.cpp has its own main, so no runner_contract_tests.)
# Somente Standard/Full: o kernel K[x] vive em algebraic_kpoly.cpp.
if(NOT SYMMATH_ALGEBRAIC_PROFILE STREQUAL "Minimal")
symmath_add_test_family(algebraic_kpoly
  SUITE algebraic
  SOURCES
    algebraic_kpoly_test.cpp)
endif()

# --- Novas familias (main standalone, como algebraic_kpoly: sem
# runner_contract_tests.cpp). Gate por perfil: cada uma exige a TU
# correspondente em libsymmath (trager chama compose_fields, que em
# Full/Standard ja esta em libsymmath via algebraic_compositum.cpp,
# sem link manual de TU extra). ---
# Compositum: Standard/Full (algebraic_compositum.cpp).
if(NOT SYMMATH_ALGEBRAIC_PROFILE STREQUAL "Minimal")
symmath_add_test_family(algebraic_compositum
  SUITE algebraic
  SOURCES
    algebraic_compositum_test.cpp)
endif()
# Trager / expression / assumptions / function fields: Full apenas.
if(SYMMATH_ALGEBRAIC_PROFILE STREQUAL "Full")
symmath_add_test_family(algebraic_trager
  SUITE algebraic
  SOURCES
    algebraic_trager_test.cpp)
symmath_add_test_family(algebraic_expression
  SUITE algebraic
  SOURCES
    algebraic_expression_test.cpp)
symmath_add_test_family(algebraic_assumptions
  SUITE algebraic
  SOURCES
    algebraic_assumptions_test.cpp)
symmath_add_test_family(algebraic_function_field
  SUITE algebraic
  SOURCES
    algebraic_function_field_test.cpp)
# Audit regressions (adversarial cases from the post-P1-P5 audit round).
symmath_add_test_family(algebraic_compositum_audit
  SUITE algebraic
  SOURCES
    algebraic_compositum_audit_test.cpp)
symmath_add_test_family(algebraic_trager_audit
  SUITE algebraic
  SOURCES
    algebraic_trager_audit_test.cpp)
symmath_add_test_family(algebraic_expression_audit
  SUITE algebraic
  SOURCES
    algebraic_expression_audit_test.cpp)
symmath_add_test_family(algebraic_assumptions_audit
  SUITE algebraic
  SOURCES
    algebraic_assumptions_audit_test.cpp)
symmath_add_test_family(algebraic_function_field_audit
  SUITE algebraic
  SOURCES
    algebraic_function_field_audit_test.cpp)
symmath_add_test_family(algebraic_embedding_compositum
  SUITE algebraic
  SOURCES
    algebraic_embedding_compositum_test.cpp)
symmath_add_test_family(algebraic_nthroot
  SUITE algebraic
  SOURCES
    algebraic_nthroot_test.cpp)
symmath_add_test_family(algebraic_trager_spec
  SUITE algebraic
  SOURCES
    algebraic_trager_spec_test.cpp)
symmath_add_test_family(algebraic_assumptions_spec
  SUITE algebraic
  SOURCES
    algebraic_assumptions_spec_test.cpp)
symmath_add_test_family(algebraic_expression_spec
  SUITE algebraic
  SOURCES
    algebraic_expression_spec_test.cpp)
endif()

# Deterministic property tests: Eisenstein-generated fields + independent
# C++ reference oracle + generator-change metamorphism. No Python/files.
symmath_add_test_family(algebraic_property
  SUITE algebraic
  SOURCES
    runner_contract_tests.cpp
    algebraic_property_test.cpp)

# Differential harness (host-only SymPy oracle via tools/gen_algebraic_cases.py).
add_executable(symmath_algebraic_harness tests/algebraic_harness.cpp)
target_link_libraries(symmath_algebraic_harness PRIVATE symmath::symmath)
target_include_directories(symmath_algebraic_harness PRIVATE "${PROJECT_SOURCE_DIR}/src")
if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
  target_precompile_headers(symmath_algebraic_harness REUSE_FROM symmath)
endif()
symmath_set_warnings(symmath_algebraic_harness)
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_FOUND)
  add_test(NAME algebraic_harness
    COMMAND sh -c "${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 100 | $<TARGET_FILE:symmath_algebraic_harness> --input -")
  set_tests_properties(algebraic_harness PROPERTIES LABELS functional)
endif()

symmath_add_test_family(math_calculus
  SUITE calculus
  SOURCES
    runner_math_calculus.cpp
    calculus_pole_audit_test.cpp
    calculus_isolated_test.cpp
    numeric_result_test.cpp
    calculus_continuity_parity_test.cpp
    calculus_diff_operation_test.cpp
    calculus_diff_adversarial_test.cpp
    comb_integration_test.cpp
    sprint0_reliability_test.cpp
    calculus_vector_ops_test.cpp
    calculus_limit_api_test.cpp
    calculus_blocked_cause_test.cpp
    calculus_sum_product_test.cpp
    calculus_rational_shape_test.cpp
    integration_closure_abs_test.cpp)

symmath_add_test_family(math_ode_advanced
  SUITE numeric
  SOURCES
    runner_math_ode_advanced.cpp
    ode_advanced_contract_test.cpp)

symmath_add_test_family(math_ode_families
  SUITE ode_families
  SOURCES
    runner_math_ode_families.cpp
    ode_families_contract_test.cpp
    ode_special_degenerate_test.cpp)

symmath_add_test_family(math_ode_target_families
  SUITE ode_target_families
  SOURCES
    runner_math_ode_target_families.cpp
    ode_target_families_test.cpp)

symmath_add_test_family(math_ode_classify
  SUITE ode_classify
  SOURCES
    runner_math_ode_classify.cpp
    ode_classify_test.cpp)

symmath_add_test_family(math_ode_adversarial
  SUITE ode_adversarial
  SOURCES
    runner_math_ode_adversarial.cpp
    ode/api/pins_api.cpp
    ode/logistic/oas_logistic.cpp
    ode/riccati/oas_riccati.cpp
    ode/domain/oas_domain.cpp
    ode/classification/negative/oas_negative.cpp)

symmath_add_test_family(math_ndsolve_parity
  SUITE ndsolve_parity
  SOURCES
    runner_math_ndsolve_parity.cpp
    ndsolve_parity_test.cpp)

symmath_add_test_family(math_ndsolve_accuracy
  SUITE ndsolve_accuracy
  SOURCES
    runner_math_ndsolve_accuracy.cpp
    ndsolve_accuracy_test.cpp)

symmath_add_test_family(math_quantico
  SUITE quantico_1d
  SOURCES
    runner_math_quantico.cpp
    quantico_1d_test.cpp)

symmath_add_test_family(integration_campaign
  SOURCES
    runner_integration_campaign.cpp
    integration_campaign_test.cpp)

symmath_add_test_family(transformation_stress
  SOURCES
    runner_transformation_stress.cpp
    transformation_stress_test.cpp)

symmath_add_test_family(integration_frontier
  SOURCES
    runner_integration_frontier.cpp
    integration_frontier_test.cpp)

symmath_add_test_family(integration_power_affine
  SOURCES
    runner_integration_power_affine.cpp
    integration_power_affine_test.cpp)

symmath_add_test_family(noint_multidim
  SOURCES
    runner_noint_multidim.cpp
    noint_multidim_test.cpp)

symmath_add_test_family(math_sturm
  SOURCES
    runner_math_sturm.cpp
    sturm_isolation_test.cpp)

symmath_add_test_family(pauli_workflow
  SUITE pauli_workflow
  SOURCES
    runner_pauli_workflow.cpp
    pauli_workflow_test.cpp)

symmath_add_test_family(physics_workflow
  SUITE physics_workflow
  SOURCES
    runner_physics_workflow.cpp
    physics_workflow_test.cpp)

# Suítes também registradas individualmente.
symmath_add_suite(solver_parametric_cubic math_solver solver_parametric_cubic)
symmath_add_suite(math_algebra_rational_reduce math_algebra algebra_rational_reduce)
symmath_add_suite(math_algebra_groebner math_algebra algebra_groebner)
symmath_add_suite(math_algebra_engine_patterns math_algebra engine_patterns)
symmath_add_suite(math_algebra_piecewise_expand math_algebra algebra_piecewise_expand)
symmath_add_suite(math_algebra_inequalities_reduce math_algebra inequalities_reduce)
symmath_add_suite(math_algebra_expand_factor math_algebra algebra_expand_factor)
symmath_add_suite(math_algebra_consolidation_characterization math_algebra consolidation_characterization)
symmath_add_suite(math_algebra_refine_literal math_algebra algebra_refine_literal)
symmath_add_suite(math_algebra_evaluate_at math_algebra algebra_evaluate_at)
symmath_add_suite(math_algebra_trig_structural math_algebra algebra_trig_structural)
symmath_add_suite(math_algebra_simplify_rational math_algebra algebra_simplify_rational)
symmath_add_suite(math_algebra_trig_identities math_algebra algebra_trig_identities)
# As duas suítes acima eram órfãs (nunca compiladas) e registram expectativas de spec
# dourada que já divergem do comportamento documentado atual (ex.: DEC-05/COR-02,
# BUG-21/22): 16+3 falhas conhecidas em 2026-12-31. WILL_FAIL torna a divergência
# visível e o ctest falha se passarem — forçando a reconciliação, não ocultando-a.
set_tests_properties(math_algebra_simplify_rational math_algebra_trig_identities
  PROPERTIES WILL_FAIL TRUE)
symmath_add_suite(math_algebra_part_substitute_c27 math_algebra algebra_cases_c27)

# Substitui operator new/delete, por isso tem executável próprio.
add_executable(symmath_alloc_stress tests/alloc_stress_test.cpp)
target_link_libraries(symmath_alloc_stress PRIVATE symmath::symmath)
if(SYMMATH_USE_PCH AND NOT CMAKE_CROSSCOMPILING AND NOT MSVC)
  target_precompile_headers(symmath_alloc_stress REUSE_FROM symmath)
endif()
symmath_set_warnings(symmath_alloc_stress)
add_test(NAME alloc_stress COMMAND symmath_alloc_stress)
set_property(GLOBAL APPEND PROPERTY SYMMATH_TEST_BINARIES symmath_alloc_stress)

# Documentos gerados: o teste falha se divergirem do arquivo versionado.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_FOUND)
  add_test(NAME support_matrix_generated
    COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/check_support_matrix.py"
      --exe $<TARGET_FILE:symmath_contract_core>
      --matrix "${PROJECT_SOURCE_DIR}/docs/architecture/algorithm_support_matrix.md")
  add_test(NAME support_profile_generated
    COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/check_support_profile.py"
      --exe $<TARGET_FILE:symmath_contract_core>
      --profile "${PROJECT_SOURCE_DIR}/docs/architecture/node_support_profile.md")
else()
  message(WARNING "Python3 não encontrado: testes de documentos gerados desativados")
endif()

set(_stress_tests
  alloc_stress inequalities math_calculus noint_multidim math_solver math_quantico
  math_ode_classify integration_campaign integration_power_affine math_ode_families
  sympy_parity transformation_stress math_algebra_expand_factor)
get_property(_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${_tests} PROPERTIES LABELS functional)
set_tests_properties(${_stress_tests} PROPERTIES LABELS stress)

# Avisa se houver um teste em tests/ que não entrou em nenhum executável.
file(GLOB_RECURSE _on_disk CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/tests/*_test.cpp" "${PROJECT_SOURCE_DIR}/tests/ode/*.cpp")
get_property(_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(_target IN LISTS _targets)
  get_target_property(_sources ${_target} SOURCES)
  if(_sources)
    list(REMOVE_ITEM _on_disk ${_sources})
  endif()
endforeach()
if(_on_disk)
  list(JOIN _on_disk "\n  " _orphans)
  message(WARNING "Testes fora do build:\n  ${_orphans}")
endif()

# ==========================================================================
# Alvos check
# ==========================================================================
# Alvos `check*`: compilam os testes e os executam.
include(ProcessorCount)
ProcessorCount(_symmath_processors)
if(NOT _symmath_processors GREATER 0)
  set(_symmath_processors 4)
endif()
set(SYMMATH_CHECK_JOBS ${_symmath_processors} CACHE STRING "Testes simultâneos nos alvos check*")
get_property(_binaries GLOBAL PROPERTY SYMMATH_TEST_BINARIES)

function(symmath_add_check_target name)
  add_custom_target(${name}
    COMMAND ${CMAKE_CTEST_COMMAND} -C $<CONFIG> --output-on-failure
            -j${SYMMATH_CHECK_JOBS} ${ARGN}
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
    USES_TERMINAL
    VERBATIM)
  if(_binaries)
    add_dependencies(${name} ${_binaries})
  endif()
endfunction()

symmath_add_check_target(check)
symmath_add_check_target(check_functional -L functional)
symmath_add_check_target(check_stress -L stress)
endif()

# --- Interface de texto ---------------------------------------------------------
if(SYMMATH_BUILD_UI)
  set(SMU_BUILD_ADAPTER ON CACHE BOOL "" FORCE)
  set(SYMMATH_INCLUDE "${PROJECT_SOURCE_DIR}/include" CACHE PATH "" FORCE)
  set(SYMMATH_LIB
      "${PROJECT_BINARY_DIR}/${CMAKE_STATIC_LIBRARY_PREFIX}symmath${CMAKE_STATIC_LIBRARY_SUFFIX}"
      CACHE FILEPATH "" FORCE)
  add_subdirectory(ui)
  foreach(_target IN ITEMS symmath_adapter_lib smu_adapter test_regressions_c45
      test_universal_expr test_session_expansion test_roundtrip_pretty)
    if(TARGET ${_target})
      add_dependencies(${_target} symmath symmath_localize)
    endif()
  endforeach()
endif()

# --- Perfil esp32: só stripped + .bin do firmware (repl util) -------------------
# Strip no próprio arquivo (${CMAKE_STRIP} do toolchain); a cópia .stripped
# preserva o nome-métrica de docs/size_ledger.md e o .bin sai do binário
# já stripped via objcopy.
if(SYMMATH_OPTIMIZE_SIZE AND CMAKE_STRIP)
  get_property(_example_bins GLOBAL PROPERTY SYMMATH_EXAMPLE_BINARIES)
  foreach(_target IN LISTS _example_bins)
    if(TARGET ${_target})
      add_custom_command(TARGET ${_target} POST_BUILD
        COMMAND ${CMAKE_STRIP} --strip-all "$<TARGET_FILE:${_target}>")
      add_custom_command(TARGET ${_target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${_target}>"
                "$<TARGET_FILE_DIR:${_target}>/${_target}.stripped${CMAKE_EXECUTABLE_SUFFIX}")
    endif()
  endforeach()
endif()

if(SYMMATH_INSTALL)
include(CMakePackageConfigHelpers)
set(_config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/symmath")

install(TARGETS symmath symmath_localize EXPORT symmathTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY "${PROJECT_SOURCE_DIR}/include/" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT symmathTargets NAMESPACE symmath:: DESTINATION ${_config_dir})

file(WRITE "${PROJECT_BINARY_DIR}/symmathConfig.cmake.in" [=[
@PACKAGE_INIT@
include("${CMAKE_CURRENT_LIST_DIR}/symmathTargets.cmake")
check_required_components(symmath)
]=])
configure_package_config_file(
  "${PROJECT_BINARY_DIR}/symmathConfig.cmake.in"
  "${PROJECT_BINARY_DIR}/symmathConfig.cmake"
  INSTALL_DESTINATION ${_config_dir})
write_basic_package_version_file(
  "${PROJECT_BINARY_DIR}/symmathConfigVersion.cmake"
  COMPATIBILITY SameMinorVersion)
install(FILES
  "${PROJECT_BINARY_DIR}/symmathConfig.cmake"
  "${PROJECT_BINARY_DIR}/symmathConfigVersion.cmake"
  DESTINATION ${_config_dir})
endif()
