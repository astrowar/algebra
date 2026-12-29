# symmath_ui - projeto STANDALONE da camada de texto (C99 puro + adaptador opcional).
#
# Uso:  cmake -S ui -B ui/build && cmake --build ui/build && ctest --test-dir ui/build
# O adaptive C++ (unica parte fora de C99) e OPCIONAL e OFF por padrao:
#   cmake -S ui -B ui/build -DSMU_BUILD_ADAPTER=ON \
#         -DSYMMATH_INCLUDE=<repo>/include -DSYMMATH_LIB=<caminho libsymmath.a>
# Este projeto NAO edita nem depende do CMakeLists da raiz nem do modules.manifest.

cmake_minimum_required(VERSION 3.20)
project(symmath_ui C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(SMU_BUILD_ADAPTER "compila o adaptador C++ extern \"C\" para a biblioteca" OFF)
option(SMU_SANITIZE "sanitizers no host (fuzz/memoria)" OFF)
# [CMDLET-STATIC] Exe autocontido por PADRAO sob MinGW: sem isto o link traz libstdc++/libgcc/
# libwinpthread de C:/dev/<mingw>/bin e o binario passa a exigir aquele diretorio no PATH. Fora do
# PATH o loader aborta antes do primeiro byte de saida com 0xC0000135 (STATUS_DLL_NOT_FOUND), que se
# ve como "nao faz nada" (duplo clique: dialog GUI; console ja aberto: janela que morre calada).
# Evidencia medida em HEAD 1d27f98: o MESMO smu_adapter.exe dinâmico retorna -1073741515 com
# PATH=C:\Windows\System32, e a variante estatica roda 'selftest ok' nesse mesmo PATH limpo.
# Custo: 7.58 MB -> 9.98 MB de arquivo (runtime embutido). ldd do estatico so lista DLLs de sistema
# (ntdll/KERNEL32/KERNELBASE/ucrtbase/apphelp); suite completa 10/10 verde no build estatico.
# Desligue com -DSMU_STATIC_LINK=OFF se quiser um link dinamico tradicional.
option(SMU_STATIC_LINK "link estatico do runtime MinGW (exe autocontido, dispensa PATH)" ON)
# [PRETTY] Opcao CMake que CHEGA ao compilador: sem este mapeamento o -DSYM_UI_PRETTY_DEFAULT na
# linha de comando do cmake ficaria sozinho (medido: o REPL continuava publicando a canonica).
# LIGADO por padrao por decisao do dono: um REPL legivel vence uma arvore de chamadas. O desligamento
# precisa definir 0 explicitamente — senao o #ifndef de config.h voltaria com o padrao legivel e o
# -DSMU_PRETTY_DEFAULT=OFF nao faria nada (armadilha de flag que so se ve no binario, nao no configure).
option(SMU_PRETTY_DEFAULT "publica resultados em infix legivel por padrao ('format canonical' reverte)" ON)
if(SMU_PRETTY_DEFAULT)
  add_compile_definitions(SYM_UI_PRETTY_DEFAULT=1)
else()
  add_compile_definitions(SYM_UI_PRETTY_DEFAULT=0)
endif()

if(MSVC)
  # /WX apenas quando ui/ é o projeto top-level: embutido na build da raiz,
  # os flags globais da raiz (-Wswitch etc.) transformariam warnings tolerados
  # em erros (mesma guarda do ramo GNU abaixo).
  if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    add_compile_options($<$<COMPILE_LANGUAGE:C>:/W4> /WX)
  else()
    add_compile_options($<$<COMPILE_LANGUAGE:C>:/W4>)
  endif()
  # [ASAN-MSVC] O SMU_SANITIZE so tinha forma GNU; sob MSVC o flag equivalente e /fsanitize=address
  # (AddressSanitizer do toolset 14.5x). Sem este ramo a opcao era Aceita e IGNORADA — pior que
  # ausente, porque faz creer que houve instrumentacao. /INCREMENTAL:NO e obrigatorio: o ASan nao
  # aceita link incremental. Deteccao de VAZAMENTO em Windows eh limitada (LSan nao existe nessa
  # plataforma); o que este build cobre e uso-after-free, out-of-bounds e duplo free.
  if(SMU_SANITIZE)
    # [ASAN-MSVC / FLAG-COMPAT] Sem /RTCc: as checagens de runtime do MSVC conflitam com qualquer
    # nivel de otimizacao (D8016 medido em RelWithDebInfo: '/O2' e '/RTCc' sao incompativeis) e o
    # AddressSanitizer ja cobre out-of-bounds/use-after-free/duplo-free com mais precisao.
    add_compile_options(/fsanitize=address /Zi)
    add_link_options(/fsanitize=address /INCREMENTAL:NO)
  endif()
else()
  add_compile_options($<$<COMPILE_LANGUAGE:C>:-std=c99>
                      $<$<COMPILE_LANGUAGE:C>:-pedantic>
                      $<$<COMPILE_LANGUAGE:C>:-Wall>
                      $<$<COMPILE_LANGUAGE:C>:-Wextra>)
  # -Werror apenas quando ui/ é o projeto top-level: embutido na build da raiz,
  # os flags globais da raiz (-Wswitch/-Wswitch-enum) transformariam warnings
  # tolerados do C99 em erros de compilação.
  if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    add_compile_options($<$<COMPILE_LANGUAGE:C>:-Werror>)
  endif()
  if(SMU_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
  # Guard MINGW: -static e a forma GNU; sob clang-mingw/msvc o flag nao existe (a ausencia fica
  # nomeada aqui em vez de virar erro de link misterioso). Sanitizers exigem runtime dinamico e
  # anulam a opcao — as duas coisas juntas nao sao uma combinacao suportada.
  if(SMU_STATIC_LINK AND MINGW AND NOT SMU_SANITIZE)
    string(APPEND CMAKE_EXE_LINKER_FLAGS " -static")
    string(APPEND CMAKE_SHARED_LINKER_FLAGS " -static")
  endif()
endif()

add_library(sym_ui_core STATIC
  src/util.c
  src/parser.c
  src/render_linear.c
  src/render_2d.c
  src/render_pretty.c
  src/render_result.c
  src/lineedit.c
  src/session.c
  src/session_expand.c    # [REFACTOR/Fase 2] bindings/expansao (era parte de session.c)
  src/session_cmds.c      # [REFACTOR/Fase 2] assume/plot/comandos de sessao (era parte de session.c)
  src/plot.c)             # [SPRINT-1/F3 PLOT-FACE] grade ASCII do plot (C puro, sem lib)
target_include_directories(sym_ui_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(SYMMATH_OPTIMIZE_SIZE AND NOT MSVC)
  target_compile_options(sym_ui_core PRIVATE -Oz)
  if(NOT MINGW)
    # ld Xtensa: call8 fora de alcance (±256 KB) sem longcalls.
    target_compile_options(sym_ui_core PRIVATE -mlongcalls -flto)
    target_link_options(sym_ui_core PRIVATE -flto)
  endif()
endif()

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

# Perfil embarcado (SYMMATH_OPTIMIZE_SIZE, preset `esp32` da raiz): só o
# firmware do repl util (smu_adapter) — testes/demo ficam fora.
if(NOT SYMMATH_OPTIMIZE_SIZE)
  smu_test(test_parser)
  smu_test(test_render)
  smu_test(test_render_pretty)
  smu_test(test_render2d)
  smu_test(test_lineedit)
  smu_test(test_session)
  smu_test(test_plot)       # [SPRINT-1/F3] pins de desenho/recusa da face-ploto
  smu_test(test_fuzz)
  smu_test(test_portability)
  smu_test(test_regressions_c31)   # [cases-c31] regressões-da-camada-de-entrada (aditivo)

  # Programa demonstrativo do nucleo com motor de teste (sem biblioteca): util para
  # medidas manuais de RAM/pilha/tamanho sem tocar no adaptador.
  add_executable(smu_demo examples/demo.c)
  target_link_libraries(smu_demo PRIVATE sym_ui_core sym_test_engine)
endif()

# ------------------ adaptador opcional (fora do caminho C99) ------------------
if(SMU_BUILD_ADAPTER)
  enable_language(CXX)
  if(NOT DEFINED SYMMATH_INCLUDE OR NOT DEFINED SYMMATH_LIB)
    message(FATAL_ERROR
      "SMU_BUILD_ADAPTER exige -DSYMMATH_INCLUDE=<repo>/include e "
      "-DSYMMATH_LIB=<libsymmath>")
  endif()
  # [MULTI-GCC] Falhar alto quando o major do compilador diverge — o
  # sintoma silencioso é a libgcov do linkador descartar os contadores
  # de cobertura C++ da lib (gcda nunca gravado; gcovr reporta 0% sem
  # erro) e, fora de cobertura, ABI/headers de toolchain misturados.
  # (1) C e CXX deste build precisam ser o mesmo major.
  if(DEFINED CMAKE_C_COMPILER_VERSION AND DEFINED CMAKE_CXX_COMPILER_VERSION)
    string(REGEX MATCH "^[0-9]+" _smu_c_major "${CMAKE_C_COMPILER_VERSION}")
    string(REGEX MATCH "^[0-9]+" _smu_cxx_major "${CMAKE_CXX_COMPILER_VERSION}")
    if(NOT _smu_c_major STREQUAL _smu_cxx_major)
      message(FATAL_ERROR
        "SMU_BUILD_ADAPTER: compiladores C (${CMAKE_C_COMPILER}, "
        "${CMAKE_C_COMPILER_VERSION}) e CXX (${CMAKE_CXX_COMPILER}, "
        "${CMAKE_CXX_COMPILER_VERSION}) têm majors diferentes. "
        "Configure com o mesmo major, ex.: "
        "-DCMAKE_C_COMPILER=gcc-13 -DCMAKE_CXX_COMPILER=g++-13")
    endif()
  endif()
  # (2) O major deste build precisa casar com o compilador que gerou a
  # lib (carimbo symmath-compiler.txt ao lado de SYMMATH_LIB, escrito
  # pelo CMakeLists da raiz). Sem carimbo (lib de build antigo): aviso,
  # não bloqueio — mas reconstrua a lib para habilitar a checagem.
  get_filename_component(_smu_lib_dir "${SYMMATH_LIB}" DIRECTORY)
  if(EXISTS "${_smu_lib_dir}/symmath-compiler.txt" AND DEFINED CMAKE_CXX_COMPILER_VERSION)
    file(READ "${_smu_lib_dir}/symmath-compiler.txt" _smu_stamp)
    string(REGEX MATCH "SYMMATH_CXX_COMPILER_VERSION=([0-9]+)" _smu_lib_match "${_smu_stamp}")
    if(_smu_lib_match AND NOT CMAKE_MATCH_1 STREQUAL _smu_cxx_major)
      message(FATAL_ERROR
        "SMU_BUILD_ADAPTER: a lib ${SYMMATH_LIB} foi compilada com "
        "CXX major ${CMAKE_MATCH_1} (carimbo symmath-compiler.txt), mas "
        "este build usa ${CMAKE_CXX_COMPILER} "
        "(${CMAKE_CXX_COMPILER_VERSION}). A libgcov do linkador "
        "descartaria os contadores de cobertura C++ em silêncio. "
        "Reconstrua a lib e o UI com o mesmo major, ex.: "
        "-DCMAKE_C_COMPILER=gcc-13 -DCMAKE_CXX_COMPILER=g++-13")
    endif()
  else()
    message(WARNING
      "SMU_BUILD_ADAPTER: carimbo symmath-compiler.txt não encontrado "
      "ao lado de ${SYMMATH_LIB}; checagem de major C/CXX vs lib "
      "desabilitada. Reconstrua a lib com o CMakeLists atual para "
      "habilitá-la.")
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
  # [REFACTOR/Fase 3] adaptador dividido por assunto (convert/ineq/expr_ops/
  # dsolve/ops) numa biblioteca estatica: smu_adapter e os testes de regressao
  # linkam a biblioteca em vez de compilar o TU inteiro cada um.
  add_library(symmath_adapter_lib STATIC
    adapter/adapter_convert.cpp
    adapter/adapter_groebner.cpp
    adapter/adapter_ineq.cpp
    adapter/adapter_expr_ops.cpp
    adapter/adapter_dsolve.cpp
    adapter/adapter_ops.cpp
    adapter/adapter_patterns.cpp)  # [PATTERNS-REPL] parser de padrões em texto + matchq/match/cases/replace
  target_include_directories(symmath_adapter_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include PRIVATE ${SYMMATH_INCLUDE})
  # enum->texto vive em symmath_localize (decisao do dono: fora do nucleo);
  # o adaptador e camada de UI e o consome. Embutido na build da raiz, linka
  # o alvo (ordem garantida); standalone, o arquivo ao lado de SYMMATH_LIB.
  set(SMU_LOCALIZE_LIB "")
  if(TARGET symmath_localize)
    set(SMU_LOCALIZE_LIB symmath_localize)
  else()
    get_filename_component(_smu_localize_lib "${SYMMATH_LIB}" DIRECTORY)
    if(EXISTS "${_smu_localize_lib}/libsymmath_localize.a")
      set(SMU_LOCALIZE_LIB "${_smu_localize_lib}/libsymmath_localize.a")
    endif()
  endif()
  set_target_properties(symmath_adapter_lib PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  # Exception-free em todo perfil: o adaptador compila contra headers SYMMATH_NO_EXCEPTIONS
  # (lib pré-compilada não propaga as flags PUBLIC do alvo symmath).
  target_compile_definitions(symmath_adapter_lib PRIVATE SYMMATH_NO_EXCEPTIONS)
  if(MSVC)
    target_compile_options(symmath_adapter_lib PRIVATE /GR-)
  else()
    target_compile_options(symmath_adapter_lib PRIVATE -fno-exceptions -fno-rtti)
  endif()
  add_executable(smu_adapter
    adapter/adapter_main.c)
  if(SYMMATH_OPTIMIZE_SIZE AND NOT MINGW)
    # ESP32-S3 bare-metal: crt0 próprio + linker script (flash 0x42000000,
    # DRAM 0x3C000000). Sem isso o ELF linka em 0x40000000 e o boot ROM
    # rejeita com 'invalid header'.
    enable_language(ASM)
    target_sources(smu_adapter PRIVATE ${CMAKE_SOURCE_DIR}/esp32/crt0.s)
    target_link_options(smu_adapter PRIVATE -nostartfiles
      "-T${CMAKE_SOURCE_DIR}/esp32/esp32s3.ld")
    # Hello world minimo p/ validar o pipeline (crt0 + script + elf2image)
    # sem depender da biblioteca: imprime na UART0 e conta.
    add_executable(hello_world ${CMAKE_SOURCE_DIR}/esp32/hello_world/hello.c
      ${CMAKE_SOURCE_DIR}/esp32/crt0.s)
    target_link_options(hello_world PRIVATE -nostartfiles
      "-T${CMAKE_SOURCE_DIR}/esp32/esp32s3.ld")
    set_target_properties(hello_world PROPERTIES C_STANDARD 11)
  endif()
  target_include_directories(smu_adapter PRIVATE ${SYMMATH_INCLUDE})
  target_link_libraries(smu_adapter PRIVATE symmath_adapter_lib sym_ui_core ${SMU_LOCALIZE_LIB} ${SYMMATH_LIB})
  if(NOT SMU_GIT_REV STREQUAL "")
    target_compile_definitions(sym_ui_core PUBLIC SMU_REV="${SMU_GIT_REV}")
  endif()
  set_target_properties(smu_adapter PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  if(SYMMATH_OPTIMIZE_SIZE AND NOT MSVC)
    # MinGW GCC 16: -Os + -static + libstdc++ deixa o move-ctor de std::string
    # sem definição no link (medido: -O0/-O1/-O2/-O3 ok, só -Os falha).
    # O adapter é C++; -O2 (após o -Os do MinSizeRel) evita o defeito.
    # Seções por função + gc-sections: o perfil de tamanho já faz isto na lib;
    # sem isto o adaptador carrega corpos nunca referenciados.
    target_compile_options(symmath_adapter_lib PRIVATE -O2
      -ffunction-sections -fdata-sections)
    target_compile_options(smu_adapter PRIVATE -O2
      -ffunction-sections -fdata-sections)
    if(NOT MINGW)
      target_compile_options(symmath_adapter_lib PRIVATE -flto)
      target_compile_options(smu_adapter PRIVATE -flto)
      target_link_options(smu_adapter PRIVATE -flto)
    endif()
    target_link_options(smu_adapter PRIVATE "-Wl,--gc-sections")
    if(NOT MINGW)
      # ld Xtensa: relaxação (call8 -> callx0 fora do alcance de ±256 KB).
      target_link_options(smu_adapter PRIVATE "-Wl,--relax")
      # -mlongcalls: força callx0 (a relaxação não converteu todos os call8).
      target_compile_options(symmath_adapter_lib PRIVATE -mlongcalls)
      target_compile_options(smu_adapter PRIVATE -mlongcalls)
    endif()
  endif()
  # Cross ESP32-S3 (único caminho p/ firmware): ELF -> imagem ESP via
  # esptool elf2image (cabeçalho 0xE9, segmentos flash/DRAM) + bootloader
  # + partições + firmware.bin mesclado (0x0/0x8000/0x10000). MinGW NUNCA
  # gera código ESP32 (objcopy -O binary do host causava 'invalid header').
  # (add_custom_command(TARGET ...) só pode estar neste diretório.)
  if(SYMMATH_OPTIMIZE_SIZE AND NOT MINGW)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    find_program(SYMMATH_ESPTTOOL NAMES esptool.exe esptool
      HINTS "$ENV{USERPROFILE}/AppData/Local/Arduino15/packages/esp32/tools/esptool_py/5.3.1")
    # Defaults p/ a instalação Arduino15 local; override com -D se o core
    # estiver em outro caminho.
    if(NOT DEFINED SYMMATH_ESP32S3_LIBS_DIR)
      set(SYMMATH_ESP32S3_LIBS_DIR "$ENV{USERPROFILE}/AppData/Local/Arduino15/packages/esp32/tools/esp32s3-libs/3.3.12" CACHE PATH "Diretório esp32s3-libs (bootloader_dio_80m.elf)")
    endif()
    if(NOT DEFINED SYMMATH_ESP32_PARTITIONS_DIR)
      set(SYMMATH_ESP32_PARTITIONS_DIR "$ENV{USERPROFILE}/AppData/Local/Arduino15/packages/esp32/hardware/esp32/3.3.12/tools/partitions" CACHE PATH "Diretório de tabelas de partição")
    endif()
    find_program(SYMMATH_GEN_PART NAMES gen_esp32part.py gen_esp32part.exe
      HINTS "$ENV{USERPROFILE}/AppData/Local/Arduino15/packages/esp32/hardware/esp32/3.3.12/tools")
    if(SYMMATH_ESPTTOOL AND SYMMATH_ESP32S3_LIBS_DIR AND SYMMATH_ESP32_PARTITIONS_DIR)
      set(_smu_outdir "$<TARGET_FILE_DIR:smu_adapter>")
      add_custom_command(TARGET hello_world POST_BUILD
        COMMAND ${SYMMATH_ESPTTOOL} --chip esp32s3 elf2image
                --flash-mode dio --flash-freq 80m --flash-size 16MB
                -o "$<TARGET_FILE_DIR:hello_world>/hello_world.bin"
                "$<TARGET_FILE:hello_world>"
        COMMENT "gerando hello_world.bin (esptool elf2image)")
      if(Python3_Interpreter_FOUND)
        # Remove os segmentos PADDING (endereco 0) que o elf2image insere:
        # o bootloader aborta em mmu_hal_map_region ao mapear a regiao de
        # um segmento com endereco 0 (mmu_hal.c:84).
        add_custom_command(TARGET hello_world POST_BUILD
          COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/esp32/tools/strip_padding.py"
                  "$<TARGET_FILE_DIR:hello_world>/hello_world.bin"
                  "$<TARGET_FILE_DIR:hello_world>/hello_world.bin.tmp"
          COMMAND ${CMAKE_COMMAND} -E rename
                  "$<TARGET_FILE_DIR:hello_world>/hello_world.bin.tmp"
                  "$<TARGET_FILE_DIR:hello_world>/hello_world.bin"
          COMMENT "removendo segmentos PADDING (strip_padding.py)")
      endif()
      if(SYMMATH_GEN_PART AND Python3_Interpreter_FOUND)
        # Mesclado p/ carregar num so arquivo (ex.: ESP-EMU): bootloader
        # 0x0 + particoes 0x8000 + hello_world 0x10000.
        add_custom_command(TARGET hello_world POST_BUILD
          COMMAND ${Python3_EXECUTABLE} "${SYMMATH_GEN_PART}" -q
                  "${CMAKE_SOURCE_DIR}/esp32/partitions/bare_minimum_aligned.csv"
                  "${_smu_outdir}/partitions.bin"
          COMMAND ${SYMMATH_ESPTTOOL} --chip esp32s3 merge-bin --flash-mode dio
                  --flash-freq 80m --flash-size 16MB
                  -o "${_smu_outdir}/hello_world_firmware.bin"
                  0x0 "${_smu_outdir}/bootloader.bin"
                  0x8000 "${_smu_outdir}/partitions.bin"
                  0x10000 "${_smu_outdir}/hello_world.bin"
          COMMENT "gerando hello_world_firmware.bin (merge-bin)")
      endif()
      add_custom_command(TARGET smu_adapter POST_BUILD
        COMMAND ${SYMMATH_ESPTTOOL} --chip esp32s3 elf2image
                --flash-mode dio --flash-freq 80m --flash-size 16MB
                -o "${_smu_outdir}/smu_adapter.bin" "$<TARGET_FILE:smu_adapter>"
        COMMENT "gerando smu_adapter.bin (esptool elf2image)")
      if(Python3_Interpreter_FOUND)
        add_custom_command(TARGET smu_adapter POST_BUILD
          COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/esp32/tools/strip_padding.py"
                  "${_smu_outdir}/smu_adapter.bin" "${_smu_outdir}/smu_adapter.bin.tmp"
          COMMAND ${CMAKE_COMMAND} -E rename "${_smu_outdir}/smu_adapter.bin.tmp"
                  "${_smu_outdir}/smu_adapter.bin"
          COMMENT "removendo segmentos PADDING (strip_padding.py)")
      endif()
      add_custom_command(TARGET smu_adapter POST_BUILD
        COMMAND ${SYMMATH_ESPTTOOL} --chip esp32s3 elf2image
                --flash-mode dio --flash-freq 80m --flash-size 16MB
                -o "${_smu_outdir}/bootloader.bin"
                "${SYMMATH_ESP32S3_LIBS_DIR}/bin/bootloader_dio_80m.elf"
        COMMENT "gerando smu_adapter.bin + bootloader.bin (esptool elf2image)")
      if(SYMMATH_GEN_PART AND Python3_Interpreter_FOUND)
        add_custom_command(TARGET smu_adapter POST_BUILD
          COMMAND ${Python3_EXECUTABLE} "${SYMMATH_GEN_PART}" -q
                  "${CMAKE_SOURCE_DIR}/esp32/partitions/bare_minimum_aligned.csv"
                  "${_smu_outdir}/partitions.bin"
          COMMAND ${SYMMATH_ESPTTOOL} --chip esp32s3 merge-bin --flash-mode dio
                  --flash-freq 80m --flash-size 16MB
                  -o "${_smu_outdir}/firmware.bin"
                  0x0 "${_smu_outdir}/bootloader.bin"
                  0x8000 "${_smu_outdir}/partitions.bin"
                  0x10000 "${_smu_outdir}/smu_adapter.bin"
          COMMENT "gerando partitions.bin + firmware.bin (merge-bin)")
      endif()
    else()
      message(WARNING "esptool/partições ESP32-S3 não encontrados: só o ELF será gerado (sem .bin flashável).")
    endif()
  endif()
  if(NOT SYMMATH_OPTIMIZE_SIZE)
    add_test(NAME smoke_adapter COMMAND smu_adapter --selftest)
    # [HOST-PINS] Modos do hospede adapter_main.c que o smoke nao toca:
    # --doctor (ambiente de entrada), --probe (registro de bytes brutos),
    # -c (exit/roteamento por fragmento, ABSENT != falha), --script e a
    # exclusao mutua -c/--script. Script CMake: verifica RESULT+stdout+stderr.
    foreach(_mode doctor probe c_mode script mutual_exclusion help version missing_arg repl_oversized repl_eof)
      add_test(NAME adapter_${_mode}
               COMMAND ${CMAKE_COMMAND}
                       -DSMU_ADAPTER_EXE=$<TARGET_FILE:smu_adapter>
                       -DSMU_MODE=${_mode}
                       -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_adapter_main.cmake)
    endforeach()
  endif()

  # [CMDLET] Instalacao como comando: o executavel estatico (SMU_STATIC_LINK) nao carrega DLL
  # nenhuma de toolchain, entao copia-lo para uma pasta do PATH o torna invocavel por nome em
  # qualquer diretorio. O nome curto vem de um SHIM de texto (smu.cmd), nao de uma segunda copia
  # do binario: duplicar ~10 MB por conveniencia de teclado inflaria a instalacao e criaria duas
  # versoes que podem divergir. O shim repassa argv sem interpretacao (%*) e resolve o proprio
  # caminho via %~dp0, entao funciona moveido/de qualquer diretorio corrente.
  # NAO ha instalacao implicita: 'cmake --install' continua sendo decisao explicita de quem constroi.
  install(TARGETS smu_adapter RUNTIME DESTINATION bin)
  # Caminho literal 'bin' de proposito: o projeto nao inclui GNUInstallDirs, entao
  # CMAKE_INSTALL_BINDIR nao existe e uma referencia a ele expandiria para vazio (bug observado:
  # o exe ia para <prefix>/bin e o shim para <prefix>/). Mesma string nos dois sitos, sempre junto.
  install(CODE [[
    # Duas gravacoes separadas em vez de uma com sequencias \r\n: no nivel de escaping deste comando
    # o retorno de carro duplicava (^M^M observada no primeiro teste). Linha a linha com \n simples,
    # verificado que cmd.exe executa o pass-through sem problema.
    file(WRITE "${CMAKE_INSTALL_PREFIX}/bin/smu.cmd" "@echo off\n")
    file(APPEND "${CMAKE_INSTALL_PREFIX}/bin/smu.cmd" "%~dp0smu_adapter.exe %*\n")
  ]])

  # Teste de adaptador: mesma receita (symmath_adapter_lib + sym_ui_core + libsymmath).
  # 2o argumento opcional: diretorio extra de includes (ex.: ../src para o provador privado).
  if(NOT SYMMATH_OPTIMIZE_SIZE)
    function(smu_adapter_test name source)
      add_executable(${name} ${source})
      target_include_directories(${name} PRIVATE ${SYMMATH_INCLUDE} ${ARGN})
      target_link_libraries(${name} PRIVATE symmath_adapter_lib sym_ui_core ${SMU_LOCALIZE_LIB} ${SYMMATH_LIB})
      set_target_properties(${name} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
      add_test(NAME ${name} COMMAND ${name})
    endfunction()
    # [BATCH-ui-fixes / cases-c45] adapter-layer regression pins.
    # [QUAD-PARAM/2a] O pin de confirmacao usa o provador privado do modulo calculus (src/).
    smu_adapter_test(test_regressions_c45 tests/test_regressions_c45.cpp ${CMAKE_CURRENT_SOURCE_DIR}/../src)
    # [REPL-UNIVERSAL] Guard anti-regressao 'tudo eh expressao' + pins de avaliacao aninhada.
    smu_adapter_test(test_universal_expr tests/test_universal_expr.cpp)
    # [REFACTOR/Fase 6] Propriedades da expansao de bindings sobre sessao REAL + adaptador.
    smu_adapter_test(test_session_expansion tests/test_session_expansion.cpp)
    # [BUG-1] Propriedade do round-trip format -> sm_render_pretty -> sm_parse.
    smu_adapter_test(test_roundtrip_pretty tests/test_roundtrip_pretty.cpp)
  endif()

  # [CORPUS] Suíte orientada a arquivos: cada par tests/repl_corpus/<nn>_<slug>.in.txt /
  # .expect.txt vira UM teste ctest; o runner redireciona o .in.txt via stdin ao processo
  # smu_adapter, normaliza o ruído de apresentação (banner/prompts/CRLF) e faz diff contra o
  # golden. A JUSTIFICATIVA matemática de cada expect vive no INDEX.md da pasta (disciplina
  # da casa: sem prova nada publicado). Regeneração OFFLINE (--record / regen_gt.sh) fica fora
  # do ctest: ctest não depende de rede nem de licença Wolfram.
  if(NOT SYMMATH_OPTIMIZE_SIZE)
    add_executable(corpus_runner tools/corpus_runner.c)
    set(CORPUS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tests/repl_corpus)
    file(GLOB CORPUS_IN_FILES CONFIGURE_DEPENDS ${CORPUS_DIR}/*.in.txt)  # re-glob a cada build: caso novo entra sem reconfigure manual
    list(SORT CORPUS_IN_FILES)
    foreach(in_file ${CORPUS_IN_FILES})
      get_filename_component(case_stem ${in_file} NAME_WE) # "nn_slug.in.txt" -> "nn_slug"
      add_test(NAME repl_corpus_${case_stem}
               COMMAND corpus_runner ${in_file}
                       ${CORPUS_DIR}/${case_stem}.expect.txt
                       $<TARGET_FILE:smu_adapter>
                       ${case_stem})
    endforeach()
  endif()
endif()