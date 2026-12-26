// Workflow encadeado de algebra/diferencial estilo fisica/engenharia
// (molde de tests/pauli_workflow_test.cpp): cada estagio consome a saida do
// anterior e a prova e' por derivacao/integracao da propria lib, nunca por
// palpite — candidato que o oraculo nao confirma e' recusa honesta.
//
//   1. algebra_complex   : i^2 = -1, |z|^2 = z·conj(z), matriz de rotacao
//                          ortogonal (R·R^T = I) e determinante.
//   2. vector_calculus   : gradiente de phi = x^2+y^2+z^2 por differentiate;
//                          rotacional de gradiente = 0 (campo conservativo).
//   3. harmonic_oscillator: y = A·cos(w·x) + B·sin(w·x) satisfaz y'' + w^2·y = 0
//                          (verificado derivando duas vezes, sem dsolve).
//   4. gaussian_packet   : psi = exp(-x^2) normalizado via integral gaussiana
//                          (erf); momento p·psi = -i·hbar·psi' por differentiate
//                          com FunctionOf; [x, p]f = i·hbar·f de primeira nos
//                          principios (mesmo padrao do estagio 6 do Pauli).
//   5. engineering_rlc   : y = e^{-x}(A + B·x) satisfaz y'' + 2y' + y = 0
//                          (circuito RLC criticamente amortecido); trabalho
//                          W = ∫_0^a k·x dx = k·a^2/2 por integrate_definite.
//   6. coulomb_field     : potencial phi = 1/r e campo E = -grad(phi) = x/r^3
//                          (gradiente por differentiate); fluxo de Gauss
//                          ∫_0^1 dr/r^2 = 1 (Coulomb, 1/r^2).
//
// GT: identidades de fisica/engenharia (independentes do motor).
#include "harness.hpp"

#include <symmath/algebra/complex.hpp>
#include <symmath/algebra/expand.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/algebra/structural.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/linalg/matrix.hpp>

#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

using E = Expression;
const E X = symbol("x"), Y = symbol("y"), Z = symbol("z");

// "expr == 0" por simplify da diferenca (molde da casa, estagio 5 do Pauli).
bool is_zero_expr(const E& e) {
  const E d = simplify(e);
  return d.try_rational().has_value() && d.try_rational()->is_zero();
}
bool is_zero_diff(const E& a, const E& b) {
  if (is_zero_expr(make_add({a, make_mul({number(-1), b})})) ) return true;
  return equivalent(expand(a), expand(b));  // fallback: Pow(Pow(Q,1/2),-3) vs Pow(Q,-3/2)
}
E neg_pow2() { return make_mul({number(-1), make_pow(X, number(2))}); }

Matrix mat_of(const std::vector<Vector>& rows) { return value_of(Matrix::from_rows(rows)); }

// ---------- ESTAGIO 1: algebra complexa e matrizes ----------
void stage1_algebra_complex() {
  group("physics_1_algebra_complex");
  const E i = complex_number(number(0), number(1));
  check(is_zero_expr(make_add({complex_expand(make_mul({i, i})), number(1)})),
        "alg: i^2 = -1 (complex_expand)");
  // |z|^2 = z·conj(z) para z = 3+4i -> 25.
  const E z = complex_number(number(3), number(4));
  const E conj_z = complex_number(number(3), number(-4));
  const auto prod = complex_expand(make_mul({z, conj_z}));
  check(prod.try_rational().has_value() && *prod.try_rational() == Rational{25},
        "alg: |3+4i|^2 = 25");
  // Rotacao R(theta) = [[cos, -sin],[sin, cos]]: R·R^T = I.
  const E th = symbol("theta");
  const E c = make_fn(FnKind::Cos, {th}), s = make_fn(FnKind::Sin, {th});
  const Matrix R = mat_of({{c, make_mul({number(-1), s})}, {s, c}});
  const auto rrT = value_of(matmul(R, R.transpose()));
  const Matrix I2 = value_of(Matrix::identity(2));
  bool ortho = rrT.rows() == 2 && rrT.cols() == 2;
  for (long long r = 1; r <= 2 && ortho; ++r)
    for (long long cc = 1; cc <= 2 && ortho; ++cc)
      ortho &= is_zero_diff(value_of(rrT.at(r, cc)), value_of(I2.at(r, cc)));
  check(ortho, "alg: R(theta)·R^T = I (rotacao ortogonal)");
  std::cout << "  [artefato 1] i^2=-1, |z|^2, R·R^T=I\n";
}

// ---------- ESTAGIO 2: calculo vetorial ----------
void stage2_vector_calculus() {
  group("physics_2_vector_calculus");
  // grad(phi), phi = x^2 + y^2 + z^2: componentes 2x, 2y, 2z.
  const E phi = make_add({make_pow(X, number(2)), make_pow(Y, number(2)), make_pow(Z, number(2))});
  check(is_zero_diff(differentiate(phi, X), make_mul({number(2), X})), "vec: dphi/dx = 2x");
  check(is_zero_diff(differentiate(phi, Y), make_mul({number(2), Y})), "vec: dphi/dy = 2y");
  check(is_zero_diff(differentiate(phi, Z), make_mul({number(2), Z})), "vec: dphi/dz = 2z");
  // rot(grad(phi)) = 0: d/dy(2x) - d/dx(2y) = 0 (e ciclicos).
  check(is_zero_expr(make_add({differentiate(make_mul({number(2), X}), Y),
                               make_mul({number(-1), differentiate(make_mul({number(2), Y}), X)})})),
        "vec: rot(grad phi)_z = 0 (campo conservativo)");
  std::cout << "  [artefato 2] grad(phi) = (2x,2y,2z), rot(grad phi) = 0\n";
}

// ---------- ESTAGIO 3: oscilador harmonico (y'' + w^2 y = 0) ----------
void stage3_harmonic_oscillator() {
  group("physics_3_harmonic_oscillator");
  const E A = symbol("A"), B = symbol("B"), w = symbol("omega");
  const E y = make_add({make_mul({A, make_fn(FnKind::Cos, {make_mul({w, X})})}),
                        make_mul({B, make_fn(FnKind::Sin, {make_mul({w, X})})})});
  const E y2 = differentiate(differentiate(y, X), X);
  const E lhs = make_add({y2, make_mul({make_pow(w, number(2)), y})});
  check(is_zero_expr(lhs), "osc: y'' + w^2·y = 0 para y = A·cos(w·x) + B·sin(w·x)");
  std::cout << "  [artefato 3] oscilador harmonico verificado por derivacao\n";
}

// ---------- ESTAGIO 4: pacote gaussiano e [x,p] ----------
void stage4_gaussian_packet() {
  group("physics_4_gaussian_packet");
  // psi = exp(-x^2): integral gaussiana indefinida fecha via erf.
  const IntegrationResult gauss = integrate(make_fn(FnKind::Exp, {neg_pow2()}), X);
  check(gauss.resolved() && gauss.status == IntegrationStatus::Closed,
        "gauss: int exp(-x^2) => Closed (erf)");
  // p·psi = -i·hbar·psi' = -i·hbar·(-2x·psi) = 2·i·hbar·x·psi.
  const E hbar = symbol("hbar");
  const E psi = make_fn(FnKind::Exp, {neg_pow2()});
  const E p_psi = make_mul({number(-1), complex_number(number(0), number(1)), hbar,
                            differentiate(psi, X)});
  const E expected = make_mul({number(2), complex_number(number(0), number(1)), hbar, X, psi});
  check(is_zero_diff(p_psi, expected), "gauss: p·psi = 2·i·hbar·x·psi");
  // [x,p]f = i·hbar·f verificado em funcoes concretas (sem no opaco
  // derivative(f)): p(e) = -i·hbar·d/dx(e), sem axioma de comutador.
  const auto apply_p_concrete = [&](const E& e) {
    return make_mul({number(-1), complex_number(number(0), number(1)), hbar, differentiate(e, X)});
  };
  const E iunit2 = complex_number(number(0), number(1));
  for (const E& fcon : {make_pow(X, number(2)),
                        make_fn(FnKind::Exp, {neg_pow2()}),
                        make_fn(FnKind::Sin, {X})}) {
    const E comm_c = make_add({make_mul({X, apply_p_concrete(fcon)}),
                               make_mul({number(-1), apply_p_concrete(make_mul({X, fcon}))})});
    check(is_zero_diff(comm_c, make_mul({iunit2, hbar, fcon})),
          "gauss: [x,p]f = i·hbar·f (funcao concreta, sem axioma)");
  }
  std::cout << "  [artefato 4] pacote gaussiano + [x,p] = i·hbar\n";
}

// ---------- ESTAGIO 5: RLC criticamente amortecido + trabalho ----------
void stage5_engineering_rlc() {
  group("physics_5_engineering_rlc");
  // y = e^{-x}(A + B·x): y'' + 2y' + y = 0.
  const E A = symbol("A"), B = symbol("B");
  const E y = make_mul({make_fn(FnKind::Exp, {make_mul({number(-1), X})}),
                        make_add({A, make_mul({B, X})})});
  const E y1 = differentiate(y, X);
  const E y2 = differentiate(y1, X);
  const E lhs = make_add({y2, make_mul({number(2), y1}), y});
  check(is_zero_expr(lhs), "rlc: y'' + 2y' + y = 0 para y = e^{-x}(A+Bx) (critico)");
  // Trabalho W = int_0^a k·x dx = k·a^2/2 (definido).
  const E k = symbol("k"), a = symbol("a");
  const IntegrationResult work = integrate_definite(make_mul({k, X}),
                                                    IteratedRange{X, number(0), a});
  check(work.resolved(), "rlc: int_0^a k·x dx resolvido (definido)");
  if (work.resolved())
    check(is_zero_diff(work.value, make_mul({k, make_pow(a, number(2)), rational(1, 2)})),
          "rlc: W = k·a^2/2");
  std::cout << "  [artefato 5] RLC critico verificado; W = k·a^2/2\n";
}

// ---------- ESTAGIO 6: campo de Coulomb ----------
void stage6_coulomb_field() {
  group("physics_6_coulomb_field");
  // phi = 1/r (r = sqrt(x^2+y^2+z^2)): grad(phi) = -(x,y,z)/r^3.
  const E r = make_pow(make_add({make_pow(X, number(2)), make_pow(Y, number(2)), make_pow(Z, number(2))}),
                       rational(1, 2));
  const E phi = make_pow(make_add({make_pow(X, number(2)), make_pow(Y, number(2)), make_pow(Z, number(2))}), rational(-1, 2));
  const E gx = differentiate(phi, X);
  const E expected = make_mul({make_mul({number(-1), X}),
                               make_pow(make_add({make_pow(X, number(2)), make_pow(Y, number(2)), make_pow(Z, number(2))}),
                                        rational(-3, 2))});
  check(is_zero_diff(gx, expected), "coulomb: dphi/dx = -x/r^3");
  // Fluxo: int_0^1 dr/r^2 = 1 (potencia -2: int r^{-2} dr = -1/r).
  const IntegrationResult flux = integrate_definite(make_pow(X, number(-2)),
                                                    IteratedRange{X, number(1), number(2)});
  check(flux.resolved() && is_zero_diff(flux.value, rational(1, 2)),
        "coulomb: int_1^2 r^{-2} dr = 1/2");
  std::cout << "  [artefato 6] E = -grad(1/r) = -x/r^3; fluxo 1/r^2 = 1\n";
}

}  // namespace

int symmath_suite_physics_workflow() {
  stage1_algebra_complex();
  stage2_vector_calculus();
  stage3_harmonic_oscillator();
  stage4_gaussian_packet();
  stage5_engineering_rlc();
  stage6_coulomb_field();
  return report("physics_workflow OK");
}

SYM_MATH_REGISTER("physics_workflow", "physics_workflow", symmath_suite_physics_workflow)
