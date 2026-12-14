#include "probe_common.hpp"
#include "internal/trig_identities.hpp"
using namespace probe;
int main(){
  const Expression x = X();
  CanonBudget b{4096};
  auto cand = [&](const Expression& e){
    CanonBudget bb{4096};
    auto c = symmath::trig_id_candidate(e, bb);
    return c ? f(*c) : std::string("<null>");
  };
  Expression s2 = sq(sin(x)), c2 = sq(cos(x)), t2 = sq(tan(x));
  Expression three_flat = s2 + c2 + t2;   // whatever builder does
  printf("three=%s\n", f(three_flat).c_str());
  printf("cand(three)=%s\n", cand(three_flat).c_str());
  printf("full_simp(three)=%s\n", f(full_simplify(three_flat)).c_str());
  Expression two = s2 + c2;
  printf("cand(two)=%s\n", cand(two).c_str());
  printf("simp(two)=%s\n", f(simplify(two)).c_str());
  // four-term com tan extra
  Expression four = s2 + c2 + t2 + symbol("w");
  printf("four=%s cand(four)=%s\n", f(four).c_str(), cand(four).c_str());
  printf("simp(four)=%s\n", f(full_simplify(four)).c_str());
  printf("format(number(-1))=%s\n", f(number(-1)).c_str());
  // three hiperbolic
  const Expression t = symbol("t");
  Expression h3 = sq(sinh(t)) + sq(cosh(t)) + sq(tanh(t));
  printf("h3=%s cand(h3)=%s\n", f(h3).c_str(), cand(h3).c_str());
  return 0;
}
