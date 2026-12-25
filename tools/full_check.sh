#!/usr/bin/env bash
# full_check.sh — verificação completa em um comando (casa: nada publicado sem medir).
# Ordem: lib host (preset host-dev) -> REPL/adaptador (presets de ui/) -> guard strings.
# Requer: cmake >= 3.20, ninja, compilador no PATH (MinGW-w64 g++ ou MSVC via toolchain).
set -euo pipefail
cd "$(dirname "$0")/.."

echo "== [1/3] lib host: configure+build+ctest (preset host-dev)"
cmake --preset host-dev
cmake --build --preset host-dev -j8
ctest --preset host-dev -j8

echo "== [2/3] REPL UI+adaptador: configure+build+ctest (presets de ui/)"
cmake -S ui --preset ui-adapter
cmake --build --preset ui-adapter -j8
ctest --preset ui-adapter -j8

echo "== [3/3] guard de strings internas"
bash tools/check_internal_strings.sh

echo "== FULL CHECK OK"