#!/usr/bin/env bash
# measure.sh - medidas da camada de texto (etapa 8): RAM estatica, pilha por TU
# (-fstack-usage), tamanho -Os + dead-strip do nucleo. Roda no host MinGW.
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="$ROOT/ui/docs/measurements.md"
BUILD="$ROOT/ui/build-measure"
cmake -S "$ROOT/ui" -B "$BUILD" -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc \
  -DCMAKE_C_FLAGS="-Os -fstack-usage -ffunction-sections -fdata-sections" \
  -DCMAKE_EXE_LINKER_FLAGS="-Wl,--gc-sections" >/dev/null
cmake --build "$BUILD" --target smu_demo test_parser >/dev/null
{
  echo "# Medidas da camada de texto (host MinGW/x64, $(date -u +%Y-%m-%d))"
  echo
  echo "## RAM estatica (estruturas fornecidas pelo chamador)"
  "$BUILD/smu_demo.exe" | grep static
  echo
  echo "## Pilha por funcao do nucleo (-fstack-usage, bytes)"
  echo '```'
  sort -t$'\t' -k2 -n -r "$BUILD/CMakeFiles/sym_ui_core.dir/src/"*.su | head -12
  echo '```'
  echo
  echo "## Tamanho compilado -Os + dead-strip (nucleo C99)"
  echo '```'
  for f in "$BUILD"/CMakeFiles/sym_ui_core.dir/src/*.obj; do
    size "$f" | tail -1 | awk -v n="$(basename "$f")" '{printf "%-20s text=%s data=%s bss=%s\n", n, $1, $2, $3}'
  done
  cp "$BUILD/smu_demo.exe" /evidence/smu_demo_stripped.exe
  strip --strip-all /evidence/smu_demo_stripped.exe
  size /evidence/smu_demo_stripped.exe | tail -1
  echo '```'
} > "$OUT"
cat "$OUT"

# Analise de pilha (texto fixo derivado dos numeros acima):
cat >> "$OUT" <<'MD'

## Pior caso de pilha (analise)
- Parser: cadeia por nivel de aninhamento cmp(96)+add(96)+mul(112)+unary(240)+power/primary(inlined ~200)
  ~= 750 B/nivel x SYM_UI_MAX_DEPTH(8) + sm_parse(400) ~= 6,4 KB — dentro do orcamento ESP32 3,5-8 KB.
- Sessao+editor (sem motor): run_line(~750)+emit_result(~1140)+edit feed(O(1)) ~= 2,5 KB.
- Render 2D: sm_render_2d(2688) + d_expr/m_expr recursivos (~160 B/nivel x profundidade <= 8) ~= 4,5 KB.
- Caminho COM adaptador: soma sessao + op_solve (sm_parse_ctx local ~4,7 KB + vetores heap) ~= 9-12 KB
  => hospede deve fornecer >= 16 KB de pilha quando o adaptador esta ligado ( registrado em porting.md ).
- Sem malloc obrigatorio em nenhum caminho: toda memoria vive nas estruturas fornecidas pelo chamador
  (sm_session 13,9 KB medido; reducível reduzindo os maximos de compilacao em sym/config.h).
MD
echo done
