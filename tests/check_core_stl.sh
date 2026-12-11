#!/bin/sh
# ── hygiene.stl_core — ratchet gate (TODO_PRIORITARIO.md P3) ────────────────────
# The embedded contract, checked instead of trusted:
#
#   * HEADERS that a Core consumer compiles carry NO STL containers/algorithms.
#     Every such include drags template instantiations into the linked image and
#     every std::map<std::string,X> in particular costs its own ~19 KB copy of
#     __introsort_loop (measured: tools/bin_code_hogs.py, 22% of .text).
#     Targets live in core/algebra_config.hpp + etl (vector/optional/map).
#   * <string> has its OWN gate (check_core_strings.sh); <cstdint>/<cstddef>/
#     <cmath>/<utility>/<type_traits> are free — they instantiate nothing.
#   * <memory> is ALLOWED and deliberately so (measured 2026-12-11): unique_ptr is
#     this library's ownership idiom (every Expr node carries one) and contributes
#     no measurable text — the linked-image families are _Rb_tree/map (405.8 KB),
#     vector helpers (229.6 KB), string helpers (144.0 KB) and sort bodies
#     (117.7 KB). Smart pointers buy explicit ownership; banning them would push
#     code toward RAW new/delete, which hygiene.ownership forbids outright. What
#     stays banned is what COSTS: containers, algorithms, coroutines.
#
# Scope is the CONTRACT SURFACE, i.e. every header a consumer may reach:
#   include/algebra/**  (parser/ exempt — it is the input boundary, by definition;
#                        same for its private src/frontend/parser/ headers)
#   src/**/*.hpp        (private headers are compiled by consumers too)
# src/frontend/ and src/*.cpp bodies are out of scope on purpose: the frontend is
# presentation, and implementation files were measured at 164/191 violating —
# freezing that number would be a budget, not a barrier. Header surface first;
# the .cpp sweep follows module by module with no budget file at all.
#
# Current debt is frozen in tests/stl_budget_allow.txt. Rules (same policy as
# line_limit_allow.txt / string_budget_allow.txt):
#   * a NEW violator fails the build (the ratchet only tightens);
#   * a STALE entry (file already clean) also fails — remove it.
set -u
fail=0
ALLOW=tests/stl_budget_allow.txt

# Containers, optional, allocation/lifetime erasure, algorithms, coroutines.
STL_RE='vector|deque|list|array|map|set|unordered_map|unordered_set|multimap|multiset|optional|algorithm|coroutine'

scan() {
    find "$@" -name '*.hpp' ! -path 'include/algebra/parser/*' \
              ! -path 'src/frontend/parser/*' ! -path 'src/frontend/*' -print0 2>/dev/null \
        | xargs -0 awk -v re="#include *(<)($STL_RE)>" \
            '{ gsub(/[ \t]/, "", $0); sub(/\/\/.*/, ""); if ($0 ~ re) print FILENAME }' \
        | sort -u
}

viol=$( { scan include/algebra; scan src; } )

new=$(comm -23 <(echo "$viol") <(tr -d '\r' < "$ALLOW" 2>/dev/null | grep -v '^$' | sort))
stale=$(comm -13 <(echo "$viol") <(tr -d '\r' < "$ALLOW" 2>/dev/null | grep -v '^$' | sort) | grep -v '^$' || true)

if [ -n "$new" ]; then
    echo "FAIL: core headers including STL that are NOT in the budget (migrate to ETL/config types):"
    echo "$new"
    fail=1
fi
if [ -n "$stale" ]; then
    echo "FAIL: stale budget entries (now clean — remove them from $ALLOW):"
    echo "$stale"
    fail=1
fi
if [ "$fail" = 0 ]; then
    n=$(echo "$viol" | grep -c . || true)
    echo "OK: core STL budget frozen at $n headers (parser/frontend exempt)"
fi
exit "$fail"