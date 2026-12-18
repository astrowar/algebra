// RED-first SPRINT-1: mede as AUSENCCIAS atuais (N1/N2/N10) e as costuras que ja existem.
#include <symmath/symmath.hpp>
#include <iostream>
#include <vector>
using namespace symmath;
int main() {
  Expression x = symbol("x"), y = symbol("y"), z = symbol("z");
  // --- costuras MEDIDAS funcionando (base pura sobre o que N1/N2 serao cosidas) ---
  Expression xy = make_mul({make_pow(x, number(2)), y});           // x^2*y
  std::cout << "seam differentiate(x^2*y,x) = " << format(differentiate(xy, x)) << "\n";
  std::vector<Expression> field{xy, make_mul({y, make_mul({x, x})})};
  DerivativeVectorResult dv = derive_vector(list(field), x);
  std::cout << "seam derive_vector complete=" << dv.complete() << " n=" << dv.derivatives.size() << "\n";
  Expression mp = mixed_partial_of(xy, {diff_var(x), diff_var(y)});
  std::cout << "seam mixed_partial_of head=" << node_type_name(mp.type()) << "\n";
  Expression f = xy;   // placeholder para as abscncias abaixo
  // --- AS ABSENCIAS: cada -DPROBE abaixo nao compila hoje (RED medido por arquivo .err.txt) ---
#ifdef PROBE_GRADIENT
  auto g = gradient(f, {diff_var(x), diff_var(y)}); (void)g;
#endif
#ifdef PROBE_JACOBIAN
  (void)jacobian(list(field), {diff_var(x), diff_var(y)});
#endif
#ifdef PROBE_HESSIAN
  (void)hessian(f, {diff_var(x), diff_var(y)});
#endif
#ifdef PROBE_DIVERGENCE
  (void)divergence(list(field), {diff_var(x), diff_var(y)});
#endif
#ifdef PROBE_CURL
  (void)curl(list(std::vector<Expression>{xy, y, z}), {diff_var(x), diff_var(y), diff_var(z)});
#endif
#ifdef PROBE_SCALAR_CURL
  (void)scalar_curl_2d(xy, y, x, y);
#endif
#ifdef PROBE_CRITICAL
  (void)classify_critical_point(f, Vector{number(0)}, {diff_var(x)});
#endif
  return 0;
}
