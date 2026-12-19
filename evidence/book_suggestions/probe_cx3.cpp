#include <symmath/core/constants.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/algebra/complex.hpp>
#include <symmath/core/format.hpp>
#include <cstdio>
using namespace symmath;
int main(){
  Expression z = make_add({number(3), make_mul({number(4), imaginary_unit()})});
  printf("conj(3+4i)   = %s\n", format(complex_conjugate(z)).c_str());
  printf("conj(2)      = %s\n", format(complex_conjugate(number(2))).c_str());
  printf("conj(conj z) = %s\n", format(complex_conjugate(complex_conjugate(z))).c_str());
  Expression sum = make_add({complex_conjugate(z), number(1)});
  printf("conj(z)+1    = %s\n", format(sum).c_str());
  printf("abs_c(3+4i)  = %s\n", format(complex_abs(z)).c_str());
  Expression z2 = complex_number(number(1), number(1));
  printf("abs_c(1+i)   = %s\n", format(complex_abs(z2)).c_str());
  Expression z3 = make_add({number(-1), make_mul({number(2), imaginary_unit()})});
  printf("conj(-1+2i)  = %s\n", format(complex_conjugate(z3)).c_str());
  printf("abs_c(-1+2i) = %s\n", format(complex_abs(z3)).c_str());
  return 0;
}