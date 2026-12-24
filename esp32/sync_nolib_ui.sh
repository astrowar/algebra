#!/bin/sh
# sync_nolib_ui.sh — regenera a cópia vendorizada de ui/ dentro de
# esp32/repl_nolib/src/ui/ (T10/SC-33). A cópia NUNCA deve ser editada à mão:
# toda correção vive em ui/ e chega ao sketch por este script.
#
# A ÚNICA adaptação ESP32 não é mais uma edição de fonte: SYM_UI_MAX_TEXT
# (256 no ESP32, 4096 no host) é um macro com guarda #ifndef em
# ui/include/sym/config.h — o build do sketch passa -DSYM_UI_MAX_TEXT=256
# (ver esp32/README.md). engine_stub.cpp e o .ino ficam intocados.
set -eu
cd "$(dirname "$0")/.."
SRC=ui
DST=esp32/repl_nolib/src/ui
rm -f "$DST/src"/*.c "$DST/src"/*.h "$DST/inc/sym"/*.h
cp "$SRC/src"/*.c "$SRC/src"/*.h "$DST/src/"
cp "$SRC/include/sym"/*.h "$DST/inc/sym/"
echo "ui/ sincronizado -> $DST (incl. session_cmds.c, session_expand.c, session_internal.h)"
diff -qr "$SRC/src" "$DST/src" && diff -qr "$SRC/include/sym" "$DST/inc/sym" \
  && echo "verificado: cópia identica a ui/"
