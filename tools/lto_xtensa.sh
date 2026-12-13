#!/usr/bin/env bash
# Medicao xtensa real (missao DEDICADA, Ponto 2) — tres configs equivalentes ao
# perfil embarcado do repo, cross-compiladas com o toolchain oficial Espressif.
# Desvio documentado: toolchain bare-metal + newlib generico (NAO e firmware ESP-IDF
# completo; sem particionamento IRAM/.flash.rodata — alvo so de TAMANHO de codigo).
#   bash tools/lto_xtensa.sh [x-base|x-gcf|x-lto|all]
set -uo pipefail
LAB="${LAB:-$HOME/lto-lab}"
SRC="$LAB/src"
OUT="$LAB/xtensa"
export PATH="$LAB/xtensa/bin:$PATH"
CC=xtensa-esp-elf-g++
CFG="${1:-all}"

BASE_FLAGS=(-std=c++17 -Os -DNDEBUG
  -I"$SRC/include" -I"$SRC/src"
  -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO -DSYMMATH_NO_LIBC_FLOAT
  -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-ident
  -fno-asynchronous-unwind-tables -fno-unwind-tables
  -mlongcalls -mtext-section-literals)
FL_BASE="${BASE_FLAGS[*]}"

SRCS=$(cd "$SRC" && grep -oE 'src/[a-z_/]+\.cpp' CMakeLists.txt | sort -u)

build() {
  local cfg=$1 EXTRA="" SECT="" LTO="" rc=0
  case $cfg in
    x-base) ;;
    x-gcf)  SECT="-ffunction-sections -fdata-sections" ;;
    x-lto)  EXTRA="-flto"; LTO="-flto"; SECT="-ffunction-sections -fdata-sections" ;;
    *) echo "cfg invalida" >&2; return 2 ;;
  esac
  local d="$OUT/$cfg"; rm -rf "$d"; mkdir -p "$d/obj"
  local t0=$(date +%s)
  : > "$d/warn.log"
  local f o
  for f in $SRCS; do
    o="$d/obj/$(echo "$f" | tr / _ | sed 's/\.cpp$//').o"
    # shellcheck disable=SC2086
    $CC $FL_BASE $EXTRA $SECT -c "$SRC/$f" -o "$o" 2>>"$d/warn.log" || rc=1
  done
  [[ $rc == 0 ]] || { echo "COMPILE FALHOU: $cfg"; grep -i error "$d/warn.log" | head; return 1; }
  # shellcheck disable=SC2086
  $CC $FL_BASE $LTO $SECT "$d"/obj/*.o "$SRC/examples/embedded_min.cpp" $EXTRA $SECT \
    -Wl,--gc-sections -static -o "$d/embedded_min.elf" 2>>"$d/warn.log" || {
    echo "LINK FALHOU: $cfg"; grep -viE 'warning|not implemented' "$d/warn.log" | tail -5; return 1; }
  xtensa-esp-elf-strip --strip-all "$d/embedded_min.elf" -o "$d/embedded_min.stripped"
  local t1=$(date +%s)
  local total=$(stat -c %s "$d/embedded_min.stripped")
  local secs=$(xtensa-esp-elf-size -A "$d/embedded_min.stripped" |
    awk '$1==".text"{t=$2}$1==".rodata"{r=$2}$1==".eh_frame"{e=$2}$1==".data"{da=$2}$1==".bss"{b=$2}END{printf "text=%d rodata=%d eh_frame=%d data=%d bss=%d", t, r, e, da, b}')
  local warns=$(grep -ci warning "$d/warn.log" 2>/dev/null || echo 0)
  echo "cfg=$cfg segundos=$((t1-t0)) stripped=$total $secs warns=$warns"
}

case $CFG in
  all) for c in x-base x-gcf x-lto; do build "$c"; done ;;
  *)   build "$CFG" ;;
esac
echo "== avisos nao-newlib (secao/atributo/LTO) em cada cfg =="
for d in "$OUT"/x-*/; do
  [[ -d $d ]] || continue
  n=$(grep -i warning "$d/warn.log" 2>/dev/null | grep -viE "not implemented|newlib|libc.a|libstdc" | wc -l)
  echo "$(basename "$d"): $n avisos proprios"
  grep -i warning "$d/warn.log" 2>/dev/null | grep -viE "not implemented|newlib|libc.a|libstdc" | head -5
done