#!/usr/bin/env bash
# net_verifiers.sh — junta o JSONL emitido pelos 5 runners da rede e o julga com o
# verificador independente SymPy/mpmath >= 50 dígitos. Chamado pelo ctest (net_external_verify).
# Uso: net_verifiers.sh <exe_equivalence> <exe_solve> <exe_calculus> <exe_series> <exe_holdout>
#                       <python> <verify_net_cases.py>
set -euo pipefail

EXE_EQ="$1"; EXE_SOLVE="$2"; EXE_CALC="$3"; EXE_SERIES="$4"; EXE_ALGEBRA="$5"; EXE_HOLDOUT="$6"
PY="${7:-python3}"; VERIFY="${8:-tools/audit/verify_net_cases.py}"

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
ALL="$TMP/net_all.jsonl"
: > "$ALL"

run_area() {
  local exe="$1" name="$2"
  "$exe" --emit "$TMP/$name.jsonl" > "$TMP/$name.log" || {
    echo "RUNNER FALHOU: $name (log abaixo)"; cat "$TMP/$name.log"; exit 1; }
  cat "$TMP/$name.jsonl" >> "$ALL"
  grep -E "RESUMO|KNOWN-DEFECT" "$TMP/$name.log" || true
}

run_area "$EXE_EQ" equivalence
run_area "$EXE_SOLVE" solve
run_area "$EXE_CALC" calculus
run_area "$EXE_SERIES" series
run_area "$EXE_ALGEBRA" algebra
run_area "$EXE_HOLDOUT" holdout

echo "== selftest do verificador =="
"$PY" "$VERIFY" --selftest
echo "== julgamento externo de todas as linhas =="
"$PY" "$VERIFY" "$ALL"