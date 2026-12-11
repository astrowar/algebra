cmake_minimum_required(VERSION 3.20)  # matches CMakePresets.json cmakeMinimumRequired
project(algebra CXX)

#Full C++ 23(std::format, std::print, std::expected)needs GCC 13 + / Clang 16 +.
#Bump CMAKE_CXX_STANDARD to 23 when the toolchain allows it.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Compile cache ──────────────────────────────────────────────────────────────
# A clean configure of this tree compiles ~323 translation units, and the everyday
# loop is "touch one file, rebuild". With ccache every TU whose inputs did not change
# comes back from the cache: measured here, a full rebuild after wiping all objects
# takes 13 s instead of ~5 min, and editing one file costs 2 s.
#
# Detection is automatic and silent when absent. Off while cross-compiling: the ESP32
# toolchain has its own sysroot handling and a host-path-keyed shared cache is wrong
# there. Off with LTO: link-time optimization changes what an object *is*, so caching
# per-object results stops being meaningful.
option(ALGEBRA_USE_CCACHE "Use ccache/sccache as compiler launcher when available" ON)
if (ALGEBRA_USE_CCACHE AND NOT CMAKE_CROSSCOMPILING AND NOT ALGEBRA_LTO)
    find_program(ALGEBRA_CCACHE_EXECUTABLE NAMES ccache sccache)
    if (ALGEBRA_CCACHE_EXECUTABLE)
        # A LAUNCHER rather than swapping CMAKE_CXX_COMPILER: compiler identity stays
        # visible to the ID/version checks in this file, and MSVC/clang-cl need no
        # special-casing either.
        set(CMAKE_CXX_COMPILER_LAUNCHER "${ALGEBRA_CCACHE_EXECUTABLE}")
        message(STATUS "Compile cache enabled: ${ALGEBRA_CCACHE_EXECUTABLE}")
    else()
        message(STATUS "No ccache/sccache found; building without a compile cache")
    endif()
endif()

#Warning policy : the tree builds warning - clean, so warnings are the first line
#of defence against the hygiene class of bugs(ignored [[nodiscard]] overflow
#guards, stale declarations, pessimizing moves).
#- Wvla stack - allocated arrays(the overflow vector this project keeps hitting)
#- Wformat = 2, - Wcast - qual diagnostics with no cost on this tree
#- Wshadow is listed in TODO_ROBUSTEZ_E_HIGIENE.md as the next hygiene step:
#it currently reports 193 pre - existing shadowings(mostly `Real`, `var`,
# `e`), which need a deliberate sweep rather than a flag flip.
#- Wpedantic is deliberately NOT here : the codebase uses __int128 on purpose
#(overflow detection without wrapping, README : GCC 13 + / Clang 16 +), and the
#diagnostics are silenced where the extension appears.
#ALGEBRA_WERROR turns warnings into build failures — CI uses it, ordinary
#development does not.
if (MSVC)
    # The GCC/Clang flag set below is invalid for cl; MSVC builds stay quiet
    # until a /W-sweep of the tree decides what to enable.
    set(ALGEBRA_WARNINGS "")
else()
    set(ALGEBRA_WARNINGS -Wall -Wextra -Wvla -Wformat=2 -Wcast-qual)
endif()

#- Wshadow is on for GCC, where the tree is clean(measured 0 warnings over the
#library, the tests and the API - gate TUs; the last 338 came from two enum
#members named `Real` next to the public `algebra::Real` alias — fixed).
#Clang's -Wshadow is a different, stricter set; sweeping it is tracked in
#TODO_ROBUSTEZ_E_HIGIENE.md rather than silently turning the flag off everywhere.
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    list(APPEND ALGEBRA_WARNINGS -Wshadow)
endif()
option(ALGEBRA_WERROR "Treat compiler warnings as errors" OFF)
if (ALGEBRA_WERROR AND NOT MSVC)
    list(APPEND ALGEBRA_WARNINGS -Werror)
endif()

#Windows thread stacks default to 1 MiB, but every recursion ceiling in this
#tree(kMaxParseDepth = 2000, kMaxTransformDepth = 4096 unoptimised / sanitizer
# 250) was sized against the 8 MiB main - thread stack that Linux CI and macOS
#give every process(include / algebra / core / limits.hpp says so explicitly).
#Without an explicit reservation the suite stack - overflows inside its own
#recursion - bound tests when built with MinGW - w64(measured : SEGV in the
#complex - plan section at-- stack defaults).GNU / Clang linkers spell it
#- Wl, -- stack; MSVC spells it /STACK (the tree compiles on MSVC too since the
#Int128 shim landed: <algebra/numeric/int128.hpp>).
if (WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_link_options("-Wl,--stack=8388608")
elseif (WIN32 AND MSVC)
    add_link_options("/STACK:8388608")
endif()

#ESP32 / bare - target size policy(library target only):
#- Os size over speed(measured ~20 % text on the library)
#- ffunction - sections lets the linker drop unused functions
#- fdata - sections idem for data
#- fno - exceptions the library never throws by contract(only the
#opt - in pool build does, and it is OFF here); tests
#keep exceptions, they are not shipped
#- fno - rtti no dynamic_cast / typeid anywhere in the tree
#The consumer's link step should add --gc-sections (ELF) and may enable LTO;
#both are toolchain decisions, not this project's.
option(ALGEBRA_EMBEDDED "Size-optimized library build for bare targets (ESP32)" OFF)

# Symbolic registry budget: cap the symbol interner at a deliberate, small number of
# distinct names instead of the derived ~19 660, so the static registry stops being the
# largest object in every binary (measured 2026-12-11: 1 101 056 B of zero-filled .data =
# 35 % of algebra_demo.exe; SIZE_PROFILER_BLOATY.md §2). OFF by default -- the ceilings are
# a deployment choice, and hitting one is an honest refusal (intern returns kNoSymbol), so
# a too-small budget shows up as parse failures rather than silent corruption.
#   -DALGEBRA_TINY_REGISTRY=ON -> 64 symbols / 128 slots / 4 x 1 KiB name arena (~7 KiB total)
set(ALGEBRA_SYMBOL_CAPACITY "64" CACHE STRING "Interned-symbol ceiling for ALGEBRA_TINY_REGISTRY (empty = library default)")
option(ALGEBRA_TINY_REGISTRY "Shrink the symbol registry to a symbolic budget (capacity/slots/arena above)" OFF)

# Whole-program optimization: compile every TU with the toolchain's IPO flag
# (/GL on MSVC, -flto on GNU/Clang) so the link step sees call graphs across
# file-scope barriers inside the single static archive (num_key helpers,
# monomial comparators, safe_* arithmetic...). Must be set before any target
# exists -- CMake snapshots this variable per target at creation time.
# Measured 2026-12-09 with tools/perf_ab.py (interleaved pairs, output-hash
# behavior gate PASS on both): MSVC /GL+/LTCG = 4.3% FASTER on algebra_tests;
# MinGW -flto = 4.3% SLOWER (and that is a 4/4-pair sweep, not noise). Hence
# the toolchain-dependent result keeps the default OFF -- enabling it is a
# deliberate MSVC-side choice: -DALGEBRA_LTO=ON.
# Coverage instrumentation for the module-isolation gate (see tools/coverage_gate.py).
# Off by default: --coverage changes every object, so it belongs in its own build tree
# (the presets keep configurations separate for exactly this reason).
option(ALGEBRA_COVERAGE "Instrument the library and its tests with gcov for the dead-code gate" OFF)

option(ALGEBRA_LTO "Whole-program optimization (/GL+/LTCG on MSVC, -flto on GNU/Clang; measured +4.3% on MSVC, -4.3% on MinGW)" OFF)
if (ALGEBRA_LTO AND NOT ALGEBRA_EMBEDDED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
elseif (ALGEBRA_LTO AND ALGEBRA_EMBEDDED)
    message(WARNING "ALGEBRA_LTO ignored for embedded builds: size policy wins over cross-TU inlining")
endif()

#Module gating(ESP32 size) : every heavy module is an OPTION, not a compile-day
#decision. Integration Engine v2 is the only integration path in the tree — the
#legacy table-driven module (ALGEBRA_WITH_INTEGRATION, ~391 KB of the EMBEDDED
#library, superseded since 2026-12-08) was DELETED on 2026-12-11: its sources,
#public headers, test sections and CLI frontend are gone, so `algebra::engine::
#integrate` is THE integrate() and there is nothing left to gate.
option(ALGEBRA_WITH_INTEGRATION_ENGINE "Integration Engine v2 (size-optimised strategy/callback engine, Integration_v2.md)" ON)

#Header - only except for the definitions moved out of the headers : they were
#inline, so every TU recompiled them.Adding a moved - out definition means
#listing its.cpp here.

#Integration Engine v2(Integration_v2.md) : the ONLY integration module. A compact,
#strategy / callback - driven leaf — it needs just the core derivative / matching /
#expand modules.
set(ALGEBRA_INTEGRATION_ENGINE_SRCS
    src/core/integration_engine/engine_core.cpp
    src/core/integration_engine/engine_small.cpp
    src/core/integration_engine/engine_match.cpp
    src/core/integration_engine/engine_rules_basic.cpp
    src/core/integration_engine/engine_affine.cpp
    src/core/integration_engine/engine_trig_inverse.cpp
    src/core/integration_engine/engine_trig_power.cpp
    src/core/integration_engine/engine_parts_usub.cpp
    src/core/integration_engine/engine_usub_quotients.cpp
    src/core/integration_engine/engine_formulas_202.cpp
    src/core/integration_engine/engine_lincoef.cpp
    src/core/integration_engine/engine_poly_sqrt.cpp
    src/core/integration_engine/engine_quotient_coeff.cpp
    src/core/integration_engine/engine_kernels_a.cpp
    src/core/integration_engine/engine_kernels_b.cpp
    src/core/integration_engine/engine_kernels_c.cpp
)
if(NOT ALGEBRA_WITH_INTEGRATION_ENGINE)
    set(ALGEBRA_INTEGRATION_ENGINE_SRCS "")
endif()

# Report layer (presentation only): explain/render_trace/the frontend-only enum
# labels/Box::print/SystemResult::print_summary. The core never calls them, so an
# embedded consumer that renders its own messages can drop the whole layer
# (ALGEBRA_NO_REPORT makes the headers fall back to empty stubs, so nothing fails
# to link. Diagnostic fields that are RESULT
# DATA stay in core; see TODO_TAMANHO_ESP32.md §U. NOTE: the test suite asserts on
# report TEXT, so run it with this ON.
#
# TODO_PRIORITARIO.md P6: these sources AND the demo CLI live under src/frontend/
# — the physical core/frontend split: no core TU references a single symbol defined
# here. Keep new presentation TUs in src/frontend/, never in a core module directory.
option(ALGEBRA_WITH_REPORT "Human-readable report layer (explain/render_trace/print_summary)" ON)
set(ALGEBRA_REPORT_SRCS
    src/frontend/report_equality.cpp
    src/frontend/report_systems.cpp
)
if(NOT ALGEBRA_WITH_REPORT)
    set(ALGEBRA_REPORT_SRCS "")
endif()

# A FRONTEIRA de verdade: entrada de texto (parser) e as duas APIs publicas que aceitam
# fonte. Estas fontes NAO sao gateaveis -- sem elas nao ha como construir arvores a partir
# de texto, e o core precisa continuar linkavel sozinho (libalgebra_core.a sem parser).
set(ALGEBRA_BOUNDARY_SRCS
    src/frontend/parser/parser.cpp
    src/frontend/parser/parser_condition.cpp
    src/frontend/parser/parser_detail.cpp

    src/frontend/text_apis.cpp
    src/frontend/refine.cpp
)

add_library(algebra_core STATIC
    src/core/canonicalize/canonicalize.cpp
    src/core/canonicalize/canonicalize_detail.cpp
    src/core/condition/condition_detail_1.cpp
    src/core/condition/condition_detail_2.cpp
    src/core/funclib/funclib.cpp
    src/core/derivative/derivative.cpp
    src/core/derivative/derivative_detail.cpp
    src/core/domain/domain.cpp
    src/core/domain/domain_analyze.cpp
    src/core/domain/domain_coerce.cpp
    src/core/domain/domain_detail.cpp
    src/core/domain/domain_eval.cpp
    src/core/domain/domain_witness.cpp
    src/core/elementary/elementary_factors.cpp
    src/core/elementary/elementary_rules_1.cpp
    src/core/elementary/elementary_rules_2.cpp
    src/core/elementary/elementary_sign.cpp
    src/core/elementary/elementary_tier.cpp
    src/core/elementary/elementary_trig.cpp
    src/core/elementary/simplify_elementary_1.cpp
    src/core/elementary/simplify_elementary_2.cpp
    src/core/elementary/simplify_elementary_3.cpp
    src/core/elementary/simplify_elementary_4.cpp
    src/core/eliminate/eliminate_1.cpp
    src/core/eliminate/eliminate_2.cpp
    src/core/eliminate/eliminate_3.cpp
    src/core/eliminate/eliminate_resultant.cpp
    src/core/equality/equality_check_1.cpp
    src/core/equality/equality_check_2.cpp
    src/core/equality/equality_detail.cpp
    src/core/equality/equality_poly_tier.cpp
    src/core/equality/equality_rational_tier.cpp
    src/core/equality/equality_types_1.cpp
    src/core/equality/resource_budget.cpp
    src/core/equality/equality_types_2.cpp
    src/core/equality/equality_axiom_premiss.cpp
    src/core/key_list.cpp
    src/core/equality/constraint_map.cpp
    src/core/expr/expr_cons_hash.cpp
    src/core/expr/expr_cons_table.cpp
    src/core/expr/expr_core.cpp
    src/core/expr/expr_eval_1.cpp
    src/core/expr/expr_eval_2.cpp
    src/core/expr/expr_ops.cpp
    src/core/expr/expr_accessors.cpp
    src/core/expr/expr_ops_walks.cpp
    src/core/expr/expr_print.cpp
    src/core/expr/expr_print_walk.cpp
    src/core/expr/expr_shape.cpp
    ${ALGEBRA_INTEGRATION_ENGINE_SRCS}
    src/core/manipulation/apart_1.cpp
    src/core/manipulation/apart_2.cpp
    src/core/manipulation/apart_3.cpp
    src/core/manipulation/cancel.cpp
    src/core/manipulation/coefficient.cpp
    src/core/manipulation/collect.cpp
    src/core/manipulation/expand.cpp
    src/core/manipulation/factor.cpp
    src/core/manipulation/product_pairs.cpp
    src/core/manipulation/radical_forms.cpp
    src/core/manipulation/factor_terms.cpp
    src/core/formal/formal.cpp
    src/core/manipulation/full_simplify.cpp
    src/core/manipulation/horner.cpp
    src/core/manipulation/parts.cpp

    src/core/manipulation/replace.cpp
    src/core/manipulation/together.cpp
    src/core/matching/matching.cpp
    src/core/matching/matching_ac.cpp
    src/core/numeric/numeric_detail.cpp



    src/core/polynomial/polynomial.cpp
    src/core/polynomial/polynomial_detail.cpp
    src/core/polynomial/polynomial_from.cpp
    src/core/polynomial/polynomial_ops.cpp
    src/core/polynomial/gcd_univariate.cpp
    src/core/polynomial/gcd_frac_field.cpp
    src/core/polynomial/gcd_field_gcd.cpp
    src/core/polynomial/gcd_int_kernel.cpp
    src/core/polynomial/gcd_mod_p.cpp
    src/core/polynomial/gcd_prem.cpp
    src/core/polynomial/gcd_crt.cpp
    src/core/polynomial/gcd_checked.cpp
    src/core/polynomial/gcd_top.cpp
    src/core/polynomial/polynomial_witness.cpp
    src/core/proof/proof_recorder.cpp
    src/core/proof/proof_verify_1.cpp
    src/core/proof/proof_verify_2.cpp
    src/core/rational/rational_extract.cpp
    src/core/rational/rational_form.cpp
    src/core/rational/rational_witness.cpp
    src/core/rewrite/replace.cpp
    src/core/rewrite/rule.cpp
    src/core/rewrite/rewrite.cpp
    src/core/rewrite/rewrite_common.cpp
    src/core/simplify/simplify.cpp
    src/core/simplify/simplify_checked.cpp
    src/core/simplify/simplify_combine_1.cpp
    src/core/simplify/simplify_combine_2.cpp
    src/core/simplify/simplify_context.cpp
    src/core/simplify/simplify_elementary.cpp
    src/core/simplify/simplify_key.cpp
    src/core/rules/rules_trig.cpp
    src/core/rules/rules_hyper.cpp
    src/core/rules/rules_explog.cpp
    src/core/rules/definitions.cpp
    src/core/rules/axioms.cpp
    src/core/rules/axiom_eval_domain.cpp
    src/core/rules/axiom_eval_literal.cpp
    src/core/rules/axiom_eval_expand.cpp
    src/core/simplify/simplify_flatten.cpp
    src/core/simplify/simplify_fractions.cpp
    src/core/simplify/simplify_low.cpp
    src/core/simplify/simplify_pi.cpp
    src/core/simplify/simplify_term.cpp
    src/core/solve/solve_1.cpp
    src/core/solve/solve_2.cpp
    src/core/solve/solve_detail_1.cpp
    src/core/solve/solve_detail_2.cpp
    src/core/solve/solve_solvers_1.cpp
    src/core/solve/solve_solvers_2.cpp
    src/core/solve/solve_solvers_3.cpp
    src/core/systems/systems.cpp
    src/core/systems/systems_bounds_1.cpp
    src/core/systems/systems_bounds_2.cpp
    src/core/systems/systems_bounds_3.cpp
    src/core/systems/systems_linear.cpp
    src/core/systems/systems_normalize.cpp
    src/core/systems/systems_search.cpp
    src/core/trig/trig_expand.cpp
    src/core/trig/trig_reduce_1.cpp
    src/core/trig/trig_reduce_2.cpp
)
target_include_directories(algebra_core PUBLIC include)
# Private headers live beside the sources that use them (src/<module>/...). PRIVATE is
# load-bearing: tests and out-of-tree consumers do NOT get -Isrc, so the public/private
# split is enforced by the build rather than by convention -- an include of a private path
# from tests/ fails to resolve instead of silently working.
target_include_directories(algebra_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_core PRIVATE ${ALGEBRA_WARNINGS})
if (ALGEBRA_EMBEDDED)
    target_compile_options(algebra_core PRIVATE
        -Os -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti
        # Unwind tables are dead weight in this configuration and `size` counts them
        # with .text: measured 2026-12-10 on the core build, 1 184 876 B ->
        # 1 082 704 B (-8.6%) from this flag alone (-fmerge-constants and
        # -fno-tree-vectorize measured ZERO change and were left out). The library is
        # compiled -fno-exceptions here, so nothing it runs can throw through its own
        # frames; a consumer's unwinding never needs our table. Host builds keep it —
        # they are built with exceptions on and the tests catch.
        -fno-asynchronous-unwind-tables)
    # Bounded-RAM contract: the pool must NOT spill to malloc here (see
    # src/core/memory/pool_alloc.cpp); overflow stays a hard failure.
    target_compile_definitions(algebra_core PRIVATE ALGEBRA_POOL_STRICT=1)
endif()
if (ALGEBRA_TINY_REGISTRY)
    # PUBLIC on purpose: the ceilings live in a header every TU reads, so a mixed
    # build (some TUs at 64, others at the derived ~19 660) would be one ODR bug away.
    target_compile_definitions(algebra_core PUBLIC
        ALGEBRA_SYMBOL_CAPACITY=${ALGEBRA_SYMBOL_CAPACITY}u
        ALGEBRA_SYMBOL_SLOT_BITS=7u      # 128 slots: load factor 64/128 = 0.50
        ALGEBRA_NAME_BLOCK_COUNT=4u
        ALGEBRA_NAME_BLOCK_SIZE=1024u)   # 4 KiB of name text worst case
    message(STATUS "ALGEBRA_TINY_REGISTRY=ON: ${ALGEBRA_SYMBOL_CAPACITY} interned symbols, 128 slots, 4x1 KiB name arena")
endif()
if (NOT ALGEBRA_WITH_INTEGRATION_ENGINE)
    target_compile_definitions(algebra_core PUBLIC ALGEBRA_NO_INTEGRATION_ENGINE)
endif()
if (NOT ALGEBRA_WITH_REPORT)
    target_compile_definitions(algebra_core PUBLIC ALGEBRA_NO_REPORT)
endif()

# Default stays OFF for host builds even though the pool machinery is now
# correct (heap-corruption fix + thread-safe free list, see ISSUES.md):
# interleaved A/B on MinGW shows the suite ~2-3x SLOWER with the pool on --
# per-op cost is fine (6ns vs 42ns malloc in a reuse-friendly microbench), the
# loss comes from the linear free-list scan over a huge, cache-scattered arena.
# Structural fix (contiguous monomial vectors / interned symbol ids, see
# PROFILING.md) may change the calculus; embedded builds should still enable it
# explicitly (bounded RAM + strict mode). Sanitizer builds must NOT enable it:
# ASan intercepts operator new itself and a custom override fights its accounting.
option(ALGEBRA_POOL_ALLOC "Route operator new/delete through a static pool (host builds spill to malloc on exhaustion; embedded stays strict)" OFF)
set(ALGEBRA_POOL_SIZE "${ALGEBRA_POOL_SIZE}" CACHE STRING "Pool size in bytes for ALGEBRA_POOL_ALLOC")
if (NOT ALGEBRA_POOL_SIZE OR ALGEBRA_POOL_SIZE STREQUAL "")
    set(ALGEBRA_POOL_SIZE 134217728)
endif()

if (ALGEBRA_POOL_ALLOC)
    target_compile_definitions(algebra_core PUBLIC ALGEBRA_POOL_ALLOC=1 ALGEBRA_POOL_SIZE=${ALGEBRA_POOL_SIZE})
    target_sources(algebra_core PRIVATE src/core/memory/pool_alloc.cpp)
    if (WIN32 AND NOT ALGEBRA_EMBEDDED AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # The pool replaces global operator new/delete process-wide. With a
        # DYNAMIC libstdc++ (MinGW's default) the out-of-line std::string/vector
        # helpers live inside libstdc++-6.dll and free() through the CRT memory
        # the exe allocated from the arena -> STATUS_HEAP_CORRUPTION. Caught
        # red-handed 2026-12-09 via gdb: RtlFreeHeap <- _free_base <-
        # libstdc++-6.dll <- std::string operator+ (elementary_rules lambda).
        # Static-linking the C++ runtime leaves exactly ONE allocator pair per
        # binary. MSVC needs nothing: its STL is header-only, alloc and free
        # resolve in the same module either way.
        target_link_options(algebra_core PUBLIC -static-libstdc++ -static-libgcc)
    endif()
endif()

# MinGW + embedded: the C++ runtime has to be static here too, for a different
# reason than the pool above. `-fno-exceptions` turns `std::string(basic_string&&)`
# into an EXTERNAL reference that the DLL import set does not satisfy, so every test
# binary failed to link against libalgebra.a. Reproduced with six lines of std::vector
# <std::string> (2026-12-10, GCC 16.2/MinGW): the same source links with exceptions
# on and fails with them off — nothing in this tree is involved. Static linking keeps
# one runtime per binary and removes the whole class. Guarded by MINGW so a real
# bare-metal toolchain (xtensa/riscv, where these flags do not exist) is untouched.
if (ALGEBRA_EMBEDDED AND MINGW)
    target_link_options(algebra_core PUBLIC -static-libstdc++ -static-libgcc)
endif()

add_executable(algebra_demo src/frontend/demo_main.cpp)
# ── libalgebra_frontend: a borda (parser + APIs de texto + relatorio) ────────────────
# Rule: nothing under src/core/** references a symbol defined here, so a program may
# link ONLY libalgebra_core.a and still get every transformation plus the symbol store
# (names live in the registry, which is core). Text IN (parse) and text OUT (report) are
# what this archive owns; on ESP32 those become UART/I2C/screen at the application level.
add_library(algebra_frontend STATIC
    ${ALGEBRA_BOUNDARY_SRCS}
    ${ALGEBRA_REPORT_SRCS}
)
target_link_libraries(algebra_frontend PUBLIC algebra_core)
target_include_directories(algebra_frontend PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_frontend PRIVATE ${ALGEBRA_WARNINGS})
if (ALGEBRA_EMBEDDED)
    target_compile_options(algebra_frontend PRIVATE
        -Os -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti
        -fno-asynchronous-unwind-tables)
endif()

# `algebra` stays the name every existing target links: the UNION of both archives.
add_library(algebra INTERFACE)
target_link_libraries(algebra INTERFACE algebra_core algebra_frontend)

# ── core-only link proof: this executable links algebra_core and NOTHING else ────────
# If any src/core/** TU ever reaches for the parser/report/frontend symbols again, the
# link fails HERE (not at runtime on a board), which is the whole point of the split.
add_executable(algebra_core_only tools/core_only_demo.cpp)
target_link_libraries(algebra_core_only PRIVATE algebra_core)
target_compile_options(algebra_core_only PRIVATE ${ALGEBRA_WARNINGS})
add_test(NAME core.only COMMAND algebra_core_only)
set_tests_properties(core.only PROPERTIES LABELS "gate;core" TIMEOUT 120)

target_include_directories(algebra_demo PRIVATE include)
target_compile_options(algebra_demo PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_demo PRIVATE algebra)

#The CLI is the integration-heavy frontend; its integrate command goes through
#Integration Engine v2 since the legacy table module was deleted (2026-12-11).
if (TRUE)
    add_executable(algebra_cli tools/algebra_cli.cpp)
    target_include_directories(algebra_cli PRIVATE include)
    target_compile_options(algebra_cli PRIVATE ${ALGEBRA_WARNINGS})
    target_link_libraries(algebra_cli PRIVATE algebra)
endif()

#The differential harness used for the R24 / R25 / R26 refactor : one source, two
#libraries(the pre - refactor one built from a worktree, the current one).CI
#cannot link the pre - refactor library, but it can keep this file compiling — a
#probe that no longer builds is a gate that silently stopped running.
add_executable(algebra_diff_probe tools/diff_probe.cpp)
target_include_directories(algebra_diff_probe PRIVATE include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_diff_probe PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_diff_probe PRIVATE algebra)

#Product - pair decomposition demo : prints every structural f = g * h pair of the
#given expressions(default showcase list).Evaluation tool, no gating — the
#module is core manipulation, not integration.
add_executable(algebra_pairs tools/product_pairs_demo.cpp)
target_include_directories(algebra_pairs PRIVATE include)
target_compile_options(algebra_pairs PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_pairs PRIVATE algebra)

#RAM / time probe for the DEFAULT path(evidence off):counts pool bytes and wall
#time over repeated equality checks.Measurement frontend — see tools/ram_probe.cpp
#and TODO_TAMANHO_ESP32.md §S(the diagnostic text that nobody reads used to be
#built anyway).
add_executable(algebra_ram_probe tools/ram_probe.cpp)
target_include_directories(algebra_ram_probe PRIVATE include)
target_compile_options(algebra_ram_probe PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_ram_probe PRIVATE algebra)

# Section-level image report: WHAT EACH SECTION COSTS, including the distinction
# that matters for embedded — initialized data that is all zeros costs RAM but no
# flash on an ELF target (the symbol registry's 1 MB lives exactly there). Pure
# header parsing, no toolchain dependency: `algebra_bin_sections [exe]`.
add_executable(algebra_bin_sections
    tools/bin_sections.cpp          # relatorio (flash vs RAM por secao)
    tools/bin_sections_image.cpp)   # parser PE/COFF + ELF e amostragem de zeros
target_compile_options(algebra_bin_sections PRIVATE ${ALGEBRA_WARNINGS})

# Bounded containers are OURS, not a dependency (decision 2026-12-11): no ETL
# checkout joins the include path any more. Core storage comes from core/ + C
# (fixed arrays, bump arenas, caller-supplied buffers). See TODO_PRIORITARIO.md P3.

enable_testing()

# ── Section-level ctest entries ────────────────────────────────────────────────
#ctest used to register three blobs : the expression binary, the same binary again
#under ALGEBRA_STRESS=1, and the equality binary. A blob is a poor unit of evidence:
#one failing row costs a full re-run of 2018 checks, `-R` cannot name a concern,
#and `ctest -j` has nothing to schedule. Each section is now its own entry:
#`<suite>.<tier>.<id>` (the tier is in the name because test presets can filter on
#names but not on labels).
#
#The id list is NOT maintained here : it is parsed from the drivers' SEC(...) table
#(the single source of truth the executable compiles), filtered to the ids whose
#section body lands in this target — the same filter REMOVE_ITEM applies to the
#sources — and cross-checked at run time by `<suite>.sections_listed` (see
#tools/check_section_registration.cmake). A registration that stops existing fails
#instead of silently shrinking the gate.
#
#   set(ALGEBRA_TEST_TIMEOUT_QUICK  <seconds>)  per-section wall-clock ceiling
#   set(ALGEBRA_TEST_TIMEOUT_STRESS <seconds>)  ditto for the heavy tier
function(algebra_register_sections suite target driver)
    cmake_parse_arguments(SECT "" "" "SOURCES" ${ARGN})

    # The section bodies actually compiled into this target.
    set(_defined "")
    foreach(_src IN LISTS SECT_SOURCES)
        # `-> void {` : a definition, NOT the driver's forward declaration
        # (`auto run_x() -> void;`) — the driver is in this list too.
        file(STRINGS ${_src} _defs REGEX "^auto run_[A-Za-z0-9_]+\\(\\) -> void \\{")
        foreach(_def IN LISTS _defs)
            string(REGEX REPLACE "^auto (run_[A-Za-z0-9_]+)\\(.*" "\\1" _fn "${_def}")
            list(APPEND _defined "${_fn}")
        endforeach()
    endforeach()

    file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/${driver} _regs REGEX "^ *SEC\\(")
    if(NOT _regs)
        message(FATAL_ERROR "no SEC(...) registrations found in ${driver} — the section gate lost its source")
    endif()
    set(_ids "")
    foreach(_line IN LISTS _regs)
        if(NOT _line MATCHES "^ *SEC\\(([A-Za-z0-9_]+), *(quick|stress)\\)")
            message(FATAL_ERROR "unparsable section registration in ${driver}: ${_line}")
        endif()
        set(_fn "${CMAKE_MATCH_1}")
        set(_tier "${CMAKE_MATCH_2}")
        if(NOT _fn IN_LIST _defined)
            # Guarded out of this configuration (ALGEBRA_NO_INTEGRATION_ENGINE and friends).
            continue()
        endif()
        string(REGEX REPLACE "^run_" "" _id "${_fn}")
        list(APPEND _ids "${_id}")
        # The tier is in the NAME, not only in the label: CMakePresets test presets
        # can filter on test names but cannot select labels, so `--preset quick`
        # needs a pattern to exclude (`\.stress\.`) and none other exists.
        add_test(NAME ${suite}.${_tier}.${_id} COMMAND ${target} ${_id})
        if(_tier STREQUAL "stress")
            set_tests_properties(${suite}.${_tier}.${_id} PROPERTIES
                LABELS "${suite};stress"
                ENVIRONMENT "ALGEBRA_STRESS=1"
                TIMEOUT ${ALGEBRA_TEST_TIMEOUT_STRESS})
        else()
            set_tests_properties(${suite}.${_tier}.${_id} PROPERTIES
                LABELS "${suite};quick"
                TIMEOUT ${ALGEBRA_TEST_TIMEOUT_QUICK})
        endif()
    endforeach()

    # Cross-check : what ctest registered vs what the binary itself reports.
    string(REPLACE ";" "\n" _id_text "${_ids}")   # one id per line, like --list
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/sections/${suite}_registered.txt "${_id_text}\n")
    add_test(NAME ${suite}.sections_listed
             COMMAND ${CMAKE_COMMAND}
                     -DBINARY=$<TARGET_FILE:${target}>
                     -DREGISTERED=${CMAKE_CURRENT_BINARY_DIR}/sections/${suite}_registered.txt
                     -DSUITE=${suite}
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_section_registration.cmake)
    set_tests_properties(${suite}.sections_listed PROPERTIES LABELS "${suite};gate")
endfunction()

if(NOT DEFINED ALGEBRA_TEST_TIMEOUT_QUICK)
    set(ALGEBRA_TEST_TIMEOUT_QUICK 600)
endif()
if(NOT DEFINED ALGEBRA_TEST_TIMEOUT_STRESS)
    set(ALGEBRA_TEST_TIMEOUT_STRESS 1800)
endif()

#Toolchain-free gates : they inspect the tree, not the build, so they are registered
#in every configuration (including ALGEBRA_WITH_REPORT=OFF, where no suite runs).
find_program(ALGEBRA_SH_EXECUTABLE NAMES sh bash)
if(ALGEBRA_SH_EXECUTABLE)
    foreach(_gate ownership line_limits contract core_strings core_stl layer)
        add_test(NAME hygiene.${_gate}
                 COMMAND ${ALGEBRA_SH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_${_gate}.sh)
        set_tests_properties(hygiene.${_gate} PROPERTIES
            LABELS "hygiene;gate"
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            TIMEOUT 300)
    endforeach()
else()
    message(STATUS "no sh/bash on PATH: hygiene.* gates not registered")
endif()

#Expression engine tests : one file per section, expression_tests.cpp is the
#driver(the section table + main).Shared harness : framework.hpp + test_sections.hpp.
set(ALGEBRA_TEST_SRCS
    tests/expression_tests.cpp
    tests/expression_evaluate_tests.cpp
    tests/expression_simplify_tests.cpp
    tests/expression_expand_tests.cpp
    tests/expression_simplify_low_tests.cpp
    tests/expression_match_tests.cpp
    tests/expression_derivative_tests.cpp
    tests/expression_factorial_tests.cpp
    tests/expression_numeric_tests.cpp
    tests/expression_overflow_tests.cpp
    tests/expression_robustness_tests.cpp
    tests/expression_value_preservation_tests.cpp
    tests/expression_defensive_tests.cpp
    tests/expression_collect_factor_tests.cpp
    tests/expression_solve_tests.cpp
    tests/expression_tree_tests.cpp
    tests/expression_canonicalize_tests.cpp
    tests/expression_systems_tests.cpp
    tests/expression_trig_tests.cpp
    tests/expression_formula_tests.cpp
    tests/expression_simplify_100_tests.cpp
    tests/expression_trig_nested_tests.cpp
    tests/expression_match_200_tests.cpp
    tests/expression_match_stress_50_tests.cpp
    tests/expression_match_ac_tests.cpp
    tests/expression_match_integration_tests.cpp
    tests/expression_rewrite_tests.cpp
    tests/expression_rewrite_rules_tests.cpp
    tests/expression_eliminate_tests.cpp
    tests/expression_elementary_tests.cpp
    tests/expression_formal_tests.cpp
    tests/expression_radical_forms_tests.cpp
    tests/expression_user_functions_tests.cpp
    tests/expression_axioms_tests.cpp
    tests/expression_axiom_eval_tests.cpp
    tests/expression_axiom_edge_tests.cpp
    tests/expression_match_status_tests.cpp
    tests/expression_axiom_eq_tests.cpp
    tests/expression_axiom_blueprint_tests.cpp
    tests/expression_match_pm_tests.cpp
    tests/expression_match_guard_tests.cpp
    tests/expression_print_depth_tests.cpp
    tests/expression_keys_tests.cpp
    tests/expression_sqrt_extract_tests.cpp
    tests/expression_gcd_concept_tests.cpp
    tests/integration_engine_tests.cpp
    tests/integration_formula_matrix_tests.cpp
    tests/funclib_tests.cpp
    tests/product_pairs_tests.cpp
    tests/hyperbolic_inverse_trig_tests.cpp
    tests/expression_expr_cons_tests.cpp
    tests/expression_sort_tests.cpp
    tests/expression_complex_tests.cpp
    )
if(NOT ALGEBRA_WITH_INTEGRATION_ENGINE)
    list(REMOVE_ITEM ALGEBRA_TEST_SRCS
        tests/integration_engine_tests.cpp
        tests/integration_formula_matrix_tests.cpp
        tests/hyperbolic_inverse_trig_tests.cpp)
endif()
add_executable(algebra_tests ${ALGEBRA_TEST_SRCS})
target_include_directories(algebra_tests PRIVATE include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_tests PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_tests PRIVATE algebra)
if(NOT ALGEBRA_WITH_REPORT)
    # The suite asserts on report TEXT (render/explain/trace labels). With the
    # report layer compiled out those assertions have nothing to check, so this
    # configuration is a CONSUMER build, not a test build — same rule as the
    # module gates above. Enable it to run ctest.
    message(STATUS "ALGEBRA_WITH_REPORT=OFF: suite not registered (needs report text)")
else()

# ── Public - surface compile gates ─────────────────────────────────────────────
#Three separate defects(ISSUES.md 2026 - 10 - 22 R1, R7, R15) were only reachable when
#two subsystem headers met in one translation unit — and nothing in the build ever
#compiled the headers together.Both gates below are generated from the tree, so a
#new header is covered by the same commit that adds it.

file(GLOB_RECURSE ALGEBRA_PUBLIC_HEADERS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/include
     CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/algebra/*.hpp)

# Gate A: every public header in a single TU — ODR / redefinition collisions.
set(_api_all "")
foreach(_h ${ALGEBRA_PUBLIC_HEADERS})
    string(APPEND _api_all "#include <${_h}>\n")
endforeach()
string(APPEND _api_all "\n// Generated by CMakeLists.txt from the contents of include/algebra.\n"
                     "auto algebra_api_surface_ok() -> bool { return true; }\n")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/api_gate/all_public_headers.cpp "${_api_all}")

# Gate B: each public header must stand on its own. Exemptions live in
# tests/api_isolation.allow.txt, so skipping a header is a recorded decision.
#
# Recursive, like Gate A. This glob used to walk only the top level of include/algebra,
# which made it check the flat forwarder shims (one #include each) instead of the real
# headers underneath -- 86 translation units spent proving that <algebra/expr.hpp> compiles
# alone, i.e. that <algebra/expr/expr.hpp> does. The shims are gone now, so a top-level
# glob would cover a single file; walking the tree covers the actual surface.
file(GLOB_RECURSE ALGEBRA_SURFACE_HEADERS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/include
     CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/algebra/*.hpp)
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/tests/api_isolation.allow.txt _api_allow_raw)
set(_api_allow "")
foreach(_line ${_api_allow_raw})
    string(STRIP "${_line}" _line)
    if(_line AND NOT _line MATCHES "^#")
        string(REGEX REPLACE " +#.*$" "" _entry "${_line}")   # trailing comment = the reason
        string(STRIP "${_entry}" _entry)
        list(APPEND _api_allow "${_entry}")
    endif()
endforeach()
string(REPLACE ";" "|" _api_allow_re "${_api_allow}")
set(_api_iso "")
foreach(_h ${ALGEBRA_SURFACE_HEADERS})
    if(NOT _h MATCHES "^(${_api_allow_re})$")
        string(MAKE_C_IDENTIFIER ${_h} _stem)
        set(_src ${CMAKE_CURRENT_BINARY_DIR}/api_gate/iso_${_stem}.cpp)
        file(WRITE ${_src} "#include <${_h}>\n\n"
                          "// Generated by CMakeLists.txt: the public surface must be includable alone.\n"
                          "auto algebra_api_iso_ok() -> bool { return true; }\n")
        list(APPEND _api_iso ${_src})
    endif()
endforeach()

add_library(algebra_api_gate STATIC
    ${CMAKE_CURRENT_BINARY_DIR}/api_gate/all_public_headers.cpp
    ${_api_iso})
target_include_directories(algebra_api_gate PRIVATE include)
target_compile_options(algebra_api_gate PRIVATE ${ALGEBRA_WARNINGS})

# Equality engine tests: one file per tier / policy section,
# equality_tests.cpp is the driver (main). Shared harness: framework.hpp +
# equality_framework.hpp.
set(ALGEBRA_EQUALITY_TEST_SRCS
    tests/equality_tests.cpp
    tests/equality_structural_tests.cpp
    tests/equality_canonical_tests.cpp
    tests/equality_polynomial_tests.cpp
    tests/equality_domain_tests.cpp
    tests/equality_rational_tests.cpp
    tests/equality_policy_tests.cpp
    tests/equality_budget_tests.cpp
    tests/equality_explain_tests.cpp
    tests/equality_trace_tests.cpp
    tests/equality_certificate_tests.cpp
    tests/equality_robustness_tests.cpp
    tests/equality_adversarial_ps_tests.cpp
    tests/equality_adversarial_ct_tests.cpp
    tests/equality_adversarial_cw_tests.cpp
    tests/equality_adversarial_cp_tests.cpp
    tests/equality_adversarial_bg_tests.cpp
    tests/equality_adversarial_ns_tests.cpp
    tests/equality_adversarial_mt_tests.cpp
    tests/equality_adversarial_rm_tests.cpp)
# ── Module isolation: one archive, one suite ─────────────────────────────────
# `algebra_numeric` holds ONLY src/core/numeric/*.cpp and the numeric suite links against
# it and nothing else. The module is a leaf on the dependency graph (measured with
# tools/module_split.py: `nm -u libalgebra_numeric.a | grep _ZN7algebra` is empty), and
# this target is what turns that measurement into a build failure if it ever stops being
# true — a line that reaches for another module's symbol will not resolve.
#
# It gets -Isrc on purpose: the repo-wide rule keeps out-of-tree consumers away from
# other modules' internals, but a module's OWN test sits inside that boundary, and the
# two policy helpers it pins (rational_gcd, format_real) are private by design.
if (ALGEBRA_COVERAGE)
    set(ALGEBRA_COVERAGE_FLAGS --coverage -g -O0)
endif()

add_library(algebra_numeric STATIC src/core/numeric/numeric_detail.cpp)
if (ALGEBRA_COVERAGE)
    target_compile_options(algebra_numeric PRIVATE ${ALGEBRA_COVERAGE_FLAGS})
    target_link_options(algebra_numeric PUBLIC ${ALGEBRA_COVERAGE_FLAGS})
endif()
target_include_directories(algebra_numeric PRIVATE include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_numeric PRIVATE ${ALGEBRA_WARNINGS})
if (ALGEBRA_EMBEDDED)
    target_compile_options(algebra_numeric PRIVATE
        -Os -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti
        -fno-asynchronous-unwind-tables)
endif()

add_executable(algebra_numeric_tests tests/module_numeric_tests.cpp tests/module_numeric_ops_tests.cpp)
target_include_directories(algebra_numeric_tests PRIVATE include ${CMAKE_CURRENT_SOURCE_DIR}/src tests)
target_compile_options(algebra_numeric_tests PRIVATE ${ALGEBRA_WARNINGS})
# Only the module archive: no algebra, no parser, no simplify.
target_link_libraries(algebra_numeric_tests PRIVATE algebra_numeric)
if (ALGEBRA_COVERAGE)
    target_compile_options(algebra_numeric_tests PRIVATE ${ALGEBRA_COVERAGE_FLAGS})
endif()

add_executable(algebra_equality_tests ${ALGEBRA_EQUALITY_TEST_SRCS})
target_include_directories(algebra_equality_tests PRIVATE include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_equality_tests PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_equality_tests PRIVATE algebra)

    # One ctest entry per registered section (ids come from the drivers' tables).
    algebra_register_sections(expression algebra_tests tests/expression_tests.cpp
                              SOURCES ${ALGEBRA_TEST_SRCS})
    algebra_register_sections(equality algebra_equality_tests tests/equality_tests.cpp
                              SOURCES ${ALGEBRA_EQUALITY_TEST_SRCS})

endif()

# The isolated module suite is registered OUTSIDE the report gate: it links no report
# text, so it stays meaningful exactly when the big suites are switched off.
add_test(NAME numeric.module COMMAND algebra_numeric_tests)
set_tests_properties(numeric.module PROPERTIES LABELS "module;numeric" TIMEOUT 120)


# ── Formatting ─────────────────────────────────────────────────────────────────────
# .clang-format pins the conventions the tree already follows. The tree is not
# bulk-reformatted (that would be a separate, isolated commit), so `format` is
# opt-in and CI does not gate on `format-check` yet — it exists so the sweep can
# happen file by file.
find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format clang-format-18 clang-format-17 clang-format-16)
if (CLANG_FORMAT_EXECUTABLE)
    add_custom_target(format
        COMMAND find ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/tests
                -name "*.hpp" -print0 -o -name "*.cpp" -print0
        COMMAND xargs -0 -r ${CLANG_FORMAT_EXECUTABLE} -i
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Reformat include/, src/ and tests/ with ${CLANG_FORMAT_EXECUTABLE}")
    add_custom_target(format-check
        COMMAND find ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/tests
                -name "*.hpp" -print0 -o -name "*.cpp" -print0
        COMMAND xargs -0 -r ${CLANG_FORMAT_EXECUTABLE} --dry-run -Werror
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Checking formatting (not part of the test gate yet)")
endif()

# ── Install ────────────────────────────────────────────────────────────────────
# The library is consumed by other projects (the ML agent's tool layer), so it
# needs an honest install rule: header + static library, under ${CMAKE_INSTALL_*}.
include(GNUInstallDirs)
install(TARGETS algebra
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(DIRECTORY include/algebra
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

# ── Ship the matching MinGW runtime DLLs beside every executable ──────────────
# Windows resolves dependent DLLs from the executable's OWN directory first and
# only then falls back to PATH. This machine carries two MinGW installs and the
# older one precedes the toolchain in PATH, so thread-spawning binaries lazily
# resolved __gthread_* entrypoints against a stale libwinpthread-1.dll and died
# with STATUS_ENTRYPOINT_NOT_FOUND (0xC0000139) although the code was correct
# (ISSUES.md, 2026-12-09). Copying the exact DLLs the compiler links against --
# probed next to the compiler driver, so they always match this toolchain --
# makes PATH order irrelevant. Silent no-op elsewhere: MSVC/clang-cl need none
# of these (the probes find nothing), embedded cross builds never hit WIN32.
if (WIN32 AND NOT ALGEBRA_EMBEDDED AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # Portable toolchain installs keep the runtime DLLs next to the compiler
    # driver, and -print-file-name can echo the bare name back instead of a
    # path there -- so probe the driver's own directory and ../lib as fallbacks.
    get_filename_component(_alg_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(_alg_runtime_dlls "")
    # dw2/seh variants: 64-bit toolchains ship libgcc_s_seh-1.dll, 32-bit
    # SJLJ ones libgcc_s_dw2-1.dll -- probing both costs nothing (EXISTS guard).
    foreach(_alg_dll IN ITEMS libwinpthread-1.dll libstdc++-6.dll libgcc_s_seh-1.dll libgcc_s_dw2-1.dll libatomic-1.dll libiconv-2.dll)
        execute_process(
            COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=${_alg_dll}
            OUTPUT_VARIABLE _alg_probe
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        set(_alg_dll_path "")
        if(_alg_probe AND NOT _alg_probe STREQUAL _alg_dll AND EXISTS "${_alg_probe}")
            set(_alg_dll_path "${_alg_probe}")
        elseif(EXISTS "${_alg_bin_dir}/${_alg_dll}")
            set(_alg_dll_path "${_alg_bin_dir}/${_alg_dll}")
        elseif(EXISTS "${_alg_bin_dir}/../lib/${_alg_dll}")
            set(_alg_dll_path "${_alg_bin_dir}/../lib/${_alg_dll}")
        endif()
        if(_alg_dll_path)
            list(APPEND _alg_runtime_dlls "${_alg_dll_path}")
        endif()
    endforeach()
    if(_alg_runtime_dlls)
        get_property(_alg_all_targets DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY BUILDSYSTEM_TARGETS)
        foreach(_alg_tgt IN LISTS _alg_all_targets)
            get_property(_alg_tgt_type TARGET ${_alg_tgt} PROPERTY TYPE)
            if(_alg_tgt_type STREQUAL "EXECUTABLE")
                foreach(_alg_dll IN LISTS _alg_runtime_dlls)
                    add_custom_command(TARGET ${_alg_tgt} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_alg_dll}" "$<TARGET_FILE_DIR:${_alg_tgt}>/")
                endforeach()
            endif()
        endforeach()
    endif()
endif()

# Diagnosis bench for the polynomial GCD guide (§13): regression table + known-answer
# performance grid over the univariate-over-Q path. Not part of the test gate; run it
# manually or through tools/perf_ab.py when comparing GCD changes.
add_executable(algebra_gcd_bench tools/gcd_bench.cpp)
target_include_directories(algebra_gcd_bench PRIVATE include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(algebra_gcd_bench PRIVATE ${ALGEBRA_WARNINGS})
target_link_libraries(algebra_gcd_bench PRIVATE algebra)

# ── Unity (JUMBO) build ─────────────────────────────────────────────────────────
# The only slow scenario left is a cold build with an empty compile cache (~5 min at
# -j10), because every TU re-parses the standard library -- ~96% of what a TU preprocesses
# (measured: 65.9k of 68.7k lines). Merging sources into batches cuts the NUMBER of parses:
# eight sources share one parse instead of eight separate ones.
#
# Costs, stated up front: editing one file recompiles its whole batch (the 3 s incremental
# loop gets worse), diagnostics point at a generated .cxx instead of the real file, and any
# pair of sources in one batch must not collide at file scope. Default OFF until measured
# against those costs on this tree.
#
# Excluded by construction:
#   * algebra_api_gate -- its translation units exist to prove headers stand alone; merging
#     them would delete the very isolation the gate checks.
#   * cross-compiling (ESP32) -- batch files confuse size/toolchain assumptions there.
option(ALGEBRA_UNITY "Merge sources into batch translation units (unity/JUMBO build)" OFF)
if (ALGEBRA_UNITY AND NOT CMAKE_CROSSCOMPILING)
    get_property(_alg_unity_targets DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                 PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_alg_tgt IN LISTS _alg_unity_targets)
        get_property(_alg_tgt_type TARGET ${_alg_tgt} PROPERTY TYPE)
        if(NOT _alg_tgt STREQUAL "algebra_api_gate")
            set_target_properties(${_alg_tgt} PROPERTIES
                UNITY_BUILD ON
                UNITY_BUILD_BATCH_SIZE 8)
        endif()
    endforeach()
    message(STATUS "Unity build enabled (batch size 8, api_gate excluded)")
endif()
