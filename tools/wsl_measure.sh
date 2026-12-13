#!/usr/bin/env bash
# Medição ELF do perfil embarcado no WSL (proxy Linux da missão de tamanho).
# uso: bash tools/wsl_measure.sh [build-wsl]
set -uo pipefail
BUILD=${1:-build-wsl}
cd "$(dirname "$0")/.."

bin="$BUILD/embedded_min.stripped"
[[ -f $bin ]] || { echo "ausente: $bin"; exit 2; }

echo "== binario vinculado (stripped = flash) =="
stat -c %s "$bin" | sed 's/^/  embedded_min.stripped: /'
size -A "$bin" | awk '$1=="text"||$1=="data"||$1=="bss"{printf "  %8d %s\n", $2, $1}'

echo "== soma de objetos symmath.dir =="
find "$BUILD" -name '*.o' -path '*symmath.dir*' -print0 |
  xargs -0 size -A |
  awk '$1 ~ /^\.text/ && $1 !~ /^\.(xdata|pdata)/ {t+=$2}
       $1 ~ /^\.(data|rdata|rodata|bss)/          {d+=$2}
       END {printf "  codigo=%d dados=%d\n", t, d}'

echo "== top-60 simbolos (nm --size-sort -S mergeado, demangled) =="
tmp=$(mktemp)
for o in $(find "$BUILD" -name '*.o' -path '*symmath.dir*'); do
  obj=${o#./}; obj=${obj#*symmath.dir/}
  nm --print-size --size-sort -S "$o" 2>/dev/null | grep -v ' U ' |
    awk -v obj="$obj" '{print $2"\t"$4"\t"obj}' >> "$tmp" || true
done
sort -rn -k1 "$tmp" | head -60 | while IFS=$'\t' read -r sz name obj; do
  printf '%s\t%s\t%s\n' "$sz" "$name" "$obj"
done | python3 -c '
import subprocess, sys
lines = [l.rstrip("\n") for l in sys.stdin if l.strip()]
names = [l.split("\t")[1] for l in lines]
p = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True)
dm = p.stdout.splitlines()
for line, d in zip(lines, dm):
    sz, _, obj = line.split("\t")
    print(f"{int(sz,16):7d}  {d}\n          [{obj}]")
'
rm -f "$tmp"