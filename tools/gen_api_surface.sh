#!/usr/bin/env bash
# Gera o Apêndice E: ASSINATURAS REAIS extraídas dos headers públicos.
#
# Por que existir: a superfície da API mudou várias vezes (Integer, trap, format_into, limites de
# identificador) e a prosa ficou atrás. Nomes eu já gero no Apêndice D; assinaturas são o que causa
# drift de verdade — quem lê precisa do tipo exato, e digitar isso à mão envelhece. Este apêndice é
# DERIVADO: se o header muda, o documento fica visivelmente desatualizado no cheque --check.
#
#   bash tools/gen_api_surface.sh              imprime no stdout
#   bash tools/gen_api_surface.sh --write      grava o apêndice em docs/API.md
#   bash tools/gen_api_surface.sh --check      sai != 0 se o apêndice estiver defasado
set -euo pipefail

DOC=${DOC:-docs/API.md}
MARKER='## Apêndice E — Assinaturas reais extraídas dos headers'

headers=$(ls include/symmath/core/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)

emit() {
  printf '\n---\n\n%s\n\n' "$MARKER"
  printf 'Gerado por `tools/gen_api_surface.sh`: estas linhas saíram dos headers, não da memória.\n'
  printf 'Comentários foram removidos; tipos e aridades são os reais.\n\n'
  for f in $headers; do
    printf '### `%s`\n\n```cpp\n' "${f#include/symmath/}"
    # Linhas de declaração: iniciam após espaços, terminam em ';' ou '{', ignorando comentários.
    sed -e 's://.*::' "$f" \
      | { grep -E '^[A-Za-z_].*(\(.*\)|= *[0-9]+|enum class|struct |class ).*[;{]' || true; } \
      | { grep -vE '^(namespace|\}|#)' || true; } \
      | sed -e 's/[[:space:]]*$//' \
      | awk 'NF'
    printf '```\n\n'
  done
}

case "${1:-}" in
  --write)
    head_part=$(awk -v marker="$MARKER" 'index($0, marker) {exit} {print}' "$DOC")
    if [ -z "$head_part" ]; then
      head_part=$(cat "$DOC")
    fi
    { printf '%s\n' "$head_part"; emit; } > /tmp/api_surface_new.md
    mv /tmp/api_surface_new.md "$DOC"
    echo "apêndice E gravado em $DOC"
    ;;
  --check)
    current=$(awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}' "$DOC")
    generated=$(emit | awk -v marker="$MARKER" 'index($0, marker){found=1} found{print}')
    if [ "$(printf '%s' "$current")" = "$(printf '%s' "$generated")" ]; then
      echo "apêndice E em dia"
    else
      echo "APÊNDICE E DESATUALIZADO — rode: bash tools/gen_api_surface.sh --write" >&2
      exit 1
    fi
    ;;
  *) emit ;;
esac