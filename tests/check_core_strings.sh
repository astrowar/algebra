#!/bin/sh
# ── hygiene.core_strings — ratchet gate (TODO_PRIORITARIO.md P4) ─────────────────
# The text-ownership rule, checked instead of trusted:
#
#   * CORE modules own NO text: no std::string in their headers (CODE usage —
#     comments and std::string_view views do not count). At most `const char*`
#     pointing at STATIC storage (literals) or at the symbol-store arena
#     (process lifetime) — never into a local/temporary.
#   * BOUNDARIES may hold text and pointers: parser (input: text -> ids/trees)
#     and the frontend/report surface (output: trees/codes -> text).
#
# Current debt is frozen in tests/string_budget_allow.txt. Rules:
#   * a NEW violator fails the build (the ratchet only tightens);
#   * a STALE entry (file already clean) also fails — remove it, same policy as
#     line_limit_allow.txt;
#   * parser/ is exempt by definition (it is the input boundary).
set -u
fail=0
ALLOW=tests/string_budget_allow.txt

viol=$(find include/algebra -name '*.hpp' ! -path 'include/algebra/parser/*' -print0 2>/dev/null \
        | xargs -0 awk '{ sub(/\/\/.*/, ""); if ($0 ~ /std::string([^_[:alnum:]]|$)/) print FILENAME }' \
        | sort -u)

new=$(comm -23 <(echo "$viol") <(sort "$ALLOW" 2>/dev/null))
stale=$(comm -13 <(echo "$viol") <(sort "$ALLOW" 2>/dev/null) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: core headers using std::string that are NOT in the budget (migrate to ids/buffers):"
    echo "$new"
    fail=1
fi
if [ -n "$stale" ]; then
    echo "FAIL: stale budget entries (now clean — remove them from $ALLOW):"
    echo "$stale"
    fail=1
fi
if [ "$fail" -eq 0 ]; then
    n=$(echo "$viol" | grep -c . || true)
    echo "OK: core string budget frozen at $n files (parser/frontend exempt)"
fi
exit "$fail"