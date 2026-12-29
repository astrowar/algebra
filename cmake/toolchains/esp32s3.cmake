# Toolchain Expressif (xtensa-esp32s3-elf-gcc 14.2.0, core 3.3.12).
# Uso: cmake --preset esp32s3  (ou -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/esp32s3.cmake)
# Build cruzado host->ESP32-S3: só lib + UI (sem testes/exemplos).
# O .bin gerado é imagem ELF Xtensa (objcopy -O binary), não PE/MinGW.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR xtensa)

set(_esp_xtensa_root "C:/Users/astro/AppData/Local/Arduino15/packages/esp32/tools/esp-x32/2601/bin")

find_program(ESP32S3_CXX_COMPILER NAMES xtensa-esp32s3-elf-g++ HINTS "${_esp_xtensa_root}" NO_DEFAULT_PATH)
find_program(ESP32S3_C_COMPILER NAMES xtensa-esp32s3-elf-gcc HINTS "${_esp_xtensa_root}" NO_DEFAULT_PATH)
find_program(ESP32S3_AR NAMES xtensa-esp32s3-elf-gcc-ar HINTS "${_esp_xtensa_root}" NO_DEFAULT_PATH)
find_program(ESP32S3_RANLIB NAMES xtensa-esp32s3-elf-gcc-ranlib HINTS "${_esp_xtensa_root}" NO_DEFAULT_PATH)
find_program(ESP32S3_STRIP NAMES xtensa-esp32s3-elf-strip HINTS "${_esp_xtensa_root}" NO_DEFAULT_PATH)
find_program(ESP32S3_OBJCOPY NAMES xtensa-esp32s3-elf-objcopy HINTS "${_esp_xtensa_root}" NO_DEFAULT_PATH)

if(NOT ESP32S3_CXX_COMPILER OR NOT ESP32S3_C_COMPILER)
  message(FATAL_ERROR "Toolchain Expressif não encontrado em ${_esp_xtensa_root}")
endif()

set(CMAKE_CXX_COMPILER ${ESP32S3_CXX_COMPILER})
set(CMAKE_C_COMPILER ${ESP32S3_C_COMPILER})
if(ESP32S3_AR)
  set(CMAKE_AR ${ESP32S3_AR})
endif()
if(ESP32S3_RANLIB)
  set(CMAKE_RANLIB ${ESP32S3_RANLIB})
endif()
if(ESP32S3_STRIP)
  set(CMAKE_STRIP ${ESP32S3_STRIP})
endif()
if(ESP32S3_OBJCOPY)
  set(CMAKE_OBJCOPY ${ESP32S3_OBJCOPY})
endif()

# Sem try_run (cross): teste de compilação via biblioteca estática.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH "${_esp_xtensa_root}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
