#!/usr/bin/env bash
# full_check.sh — verificação completa em um comando (casa: nada publicado sem medir).
# Ordem: lib + UI (preset normal, SYMMATH_BUILD_UI=ON) -> guard strings.
# Requer: cmake >= 3.20, ninja, compilador no PATH (MinGW-w64 g++ ou MSVC via toolchain).
set -euo pipefail
cd "$(dirname "$0")/.."

echo "== [1/2] lib + UI: configure+build+ctest (preset normal)"
cmake --preset normal
cmake --build --preset normal -j10
ctest --preset normal -j10

echo "== [2/2] guard de strings internas"
bash tools/check_internal_strings.sh

echo "== FULL CHECK OK"
