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
#                                                OU se algum símbolo do Apêndice D não tiver
#                                                assinatura aqui (checagem de completude D → E)
#
# O parse em si mora em tools/api_decls.awk (comentários, strings, assinatura multilinha, atributos
# como [[noreturn]], membros indentados e enumeradores). Antes era um grep de linha única e três
# headers saíam vazios do apêndice sem que nenhum cheque reclamasse.
set -euo pipefail

DOC=${DOC:-docs/API.md}
PARSER=${PARSER:-tools/api_decls.awk}
MARKER='## Apêndice E — Assinaturas reais extraídas dos headers'
DMARKER='## Apêndice D — Inventário completo de símbolos públicos'

headers=$(ls include/symmath/core/*.hpp include/symmath/linalg/*.hpp include/symmath/numeric/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)

# Renderiza o TSV do parser como texto de apêndice: uma seção por header, agrupada por tipo dono.
render() {
  awk -F'\t' -v file="$1" '
    BEGIN { cur_owner = "" }
    {
      kind = $1; owner = $2; rec = $3
      gsub(/\001/, "\n", rec)
      n = split(rec, lines, "\n")
      if (kind == "MEMBRO") {
        if (owner != cur_owner) { printf "\n// --- %s ---\n", owner; cur_owner = owner }
      } else {
        cur_owner = ""
      }
      for (i = 1; i <= n; i++) {
        line = lines[i]
        if (line == "") continue
        if (kind == "MEMBRO" || i > 1) line = "  " line
        print line
      }
    }
  '
}

emit() {
  printf '\n---\n\n%s\n\n' "$MARKER"
  printf 'Gerado por `tools/gen_api_surface.sh` via `tools/api_decls.awk`: estas linhas saíram dos\n'
  printf 'headers, não da memória. Comentários foram removidos; tipos, aridades e ENUMERADORES são os\n'
  printf 'reais. Membros aparecem sob o comentário do tipo dono; nada privado é listado.\n\n'
  for f in $headers; do
    printf '### `%s`\n\n```cpp\n' "${f#include/symmath/}"
    awk -v mode=full -f "$PARSER" "$f" | render "${f#include/symmath/}"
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
    status=0
    if [ "$(printf '%s' "$current")" = "$(printf '%s' "$generated")" ]; then
      echo "apêndice E em dia"
    else
      echo "APÊNDICE E DESATUALIZADO — rode: bash tools/gen_api_surface.sh --write" >&2
      status=1
    fi

    # Completude D → E: o §1 promete que todo símbolo tem assinatura gerada. Sem esta checagem um
    # símbolo pode sumir de E (ou nunca ter entrado, como aconteceu com reject/try_* em D e E) e o
    # documento continua mentindo em silêncio. Compara os nomes do D CURRENT NO DOCUTO com o E
    # GERADO, então pega edição manual das duas metades.
    doc_d=$(awk -v d="$DMARKER" -v e="$MARKER" '
      index($0, d) {ind=1} ind && index($0, e) {exit} ind {print}' "$DOC" \
            | awk '/^```/{inb=!inb; next} inb{print}' \
            | tr ' \t' '\n\n' | grep -E '^[a-z_][a-z0-9_]*$' | sort -u || true)
    gen_e=$(emit | tr -c 'A-Za-z0-9_' '\n' | sort -u || true)
    missing=$(comm -23 <(printf '%s\n' "$doc_d") <(printf '%s\n' "$gen_e") | grep . || true)
    total=$(printf '%s\n' "$doc_d" | grep -c . || true)
    if [ -z "$missing" ]; then
      echo "completude D→E: $total/$total símbolos com assinatura"
    else
      count=$(printf '%s\n' "$missing" | grep -c . || true)
      echo "SEM ASSINATURA ($count de $total): $(printf '%s' "$missing" | tr '\n' ' ')" >&2
      status=1
    fi
    exit $status
    ;;
  *) emit ;;
esac
