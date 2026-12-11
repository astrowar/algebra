#!/bin/sh
# ── hygiene.core_messages — ratchet gate ──────────────────────────────────────────────
# "O core nao possui TEXTO DE SAIDA" cobrado onde mais ninguem gate olhava: as FRASES
# montadas dentro do core. Antes desta barreira, o inventario (CORE_TEXT_INVENTORY.md §5)
# contava 125 linhas de diagnostico e a fila falava em "80 sitios *err/fail" -- ambos
# subcontavam, porque um diagnosticador pode montar texto SEM usar err/fail (note +=,
# rule_log->push_back(...), diagnostic = ...). A medicao por LITERAL DE FRASE (uma
# cadeia com duas palavras) acha o volume real.
#
# Regra: nenhum arquivo de src/core/** monta uma frase nova. Divida congelada em
# tests/core_message_allow.txt; violacao NOVA falha, entrada OBSOLETA tambem falha.
#
# O que sai daqui (plano escrito, ja validado em parte): o core devolve CODIGOS
# (core/status.hpp ErrorCode, UnknownReason/SystemReason, MatchStop, TraceStepKind) e o
# frontend traduz -- explain()/render_trace() ja existem para isso. Quem escreve frase é
# src/frontend/** (isento por definicao) e include/algebra/parser/** (entrada).
#
# Isencao de DONO: funclib.cpp (nome -> conhecimento) e expr_core.cpp (constantes), igual
# as outras regras de texto.
set -u
fail=0
ALLOW=tests/core_message_allow.txt

OWNER_RE='src/core/(funclib/funclib|expr/expr_core)\.cpp:'
# Frase = literal com pelo menos duas palavras separadas por espaco. Pegada proposital:
# chaves canonicas ("v:", "n:"), formatos ("%d", "%.*g") e nomes de função NAO casam.
PHRASE_RE='"[^"]*[A-Za-z]+ [A-Za-z][^"]*"'

strip_comments() { grep -vE ':[0-9]+: *(//|/\*|\*|#)' || true; }

hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E "$PHRASE_RE" src/core 2>/dev/null \
       | strip_comments | grep -vE "$OWNER_RE" || true)

files_hit=$(echo "$hits" | sed 's|^src/core/||' | cut -d: -f1 | sort -u | grep -v '^$' || true)

allow_list() { grep -vE '^[[:space:]]*(#|$)' "$ALLOW" 2>/dev/null | tr -d '\r' | sort -u; }

new=$(comm -23 <(echo "$files_hit") <(allow_list))
stale=$(comm -13 <(echo "$files_hit") <(allow_list) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: new core file writing PROSE -- return a code (core/status.hpp, UnknownReason,"
    echo "      SystemReason, MatchStop) and let src/frontend turn it into words:"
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
    echo "OK: core message budget frozen at $n files / $lines prose lines (owners exempt)"
fi
exit "$fail"