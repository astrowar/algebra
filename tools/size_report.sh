#!/usr/bin/env bash
# Relatório de tamanho/memória do binário com bloaty.
#
# Por que rodar em WSL: bloaty é built para ELF/COFF/Mach-O/WASM, mas a cadeia de debug mais rica
# (e as flags de link usadas aqui) existe no Linux; além disso é lá que se mede o alvo real de um
# MCU. Sem bloaty o script cai para `size`, que dá totais porém sem decomposição por TU.
#
# Uso: tools/size_report.sh [alvo]     (alvo padrão: symmath_api_tour; o antigo symmath_demo foi fundido nele)
set -euo pipefail

TARGET="${1:-symmath_api_tour}"
BLOATY="${BLOATY:-/opt/bloaty/build/bloaty}"

if [ ! -d build-size ]; then
  cmake -S . -B build-size -G "Unix Makefiles" >/dev/null
fi

echo "== artefatos =="
for artifact in build-tiny/libsymmath.a build-tiny/"$TARGET" build-slim/"$TARGET"; do
  [ -f "$artifact" ] && printf '  %8s bytes  %s\n' "$(stat -c %s "$artifact")" "$artifact"
done

echo
echo "== código próprio da biblioteca (.text dos nossos objetos) =="
find build-tiny -name '*.o' -path '*CMakeFiles/symmath.dir*' -exec size -A {} \; -print 2>/dev/null \
  | awk '/^\.text/ {size=$2} /\.o$/ {printf "  %7s  %s\n", size, $0}' | sort -rn | head -6

if command -v "$BLOATY" >/dev/null 2>&1 || [ -x "$BLOATY" ]; then
  echo
  echo "== decomposição por seção (bloaty) =="
  "$BLOATY" build-tiny/"$TARGET" -d sections -n 6 || true
  echo
  echo "== unidades de compilação (build com debug, para decomposição) =="
  cmake --build build-size -j"$(nproc)" "$TARGET" >/dev/null 2>&1 || true
  "$BLOATY" build-size/"$TARGET" -d compileunits -n 10 || true
else
  echo "(bloaty indisponível: instale em /opt/bloaty ou defina BLOATY=/caminho)"
fi