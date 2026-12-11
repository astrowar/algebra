#!/bin/sh
# ── hygiene.layer — ratchet gate (ARCHITECTURE.md "Module map") ────────────────────
# The layer rule, checked instead of trusted:
#
#   * src/core/**  is the LIBRARY: it may not reach into the boundary. In particular
#     no core file may include <algebra/parser/*> / "frontend/parser/*" nor anything
#     under src/frontend/** — parsing text is an INPUT concern and belongs outside.
#   * src/frontend/** (parser + report/demo) holds text in both directions and may
#     include core freely; that asymmetry IS the boundary.
#   * CORE OWNS NO DEVICE: no <iostream>/<sstream> anywhere under src/core/**, and no
#     stdio STREAM call (printf/cout/fputs). Formatting into a caller buffer is fine --
#     snprintf-into-memory is how numeric_detail renders doubles. On an ESP32 those
#     streams would BE the UART/I2C/screen, so the library must not reach for them.
#   * Public headers (include/algebra/**, parser/ exempt) follow the same rule: a
#     core header must not drag the parser into every consumer's TU.
#
# Current debt is frozen in tests/layer_allow.txt with the SAME policy as the other
# ratchets: a NEW violator fails, a STALE entry (now clean) also fails. Debt exists
# because the axiom/rules/simplify surfaces still accept SOURCE TEXT and parse it at
# runtime; the fix is dependency inversion (hand them parsed Expr/UCond), not moves.
set -u
fail=0
ALLOW=tests/layer_allow.txt

hits() {
    # $1 = directory/file scope, prints "<file>:<line>: <matched include>"
    find $2 -name '*.hpp' -o -name '*.cpp' 2>/dev/null | while IFS= read -r f; do
        grep -nE '#include[[:space:]]*[<"](algebra/parser/|parser/|frontend/)' "$f" \
            | sed "s|^|$f:|" || true
    done
}

viol=$( { hits core src/core; hits public include/algebra; } \
        | grep -v '^include/algebra/parser/' | sort -u )

# Device coupling in core: streams/console headers and stream calls.
DEV_RE='#include[[:space:]]*<(iostream|sstream)>|std::(cout|cerr|clog)|(^|[^_[:alnum:]_])(printf|fputs|puts|fprintf)[[:space:]]*\('
dev=$(grep -rnE "$DEV_RE" src/core --include=*.cpp --include=*.hpp 2>/dev/null | cut -d: -f1 | sort -u)

# Comments and blank lines are allowed in the budget file; they are not entries.
allow_list() { grep -vE '^[[:space:]]*(#|$)' "$ALLOW" 2>/dev/null | tr -d '\r' | sort -u; }

new=$(comm -23 <(echo "$viol" | cut -d: -f1 | sort -u) <(allow_list))
stale=$(comm -13 <(echo "$viol" | cut -d: -f1 | sort -u) <(allow_list) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: core files reaching the boundary (parser/frontend). Migrate to"
    echo "      dependency inversion (accept parsed trees) or move the code out:"
    echo "$viol"
    fail=1
fi
if [ -n "$dev" ]; then
    echo "FAIL: core owns a device (stream/console I/O). Format into a caller buffer"
    echo "      instead; the frontend owns stdin/stdout/UART/I2C:"
    echo "$dev"
    fail=1
fi
if [ -n "$stale" ]; then
    echo "FAIL: stale budget entries (now clean — remove them from $ALLOW):"
    echo "$stale"
    fail=1
fi
if [ "$fail" -eq 0 ]; then
    n=$(echo "$viol" | grep -c . || true)
    echo "OK: layer rule holds — core has $n boundary reaches (frozen)"
fi
exit "$fail"