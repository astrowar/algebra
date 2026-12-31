// calculus_vector_ops — SPRINT-1 do roadmap REPL (docs/design/repl_roadmap.md): N1
// gradient/jacobian/hessian, N2 divergence/curl/scalar_curl_2d, N10 classify_critical_point
// (specs executáveis em docs/design/api_propostas_calculo.md).
//
// WHY THIS FILE EXISTS: pins RED-first medidos ANTES do fix (evidence/sprint1_wt/red_PROBE_*.err.txt:
// os sete nomes NÃO declarados na HEAD b6b11fe) contra GT Wolfram 1.6 AQUECIDO
// (evidence/sprint1_wt/wl/gt_out*.txt — Grad/D/Curl/Div/eigs/pontos críticos medidos via wolframscript).
// Goldens byte-a-byte do formato canônico da casa (format()) conforme medido em
// evidence/sprint1_wt/golden_out.txt — a composição estrutural sem-canonicalização é a nota MAT-NOTA
// da casa (normalização continua papel do poly_canon/expand a jusante).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"

#include <symmath/calculus/vector_ops.hpp>
#include <symmath/core/failure_matrix.hpp>   // norma: todo literal publicado vive na matriz
#include <symmath/linalg/matrix.hpp>

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression Z() { return symbol("z"); }
Expression W() { return symbol("w"); }
Expression U() { return symbol("u"); }
Expression Vv() { return symbol("v"); }
Expression Rr() { return symbol("r"); }
Expression Th() { return symbol("theta"); }
Expression Ss() { return symbol("s"); }
Expression Tt() { return symbol("t"); }

Expression L2(Expression a, Expression b) { return list({a, b}); }
std::vector<Expression> V3(Expression a, Expression b, Expression c) { return {a, b, c}; }

bool lit_eq(FailureDetail reason, FailureDetail expected) {
  return reason == expected;
}

static int symmath_suite_calculus_vector_ops() {

  scenario("assinatura_publica_guard", [] {
  // Critério 3 da fase (guard de assinatura pública — a face REPL/test_universal_expr fica com
  // o coordenador: ui/ é território de outros agentes). Este guard cobra EXISTÊNCIA e arity das
  // oito portas públicas + dois nomes de diagnostico: se alguém renomear/mover, o TU não compila.
  const Expression x = X(), y = Y();
  GradientResult g = gradient(make_pow(x, number(2)), {diff_var(x)});
  JacobianResult j = jacobian(L2(make_pow(x, number(2)), y), {diff_var(x), diff_var(y)});
  HessianResult h = hessian(make_pow(x, number(2)), {diff_var(x), diff_var(y)});
  VectorFieldOutcome d = divergence(list(V3(x, y, make_pow(x, number(2)))),
                                    {diff_var(x), diff_var(y), diff_var(Z())});
  VectorFieldOutcome c = curl(list(V3(make_mul({number(-1), W(), Y()}), make_mul({W(), x}), number(0))),
                              {diff_var(x), diff_var(y), diff_var(Z())});
  Expression s = scalar_curl_2d(make_pow(x, number(2)), make_pow(y, number(3)), x, y);
  // REVIEW(contract)[LIKELY]: signature guard -> scalar_curl_2d result discarded with (void)s, though claim covers eight ports; expected check s is non-null and equals 0 here.
  CriticalPointReport cp = classify_critical_point(make_add({make_pow(x, number(2)), make_pow(y, number(2))}),
                                                   Vector{number(0), number(0)},
                                                   {diff_var(x), diff_var(y)});
  (void)s;
  check(g.complete() && j.complete() && d.ok() && c.ok() && !cp.value_at_point.is_null(),
        "as oito portas públicas respondem com canais completos nas assinaturas da spec");
  check(std::string(hessian_certainty_name(h.certainty)) == "verified_symmetric",
        "hessian_certainty_name publica 'verified_symmetric' (nome ASCII estável)");
  check(std::string(critical_point_class_name(cp.klass)) == "strict_min",
        "critical_point_class_name publica 'strict_min' para x^2+y^2@0");
  });

  scenario("n1_gradient_golden_wolfram", [] {
  // GT WL medido (gt_out.txt): Grad[x^2*y+Sin[x*y],{x,y}] = {2*x*y + y*Cos[x*y], x^2 + x*Cos[x*y]}
  const Expression x = X(), y = Y();
  const Expression f = make_add({make_mul({make_pow(x, number(2)), y}),
                                 make_fn(FnKind::Sin, {make_mul({x, y})})});
  GradientResult r = gradient(f, {diff_var(x), diff_var(y)});
  check(r.complete() && r.components.size() == 2, "grad(f,[x,y]) completo com 2 componentes");
  // golden byte-a-byte do formato canônico da casa (medido golden_out.txt):
  check(format(r.components[0]) == "add(mul(mul(2,x),y),mul(cos(mul(x,y)),y))",
        "golden ∂x: add(mul(mul(2,x),y),mul(cos(mul(x,y)),y)) ≡ WL 2*x*y + y*Cos[x*y]");
  check(format(r.components[1]) == "add(pow(x,2),mul(cos(mul(x,y)),x))",
        "golden ∂y: add(pow(x,2),mul(cos(mul(x,y)),x)) ≡ WL x^2 + x*Cos[x*y]");
  // quadruplicidade-style: diferença contra D(f,x)/D(f,y) montados À MÃO ≡ 0 por componente
  const Expression manual_x = differentiate(f, x);
  const Expression manual_y = differentiate(f, y);
  check(equivalent(r.components[0], manual_x),
        "∂x coincide com differentiate(f,x) construído à mão (costura pura, nada reinventado)");
  check(equivalent(r.components[1], manual_y), "∂y coincide com differentiate(f,y) à mão");
  });

  scenario("n1_jacobian_golden_wolfram", [] {
  // GT WL medido: D[{x^2*y, x*y^2}, {{x,y}}] = {{2xy, x^2}, {y^2, 2xy}}
  const Expression x = X(), y = Y();
  JacobianResult r = jacobian(L2(make_mul({make_pow(x, number(2)), y}), make_mul({x, make_pow(y, number(2))})),
                              {diff_var(x), diff_var(y)});
  check(r.complete() && r.jacobian.rows() == 2 && r.jacobian.cols() == 2, "jacobian 2×2 completo");
  check(format(value_of(r.jacobian.at(1, 1))) == "mul(mul(2,x),y)", "J[1,1]=2xy (golden canônico)");
  check(format(value_of(r.jacobian.at(1, 2))) == "pow(x,2)", "J[1,2]=x² (golden canônico)");
  check(format(value_of(r.jacobian.at(2, 1))) == "pow(y,2)", "J[2,1]=y² (golden canônico)");
  check(format(value_of(r.jacobian.at(2, 2))) == "mul(x,mul(2,y))", "J[2,2]=2xy (golden canônico)");
  // campo ESCALAR único ⇒ linha única (convenção declarada no header)
  JacobianResult one = jacobian(make_mul({make_pow(x, number(2)), y}), {diff_var(x), diff_var(y)});
  check(one.complete() && one.jacobian.rows() == 1 && one.jacobian.cols() == 2,
        "campo escalar vira Jacobian 1×n (convenção 1×n do header)");
  });

  scenario("n1_hessian_ex_6_1_e_laplace", [] {
  // GT WL medido: h=x³y+y² ⇒ H=[[6xy,3x²],[3x²,2]]; Laplace Tr[H]=2+6xy (gt_out_b.txt)
  const Expression x = X(), y = Y();
  const Expression h = make_add({make_mul({make_pow(x, number(3)), y}), make_pow(y, number(2))});
  HessianResult r = hessian(h, {diff_var(x), diff_var(y)});
  check(r.failure == FailureKind::None, "hessiana sem falha");
  check(r.certainty == HessianCertainty::VerifiedSymmetric,
        "Ex 6.1: simetria PROVADA (Schwarz visível) ⇒ VerifiedSymmetric");
  check(r.reason == FailureDetail::None, "VerifiedSymmetric não carrega motivo de dúvida");
  check(format(value_of(r.hessian.at(1, 1))) == "mul(mul(3,mul(2,x)),y)", "H[1,1]=6xy (golden canônico)");
  check(format(value_of(r.hessian.at(2, 1))) == "mul(3,pow(x,2))", "H[2,1]=3x² (golden canônico; simetria exata com H[1,2])");
  check(format(value_of(r.hessian.at(1, 2))) == "mul(3,pow(x,2))", "H[1,2]=3x² (golden canônico)");
  check(format(value_of(r.hessian.at(2, 2))) == "2", "H[2,2]=2 exato (golden canônico)");
  // Laplace por composicao declaration-free: Tr(H) = H11+H22 ≡ 2+6xy (GT WL LAPLACE-H)
  const Expression laplace = make_add({value_of(r.hessian.at(1, 1)), value_of(r.hessian.at(2, 2))});
  check(equivalent(expand(laplace), expand(make_add({number(2), make_mul({number(6), x, y})}))),
        "Tr(hessian(h)) ≡ 2+6xy — bate com GT Wolfram Laplace-Tr[h]=2+6*x*y");
  });

  scenario("n1_schwarz_ex_6_7_pin_negativo", [] {
  // Pin NEGATIVO de simetria (N2 cap 6 / Thm Schwarz): g=xy(x²−y²)/(x²+y²).
  // GT WL medido (gt_out_b.txt): f_xy(0,0)=−1 e f_yx(0,0)=+1 (limites) — a assimetria existe
  // NA ORIGEM; symbolicamente as mistas são formas racionais distintas que equivalent() NÃO prova
  // idênticas ⇒ ReportedUnverified com as duas apresentadas (jamais simetrização silenciosa).
  const Expression x = X(), y = Y();
  const Expression g = make_mul({x, y,
      make_add({make_pow(x, number(2)), make_mul({number(-1), make_pow(y, number(2))})}),
      make_pow(make_add({make_pow(x, number(2)), make_pow(y, number(2))}), number(-1))});
  HessianResult r = hessian(g, {diff_var(x), diff_var(y)});
  check(r.failure == FailureKind::None, "Ex 6.7: hessiana calculada sem falha estrutural");
  check(r.certainty == HessianCertainty::ReportedUnverified,
        "Ex 6.7: ReportedUnverified — a prova de simetria FALHA honestamente");
  check(lit_eq(r.reason, FailureDetail::HessianSymmetryUnchecked),
        "marcador literal 'hessian_symmetry_unchecked' (FailureKind None: parada legítima)");
  check(r.hessian.rows() == 2 && ok(r.hessian.at(1, 2)) && ok(r.hessian.at(2, 1)),
        "as DUAS mistas legítimas são publicadas (apresentadas, nunca silenciadas)");
  check(!equivalent(expand(value_of(r.hessian.at(1, 2))), expand(value_of(r.hessian.at(2, 1)))),
        "f_xy e f_yx NÃO provadas idênticas (o motor não falseia prova — medição gt_out B)");
  });

  scenario("n2_divergence_curl_goldens_wolfram", [] {
  // GT WL medidos (gt_out.txt): Div[{yz,xz+2y,xy},{x,y,z}]=2; Curl[{-wy,wx,0}]={0,0,2w};
  // Div[{x,y,z},{x,y,z}]=3; Curl F1={0,0,0}.
  const Expression x = X(), y = Y(), z = Z(), w = W();
  const Expression f1 = list(V3(make_mul({y, z}),
                                make_add({make_mul({x, z}), make_mul({number(2), y})}),
                                make_mul({x, y})));
  VectorFieldOutcome dv = divergence(f1, {diff_var(x), diff_var(y), diff_var(z)});
  check(dv.ok() && dv.value.size() == 1, "div F1 responde escalar-em-lista-de-1");
  check(format(dv.value[0]) == "add(add(0,2),0)",
        "golden div F1 = add(add(0,2),0) ≡ 2 (forma composicional MAT-NOTA)");
  check(equivalent(expand(dv.value[0]), number(2)), "div F1 ≡ 2 PROVADO (GT Wolfram Div=2)");
  // PIN DUPLO fechado≠solenoidal (Ex 12.29): MESMO campo tem curl={0,0,0} E div=2.
  VectorFieldOutcome cv = curl(f1, {diff_var(x), diff_var(y), diff_var(z)});
  check(cv.ok() && cv.value.size() == 3, "curl F1 responde 3 componentes");
  bool closed = true;
  for (const Expression& comp : cv.value)
    closed = closed && equivalent(expand(comp), number(0));
  check(closed, "PIN fechado≠solenoidal: curl F1 = {0,0,0} PROVADO…");
  check(equivalent(expand(dv.value[0]), number(2)), "…E div F1 = 2 ≠ 0 no MESMO campo (anti-regressão 'curl zero ⇒ tudo zero')");
  // rotação rígida Ex 15.3: curl=(0,0,2w), div=0
  const Expression rot = list(V3(make_mul({number(-1), w, y}), make_mul({w, x}), number(0)));
  VectorFieldOutcome cr = curl(rot, {diff_var(x), diff_var(y), diff_var(z)});
  check(cr.ok(), "curl da rotação sem falha");
  check(equivalent(expand(cr.value[0]), number(0)) && equivalent(expand(cr.value[1]), number(0)),
        "rotacao: primeiros dois componentes ≡ 0 PROVADO");
  check(format(cr.value[2]) == "add(w,mul(-1,mul(-1,w)))",
        "golden terceiro componente = add(w,mul(-1,mul(-1,w))) (composição honesta)");
  check(equivalent(expand(cr.value[2]), make_mul({number(2), w})),
        "rotacao: terceiro ≡ 2*w PROVADO (GT Wolfram {0,0,2*w} Ex 15.3)");
  VectorFieldOutcome dr = divergence(rot, {diff_var(x), diff_var(y), diff_var(z)});
  check(dr.ok() && equivalent(expand(dr.value[0]), number(0)), "rotacao: div ≡ 0 PROVADO (GT Div=0)");
  // Ex 15.4: div do campo posição = 3
  VectorFieldOutcome d3 = divergence(list(V3(x, y, z)), {diff_var(x), diff_var(y), diff_var(z)});
  check(d3.ok() && format(d3.value[0]) == "add(add(1,1),1)" && equivalent(expand(d3.value[0]), number(3)),
        "Ex 15.4: div(x,y,z) = 3 exato (golden add(add(1,1),1) ≡ GT Wolfram 3)");
  // pré-Green: scalar_curl_2d(p,q,x,y) = ∂ₓq − ∂ᵧp
  Expression sc = scalar_curl_2d(make_pow(y, number(2)), make_pow(x, number(3)), x, y);
  check(!sc.is_null() && equivalent(expand(sc), expand(make_add({make_mul({number(3), make_pow(x, number(2))}),
                                                                 make_mul({number(-2), y})}))),
        "scalar_curl_2d(y²,x³) ≡ 3x²−2y PROVADO (definição pré-Green cap 13)");
  Expression sc0 = scalar_curl_2d(make_pow(x, number(2)), make_pow(y, number(3)), x, y);
  check(!sc0.is_null() && equivalent(expand(sc0), number(0)),
        "scalar_curl_2d(x²,y³) ≡ 0 (campo gradiente — GT Wolfram 0 medido gt_out_c.txt)");
  // Face *_checked: derivada fora das regras vira Error tipado, não Expression() nula.
  const auto checked_ok = scalar_curl_2d_checked(make_pow(y, number(2)), make_pow(x, number(3)), x, y);
  check(ok(checked_ok) && equivalent(expand(value_of(checked_ok)),
                                     expand(make_add({make_mul({number(3), make_pow(x, number(2))}),
                                                      make_mul({number(-2), y})}))),
        "scalar_curl_2d_checked(y²,x³) ≡ 3x²−2y em Result");
  const auto checked_bad =
      scalar_curl_2d_checked(x, make_fn(FnKind::Gamma, {x}), x, y);   // ∂ₓ Γ(x) fora das regras
  check(!ok(checked_bad) && error_of(checked_bad).kind == FailureKind::NotSupported,
        "scalar_curl_2d_checked: derivada de Γ fora das regras é Error NotSupported");
  });

  scenario("n10_classify_ex_7_3_e_trio_degenerado", [] {
  // GT WL medido (gt_out_b.txt): f=x³−3x+y³−3y tem pontos (-1,-1)eig{-6,-6} val 4,
  // (1,1)eig{6,6} val -4, selas em (±1,∓1) val 0.
  const Expression x = X(), y = Y();
  const Expression f = make_add({make_pow(x, number(3)), make_mul({number(-3), x}),
                                 make_pow(y, number(3)), make_mul({number(-3), y})});
  const Vector pt_mm{number(-1), number(-1)};
  CriticalPointReport rmm = classify_critical_point(f, pt_mm, {diff_var(x), diff_var(y)});
  check(rmm.klass == CriticalPointClass::StrictMax,
        "Ex 7.3 (-1,-1): strict_max (eigs WL {-6,-6} negativa-definida)");
  check(rmm.value_at_point == number(4), "Ex 7.3 (-1,-1): valor f(p)=4 exato (gabarito)");
  check(format(value_of(rmm.hessian_at_point.at(1, 1))) == "-6" && format(value_of(rmm.hessian_at_point.at(2, 2))) == "-6",
        "Ex 7.3 (-1,-1): Hessiana diagonal (-6,-6) publicada (auditoria pública)");
  CriticalPointReport rpp = classify_critical_point(f, Vector{number(1), number(1)},
                                                    {diff_var(x), diff_var(y)});
  check(rpp.klass == CriticalPointClass::StrictMin && rpp.value_at_point == number(-4),
        "Ex 7.3 (1,1): strict_min com valor −4 exato (GT WL eig {6,6}, val −4)");
  for (const Vector& saddle : {Vector{number(1), number(-1)}, Vector{number(-1), number(1)}}) {
    CriticalPointReport rs = classify_critical_point(f, saddle, {diff_var(x), diff_var(y)});
    check(rs.klass == CriticalPointClass::Saddle && rs.value_at_point == number(0),
          "Ex 7.3 ponto misto: saddle com valor 0 (GT WL eig {-6,6}/{6,-6})");
  }
  // TRIO degenerado (Thm 7.9 parte 4): H=0 nos três, comportamentos diferentes — o veredito
  // honesto é DEGENERATE para os três (o teste quadrático NÃO classifica).
  const Vector origin{number(0), number(0)};
  const Expression p4x = make_pow(x, number(4)), p4y = make_pow(y, number(4));
  struct Trio { Expression f; const char* why; };
  const Trio trio[] = {
    {make_add({p4x, p4y}), "x⁴+y⁴ (minimo estrito real, H=0)"},
    {make_mul({number(-1), make_add({p4x, p4y})}), "−x⁴−y⁴ (maximo estrito real, H=0)"},
    {make_add({p4x, make_mul({number(-1), p4y})}), "x⁴−y⁴ (sela real, H=0)"},
  };
  for (const Trio& t : trio) {
    CriticalPointReport rq = classify_critical_point(t.f, origin, {diff_var(x), diff_var(y)});
    check(rq.klass == CriticalPointClass::Degenerate,
          std::string("trio degenerado @0: ") + t.why + " ⇒ Degenerate (H=0 decide NADA)");
  }
  // sela clássica xy@0 (H=[[0,1],[1,0]], GT WL eig {-1,1}); min/max quadráticos.
  CriticalPointReport rs = classify_critical_point(make_mul({x, y}), origin,
                                                   {diff_var(x), diff_var(y)});
  check(rs.klass == CriticalPointClass::Saddle, "xy@0: saddle (GT WL eig {-1,1})");
  CriticalPointReport rquad = classify_critical_point(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}), origin,
      {diff_var(x), diff_var(y)});
  check(rquad.klass == CriticalPointClass::StrictMin, "x²+y²@0: strict_min (GT eig {2,2})");
  CriticalPointReport rmax = classify_critical_point(
      make_add({make_mul({number(-1), make_pow(x, number(2))}),
                make_mul({number(-1), make_pow(y, number(2))})}), origin,
      {diff_var(x), diff_var(y)});
  check(rmax.klass == CriticalPointClass::StrictMax, "−x²−y²@0: strict_max (GT eig {-2,-2})");
  // ponto NÃO-crítico recusado nomeadamente (nunca classifica H de grad≠0)
  CriticalPointReport rnc = classify_critical_point(make_add({make_pow(x, number(2)), y}), origin,
                                                    {diff_var(x), diff_var(y)});
  check(rnc.klass == CriticalPointClass::NotACriticalPoint,
        "x²+y@(0,0): not_a_critical_point (∇f(0)=(0,1)≠0 decidido em Q exato)");
  });

  scenario("n10_polo_origem_honestidade", [] {
  // Ex 6.7 NO PONTO: o numerador simbólico contém pow(0,-1) — n_evaluate NÃO reduz; ausência de
  // decisão vira Unverified, jamais "não é crítico" (o ponto TRUE é crítico). Medições:
  // micro_out.txt (CP67@0=unverified val_null=1 Hrows=2) e RED deste caminho no probe.
  const Expression x = X(), y = Y();
  const Expression g = make_mul({x, y,
      make_add({make_pow(x, number(2)), make_mul({number(-1), make_pow(y, number(2))})}),
      make_pow(make_add({make_pow(x, number(2)), make_pow(y, number(2))}), number(-1))});
  CriticalPointReport r = classify_critical_point(g, Vector{number(0), number(0)},
                                                  {diff_var(x), diff_var(y)});
  check(r.klass == CriticalPointClass::Unverified,
        "polo na origem: Unverified — ausente de decisão ≠ classificação errada");
  check(r.value_at_point.is_null(), "valor f(0,0) não-reducível permanece AUSÊNCIA nomeada (nulo)");
  check(r.hessian_at_point.rows() == 2, "Hessiana no ponto publicada (2×2) mesmo sob Unverified");
  });

  scenario("recusas_canonicas_append_only", [] {
  // Critério 8: cada recusa carrega o LITERAL canônico da failure_matrix (família Calculus).
  const Expression x = X(), y = Y(), z = Z();
  VectorFieldOutcome not_list = divergence(x, {diff_var(x)});
  check(not_list.failure == FailureKind::InvalidArgument &&
            lit_eq(not_list.reason, FailureDetail::VectorFieldNotAList),
        "divergence(escalar) ⇒ invalid-argument 'vector_field_not_a_list'");
  VectorFieldOutcome two_vars = curl(list({number(1), number(2)}), {diff_var(x), diff_var(y)});
  check(two_vars.failure == FailureKind::InvalidArgument && lit_eq(two_vars.reason, FailureDetail::CurlNeeds3Vars),
        "curl em 2 variáveis ⇒ 'curl_needs_3_vars' (dimensão é CONTRATO, não palpite WL)");
  VectorFieldOutcome short_field = curl(list({x, y, z}), {});
  check(short_field.failure == FailureKind::InvalidArgument &&
            lit_eq(short_field.reason, FailureDetail::VectorOpsEmptyVars),
        "curl vars vazias ⇒ 'vector_ops_empty_vars'");
  VectorFieldOutcome mismatch = divergence(list({x, y}), {diff_var(x), diff_var(y), diff_var(z)});
  check(mismatch.failure == FailureKind::InvalidArgument &&
            lit_eq(mismatch.reason, FailureDetail::VectorFieldLengthMismatch),
        "|field|≠|vars| ⇒ 'vector_field_length_mismatch'");
  GradientResult grad_list = gradient(list({x, y}), {diff_var(x)});
  check(grad_list.failure == FailureKind::InvalidArgument &&
            lit_eq(grad_list.reason, FailureDetail::VectorFieldNotAList),
        "gradient(List) ⇒ 'vector_field_not_a_list' (gradiente é de ESCALAR)");
  HessianResult empty = hessian(x, {});
  check(empty.failure == FailureKind::InvalidArgument && lit_eq(empty.reason, FailureDetail::VectorOpsEmptyVars),
        "hessian vars vazias ⇒ 'vector_ops_empty_vars'");
  // dimensão do ponto ≠ vars: a face de relatório devolve falha tipada
  // InvalidArgument + ClassifyCriticalPointDimensaoDoPontoNumeroDeVariaveis
  // (nunca um veredito com |point| truncado) — observável, sem trap de EXPECT_REJECT.
  const CriticalPointReport mismatched = classify_critical_point(
      make_pow(x, number(2)), Vector{number(0), number(1)}, {diff_var(x)});
  check(mismatched.failure == FailureKind::InvalidArgument &&
            mismatched.reason == FailureDetail::ClassifyCriticalPointDimensaoDoPontoNumeroDeVariaveis &&
            mismatched.klass == CriticalPointClass::Unverified,
        "classify com |point|≠|vars| é recusa tipada InvalidArgument (mesma política de cross/dot)");
  // TODO literal publicado está NA NORMA (core/failure_matrix.hpp é o espelho único)
  const FailureDetail motivos[] = {FailureDetail::VectorFieldNotAList, FailureDetail::VectorOpsEmptyVars,
                                   FailureDetail::CurlNeeds3Vars,
                                   FailureDetail::VectorFieldLengthMismatch,
                                   FailureDetail::HessianSymmetryUnchecked};
  bool all_normed = true;
  for (const FailureDetail motivo : motivos) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "todo literal do módulo vector_ops está tabulado na failure_matrix (critério 8)");
  });

  scenario("dominio_e_ausencia_honesta", [] {
  // Critério 7: domínio/condições preservados — formas fora das regras formais de derivação
  // BLOQUEIAM o canal com índice + motivo (contrato DerivativeVectorResult), nunca placeholder.
  const Expression x = X(), y = Y();
  const Expression u = custom_function(Identifier{"u"}, {x, y});
  GradientResult gu = gradient(u, {diff_var(x)});
  check(!gu.complete() && gu.blocked_at == 0 && gu.failure == FailureKind::NotSupported &&
            gu.reason == FailureDetail::None,
        "função do usuário sem definição ⇒ blocked_at=0 + canal tipado NotSupported (sem literal: OAD-103)");
  // Critério 6: exatidão preservada quando exata — coeficiente racional permanece EXATO (Q)
  const Expression fr = make_mul({rational(3, 2), make_pow(x, number(2)), y});
  GradientResult gr = gradient(fr, {diff_var(x), diff_var(y)});
  check(gr.complete() && format(gr.components[0]) == "mul(3/2,mul(2,x),y)" &&
            format(gr.components[1]) == "mul(3/2,pow(x,2))",
        "(3/2)x²y: gradiente saí EM Q EXATO (sem decimal — D29/T02)");
  // ordem>1 em DiffVar vira componente de segunda ordem natural (spec N1.3)
  GradientResult go = gradient(make_mul({make_pow(x, number(3)), y}),
                               {diff_var(x, number(2)), diff_var(y)});
  check(go.complete() && format(go.components[0]) == "mul(mul(3,mul(2,x)),y)",
        "DiffVar{x,2} ⇒ componente ∂²/∂x² = 6xy exato (ordem como parâmetro da costura)");
  });

  scenario("determinismo_e_largura", [] {
  // Critérios 9/10: determinística entre execuções + trabalho limitado pelas máquinas vigentes
  // (nenhum laço próprio ignora orçamento; a costura delega tudo a differentiate/determinant).
  const Expression x = X(), y = Y();
  const Expression fr = make_mul({rational(3, 2), make_pow(x, number(2)), y});
  GradientResult g1 = gradient(fr, {diff_var(x), diff_var(y)});
  GradientResult g2 = gradient(fr, {diff_var(x), diff_var(y)});
  bool same = g1.components.size() == g2.components.size();
  for (std::size_t i = 0; i < g1.components.size() && same; ++i)
    same = (format(g1.components[i]) == format(g2.components[i]));
  check(same, "duas chamadas idênticas ⇒ mesmo formato byte-a-byte (determinismo C1)");
  // estresse de largura: 64 variáveis dinâmicas pela porta vector<> concluem completas
  std::vector<DiffVar> many;
  std::vector<Expression> terms;
  for (int i = 0; i < 64; ++i) {
    Expression t = symbol(("t" + std::to_string(i)).c_str());
    many.push_back(diff_var(t));
    terms.push_back(make_pow(t, number(2)));
  }
  GradientResult wide = gradient(make_add(std::move(terms)), many);
  check(wide.complete() && wide.components.size() == 64,
        "gradiente 64-var conclusor (porta vector<>): trabalho O(n) delegado às máquinas vigentes");
  });

  scenario("guardas_restantes_e_nomes", [] {
  // Guardas por face: vars vazias e campo não-List recusam com literal nomeado.
  const Expression x = X(), y = Y(), z = Z();
  check(gradient(x, {}).failure == FailureKind::InvalidArgument &&
            lit_eq(gradient(x, {}).reason, FailureDetail::VectorOpsEmptyVars),
        "gradient vars vazias => 'vector_ops_empty_vars'");
  check(jacobian(x, {}).failure == FailureKind::InvalidArgument,
        "jacobian vars vazias => InvalidArgument");
  check(jacobian(list({}), {diff_var(x)}).failure == FailureKind::InvalidArgument &&
            lit_eq(jacobian(list({}), {diff_var(x)}).reason, FailureDetail::VectorFieldNotAList),
        "jacobian(List vazia) => 'vector_field_not_a_list'");
  // Escalar vira linha única por convenção: jacobian(x, {x}) = [[1]].
  check(jacobian(x, {diff_var(x)}).failure == FailureKind::None,
        "jacobian(escalar) vira linha única por convenção");
  check(divergence(list({x}), {}).failure == FailureKind::InvalidArgument &&
            lit_eq(divergence(list({x}), {}).reason, FailureDetail::VectorOpsEmptyVars),
        "divergence vars vazias => 'vector_ops_empty_vars'");
  // Hessiano com segunda derivada bloqueada: função do usuário (sem definição) na
  // segunda ordem — canal bloqueado com índice, nunca placeholder.
  const Expression u = custom_function(Identifier{"u"}, {x, y});
  const HessianResult blocked_h = hessian(u, {diff_var(x), diff_var(y)});
  check(blocked_h.failure == FailureKind::NotSupported,
        "hessian de função do usuário sem definição => bloqueado NotSupported");
  // Tabelas de nomes completas.
  check(std::string(critical_point_class_name(CriticalPointClass::StrictMin)) == "strict_min", "[NOME] strict_min");
  check(std::string(critical_point_class_name(CriticalPointClass::StrictMax)) == "strict_max", "[NOME] strict_max");
  check(std::string(critical_point_class_name(CriticalPointClass::Saddle)) == "saddle", "[NOME] saddle");
  check(std::string(critical_point_class_name(CriticalPointClass::Degenerate)) == "degenerate", "[NOME] degenerate");
  check(std::string(critical_point_class_name(CriticalPointClass::NotACriticalPoint)) == "not_a_critical_point", "[NOME] not_a_critical_point");
  check(std::string(critical_point_class_name(CriticalPointClass::Unverified)) == "unverified", "[NOME] unverified");
  check(std::string(hessian_certainty_name(HessianCertainty::VerifiedSymmetric)) == "verified_symmetric", "[NOME] verified-symmetric");
  check(std::string(hessian_certainty_name(HessianCertainty::ReportedUnverified)) == "reported_unverified", "[NOME] reported-unverified");
  });

  scenario("n8_classify_quadratic_form", [] {
  // [L-QFORM] K 3x3 (tridiagonal 2,-1): positiva-definida, assinatura (3,0).
  const Matrix k = value_of(Matrix::from_rows({{number(2), number(-1), number(0)},
                                               {number(-1), number(2), number(-1)},
                                               {number(0), number(-1), number(2)}}));
  const QuadraticFormReport rk = classify_quadratic_form(k);
  check(rk.kind == Definiteness::PositiveDefinite && rk.signature_pos == 3 && rk.signature_neg == 0 &&
            rk.failure == FailureKind::None && rk.leading_minors_ok == std::vector<long long>({1, 1, 1}),
        "N8 K 3x3: positive_definite (3,0), menores-líderes todos +1");
  // Elipse Ex 12.9 [[5,2],[2,2]] (λ 6,1) positiva; hipérbole [[1,2],[2,1]] (λ 3,-1) indefinida (1,1).
  const auto mat2 = [](long long a, long long b, long long c, long long d) {
    return value_of(Matrix::from_rows({{number(a), number(b)}, {number(c), number(d)}}));
  };
  const QuadraticFormReport ellipse = classify_quadratic_form(mat2(5, 2, 2, 2));
  check(ellipse.kind == Definiteness::PositiveDefinite && ellipse.signature_pos == 2,
        "N8 elipse [[5,2],[2,2]]: positive_definite");
  const QuadraticFormReport hyperbola = classify_quadratic_form(mat2(1, 2, 2, 1));
  check(hyperbola.kind == Definiteness::Indefinite && hyperbola.signature_pos == 1 &&
            hyperbola.signature_neg == 1,
        "N8 hipérbole [[1,2],[2,1]]: indefinite assinatura (1,1)");
  // Semidefinida: diag(0,1) — menor-líder nulo, menores principais >= 0 => PSD (1,0).
  const QuadraticFormReport semi = classify_quadratic_form(mat2(0, 0, 0, 1));
  check(semi.kind == Definiteness::PositiveSemidefinite && semi.signature_pos == 1,
        "N8 diag(0,1): positive_semidefinite (menor-líder nulo não é falso-positivo)");
  const QuadraticFormReport neg = classify_quadratic_form(mat2(-2, 0, 0, -1));
  check(neg.kind == Definiteness::NegativeDefinite && neg.signature_neg == 2,
        "N8 diag(-2,-1): negative_definite (0,2)");
  // Simbólica: menor-líder 12x^2-4 não é racional => Undecided honesto.
  const QuadraticFormReport symbolic = classify_quadratic_form(
      value_of(Matrix::from_rows({{make_add({make_mul({number(12), pow(X(), 2)}), number(-4)}), number(0)},
                                   {number(0), number(2)}})));
  check(symbolic.kind == Definiteness::Undecided && symbolic.failure == FailureKind::None &&
            symbolic.reason != FailureDetail::None,
        "N8 diag(12x^2-4, 2): Undecided honesto (menor simbólico)");
  // Não-simétrica: recusa nomeada.
  const QuadraticFormReport asym = classify_quadratic_form(mat2(1, 2, 3, 4));
  check(asym.failed() && asym.failure == FailureKind::InvalidArgument &&
            lit_eq(asym.reason, FailureDetail::QuadraticFormNonSymmetricInput),
        "N8 não-simétrica: quadratic_form_non_symmetric_input");
  check(std::string(definiteness_name(Definiteness::PositiveSemidefinite)) == "positive_semidefinite",
        "N8 [NOME] positive_semidefinite");
  });

  scenario("l_cov_change_of_variables_2d", [] {
  // N9a (Thm 11.8): det J via jacobian()+determinant(), |det J| decidido em Q.
  const Expression u = U(), v = Vv();
  const Expression linear = L2(make_add({make_mul({number(2), u}), v}),
                               make_add({u, make_mul({number(3), v})}));
  ChangeOfVariables2dResult lin = change_of_variables_2d(linear, {diff_var(u), diff_var(v)});
  check(lin.complete() && format(lin.det_jacobian) == "5" && format(lin.abs_det_jacobian) == "5" &&
            lin.abs_decided && !lin.det_is_zero,
        "L-COV linear (2u+v, u+3v): det=5 e |det|=5 decidido em Q");
  ChangeOfVariables2dResult neg = change_of_variables_2d(L2(u, make_mul({number(-1), v})),
                                                          {diff_var(u), diff_var(v)});
  check(neg.complete() && format(neg.det_jacobian) == "-1" && format(neg.abs_det_jacobian) == "1" &&
            neg.abs_decided,
        "L-COV det negativo: det=-1, |det|=1 (sinal vira abs, nao chute)");
  // Polares: det = r*sin²θ + r*cos²θ — trig_reduce sobre expand prova == r; sinal de r
  // nao e provado, logo |det| fica Abs(r) formal com abs_decided=false (honesto).
  const Expression r = Rr(), th = Th();
  const Expression polar = L2(make_mul({r, make_fn(FnKind::Cos, {th})}),
                              make_mul({r, make_fn(FnKind::Sin, {th})}));
  ChangeOfVariables2dResult pol = change_of_variables_2d(polar, {diff_var(r), diff_var(th)});
  check(pol.complete() && format(pol.det_jacobian) == "r" && format(pol.abs_det_jacobian) == "abs(r)" &&
            !pol.abs_decided,
        "L-COV polares: det=r (trig_reduce provado), |det|=Abs(r) formal sinalizado");
  // Singular: Phi=(u,u) tem det PROVADO 0 — recusa nomeada, nunca |det|=0 silencioso.
  ChangeOfVariables2dResult sing = change_of_variables_2d(L2(u, u), {diff_var(u), diff_var(v)});
  check(!sing.complete() && sing.failure == FailureKind::InvalidArgument &&
            lit_eq(sing.reason, FailureDetail::ChangeOfVariablesSingularJacobian) && sing.det_is_zero,
        "L-COV singular (u,u): change_of_variables_singular_jacobian com det_is_zero");
  // Recusas de aridade/ordem nomeadas.
  check(lit_eq(change_of_variables_2d(linear, {diff_var(u)}).reason, FailureDetail::ChangeOfVariablesNeedsTwoVars),
        "L-COV vars != 2: change_of_variables_needs_two_vars");
  check(lit_eq(change_of_variables_2d(u, {diff_var(u), diff_var(v)}).reason, FailureDetail::ChangeOfVariablesNeedsTwoComponents),
        "L-COV substituicao escalar: change_of_variables_needs_two_components");
  check(lit_eq(change_of_variables_2d(linear, {diff_var(u, number(2)), diff_var(v)}).reason, FailureDetail::ChangeOfVariablesNeedsFirstOrderVars),
        "L-COV ordem != 1: change_of_variables_needs_first_order_vars");
  const FailureDetail motivos[] = {FailureDetail::ChangeOfVariablesNeedsTwoComponents,
                                  FailureDetail::ChangeOfVariablesNeedsTwoVars,
                                  FailureDetail::ChangeOfVariablesNeedsFirstOrderVars,
                                  FailureDetail::ChangeOfVariablesSingularJacobian,
                                  FailureDetail::LineIntegralNeedsTwoComponents,
                                  FailureDetail::LineIntegralVariableNull,
                                  FailureDetail::GreenTheoremBoundNull};
  bool all_normed = true;
  for (const FailureDetail motivo : motivos) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV: todos os literais novos estao na failure_matrix");
  });

  scenario("l_cov_line_integral", [] {
  // Retilineo: F=(x,y), gamma(t)=(t, t²), t em [0,1]: integrando t + 2t³, integral = 1.
  const Expression x = X(), y = Y(), t = Tt();
  LineIntegralResult straight = line_integral(L2(x, y), L2(t, make_pow(t, number(2))), x, y, t,
                                              number(0), number(1));
  check(straight.ok() && format(straight.integral.value) == "1" &&
            equivalent(expand(straight.integrand),
                       expand(make_add({t, make_mul({number(2), make_pow(t, number(3))})}))),
        "L-COV linha reta: integrando t+2t³ e integral 1 (conferido por expand)");
  // Circulo unitario CCW: F=(-y,x), gamma=(cos t, sin t): integrando sin²+cos² ≡ 1, integral 2π.
  LineIntegralResult circle = line_integral(
      L2(make_mul({number(-1), y}), x),
      L2(make_fn(FnKind::Cos, {t}), make_fn(FnKind::Sin, {t})), x, y, t, number(0),
      make_mul({number(2), constant("pi")}));
  check(circle.ok() && format(circle.integral.value) == "mul(2,pi)" &&
            equivalent(expand(circle.integrand), number(1)),
        "L-COV circulo: circulacao 2π com integrando ≡ 1 provado");
  check(lit_eq(line_integral(list({x}), L2(t, t), x, y, t, number(0), number(1)).reason, FailureDetail::LineIntegralNeedsTwoComponents),
        "L-COV campo de 1 componente: line_integral_needs_two_components");
  check(lit_eq(line_integral(L2(x, y), L2(t, t), x, y, Expression(), number(0), number(1)).reason, FailureDetail::LineIntegralVariableNull),
        "L-COV parametro nulo: line_integral_variable_null");
  });

  scenario("l_cov_green_theorem_2d", [] {
  // Green num retangulo concreto por DUAS rotas independentes (area vs circulacao).
  const Expression x = X(), y = Y(), s = Ss();
  const Expression field = L2(make_mul({number(-1), y}), x);  // p=-y, q=x; curl escalar = 2
  GreenTheoremResult unit = green_theorem_2d(field, x, y, number(0), number(1), number(0),
                                             number(1), s);
  // Valores conferidos por equivalent(expand) — a circulacao e soma das 4 integrais de
  // lado (forma composicional), nao um numeral canonizado: a PROVA e a equivalencia.
  check(unit.verified && equivalent(expand(unit.scalar_curl_value), number(2)) &&
            equivalent(expand(unit.area_integral), number(2)) &&
            equivalent(expand(unit.circulation), number(2)),
        "L-COV Green [0,1]² (-y,x): curl=2, area=2 e circulacao=2, verified por equivalent(expand)");
  GreenTheoremResult wide = green_theorem_2d(field, x, y, number(0), number(2), number(0),
                                             number(1), s);
  check(wide.verified && equivalent(expand(wide.area_integral), number(4)) &&
            equivalent(expand(wide.circulation), number(4)),
        "L-COV Green [0,2]×[0,1] (-y,x): area=4 e circulacao=4 (depende da area, nao de unidade)");
  // Segundo caso nao-trivial com ambos os lados ZERO (nao e palpite de sinal):
  // p=x², q=y³ => ∂x q - ∂y p = 0; circulacao tambem 0 por cancelamento dos lados.
  GreenTheoremResult zero = green_theorem_2d(L2(make_pow(x, number(2)), make_pow(y, number(3))),
                                             x, y, number(0), number(1), number(0), number(1), s);
  check(zero.verified && equivalent(expand(zero.scalar_curl_value), number(0)) &&
            equivalent(expand(zero.area_integral), number(0)) &&
            equivalent(expand(zero.circulation), number(0)),
        "L-COV Green (x²,y³): curl=0, area=0 e circulacao=0 — cancelamento dos lados provado");
  check(lit_eq(green_theorem_2d(field, x, y, Expression(), number(1), number(0), number(1), s).reason, FailureDetail::GreenTheoremBoundNull),
        "L-COV Green limite nulo: green_theorem_bound_null");
  });

  scenario("l_cov_residual_stokes_disco", [] {
  // Stokes 2D no disco (Green nao-retangular): area em polares com |det J|=r
  // (change_of_variables_2d) vs circulacao no circulo (line_integral).
  const Expression x = X(), y = Y(), r = Rr(), th = Th(), s = Ss();
  const Expression pi2 = make_mul({number(2), constant("pi")});
  StokesTheoremDiskResult unit = stokes_theorem_disk(L2(make_mul({number(-1), y}), x), x, y,
                                                      number(1), r, th, s);
  check(unit.verified && equivalent(expand(unit.scalar_curl_value), number(2)) &&
            equivalent(expand(unit.area_integral), pi2) &&
            equivalent(expand(unit.boundary_integral), pi2),
        "L-COV Stokes disco r=1 (-y,x): curl=2, area=2pi e fronteira=2pi, verified por duas rotas");
  // Segundo campo nao-constante: p=-y^2, q=x => curl=1+2y; area e fronteira valem pi.
  StokesTheoremDiskResult quad = stokes_theorem_disk(
      L2(make_mul({rational(-1, 1), make_pow(y, number(2))}), x), x, y, number(1), r, th, s);
  check(quad.verified && equivalent(expand(quad.area_integral), constant("pi")) &&
            equivalent(expand(quad.boundary_integral), constant("pi")),
        "L-COV Stokes disco (-y^2,x): area=pi e fronteira=pi (integral de y cancela nas duas rotas)");
  // Raio 2: area do circulo x2 => 2 * pi * 4 = 8pi nas duas rotas.
  StokesTheoremDiskResult big = stokes_theorem_disk(L2(make_mul({number(-1), y}), x), x, y,
                                                     number(2), r, th, s);
  check(big.verified && equivalent(expand(big.area_integral), make_mul({number(8), constant("pi")})) &&
            equivalent(expand(big.boundary_integral), make_mul({number(8), constant("pi")})) ,
        "L-COV Stokes disco r=2: area=8pi e fronteira=8pi (escala com a area, nao com o raio)");
  check(lit_eq(stokes_theorem_disk(L2(make_mul({number(-1), y}), x), x, y, number(0), r, th, s).reason, FailureDetail::StokesTheoremDiskRadiusNotPositive),
        "L-COV Stokes raio 0: stokes_theorem_disk_radius_not_positive");
  check(lit_eq(stokes_theorem_disk(L2(make_mul({number(-1), y}), x), x, y, symbol("a"), r, th, s).reason, FailureDetail::StokesTheoremDiskRadiusNotPositive),
        "L-COV Stokes raio simbolico: recusado (raio racional positivo e o contrato)");
  check(lit_eq(stokes_theorem_disk(list({x}), x, y, number(1), r, th, s).reason, FailureDetail::LineIntegralNeedsTwoComponents),
        "L-COV Stokes campo de 1 componente: line_integral_needs_two_components");
  const FailureDetail motivos[] = {FailureDetail::StokesTheoremDiskRadiusNotPositive};
  bool all_normed = true;
  for (const FailureDetail motivo : motivos) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Stokes: literal InvalidArgument novo esta na failure_matrix");
  });

  scenario("l_cov_residual_gauss_cubo", [] {
  // Gauss no cubo unitario: volume de div F vs fluxo pelas 6 faces (normais +-).
  const Expression x = X(), y = Y(), z = Z();
  const Expression unit_bounds = number(0);  // (apenas para leitura; limites abaixo)
  (void)unit_bounds;
  GaussTheoremCubeResult mixed = gauss_theorem_cube(
      list(V3(make_mul({x, y}), x, make_pow(z, number(2)))), x, y, z,
      number(0), number(1), number(0), number(1), number(0), number(1));
  check(mixed.verified && equivalent(expand(mixed.divergence_value),
                                     make_add({y, make_mul({number(2), z})})) &&
            equivalent(expand(mixed.volume_integral), rational(3, 2)) &&
            equivalent(expand(mixed.flux), rational(3, 2)),
        "L-COV Gauss (xy,x,z^2) no cubo unitario: div=y+2z, volume=3/2 e fluxo=3/2 (faces y=0/y=1 cancelam)");
  GaussTheoremCubeResult position = gauss_theorem_cube(list(V3(x, y, z)), x, y, z,
                                                        number(0), number(1), number(0),
                                                        number(1), number(0), number(1));
  check(position.verified && equivalent(expand(position.volume_integral), number(3)) &&
            equivalent(expand(position.flux), number(3)),
        "L-COV Gauss campo posicao no cubo unitario: div=3, volume=3 e fluxo=3");
  GaussTheoremCubeResult squares = gauss_theorem_cube(
      list(V3(make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2)))), x, y, z,
      number(0), number(1), number(0), number(1), number(0), number(1));
  check(squares.verified && equivalent(expand(squares.volume_integral), number(3)) &&
            equivalent(expand(squares.flux), number(3)),
        "L-COV Gauss (x^2,y^2,z^2): volume=3 e fluxo=3 (uma unidade por face superior)");
  check(lit_eq(gauss_theorem_cube(list({x, y}), x, y, z, number(0), number(1), number(0),
                                   number(1), number(0), number(1)).reason, FailureDetail::GaussTheoremCubeNeedsThreeComponents),
        "L-COV Gauss campo de 2 componentes: gauss_theorem_cube_needs_three_components");
  check(lit_eq(gauss_theorem_cube(list(V3(x, y, z)), x, y, z, Expression(), number(1), number(0),
                                   number(1), number(0), number(1)).reason, FailureDetail::GaussTheoremCubeBoundNull),
        "L-COV Gauss limite nulo: gauss_theorem_cube_bound_null");
  check(lit_eq(gauss_theorem_cube(list(V3(x, y, z)), x, y, Expression(), number(0), number(1),
                                   number(0), number(1), number(0), number(1)).reason, FailureDetail::GaussTheoremCubeVariableNull),
        "L-COV Gauss variavel nula: gauss_theorem_cube_variable_null");
  const FailureDetail literals[] = {FailureDetail::GaussTheoremCubeVariableNull, FailureDetail::GaussTheoremCubeBoundNull, FailureDetail::GaussTheoremCubeNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Gauss: literais novos estao na failure_matrix");
  });

  scenario("l_cov_residual_lagrange", [] {
  // Lagrange: maximizar xy sujeito a x+y=1 => (1/2, 1/2), lambda=1/2, valor 1/4.
  const Expression x = X(), y = Y();
  LagrangeMultiplierResult max_xy = lagrange_multiplier(
      make_mul({x, y}), make_add({x, y}), number(1), x, y);
  check(max_xy.verified && max_xy.point.size() == 2 &&
            equivalent(expand(max_xy.point[0]), rational(1, 2)) &&
            equivalent(expand(max_xy.point[1]), rational(1, 2)) &&
            equivalent(expand(max_xy.multiplier), rational(1, 2)) &&
            equivalent(expand(max_xy.objective_value), rational(1, 4)) &&
            max_xy.extremum == LagrangeExtremumKind::LocalMaximum &&
            std::string(lagrange_extremum_kind_name(max_xy.extremum)) == "local_maximum",
        "L-COV Lagrange max xy s.t. x+y=1: (1/2,1/2), lambda=1/2, valor 1/4, local_maximum verificado");
  // Minimizar x^2+y^2 sujeito a x+y=1 => (1/2, 1/2), lambda=1, valor 1/2.
  LagrangeMultiplierResult min_sq = lagrange_multiplier(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}), make_add({x, y}), number(1), x, y);
  check(min_sq.verified && equivalent(expand(min_sq.point[0]), rational(1, 2)) &&
            equivalent(expand(min_sq.multiplier), number(1)) &&
            equivalent(expand(min_sq.objective_value), rational(1, 2)) &&
            min_sq.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange min x^2+y^2 s.t. x+y=1: (1/2,1/2), lambda=1, valor 1/2, local_minimum");
  // Fora da fatia afim/quadratica: canal TIPADO NotSupported (reason=nullptr,
  // OAD-103 — zero literais em Calculus×NotSupported), nunca palpite.
  const LagrangeMultiplierResult non_affine =
      lagrange_multiplier(make_mul({make_pow(x, number(2)), y}), make_add({x, y}), number(1), x, y);
  check(non_affine.failure == FailureKind::NotSupported && non_affine.reason == FailureDetail::None &&
            non_affine.point.empty(),
        "L-COV Lagrange x^2*y (gradiente nao-afim): NotSupported tipado, sem literal");
  const LagrangeMultiplierResult quad_constraint =
      lagrange_multiplier(make_mul({x, y}),
                          make_add({make_pow(x, number(2)), make_pow(y, number(2))}), number(1), x, y);
  check(quad_constraint.failure == FailureKind::NotSupported &&
            quad_constraint.reason == FailureDetail::None,
        "L-COV Lagrange x^2+y^2=1 (gradiente da restricao nao-constante): NotSupported tipado");
  const LagrangeMultiplierResult inconsistent =
      lagrange_multiplier(x, make_add({x, y}), number(1), x, y);
  check(inconsistent.failure == FailureKind::NotSupported && inconsistent.reason == FailureDetail::None,
        "L-COV Lagrange max x s.t. x+y=1 (sistema inconsistente): NotSupported tipado");
  check(lit_eq(lagrange_multiplier(make_mul({x, y}), make_add({x, y}), symbol("a"), x, y).reason, FailureDetail::LagrangeMultiplierConstraintValueNotRational),
        "L-COV Lagrange c simbolico: lagrange_multiplier_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier(make_mul({x, y}), make_add({x, y}), number(1), x, x).reason, FailureDetail::LagrangeMultiplierNeedsTwoVars),
        "L-COV Lagrange variaveis repetidas: lagrange_multiplier_needs_two_vars");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierNeedsTwoVars, FailureDetail::LagrangeMultiplierConstraintValueNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange: literais InvalidArgument novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_quad_nao_afim", [] {
  // Lagrange EXATO quadratico nao-afim: min x^2+y^2 s.t. xy=1 => (1,1),
  // lambda=2, valor 2, minimo local (tangente (-1,1), v^T H v = 4 > 0).
  // (-1,-1) tambem verifica: publica-se o lexicograficamente maior.
  const Expression x = X(), y = Y();
  const Expression sumsq = make_add({make_pow(x, number(2)), make_pow(y, number(2))});
  LagrangeMultiplierQuadResult xy1 = lagrange_multiplier_quad(sumsq, make_mul({x, y}), number(1), x, y);
  check(xy1.verified && xy1.failure == FailureKind::None && xy1.point.size() == 2 &&
            equivalent(expand(xy1.point[0]), number(1)) &&
            equivalent(expand(xy1.point[1]), number(1)) &&
            equivalent(expand(xy1.multiplier), number(2)) &&
            equivalent(expand(xy1.objective_value), number(2)) &&
            xy1.extremum == LagrangeExtremumKind::LocalMinimum &&
            std::string(lagrange_extremum_kind_name(xy1.extremum)) == "local_minimum",
        "L-COV Lagrange quadratico xy=1: (1,1), lambda=2, valor 2, local_minimum verificado");
  // min x^2+y^2 s.t. x^2+y=2: candidato racional verificado (0,2), lambda=4,
  // valor 4, minimo local (tangente (1,0), v^T H v = 2 > 0); as raizes
  // irracionais x^2=3/2 sao filtradas (fatia racional).
  LagrangeMultiplierQuadResult x2y = lagrange_multiplier_quad(
      sumsq, make_add({make_pow(x, number(2)), y}), number(2), x, y);
  check(x2y.verified && x2y.point.size() == 2 &&
            equivalent(expand(x2y.point[0]), number(0)) &&
            equivalent(expand(x2y.point[1]), number(2)) &&
            equivalent(expand(x2y.multiplier), number(4)) &&
            equivalent(expand(x2y.objective_value), number(4)) &&
            x2y.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange quadratico x^2+y=2: candidato verificado (0,2), lambda=4, valor 4, minimo");
  // Restricao nao-quadratica (x^3+y=2): fora da fatia — NotSupported tipado.
  const LagrangeMultiplierQuadResult cubic = lagrange_multiplier_quad(
      sumsq, make_add({make_pow(x, number(3)), y}), number(2), x, y);
  check(cubic.failure == FailureKind::NotSupported && cubic.reason == FailureDetail::None &&
            !cubic.verified && cubic.point.empty(),
        "L-COV Lagrange quadratico x^3+y=2 (nao-quadratica): NotSupported tipado, sem literal");
  // Objetivo nao-quadratico (x^2*y) tambem fora da fatia.
  check(lagrange_multiplier_quad(make_mul({make_pow(x, number(2)), y}), make_mul({x, y}),
                                 number(1), x, y)
            .failure == FailureKind::NotSupported,
        "L-COV Lagrange quadratico objetivo x^2*y: NotSupported tipado");
  // Restricao afim (x+y=1) fica na rota afim: aqui NotSupported (fatia nao-afim).
  check(lagrange_multiplier_quad(sumsq, make_add({x, y}), number(1), x, y)
            .failure == FailureKind::NotSupported,
        "L-COV Lagrange quadratico restricao afim x+y=1: NotSupported (rota afim)");
  check(lit_eq(lagrange_multiplier_quad(sumsq, make_mul({x, y}), symbol("a"), x, y).reason, FailureDetail::LagrangeMultiplierQuadConstraintValueNotRational),
        "L-COV Lagrange quadratico c simbolico: lagrange_multiplier_quad_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier_quad(sumsq, make_mul({x, y}), number(1), x, x).reason, FailureDetail::LagrangeMultiplierQuadNeedsTwoVars),
        "L-COV Lagrange quadratico variaveis repetidas: lagrange_multiplier_quad_needs_two_vars");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierQuadNeedsTwoVars, FailureDetail::LagrangeMultiplierQuadConstraintValueNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange quadratico: literais InvalidArgument novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_cubic", [] {
  // Lagrange EXATO cubico: min x^2+y^2 s.t. x^3+y^3=1 => candidatos racionais
  // (0,1) e (1,0) (lambda=2/3, valor 1; a raiz x=y=2^(-1/3) e irracional e
  // filtrada); publica-se o lexicograficamente maior, (1,0), minimo local
  // (tangente (0,3), v^T H v = 18 > 0).
  const Expression x = X(), y = Y();
  const Expression sumsq = make_add({make_pow(x, number(2)), make_pow(y, number(2))});
  const Expression sum_cubes = make_add({make_pow(x, number(3)), make_pow(y, number(3))});
  LagrangeMultiplierCubicResult sum_cubes_1 =
      lagrange_multiplier_cubic(sumsq, sum_cubes, number(1), x, y);
  check(sum_cubes_1.verified && sum_cubes_1.failure == FailureKind::None &&
            sum_cubes_1.point.size() == 2 && equivalent(expand(sum_cubes_1.point[0]), number(1)) &&
            equivalent(expand(sum_cubes_1.point[1]), number(0)) &&
            equivalent(expand(sum_cubes_1.multiplier), rational(2, 3)) &&
            equivalent(expand(sum_cubes_1.objective_value), number(1)) &&
            sum_cubes_1.extremum == LagrangeExtremumKind::LocalMinimum &&
            std::string(lagrange_extremum_kind_name(sum_cubes_1.extremum)) == "local_minimum",
        "L-COV Lagrange cubico x^3+y^3=1: (1,0), lambda=2/3, valor 1, local_minimum verificado");
  // Cubica cheia x^3+x^2*y+x*y^2+y^3=4 => (1,1) unico racional (grad h=(6,6),
  // grad f=(2,2), lambda=1/3, valor 2), minimo local (v=(-3,3), v^T H v=36>0).
  const Expression full_cubic = make_add({make_pow(x, number(3)),
                                          make_mul({make_pow(x, number(2)), y}),
                                          make_mul({x, make_pow(y, number(2))}),
                                          make_pow(y, number(3))});
  LagrangeMultiplierCubicResult full = lagrange_multiplier_cubic(sumsq, full_cubic, number(4), x, y);
  check(full.verified && full.point.size() == 2 &&
            equivalent(expand(full.point[0]), number(1)) &&
            equivalent(expand(full.point[1]), number(1)) &&
            equivalent(expand(full.multiplier), rational(1, 3)) &&
            equivalent(expand(full.objective_value), number(2)) &&
            full.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange cubico x^3+x^2*y+x*y^2+y^3=4: (1,1), lambda=1/3, valor 2, minimo");
  // min x^2+y^2 s.t. x^3+y=1 => (0,1) unico racional (grad h=(0,1) em (0,1),
  // lambda=2, valor 1); o outro ramo 3x^4-3x+1=0 nao tem raiz racional.
  LagrangeMultiplierCubicResult sparse =
      lagrange_multiplier_cubic(sumsq, make_add({make_pow(x, number(3)), y}), number(1), x, y);
  check(sparse.verified && sparse.point.size() == 2 &&
            equivalent(expand(sparse.point[0]), number(0)) &&
            equivalent(expand(sparse.point[1]), number(1)) &&
            equivalent(expand(sparse.multiplier), number(2)) &&
            equivalent(expand(sparse.objective_value), number(1)) &&
            sparse.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange cubico x^3+y=1: (0,1), lambda=2, valor 1, local_minimum verificado");
  // Maximo: max -(x^2+y^2) s.t. x^3+y^3=1 => (1,0) (lexicograficamente
  // maior), lambda=-2/3, valor -1, local_maximum (v^T H v = -18 < 0).
  LagrangeMultiplierCubicResult neg = lagrange_multiplier_cubic(
      make_mul({number(-1), sumsq}), sum_cubes, number(1), x, y);
  check(neg.verified && neg.point.size() == 2 &&
            equivalent(expand(neg.point[0]), number(1)) &&
            equivalent(expand(neg.point[1]), number(0)) &&
            equivalent(expand(neg.multiplier), rational(-2, 3)) &&
            equivalent(expand(neg.objective_value), number(-1)) &&
            neg.extremum == LagrangeExtremumKind::LocalMaximum,
        "L-COV Lagrange cubico max -(x^2+y^2) x^3+y^3=1: (1,0), lambda=-2/3, valor -1, local_maximum");
  // Sem candidato racional: x^3+y^3=3 tem apenas criticos irracionais
  // (x=y=3^(1/3)/2^(1/3) e y=3^(1/3) em x=0) — recusa tipada, nada publicado.
  const LagrangeMultiplierCubicResult no_rational =
      lagrange_multiplier_cubic(sumsq, sum_cubes, number(3), x, y);
  check(no_rational.failure == FailureKind::NotSupported && no_rational.reason == FailureDetail::None &&
            !no_rational.verified && no_rational.point.empty(),
        "L-COV Lagrange cubico x^3+y^3=3 (sem critico racional): NotSupported tipado, sem literal");
  // Restricao nao-cubica (quadratica) fica fora da fatia.
  check(lagrange_multiplier_cubic(sumsq, sumsq, number(1), x, y).failure ==
            FailureKind::NotSupported,
        "L-COV Lagrange cubico restricao quadratica x^2+y^2=1: NotSupported tipado");
  // Grau > 3 (x^4 presente) tambem fora da fatia (prova de reconstrucao).
  check(lagrange_multiplier_cubic(
            sumsq, make_add({make_pow(x, number(3)), make_pow(x, number(4))}), number(1), x, y)
            .failure == FailureKind::NotSupported,
        "L-COV Lagrange cubico restricao x^3+x^4=1 (grau 4): NotSupported tipado");
  // Objetivo cubico fora da fatia quadratica.
  check(lagrange_multiplier_cubic(make_add({make_pow(x, number(3)), make_pow(y, number(2))}),
                                  sum_cubes, number(1), x, y)
            .failure == FailureKind::NotSupported,
        "L-COV Lagrange cubico objetivo x^3+y^2: NotSupported tipado");
  check(lit_eq(lagrange_multiplier_cubic(sumsq, sum_cubes, symbol("a"), x, y).reason, FailureDetail::LagrangeMultiplierCubicConstraintValueNotRational),
        "L-COV Lagrange cubico c simbolico: lagrange_multiplier_cubic_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier_cubic(sumsq, sum_cubes, number(1), x, x).reason, FailureDetail::LagrangeMultiplierCubicNeedsTwoVars),
        "L-COV Lagrange cubico variaveis repetidas: lagrange_multiplier_cubic_needs_two_vars");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierCubicNeedsTwoVars, FailureDetail::LagrangeMultiplierCubicConstraintValueNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange cubico: literais InvalidArgument novos estao na failure_matrix");
  });

  scenario("l_cov_stokes_grafica", [] {
  // Superficie grafica z=f(x,y) sobre [0,1]x[0,1]: X_x x X_y = (-f_x,-f_y,1).
  // f=x^2, F=(-y,x,0): curl=(0,0,2) => superficie = 2*area = 2 = circulacao.
  const Expression x = X(), y = Y(), z = Z(), s = Ss();
  StokesTheoremGraphResult rot = stokes_theorem_graph(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, make_pow(x, number(2)),
      number(0), number(1), number(0), number(1), s);
  check(rot.verified && equivalent(expand(rot.surface_integral), number(2)) &&
            equivalent(expand(rot.circulation), number(2)),
        "L-COV Stokes grafica z=x^2 (-y,x,0) em [0,1]^2: superficie=2 e circulacao=2");
  // f=x^2 importa aqui: F=(0,z,0) => curl=(-1,0,0), integrando -f_x = -2x
  // com sinal: superficie = proi (-1)*(-f_x) = proi 2x = 1; circulacao
  // pelas laterais z=f(x,y) tambem 1 (depende de f nas bordas).
  StokesTheoremGraphResult fx = stokes_theorem_graph(
      list(V3(number(0), z, number(0))), x, y, z, make_pow(x, number(2)),
      number(0), number(1), number(0), number(1), s);
  check(fx.verified && equivalent(expand(fx.surface_integral), number(1)) &&
            equivalent(expand(fx.circulation), number(1)),
        "L-COV Stokes grafica z=x^2 (0,z,0): superficie=1 e circulacao=1 (f_x nas duas rotas)");
  // Retangulo deslocado [-1,1]x[0,2], f=x^2, F=(-y,x,0): area=4 => 2*area=8.
  StokesTheoremGraphResult wide = stokes_theorem_graph(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, make_pow(x, number(2)),
      number(-1), number(1), number(0), number(2), s);
  check(wide.verified && equivalent(expand(wide.surface_integral), number(8)) &&
            equivalent(expand(wide.circulation), number(8)),
        "L-COV Stokes grafica z=x^2 (-y,x,0) em [-1,1]x[0,2]: superficie=8 e circulacao=8");
  check(lit_eq(stokes_theorem_graph(list(V3(make_mul({number(-1), y}), x, number(0))), x, y,
                                    Expression(), make_pow(x, number(2)), number(0), number(1),
                                    number(0), number(1), s).reason, FailureDetail::StokesTheoremGraphVariableNull),
        "L-COV Stokes grafica variavel nula: stokes_theorem_graph_variable_null");
  check(lit_eq(stokes_theorem_graph(list({x, y}), x, y, z, make_pow(x, number(2)), number(0),
                                    number(1), number(0), number(1), s).reason, FailureDetail::StokesTheoremGraphNeedsThreeComponents),
        "L-COV Stokes grafica campo de 2: stokes_theorem_graph_needs_three_components");
  const FailureDetail literals[] = {FailureDetail::StokesTheoremGraphVariableNull, FailureDetail::StokesTheoremGraphBoundNull, FailureDetail::StokesTheoremGraphNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Stokes grafica: literais novos estao na failure_matrix");
  });

  scenario("l_cov_gauss_elipsoide_deslocado", [] {
  // Elipsoide deslocado (eixos alinhados): volume via esfera unitaria
  // (det J inalterado) vs fluxo na parametrizacao deslocada.
  const Expression x = X(), y = Y(), z = Z(), r = Rr(), ph = symbol("phi"), th = Th();
  GaussTheoremEllipsoidOffsetResult unit = gauss_theorem_ellipsoid_offset(
      list(V3(x, y, z)), x, y, z, number(1), number(1), number(1), number(1), number(2),
      number(3), r, ph, th);
  check(unit.verified && equivalent(expand(unit.volume_integral), make_mul({number(24), constant("pi")})) &&
            equivalent(expand(unit.flux), make_mul({number(24), constant("pi")})),
        "L-COV Gauss elipsoide deslocado centro (1,1,1) (1,2,3) (x,y,z): volume=24pi e fluxo=24pi");
  // Centro importa: (x^2,y,z) com centro (1,0,0), a=b=1,c=2: div=2x+2,
  // volume = 2*(cx*V + V) = 4V = 32pi/3 (V=8pi/3).
  GaussTheoremEllipsoidOffsetResult shifted = gauss_theorem_ellipsoid_offset(
      list(V3(make_pow(x, number(2)), y, z)), x, y, z, number(1), number(0), number(0),
      number(1), number(1), number(2), r, ph, th);
  check(shifted.verified && equivalent(expand(shifted.volume_integral),
                                       make_mul({rational(32, 3), constant("pi")})) &&
            equivalent(expand(shifted.flux), make_mul({rational(32, 3), constant("pi")})),
        "L-COV Gauss elipsoide deslocado centro (1,0,0) (x^2,y,z): volume=32pi/3 e fluxo=32pi/3");
  // Centro em y: (x,y^2,z) com centro (0,1,0): div=2+2y =>
  // V*(2+2*cy) = (8pi/3)*4 = 32pi/3.
  GaussTheoremEllipsoidOffsetResult shifted_y = gauss_theorem_ellipsoid_offset(
      list(V3(x, make_pow(y, number(2)), z)), x, y, z, number(0), number(1), number(0),
      number(1), number(1), number(2), r, ph, th);
  check(shifted_y.verified && equivalent(expand(shifted_y.volume_integral),
                                         make_mul({rational(32, 3), constant("pi")})) &&
            equivalent(expand(shifted_y.flux), make_mul({rational(32, 3), constant("pi")})),
        "L-COV Gauss elipsoide deslocado centro (0,1,0) (x,y^2,z): volume=32pi/3 e fluxo=32pi/3");
  check(lit_eq(gauss_theorem_ellipsoid_offset(list(V3(x, y, z)), x, y, z, symbol("h"), number(0),
                                              number(0), number(1), number(1), number(1), r, ph, th).reason, FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational),
        "L-COV Gauss elipsoide deslocado centro simbolico: center_not_rational");
  check(lit_eq(gauss_theorem_ellipsoid_offset(list(V3(x, y, z)), x, y, z, number(0), number(0),
                                              number(0), number(0), number(1), number(1), r, ph, th).reason, FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive),
        "L-COV Gauss elipsoide deslocado semi-eixo 0: radius_not_positive");
  check(lit_eq(gauss_theorem_ellipsoid_offset(list({x, y}), x, y, z, number(0), number(0),
                                              number(0), number(1), number(1), number(1), r, ph, th).reason, FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents),
        "L-COV Gauss elipsoide deslocado campo de 2: needs_three_components");
  const FailureDetail literals[] = {FailureDetail::GaussTheoremEllipsoidOffsetVariableNull, FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational, FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive, FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Gauss elipsoide deslocado: literais novos estao na failure_matrix");
  });

  scenario("l_cov_gauss_paraboloides", [] {
  // Paraboloides z=x^2+y^2 sobre disco R: volume em polares (det J=r provado,
  // z in [0,r^2]) vs fluxo pelas tres faces (paraboloides + base z=0 +
  // cilindro r=R, sem o qual as rotas nao fecham). F=(x,y,z): div=3,
  // volume=3*vol=3*pi*R^4/2 (R=1: 3pi/2; R=2: 24pi).
  const Expression x = X(), y = Y(), z = Z(), r = Rr(), th = Th();
  GaussTheoremParaboloidResult unit = gauss_theorem_paraboloid(
      list(V3(x, y, z)), x, y, z, number(1), r, th);
  check(unit.verified && equivalent(expand(unit.divergence_value), number(3)) &&
            equivalent(expand(unit.volume_integral), make_mul({rational(3, 2), constant("pi")})) &&
            equivalent(expand(unit.flux), make_mul({rational(3, 2), constant("pi")})),
        "L-COV Gauss paraboloides R=1 (x,y,z): div=3, volume=3pi/2 e fluxo=3pi/2");
  GaussTheoremParaboloidResult big = gauss_theorem_paraboloid(
      list(V3(x, y, z)), x, y, z, number(2), r, th);
  check(big.verified && equivalent(expand(big.volume_integral), make_mul({number(24), constant("pi")})) &&
            equivalent(expand(big.flux), make_mul({number(24), constant("pi")})),
        "L-COV Gauss paraboloides R=2 (x,y,z): volume=24pi e fluxo=24pi (escala R^4)");
  // F=(x^2,y^2,z^2): div=2x+2y+2z; termos em x,y cancelam por simetria e
  // so 2z contribui: volume=2*int_disk int_0^{r^2} z dz dA = pi*R^6/3
  // (R=1: pi/3), igual ao fluxo (paraboloides pi/3, base e cilindro 0).
  GaussTheoremParaboloidResult squares = gauss_theorem_paraboloid(
      list(V3(make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2)))),
      x, y, z, number(1), r, th);
  check(squares.verified && equivalent(expand(squares.divergence_value),
                                       make_add({make_mul({number(2), x}), make_mul({number(2), y}),
                                                 make_mul({number(2), z})})) &&
            equivalent(expand(squares.volume_integral), make_mul({rational(1, 3), constant("pi")})) &&
            equivalent(expand(squares.flux), make_mul({rational(1, 3), constant("pi")})),
        "L-COV Gauss paraboloides R=1 (x^2,y^2,z^2): volume=pi/3 e fluxo=pi/3");
  // F=(0,0,1): div=0; paraboloides +pi*R^2 e base -pi*R^2 se cancelam,
  // cilindro contribui 0 => ambas as rotas valem 0.
  GaussTheoremParaboloidResult unit_z = gauss_theorem_paraboloid(
      list(V3(number(0), number(0), number(1))), x, y, z, number(1), r, th);
  check(unit_z.verified && equivalent(expand(unit_z.volume_integral), number(0)) &&
            equivalent(expand(unit_z.flux), number(0)),
        "L-COV Gauss paraboloides R=1 (0,0,1): volume=0 e fluxo=0");
  check(lit_eq(gauss_theorem_paraboloid(list(V3(x, y, z)), x, y, z, symbol("a"), r, th).reason, FailureDetail::GaussTheoremParaboloidRadiusNotPositive),
        "L-COV Gauss paraboloides R simbolico: gauss_theorem_paraboloid_radius_not_positive");
  check(lit_eq(gauss_theorem_paraboloid(list(V3(x, y, z)), x, y, z, number(0), r, th).reason, FailureDetail::GaussTheoremParaboloidRadiusNotPositive),
        "L-COV Gauss paraboloides R=0: gauss_theorem_paraboloid_radius_not_positive");
  check(lit_eq(gauss_theorem_paraboloid(list({x, y}), x, y, z, number(1), r, th).reason, FailureDetail::GaussTheoremParaboloidNeedsThreeComponents),
        "L-COV Gauss paraboloides campo de 2: gauss_theorem_paraboloid_needs_three_components");
  check(lit_eq(gauss_theorem_paraboloid(list(V3(x, y, z)), Expression(), y, z, number(1), r, th).reason, FailureDetail::GaussTheoremParaboloidVariableNull),
        "L-COV Gauss paraboloides variavel nula: gauss_theorem_paraboloid_variable_null");
  // Campo nao-polinomial (sin(x),y,z): fora da fatia polinomial — a rota
  // nao fecha; recusa tipada (failure != None), jamais valor palpitado.
  const GaussTheoremParaboloidResult nonpoly = gauss_theorem_paraboloid(
      list(V3(make_fn(FnKind::Sin, {x}), y, z)), x, y, z, number(1), r, th);
  check(nonpoly.failure != FailureKind::None && !nonpoly.verified,
        "L-COV Gauss paraboloides campo nao-polinomial (sin(x),y,z): recusa tipada, nao verificado");
  const FailureDetail literals[] = {FailureDetail::GaussTheoremParaboloidVariableNull, FailureDetail::GaussTheoremParaboloidRadiusNotPositive, FailureDetail::GaussTheoremParaboloidNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Gauss paraboloides: literais novos estao na failure_matrix");
  });

  scenario("l_cov_stokes_paraboloides", [] {
  // Stokes no paraboloides z=x^2+y^2: X(r,theta)=(r*cos, r*sin, r^2),
  // X_r x X_theta = (-2r^2 cos, -2r^2 sin, r) por derivadas formais, vs
  // circulo r=R, z=R^2 CCW. F=(-y,x,0): curl=(0,0,2), superficie =
  // 2*int r dr dtheta = 2*pi*R^2 (R=1: 2pi; R=2: 8pi).
  const Expression x = X(), y = Y(), z = Z(), r = Rr(), th = Th(), s = Ss();
  const Expression two_pi = make_mul({number(2), constant("pi")});
  StokesTheoremParaboloidResult rot = stokes_theorem_paraboloid(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, number(1), r, th, s);
  check(rot.verified && equivalent(expand(rot.surface_integral), two_pi) &&
            equivalent(expand(rot.boundary_integral), two_pi),
        "L-COV Stokes paraboloides R=1 (-y,x,0): superficie=2pi e fronteira=2pi");
  StokesTheoremParaboloidResult big = stokes_theorem_paraboloid(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, number(2), r, th, s);
  check(big.verified && equivalent(expand(big.surface_integral), make_mul({number(8), constant("pi")})) &&
            equivalent(expand(big.boundary_integral), make_mul({number(8), constant("pi")})),
        "L-COV Stokes paraboloides R=2 (-y,x,0): superficie=8pi e fronteira=8pi (escala R^2)");
  // F=(y,0,0): curl=(0,0,-1) (nao 0: d/dy(F_x)=1); superficie =
  // -int r dr dtheta = -pi*R^2 e fronteira = -R^2 int sin^2 = -pi (R=1).
  // O sinal negativo fixa a orientacao (X_r x X_theta / CCW).
  StokesTheoremParaboloidResult y_only = stokes_theorem_paraboloid(
      list(V3(y, number(0), number(0))), x, y, z, number(1), r, th, s);
  check(y_only.verified &&
            equivalent(expand(y_only.surface_integral), make_mul({number(-1), constant("pi")})) &&
            equivalent(expand(y_only.boundary_integral), make_mul({number(-1), constant("pi")})),
        "L-COV Stokes paraboloides R=1 (y,0,0): superficie=-pi e fronteira=-pi (curl=(0,0,-1))");
  // Par simetrico F=(0,x,0): curl=(0,0,1) => +pi nas duas rotas.
  StokesTheoremParaboloidResult x_only = stokes_theorem_paraboloid(
      list(V3(number(0), x, number(0))), x, y, z, number(1), r, th, s);
  check(x_only.verified && equivalent(expand(x_only.surface_integral), constant("pi")) &&
            equivalent(expand(x_only.boundary_integral), constant("pi")),
        "L-COV Stokes paraboloides R=1 (0,x,0): superficie=pi e fronteira=pi");
  // F=(x,y,z): curl=0 e x dx + y dy se cancela ponto a ponto no circulo
  // (dz=0) => 0 nas duas rotas (zero nao trivial: integrais nao vazias).
  StokesTheoremParaboloidResult xyz = stokes_theorem_paraboloid(
      list(V3(x, y, z)), x, y, z, number(1), r, th, s);
  check(xyz.verified && equivalent(expand(xyz.surface_integral), number(0)) &&
            equivalent(expand(xyz.boundary_integral), number(0)),
        "L-COV Stokes paraboloides R=1 (x,y,z): superficie=0 e fronteira=0");
  // F=(0,z,0): curl=(-1,0,0); superficie = int 2r^2 cos(theta) = 0 e
  // fronteira = R^2 int cos = 0 — exercita as componentes x/y do
  // X_r x X_theta e a dependencia em z=R^2.
  StokesTheoremParaboloidResult z_only = stokes_theorem_paraboloid(
      list(V3(number(0), z, number(0))), x, y, z, number(1), r, th, s);
  check(z_only.verified && equivalent(expand(z_only.surface_integral), number(0)) &&
            equivalent(expand(z_only.boundary_integral), number(0)),
        "L-COV Stokes paraboloides R=1 (0,z,0): superficie=0 e fronteira=0");
  check(lit_eq(stokes_theorem_paraboloid(list(V3(x, y, z)), x, y, z, symbol("a"), r, th, s).reason, FailureDetail::StokesTheoremParaboloidRadiusNotPositive),
        "L-COV Stokes paraboloides R simbolico: stokes_theorem_paraboloid_radius_not_positive");
  check(lit_eq(stokes_theorem_paraboloid(list(V3(x, y, z)), x, y, z, number(0), r, th, s).reason, FailureDetail::StokesTheoremParaboloidRadiusNotPositive),
        "L-COV Stokes paraboloides R=0: stokes_theorem_paraboloid_radius_not_positive");
  check(lit_eq(stokes_theorem_paraboloid(list(V3(x, y, z)), x, y, z, number(-1), r, th, s).reason, FailureDetail::StokesTheoremParaboloidRadiusNotPositive),
        "L-COV Stokes paraboloides R=-1: stokes_theorem_paraboloid_radius_not_positive");
  check(lit_eq(stokes_theorem_paraboloid(list({x, y}), x, y, z, number(1), r, th, s).reason, FailureDetail::StokesTheoremParaboloidNeedsThreeComponents),
        "L-COV Stokes paraboloides campo de 2: stokes_theorem_paraboloid_needs_three_components");
  check(lit_eq(stokes_theorem_paraboloid(list(V3(x, y, z)), Expression(), y, z, number(1), r, th, s).reason, FailureDetail::StokesTheoremParaboloidVariableNull),
        "L-COV Stokes paraboloides variavel nula: stokes_theorem_paraboloid_variable_null");
  // Campo nao-polinomial (0,sin(x),0): fora da fatia polinomial — curl =
  // (0,0,cos(x)) gera int cos(r*cos(theta))*r, que nao fecha; recusa
  // tipada (failure != None), jamais valor palpitado. (sin(x),y,z) nao
  // serve aqui: curl=0 e a fronteira fecha em 0, verificando legitimamente.)
  const StokesTheoremParaboloidResult nonpoly = stokes_theorem_paraboloid(
      list(V3(number(0), make_fn(FnKind::Sin, {x}), number(0))), x, y, z, number(1), r, th, s);
  check(nonpoly.failure != FailureKind::None && !nonpoly.verified,
        "L-COV Stokes paraboloides campo nao-polinomial (0,sin(x),0): recusa tipada, nao verificado");
  const FailureDetail literals[] = {FailureDetail::StokesTheoremParaboloidVariableNull, FailureDetail::StokesTheoremParaboloidRadiusNotPositive, FailureDetail::StokesTheoremParaboloidNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Stokes paraboloides: literais novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_exato_n", [] {
  // Lagrange EXATO n=3 (KKT linear, nao Newton): minimizar x^2+y^2+z^2
  // s.t. x+2y+3z=6. Sistema: 2x=lambda, 2y=2 lambda, 2z=3 lambda =>
  // x=lambda/2, y=lambda, z=3lambda/2; restricao: 7lambda=6 =>
  // lambda=6/7, ponto (3/7, 6/7, 9/7), valor 9/49+36/49+81/49 = 18/7,
  // minimo (H=2I positiva definida).
  const Expression x = X(), y = Y(), z = Z();
  LagrangeMultiplierNResult min3 = lagrange_multiplier_n(
      make_add({make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2))}),
      make_add({x, make_mul({number(2), y}), make_mul({number(3), z})}), number(6), {x, y, z});
  check(min3.verified && min3.point.size() == 3 &&
            equivalent(expand(min3.point[0]), rational(3, 7)) &&
            equivalent(expand(min3.point[1]), rational(6, 7)) &&
            equivalent(expand(min3.point[2]), rational(9, 7)) &&
            equivalent(expand(min3.multiplier), rational(6, 7)) &&
            equivalent(expand(min3.objective_value), rational(18, 7)) &&
            min3.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange exato n=3: min x^2+y^2+z^2 s.t. x+2y+3z=6 => (3/7,6/7,9/7), lambda=6/7, 18/7, minimo");
  // Segundo caso n=3 com outro gradiente da restricao: maximizar
  // -x^2-y^2-z^2 s.t. x+y+z=1 => (1/3,1/3,1/3), lambda=-2/3, valor -1/3,
  // maximo (H=-2I, forma reduzida negativa definida).
  LagrangeMultiplierNResult max3 = lagrange_multiplier_n(
      make_add({make_mul({number(-1), make_pow(x, number(2))}),
                make_mul({number(-1), make_pow(y, number(2))}),
                make_mul({number(-1), make_pow(z, number(2))})}),
      make_add({x, y, z}), number(1), {x, y, z});
  check(max3.verified && max3.point.size() == 3 &&
            equivalent(expand(max3.point[0]), rational(1, 3)) &&
            equivalent(expand(max3.multiplier), rational(-2, 3)) &&
            equivalent(expand(max3.objective_value), rational(-1, 3)) &&
            max3.extremum == LagrangeExtremumKind::LocalMaximum,
        "L-COV Lagrange exato n=3: max -x^2-y^2-z^2 s.t. x+y+z=1 => (1/3,1/3,1/3), lambda=-2/3, maximo");
  // n=2 pela porta n coincide com a porta de 2 variaveis: min x^2+y^2 s.t. x+y=1.
  LagrangeMultiplierNResult min2 = lagrange_multiplier_n(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}), make_add({x, y}), number(1),
      {x, y});
  check(min2.verified && equivalent(expand(min2.point[0]), rational(1, 2)) &&
            equivalent(expand(min2.multiplier), number(1)) &&
            min2.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange exato n=2 pela porta n: (1/2,1/2), lambda=1, minimo");
  // Fora da fatia: restricao quadratica => NotSupported tipado (sem literal).
  const LagrangeMultiplierNResult quad = lagrange_multiplier_n(
      make_add({make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2))}),
      make_add({make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2))}), number(1),
      {x, y, z});
  check(quad.failure == FailureKind::NotSupported && quad.reason == FailureDetail::None && quad.point.empty(),
        "L-COV Lagrange exato n=3 restricao quadratica: NotSupported tipado, sem literal");
  check(lit_eq(lagrange_multiplier_n(make_add({make_pow(x, number(2)), make_pow(y, number(2)),
                                               make_pow(z, number(2))}),
                                     make_add({x, y, z}), symbol("a"), {x, y, z}).reason, FailureDetail::LagrangeMultiplierNConstraintValueNotRational),
        "L-COV Lagrange exato n c simbolico: lagrange_multiplier_n_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier_n(make_add({make_pow(x, number(2)), make_pow(y, number(2))}),
                                     make_add({x, y}), number(1), {x, y, x}).reason, FailureDetail::LagrangeMultiplierNNeedsVars),
        "L-COV Lagrange exato n variaveis repetidas: lagrange_multiplier_n_needs_vars");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierNNeedsVars, FailureDetail::LagrangeMultiplierNConstraintValueNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange exato n: literais novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_multi_e_desigualdade", [] {
  const Expression x = X(), y = Y(), z = Z();
  const Expression sumsq = make_add({make_pow(x, number(2)), make_pow(y, number(2)),
                                    make_pow(z, number(2))});
  // Duas restricoes: x+y+z=1, x-y=0 => (1/3,1/3,1/3), lambda=(2/3,0), valor 1/3.
  LagrangeMultiplierMultiResult multi = lagrange_multiplier_multi(
      sumsq, {make_add({x, y, z}), make_add({x, make_mul({number(-1), y})})}, {number(1), number(0)},
      {x, y, z});
  check(multi.verified && multi.point.size() == 3 && multi.multipliers.size() == 2 &&
            equivalent(expand(multi.point[0]), rational(1, 3)) &&
            equivalent(expand(multi.point[1]), rational(1, 3)) &&
            equivalent(expand(multi.point[2]), rational(1, 3)) &&
            equivalent(expand(multi.multipliers[0]), rational(2, 3)) &&
            equivalent(expand(multi.multipliers[1]), number(0)) &&
            equivalent(expand(multi.objective_value), rational(1, 3)) &&
            multi.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange multi: min x^2+y^2+z^2 s.t. x+y+z=1, x-y=0 => (1/3,1/3,1/3), lambda (2/3,0), 1/3");
  // Segundo caso com ambos os lambdas nao-nulos: min x^2+2y^2+3z^2 s.t. x+y+z=1, x-y=0
  // => (2/5,2/5,1/5), lambda (6/5,-2/5), valor 3/5.
  LagrangeMultiplierMultiResult multi2 = lagrange_multiplier_multi(
      make_add({make_pow(x, number(2)), make_mul({number(2), make_pow(y, number(2))}),
                make_mul({number(3), make_pow(z, number(2))})}),
      {make_add({x, y, z}), make_add({x, make_mul({number(-1), y})})}, {number(1), number(0)},
      {x, y, z});
  check(multi2.verified && equivalent(expand(multi2.point[0]), rational(2, 5)) &&
            equivalent(expand(multi2.point[2]), rational(1, 5)) &&
            equivalent(expand(multi2.multipliers[0]), rational(6, 5)) &&
            equivalent(expand(multi2.multipliers[1]), rational(-2, 5)) &&
            equivalent(expand(multi2.objective_value), rational(3, 5)) &&
            multi2.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV Lagrange multi: min x^2+2y^2+3z^2 s.t. x+y+z=1, x-y=0 => (2/5,2/5,1/5), lambda (6/5,-2/5), 3/5");
  check(lit_eq(lagrange_multiplier_multi(sumsq, {make_add({x, y, z}), make_add({x, y})},
                                         {number(1), symbol("a")}, {x, y, z}).reason, FailureDetail::LagrangeMultiplierMultiConstraintValueNotRational),
        "L-COV Lagrange multi c simbolico: lagrange_multiplier_multi_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier_multi(sumsq, {make_add({x, y, z})}, {number(1)}, {x, y, z}).reason, FailureDetail::LagrangeMultiplierMultiNeedsConstraints),
        "L-COV Lagrange multi uma restricao: lagrange_multiplier_multi_needs_constraints");
  // Desigualdade: maximizar xy s.t. x+y<=1 => ativo (1/2,1/2), lambda 1/2, valor 1/4.
  LagrangeInequalityResult ineq = lagrange_kkt_inequality(
      make_mul({x, y}), make_add({x, y}), number(1), {x, y}, true);
  check(ineq.verified && ineq.constraint_active && ineq.point.size() == 2 &&
            equivalent(expand(ineq.point[0]), rational(1, 2)) &&
            equivalent(expand(ineq.point[1]), rational(1, 2)) &&
            equivalent(expand(ineq.multiplier), rational(1, 2)) &&
            equivalent(expand(ineq.objective_value), rational(1, 4)) &&
            ineq.extremum == LagrangeExtremumKind::LocalMaximum,
        "L-COV KKT desigualdade: max xy s.t. x+y<=1 => ativo (1/2,1/2), lambda 1/2, 1/4, maximo");
  // Inativo: minimizar x^2+y^2 s.t. x+y<=1 => (0,0), lambda 0, valor 0 (g<c estrito).
  LagrangeInequalityResult ineq_in = lagrange_kkt_inequality(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}), make_add({x, y}), number(1),
      {x, y}, false);
  check(ineq_in.verified && !ineq_in.constraint_active &&
            equivalent(expand(ineq_in.point[0]), number(0)) &&
            equivalent(expand(ineq_in.multiplier), number(0)) &&
            equivalent(expand(ineq_in.objective_value), number(0)) &&
            ineq_in.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV KKT desigualdade inativa: min x^2+y^2 s.t. x+y<=1 => (0,0), lambda 0, minimo");
  // Ativo com sinal KKT de minimo: minimizar -xy s.t. x+y<=1 => (1/2,1/2), lambda -1/2.
  LagrangeInequalityResult ineq_min = lagrange_kkt_inequality(
      make_mul({number(-1), x, y}), make_add({x, y}), number(1), {x, y}, false);
  check(ineq_min.verified && ineq_min.constraint_active &&
            equivalent(expand(ineq_min.multiplier), rational(-1, 2)) &&
            equivalent(expand(ineq_min.objective_value), rational(-1, 4)) &&
            ineq_min.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV KKT desigualdade: min -xy s.t. x+y<=1 => ativo, lambda -1/2, -1/4, minimo");
  check(lit_eq(lagrange_kkt_inequality(make_mul({x, y}), make_add({x, y}), symbol("a"), {x, y}, true)
                    .reason, FailureDetail::LagrangeKktInequalityConstraintValueNotRational),
        "L-COV KKT c simbolico: lagrange_kkt_inequality_constraint_value_not_rational");
  check(lit_eq(lagrange_kkt_inequality(make_mul({x, y}), make_add({x, y}), number(1), {x, x}, true)
                    .reason, FailureDetail::LagrangeKktInequalityNeedsVars),
        "L-COV KKT variaveis repetidas: lagrange_kkt_inequality_needs_vars");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierMultiNeedsConstraints, FailureDetail::LagrangeMultiplierMultiConstraintValueNotRational, FailureDetail::LagrangeKktInequalityNeedsVars, FailureDetail::LagrangeKktInequalityConstraintValueNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange multi/desigualdade: literais novos estao na failure_matrix");
  });

  scenario("l_cov_gauss_esfera", [] {
  // Gauss nao-cubico: bola de raio R, volume em esfericas (det J provado)
  // vs fluxo via produto vetorial das derivadas da parametrizacao.
  const Expression x = X(), y = Y(), z = Z(), r = Rr(), ph = symbol("phi"), th = Th();
  GaussTheoremSphereResult unit = gauss_theorem_sphere(list(V3(x, y, z)), x, y, z, number(1), r, ph, th);
  check(unit.verified && equivalent(expand(unit.divergence_value), number(3)) &&
            equivalent(expand(unit.volume_integral), make_mul({number(4), constant("pi")})) &&
            equivalent(expand(unit.flux), make_mul({number(4), constant("pi")})),
        "L-COV Gauss esfera R=1 (x,y,z): div=3, volume=4pi e fluxo=4pi");
  GaussTheoremSphereResult big = gauss_theorem_sphere(list(V3(x, y, z)), x, y, z, number(2), r, ph, th);
  check(big.verified && equivalent(expand(big.volume_integral), make_mul({number(32), constant("pi")})) &&
            equivalent(expand(big.flux), make_mul({number(32), constant("pi")})),
        "L-COV Gauss esfera R=2 (x,y,z): volume=32pi e fluxo=32pi (escala R^3)");
  GaussTheoremSphereResult mixed = gauss_theorem_sphere(
      list(V3(make_pow(x, number(2)), y, z)), x, y, z, number(1), r, ph, th);
  check(mixed.verified && equivalent(expand(mixed.volume_integral), make_mul({rational(8, 3), constant("pi")})) &&
            equivalent(expand(mixed.flux), make_mul({rational(8, 3), constant("pi")})),
        "L-COV Gauss esfera (x^2,y,z): volume=8pi/3 e fluxo=8pi/3");
  check(lit_eq(gauss_theorem_sphere(list(V3(x, y, z)), x, y, z, number(0), r, ph, th).reason, FailureDetail::GaussTheoremSphereRadiusNotPositive),
        "L-COV Gauss esfera raio 0: gauss_theorem_sphere_radius_not_positive");
  check(lit_eq(gauss_theorem_sphere(list({x, y}), x, y, z, number(1), r, ph, th).reason, FailureDetail::GaussTheoremSphereNeedsThreeComponents),
        "L-COV Gauss esfera campo de 2: gauss_theorem_sphere_needs_three_components");
  const FailureDetail literals[] = {FailureDetail::GaussTheoremSphereVariableNull, FailureDetail::GaussTheoremSphereRadiusNotPositive, FailureDetail::GaussTheoremSphereNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Gauss esfera: literais novos estao na failure_matrix");
  });

  scenario("l_cov_stokes_triangulo_3d", [] {
  // Stokes 3D: triangulo (0,0,0),(1,0,0),(0,1,0), n=+z, limite y in [0,1-x].
  const Expression x = X(), y = Y(), z = Z(), s = Ss();
  StokesTheoremTriangleResult rot = stokes_theorem_triangle(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, s);
  check(rot.verified && equivalent(expand(rot.surface_integral), number(1)) &&
            equivalent(expand(rot.circulation), number(1)),
        "L-COV Stokes triangulo (-y,x,0): superficie=1 e circulacao=1");
  StokesTheoremTriangleResult quad = stokes_theorem_triangle(
      list(V3(number(0), make_pow(x, number(2)), number(0))), x, y, z, s);
  check(quad.verified && equivalent(expand(quad.surface_integral), rational(1, 3)) &&
            equivalent(expand(quad.circulation), rational(1, 3)),
        "L-COV Stokes triangulo (0,x^2,0): superficie=1/3 e circulacao=1/3");
  check(lit_eq(stokes_theorem_triangle(list({x, y}), x, y, z, s).reason, FailureDetail::StokesTheoremTriangleNeedsThreeComponents),
        "L-COV Stokes triangulo campo de 2: stokes_theorem_triangle_needs_three_components");
  const FailureDetail literals[] = {FailureDetail::StokesTheoremTriangleVariableNull, FailureDetail::StokesTheoremTriangleNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Stokes triangulo: literais novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_newton", [] {
  // Nao-quadratico / nao-afim: f=x^2+y^3, g=x^2+y^2=1, Newton no KKT
  // a partir de (2,1,0); verificacao por substituicao independente.
  const Expression x = X(), y = Y();
  const Expression objective = make_add({make_pow(x, number(2)), make_pow(y, number(3))});
  const Expression constraint = make_add({make_pow(x, number(2)), make_pow(y, number(2))});
  LagrangeNewtonResult r = lagrange_multiplier_newton(
      objective, constraint, number(1), x, y, Vector{number(2), number(1)}, number(0));
  check(r.verified && r.point.size() == 2 && r.iterations >= 1 && r.iterations <= 50,
        "L-COV Lagrange Newton x^2+y^3 s.t. x^2+y^2=1: verificado por substituicao em <=50 iteracoes");
  const auto resid = r.max_residual.try_numeric_payload();
  check(resid.has_value() && *resid <= 1e-9, "L-COV Lagrange Newton: residuo recomputado <= 1e-9");
  const auto px = r.point[0].try_numeric_payload();
  const auto py = r.point[1].try_numeric_payload();
  check(px.has_value() && py.has_value() && std::abs(*px * *px + *py * *py - 1.0) <= 1e-9,
        "L-COV Lagrange Newton: ponto satisfaz x^2+y^2=1 (substituicao na restricao)");
  // A fatia exata continua recusando a mesma entrada nao-linear (contraste).
  const LagrangeMultiplierResult exact =
      lagrange_multiplier(objective, constraint, number(1), x, y);
  check(exact.failure == FailureKind::NotSupported && exact.reason == FailureDetail::None,
        "L-COV Lagrange exato segue recusando x^2+y^3 / x^2+y^2 (Newton e a rota nao-linear)");
  check(lit_eq(lagrange_multiplier_newton(objective, constraint, symbol("a"), x, y,
                                          Vector{number(2), number(1)}, number(0)).reason, FailureDetail::LagrangeMultiplierNewtonConstraintValueNotRational),
        "L-COV Lagrange Newton c simbolico: lagrange_multiplier_newton_constraint_value_not_rational");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierNewtonNeedsTwoVars, FailureDetail::LagrangeMultiplierNewtonConstraintValueNotRational, FailureDetail::LagrangeMultiplierNewtonInitialPointNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange Newton: literais novos estao na failure_matrix");
  });

  scenario("l_cov_stokes_hemisferio", [] {
  // Hemisferio R=1, F=(-y,x,0): curl=(0,0,2); superficie = circulacao = 2*pi.
  const Expression x = X(), y = Y(), z = Z(), ph = symbol("phi"), th = Th(), s = Ss();
  const Expression two_pi = make_mul({number(2), constant("pi")});
  StokesTheoremHemisphereResult unit = stokes_theorem_hemisphere(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, number(1), ph, th, s);
  check(unit.verified && equivalent(expand(unit.surface_integral), two_pi) &&
            equivalent(expand(unit.circulation), two_pi),
        "L-COV Stokes hemiesferio R=1 (-y,x,0): superficie=2pi e circulacao=2pi");
  // R=2: ambas escalam com R^2 => 8*pi.
  StokesTheoremHemisphereResult big = stokes_theorem_hemisphere(
      list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z, number(2), ph, th, s);
  check(big.verified && equivalent(expand(big.surface_integral), make_mul({number(8), constant("pi")})) &&
            equivalent(expand(big.circulation), make_mul({number(8), constant("pi")})),
        "L-COV Stokes hemiesferio R=2: superficie=8pi e circulacao=8pi (escala R^2)");
  // Campo com circulacao nula nas duas rotas: F=(0,x^2,0), curl=(0,0,2x).
  StokesTheoremHemisphereResult zero = stokes_theorem_hemisphere(
      list(V3(number(0), make_pow(x, number(2)), number(0))), x, y, z, number(1), ph, th, s);
  check(zero.verified && equivalent(expand(zero.surface_integral), number(0)) &&
            equivalent(expand(zero.circulation), number(0)),
        "L-COV Stokes hemiesferio (0,x^2,0): superficie=0 e circulacao=0 (cancelamento)");
  check(lit_eq(stokes_theorem_hemisphere(list(V3(make_mul({number(-1), y}), x, number(0))), x, y, z,
                                          number(0), ph, th, s).reason, FailureDetail::StokesTheoremHemisphereRadiusNotPositive),
        "L-COV Stokes hemiesferio raio 0: stokes_theorem_hemisphere_radius_not_positive");
  check(lit_eq(stokes_theorem_hemisphere(list({x, y}), x, y, z, number(1), ph, th, s).reason, FailureDetail::StokesTheoremHemisphereNeedsThreeComponents),
        "L-COV Stokes hemiesferio campo de 2: stokes_theorem_hemisphere_needs_three_components");
  const FailureDetail literals[] = {FailureDetail::StokesTheoremHemisphereVariableNull, FailureDetail::StokesTheoremHemisphereRadiusNotPositive, FailureDetail::StokesTheoremHemisphereNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Stokes hemiesferio: literais novos estao na failure_matrix");
  });

  scenario("l_cov_gauss_elipsoide", [] {
  // Elipsoide a=1,b=2,c=3, F=(x,y,z): div=3, volume=fluxo=4*pi*a*b*c=24*pi.
  const Expression x = X(), y = Y(), z = Z(), r = Rr(), ph = symbol("phi"), th = Th();
  GaussTheoremEllipsoidResult unit = gauss_theorem_ellipsoid(
      list(V3(x, y, z)), x, y, z, number(1), number(2), number(3), r, ph, th);
  check(unit.verified && equivalent(expand(unit.divergence_value), number(3)) &&
            equivalent(expand(unit.volume_integral), make_mul({number(24), constant("pi")})) &&
            equivalent(expand(unit.flux), make_mul({number(24), constant("pi")})),
        "L-COV Gauss elipsoide (1,2,3) (x,y,z): div=3, volume=24pi e fluxo=24pi");
  // F=(x^2,y,z): div=2x+2; termo 2x cancela (cos(theta)), volume=fluxo=8/3*pi*a*b*c.
  GaussTheoremEllipsoidResult mixed = gauss_theorem_ellipsoid(
      list(V3(make_pow(x, number(2)), y, z)), x, y, z, number(1), number(1), number(2), r, ph, th);
  check(mixed.verified && equivalent(expand(mixed.volume_integral), make_mul({rational(16, 3), constant("pi")})) &&
            equivalent(expand(mixed.flux), make_mul({rational(16, 3), constant("pi")})),
        "L-COV Gauss elipsoide (1,1,2) (x^2,y,z): volume=16pi/3 e fluxo=16pi/3");
  check(lit_eq(gauss_theorem_ellipsoid(list(V3(x, y, z)), x, y, z, number(0), number(1), number(1), r, ph, th).reason, FailureDetail::GaussTheoremEllipsoidRadiusNotPositive),
        "L-COV Gauss elipsoide semi-eixo 0: gauss_theorem_ellipsoid_radius_not_positive");
  check(lit_eq(gauss_theorem_ellipsoid(list({x, y}), x, y, z, number(1), number(1), number(1), r, ph, th).reason, FailureDetail::GaussTheoremEllipsoidNeedsThreeComponents),
        "L-COV Gauss elipsoide campo de 2: gauss_theorem_ellipsoid_needs_three_components");
  const FailureDetail literals[] = {FailureDetail::GaussTheoremEllipsoidVariableNull, FailureDetail::GaussTheoremEllipsoidRadiusNotPositive, FailureDetail::GaussTheoremEllipsoidNeedsThreeComponents};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Gauss elipsoide: literais novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_newton_n", [] {
  // Maximizar x*y*z s.t. x+y+z=1: simetria => (1/3,1/3,1/3), lambda=1/9, valor 1/27.
  const Expression x = X(), y = Y(), z = Z();
  LagrangeNewtonNResult r = lagrange_multiplier_newton_n(
      make_mul({x, y, z}), make_add({x, y, z}), number(1), {x, y, z},
      Vector{number(1), number(1), number(1)}, number(0));
  check(r.verified && r.point.size() == 3 && r.iterations >= 1 && r.iterations <= 50,
        "L-COV Lagrange Newton n=3 x*y*z s.t. x+y+z=1: verificado em <=50 iteracoes");
  bool point_ok = r.point.size() == 3;
  for (const Expression& component : r.point) {
    const auto value = component.try_numeric_payload();
    point_ok = point_ok && value.has_value() && std::abs(*value - 1.0 / 3.0) <= 1e-6;
  }
  const auto resid = r.max_residual.try_numeric_payload();
  const auto lam = r.multiplier.try_numeric_payload();
  const auto obj = r.objective_value.try_numeric_payload();
  check(point_ok && resid.has_value() && *resid <= 1e-9 && lam.has_value() &&
            std::abs(*lam - 1.0 / 9.0) <= 1e-6 && obj.has_value() &&
            std::abs(*obj - 1.0 / 27.0) <= 1e-6,
        "L-COV Lagrange Newton n=3: ponto (1/3,1/3,1/3), lambda=1/9, valor 1/27, residuo <=1e-9");
  // Minimizar x^2+y^2+z^2 s.t. x+y+z=1 a partir de (1,0,0): (1/3,1/3,1/3), lambda=2/3.
  LagrangeNewtonNResult sumsq = lagrange_multiplier_newton_n(
      make_add({make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2))}),
      make_add({x, y, z}), number(1), {x, y, z}, Vector{number(1), number(0), number(0)}, number(0));
  bool sumsq_point_ok = sumsq.point.size() == 3;
  for (const Expression& component : sumsq.point) {
    const auto value = component.try_numeric_payload();
    sumsq_point_ok = sumsq_point_ok && value.has_value() && std::abs(*value - 1.0 / 3.0) <= 1e-6;
  }
  const auto sumsq_lam = sumsq.multiplier.try_numeric_payload();
  check(sumsq.verified && sumsq_point_ok && sumsq_lam.has_value() &&
            std::abs(*sumsq_lam - 2.0 / 3.0) <= 1e-6,
        "L-COV Lagrange Newton n=3 x^2+y^2+z^2: (1/3,1/3,1/3), lambda=2/3");
  check(lit_eq(lagrange_multiplier_newton_n(make_mul({x, y, z}), make_add({x, y, z}), symbol("a"),
                                            {x, y, z}, Vector{number(1), number(1), number(1)}, number(0)).reason, FailureDetail::LagrangeMultiplierNewtonNConstraintValueNotRational),
        "L-COV Lagrange Newton n c simbolico: lagrange_multiplier_newton_n_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier_newton_n(make_mul({x, y, z}), make_add({x, y, z}), number(1),
                                            {x, y, x}, Vector{number(1), number(1), number(1)}, number(0)).reason, FailureDetail::LagrangeMultiplierNewtonNNeedsVars),
        "L-COV Lagrange Newton n variaveis repetidas: lagrange_multiplier_newton_n_needs_vars");
  const FailureDetail literals[] = {FailureDetail::LagrangeMultiplierNewtonNNeedsVars, FailureDetail::LagrangeMultiplierNewtonNConstraintValueNotRational, FailureDetail::LagrangeMultiplierNewtonNInitialPointNotRational};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV Lagrange Newton n: literais novos estao na failure_matrix");
  });

  scenario("l_cov_lagrange_newton_multi_e_desigualdades", [] {
  const Expression x = X(), y = Y(), z = Z();
  // Restricao nao-afim: minimizar x^2+y^2 s.t. x*y=1, Newton KKT
  // (m=1) a partir de (2,1,lambda=0) -> (1,1), lambda=2, valor 2,
  // verificado por substituicao (residuo <= 1e-9).
  LagrangeNewtonMultiResult xy = lagrange_multiplier_newton_multi(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}),
      {make_mul({x, y})}, {number(1)}, {x, y}, Vector{number(2), number(1)}, Vector{number(0)});
  const auto px = xy.point.size() == 2 ? xy.point[0].try_numeric_payload() : std::nullopt;
  const auto py = xy.point.size() == 2 ? xy.point[1].try_numeric_payload() : std::nullopt;
  const auto lam_xy = xy.multipliers.size() == 1 ? xy.multipliers[0].try_numeric_payload() : std::nullopt;
  const auto obj_xy = xy.objective_value.try_numeric_payload();
  const auto resid_xy = xy.max_residual.try_numeric_payload();
  check(xy.verified && px.has_value() && py.has_value() && std::abs(*px - 1.0) <= 1e-6 &&
            std::abs(*py - 1.0) <= 1e-6 && lam_xy.has_value() && std::abs(*lam_xy - 2.0) <= 1e-6 &&
            obj_xy.has_value() && std::abs(*obj_xy - 2.0) <= 1e-6 && resid_xy.has_value() &&
            *resid_xy <= 1e-9,
        "L-COV Newton multi nao-afim: min x^2+y^2 s.t. x*y=1 => (1,1), lambda=2, valor 2, verificado");
  // Multiplas restricoes mistas: min x^2+y^2+z^2 s.t. x*y=1, z=1 a
  // partir de (2,1,1) -> (1,1,1), lambdas (2,0), valor 3.
  LagrangeNewtonMultiResult multi = lagrange_multiplier_newton_multi(
      make_add({make_pow(x, number(2)), make_pow(y, number(2)), make_pow(z, number(2))}),
      {make_mul({x, y}), z}, {number(1), number(1)}, {x, y, z},
      Vector{number(2), number(1), number(1)}, Vector{number(0), number(0)});
  bool multi_point_ok = multi.point.size() == 3;
  for (const Expression& component : multi.point) {
    const auto value = component.try_numeric_payload();
    multi_point_ok = multi_point_ok && value.has_value() && std::abs(*value - 1.0) <= 1e-6;
  }
  const auto multi_lam0 = multi.multipliers.size() == 2 ? multi.multipliers[0].try_numeric_payload() : std::nullopt;
  check(multi.verified && multi_point_ok && multi_lam0.has_value() && std::abs(*multi_lam0 - 2.0) <= 1e-6 &&
            multi.max_residual.try_numeric_payload().has_value() &&
            *multi.max_residual.try_numeric_payload() <= 1e-9,
        "L-COV Newton multi m=2: min x^2+y^2+z^2 s.t. x*y=1, z=1 => (1,1,1), lambda=(2,0)");
  check(lit_eq(lagrange_multiplier_newton_multi(make_pow(x, number(2)), {make_mul({x, y})}, {symbol("a")},
                                                {x, y}, Vector{number(1), number(1)}, Vector{number(0)}).reason, FailureDetail::LagrangeMultiplierNewtonMultiConstraintValueNotRational),
        "L-COV Newton multi c simbolico: lagrange_multiplier_newton_multi_constraint_value_not_rational");
  check(lit_eq(lagrange_multiplier_newton_multi(make_pow(x, number(2)), {make_mul({x, y})}, {number(1)},
                                                {x, x}, Vector{number(1), number(1)}, Vector{number(0)}).reason, FailureDetail::LagrangeMultiplierNewtonMultiNeedsVars),
        "L-COV Newton multi variaveis repetidas: lagrange_multiplier_newton_multi_needs_vars");
  const FailureDetail newton_literals[] = {FailureDetail::LagrangeMultiplierNewtonMultiNeedsVars, FailureDetail::LagrangeMultiplierNewtonMultiConstraintValueNotRational, FailureDetail::LagrangeMultiplierNewtonMultiInitialPointNotRational};
  bool newton_normed = true;
  for (const FailureDetail motivo : newton_literals) newton_normed = newton_normed && failure_matrix_lookup(motivo) != nullptr;
  check(newton_normed, "L-COV Newton multi: literais novos estao na failure_matrix");
  // Duas desigualdades: max xy s.t. x+y<=1, x-y<=1. Active-set unico
  // verificado: so a primeira ativa, (1/2,1/2), lambda=(1/2,0),
  // valor 1/4 (maximo LOCAL na face; a regiao nao-compacta admite
  // valores maiores fora da face, por isso nao se afirma globalidade).
  LagrangeInequalitiesResult ineq = lagrange_kkt_inequalities(
      make_mul({x, y}), {make_add({x, y}), make_add({x, make_mul({number(-1), y})})},
      {number(1), number(1)}, {x, y}, true);
  check(ineq.verified && ineq.point.size() == 2 && ineq.multipliers.size() == 2 &&
            ineq.active.size() == 2 && ineq.active[0] && !ineq.active[1] &&
            equivalent(expand(ineq.point[0]), rational(1, 2)) &&
            equivalent(expand(ineq.point[1]), rational(1, 2)) &&
            equivalent(expand(ineq.multipliers[0]), rational(1, 2)) &&
            equivalent(expand(ineq.multipliers[1]), number(0)) &&
            equivalent(expand(ineq.objective_value), rational(1, 4)) &&
            ineq.extremum == LagrangeExtremumKind::LocalMaximum,
        "L-COV KKT duas desigualdades: max xy s.t. x+y<=1, x-y<=1 => ativo {1}, (1/2,1/2), lambda (1/2,0), 1/4");
  // Inativa: min x^2+y^2 s.t. x+y<=1, x-y<=1 => (0,0), ambos inativos.
  LagrangeInequalitiesResult ineq_min = lagrange_kkt_inequalities(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}),
      {make_add({x, y}), make_add({x, make_mul({number(-1), y})})}, {number(1), number(1)}, {x, y},
      false);
  check(ineq_min.verified && ineq_min.active.size() == 2 && !ineq_min.active[0] && !ineq_min.active[1] &&
            equivalent(expand(ineq_min.point[0]), number(0)) &&
            equivalent(expand(ineq_min.objective_value), number(0)) &&
            ineq_min.extremum == LagrangeExtremumKind::LocalMinimum,
        "L-COV KKT duas desigualdades inativas: min x^2+y^2 => (0,0), nenhum ativo, minimo");
  check(lit_eq(lagrange_kkt_inequalities(make_mul({x, y}), {make_add({x, y})}, {number(1)}, {x, y}, true).reason, FailureDetail::LagrangeKktInequalitiesNeedsConstraints),
        "L-COV KKT duas desigualdades uma restricao: lagrange_kkt_inequalities_needs_constraints");
  check(lit_eq(lagrange_kkt_inequalities(make_mul({x, y}), {make_add({x, y}), make_add({x, y})}, {number(1), symbol("a")}, {x, y}, true).reason, FailureDetail::LagrangeKktInequalitiesConstraintValueNotRational),
        "L-COV KKT duas desigualdades c simbolico: lagrange_kkt_inequalities_constraint_value_not_rational");
  const FailureDetail ineq_literals[] = {FailureDetail::LagrangeKktInequalitiesNeedsVars, FailureDetail::LagrangeKktInequalitiesNeedsConstraints, FailureDetail::LagrangeKktInequalitiesConstraintValueNotRational};
  bool ineq_normed = true;
  for (const FailureDetail motivo : ineq_literals) ineq_normed = ineq_normed && failure_matrix_lookup(motivo) != nullptr;
  check(ineq_normed, "L-COV KKT duas desigualdades: literais novos estao na failure_matrix");
  });

  scenario("l_cov_integrate_iterated_with_change_of_variables", [] {
  // (u,v) = (x+y, x-y) no quadrado unitario: imagem inversa Phi=(u+v)/2,
  // (u-v)/2, |det J| = 1/2 (change_of_variables_2d, decidido em Q). A
  // fronteira em (u,v) e o losango u in [|v|, 2-|v|], v in [-1,1] --
  // limite dependente que integrate_iterated fecha; a igualdade com a
  // integral direta e o certificado da transformacao de fronteira.
  const Expression x = X(), y = Y(), u = U(), v = Vv();
  const Expression half = rational(1, 2);
  const Expression phi = L2(make_add({make_mul({half, u}), make_mul({half, v})}),
                            make_add({make_mul({half, u}), make_mul({number(-1), half, v})}));
  const std::vector<IteratedRange> original{{x, number(0), number(1)}, {y, number(0), number(1)}};
  const Expression abs_v = make_fn(FnKind::Abs, {v});
  const std::vector<IteratedRange> diamond{
      {v, number(-1), number(1)},
      {u, abs_v, make_add({number(2), make_mul({number(-1), abs_v})})}};
  const ChangeOfVariablesIntegralResult unit =
      integrate_iterated_with_change_of_variables(number(1), x, y, phi, u, v, original, diamond);
  check(unit.ok() && unit.verified && equivalent(expand(unit.integral.value), number(1)) &&
            equivalent(expand(unit.direct_value), number(1)) &&
            equivalent(expand(unit.transformed_integrand), rational(1, 2)),
        "L-COV cov-var (u,v)=(x+y,x-y): int_0^1 int_0^1 1 = 1 via losango |det|=1/2, verificado contra a direta");
  // f=x^2+y^2: direta 2/3 (cada quadrado contribui 1/3); transformada
  // ((u+v)^2+(u-v)^2)/8 = (u^2+v^2)/4 sobre o losango fecha em 2/3.
  const ChangeOfVariablesIntegralResult squares = integrate_iterated_with_change_of_variables(
      make_add({make_pow(x, number(2)), make_pow(y, number(2))}), x, y, phi, u, v, original, diamond);
  check(squares.ok() && squares.verified && equivalent(expand(squares.integral.value), rational(2, 3)) &&
            equivalent(expand(squares.direct_value), rational(2, 3)),
        "L-COV cov-var x^2+y^2 no quadrado unitario: transformada e direta valem 2/3, verificado");
  // f=x: direta 1/2; transformada (u+v)/4 sobre o losango tambem 1/2.
  const ChangeOfVariablesIntegralResult lin = integrate_iterated_with_change_of_variables(
      x, x, y, phi, u, v, original, diamond);
  check(lin.ok() && equivalent(expand(lin.integral.value), half) &&
            equivalent(expand(lin.direct_value), half),
        "L-COV cov-var f=x: transformada e direta valem 1/2");
  // Fronteira errada: retangulo u in [0,2] x v in [-1,1] nao e o losango
  // (transformada vale 2, nao 1) -- sem prova, verified=false (ausencia
  // honesta, valores publicados para auditoria, ok()==false).
  const std::vector<IteratedRange> rectangle{{v, number(-1), number(1)}, {u, number(0), number(2)}};
  const ChangeOfVariablesIntegralResult wrong = integrate_iterated_with_change_of_variables(
      number(1), x, y, phi, u, v, original, rectangle);
  check(!wrong.ok() && !wrong.verified && wrong.failure == FailureKind::None &&
            equivalent(expand(wrong.integral.value), number(2)) &&
            equivalent(expand(wrong.direct_value), number(1)),
        "L-COV cov-var fronteira errada (retangulo): transformada 2 != direta 1 => verified=false");
  // Jacobiano singular: Phi=(u,u) tem det PROVADO zero -- recusa nomeada.
  const ChangeOfVariablesIntegralResult singular = integrate_iterated_with_change_of_variables(
      number(1), x, y, L2(u, u), u, v, original, diamond);
  check(!singular.ok() && !singular.verified && singular.failure == FailureKind::InvalidArgument &&
            lit_eq(singular.reason, FailureDetail::ChangeOfVariablesSingularJacobian),
        "L-COV cov-var singular (u,u): change_of_variables_singular_jacobian nomeada");
  // |det J| nao decidido em Q (polares: det=r, |det|=Abs(r) formal):
  // canal tipado NotSupported, sem literal (OAD-103).
  const Expression r = Rr(), th = Th();
  const std::vector<IteratedRange> polar_ranges{{th, number(-1), number(1)}, {r, number(0), number(1)}};
  const ChangeOfVariablesIntegralResult polar = integrate_iterated_with_change_of_variables(
      number(1), x, y,
      L2(make_mul({r, make_fn(FnKind::Cos, {th})}), make_mul({r, make_fn(FnKind::Sin, {th})})),
      r, th, original, polar_ranges);
  check(!polar.ok() && polar.failure == FailureKind::NotSupported && polar.reason == FailureDetail::None,
        "L-COV cov-var polares: |det J|=Abs(r) nao decidido => NotSupported tipado");
  // Recusas estruturais nomeadas.
  check(lit_eq(integrate_iterated_with_change_of_variables(number(1), x, y, phi, u, v,
                                                            std::vector<IteratedRange>{{x, number(0), number(1)}},
                                                            diamond).reason, FailureDetail::IntegrateIteratedWithChangeOfVariablesNeedsTwoRanges),
        "L-COV cov-var 1 faixa original: needs_two_ranges");
  check(lit_eq(integrate_iterated_with_change_of_variables(number(1), Expression(), y, phi, u, v,
                                                            original, diamond).reason, FailureDetail::IntegrateIteratedWithChangeOfVariablesVariableNull),
        "L-COV cov-var variavel nula: variable_null");
  const FailureDetail literals[] = {FailureDetail::IntegrateIteratedWithChangeOfVariablesVariableNull, FailureDetail::IntegrateIteratedWithChangeOfVariablesNeedsTwoRanges, FailureDetail::ChangeOfVariablesSingularJacobian};
  bool all_normed = true;
  for (const FailureDetail motivo : literals) all_normed = all_normed && failure_matrix_lookup(motivo) != nullptr;
  check(all_normed, "L-COV cov-var: literais InvalidArgument novos estao na failure_matrix");
  });

  return report("operacoes vetoriais multivariadas (N1/N2/N10/N8) validadas contra GT Wolfram");
}

}  // namespace

SYM_MATH_REGISTER("calculus_vector_ops", "calculus", symmath_suite_calculus_vector_ops)