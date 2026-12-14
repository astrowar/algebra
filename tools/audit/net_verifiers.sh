#!/usr/bin/env bash
# net_verifiers.sh — roda o binário consolidado symmath_net_regression em --emit (todas as famílias
# das tabelas C++ de tests/net/net_corpus.hpp) e julga o JSONL resultante com o verificador
# independente SymPy/mpmath >= 50 dígitos. Chamado pelo ctest (net_external_verify) — ÚNICO gate
# externo da casa. Antes: seis runners JSONL; hoje: UMA tabela canônica, UM caminho de emissão.
# Uso: net_verifiers.sh <exe_symmath_net_regression> <python> <verify_net_cases.py>
set -euo pipefail

EXE="$1"; PY="${2:-python3}"; VERIFY="${3:-tools/audit/verify_net_cases.py}"

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
ALL="$TMP/net_all.jsonl"

"$EXE" --emit "$ALL" > "$TMP/run.log" || {
  echo "RUNNER FALHOU (log abaixo)"; cat "$TMP/run.log"; exit 1; }
grep -E "RESUMO|KNOWN-DEFECT" "$TMP/run.log" || true

echo "== selftest do verificador =="
"$PY" "$VERIFY" --selftest
echo "== julgamento externo de todas as linhas =="
"$PY" "$VERIFY" "$ALL"