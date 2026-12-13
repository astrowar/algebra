#!/usr/bin/env bash
# Diagnóstico COFF×ELF: o que cada binário conta em suas seções e de onde vem o texto.
set -uo pipefail
cd "$(dirname "$0")/.."
coff=build-embed/embedded_min.stripped.exe
elf=build-wsl/embedded_min.stripped

echo "== ELF: ldd (libstdc++ estatica ou dinam?) =="
ldd "$elf" | sed 's/^/  /'

echo "== ELF: quanto do text vem de libstdc++/gcc vs simmath? =="
nm --print-size --size-sort -S build-wsl/CMakeFiles/symmath.dir/**/*.o 2>/dev/null >/dev/null
obj_total=$(find build-wsl -name '*.o' -path '*symmath.dir*' -print0 | xargs -0 size -A |
  awk '$1 ~ /^\.text/ && $1 !~ /^\.(xdata|pdata)/ {t+=$2} END{print t}')
echo "  objetos symmath.dir text: $obj_total"

echo "== COFF: seções do stripped e do nao-strip =="
for b in build-embed/embedded_min.exe "$coff"; do
  echo "  -- $b ($(stat -c %s "$b") B)"
  size -A "$b" | tr -d '\r' | awk '$1 !~ /^\./ && $1 != "" && NF==3 {next} {print}' |
    awk 'NR>2 {if ($2+0 > 512) printf "    %8d  %s\n", $2, $1}' | head -14
done

echo "== COFF: eh_frame/pdata presentes? =="
size -A "$coff" | tr -d '\r' | grep -E 'eh_frame|pdata|xdata|exidx' | awk '{printf "    %8d  %s\n", $2, $1}' | head -6

echo "== DLLs do exe COFF =="
objdump -p "$coff" | grep 'DLL Name' | sed 's/^/  /'

echo "== ELF: contagem de simbolos no nao-strip vs strip =="
ls -la build-wsl/embedded_min | awk '{print "  non-stripped: "$5}'
ls -la "$elf" | awk '{print "  stripped:   "$5}'