#!/usr/bin/env bash
# Experimento LTO (missao DEDICADA) — builds comparativos dedicados no WSL.
# NAO afeta nenhum build do repo (regra §2.10): roda em ~/lto-lab/build-<cfg>.
#
#   bash tools/lto_build.sh base     # perfil embarcado como registrado (sem fsections)
#   bash tools/lto_build.sh gcf      # CONTROLE correto: + -ffunction-sections/-fdata-sections
#   bash tools/lto_build.sh lto      # como build-wsl-lto registrado (+ -flto comp&link)
#   bash tools/lto_build.sh ltogcf   # controle correto + -flto (variante completa LTO)
#   bash tools/lto_build.sh su-base|su-lto  # idem base/lto + -fstack-usage (Ponto 4)
set -uo pipefail
LAB="${LAB:-$HOME/lto-lab}"
CFG="${1:?config: base|gcf|lto|ltogcf|su-base|su-lto}"
case "$CFG" in
  base|gcf|lto|ltogcf|su-base|su-lto) ;;
  *) echo "config invalida: $CFG" >&2; exit 2 ;;
esac
SRC="$LAB/src"
BUILD="$LAB/build-$CFG"
LOG="$LAB/build-$CFG.log"
COMMON=(-S "$SRC" -B "$BUILD" -G 'Unix Makefiles'
        -DCMAKE_BUILD_TYPE=MinSizeRel
        -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_NO_IO=ON -DSYMMATH_ALLOW_EXCEPTIONS=OFF)
EXTRA=()
LDOPT=""
case "$CFG" in
  gcf)    EXTRA+=(-DSYMMATH_EMBEDDED_FLAGS=ON) ;;
  lto)    EXTRA+=(-DCMAKE_CXX_FLAGS="-flto"); LDOPT="-flto" ;;
  ltogcf) EXTRA+=(-DSYMMATH_EMBEDDED_FLAGS=ON -DCMAKE_CXX_FLAGS="-flto"); LDOPT="-flto" ;;
  su-base) EXTRA+=(-DCMAKE_CXX_FLAGS="-fstack-usage") ;;
  su-lto) EXTRA+=(-DCMAKE_CXX_FLAGS="-flto -fstack-usage"); LDOPT="-flto" ;;
esac
[[ -n $LDOPT ]] && EXTRA+=(-DCMAKE_EXE_LINKER_FLAGS="$LDOPT")

rm -rf "$BUILD" "$LOG"
T0=$(date +%s)
if ! cmake "${COMMON[@]}" "${EXTRA[@]}" >/dev/null 2>"$LOG.cfg"; then
  echo "configure FALHOU ($CFG)"; cat "$LOG.cfg"; exit 1
fi
if ! timeout 460 cmake --build "$BUILD" -j "$(nproc)" >"$LOG.build" 2>&1; then
  T1=$(date +%s)
  echo "BUILD FALHOU ($CFG) em $((T1-T0))s — ver $LOG.build"
  grep -Ei 'error' "$LOG.build" | head -20
  exit 1
fi
T1=$(date +%s)
ELAPSED=$((T1-T0))
WARNS=$(grep -ci 'warning' "$LOG.build" || true)
BIN="$BUILD/embedded_min.stripped"
SIZE=$( [[ -f $BIN ]] && stat -c %s "$BIN" || echo "ausente")
echo "cfg=$CFG segundos=$ELAPSED warns=$WARNS stripped=$SIZE log=$LOG.build"