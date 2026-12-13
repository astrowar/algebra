#!/usr/bin/env bash
# Vigilante de processos: lista candidatos a TRAVAMENTO (> LIMITE segundos de execução).
# Uso: bash tools/watchdog_scan.sh [limite_s]   padrão 480 (8 min).
# somente-leitura por padrão; --kill adiciona coluna KILL-candidato (não mate sozinho —
# a decisão é do agente vigia para poder alertar o dono antes/atras).
set -uo pipefail
LIMITE=${1:-480}
KILL=${2:-}
ps -eo pid,etimes,args 2>/dev/null | awk -v limite="$LIMITE" -v kill_mode="$KILL" '
  NR > 1 {
    cmd = $3 " " $4 " " $5
    if ($2 > limite && cmd ~ /(cmake|mingw32-make|make|g\+\+|gcc|cc1plus|collect2|ctest|python|bash|sh)/ &&
        cmd !~ /watchdog_scan|agent/) {
      printf "%s pid=%s etimes=%ss cmd=", (kill_mode=="--kill" ? "MATAR" : "SUSPEITO"), $1, $2
      for (i=3; i<=NF && i<=9; i++) printf "%s ", $i
      print ""
    }
  }'
exit 0
