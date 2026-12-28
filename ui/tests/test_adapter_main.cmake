# test_adapter_main.cmake - pins do hospede adapter_main.c (run_doctor, --probe,
# -c, --script e a exclusao mutua -c/--script), antes cobertos so por leitura.
# Chamado via ctest com -DSMU_ADAPTER_EXE=<smu_adapter> -DSMU_MODE=<modo>.
# Cada modo verifica RESULT + stdout + stderr: saida sem codigo de saida (ou
# vice-versa) nao prova o contrato do hospede. stdin vem de INPUT/INPUT_FILE
# (pipe, nunca tty), entao os ramos "NAO (pipe...)" sao os exercitados.
if(NOT DEFINED SMU_ADAPTER_EXE OR NOT DEFINED SMU_MODE)
  message(FATAL_ERROR "uso: cmake -DSMU_ADAPTER_EXE=<exe> -DSMU_MODE=<modo> -P test_adapter_main.cmake")
endif()

function(check_contains var needle what)
  string(FIND "${${var}}" "${needle}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "${what}: esperado '${needle}' em ${var}\nconteudo: ${${var}}")
  endif()
endfunction()
function(check_not_contains var needle what)
  string(FIND "${${var}}" "${needle}" _pos)
  if(NOT _pos EQUAL -1)
    message(FATAL_ERROR "${what}: NAO esperado '${needle}' em ${var}\nconteudo: ${${var}}")
  endif()
endfunction()
function(check_rc got want what)
  if(NOT ${got} STREQUAL "${want}")
    message(FATAL_ERROR "${what}: RESULT ${got}, esperado ${want}")
  endif()
endfunction()

if(SMU_MODE STREQUAL "help")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --help
                  INPUT "" OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "--help")
  check_contains(out "sm-ui" "--help")
  check_contains(out "smu -c" "--help")
  check_contains(out "smu --script" "--help")
  check_contains(out "--selftest" "--help")
  check_contains(out "--doctor" "--help")
  check_contains(out "--version" "--help")
  check_contains(out "exit 2" "--help")
  check_not_contains(err "erro[" "--help")
  # --help so em argv[1]: com -c presente o codigo executa (precedencia).
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --help -c "1+1"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "--help com -c")
  check_contains(out "[exato] 2" "--help com -c")

elseif(SMU_MODE STREQUAL "version")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --version
                  INPUT "" OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "--version")
  check_contains(out "sm-ui 0.1" "--version")
  check_not_contains(err "erro[" "--version")

elseif(SMU_MODE STREQUAL "missing_arg")
  # -c/--script sem argumento: erro nomeado, exit 2 (antes caia no REPL).
  # Sem INPUT: o erro sai antes de qualquer leitura do stdin.
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 2 "-c sem argumento")
  check_contains(err "'-c' requer um argumento" "-c sem argumento")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --script
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 2 "--script sem argumento")
  check_contains(err "'--script' requer um argumento" "--script sem argumento")

elseif(SMU_MODE STREQUAL "repl_oversized")
  # Fronteira SYM_UI_MAX_LINE (512): 511 chars avaliam; 512/513 descartam
  # o terminador por nome e engolem a linha seguinte (terminator_dropped).
  string(REPEAT " " 508 _pad511)
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_511.in" "1+1${_pad511}\nquit\n")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}"
                  INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/adapter_511.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "repl 511")
  check_contains(out "[exato] 2" "repl 511")
  check_not_contains(out "tamanho: linha excede" "repl 511")
  string(REPEAT " " 509 _pad512)
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_512.in" "1+1${_pad512}\nquit\n")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}"
                  INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/adapter_512.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "repl 512")
  check_contains(out "tamanho: linha excede o buffer do hospede; byte extra descartado por nome" "repl 512")
  check_contains(out "stdin sem dado e sem terminal: nada foi avaliado." "repl 512")
  check_not_contains(out "[exato] 2" "repl 512")
  string(REPEAT " " 510 _pad513)
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_513.in" "1+1${_pad513}\nquit\n")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}"
                  INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/adapter_513.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "repl 513")
  check_contains(out "tamanho: linha excede o buffer do hospede; byte extra descartado por nome" "repl 513")
  check_not_contains(out "[exato] 2" "repl 513")

elseif(SMU_MODE STREQUAL "repl_eof")
  # EOF fecha a linha pendente com CR (REPL-E2): '2+' sem newline avalia
  # e publica o erro de sintaxe; stdin vazio tem ausencia nomeada.
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_eof.in" "2+")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}"
                  INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/adapter_eof.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "repl EOF pendente")
  check_contains(out "erro[sintaxe] coluna 3" "repl EOF pendente")
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_eof_empty.in" "")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}"
                  INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/adapter_eof_empty.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "repl EOF vazio")
  check_contains(out "stdin sem dado e sem terminal: nada foi avaliado." "repl EOF vazio")

elseif(SMU_MODE STREQUAL "doctor")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --doctor
                  INPUT "" OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "doctor")
  check_contains(out "doctor sm-ui rev=" "doctor")
  check_contains(out "stdin  isatty : NAO" "doctor")
  check_contains(out "stdout isatty : NAO" "doctor")
  check_contains(out "diagnostico" "doctor")
  check_contains(out "uso correto" "doctor")
  check_contains(out "smu --script arquivo" "doctor")

elseif(SMU_MODE STREQUAL "probe")
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_probe.in" "1+1\nquit\n")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --probe
                  INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/adapter_probe.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "probe")
  # 0x31 = '1': registro de bytes brutos ANTES da entrega ao nucleo.
  check_contains(err "[probe] byte 31" "probe")
  check_contains(err "[probe] sessao disse:" "probe")
  check_contains(out "[exato] 2" "probe")

elseif(SMU_MODE STREQUAL "c_mode")
  # Sucesso multi-fragmento: exit 0, um resultado por fragmento.
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "1+1; 2+2"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "-c sucesso")
  check_contains(out "[exato] 2" "-c sucesso")
  check_contains(out "[exato] 4" "-c sucesso")
  check_not_contains(err "erro[" "-c sucesso")
  # Falha de avaliacao: exit 1, erro nomeado com coluna.
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "1+"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 1 "-c sintaxe")
  check_contains(err "erro[sintaxe] coluna 3" "-c sintaxe")
  # ABSENT e ausencia HONESTA, nao falha: exit 0 (regra registrada em run_c_mode).
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "lim(1/x,x,0)"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "-c absent")
  check_contains(out "<exists> complex-infinity" "-c absent")  # lim(1/x) bilateral: C-F01 publica complex-infinity (nao "ausente")
  # diff de serie em variavel diferente da da serie: recusa nomeada, exit 1.
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "diff(taylor(x^3,x,0,3), y)"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 1 "-c diff(taylor, y)")
  check_contains(err "recusado:" "-c diff(taylor, y)")
  check_contains(err "differentiate_absent" "-c diff(taylor, y)")
  check_not_contains(out "[exato]" "-c diff(taylor, y)")
  # at() so aplica regras de igualdade: desigualdade na lista de regras e recusa.
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "at(x+y, [x>0])"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 1 "-c at(x+y, [x>0])")
  check_contains(err "recusado:" "-c at(x+y, [x>0])")
  check_contains(err "at_rule_not_equation" "-c at(x+y, [x>0])")
  check_not_contains(out "[exato]" "-c at(x+y, [x>0])")
  # Controle DISTINGUINDO '==' de '>': uma unica regra de igualdade e valida
  # (medido: [exato] list(1 + y)); recusar aqui confundiria igualdade com
  # desigualdade, aceitar [x>0] acima confundiria o contrario.
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "at(x+y, [x==1])"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "-c at(x+y, [x==1])")
  check_contains(out "[exato] list(1 + y)" "-c at(x+y, [x==1])")
  check_not_contains(err "recusado:" "-c at(x+y, [x==1])")
  # Desigualdade linear em dois simbolos: normaliza isolando y (coeficiente
  # positivo 2 preserva o sentido de '>').
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" -c "x^2 + 2*y > 0"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "-c x^2 + 2*y > 0")
  check_contains(out "[exato] y > -x^2 * 2^(-1)" "-c x^2 + 2*y > 0")
  check_not_contains(err "recusado:" "-c x^2 + 2*y > 0")

elseif(SMU_MODE STREQUAL "script")
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/adapter_script.in" "2+2\n")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --script
                          "${CMAKE_CURRENT_BINARY_DIR}/adapter_script.in"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 0 "--script")
  check_contains(out "[exato] 4" "--script")
  # Arquivo inexistente: erro nomeado, exit 2 (nunca silencio).
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --script
                          "${CMAKE_CURRENT_BINARY_DIR}/adapter_inexistente.txt"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 2 "--script ausente")
  check_contains(err "abrir script falhou" "--script ausente")

elseif(SMU_MODE STREQUAL "mutual_exclusion")
  execute_process(COMMAND "${SMU_ADAPTER_EXE}" --script foo -c "1+1"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  check_rc("${rc}" 2 "-c/--script")
  check_contains(err "mutuamente" "-c/--script")

else()
  message(FATAL_ERROR "SMU_MODE desconhecido: ${SMU_MODE}")
endif()

message(STATUS "adapter_main ${SMU_MODE} ok")
