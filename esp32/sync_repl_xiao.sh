#!/bin/sh
# sync_repl_xiao.sh — regenera a copia vendorizada de src/ + ui/ + glue
# dentro de esp32/repl_xiao/src/. A copia NUNCA deve ser editada a mao:
# toda correcao vive em src/, ui/ ou no glue do repl_cardputer_slim e
# chega ao sketch por este script.
set -eu
cd "$(dirname "$0")/.."
DST=esp32/repl_xiao/src
rm -rf "$DST/lib" "$DST/ui" "$DST/glue"
mkdir -p "$DST/lib/src" "$DST/lib/inc" "$DST/ui/src" "$DST/ui/inc" "$DST/glue"
cp -r src/. "$DST/lib/src/"
cp -r include/symmath "$DST/lib/inc/symmath"
cp -r ui/src/. "$DST/ui/src/"
cp -r ui/include/sym "$DST/ui/inc/sym"
cp esp32/repl_cardputer_slim/src/glue/symmath_adapter.cpp "$DST/glue/"
echo "repl_xiao sincronizado -> $DST"
diff -qr src "$DST/lib/src" >/dev/null && diff -qr ui/src "$DST/ui/src" >/dev/null \
  && diff -qr ui/include/sym "$DST/ui/inc/sym" >/dev/null \
  && echo "verificado: copias identicas"
