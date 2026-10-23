#!/bin/sh
# ── Gate: ownership of Expr nodes ─────────────────────────────────────────────
# R2 was a leak of exactly one Expr per Pattern/Replacement construction, caused
# by `x = std::move(*p.release())`: the contents moved out of the owned node and
# the node itself was thrown away. No test caught it; LeakSanitizer did, and only
# in the sanitizer preset. This gate keeps that pattern out of the tree without
# needing a sanitizer run.
#
# Exits non-zero and prints the offending lines. Run from anywhere:
#     sh tests/check_ownership.sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"

fail=0

# 1) move-assign / copy from a released unique_ptr: the released object leaks.
if hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E 'std::move\(\*[^;]*\.release\(\)\s*\)' src include tests 2>/dev/null); then
    echo "FAIL: std::move(*ptr.release()) leaks the released object (ISSUES R2):"
    echo "$hits"
    fail=1
fi

# 2) raw owning new/delete: Expr lives in std::unique_ptr<Expr> / shared_ptr only.
if hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E '\bnew +(Expr|Pattern|Replacement|Poly)\b|\bdelete +[a-z_]' src include 2>/dev/null); then
    echo "FAIL: raw new/delete of engine objects (ownership must be explicit):"
    echo "$hits"
    fail=1
fi

# 3) a defaulted default constructor on a type whose empty state is a number.
#    R10/R12: `RationalForm()` meant 1/1, so 0 became 1 and -e became 1-e.
if hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E 'RationalForm\(\) *(= *\{ *\}|= *default)' include src 2>/dev/null); then
    echo "FAIL: RationalForm must not be default-constructible (ISSUES R10/R12):"
    echo "$hits"
    fail=1
fi

[ "$fail" -eq 0 ] && echo "ok: ownership gates clean"
exit "$fail"
