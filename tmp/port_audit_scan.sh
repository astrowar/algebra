#!/usr/bin/env bash
# port_audit_scan.sh — varredura reproduzível da superfície std::/libstdc++ do core.
# Usada pelo docs/portabilidade_stdcpp.md §1. Roda a partir da raiz do repo.
# Saída: tmp/port_audit_undef.txt (+ _clean), probes de link dinâmico vs estático, mapa de link.
set -euo pipefail
cd "$(dirname "$0")/.."
MINGW="/c/Users/astro/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin"
BUILD=tmp/build-tour-embed   # snapshot embed 865939a; regenerar com cmake se necessário

# 1) Símbolos undefined do archive embed, classificados por categoria
nm -C --undefined-only "$BUILD/libsymmath.a" | sed 's/^ *U //' | sort -u > tmp/port_audit_undef.txt
grep -E '^[_a-zA-Z]' tmp/port_audit_undef.txt | grep -v '\.obj:' > tmp/port_audit_undef_clean.txt
awk '{ if ($0 ~ /vector/) c="vector"; else if ($0 ~ /__cxx11|basic_string/) c="string";
       else if ($0 ~ /_Rb_tree/) c="rbtree(map/set)"; else if ($0 ~ /hashtable|_Hash_bytes|Prime_rehash|unordered/) c="unordered";
       else if ($0 ~ /Sp_counted|shared_ptr/) c="shared_ptr"; else if ($0 ~ /8function/) c="function";
       else if ($0 ~ /throw|__cxa|_Unwind/) c="EH"; else if ($0 ~ /operator new|operator delete/) c="alloc";
       else if ($0 ~ /^(mem|str)/) c="libc-mem";
       else if ($0 ~ /^(acos|asin|atan|ceil|cos|cosh|erf|exp|fabs|floor|fmax|fmin|log|log10|pow|sin|sinh|sqrt|tan|tanh|trunc|frexp|ldexp)$/) c="libm";
       else c="other-crt/abi"; cnt[c]++ } END { for(k in cnt) printf "%6d %s\n", cnt[k], k }' \
  tmp/port_audit_undef_clean.txt | sort -rn

# 2) Probe de link: mesmo app + mesma lib, dinâmico vs -static-libstdc++ (delta = custo ROM libstdc++)
FLAGS="-DNDEBUG -std=c++23 -Os -DSYMMATH_NO_EXCEPTIONS -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -fno-threadsafe-statics -fno-ident -fno-asynchronous-unwind-tables -fno-unwind-tables -DSYMMATH_NO_LIBC_FLOAT -fno-inline-functions-called-once -Oz -fno-enforce-eh-specs -Iinclude"
"$MINGW/g++" $FLAGS examples/api_tour.cpp "$BUILD/libsymmath.a" -Wl,--gc-sections -o tmp/port_tour_dyn.exe
"$MINGW/g++" $FLAGS examples/api_tour.cpp "$BUILD/libsymmath.a" -static-libstdc++ -static-libgcc -Wl,--gc-sections -Wl,-Map,tmp/port_map_static.txt -o tmp/port_tour_static.exe
"$MINGW/strip" --strip-all tmp/port_tour_dyn.exe    -o tmp/port_tour_dyn.stripped.exe
"$MINGW/strip" --strip-all tmp/port_tour_static.exe -o tmp/port_tour_static.stripped.exe
stat -c '%s %n' tmp/port_tour_dyn.stripped.exe tmp/port_tour_static.stripped.exe
# membros de libstdc++.a puxados no link estático:
sed -n '/Archive member included/,/^Memory Configuration/p' tmp/port_map_static.txt | grep -oE 'libstdc\+\+\.a\([^)]+\)' | sort -u
echo "OK — números para o doc: delta static-dynamic em bytes."