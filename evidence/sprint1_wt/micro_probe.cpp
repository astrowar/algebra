#include <symmath/symmath.hpp>
#include <symmath/calculus/vector_ops.hpp>
#include <symmath/core/failure_matrix.hpp>
#include <iostream>
using namespace symmath;
int main(){ setvbuf(stdout,nullptr,_IONBF,0);
  Expression x=symbol("x"), y=symbol("y");
  // g67 classify @(0,0)
  Expression g67 = make_mul({x, y, make_add({make_pow(x,number(2)), make_mul({number(-1),make_pow(y,number(2))})}), make_pow(make_add({make_pow(x,number(2)),make_pow(y,number(2))}), number(-1))});
  CriticalPointReport r = classify_critical_point(g67, Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
  std::cout << "CP67@0=" << critical_point_class_name(r.klass) << " val_null=" << r.value_at_point.is_null()
            << " Hrows=" << r.hessian_at_point.rows() << "\n";
  // abs: ausencia de dominio?
  Expression ax = make_fn(fn_kind_of("abs"), {x});
  GradientResult ga = gradient(ax, {diff_var(x)});
  std::cout << "GRAD-ABS complete=" << ga.complete() << " blocked=" << (ga.blocked_at?*ga.blocked_at:999)
            << " kind=" << failure_kind_name(ga.failure) << " reason=" << (ga.reason?ga.reason:"(null)") << "\n";
  // coeficiente racional exato: (3/2) x^2 y -> d/dx
  Expression fr = make_mul({rational(3,2), make_pow(x,number(2)), y});
  GradientResult gr = gradient(fr, {diff_var(x), diff_var(y)});
  std::cout << "GRAD-RAT comp1=" << format(gr.components[0]) << " comp2=" << format(gr.components[1]) << "\n";
  // ordem>1: f=x^3*y com diff_var(x,2) => componente de segunda ordem
  Expression h3 = make_mul({make_pow(x,number(3)), y});
  GradientResult go = gradient(h3, {diff_var(x, number(2)), diff_var(y)});
  std::cout << "GRAD-ORDER comp1=" << format(go.components[0]) << " complete=" << go.complete() << "\n";
  // matrix normativa lookup
  std::cout << "MATRIX-LIT " << (failure_matrix_lookup("vector_field_not_a_list")?"OK":"MISS")
            << (failure_matrix_lookup("curl_needs_3_vars")?"OK":"MISS")
            << (failure_matrix_lookup("hessian_symmetry_unchecked")?"OK":"MISS")
            
            
            << (failure_matrix_lookup("vector_field_length_mismatch")?"OK":"MISS")
            << (failure_matrix_lookup("vector_ops_empty_vars")?"OK":"MISS") << "\n";
  // 64 variaveis: estres de largura
  std::vector<DiffVar> many; Expression acc;
  for (int i=0;i<64;++i){ many.push_back(diff_var(symbol(("t"+std::to_string(i)).c_str()))); }
  Expression big; { std::vector<Expression> terms; for (int i=0;i<64;++i) terms.push_back(make_pow(symbol(("t"+std::to_string(i)).c_str()),number(2))); big = make_add(std::move(terms)); }
  auto t0=__builtin_expect(0,0);
  DiffVar arr[64];
  for (int i=0;i<64;++i) arr[i]=many[i];
  std::vector<DiffVar> mv(arr, arr+64); GradientResult gb = gradient(big, mv);
  std::cout << "GRAD-WIDE complete=" << gb.complete() << " n=" << gb.components.size() << "\n";
  // determinismo: duas chamadas identicas
  GradientResult g1 = gradient(fr, {diff_var(x), diff_var(y)});
  GradientResult g2 = gradient(fr, {diff_var(x), diff_var(y)});
  bool same = g1.components.size()==g2.components.size();
  for (std::size_t i=0;i<g1.components.size();++i) same = same && (format(g1.components[i])==format(g2.components[i]));
  std::cout << "DETERMINISTIC=" << same << "\n";
  // names
  std::cout << "NAMES " << hessian_certainty_name(HessianCertainty::VerifiedSymmetric) << "/"
            << hessian_certainty_name(HessianCertainty::ReportedUnverified) << " | "
            << critical_point_class_name(CriticalPointClass::StrictMin) << "/"
            << critical_point_class_name(CriticalPointClass::NotACriticalPoint) << "\n";
  return 0;
}
