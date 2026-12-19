#!/usr/bin/env bash
# regen_expects.sh - regenera os .expect.txt (golden da casa) a partir do binário atual.
#
# FERRAMENTA OFFLINE / DECISÃO HUMANA: o golden só deve ser regravado após análise IA do
# diff (ver INDEX.md e evidence/repl_bug_report.md). Este script existe para automatizar a
# MECÂNICA da regravação, não a decisão. Bug real => corrigir o CÓDIGO (ou reportar);
# expectativa errada => corrigir o expect com justificativa no INDEX.
#
# Uso:  bash ui/tools/regen_expects.sh [dir-build-adapter]
set -u
BUILD="${1:-$(dirname "$0")/../build-adapter}"
# caminhos absolutos ANTES de qualquer cd: o cmd.exe do system() não entende '..'
BUILD="$(cd "$BUILD" && pwd -P)"
CORPUS="$(cd "$(dirname "$0")/../tests/repl_corpus" && pwd -P)"
EXE="$BUILD/smu_adapter.exe"

if [ ! -x "$EXE" ]; then
  echo "binário não encontrado: $EXE" >&2
  exit 2
fi

cd "$BUILD" || exit 2
towin() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -w "$1"; else echo "$1"; fi
}
EXE_W="$(towin "$EXE")"
for in_file in "$CORPUS"/*.in.txt; do
  stem="$(basename "$in_file" .in.txt)"
  ./corpus_runner.exe "$(towin "$in_file")" "$(towin "$CORPUS/$stem.expect.txt")" "$EXE_W" "$stem" --record
done
echo "regen_expects: expects gravados em $CORPUS"