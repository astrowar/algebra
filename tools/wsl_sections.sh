#!/usr/bin/env bash
# Compara text/data/bss entre dois builds embedded_min.stripped.
# uso: bash tools/wsl_sections.sh <build-a> <build-b>
set -uo pipefail
cd "$(dirname "$0")/.."
for b in "$1" "$2"; do
  echo "== $b =="
  stat -c '  stripped total: %s' "$b/embedded_min.stripped"
  size -A "$b/embedded_min.stripped" | awk '$1=="text"||$1=="data"||$1=="bss"{printf "  %8d %s\n", $2, $1}'
done