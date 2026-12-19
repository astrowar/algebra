#!/bin/bash
# Gate POST-LINK gc-sections da fatia SPRINT-2 lib (docs/size_ledger.md §20.x).
# Metodologia §14/§19: builds ISOLADOS do perfil embed (§10.1: MinSizeRel + EMBEDDED_FLAGS + PROFILE);
# sondas de consumidor mínimo compiladas com as MESMAS flags que o CMake aplica aos executáveis
# (extraídas de `ninja -t commands symmath_api_tour` no build embed), linkadas contra o libsymmath.a
# de cada árvore com -Wl,-Map para atribuição por objeto (cross-check §14.1).
set -euo pipefail
export PATH="/c/dev/mingw64/bin:$PATH"
ROOT=/c/dev/algebra-wt-s2p
OUT=$ROOT/evidence/s2lib_postlink
CXX=/c/dev/mingw64/bin/c++.exe
STRIP=/c/dev/mingw64/bin/strip.exe
SIZE=/c/dev/mingw64/bin/size.exe

# Flags VERBATIM do alvo symmath_api_tour no perfil embed completo.
CFLAGS=(-DSYMMATH_NO_EXCEPTIONS -Os -DNDEBUG -std=c++23 -Wall -Wextra -Wpedantic
        -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -fno-threadsafe-statics
        -fno-ident -fno-asynchronous-unwind-tables -fno-unwind-tables -DSYMMATH_NO_LIBC_FLOAT
        -fno-inline-functions-called-once -Oz -fno-enforce-eh-specs)

build_probe() {  # $1 tag da árvore, $2 dir-fontes, $3 dir-build-embed
  local tag=$1 src=$2 bld=$3
  for probe in probe_sym probe_1d probe_nd; do
    "$CXX" "${CFLAGS[@]}" -I"$src/include" -I"$src/src" -c "$OUT/$probe.cpp" \
      -o "$OUT/${probe}_${tag}.obj"
    "$CXX" -Os -DNDEBUG -Wl,--gc-sections -Wl,-u,__cxa_demangle -Wl,-Map="$OUT/${probe}_${tag}.map" \
      "$OUT/${probe}_${tag}.obj" -o "$OUT/${probe}_${tag}.exe" "$bld/libsymmath.a"
    "$STRIP" --strip-all "$OUT/${probe}_${tag}.exe" -o "$OUT/${probe}_${tag}.stripped.exe"
  done
}

# Bytes retidos por objeto no link (map-file): soma dos campos (endereco, tamanho, objeto).
retained_by_obj() {  # $1 = map file
  awk '/0x[0-9a-fA-F]+[ \t]+0x[0-9a-fA-F]+[ \t]+.*\.cpp\.obj\)/ {
         split($NF, a, "("); gsub(/[^A-Za-z0-9_.]/, "", a[1]);
         sz = strtonum($(NF-1)); tot[a[1]] += sz; all += sz }
       END { for (k in tot) printf "%s %d\n", k, tot[k]; printf "TOTAL %d\n", all }' "$1" | sort
}

build_probe base "$ROOT/evidence/rom_base_src" "$ROOT/evidence/rom_base_build"
build_probe post "$ROOT"                  "$ROOT/evidence/rom_post_build"

{
  echo "== 1. Artefatos do perfil embed (stripped = numero de flash) =="
  printf "%-38s %10s %10s %9s\n" artefato base post delta
  for name in libsymmath.a symmath_api_tour.stripped.exe; do
    b=$(stat -c %s "$ROOT/evidence/rom_base_build/$name")
    p=$(stat -c %s "$ROOT/evidence/rom_post_build/$name")
    printf "%-38s %10s %10s %+9s\n" "$name" "$b" "$p" "$((p-b))"
  done
  for probe in probe_sym probe_1d probe_nd; do
    b=$(stat -c %s "$OUT/${probe}_base.stripped.exe")
    p=$(stat -c %s "$OUT/${probe}_post.stripped.exe")
    printf "%-38s %10s %10s %+9s\n" "${probe}.stripped.exe" "$b" "$p" "$((p-b))"
  done

  echo
  echo "== 2. Bytes RETIDOS por TU-alvo da fatia no link do consumidor minimo (map-file) =="
  for probe in probe_sym probe_1d probe_nd; do
    for tag in base post; do
      echo "-- ${probe}_${tag}"
      retained_by_obj "$OUT/${probe}_${tag}.map" | \
        grep -E "^(integrate|num_detail)\\.cpp\\.obj|^TOTAL" || true
    done
  done

  echo
  echo "== 3. .text do OBJETO da lib em cada árvore (perfil embed; reproduz §20 nivel objeto) =="
  for tu in src/numeric/integrate.cpp src/numeric/num_detail.cpp src/calculus/integrate.cpp; do
    bs=$("$SIZE" "$ROOT/evidence/rom_base_build/CMakeFiles/symmath.dir/$tu.obj" | awk 'NR==2{print $1}')
    ps=$("$SIZE" "$ROOT/evidence/rom_post_build/CMakeFiles/symmath.dir/$tu.obj" | awk 'NR==2{print $1}')
    printf "%-34s base=%8s post=%8s delta=%+s\n" "$tu" "$bs" "$ps" "$((ps-bs))"
  done

  echo
  echo "== 4. gc-sections: simbolos do motor N-dim retidos em cada sonda (nm, exe nao-stripado) =="
  for probe in probe_sym probe_1d probe_nd; do
    for tag in base post; do
      n=$(nm -C "$OUT/${probe}_${tag}.exe" 2>/dev/null | \
          grep -cE "run_dimension|prepare_range|level_sample|sample_point|eval_dependent_bound|ndim" || true)
      printf "%-12s %-5s simbolos_ndim=%s\n" "$probe" "$tag" "$n"
    done
  done
} > "$OUT/measure.txt" 2>&1
cat "$OUT/measure.txt"
