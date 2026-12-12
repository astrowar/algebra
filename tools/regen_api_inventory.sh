#!/usr/bin/env bash
# Regenera (ou verifica) o Apêndice D de docs/API.md a partir dos headers públicos.
#
#   bash tools/regen_api_inventory.sh           imprime o apêndice em stdout
#   bash tools/regen_api_inventory.sh --write   substitui o apêndice no documento
#   bash tools/regen_api_inventory.sh --check   sai != 0 se o apêndice estiver desatualizado
set -euo pipefail

DOC=${DOC:-docs/API.md}
MARKER='## Apêndice D — Inventário completo de símbolos públicos'

emit() {
  local headers
  headers=$(ls include/symmath/core/*.hpp include/symmath/algebra/*.hpp \
                include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
                include/symmath/solver/*.hpp)
  local total
  total=$(cat $headers | grep -oE '^[A-Za-z_][A-Za-z0-9_:<>,&* ]*[a-z_][a-z0-9_]*\(' \
          | grep -oE '[a-z_][a-z0-9_]*\($' | tr -d '(' | sort -u | wc -l || true)

  printf '\n---\n\n%s\n\n' "$MARKER"
  printf 'Gerado por `tools/regen_api_inventory.sh`; não é prosa. Se o código mudar, regere.\n\n'
  for f in $headers; do
    local mod decls
    mod=${f#include/symmath/}
    decls=$(grep -oE '^[A-Za-z_][A-Za-z0-9_:<>,&* ]*[a-z_][a-z0-9_]*\(' "$f" \
            | grep -oE '[a-z_][a-z0-9_]*\($' | tr -d '(' | sort -u | paste -sd' ' - || true)
    if [ -z "$decls" ]; then continue; fi
    printf '`%s`\n\n```\n' "$mod"
    printf '%s\n' "$decls" | fold -s -w 92
    printf '```\n\n'
  done
  printf '_Total de funções livres listadas: %s._\n' "$total"
}

case "${1:-}" in
  --write)
    awk -v marker="$MARKER" 'index($0, marker) {exit} {print}' "$DOC" > /tmp/api_doc_head.md
    { cat /tmp/api_doc_head.md; emit; } > /tmp/api_doc_new.md
    mv /tmp/api_doc_new.md "$DOC"
    echo "apêndice D regravado em $DOC"
    ;;
  --check)
    # Compara a região do apêndice com o que emit() produz, usando o mesmo marcador.
    current=$(awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}' "$DOC")
    generated=$(emit | awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}')
    if [ "$(printf '%s' "$current")" = "$(printf '%s' "$generated")" ]; then
      echo "apêndice D em dia"
    else
      echo "APÊNDICE D DESATUALIZADO — rode: bash tools/regen_api_inventory.sh --write" >&2
      exit 1
    fi
    ;;
  *) emit ;;
esac
