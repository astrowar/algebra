#!/usr/bin/env bash
# Portão de flash: o programa mínimo que consome a biblioteca não pode crescer silenciosamente.
#
# Por que um orçamento e não uma medição solta: as perdas grandes até aqui vieram de dependências que
# entram por importação indireta (%.*f puxando __gdtoa; iostream vindo de um único operator<<). Nada
# disso aparece na revisão de código — só no binário. Este cheque transforma a medição em contrato.
#
#   bash tools/size_budget.sh [build-dir]        padrão: build-f3
#   BUDGET=<bytes> bash tools/size_budget.sh     muda o teto
#
# Quando o artefato ainda não existe (builds de desenvolvimento não geram .stripped), o teste PASSA com
# aviso: portão de flash não pode derrubar a suíte de quem compila só host.
set -uo pipefail

BUILD=${1:-build-f3}
BUDGET=${BUDGET:-65536}          # 64 KiB: folga sobre os ~43,5 KB medidos, teto apertado de propósito

artifact="$BUILD/embedded_min.stripped.exe"
if [ ! -f "$artifact" ]; then
  echo "portao de flash ignorado: $artifact ausente (configure com SYMMATH_EMBEDDED_PROFILE)"
  exit 0
fi

used=$(stat -c %s "$artifact")
if [ "$used" -le "$BUDGET" ]; then
  printf 'portao de flash ok: %d bytes <= %d (sobra %d)\n' "$used" "$BUDGET" "$((BUDGET - used))"
  exit 0
fi

printf 'ORCAMENTO DE FLASH ESTOURADO: %d bytes > %d\n' "$used" "$BUDGET" >&2
printf 'Verifique dependencias novas antes de culpar o codigo proprio:\n' >&2
printf '  bash tools/embedded_size.sh %s\n' "$BUILD" >&2
exit 1
