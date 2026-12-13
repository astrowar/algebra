#!/usr/bin/env bash
# Portão de tamanho por módulo: cada módulo pode ocupar no máximo MAX_KB KiB de código compilado.
#
# Mudança de política (decisão registrada): o orçamento percentual por módulo e o teto global de
# flash foram REMOVIDOS. A disciplina agora é absoluta e medida no binário real: soma dos objetos
# do módulo (código .text* + dados .data/.rdata/.rodata/.bss) <= 200 KiB por módulo.
#
#   bash tools/module_budget.sh                     # relatório (sempre passa)
#   bash tools/module_budget.sh --check             # aplica o teto de MAX_KB por módulo
#   bash tools/module_budget.sh --check build-embed # usa outro diretório de build
#   MAX_KB=250 bash tools/module_budget.sh --check  # ajusta o teto
#
# Medição: objetos de build-embed (MinSizeRel, sem exceções) — a mesma medição que representa o
# que caberia em flash. Soma de objetos superestima levemente o binário final (COMDAT funde
# repetidos); para um TETO isso é conservador e aceitável. Sem artefato de build, o portão AVISA
# e passa: portão não pode derrubar quem compila só host.
set -uo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
MODE=${1:-report}
BUILD_DIR=${2:-${EMBED_BUILD:-$ROOT/build-embed}}
MAX_KB=${MAX_KB:-200}            # limite contratual POR MÓDULO, em KiB de código compilado
MANIFEST="$ROOT/tools/modules.manifest"
CAP=$((MAX_KB * 1024))

[[ "$MODE" == "--update" ]] && {
  printf 'baseline removida: o orçamento agora é absoluto (%d KiB/módulo), não há debt ratchet\n' "$MAX_KB"
  exit 0
}

declare -A obj_bytes_of
orphan=0

# Soma code+data por objeto, com a mesma lógica de seções de tools/embedded_size.sh.
measure_object() {
  size -A "$1" 2>/dev/null | awk '
    $1 ~ /^\.text/ && $1 !~ /^\.(xdata|pdata)/ {t += $2}
    $1 ~ /^(\.data|\.rdata|\.rodata|\.bss)/   {d += $2}
    END { print t + d }'
}

objects=$(find "$BUILD_DIR" \( -name '*.obj' -o -name '*.o' \) -path '*symmath.dir*' 2>/dev/null)
have_objects=0
if [[ -n "$objects" ]]; then
  have_objects=1
  while IFS= read -r object; do
    rel=${object#*/symmath.dir/}
    rel=${rel%.obj}
    rel=${rel%.o}
    bytes=$(measure_object "$object")
    owners=0
    while IFS= read -r line || [[ -n "$line" ]]; do
      [[ -z "$line" || "$line" == \#* ]] && continue
      name=${line%%|*}
      patterns=${line#*|}
      patterns=${patterns//|/ }
      for pattern in $patterns; do
        # shellcheck disable=SC2053
        if [[ $rel == ${pattern%.cpp}.cpp* || $rel == $pattern || "${rel%.*}" == "${pattern%.*}" ]]; then
          obj_bytes_of[$name]=$(( ${obj_bytes_of[$name]:-0} + bytes ))
          owners=$((owners + 1))
          break
        fi
      done
      (( owners > 1 )) && break
    done < "$MANIFEST"
    if (( owners != 1 )); then
      printf 'manifestacao ambigua: %s tem %d donos\n' "$rel" "$owners" >&2
      orphan=$((orphan + 1))
    fi
  done <<< "$objects"
fi

# Cobertura textual do manifesto (mesma regra de sempre: todo arquivo tem exatamente UM dono).
for file in $(cd "$ROOT" && find src include -name '*.cpp' -o -name '*.hpp' | sort); do
  owners=0
  while IFS= read -r line || [[ -n "$line" ]]; do
    [[ -z "$line" || "$line" == \#* ]] && continue
    patterns=${line#*|}
    patterns=${patterns//|/ }
    for pattern in $patterns; do
      # shellcheck disable=SC2053
      [[ $file == $pattern ]] && owners=$((owners + 1)) && break
    done
  done < "$MANIFEST"
  if (( owners != 1 )); then
    printf 'manifestacao invalida: %s tem %d donos (esperado: 1)\n' "$file" "$owners" >&2
    orphan=$((orphan + 1))
  fi
done
if (( orphan > 0 )); then
  printf 'corrija tools/modules.manifest antes de qualquer medicacao\n' >&2
  exit 2
fi

report="$ROOT/tools/module_report.txt"
{
  printf '%-28s %12s %8s %8s\n' modulo bytes kiB teto_kiB
  for name in "${!obj_bytes_of[@]}"; do
    bytes=${obj_bytes_of[$name]}
    kib=$((bytes / 1024))
    flag=""
    (( bytes > CAP )) && flag="ESTOURADO"
    printf '%-28s %12d %8d %8d %s\n' "$name" "$bytes" "$kib" "$MAX_KB" "$flag"
  done | sort -k2 -rn
  total=0
  for name in "${!obj_bytes_of[@]}"; do total=$((total + ${obj_bytes_of[$name]})); done
  printf '\ntotal compilado: %d bytes (%d KiB) em %d modulos; teto por modulo: %d KiB\n' \
         "$total" "$((total / 1024))" "${#obj_bytes_of[@]}" "$MAX_KB"
} | tee "$report"

[[ "$MODE" == "--check" ]] || exit 0

if (( have_objects == 0 )); then
  printf 'portao de modulo ignorado: nenhum objeto em %s (configure com SYMMATH_EMBEDDED_PROFILE)\n' "$BUILD_DIR"
  exit 0
fi

violations=0
for name in "${!obj_bytes_of[@]}"; do
  bytes=${obj_bytes_of[$name]}
  if (( bytes > CAP )); then
    printf 'ORCAMENTO ESTOURADO: %s ocupa %d KiB compilados (limite %d KiB por modulo)\n' \
           "$name" "$((bytes / 1024))" "$MAX_KB" >&2
    violations=$((violations + 1))
  fi
done
if (( violations > 0 )); then
  printf 'Veja os contribuintes com tools/embedded_size.sh %s e particione o modulo.\n' "$BUILD_DIR" >&2
  exit 1
fi
printf 'orcamento por modulo ok: todos <= %d KiB compilados\n' "$MAX_KB"