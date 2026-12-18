// GREEN pós-fix: as MESMAS sete faces do probe RED agora existem e respondem (canais completos
// ou recusas nomeadas — medição em green_all_out.txt).
#include <symmath/symmath.hpp>
#include <symmath/calculus/vector_ops.hpp>
#include <iostream>
#include <vector>
using namespace symmath;
int main(){ setvbuf(stdout,nullptr,_IONBF,0);
  Expression x=symbol("x"), y=symbol("y"), z=symbol("z");
  std::vector<Expression> field{make_mul({make_pow(x,number(2)),y}), make_mul({y,make_mul({x,x})})};
  GradientResult g = gradient(make_add({make_mul({make_pow(x,number(2)),y}), make_fn(FnKind::Sin,{make_mul({x,y})})}), {diff_var(x),diff_var(y)});
  JacobianResult j = jacobian(list(field), {diff_var(x),diff_var(y)});
  HessianResult h = hessian(make_add({make_mul({make_pow(x,number(3)),y}), make_pow(y,number(2))}), {diff_var(x),diff_var(y)});
  VectorFieldOutcome d = divergence(list(std::vector<Expression>{make_mul({y,symbol("z")}), make_mul({x,y}), make_mul({x,x})}), {diff_var(x),diff_var(y),diff_var(z)});
  VectorFieldOutcome c = curl(list(std::vector<Expression>{make_mul({number(-1),symbol("w"),y}), make_mul({symbol("w"),x}), number(0)}), {diff_var(x),diff_var(y),diff_var(z)});
  Expression s = scalar_curl_2d(make_pow(x,number(2)), make_pow(y,number(3)), x, y);
  CriticalPointReport cp = classify_critical_point(make_add({make_pow(x,number(2)),make_pow(y,number(2))}), Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
  std::cout << "gradient complete=" << g.complete()
            << " | jacobian complete=" << j.complete()
            << " | hessian=" << hessian_certainty_name(h.certainty)
            << " | divergence ok=" << d.ok()
            << " | curl ok=" << c.ok()
            << " | scalar_curl nulo=" << s.is_null()
            << " | critical=" << critical_point_class_name(cp.klass) << "\n";
  return (g.complete() && j.complete() && d.ok() && c.ok()) ? 0 : 1;
}
