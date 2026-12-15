#!/usr/bin/env bash
# [OBS-TRACE-LINALG] Gate anti-regressao do canal de tracing: todo TU instrumentado sob src/
# precisa COMPILAR com -DSYMMATH_TRACE=ON. Motivo de existir: com o flag OFF a macro TRACE_STEP
# expande p/ ((void)0) e NUNCA avalia os argumentos — um call site mal tipado (ex.: Expression
# passado a fabrica que so aceita Rational) passa desapercebido pelo ctest diario. Este gate faz
# varredura sintatica rapida (-fsyntax-only) dos dois modos compilados do toggle, sem build/link
# nem execucao de casos: o ciclo completo (link + goldens trace_steps) continua via build proprio
# -DSYMMATH_TRACE=ON. Falha = rc!=0 com o TU ofensor nomeado.
set -euo pipefail

ROOT="${1:?uso: trace_gate.sh <repo_root>}"
CXX="${2:-g++}"

tus=$(grep -rl "TRACE_STEP\|trace_expression" "$ROOT/src" --include='*.cpp')
count=0
for tu in $tus; do
  for extra in "" "-DSYMMATH_NO_EXCEPTIONS"; do
    "$CXX" -std=c++17 -fsyntax-only -DSYMMATH_TRACE=1 $extra \
           -I"$ROOT/include" -I"$ROOT/src" "$tu" \
      || { echo "FALHA: ${tu#$ROOT/} nao compila sob SYMMATH_TRACE=ON ${extra:+($extra)}"; exit 1; }
  done
  count=$((count + 1))
done
echo "trace_gate: $count TUs instrumentados compilam nos dois modos do toggle"