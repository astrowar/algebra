#!/bin/sh
# ── hygiene.contract — the module-contract gate (TODO_PRIORITARIO.md P1/P6) ─────
# The repo's structural rule, checked instead of trusted:
#   1. include/ holds ONLY public contracts — no *_detail.hpp may exist there;
#      private headers live next to the .cpp that needs them (src/<module>/).
#   2. no public header may #include a *_detail.hpp (the contract is exact and
#      opaque; privates are .cpp-only dependencies).
# Both classes were true by hand when this gate landed (2026-12-11 detail
# relocation); the gate keeps them true as the tree grows.
set -u
fail=0

hits=$(find include -name "*_detail*.hpp" -o -name "*_internal*.hpp" 2>/dev/null)
if [ -n "$hits" ]; then
    echo "FAIL: private detail headers inside include/ (move them under src/<module>/):"
    echo "$hits"
    fail=1
fi

hits=$(grep -rn "#include <algebra/.*_detail\|#include .*_internal" include --include="*.hpp" 2>/dev/null || true)
if [ -n "$hits" ]; then
    echo "FAIL: public headers including private detail:"
    echo "$hits"
    fail=1
fi

if [ "$fail" -eq 0 ]; then
    echo "OK: include/ carries only public contracts; privates are src/-only"
fi
exit "$fail"
