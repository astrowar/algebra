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

if(SMU_MODE STREQUAL "doctor")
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
  check_contains(out "ausente" "-c absent")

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
