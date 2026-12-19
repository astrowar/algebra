#!/bin/bash
ADAPTER=/c/dev/algebra/ui/build-adapter/smu_adapter.exe
OUT=results; mkdir -p $OUT
SUS="Segmentation|std::|terminate|what\(\)|Assertion|Aborted|EXCEPTION_RECORD|_ZN[0-9]|internal error|unhandled"
for f in cases/*.in ../../evidence/book_suggestions/p[1-7].txt; do
  [ -f "$f" ] || continue
  stem=$(basename "$f"); stem=${stem%.in}; stem=${stem%.txt}
  timeout 20 "$ADAPTER" < "$f" > "$OUT/$stem.out" 2>&1
  rc=$?
  verdict=OK
  [ $rc -eq 124 ] && verdict=TIMEOUT
  [ $rc -ge 128 ] && verdict=SIGNAL_$rc
  grep -qE "$SUS" "$OUT/$stem.out" 2>/dev/null && verdict="$verdict|SUSPECT_TOKENS"
  sz=$(wc -c < "$OUT/$stem.out")
  [ $sz -gt 50000 ] && verdict="$verdict|HUGE_OUTPUT_${sz}B"
  echo "$stem rc=$rc size=${sz}B verdict=$verdict"
done
