#!/usr/bin/env bash
# check_internal_strings.sh — guard da POLÍTICA DE STRINGS (docs/politica_strings.md).
#
# Regra (catraca): arquivos classificados [INTERNO→ID]/[DONO]/[RESOLVIDO-POR-R5] no audit
# evidence/string_audit.md NÃO podem AUMENTAR ocorrências LÍQUIDAS de std::string (brutos menos
# std::string_view — views são o tipo-leve de borda aceito) além do baseline registrado em
# tools/internal_strings_baseline.txt. Arquivos migrados ficam pinados em 0: qualquer std::string
# REAL novo neles falha. Subir baseline exige decisão registrada do dono.
# Texto fora do ponto DONO (src/internal/atom_intern.hpp + interner em poly_canon) e das
# bordas declaradas (format/parse/diagnóstico) viola a política — motivo declarado do dono:
# o backing textual tem de poder virar char[N] para alvo embarcado sem tocar consumidores.
#
# Uso: tools/check_internal_strings.sh   (exit 0 = política respeitada; 1 = regressão)
set -euo pipefail
cd "$(dirname "$0")/.."

MANIFEST=tools/internal_strings_baseline.txt
fail=0

if [[ ! -f $MANIFEST ]]; then
  echo "ERRO: manifest ausente: $MANIFEST" >&2
  exit 1
fi

while IFS=' ' read -r file baseline; do
  [[ -z $file || $file == \#* ]] && continue
  if [[ ! -f $file ]]; then
    echo "POLÍTICA: $file sumiu do tree — atualize o manifest (migração concluída?)" >&2
    fail=1
    continue
  fi
  raw=$(grep -c 'std::string' "$file" || true)
  views=$(grep -c 'std::string_view' "$file" || true)
  current=$(( raw - views ))
  if (( current > baseline )); then
    echo "VIOLAÇÃO [politica_strings]: $file tem $current ocorrências std::string (baseline: $baseline)." >&2
    echo "  Internos não constroem texto: transporte AtomId/literais estáticos (docs/politica_strings.md)." >&2
    fail=1
  fi
done < "$MANIFEST"

if (( fail )); then
  echo "" >&2
  echo "Veja a classificação sítio-a-sítio em evidence/string_audit.md e a arbitragem em docs/politica_strings.md." >&2
  exit 1
fi
echo "OK: política de strings respeitada ($(wc -l < "$MANIFEST") arquivos-interno sob catraca)."