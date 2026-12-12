#!/usr/bin/env bash
# Regenera (ou verifica) o Apêndice D de docs/API.md a partir dos headers públicos.
#
#   bash tools/regen_api_inventory.sh           imprime o apêndice em stdout
#   bash tools/regen_api_inventory.sh --write   substitui o apêndice no documento
#   bash tools/regen_api_inventory.sh --check   sai != 0 se o apêndice estiver desatualizado
set -euo pipefail

DOC=${DOC:-docs/API.md}
MARKER='## Apêndice D — Inventário completo de símbolos públicos'

headers=$(ls include/symmath/core/*.hpp include/symmath/algebra/*.hpp include/symmath/engine/*.hpp include/symmath/calculus/*.hpp include/symmath/solver/*.hpp)

emit() {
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
  --gaps)
    # Reporta símbolos declarados que não aparecem em NENHUMA seção de referência (§4–§6): o cheque
    # doc↔código que pega declarações órfãs de prosa.
    #
    # Extração única nos dois lados: antes o awk sobre a prosa rodava DENTRO do laço, isto é,
    # uma invocação por símbolo (248 processos) — era o motivo dos ~8 s.
    symbols=$(cat $headers \
              | grep -ohE '^[A-Za-z_][A-Za-z0-9_:<>,&* ]*[a-z_][a-z0-9_]*\(' \
              | grep -ohE '[a-z_][a-z0-9_]*\($' | tr -d '(' | sort -u)
    prose=$(awk '/^## 4\. Referência/,/^## Apêndice A/' docs/API.md \
            | grep -ohE '[A-Za-z_][A-Za-z0-9_]*' | sort -u)
    missing_words=$(comm -23 <(printf '%s\n' "$symbols") <(printf '%s\n' "$prose"))
    count=$(printf '%s' "$missing_words" | grep -c . || true)

    if [ "$count" -eq 0 ]; then
      echo "todos os símbolos têm seção de referência"
    else
      echo "--- $missing símbolo(s) sem prosa ---"
      exit 1
    fi
    ;;
  --write)
    awk -v marker="$MARKER" 'index($0, marker) {exit} {print}' "$DOC" > /tmp/api_doc_head.md
    { cat /tmp/api_doc_head.md; emit; } > /tmp/api_doc_new.md
    mv /tmp/api_doc_new.md "$DOC"
    echo "apêndice D regravado em $DOC"
    ;;
  --check)
    # Caminho rápido: se nem os headers nem este script mudaram desde a última verificação,
    # o apêndice continua válido sem regerar nada (emit() custa ~4 s por spawnar processos).
    cache=".cache/api_inventory.sha"
    stamp=$(cat $headers "$0" | md5sum | cut -d" " -f1)
    if [ -f "$cache" ] && [ "$(cat "$cache")" = "$stamp" ]; then
      echo "apêndice D em dia (hash estável)"
      exit 0
    fi

    # Comparação completa quando algo mudou.
    current=$(awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}' "$DOC")
    generated=$(emit | awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}')
    if [ "$(printf '%s' "$current")" = "$(printf '%s' "$generated")" ]; then
      mkdir -p .cache && printf '%s
' "$stamp" > "$cache"
      echo "apêndice D em dia"
    else
      echo "APÊNDICE D DESATUALIZADO — rode: bash tools/regen_api_inventory.sh --write" >&2
      exit 1
    fi
    ;;
  *) emit ;;
esac
