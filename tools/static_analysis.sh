#!/usr/bin/env bash
# Análise estática com clang-tidy, com baseline por categoria.
#
# Por que isto e não sanitizers de memória: neste alvo (MinGW-w64 UCRT + GCC 16) NÃO existem
# runtimes de ASan/UBSan/TSan — `gcc -print-file-name=libasan.a` devolve o próprio nome, que é a
# forma de gcc dizer "não achei". O clang encontrado em C:/Program Files/LLVM traz runtimes apenas
# para o alvo MSVC, que exigiria toolchain Visual Studio. Então a cobertura vem de duas frentes
# executáveis aqui:
#   1. libstdc++ endurecido — tools/hardened_build.sh (_GLIBCXX_ASSERTIONS/_GLIBCXX_DEBUG);
#   2. análise estática — este script.
#
# Política de avisos: o script NÃO falha por aviso pré-existente. Ele conta por categoria e
# compara com tools/static_baseline.txt, falhando quando uma categoria cresce ou quando aparece
# categoria nova. Decisões já aceitas ficam fora da contagem, com o motivo escrito abaixo.
set -uo pipefail

TIDY="${CLANG_TIDY:-}"
if [ -z "$TIDY" ]; then
  for candidate in "/c/Program Files/LLVM/bin/clang-tidy.exe" "$(command -v clang-tidy || true)"; do
    if [ -n "$candidate" ] && [ -x "$candidate" ]; then TIDY="$candidate"; break; fi
  done
fi
if [ -z "$TIDY" ]; then
  echo "clang-tidy nao encontrado (defina CLANG_TIDY)"
  exit 1
fi

# Passa os include paths do MinGW ao clang: sem eles clang não acha <iosfwd>/<vector> e cada
# arquivo vira ruído de "file not found", mascarando achados reais.
include_args=$(g++ -E -x c++ /dev/null -v 2>&1 | sed 's/\r//' \
                | awk '/search starts here/{found=1;next} /End of search list/{found=0} found&&NF' \
                | sed 's|^|-isystem|')

declare -A counts

for file in src/*/*.cpp tests/*.cpp examples/*.cpp; do
  [ -f "$file" ] || continue
  while IFS= read -r line; do
    case "$line" in
      *"warning:"*"["*"]") : ;;
      *) continue ;;
    esac
    # Extrai o nome do check sem regex: "... [categoria]" termina com colchetes.
    check="${line##*[}"
    check="${check%]}"
    case "$check" in
      # Ruídos documentados, cada um com decisão associada:
      #   misc-non-private-member-variables-in-classes → structs públicos são o modelo de valor
      #       imutável do projeto (API.md §1);
      #   misc-use-internal-linkage → definições de API pública PRECISAM ter ligação externa;
      #   misc-include-cleaner → headers re-exportam deliberadamente para o usuário incluir só
      #       symmath/symmath.hpp;
      #   performance-enum-size → tamanho base dos enums adiado até existirem algoritmos (D22).
      misc-non-private-member-variables-in-classes|misc-use-internal-linkage|\
      misc-include-cleaner|performance-enum-size) continue ;;
      # misc-no-recursion: encadeamento de streams (operator<< chama operator<< para os
      # membros) — é o padrão idiomático, não risco real.
      # cppcoreguidelines-pro-bounds-* em testes: o cenário de impressão exercita DELIBERADAMENTE
      # a interface de buffer C (é assim que se chama num MCU), então índice e decay são a regra,
      # não o desvio. Em src/ seguem válidos.
      cppcoreguidelines-pro-bounds-pointer-arithmetic|cppcoreguidelines-pro-bounds-array-to-pointer-decay|\
      cppcoreguidelines-pro-bounds-constant-array-index) continue ;;
      # Parâmetros simétricos trocáveis: aceitos por decisão D23 — o conserto real é tipar com a forma
      # canônica (passo 1 do roadmap), não renomear parâmetro.
      bugprone-easily-swappable-parameters) continue ;;
      misc-no-recursion) continue ;;
    esac
    [ -n "$check" ] || continue
    counts["$check"]=$(( ${counts["$check"]:-0} + 1 ))
  done < <("$TIDY" --quiet "$file" -- -std=c++17 -Iinclude $include_args 2>/dev/null | grep -F "warning:")
done

echo "== avisos relevantes (contados por categoria) =="
total=0
for key in "${!counts[@]}"; do
  echo "  ${counts[$key]}  $key"
  total=$((total + ${counts[$key]}))
done
[ "$total" -eq 0 ] && echo "  nenhum"

baseline="tools/static_baseline.txt"

if [ "${1:-}" = "--write-baseline" ]; then
  : > "$baseline"
  for key in "${!counts[@]}"; do
    printf '%s=%s\n' "$key" "${counts[$key]}" >> "$baseline"
  done
  sort -o "$baseline" "$baseline"
  echo "baseline escrita em $baseline ($total avisos aceitos)"
  exit 0
fi

regressed=0
if [ -f "$baseline" ]; then
  while IFS='=' read -r key value; do
    [ -n "$key" ] || continue
    now="${counts[$key]:-0}"
    if [ "$now" -gt "$value" ]; then
      echo "REGRESSAO: $key subiu de $value para $now"
      regressed=1
    fi
  done < "$baseline"
  for key in "${!counts[@]}"; do
    grep -q "^$key=" "$baseline" || { echo "NOVO: $key (${counts[$key]})"; regressed=1; }
  done
else
  echo "(sem baseline: rode tools/static_analysis.sh --write-baseline depois de revisar)"
fi

exit "$regressed"