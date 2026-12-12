#!/usr/bin/env bash
# Verifica que todo símbolo público declarado em um header é exercitado por algum teste.
# Sai != 0 se aparecer símbolo sem cobertura — assim gaps novos não passam silenciosos.
#
# IMPLEMENTAÇÃO OTIMIZADA: em vez de buscar cada símbolo nos arquivos de teste (N × greps),
# extrai UMA VEZ os identificadores usados e compara por conjuntos. Mesma resposta, uma passada.
#
# A lista de declarados vem do MESMO parser dos Apêndices D/E (tools/api_decls.awk). Antes era um
# grep de linha única e símbolos como reject/try_rational ficavam invisíveis tanto aqui quanto nos
# apêndices — "cobertura total" era verdade apenas sobre o que foi lido.
set -euo pipefail

headers=$(ls include/symmath/core/*.hpp include/symmath/linalg/*.hpp include/symmath/numeric/*.hpp include/symmath/algebra/*.hpp \
             include/symmath/engine/*.hpp include/symmath/calculus/*.hpp \
             include/symmath/solver/*.hpp)

tests_default=${TESTS:-"tests/api_shape_test.cpp tests/usage_scenarios_test.cpp tests/physics_scenarios_test.cpp"}

# Símbolos declarados: funções/métodos públicos + nomes de tipos. Membros viram 'Tipo::nome', mas a
# comparação com os testes usa só o identificador (os testes escrevem `expr.try_rational()`).
decls=$(awk -v mode=names -f tools/api_decls.awk $headers | cut -f2 | LC_ALL=C sort -u)

# Símbolos usados: extraídos dos testes de uma só vez (identificadores isolados por fronteira).
used=$(cat $tests_default | grep -ohE '[A-Za-z_][A-Za-z0-9_]*' | LC_ALL=C sort -u)

gaps=$(comm -23 <(printf '%s\n' "$decls") <(printf '%s\n' "$used"))
total=$(printf '%s\n' "$decls" | wc -l)

if [ -z "$(printf '%s' "$gaps" | tr -d '[:space:]')" ]; then
  echo "cobertura de símbolos: $total/$total declarados exercitados"
  exit 0
fi

count=$(printf '%s\n' "$gaps" | grep -c . || true)
echo "SEM COBERTURA ($count de $total): $(printf '%s' "$gaps" | tr '\n' ' ')" >&2
exit 1
