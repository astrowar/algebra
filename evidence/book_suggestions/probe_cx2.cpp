#include <symmath/core/constants.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/algebra/complex.hpp>
#include <symmath/core/format.hpp>
#include <cstdio>
using namespace symmath;
int main(){
  Expression z = make_add({number(3), make_mul({number(4), imaginary_unit()})});
  printf("z      = %s\n", format(z).c_str());
  printf("conj z = %s\n", format(complex_conjugate(z)).c_str());
  printf("abs  z = %s\n", format(complex_abs(z)).c_str());
  Expression z2 = complex_number(number(1), number(1));
  printf("abs(1+i)= %s\n", format(complex_abs(z2)).c_str());
  Expression w = make_add({number(2), symbol("x")});
  printf("conj(2+x) = %s\n", format(complex_conjugate(w)).c_str());
  Expression p = make_pow(z, number(2));
  printf("conj(z^2) = %s\n", format(complex_conjugate(p)).c_str());
  return 0;
}