#!/usr/bin/env bash
# Regenera (ou verifica) o Apêndice D de docs/API.md a partir dos headers públicos.
#
#   bash tools/regen_api_inventory.sh           imprime o apêndice em stdout
#   bash tools/regen_api_inventory.sh --write   substitui o apêndice no documento
#   bash tools/regen_api_inventory.sh --check   sai != 0 se o apêndice estiver desatualizado
#
# O parse é o mesmo do Apêndice E (tools/api_decls.awk): assinatura multilinha, atributos,
# membros indentados e enumeradores. Antes era grep de linha única ancorado na coluna 0, o que
# deixava fora try_rational/try_symbol_identity/reject e todo enum truncado no '{'.
set -euo pipefail

DOC=${DOC:-docs/API.md}
PARSER=${PARSER:-tools/api_decls.awk}
MARKER='## Apêndice D — Inventário completo de símbolos públicos'

headers=$(ls include/symmath/core/*.hpp include/symmath/linalg/*.hpp include/symmath/numeric/*.hpp include/symmath/algebra/*.hpp include/symmath/engine/*.hpp \
             include/symmath/calculus/*.hpp include/symmath/solver/*.hpp)

symbols() {
  awk -v mode=names -f "$PARSER" $headers | while IFS=$'\t' read -r owner name; do
    [ -z "$name" ] && continue
    if [ "$owner" = "(namespace)" ]; then printf '%s\n' "$name"
    else printf '%s::%s\n' "$owner" "$name"; fi
  done
}

emit() {
  printf '\n---\n\n%s\n\n' "$MARKER"
  printf 'Gerado por `tools/regen_api_inventory.sh` via `tools/api_decls.awk`; não é prosa.\n'
  printf 'Membros aparecem como `Tipo::nome`. Campos de dados e enumeradores não são listados aqui:\n'
  printf 'existem só como ASSINATURA no Apêndice E.\n\n'
  local total=0
  for f in $headers; do
    local mod decls n
    mod=${f#include/symmath/}
    decls=$(awk -v mode=names -f "$PARSER" "$f" | while IFS=$'\t' read -r owner name; do
              [ -z "$name" ] && continue
              if [ "$owner" = "(namespace)" ]; then printf '%s\n' "$name"
              else printf '%s::%s\n' "$owner" "$name"; fi
            done | LC_ALL=C sort -u)
    if [ -z "$decls" ]; then continue; fi
    n=$(printf '%s\n' "$decls" | grep -c .)
    total=$((total + n))
    printf '`%s`\n\n```\n' "$mod"
    printf '%s\n' "$decls" | fold -s -w 92
    printf '```\n\n'
  done
  printf '_Total de símbolos públicos listados: %s._\n' "$total"
}

case "${1:-}" in
  --prose-check)
    # Anteriormente este modo comparava símbolos com a PROSA das seções de referência. Essa política
    # foi abandonada de propósito: o documento atual delega o detalhe por símbolo aos apêndices
    # GERADOS (D: nomes, E: assinaturas reais). O invariante equivalente e mais forte hoje é par:
    #   * todo símbolo declarado tem assinatura no Apêndice E  → gen_api_surface.sh --check
    #   * todo símbolo declarado é exercitado por algum teste   → api_coverage.sh
    # Então o modo apenas reporta quantos símbolos dependem dos apêndices (informação, não falha).
    symbols_list=$(symbols | LC_ALL=C sort -u)
    prose=$(awk '/^## Apêndice/{exit} {print}' "$DOC" | grep -ohE '[A-Za-z_][A-Za-z0-9_]*' | sort -u)
    total=$(printf '%s\n' "$symbols_list" | grep -c . || true)
    cited=$(comm -12 <(printf '%s\n' "$symbols_list") <(printf '%s\n' "$prose") | grep -c . || true)
    echo "símbolos citados na prosa: $cited/$total (restante coberto pelos apêndices gerados)"
    ;;
  --write)
    awk -v marker="$MARKER" 'index($0, marker) {exit} {print}' "$DOC" > /tmp/api_doc_head.md
    { cat /tmp/api_doc_head.md; emit; } > /tmp/api_doc_new.md
    mv /tmp/api_doc_new.md "$DOC"
    echo "apêndice D regravado em $DOC"
    ;;
  --check)
    cache=".cache/api_inventory.sha"
    stamp=$(cat $headers "$0" "$PARSER" | md5sum | cut -d" " -f1)
    if [ -f "$cache" ] && [ "$(cat "$cache")" = "$stamp" ]; then
      echo "apêndice D em dia (hash estável)"
      exit 0
    fi
    current=$(awk -v marker="$MARKER" '
      index($0, marker) {found=1}
      found && ($0 ~ /^---$/ || /^## Apêndice E/) {exit}
      found {print}' "$DOC")
    generated=$(emit | awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}')
    if [ "$(printf '%s' "$current")" = "$(printf '%s' "$generated")" ]; then
      mkdir -p .cache && printf '%s\n' "$stamp" > "$cache"
      echo "apêndice D em dia"
    else
      echo "APÊNDICE D DESATUALIZADO — rode: bash tools/regen_api_inventory.sh --write" >&2
      exit 1
    fi
    ;;
  *) emit ;;
esac
