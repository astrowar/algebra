#!/usr/bin/env bash
# Verifica que todo símbolo público declarado em um header é exercitado por algum teste.
# Sai != 0 se aparecer símbolo sem cobertura — assim gaps novos não passam silenciosos.
set -euo pipefail

headers=$(ls include/symmath/core/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)
tests=${TESTS:-tests/api_shape_test.cpp}

decls=$(cat $headers | grep -oE '^[A-Za-z_][A-Za-z0-9_:<>,&* ]*[a-z_][a-z0-9_]*\(' \
        | grep -oE '[a-z_][a-z0-9_]*\($' | tr -d '(' | sort -u || true)

total=0
gaps=""
for d in $decls; do
  total=$((total + 1))
  if ! grep -q "\b$d\b" "$tests"; then
    gaps="$gaps $d"
  fi
done

if [ -z "$gaps" ]; then
  echo "cobertura de símbolos: $total/$total declarados exercitados"
  exit 0
fi

count=$(printf '%s\n' $gaps | wc -w)
echo "SEM COBERTURA ($count de $total):$gaps" >&2
exit 1
