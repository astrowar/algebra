#!/usr/bin/env bash
# fix_e1e2_probe.sh - sonda dos dois defectos do REPL auditados em evidence/repl_exhaustivo/RELATORIO.md
# (E1: solve() recusa SEM causa nomeada; E2: ultima linha sem '\n' final descartada em silencio).
#
# Uso: PATH=<mingw>/bin:$PATH bash evidence/fix_e1e2_probe.sh <caminho-do-smu_adapter.exe>
# imprime um cabecalho com o proprio executavel (banner carrega a rev do git) e depois cada caso
# com seu rotulo. Mesma bateria nos dois lados do fix, para a comparacao RED/GREEN ser justa:
# os arquivos versionados evidence/fix_e1e2_red.txt e evidence/fix_e1e2_green.txt saem daqui.
set -uo pipefail

EXE=${1:?uso: fix_e1e2_probe.sh <smu_adapter.exe>}

run_case() { # $1 = rotulo; stdin vem do printf seguinte
  local label=$1
  printf '\n===== %s =====\n' "$label"
}

printf 'executavel : %s\n' "$EXE"
printf 'data/hora  : %s\n' "$(date -Iseconds 2>/dev/null || date)"

# ---- E1: solve() sem relacao / aridade extra ---------------------------------------------
run_case "E1-a solve(x,y)            [sem relacao nenhuma]"
printf 'solve(x,y)\n' | "$EXE" 2>&1

run_case "E1-b solve(1,x)            [numero, sem relacao]"
printf 'solve(1,x)\n' | "$EXE" 2>&1

run_case "E1-c solve(x==y,x,y)       [argc 3 na forma CMD]"
printf 'solve(x==y,x,y)\n' | "$EXE" 2>&1

run_case "E1-d solve(y+1==0,y,z)     [argc 3 com equacao valida]"
printf 'solve(y+1==0,y,z)\n' | "$EXE" 2>&1

run_case "E1-e eval(solve(x,y))      [paridade forma-expressao]"
printf 'eval(solve(x,y))\n' | "$EXE" 2>&1

run_case "E1-controle solve(x==1,x)  [PRECISA continuar OK]"
printf 'solve(x==1,x)\n' | "$EXE" 2>&1

run_case "E1-controle solve(x==y,x)  [multi-simbolo NAO eh o bloqueio]"
printf 'solve(x==y,x)\n' | "$EXE" 2>&1

run_case "E1-controle solve([x*y==1,x+y==3],[x,y])  [causa alheia intacta]"
printf 'solve([x*y==1,x+y==3],[x,y])\n' | "$EXE" 2>&1

run_case "E1-controle solve(x^2-4>0,x)             [face de desigualdades intacta]"
printf 'solve(x^2-4>0,x)\n' | "$EXE" 2>&1

# ---- E2: ultima linha sem terminador -----------------------------------------------------
run_case "E2-a printf '2+'           [SEM newline final: RED era silencio]"
printf '2+' | "$EXE" 2>&1

run_case "E2-b printf '2+\\n'         [COM newline: referencia nomeada]"
printf '2+\n' | "$EXE" 2>&1

run_case "E2-c printf '1+1\\n2+\\n3*3' [sessão multi-linha; ultima sem NL]"
printf '1+1\n2+\n3*3' | "$EXE" 2>&1

run_case "E2-d printf ''             [stdin vazio: 'nada foi avaliado' precisa sobreviver]"
printf '' | "$EXE" 2>&1

run_case "E2-e corpus 145            [descarte nomeado de linha oversized: face legada]"
if [ -f ui/tests/repl_corpus/145_borda_linha_acima_tamanho.in.txt ]; then
  "$EXE" < ui/tests/repl_corpus/145_borda_linha_acima_tamanho.in.txt 2>&1 | cut -c1-96
else
  printf '(arquivo de corpus ausente neste checkout)\n'
fi
