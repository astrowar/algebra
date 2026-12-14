#include "probe_common.hpp"
#include "internal/trig_identities.hpp"
using namespace probe;
int main(){
  const Expression t = symbol("t");
  const Expression c2 = sq(cosh(t)), s2 = sq(sinh(t));
  Expression e1 = number(0) - c2 + s2;      // -cosh^2 + sinh^2
  Expression e2 = s2 - c2;                  // sinh^2 - cosh^2
  Expression e3 = c2 - s2;                  // cosh^2 - sinh^2
  CanonBudget budget{4096};
  auto cand = [&](const Expression& e){
    CanonBudget b{4096};
    auto c = symmath::trig_id_candidate(e, b);
    return c ? f(*c) : std::string("<null>");
  };
  printf("e1=%s\n", f(e1).c_str());
  printf("e2=%s\n", f(e2).c_str());
  printf("e3=%s\n", f(e3).c_str());
  printf("cand(e1)=%s\n", cand(e1).c_str());
  printf("cand(e2)=%s\n", cand(e2).c_str());
  printf("cand(e3)=%s\n", cand(e3).c_str());
  printf("simplify(e1)=%s\n", f(simplify(e1)).c_str());
  printf("simplify(e2)=%s\n", f(simplify(e2)).c_str());
  printf("full_simplify(e1)=%s\n", f(full_simplify(e1)).c_str());
  printf("simp(e2+c2... skip)\n");
  // three-term hyper
  Expression e4 = s2 + c2 + pow(tanh(t),2);
  printf("cand(e4)=%s\n", cand(e4).c_str());
  printf("full_simp(e4)=%s\n", f(full_simplify(e4)).c_str());
  return 0;
}
