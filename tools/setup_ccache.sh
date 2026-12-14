#!/usr/bin/env bash
# Configura o ccache da MÁQUINA para o workflow multi-build-dir deste repositório (uma única vez).
#
# Por quê (tudo medido em 2026-12-14, ver docs/build_performance.md §ccache):
#   * O padrão do ccache inclui o NOME do build-dir na chave de cache (hash_dir=true), então cada
#     build-dir novo erra o cache e recompila os ~113 TUs do zero. Medido: lib-only 37-44 s com o
#     padrão contra ~9 s / 73 hits com hash_dir=false + base_dir.
#   * O valor vai na config GLOBAL do usuário (~/.config/ccache/ccache.conf ou
#     %LOCALAPPDATA%/ccache/ccache.conf no Windows). Efeito colateral disclosed: outros projetos
#     nesta máquina também passam a compartilhar objetos entre build-dirs; para reverter, rode
#     `bash tools/setup_ccache.sh --reverter` (apaga só as duas chaves que este script escreveu).
#   * Segurança do reuso cross-dir aqui: src/ e include/ não usam __FILE__ (verificado por grep),
#     logo nenhum TU tem conteúdo dependente do caminho absoluto do build-dir.
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"

if [[ "${1:-}" == "--reverter" ]]; then
  CONF="${CCACHE_CONFIGPATH:-$HOME/.config/ccache/ccache.conf}"
  if command -v ccache >/dev/null 2>&1; then
    ccache --set-config=base_dir= --set-config=hash_dir=true >/dev/null 2>&1 || true
    echo "chaves base_dir/hash_dir restauradas aos padrões em: $CONF"
  fi
  exit 0
fi

if ! command -v ccache >/dev/null 2>&1; then
  # Instalação winget típica: binário fora do PATH.
  CANDIDATE="$LOCALAPPDATA/Microsoft/WinGet/Packages/"*"/mingw64/bin/ccache.exe"
  for c in $CANDIDATE; do
    [ -x "$c" ] && { export PATH="$(dirname "$c"):$PATH"; break; }
  done
fi
command -v ccache >/dev/null 2>&1 || { echo "ccache não encontrado no PATH nem no winget — abortando (degradação: compile direto)"; exit 1; }

ccache --set-config=base_dir="$REPO" --set-config=hash_dir=false
echo "OK: $(ccache --version | head -1)"
ccache --show-config | grep -E "base_dir|hash_dir"
echo "Use daqui em diante: cmake ... -DSYMMATH_CCACHE=ON && cmake --build <dir> -j\$(nproc)"