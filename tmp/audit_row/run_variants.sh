#!/usr/bin/env bash
# Driver de variantes AUDIT-STUB: para cada variante, stuba as rows indicadas na cópia
# tmp/audit_row/tree/src/calculus/integrate.cpp, recompila SÓ a lib + sonda, roda o corpus
# e grava tmp/audit_row/out_<variante>.txt. Restaurada a cópia pristine entre variantes.
set -u
cd /c/dev/algebra
SRC=tmp/audit_row/tree/src/calculus/integrate.cpp
PRISTINE=tmp/audit_row/integrate_pristine.cpp
[ -f "$PRISTINE" ] || cp "$SRC" "$PRISTINE"

run_variant() {
  local tag="$1"; shift
  local names="$1"
  cp "$PRISTINE" "$SRC"
  python tmp/audit_row/stub_rows.py "$SRC" "$names" >/dev/null 2>&1
  if ! cmake --build tmp/build-audit-lib --target symmath -j8 >"tmp/audit_row/build_$tag.log" 2>&1; then
    echo "$tag BUILD_FAIL"; return 1
  fi
  g++ -std=c++23 -O2 -Iinclude -Itests tmp/audit_row/probe.cpp tmp/build-audit-lib/libsymmath.a -o "tmp/audit_row/probe_$tag.exe" >>"tmp/audit_row/build_$tag.log" 2>&1 || { echo "$tag PROBE_BUILD_FAIL"; return 1; }
  "./tmp/audit_row/probe_$tag.exe" tmp/audit_row/dsl_unique.txt > "tmp/audit_row/out_$tag.txt" 2>/dev/null
  echo "$tag done ($(awk -F'\t' '$2==\"n1\"||$3==\"h1\"' tmp/audit_row/out_$tag.txt | wc -l) fecham)"
}

while read -r tag names; do
  [ -z "$tag" ] && continue
  run_variant "$tag" "$names"
done < tmp/audit_row/variants.tsv

cp "$PRISTINE" "$SRC"
cmake --build tmp/build-audit-lib --target symmath -j8 >tmp/audit_row/build_restore.log 2>&1
echo RESTORED_BASELINE