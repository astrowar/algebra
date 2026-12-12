#!/usr/bin/env bash
# Sanitização REAL — roda dentro do WSL, onde existem runtimes de ASan/UBSan/LSan.
#
# Por que aqui e não no MinGW: no Windows o alvo é x86_64-w64-mingw32 e nem o GCC do MinGW traz
# os runtimes (`gcc -print-file-name=libasan.a` devolve o próprio nome) nem o clang tem runtime
# para alvo MSVC sem Visual Studio. Linux resolve os dois problemas de uma vez.
#
# Cobertura obtida:
#   AddressSanitizer  overflow de heap/stack, uso-after-free, duplo free;
#   LeakSanitizer     vazamento em saída (vem junto com ASan no Linux);
#   UndefinedBehavior sanitizer (em modo abort-on-error): desvio de inteiro assinado, alinhamento,
#                     uso de valor fora do domínio do enumerador, etc.
#
# Uso: tools/sanitize_wsl.sh [distro]
set -euo pipefail

DISTRO="${1:-}"
if [ -n "$DISTRO" ]; then set -- wsl.exe -d "$DISTRO"; else set -- wsl.exe; fi

FLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"

"$@" -u root -e bash -lc "
  set -euo pipefail
  cd /mnt/c/dev/algebra
  export ASAN_OPTIONS=detect_leaks=1:abort_on_error=1
  export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1

  cmake -S . -B build-sanitized -G 'Unix Makefiles' \
        -DCMAKE_CXX_FLAGS='$FLAGS -Wall -Wextra -Wpedantic' >/dev/null
  cmake --build build-sanitized -j\$(nproc) 2>&1 | grep -Ei 'warning|error' || true

  echo '=== suíte de contratos (ASan + UBSan + LSan) ==='
  ./build-sanitized/symmath_api_test
  echo '=== exemplo de física ==='
  ./build-sanitized/physics_throw >/dev/null && echo 'physics_throw: ok'
  echo 'sanitização concluída sem relatório'
"