#!/usr/bin/env bash
# Medicao dos builds do experimento LTO (missao DEDICADA, Pontos 1/5).
#   bash tools/lto_measure.sh            # todos os build-* em ~/lto-lab
#   bash tools/lto_measure.sh top        # + top-20 simbolos por build (unstripped)
set -uo pipefail
LAB="${LAB:-$HOME/lto-lab}"
MODE="${1:-sizes}"
for d in "$LAB"/build-*; do
  [[ -d $d ]] || continue
  cfg=${d#"$LAB"/build-}
  bin="$d/embedded_min.stripped"
  [[ -f $bin ]] || { printf '%-10s SEM BINARIO\n' "$cfg"; continue; }
  total=$(stat -c %s "$bin")
  secs=$(size -A "$bin" | awk '$1=="text"{t=$2}$1=="data"{da=$2}$1=="bss"{b=$2}END{printf "%d %d %d", t, da, b}')
  objs=$(find "$d" -name '*.o' -path '*symmath.dir*' | wc -l)
  printf '%-10s total=%-8s text/data/bss=%s objs=%s\n' "$cfg" "$total" "$secs" "$objs"
done
if [[ $MODE == top ]]; then
  for d in "$LAB"/build-*; do
    raw="$d/embedded_min"
    [[ -f $raw ]] || continue
    cfg=${d#"$LAB"/build-}
    echo "== top-20 simbolos: $cfg =="
    nm --print-size --size-sort -S "$raw" 2>/dev/null | grep -v ' [Uw] ' | tail -20 |
      awk '{printf "%8d  ", strtonum("0x"$2)} {sub(/^ *[0-9a-f]+ [0-9a-f]+ /,"")}1' |
      c++filt | sort -rn | head -20
  done
fi