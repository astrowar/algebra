#!/usr/bin/env bash
# Medição de tamanho para alvo embarcado (ESP32: ~1 MiB de flash livre para o firmware).
#
# Por que este script existe e não o size_report.sh: aquele assume ELF/bloaty e soma `.text`. Em COFF
# (MinGW, o que existe nesta máquina) cada função vai para a própria seção `.text$<mangled>`, então
# `size -A` reporta .text = 0 e a comparação mente. Aqui medimos três coisas distintas, porque elas
# respondem perguntas diferentes:
#
#   1. código por objeto da biblioteca — onde procurar quando algo cresceu;
#   2. contribuição REAL no binário vinculado — a soma dos objetos superestima, pois inline/templates
#      repetidos são fundidos (COMDAT) no vínculo; aqui separamos "nosso namespace" do resto;
#   3. tamanho strippado — tabela de símbolo em COFF ocupa mais que o código e NÃO vai para flash.
#
#   bash tools/embedded_size.sh [build-dir]      padrão: build-embed
#
# COMANDO CANÔNICO DE CONFIGURAÇÃO (HY-03 — casa oficial dos quatro flags):
# os números deste script só valem para o PERFIL CONTRATUAL COMPLETO. Configure assim:
#
#   cmake -S . -B build-embed -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=MinSizeRel \
#       -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_ALLOW_EXCEPTIONS=OFF \
#       -DSYMMATH_NO_IO=ON -DSYMMATH_EMBEDDED_FLAGS=ON
#
# OMITIR qualquer um dos quatro flags inflaciona a medição em ~78 KB sem mudança de código:
# configurado o mesmo perfil SEM NO_IO/EMBEDDED_FLAGS, a árvore mede 121.870 B; com os quatro,
# 44.046 B exatos (dupla evidência independente registrada na linha HY-03 de docs/TODO.md e em
# docs/mission_rules.md §'Higiene de medição de bytes'). Antes de reportar bytes: rebuild LIMPO
# (`rm -rf <build-dir>` + configure acima) — builds incrementais obsoletos também inflam.
set -uo pipefail

BUILD=${1:-build-embed}

if [ ! -d "$BUILD" ]; then
  echo "diretorio de build ausente: $BUILD" >&2
  exit 2
fi

objects=$(find "$BUILD" -name '*.o*' -path '*symmath.dir*')
if [ -z "$objects" ]; then
  echo "nenhum objeto da biblioteca em $BUILD" >&2
  exit 2
fi

report="$BUILD/.embedded-size.tsv"
: > "$report"

for object in $objects; do
  code=$(size -A "$object" 2>/dev/null | awk '
    $1 ~ /^\.text/ && $1 !~ /^\.(xdata|pdata)/ {sum += $2} END {print sum + 0}')
  data=$(size -A "$object" 2>/dev/null | awk '
    $1 ~ /^(\.data|\.rdata|\.rodata|\.bss)/ {sum += $2} END {print sum + 0}')
  name=${object#"$BUILD"/CMakeFiles/symmath.dir/}
  printf '%s\t%s\t%s\n' "$code" "$data" "$name" >> "$report"
done

echo "== maiores contribuintes da biblioteca (soma de objetos) =="
sort -rn "$report" | awk -F'\t' 'NR <= 6 {printf "  %7d codigo  %7d dados  %s\n", $1, $2, $3}'
total_code=$(awk -F'\t' '{c += $1} END {print c + 0}' "$report")
total_data=$(awk -F'\t' '{d += $2} END {print d + 0}' "$report")
printf '  TOTAL: %d bytes de codigo, %d de dados (%d objetos)\n' \
       "$total_code" "$total_data" "$(wc -l < "$report" | tr -d ' ')"

echo
echo "== contribuicao real no binario vinculado =="
binary="$BUILD/symmath_api_tour.exe"
if [ -f "$binary" ]; then
  # No binário já vinculado as seções vêm agregadas (.text único): não há como atribuir função a
  # namespace aqui. O que esta seção diz é o total de código e dados que sobreviveram ao gc-sections —
  # e por que a soma dos objetos acima superestima (inline/templates repetidos são fundidos no vínculo).
  size -A "$binary" 2>/dev/null | awk '
    $1 ~ /^\.(text|data|rdata|rodata|bss)$/ {printf "  %8d  %s\n", $2, $1}
    $1 == ".text"  {code = $2}
    END { if (code != "") printf "  codigo vinculado total: %d bytes\n", code }'
else
  echo "  (vincule symmath_api_tour neste diretorio para ver esta secao; o antigo symmath_demo foi fundido nele)"
fi

echo
echo "== binarios (stripped = o que cabe em flash) =="
for artifact in "$BUILD"/embedded_min.stripped.exe "$BUILD"/symmath_api_tour.stripped.exe \
                "$BUILD"/embedded_min.exe "$BUILD"/symmath_api_tour.exe; do
  if [ -f "$artifact" ]; then
    printf '  %8d bytes  %s\n' "$(stat -c %s "$artifact")" "${artifact#"$BUILD"/}"
  fi
done

echo
echo "== orcamento ESP32 (1 MiB = 1048576 bytes) =="
stripped="$BUILD/embedded_min.stripped.exe"
if [ -f "$stripped" ]; then
  size_bytes=$(stat -c %s "$stripped")
  awk -v used="$size_bytes" 'BEGIN {
    printf "  programa minimo consumindo a lib: %d bytes (%.1f%% do flash)\n", used, used * 100 / 1048576
    printf "  sobra: %d bytes\n", 1048576 - used
  }'
else
  awk -v code="$total_code" 'BEGIN {
    printf "  soma de objetos: %d bytes (superestima; gere .stripped para o numero honesto)\n", code
  }'
fi
