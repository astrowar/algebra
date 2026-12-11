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

# Drop hits that live in comments: the pattern `delete +[a-z_]` legitimately
# matches prose like "operator new/delete from ...". Keep only hits whose
# matched text starts real code (not //, /*, or * continuation lines).
strip_comments() { grep -vE ':[0-9]+: *(//|/\*|\*)' || true; }

# 1) move-assign / copy from a released unique_ptr: the released object leaks.
hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E 'std::move\(\*[^;]*\.release\(\)\s*\)' src include tests 2>/dev/null | strip_comments)
if [ -n "$hits" ]; then
    echo "FAIL: std::move(*ptr.release()) leaks the released object (ISSUES R2):"
    echo "$hits"
    fail=1
fi

# 2) raw owning new/delete: Expr lives in std::unique_ptr<Expr> / shared_ptr only.
hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E '\bnew +(Expr|Pattern|Replacement|Poly)\b|\bdelete +[a-z_]' src include 2>/dev/null | strip_comments)
if [ -n "$hits" ]; then
    echo "FAIL: raw new/delete of engine objects (ownership must be explicit):"
    echo "$hits"
    fail=1
fi

# 3) a defaulted default constructor on a type whose empty state is a number.
#    R10/R12: `RationalForm()` meant 1/1, so 0 became 1 and -e became 1-e.
hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E 'RationalForm\(\) *(= *\{ *\}|= *default)' include src 2>/dev/null | strip_comments)
if [ -n "$hits" ]; then
    echo "FAIL: RationalForm must not be default-constructible (ISSUES R10/R12):"
    echo "$hits"
    fail=1
fi

# 4) ESP32 contract: the library is lock-free and context-independent. Every
#    public entry point is pure over its inputs — no synchronization
#    primitives, no thread locals, no hidden shared state — so the same code
#    runs on a bare target where threads may not exist and each context owns
#    everything it needs (ExprCons tables, budgets, options are per-call).
# src/core/memory/pool_alloc.cpp is exempt: it is the opt-in operator-new pool
# (ALGEBRA_POOL_ALLOC, OFF by default), not engine code — its mutex guards a
# global allocator reached from arbitrary TUs on host builds; the bare-metal
# target rebuilds this layer single-threaded (see TODO_TAMANHO_ESP32.md).
hits=$(grep -rnE 'std::(mutex|atomic|shared_mutex|call_once|once_flag|condition_variable|thread|jthread|latch|barrier|semaphore|future|promise)|thread_local|pthread_' src include 2>/dev/null | strip_comments | grep -v '^src/core/memory/pool_alloc.cpp:' || true)
if [ -n "$hits" ]; then
    echo "FAIL: synchronization primitive in library code (ESP32 target: the library must stay lock-free, one independent context per call):"
    echo "$hits"
    fail=1
fi

# 5) Core-I/O rule: the library never writes text to a terminal AND it does not
#    pull the stream machinery at all. Text production in core is
#    detail::text::Sink (include/algebra/core/text_sink.hpp) + format_real; a
#    single std::ostringstream anywhere links ios_base + locale facets +
#    codecvt/collate/moneypunct/time_get into EVERY binary that consumes the
#    library (measured 2026-12-10: ~628 KB on the host proxy for a program that
#    only parses and simplifies — TODO_TAMANHO_ESP32.md §S). <iostream> stays
#    banned outright; <sstream>/<fstream>/<cstdio-as-stream> are banned because
#    they are the actual cost, not because of etiquette.
# src/frontend/ is exempt: it is the demo FRONTEND (an executable), and the
# rule is about the library. tools/ is frontend too and is not scanned.
hits=$( { grep -rln '#include <iostream>\|#include <sstream>\|#include <fstream>\|#include <strstream>\|#include <iomanip>' src include 2>/dev/null || true; } | { grep -v '^src/frontend/' || true; })
if [ -n "$hits" ]; then
    echo "FAIL: stream headers in library code (use detail::text::Sink; the core must not link iostream/locale — see TODO_TAMANHO_ESP32.md §S):"
    echo "$hits"
    fail=1
fi

# 6) Exception/RTTI-free contract: the core never throws and carries no RTTI,
#    so ALGEBRA_EMBEDDED=ON (-fno-exceptions -fno-rtti) builds the tree and the
#    ESP32 port can strip both entirely. Fail on throw/dynamic_cast/typeid/catch
#    anywhere in src/ or include/. Single sanctioned exception: the pool build's
#    operator-new path (src/core/memory/pool_alloc.cpp) throws std::bad_alloc behind
#    #ifdef __cpp_exceptions and abort()s otherwise — that line is allow-listed
#    below; anything else fails.
hits=$(grep -rn --include='*.cpp' --include='*.hpp' -E '\bthrow\b|\bdynamic_cast\b|\btypeid\b|\bcatch\s*\(|std::exception' src include 2>/dev/null | strip_comments | grep -v 'throw std::bad_alloc();' || true)
if [ -n "$hits" ]; then
    echo "FAIL: exception or RTTI usage in library code (core must stay exception/RTTI-free for the embedded target):"
    echo "$hits"
    fail=1
fi

[ "$fail" -eq 0 ] && echo "ok: ownership gates clean"
exit "$fail"
