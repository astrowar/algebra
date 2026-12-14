#include "probe_common.hpp"
using namespace probe;
int main(){
  const Expression x = X(), a = symbol("a");
  printf("simplify(2*sen^2 x)=%s\n", f(simplify(number(2)*sq(sin(x)))).c_str());
  printf("full_simp(2*sen^2 x)=%s\n", f(full_simplify(number(2)*sq(sin(x)))).c_str());
  auto r = apart_report(number(1)/(x-a), x);
  printf("AP-04b reason=%s failed=%d out=%s\n", r.reason?r.reason:"null", (int)r.failed(), f(r.expression).c_str());
  // three-term com make_add plano se disponivel? testar via operator mesmo
  printf("equivalent(2*sen^2, 1-cos2x)= %d\n", (int)equivalent(number(2)*sq(sin(x)), number(1)-cos(number(2)*x)));
  return 0;
}
