#!/bin/sh
# ── Gate: file-size limit ──────────────────────────────────────────────────────
# Hard contract: no .cpp/.hpp in the tree exceeds 200 lines (PLANO_DIVISAO_ARQUIVOS.md).
# Files between 150 and 200 are preferred split candidates — reported as an
# informational WARNING, never a failure.
#
# The allow-list (tests/line_limit_allow.txt, one repo-relative path per line)
# holds the files that were over the limit BEFORE the refactor plan started;
# every refactor batch removes its entries, and the list dies empty — which is
# the acceptance criterion of the last batch. An entry that no longer violates
# the limit is itself a failure (stale entry = the gate stopped noticing).
#
# Excluded by design: the obsolete legacy integration module (ALGEBRA_WITH_INTEGRATION=OFF,
# behind an #error gate since 34ee2b2) — refactoring dead code is waste; it is a
# removal candidate instead (see PLANO_DIVISAO_ARQUIVOS.md §1).
#
# Exit non-zero and print the offenders. Run from anywhere:
#     sh tests/check_line_limits.sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"

LIMIT=200
WARN_AT=150
ALLOW_FILE=tests/line_limit_allow.txt

fail=0
n_over=0
n_warn=0

allowed() {
    [ -f "$ALLOW_FILE" ] || return 1
    # tr: the list may carry CRLF endings on Windows checkouts
    tr -d '' < "$ALLOW_FILE" | grep -qxF "$1"
}

while IFS= read -r f; do
    # Legacy exclusion (see header): obsolete module + its test sections.
    case "$f" in
        src/integration/*|\
        tests/integration_tests.cpp|\
        tests/integration_100_tests.cpp|\
        tests/integration_table_coverage_tests.cpp|\
        tests/integration_adversarial*) continue ;;
    esac
    n=$(wc -l < "$f")
    if [ "$n" -gt "$LIMIT" ]; then
        if allowed "$f"; then
            continue
        fi
        echo "FAIL: $f has $n lines (limit $LIMIT, not in $ALLOW_FILE)"
        fail=1
        n_over=$((n_over + 1))
    elif [ "$n" -gt "$WARN_AT" ]; then
        echo "warning: $f has $n lines ($WARN_AT-$((LIMIT - 1)) band: preferred split candidate)"
        n_warn=$((n_warn + 1))
    fi
done <<EOF_LIST
$(find src include tests tools \( -name '*.cpp' -o -name '*.hpp' \) | sort)
EOF_LIST

# Stale allow-list entries: listed but no longer violating (or file gone).
if [ -f "$ALLOW_FILE" ]; then
    while IFS= read -r p; do
        p=$(printf '%s' "$p" | tr -d '')
        case "$p" in ''|'#'*) continue ;; esac
        if [ ! -f "$p" ]; then
            echo "FAIL: stale allow-list entry (file gone): $p"
            fail=1
            continue
        fi
        n=$(wc -l < "$p")
        if [ "$n" -le "$LIMIT" ]; then
            echo "FAIL: stale allow-list entry ($n <= $LIMIT) — remove it: $p"
            fail=1
        fi
    done < "$ALLOW_FILE"
fi

if [ "$fail" -eq 0 ]; then
    echo "ok: line-limit gate clean (limit $LIMIT; $n_warn file(s) in the warn band)"
fi
exit "$fail"