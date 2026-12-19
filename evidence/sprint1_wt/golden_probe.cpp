#include <symmath/symmath.hpp>
#include <symmath/calculus/vector_ops.hpp>
#include <iostream>
using namespace symmath;
static Expression S(const char* n){ return symbol(n); }
static Expression L(std::initializer_list<Expression> l){ return list(l); }
static Expression P(Expression b, long long e){ return make_pow(b, number(e)); }
static Expression M(std::initializer_list<Expression> f){ return make_mul(std::vector<Expression>(f)); }
static Expression A(std::initializer_list<Expression> t){ return make_add(std::vector<Expression>(t)); }
int main(){
  Expression x=S("x"), y=S("y"), z=S("z"), w=S("w");
  // --- N1 gradient GT: Grad[x^2*y+Sin[x*y],{x,y}] = {2xy+y cos(xy), x^2+x cos(xy)}
  Expression f = A({M({P(x,2),y}), make_fn(FnKind::Sin,{M({x,y})})});
  GradientResult g1 = gradient(f, {diff_var(x), diff_var(y)});
  std::cout << "GRAD complete=" << g1.complete() << " n=" << g1.components.size() << "\n";
  for (auto& c : g1.components) std::cout << "  comp: " << format(c) << "\n";
  // --- jacobian GT: D[{x^2*y, x*y^2},{{x,y}}] = {{2xy,x^2},{y^2,2xy}}
  JacobianResult j1 = jacobian(L({M({P(x,2),y}), M({x,P(y,2)})}), {diff_var(x),diff_var(y)});
  std::cout << "JAC complete=" << j1.complete() << " rows=" << j1.jacobian.rows() << " cols=" << j1.jacobian.cols() << "\n";
  for (long long i=1;i<=j1.jacobian.rows();++i) for(long long k=1;k<=j1.jacobian.cols();++k) std::cout << "  [" << i << "," << k << "]=" << format(j1.jacobian.at(i,k)) << "\n";
  // campo escalar unico => linha unica
  JacobianResult j0 = jacobian(M({P(x,2),y}), {diff_var(x),diff_var(y)});
  std::cout << "JAC-ESCALAR complete=" << j0.complete() << " rows=" << j0.jacobian.rows() << " cols=" << j0.jacobian.cols() << "\n";
  // --- hessian GT Ex 6.1: h=x^3*y+y^2 -> [[6xy,3x^2],[3x^2,2]]
  Expression h = A({M({P(x,3),y}), P(y,2)});
  HessianResult hr = hessian(h, {diff_var(x),diff_var(y)});
  std::cout << "HESS certainty=" << hessian_certainty_name(hr.certainty) << " reason=" << (hr.reason?hr.reason:"(null)") << "\n";
  for (long long i=1;i<=hr.hessian.rows();++i) for(long long k=1;k<=hr.hessian.cols();++k) std::cout << "  [" << i << "," << k << "]=" << format(hr.hessian.at(i,k)) << "\n";
  Expression lap = A({hr.hessian.at(1,1), hr.hessian.at(2,2)});
  std::cout << "LAPF format=" << format(lap) << " equiv(2+6xy)=" << equivalent(expand(lap), expand(A({number(2),M({number(6),x,y})}))) << "\n";
  // Ex 6.7: g=xy(x^2-y^2)/(x^2+y^2) — como se comporta a simetria simbolica?
  // construcao correta: g = x*y*(x^2-y^2)*(x^2+y^2)^(-1)
  Expression g67 = make_mul({x, y, A({P(x,2), M({number(-1), P(y,2)})}), make_pow(A({P(x,2), P(y,2)}), number(-1))});
  HessianResult hg = hessian(g67, {diff_var(x), diff_var(y)});
  std::cout << "HESS67 failure=" << failure_kind_name(hg.failure) << " certainty=" << hessian_certainty_name(hg.certainty)
            << " reason=" << (hg.reason?hg.reason:"(null)") << " blocked-at-test skipped\n";
  if (hg.hessian.rows()==2) {
    std::cout << "  [1,2]=" << format(hg.hessian.at(1,2)) << "\n  [2,1]=" << format(hg.hessian.at(2,1)) << "\n";
    std::cout << "  equiv[1,2]==[2,1]? " << equivalent(expand(hg.hessian.at(1,2)), expand(hg.hessian.at(2,1))) << "\n";
  }
  // --- N2 divergence/curl GTs
  Expression F1 = L({M({y,z}), A({M({x,z}), M({number(2),y})}), M({x,y})});
  VectorFieldOutcome dv = divergence(F1, {diff_var(x),diff_var(y),diff_var(z)});
  std::cout << "DIV ok=" << dv.ok() << " val=" << (dv.value.empty()?std::string("(vazio)"):format(dv.value[0])) << "\n";
  Expression rot = L({M({number(-1),w,y}), M({w,x}), number(0)});
  VectorFieldOutcome cv = curl(rot, {diff_var(x),diff_var(y),diff_var(z)});
  std::cout << "CURL-ROT ok=" << cv.ok();
  for (auto& c : cv.value) std::cout << " | " << format(c);
  std::cout << "\n";
  VectorFieldOutcome cv1 = curl(F1, {diff_var(x),diff_var(y),diff_var(z)});
  std::cout << "CURL-F1 ok=" << cv1.ok();
  for (auto& c : cv1.value) std::cout << " | " << format(c);
  std::cout << "\n";
  VectorFieldOutcome dv3 = divergence(L({x,y,z}), {diff_var(x),diff_var(y),diff_var(z)});
  std::cout << "DIV-R3 val=" << (dv3.value.empty()?std::string("(vazio)"):format(dv3.value[0])) << "\n";
  Expression sc = scalar_curl_2d(P(x,2), P(y,3), x, y);
  std::cout << "SCURL2D p=x^2,q=y^3 => " << (sc.is_null()?std::string("(nula)"):format(sc)) << "\n";
  Expression sc2 = scalar_curl_2d(P(y,2), P(x,3), x, y);
  std::cout << "SCURL2D p=y^2,q=x^3 => " << (sc2.is_null()?std::string("(nula)"):format(sc2))
            << " equiv(3x^2-2y)=" << equivalent(expand(sc2), expand(A({M({number(3),P(x,2)}), M({number(-2),y})}))) << "\n";
  // --- N10 Ex 7.3: f = x^3 - 3x + y^3 - 3y; pontos (-1,-1),(1,1),(1,-1),(-1,1)
  Expression fc = A({P(x,3), M({number(-3),x}), P(y,3), M({number(-3),y})});
  for (auto px : {-1,1}) for (auto py : {-1,1}) {
    CriticalPointReport r = classify_critical_point(fc, Vector{number(px),number(py)}, {diff_var(x),diff_var(y)});
    std::cout << "CP73(" << px << "," << py << ")=" << critical_point_class_name(r.klass)
              << " val=" << format(r.value_at_point);
    if (!r.hessian_at_point.empty()) std::cout << " H=[" << format(r.hessian_at_point.at(1,1)) << "," << format(r.hessian_at_point.at(1,2)) << ";" << format(r.hessian_at_point.at(2,1)) << "," << format(r.hessian_at_point.at(2,2)) << "]";
    std::cout << "\n";
  }
  // sela xy@0; degenerados x^4+y^4, -x^4-y^4, x^4-y^4 @0; min/max quadraticos
  CriticalPointReport rs = classify_critical_point(M({x,y}), Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
  std::cout << "CP-SADDLE=" << critical_point_class_name(rs.klass) << " val=" << format(rs.value_at_point) << "\n";
  for (int t=0;t<3;++t) {
    Expression q = (t==0)? A({P(x,4),P(y,4)}) : (t==1)? M({number(-1),A({P(x,4),P(y,4)})}) : A({P(x,4),M({number(-1),P(y,4)})});
    CriticalPointReport rq = classify_critical_point(q, Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
    std::cout << "CP-DEGEN" << t << "=" << critical_point_class_name(rq.klass) << " val=" << format(rq.value_at_point) << "\n";
  }
  CriticalPointReport rmin = classify_critical_point(A({P(x,2),P(y,2)}), Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
  std::cout << "CP-MIN=" << critical_point_class_name(rmin.klass) << "\n";
  CriticalPointReport rmax = classify_critical_point(A({M({number(-1),P(x,2)}),M({number(-1),P(y,2)})}), Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
  std::cout << "CP-MAX=" << critical_point_class_name(rmax.klass) << "\n";
  CriticalPointReport rnc = classify_critical_point(A({P(x,2),y}), Vector{number(0),number(0)}, {diff_var(x),diff_var(y)});
  std::cout << "CP-NOTCRIT=" << critical_point_class_name(rnc.klass) << " val=" << format(rnc.value_at_point) << "\n";
  // recusas nomeadas
  VectorFieldOutcome bad = divergence(S("x"), {diff_var(x)});
  std::cout << "REJ-DIV-NOTLIST kind=" << failure_kind_name(bad.failure) << " reason=" << (bad.reason?bad.reason:"(null)") << "\n";
  VectorFieldOutcome bad2 = curl(L({number(1),number(2)}), {diff_var(x),diff_var(y)});
  std::cout << "REJ-CURL-2VARS kind=" << failure_kind_name(bad2.failure) << " reason=" << (bad2.reason?bad2.reason:"(null)") << "\n";
  GradientResult bad3 = gradient(L({x,y}), {diff_var(x)});
  std::cout << "REJ-GRAD-LIST kind=" << failure_kind_name(bad3.failure) << " reason=" << (bad3.reason?bad3.reason:"(null)") << "\n";
  GradientResult bad4 = gradient(x, {});
  std::cout << "REJ-EMPTYVARS kind=" << failure_kind_name(bad4.failure) << " reason=" << (bad4.reason?bad4.reason:"(null)") << "\n";
  try { classify_critical_point(fc, Vector{number(1)}, {diff_var(x),diff_var(y)}); std::cout << "REJ-DIMSEM-THROW: NAO LANROU\n"; }
  catch (const std::domain_error& e) { std::cout << "REJ-DIM throws domain_error\n"; }
  // ausencia honesta de componente: funcao do usuario sem definicao
  Expression u = custom_function(Identifier{"u"}, {x, y});
  GradientResult gu = gradient(u, {diff_var(x)});
  std::cout << "GRAD-USERFN complete=" << gu.complete() << " blocked_at=" << (gu.blocked_at?*gu.blocked_at:999)
            << " kind=" << failure_kind_name(gu.failure) << " reason=" << (gu.reason?gu.reason:"(null)") << "\n";
  return 0;
}
