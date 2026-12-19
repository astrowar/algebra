#!/usr/bin/env bash
set -u
cd /c/dev/algebra
SRC=evidence/audit_row/tree/src/calculus/integrate.cpp
run_variant() {
  local tag="$1"; local names="$2"
  cp evidence/audit_row/integrate_pristine.cpp "$SRC"
  python evidence/audit_row/stub_rows.py "$SRC" "$names" >/dev/null
  touch "$SRC"; sleep 1.1
  cmake --build evidence/build-audit-lib --target symmath -j8 >"evidence/audit_row/build_${tag}2.log" 2>&1 || { echo "$tag BUILD_FAIL"; return; }
  grep -q 'integrate.cpp.obj' "evidence/audit_row/build_${tag}2.log" || echo "$tag NAO_RECOMPILOU"
  g++ -std=c++23 -O2 -Iinclude -Itests evidence/audit_row/probe.cpp evidence/build-audit-lib/libsymmath.a -o "evidence/audit_row/probe_${tag}.exe" >>"evidence/audit_row/build_${tag}2.log" 2>&1
  "./evidence/audit_row/probe_${tag}.exe" evidence/audit_row/corpus_full.txt > "evidence/audit_row/out_${tag}.txt" 2>/dev/null
  echo "$tag ok"
}
while read -r tag names; do [ -z "$tag" ] && continue; run_variant "$tag" "$names"; done <<VARS
atan_all row_atan
atan_num row_atan_numeric
atan_sym row_atan_symbolic
atan_rad row_atan_radical
atan_logdiff row_log_difference
atan_gen row_atan_general
atan_declsq row_atan_declared_square
erf row_erf_gauss
circle row_sqrt_circle
fnparlin row_fn_param_linear
logratio row_log_ratio
sech row_sech_squared
basea row_pow_base_a
powparam row_pow_parametric,row_pow_param_affine
affpr row_affine_power_reduce
sqrtrecip row_sqrt_reciprocal_linear
recipsplit row_reciprocal_split
paramquad row_param_quadratic
expcomb row_exponent_combine
pair row_derivative_pair
ident row_identity_candidate
powred row_power_reduction
parts row_parts
composite row_composite
rational row_rational
sqrtquad row_sqrt_quadratic
VARS
cp evidence/audit_row/integrate_pristine.cpp "$SRC"; touch "$SRC"; sleep 1.1
cmake --build evidence/build-audit-lib --target symmath -j8 >evidence/audit_row/build_restore2.log 2>&1
g++ -std=c++23 -O2 -Iinclude -Itests evidence/audit_row/probe.cpp evidence/build-audit-lib/libsymmath.a -o evidence/audit_row/probe_base.exe
./evidence/audit_row/probe_base.exe evidence/audit_row/corpus_full.txt > evidence/audit_row/out_base.txt 2>/dev/null
echo BASE_RESTORED
