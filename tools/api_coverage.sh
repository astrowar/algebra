#!/usr/bin/env bash
# Verifica que todo símbolo público declarado em um header é exercitado por algum teste.
# Sai != 0 se aparecer símbolo sem cobertura — assim gaps novos não passam silenciosos.
#
# IMPLEMENTAÇÃO OTIMIZADA: em vez de buscar cada símbolo nos arquivos de teste (248 × N greps),
# extrai UMA VEZ os identificadores usados e compara por conjuntos. Mesma resposta, uma passada.
set -euo pipefail

headers=$(ls include/symmath/core/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)

tests_default="tests/api_shape_test.cpp tests/usage_scenarios_test.cpp"

# Símbolos declarados: um grep no agregado dos headers.
decls=$(cat $headers | grep -ohE '^[A-Za-z_][A-Za-z0-9_:<>,&* ]*[a-z_][a-z0-9_]*\(' \
        | grep -ohE '[a-z_][a-z0-9_]*\($' | tr -d '(' | sort -u)

# Símbolos usados: extraídos dos testes de uma só vez (identificadores isolados por fronteira).
used=$(cat $tests_default | grep -ohE '[A-Za-z_][A-Za-z0-9_]*' | sort -u)

gaps=$(comm -23 <(printf '%s\n' "$decls") <(printf '%s\n' "$used"))
total=$(printf '%s\n' "$decls" | wc -l)

if [ -z "$(printf '%s' "$gaps" | tr -d '[:space:]')" ]; then
  echo "cobertura de símbolos: $total/$total declarados exercitados"
  exit 0
fi

count=$(printf '%s\n' "$gaps" | grep -c . || true)
echo "SEM COBERTURA ($count de $total): $(printf '%s' "$gaps" | tr '\n' ' ')" >&2
exit 1