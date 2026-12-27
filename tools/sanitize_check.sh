#!/usr/bin/env bash
# Gate persistente de sanitizers (Q-01): build Debug + ASan/UBSan em
# build-asan e ctest completo com halt_on_error. Incremental (cmake reusa
# o diretório); falha se qualquer teste falhar ou se ASan/UBSan abortarem.
set -euo pipefail
cd "$(dirname "$0")/.."
cmake --preset host-sanitize
cmake --build --preset host-sanitize -j12
ctest --preset host-sanitize -j12
echo "sanitize_check: OK (ASan+UBSan, ctest completo)"
