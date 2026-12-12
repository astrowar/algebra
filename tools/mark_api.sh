#!/usr/bin/env bash
# Marca (ou confere) a SUPERFÍCIE PÚBLICA nos headers: toda declaração pública consumida pelo
# usuário leva SYMMATH_API antes da assinatura.
#
#   bash tools/mark_api.sh            mostra o que está marcado e o que falta
#   bash tools/mark_api.sh --apply    insere a marca nas declarações desmarcadas
#   bash tools/mark_api.sh --check    sai != 0 se houver declaração pública sem marca
#
# Por que no código e não só na prosa: docs/API.md é DERIVADO, então uma marca que vive ali não é
# rastreável por ferramenta externa alguma. Com o marcador no header, qualquer grep/doxygen/linter de
# release enxerga a superfície sem passar pelas duas ferramentas do repo. A marca também carrega
# intenção: SYMMATH_STUB separa "chamável hoje, motor devolve a entrada" de resultado real.
#
# Quem diz o que é declaração é tools/api_decls.awk — o mesmo parser dos Apêndices D/E, agora com a
# linha inicial do registro, para a inserção cair no sítio certo mesmo em assinatura multilinha.
set -euo pipefail

PARSER=${PARSER:-tools/api_decls.awk}
API_HEADER='symmath/core/api.hpp'

headers=$(ls include/symmath/core/*.hpp include/symmath/linalg/*.hpp include/symmath/numeric/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)

report() {
  local total api stub bare
  # Só chamada conta como superfície: tipo/enum não são função consumida.
  total=$(awk -v mode=full -f "$PARSER" $headers \
            | awk -F'\t' '$1 != "TIPO" && $3 ~ /\(/' | wc -l)
  api=$(awk -v mode=full -f "$PARSER" $headers \
          | awk -F'\t' '$5 == "API"' | wc -l)
  stub=$(awk -v mode=full -f "$PARSER" $headers \
          | awk -F'\t' '$5 == "STUB"' | wc -l)
  bare=$((total - api - stub))
  printf 'superfície pública: %s declarações marcadas (SYMMATH_API=%s, SYMMATH_STUB=%s), %s sem marca\n' \
         "$total" "$api" "$stub" "$bare"
  if [ "$bare" -gt 0 ]; then
    echo "SEM MARCA:" >&2
    awk -v mode=full -f "$PARSER" $headers \
      | awk -F'\t' '$1 != "TIPO" && $3 ~ /\(/ && $5 == "" {print}' \
      | while IFS=$'\t' read -r _kind owner rec line _mark; do
          text=$(printf '%s' "$rec" | tr '\001' ' ')
          printf '  %s:%s  %s\n' "$owner" "$line" "$text" >&2
        done
  fi
  return $((bare > 0))
}

# Grava por cópia sobre o arquivo original: em Windows/git-bash o mv pode falhar com
# "Device or resource busy", e repetir é idempotente.
write_back() {
  local src=$1 dst=$2 try=1
  while [ "$try" -le 5 ]; do
    if cp "$src" "$dst" 2>/dev/null; then rm -f "$src"; return 0; fi
    sleep 0.2
    try=$((try + 1))
  done
  echo "falha ao gravar $dst" >&2
  return 1
}

apply() {
  # Reexecuta por arquivo: simples e barato (~460 declarações), e evita deduzir caminho a partir
  # de uma lista global.
  local f hits n=0
  for f in $headers; do
    # O include vem PRIMEIRO: inseri-lo depois deslocaria todas as linhas e a marca cairia na
    # linha seguinte da declaração (foi exatamente esse bug na primeira execução). Vale para qualquer
    # forma de include: header que só usa <...> também precisa da marca definida.
    if ! grep -q "core/api.hpp" "$f"; then
      awk -v inc="#include \"${API_HEADER}\"" '
        { print }
        # Uma única inserção: antes do primeiro include (qualquer forma) ou, sem include,
        # logo depois de #pragma once.
        !inserted && (($0 ~ /^#include/) || ($0 ~ /^#pragma once/)) { print inc; inserted = 1 }
        ' "$f" > "$f.tmp" && write_back "$f.tmp" "$f"
    fi
    hits=$(awk -v mode=full -f "$PARSER" "$f" \
             | awk -F'\t' '$1 != "TIPO" && $3 ~ /\(/ && $5 == "" {print $4}')
    [ -z "$hits" ] && continue
    # Insere a marca na coluna do primeiro caractere visível da linha declarada.
    list=$(printf '%s\n' "$hits" | paste -sd, -)
    awk -v need_list="$list" '
      BEGIN { split(need_list, want, ",") ; for (i in want) if (want[i] != "") need[want[i]] = 1 }
      {
        line = $0
        if ((NR in need) && line !~ /SYMMATH_API|SYMMATH_STUB/) {
          match(line, /[A-Za-z\[]/)
          if (RSTART > 0) {
            line = substr(line, 1, RSTART - 1) "SYMMATH_API " substr(line, RSTART)
          } else {
            line = "SYMMATH_API " line
          }
        }
        print line
      }' "$f" > "$f.tmp" && write_back "$f.tmp" "$f"
    n=$((n + $(printf '%s\n' "$hits" | grep -c .)))
  done
  echo "marca SYMMATH_API aplicada em $n declarações"
}

case "${1:-}" in
  --apply) apply ;;
  --check) report ;;
  "") report || true ;;
  *) echo "uso: mark_api.sh [--apply|--check]" >&2; exit 2 ;;
esac
