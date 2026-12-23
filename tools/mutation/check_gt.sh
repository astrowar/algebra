#!/usr/bin/env bash
# Confere valores do adapter contra GT (tmp/mutation/gt_ext.wls) com tolerância 0.011
# (adapter imprime 2 casas decimais). Mapeia ID -> comando adapter.
declare -A CMD=(
  [A1]="n_sum(sin(x),x,1,6)" [A2]="n_sum(cos(x),x,1,6)" [A3]="n_sum(tan(x),x,1,2)"
  [A4]="n_sum(arcsin(x/2),x,1,2)" [A5]="n_sum(sinh(x),x,1,3)" [A6]="n_sum(cosh(x),x,1,3)"
  [A7]="n_sum(tanh(x),x,1,4)" [A8]="n_sum(coth(x),x,2,4)" [A9]="n_sum(csch(x),x,2,4)"
  [A10]="n_sum(exp(x),x,1,3)" [A11]="n_sum(log(2*x),x,1,4)" [A12]="n_sum(erf(x),x,1,3)"
  [A13]="n_sum(x^2,x,1,10,3)" [A14]="n_sum(x^2,x,1,10,1/3)" [A15]="n_sum(1/(x-1),x,2,4)"
  [A16]="n_product(sin(x),x,1,3)" [A17]="n_product(gamma(x+1),x,1,3)"
  [A18]="n_product(1/(x+1),x,1,4)" [A19]="n_product(1/x,x,1,4)"
  [A20]="n_sum(1/(1+exp(-x)),x,1,3)" [A21]="n_sum(log(1+x),x,1,3)"
  [A22]="n_sum(sin(x)*cos(x),x,1,3)" [A23]="n_sum(exp(-x),x,1,3)"
  [A24]="n_sum(sqrt(x^2+1),x,1,3)" [A25]="n_sum(gamma(x+1),x,1,3)"
  [A26]="n_sum(exp(sin(x)),x,1,3)" [A27]="n_sum(tanh(1+log(x)),x,1,3)"
  [A28]="n_sum(sin(cos(x)),x,1,3)" [A29]="n_sum(sqrt(exp(x)),x,1,3)"
  [A30]="n_product(sqrt(exp(x)),x,1,3)" [B1]="numv(coth(1))" [B2]="numv(sech(1))"
  [B3]="numv(csch(1))" [B4]="numv(arcsin(0.5))" [B5]="numv(arccos(0.5))"
  [B6]="numv(arctan(2))" [B7]="numv(gamma(0.5))" [B8]="numv(sqrt(2))"
  [B9]="numv(sin(cos(1)))" [B10]="numv(tanh(1+log(2)))"
)
timeout 120 wolframscript -f tmp/mutation/gt_ext.wls 2>/dev/null > tmp/mutation/gt_out.txt
fails=0; total=0
while read -r id gt _; do
  [ -z "$id" ] && continue
  total=$((total+1))
  out=$(./ui/build-adapter/smu_adapter.exe -c "${CMD[$id]}" 2>&1 | head -1)
  val=$(echo "$out" | grep -oE -- '-?[0-9]+\.?[0-9]*$' | head -1)
  gt=$(echo "$gt" | cut -d'`' -f1)
  if [ -z "$val" ]; then ok=FAIL; else
    ok=$(awk -v a="$val" -v b="$gt" 'BEGIN{d=a-b; if (d<0) d=-d; print (d>0.011?"FAIL":"ok")}')
  fi
  if [ "$ok" = FAIL ]; then fails=$((fails+1)); fi
  printf '%-4s %-42s adapter=%-12s gt=%-14s %s\n' "$id" "${CMD[$id]}" "$val" "$gt" "$ok"
done < tmp/mutation/gt_out.txt
echo "--- total=$total fails=$fails"
