#include "probe_common.hpp"
using namespace probe;
int main(){
  const Expression x = X();
  Expression in = (pow(x,3) + number(2)*x + number(1)) / ((x-number(1))*(x-number(2))*(x+number(3)));
  printf("in   = %s\n", f(in).c_str());
  printf("apart= %s\n", f(apart(in)).c_str());
  // collect CL-02
  Expression e = number(2)*x*symbol("y") + number(5)*x + number(3)*symbol("y");
  printf("cl02 in   = %s\n", f(e).c_str());
  printf("cl02 apart= %s\n", f(collect(e, x)).c_str());
  return 0;
}
