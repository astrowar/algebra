#!/bin/sh
# ── hygiene.core_text — ratchet gate ────────────────────────────────────────────────
# "O core não possui texto" cobrado nos CORPOS, onde nenhum outro gate olha:
# hygiene.core_strings freezeia só HEADERS e hygiene.stl_core também (a medição original
# deu 164/191 corpos violadores, então congelar aquilo seria orçamento, não barreira --
# este gate é a versão deliberada do orçamento, com saída planejada em
# CORE_TEXT_INVENTORY.md §7).
#
# Regra A (orçada): nenhum arquivo de src/core/** usa std::string. Debt congelada em
#                  tests/core_text_allow.txt; violação nova falha, entrada obsoleta falha.
# Regra B (SEM budget): nenhum literal de nome em construtor de nó
#                  (E::apply/Expr::apply/app1/variable/var("...")) fora dos DONOS. Os nomes
#                  vivem em exatamente dois arquivos -- funclib.cpp (funções) e expr_core.cpp
#                  (constantes pi/e/i e operadores conj/re/im) -- e todo consumidor pede ao
#                  dono: fl::name_of(Kind) / const_name(MathConst). Isso já é regra dura,
#                  desde 2026-12-11: zero sítios fora dos donos.
set -u
fail=0
ALLOW=tests/core_text_allow.txt

# Donos legítimos do texto: o mapeamento nome -> conhecimento mora AQUI.
# casa em qualquer posicao da linha (grep imprime arquivo:linha:conteudo)
OWNER_RE='src/core/(funclib/funclib|expr/expr_core)\.cpp:'

strip_comments() { grep -vE ':[0-9]+: *(//|/\*|\*)' || true; }

# --- Regra B: literais de nome em construtores de nó -----------------------------
hitsB=$(grep -rn --include='*.cpp' --include='*.hpp' \
          -E '(Expr|E)::(apply|app1|variable|var) *\( *"' src/core 2>/dev/null \
        | strip_comments | grep -vE "$OWNER_RE" || true)
if [ -n "$hitsB" ]; then
    echo "FAIL: core builds nodes from NAME LITERALS -- ask the owner instead"
    echo "      (fl::name_of(Kind) for functions, const_name(MathConst) for constants):"
    echo "$hitsB"
    fail=1
fi

# --- Regra A: std::string no corpo do core ---------------------------------------
filesA=$(grep -rn --include='*.cpp' --include='*.hpp' 'std::string' src/core 2>/dev/null \
         | strip_comments | cut -d: -f1 | sed 's|^src/core/||' | sort -u)

allow_list() { grep -vE '^[[:space:]]*(#|$)' "$ALLOW" 2>/dev/null | tr -d '\r' | sort -u; }

new=$(comm -23 <(echo "$filesA") <(allow_list))
stale=$(comm -13 <(echo "$filesA") <(allow_list) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: new core file owning std::string (migrate to ids/buffers, or move the code"
    echo "      to the frontend; CORE_TEXT_INVENTORY.md has the plan):"
    echo "$new"
    fail=1
fi
if [ -n "$stale" ]; then
    echo "FAIL: stale budget entries (now clean -- remove them from $ALLOW):"
    echo "$stale"
    fail=1
fi

if [ "$fail" -eq 0 ]; then
    n=$(echo "$filesA" | grep -c . || true)
    lines=$(grep -rn --include='*.cpp' --include='*.hpp' 'std::string' src/core 2>/dev/null \
            | strip_comments | wc -l | tr -d ' ')
    echo "OK: core text budget frozen at $n files / $lines std::string lines (owners exempt)"
fi
exit "$fail"