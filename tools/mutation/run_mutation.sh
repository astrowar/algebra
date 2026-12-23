#!/usr/bin/env bash
# Harness de mutação de inputs: executa cada linha de inputs.txt no adapter,
# classifica a saída e sinaliza CRASH (sinal/timeout). Não valida valores —
# isso é do check_gt.sh.
ADAPTER=./ui/build-adapter/smu_adapter.exe
crashes=0; total=0
while IFS= read -r line; do
  case "$line" in ''|'#'*) continue;; esac
  total=$((total+1))
  out=$(timeout 15 "$ADAPTER" -c "$line" 2>&1 | head -1)
  rc=$?
  # timeout retorna 124; sinal (crash) >= 128. Adapter devolve 0/1 p/ ok/recusa.
  flag=""
  if [ "$rc" -ge 128 ] || [ "$rc" -eq 124 ]; then flag=" <<< CRASH rc=$rc"; crashes=$((crashes+1)); fi
  printf '%-38s rc=%s %s%s\n' "$line" "$rc" "$out" "$flag"
done < "${2:-tmp/mutation/inputs.txt}"
echo "--- total=$total crashes=$crashes"
