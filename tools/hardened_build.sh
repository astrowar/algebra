#!/usr/bin/env bash
# Build "endurecido": a substituição disponível para sanitizers de memória neste alvo.
#
# Contexto honesto — não é ASan:
#   * MinGW-w64 UCRT + GCC 16 não trazem runtime de ASan/UBSan/TSan
#     (`gcc -print-file-name=libasan.a` devolve o próprio nome = "não achei");
#   * o LLVM instalado traz runtimes só para o alvo MSVC, que exigiria Visual Studio.
# O que este script faz, então: compila tudo com o modo depurado da libstdc++ e roda os binários.
#   _GLIBCXX_ASSERTIONS  acesso fora de intervalo em operator[]/span vira abort;
#   _GLIBCXX_DEBUG       validação de iteradores, alocação e uso-after-free de strings/vetores;
#   -O1 -g               mantêm rastros legíveis.
# Isso cobre uma classe real de erro (índice, iterador, vida de objeto) sem cobertura de heap
# completa — para essa precisaríamos de toolchain MSVC ou WSL/Linux.
set -euo pipefail

BUILD_DIR="${1:-build-hardened}"
FLAGS="-O1 -g -D_GLIBCXX_ASSERTIONS -D_GLIBCXX_DEBUG -Wall -Wextra -Wpedantic"

cmake -S . -B "$BUILD_DIR" -G "MinGW Makefiles" -DCMAKE_CXX_FLAGS="$FLAGS" >/dev/null
cmake --build "$BUILD_DIR" -j"$(nproc 2>/dev/null || echo 4)" 2>&1 | grep -Ei "warning|error" || true

"./$BUILD_DIR/symmath_api_test.exe"
"./$BUILD_DIR/physics_throw.exe" > /dev/null && echo "physics_throw: ok"

echo "build endurecido concluído ($BUILD_DIR)"