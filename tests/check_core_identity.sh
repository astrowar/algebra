#!/bin/sh
# ── hygiene.core_identity — ratchet gate ─────────────────────────────────────────────
# "Identity is an INTEGER, not a string" cobrado no core (TODO_PRIORITARIO.md P4,
# CORE_TEXT_INVENTORY.md §4).
#
# Regra: nenhum arquivo de src/core/** compara IDENTIDADE POR TEXTO -- chamadas a
# name_eq() ou comparação contra um literal de nome (`name == "acot"`). O caminho é o
# mesmo em todos os sítios já migrados (solve/matching/eliminate/polynomial, 2026-12-11):
#
#     const Var target = find_var(name);          // resolve UMA vez, na borda
#     if (node.op == E::Op::Variable && target.matches(node.sym_id())) { ... }
#
# e entre duas árvores: `a.sym_id() == b.sym_id()` (ambos os nós já sabidos Variable).
#
# Dívida congelada em tests/core_identity_allow.txt com plano de saída escrito por
# família (comentários no próprio arquivo). Violacão NOVA falha; entrada OBSOLETA
# (arquivo já limpo) também falha -- assim a queda é forçada, não opcional.
#
# DONOS isentos: funclib.cpp e expr_core.cpp -- lá o mapeamento nome -> conhecimento mora
# por definição (é o dono dos nomes), igual à Regra B de check_core_text.sh.
set -u
fail=0
ALLOW=tests/core_identity_allow.txt

OWNER_RE='src/core/(funclib/funclib|expr/expr_core)\.cpp:'
HIT_RE='name_eq\(|(==|!=) *"[A-Za-z_][A-Za-z0-9_]*"'

strip_comments() { grep -vE ':[0-9]+: *(//|/\*|\*)' || true; }

hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E "$HIT_RE" src/core 2>/dev/null \
       | strip_comments | grep -vE "$OWNER_RE" || true)

files_hit=$(echo "$hits" | sed 's|^src/core/||' | cut -d: -f1 | sort -u | grep -v '^$' || true)

allow_list() { grep -vE '^[[:space:]]*(#|$)' "$ALLOW" 2>/dev/null | tr -d '\r' | sort -u; }

new=$(comm -23 <(echo "$files_hit") <(allow_list))
stale=$(comm -13 <(echo "$files_hit") <(allow_list) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: new core file comparing identity BY TEXT -- resolve once with find_var()"
    echo "      and compare SymbolIds (Var::matches / sym_id()); CORE_TEXT_INVENTORY.md §4:"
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
    echo "OK: core identity frozen at $n files / $lines by-text comparisons (owners exempt)"
fi
exit "$fail"