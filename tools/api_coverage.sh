#!/usr/bin/env bash
# Verifica que todo símbolo público declarado em um header é exercitado por algum teste.
# Sai != 0 se aparecer símbolo sem cobertura — assim gaps novos não passam silenciosos.
#
# TWO arquivos de teste contam: o de contratos de forma (`api_shape_test.cpp`) e o de cenários
# de uso (`usage_scenarios_test.cpp`). "Citado" não equivale a "contrato verificado" — essa
# distinção está registrada no Apêndice D do API.md.
set -euo pipefail

headers=$(ls include/symmath/core/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)

tests_default="tests/api_shape_test.cpp tests/usage_scenarios_test.cpp"
read -r -a test_files <<< "${TESTS:-$tests_default}"

decls=$(cat $headers | grep -oE '^[A-Za-z_][A-Za-z0-9_:<>,&* ]*[a-z_][a-z0-9_]*\(' \
        | grep -oE '[a-z_][a-z0-9_]*\($' | tr -d '(' | sort -u || true)

total=0
gaps=""
for d in $decls; do
  total=$((total + 1))
  found=0
  for file in "${test_files[@]}"; do
    if [ -f "$file" ] && grep -q "\b$d\b" "$file"; then
      found=1
      break
    fi
  done
  [ "$found" -eq 1 ] || gaps="$gaps $d"
done

if [ -z "$gaps" ]; then
  echo "cobertura de símbolos: $total/$total declarados exercitados"
  exit 0
fi

count=$(printf '%s\n' $gaps | wc -w)
echo "SEM COBERTURA ($count de $total):$gaps" >&2
exit 1