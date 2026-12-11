#!/bin/sh
# ── hygiene.header_bodies — barreira contra corpo-de-função inline em header público ────
# Medido (2026-12-11, tools/code_by_module.py): os operadores NumValue definidos DENTRO da
# classe geravam uma cópia por TU que a usava — operator- 20 cópias/8 módulos, operator* 19/7,
# operator/ 13/6, operator+ 21/7 — 513 KB de corpos redundantes no archive, e cada chamador
# arrastava o corpo INTEIRO (Int + Rational + Real + Complex juntos). Movidos para
# src/core/numeric/num_value_ops.cpp: archive 2 718,7 → 2 163,3 KB e .text linkado -72 KB.
#
# Regra: header público (include/algebra/**, parser/frontend fora) NÃO ganha corpo de função
# novo. Divida congelada em tests/header_body_allow.txt; violação NOVA falha e entrada
# OBSOLETA também falha — a queda é forçada, não opcional.
#
# O que fazer em vez de inline: declarar no header e DEFINIR NUMA TU. Precedentes já no repo:
#   include/algebra/core/key_list.hpp  → src/core/key_list.cpp        (-26 KB medidos)
#   include/algebra/numeric/num_value.hpp → src/core/numeric/num_value_ops.cpp
# Exceções legítimas: construtores/destrutores triviais, accessors de uma linha e o próprio
# parser (entrada) — este último isento por definição, como nos outros gates de texto.
set -u
fail=0
ALLOW=tests/header_body_allow.txt

# Uma "definição de função em header" = linha que fecha uma assinatura com '{'.
# Estruturas de controle (if/for/while/switch/else/catch) ficam de fora: corpo de bloco não é
# instantiate-per-TU do mesmo jeito que uma função definida inline.
HIT_RE='\)[^;]*\{[[:space:]]*$'

strip_comments() { grep -vE ':[0-9]+: *(//|/\*|\*|#)' || true; }

hits=$(grep -rn --include='*.hpp' -E "$HIT_RE" include/algebra 2>/dev/null \
       | strip_comments | grep -vE '(if|for|while|switch|else|catch)[[:space:]]*\(' || true)

files_hit=$(echo "$hits" | cut -d: -f1 | sed 's|^include/algebra/||' | sort -u | grep -v '^$' || true)

allow_list() { grep -vE '^[[:space:]]*(#|$)' "$ALLOW" 2>/dev/null | tr -d '\r' | sort -u; }

new=$(comm -23 <(echo "$files_hit") <(allow_list))
stale=$(comm -13 <(echo "$files_hit") <(allow_list) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: new public header defining function BODIES inline -- every includer emits a"
    echo "      copy (measured cost of the last such case: 513 KB of redundant bodies)."
    echo "      Declare here, DEFINE in one TU (precedent: core/key_list.cpp,"
    echo "      src/core/numeric/num_value_ops.cpp):"
    echo "$hits"
    fail=1
fi
if [ -n "$stale" ]; then
    echo "FAIL: stale budget entries (now clean -- remove them from $ALLOW):"
    echo "$stale"
    fail=1
fi

if [ "$fail" -eq 0 ]; then
    n=$(echo "$files_hit" | grep -c . || true)
    lines=$(echo "$hits" | grep -c . || true)
    echo "OK: inline bodies in public headers frozen at $n files / $lines definitions"
fi
exit "$fail"