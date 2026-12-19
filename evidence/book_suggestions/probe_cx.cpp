#include <symmath/core/expression.hpp>
#include <symmath/algebra/complex.hpp>
#include <symmath/core/format.hpp>
#include <cstdio>
using namespace symmath;
int main(){
  Expression three(number(3)), four(number(4)), im(symbol("i"));
  Expression z = make_add({three, make_mul({four, im})});
  printf("z = %s\n", format(z).c_str());
  Expression c = complex_conjugate(z);
  printf("conj = %s\n", format(c).c_str());
  Expression a = complex_abs(z);
  printf("abs = %s\n", format(a).c_str());
  Expression r = complex_conjugate(make_add({number(2), symbol("x")}));
  printf("conj(2+x) = %s\n", format(r).c_str());
  return 0;
}
