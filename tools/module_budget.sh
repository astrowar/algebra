#!/usr/bin/env bash
# Portão de tamanho por módulo: nenhum módulo pode ter MAIS que MAX_SHARE% do código total.
#
# Por que um manifesto (tools/modules.manifest) e não o nome das pastas: as pastas são 8, mas a
# granularidade contratada é ~15 módulos lógicos (core separado em expressão/símbolos/números/
# contexto/formato/integridade etc.). O manifesto também cobra COBERTURA: todo arquivo sob src/ e
# include/ precisa pertencer a exatamente um módulo — módulo órfão é dívida invisível.
#
#   bash tools/module_budget.sh                 # relatório (sempre passa)
#   bash tools/module_budget.sh --check         # aplica o teto contra tools/module_baseline.txt
#   bash tools/module_budget.sh --update        # grava a situação atual como baseline (debt ratchet)
#
# Semântica do --check: violação > max(MAX_SHARE, gravado na baseline) FALHA; módulo que melhorou
# além da baseline pede `--update` (ratchet descendente — a dívida só é apagada, nunca crescida).
set -uo pipefail

MODE=${1:-report}
MAX_SHARE=${MAX_SHARE:-10}          # teto contratual: nenhum módulo acima de 10% do total
ROOT=$(cd "$(dirname "$0")/.." && pwd)
MANIFEST="$ROOT/tools/modules.manifest"
BASELINE="$ROOT/tools/module_baseline.txt"

declare -A share_of
total=0
orphan=0

count_lines() { cat "$@" 2>/dev/null | wc -l | tr -d ' '; }

while IFS= read -r line || [[ -n "$line" ]]; do
  [[ -z "$line" || "$line" == \#* ]] && continue
  name=${line%%|*}
  patterns=${line#*|}
  patterns=${patterns//|/ }
  files=()
  for pattern in $patterns; do
    # shellcheck disable=SC2207
    for file in $(cd "$ROOT" && eval "ls -d $pattern 2>/dev/null"); do
      files+=("$ROOT/$file")
    done
  done
  loc=$(count_lines "${files[@]}")
  total=$((total + loc))
  share_of[$name]=$loc
done < "$MANIFEST"

# Cobertura: arquivo sem dono ou com dois donos é falha de manifestação, não opinião.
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
    printf 'manifestacao inválida: %s tem %d donos (esperado: 1)\n' "$file" "$owners" >&2
    orphan=$((orphan + 1))
  fi
done
if (( orphan > 0 )); then
  printf 'corrija tools/modules.manifest antes de qualquer medição\n' >&2
  exit 2
fi

violations=0
report="$ROOT/tools/module_report.txt"
{
  printf '%-28s %6s %7s %7s\n' modulo linhas pct teto
  for name in "${!share_of[@]}"; do
    loc=${share_of[$name]}
    pct=$(awk -v l="$loc" -v t="$total" 'BEGIN { printf "%.1f", l * 100 / t }')
    flag=""
    (( $(awk -v p="$pct" -v m="$MAX_SHARE" 'BEGIN { print (p > m) ? 1 : 0 }') )) && flag="ESTOURADO"
    printf '%-28s %6d %6s%% %6d%% %s\n' "$name" "$loc" "$pct" "$MAX_SHARE" "$flag"
  done | sort -k3 -rn
  printf '\ntotal: %d linhas em %d modulos\n' "$total" "${#share_of[@]}"
} | tee "$report"

if [[ "$MODE" == "--update" ]]; then
  : > "$BASELINE.tmp"
  for name in "${!share_of[@]}"; do
    loc=${share_of[$name]}
    printf '%s %d
' "$name" "$loc" >> "$BASELINE.tmp"
  done
  sort "$BASELINE.tmp" -o "$BASELINE"
  rm -f "$BASELINE.tmp"
  printf 'baseline gravada em tools/module_baseline.txt\n'
  exit 0
fi
[[ "$MODE" == "--check" ]] || exit 0

# Teto do módulo EM LINHAS: dívida registrada na baseline congela a situação atual
# (ratchet descendente — só apaga, nunca cresce); módulo sem histórico obedece MAX_SHARE%.
frozen=0
violations=0
contract=$(awk -v t="$total" -v m="$MAX_SHARE" 'BEGIN { printf "%d", t * m / 100 }')
for name in "${!share_of[@]}"; do
  loc=${share_of[$name]}
  recorded=$(awk -v n="$name" '$1 == n { print $2 }' "$BASELINE" 2>/dev/null)
  cap=$recorded
  [[ -z "$cap" ]] && cap=$contract
  if (( loc > cap )); then
    pct=$(awk -v l="$loc" -v t="$total" 'BEGIN { printf "%.1f", l * 100 / t }')
    printf 'ORCAMENTO ESTOURADO: %s ocupa %s%% do total (%d linhas > teto %d)\n' "$name" "$pct" "$loc" "$cap" >&2
    violations=$((violations + 1))
  elif (( loc > contract )); then
    printf 'NOTA: %s tem dívida congelada na baseline (%d linhas > teto contratual de %s%%)\n' \
           "$name" "$loc" "$MAX_SHARE"
    frozen=$((frozen + 1))
  fi
done

if (( violations > 0 )); then
  printf 'Use tools/embedded_size.sh para achar o contribuinte e particione o módulo.\n' >&2
  exit 1
fi
printf 'orcamento por modulo ok: sem violacoes novas (%d dividas congeladas)\n' "$frozen"
