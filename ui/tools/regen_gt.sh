#!/usr/bin/env bash
# regen_gt.sh - regenera os .gt.txt (ground truth Wolfram) a partir dos .gt.wl.
#
# FERRAMENTA OFFLINE: usa WolframScript local (licença/rede); o ctest NAO depende deste
# script nem do Wolfram — apenas compara REPL vs golden da casa.
#
# Uso:  bash ui/tools/regen_gt.sh [dir-do-corpus]
# Regra do dono: cada chamada tem timeout; travou/lento => .gt.txt fica com marca
# "GT-SKIPPED: <motivo>" e o fluxo segue (o caso continua válido via expect da casa).
set -u
WOLFRAMSCRIPT="${WOLFRAMSCRIPT:-/c/Program Files/Wolfram Research/WolframScript/wolframscript.exe}"
CORPUS="${1:-$(dirname "$0")/../tests/repl_corpus}"
TIMEOUT_SECS="${GT_TIMEOUT:-60}"

if [ ! -x "$WOLFRAMSCRIPT" ]; then
  echo "wolframscript não encontrado em '$WOLFRAMSCRIPT' — defina WOLFRAMSCRIPT=<caminho>." >&2
  exit 2
fi

n_ok=0; n_skip=0
for wl in "$CORPUS"/*.gt.wl; do
  [ -e "$wl" ] || continue
  gt="${wl%.wl}.txt"
  echo "== $wl"
  if timeout "$TIMEOUT_SECS" "$WOLFRAMSCRIPT" -file "$wl" > "$gt.tmp" 2>&1; then
    # normaliza CRLF p/ LF como nos expects, preservando o texto cru do oráculo
    tr -d '\r' < "$gt.tmp" > "$gt"
    rm -f "$gt.tmp"
    echo "   -> ok ($gt)"
    n_ok=$((n_ok+1))
  else
    rc=$?
    printf 'GT-SKIPPED: wolframscript terminou com codigo %s (timeout=%ss ou erro de licença)\n' "$rc" "$TIMEOUT_SECS" > "$gt"
    rm -f "$gt.tmp"
    echo "   -> SKIPPED (marcado em $gt)"
    n_skip=$((n_skip+1))
  fi
done
echo "regen_gt: $n_ok gerados, $n_skip skipped."