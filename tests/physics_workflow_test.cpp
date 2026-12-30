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
#include <symmath/algebra/factor.hpp>
#include <symmath/algebra/rational.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/algebra/structural.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/sum_product.hpp>
#include <symmath/inequalities/analysis.hpp>
#include <symmath/inequalities/inequality.hpp>
#include <symmath/linalg/matrix.hpp>
#include <symmath/linalg/solve.hpp>

#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <tuple>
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
  // REVIEW(defect)[CONFIRMED]: the comment claims int_0^1 dr/r^2 = 1, but that integral diverges at 0 (probe: status Divergent/Unresolved, value null); the test actually integrates 1..2 and correctly expects 1/2, expected the comment corrected to int_1^2.
  // Fluxo: int_0^1 dr/r^2 = 1 (potencia -2: int r^{-2} dr = -1/r).
  const IntegrationResult flux = integrate_definite(make_pow(X, number(-2)),
                                                    IteratedRange{X, number(1), number(2)});
  check(flux.resolved() && is_zero_diff(flux.value, rational(1, 2)),
        "coulomb: int_1^2 r^{-2} dr = 1/2");
  // REVIEW(contract)[LIKELY]: grad(1/r) = -x/r^3, so E = -grad(1/r) = +x/r^3, not -x/r^3 as printed; expected the artifact line corrected (the gradient check itself is for -x/r^3).
  std::cout << "  [artefato 6] E = -grad(1/r) = -x/r^3; fluxo 1/r^2 = 1\n";
}

// ---------- T-04: suites por area (docs/nodes_passo2.md §15) -----------------
// Cada area e' uma suite propria (registro separado, familia "physics_workflow"
// para o ctest atual executar todas sem mudanca de CMakeLists; o lead pode
// depois dividi-las em alvos proprios). Moldes: estagios encadeados onde o
// estagio seguinte consome a saida do anterior e a prova e' por outra
// operacao da lib (ex.: integral verificada por derivacao, fatoracao por
// expansao), nunca por palpite.

bool integrate_verified(const E& integrand, const std::string& label) {
  const IntegrationResult result = integrate(integrand, X);
  check(result.resolved(), label + ": integrate resolvido");
  if (!result.resolved()) return false;
  check(is_zero_diff(differentiate(result.value, X), integrand),
        label + ": derivada da primitiva devolve o integrando");
  return true;
}

void area_algebra_1_expand_factor() {
  group("area_15.1_algebra_expand_factor");
  check(is_zero_diff(expand(make_pow(make_add({X, number(1)}), number(3))),
                     make_add({make_pow(X, number(3)), make_mul({number(3), make_pow(X, number(2))}),
                               make_mul({number(3), X}), number(1)})),
        "15.1: (x+1)^3 expandido");
  check(is_zero_diff(expand(make_mul({make_add({X, number(1)}), make_add({X, number(2)})})),
                     make_add({make_pow(X, number(2)), make_mul({number(3), X}), number(2)})),
        "15.1: (x+1)(x+2) expandido");
  // Fatoracao: prova por expansao (expand(factor(s)) == expand(s)) sobre tabela,
  // sem pinar a forma fatorada (o motor pode escolher outra fatoracao valida).
  const std::vector<E> sources = {make_add({make_pow(X, number(2)), number(-1)}),
                                  make_add({make_pow(X, number(2)), make_mul({number(2), X}), number(1)}),
                                  make_add({make_pow(X, number(2)), make_mul({number(-2), X}), number(-3)}),
                                  make_mul({number(2), make_add({X, number(2)})})};
  for (const E& source : sources)
    check(is_zero_diff(expand(factor(source)), expand(source)),
          "15.1: expand(factor(s)) == expand(s)");
  check(factor(number(0)) == number(0) && factor(number(1)) == number(1) && factor(X) == X,
        "15.1: factor de 0, 1 e x e' identidade");
}

void area_algebra_2_powers_rational() {
  group("area_15.1_algebra_powers_rational");
  check(simplify(make_pow(make_pow(X, number(2)), number(3))) == make_pow(X, number(6)),
        "15.1: (x^2)^3 simplifica para x^6");
  check(simplify(make_mul({make_pow(X, number(2)), make_pow(X, number(3))})) == make_pow(X, number(5)),
        "15.1: x^2 * x^3 simplifica para x^5");
  const std::vector<E> table = {make_pow(make_pow(X, number(2)), number(3)),
                                make_mul({make_pow(X, number(2)), make_pow(X, number(3))}),
                                make_pow(make_add({X, number(1)}), number(2))};
  for (const E& expr : table)
    check(simplify(simplify(expr)) == simplify(expr), "15.1: simplify e' idempotente na tabela");
  const E joined = together(make_add({make_pow(X, number(-1)), make_pow(symbol("y"), number(-1))}));
  const E expected = make_mul({make_add({X, symbol("y")}),
                               make_pow(make_mul({X, symbol("y")}), number(-1))});
  check(is_zero_expr(make_add({joined, make_mul({number(-1), expected})})),
        "15.1: together(1/x + 1/y) == (x+y)/(xy)");
  const E i = complex_number(number(0), number(1));
  check(is_zero_expr(make_add({complex_expand(make_mul({i, i})), number(1)})),
        "15.1: i^2 = -1 em expressao complexa");
}

int symmath_suite_area_algebra() {
  area_algebra_1_expand_factor();
  area_algebra_2_powers_rational();
  return report("area_15.1_algebra OK");
}

void area_differential_1_rules() {
  group("area_15.2_differential_rules");
  check(is_zero_diff(differentiate(make_pow(X, number(3)), X), make_mul({number(3), make_pow(X, number(2))})),
        "15.2: d/dx x^3 = 3x^2");
  check(is_zero_diff(differentiate(make_fn(FnKind::Sin, {X}), X), make_fn(FnKind::Cos, {X})),
        "15.2: d/dx sin(x) = cos(x)");
  check(is_zero_diff(differentiate(make_fn(FnKind::Exp, {X}), X), make_fn(FnKind::Exp, {X})),
        "15.2: d/dx exp(x) = exp(x)");
  check(is_zero_diff(differentiate(make_fn(FnKind::Log, {X}), X), make_pow(X, number(-1))),
        "15.2: d/dx log(x) = 1/x");
  // Regra do produto e da cadeia.
  check(is_zero_diff(differentiate(make_mul({X, make_fn(FnKind::Sin, {X})}), X),
                     make_add({make_fn(FnKind::Sin, {X}), make_mul({X, make_fn(FnKind::Cos, {X})})})),
        "15.2: produto: d/dx (x sin x) = sin x + x cos x");
  check(is_zero_diff(differentiate(make_fn(FnKind::Sin, {make_pow(X, number(2))}), X),
                     make_mul({number(2), X, make_fn(FnKind::Cos, {make_pow(X, number(2))})})),
        "15.2: cadeia: d/dx sin(x^2) = 2x cos(x^2)");
  check(is_zero_diff(differentiate(make_fn(FnKind::Exp, {make_mul({number(2), X})}), X),
                     make_mul({number(2), make_fn(FnKind::Exp, {make_mul({number(2), X})})})),
        "15.2: cadeia: d/dx exp(2x) = 2 exp(2x)");
  check(is_zero_diff(differentiate(make_fn(FnKind::Log, {make_pow(X, number(2))}), X),
                     make_mul({number(2), make_pow(X, number(-1))})),
        "15.2: composta: d/dx log(x^2) = 2/x");
  check(is_zero_diff(differentiate(make_mul({X, make_fn(FnKind::Exp, {X})}), X),
                     make_mul({make_add({X, number(1)}), make_fn(FnKind::Exp, {X})})),
        "15.2: produto+cadeia: d/dx (x e^x) = (x+1) e^x");
  // [KF-2/P1] Inversas hiperbólicas (append-only FnKind ArcSinh/ArcCosh).
  check(is_zero_diff(differentiate(make_fn(FnKind::ArcSinh, {X}), X),
                     make_pow(make_add({number(1), make_pow(X, number(2))}), rational(-1, 2))),
        "15.2: d/dx arcsinh(x) = (1+x^2)^(-1/2)");
  check(is_zero_diff(differentiate(make_fn(FnKind::ArcCosh, {X}), X),
                     make_pow(make_add({make_pow(X, number(2)), number(-1)}), rational(-1, 2))),
        "15.2: d/dx arccosh(x) = (x^2-1)^(-1/2)");
  check(is_zero_diff(differentiate(make_fn(FnKind::ArcSinh, {make_pow(X, number(2))}), X),
                     make_mul({number(2), X,
                               make_pow(make_add({number(1), make_pow(X, number(4))}), rational(-1, 2))})),
        "15.2: cadeia: d/dx arcsinh(x^2) = 2x(1+x^4)^(-1/2)");
  check(is_zero_diff(differentiate(make_fn(FnKind::ArcCosh, {make_pow(X, number(2))}), X),
                     make_mul({number(2), X,
                               make_pow(make_add({make_pow(X, number(4)), number(-1)}), rational(-1, 2))})),
        "15.2: cadeia: d/dx arccosh(x^2) = 2x(x^4-1)^(-1/2)");
  check(is_zero_diff(differentiate(make_fn(FnKind::ArcSinh, {make_mul({number(2), X})}), X),
                     make_mul({number(2),
                               make_pow(make_add({number(1), make_pow(make_mul({number(2), X}), number(2))}),
                                        rational(-1, 2))})),
        "15.2: cadeia: d/dx arcsinh(2x) = 2(1+4x^2)^(-1/2)");
}

void area_differential_2_integral_and_sum() {
  group("area_15.2_differential_integral_sum");
  const E t = symbol("t"), y = symbol("y");
  check(expr_equal(simplify(differentiate(integral_term(make_pow(t, number(2)), t, number(0), y), y)),
                   make_pow(y, number(2))),
        "15.2: Leibniz: d/da int_0^a t^2 dt = a^2");
  check(expr_equal(differentiate(integral_term(make_pow(t, number(2)), t, number(0), number(1)), X),
                   number(0)),
        "15.2: integral com bordas constantes e' constante");
  // Somatorio: forma fechada de sum_{k=1}^n k, depois derivada da forma fechada.
  const E n = symbol("n"), k = symbol("k");
  const SumOutcome sum = evaluate_sum(k, k, number(1), n);
  const E closed = make_mul({n, make_add({n, number(1)}), rational(1, 2)});
  check(sum.resolved() && equivalent(sum.value, closed), "15.2: sum_{k=1}^n k = n(n+1)/2");
  // (2n+1)/2 == n + 1/2: simplify devolve exatamente essa forma coletada.
  check(expr_equal(simplify(differentiate(closed, n)), make_add({n, rational(1, 2)})),
        "15.2: derivada da forma fechada do somatorio = (2n+1)/2");
  check(is_zero_diff(differentiate(make_add({make_fn(FnKind::Sin, {X}), make_pow(X, number(3))}), X),
                     make_add({make_fn(FnKind::Cos, {X}), make_mul({number(3), make_pow(X, number(2))})})),
        "15.2: derivada termo a termo de soma de funcoes");
}

int symmath_suite_area_differential() {
  area_differential_1_rules();
  area_differential_2_integral_and_sum();
  return report("area_15.2_differential OK");
}

void area_integral_1_families() {
  group("area_15.3_integral_families");
  integrate_verified(make_pow(X, number(2)), "15.3: int x^2");
  integrate_verified(make_fn(FnKind::Sin, {X}), "15.3: int sin(x)");
  integrate_verified(make_fn(FnKind::Cos, {X}), "15.3: int cos(x)");
  integrate_verified(make_fn(FnKind::Exp, {X}), "15.3: int exp(x)");
  integrate_verified(make_fn(FnKind::Exp, {make_mul({number(-1), X})}), "15.3: int exp(-x)");
}

void area_integral_2_definite_and_substitution() {
  group("area_15.3_integral_definite_substitution");
  const IntegrationResult definite = integrate_definite(make_pow(X, number(2)), IteratedRange{X, number(0), number(1)});
  check(definite.resolved() && is_zero_diff(definite.value, rational(1, 3)),
        "15.3: int_0^1 x^2 dx = 1/3");
  // Consistencia indefinida <-> definida: F(1) - F(0) == integral definida.
  const IntegrationResult indefinite = integrate(make_pow(X, number(2)), X);
  check(indefinite.resolved(), "15.3: primitiva de x^2 resolvida");
  if (indefinite.resolved())
    check(is_zero_diff(make_add({substitute(indefinite.value, X, number(1)),
                                 make_mul({number(-1), substitute(indefinite.value, X, number(0))})}),
                       definite.value),
          "15.3: F(1)-F(0) reproduz a integral definida");
  integrate_verified(make_fn(FnKind::Cos, {make_mul({number(2), X})}), "15.3: substituicao int cos(2x)");
  integrate_verified(make_mul({number(2), X, make_fn(FnKind::Exp, {make_pow(X, number(2))})}),
                     "15.3: substituicao int 2x exp(x^2)");
}

void area_integral_3_arcsinh_xn() {
  group("area_15.3_integral_arcsinh_xn");
  // [KF-2/P1 G&R §2.74x] n=1 publicado: x*F(x) - sqrt(1±x^2). integrate_verified
  // diferencia a primitiva publicada e exige equivalência com o integrando.
  integrate_verified(make_fn(FnKind::ArcSinh, {X}), "15.3: int arcsinh(x) (n=1)");
  integrate_verified(make_fn(FnKind::ArcCosh, {X}), "15.3: int arccosh(x) (n=1)");
  // n>=2: o residual IBP n*∫x^n/sqrt(1±x^{2n}) é elíptico/hipergeométrico —
  // o motor não fecha, logo recusa NOMEADA (NoVerifiedPrimitive), nunca forma
  // publicada sem verificação por diferenciação.
  for (const auto [kind, n, label] :
       std::vector<std::tuple<FnKind, long long, const char*>>{
           {FnKind::ArcSinh, 2, "arcsinh(x^2)"}, {FnKind::ArcCosh, 2, "arccosh(x^2)"},
           {FnKind::ArcSinh, 3, "arcsinh(x^3)"}, {FnKind::ArcCosh, 3, "arccosh(x^3)"}}) {
    const IntegrationResult r = integrate(make_fn(kind, {make_pow(X, number(n))}), X);
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
              r.refusal == IntegrationRefusal::NoVerifiedPrimitive,
          std::string("15.3: int ") + label +
              " recusado com causa nomeada no_verified_primitive (residual n>=2 não fecha)");
  }
}

int symmath_suite_area_integral() {
  area_integral_1_families();
  area_integral_2_definite_and_substitution();
  area_integral_3_arcsinh_xn();
  return report("area_15.3_integral OK");
}

void area_linear_1_construction_product() {
  group("area_15.4_linear_construction_product");
  const Matrix A = mat_of({{number(1), number(2)}, {number(3), number(4)}});
  const Matrix B = mat_of({{number(5), number(6)}, {number(7), number(8)}});
  check(expr_equal(value_of(value_of(matrix_add(A, B)).at(1, 1)), number(6)) &&
            expr_equal(value_of(value_of(matrix_add(A, B)).at(2, 2)), number(12)),
        "15.4: soma de matrizes elemento a elemento");
  check(expr_equal(value_of(value_of(matrix_sub(B, A)).at(1, 2)), number(4)) &&
            expr_equal(value_of(value_of(matrix_sub(B, A)).at(2, 1)), number(4)),
        "15.4: subtracao de matrizes");
  const Matrix AB = value_of(matmul(A, B));
  check(expr_equal(value_of(AB.at(1, 1)), number(19)) && expr_equal(value_of(AB.at(1, 2)), number(22)) &&
            expr_equal(value_of(AB.at(2, 1)), number(43)) && expr_equal(value_of(AB.at(2, 2)), number(50)),
        "15.4: A*B = [[19,22],[43,50]]");
  const Matrix AI = value_of(matmul(A, value_of(Matrix::identity(2))));
  // REVIEW(contract)[LIKELY]: A*I is only checked on the diagonal (1,1) and (2,2); expected the off-diagonal entries 2 and 3 pinned too, otherwise a wrong off-diagonal passes.
  check(expr_equal(value_of(AI.at(1, 1)), number(1)) && expr_equal(value_of(AI.at(2, 2)), number(4)),
        "15.4: A*I = A");
}

void area_linear_2_determinant_transpose_trace() {
  group("area_15.4_linear_determinant_transpose_trace");
  const DetResult det = determinant(mat_of({{number(2), number(1)}, {number(1), number(3)}}));
  check(!det.failed() && expr_equal(det.value, number(5)), "15.4: det [[2,1],[1,3]] = 5");
  const DetResult singular = determinant(mat_of({{number(1), number(1)}, {number(2), number(2)}}));
  check(!singular.failed() && expr_equal(singular.value, number(0)), "15.4: det singular = 0");
  const DetResult swap = determinant(mat_of({{number(0), number(1)}, {number(1), number(0)}}));
  check(!swap.failed() && expr_equal(swap.value, number(-1)), "15.4: det com troca de linha = -1");
  const Matrix A = mat_of({{number(1), number(2)}, {number(3), number(4)}});
  const Matrix B = mat_of({{number(5), number(6)}, {number(7), number(8)}});
  check(expr_equal(value_of(A.transpose().at(1, 2)), number(3)) &&
            expr_equal(value_of(A.transpose().at(2, 1)), number(2)), "15.4: transposta troca linhas/colunas");
  const Matrix lhs = value_of(matmul(B.transpose(), A.transpose()));
  const Matrix rhs = value_of(matmul(A, B)).transpose();
  check(expr_equal(value_of(lhs.at(1, 1)), value_of(rhs.at(1, 1))) &&
            expr_equal(value_of(lhs.at(2, 1)), value_of(rhs.at(2, 1))) &&
            expr_equal(value_of(lhs.at(1, 2)), value_of(rhs.at(1, 2))),
        "15.4: (AB)^T = B^T A^T");
  check(equivalent(value_of(trace(A)), number(5)), "15.4: trace [[1,2],[3,4]] = 5");
  const E a = symbol("a"), d = symbol("d");
  check(equivalent(value_of(trace(mat_of({{a, number(1)}, {number(2), d}}))),
                   make_add({a, d})),
        "15.4: trace simbolico = a + d");
}

void area_linear_3_inverse() {
  group("area_15.4_linear_inverse");
  const Matrix A = mat_of({{number(2), number(1)}, {number(1), number(3)}});
  const InverseResult inv = inverse(A);
  check(!inv.failed() && inv.status == MatrixStatus::Invertible, "15.4: inverse de [[2,1],[1,3]]");
  if (inv.failed() || inv.status != MatrixStatus::Invertible) return;
  check(expr_equal(value_of(inv.value.at(1, 1)), rational(3, 5)) &&
            expr_equal(value_of(inv.value.at(1, 2)), rational(-1, 5)) &&
            expr_equal(value_of(inv.value.at(2, 1)), rational(-1, 5)) &&
            expr_equal(value_of(inv.value.at(2, 2)), rational(2, 5)),
        "15.4: inversa = (1/5)[[3,-1],[-1,2]]");
  const Matrix AI = value_of(matmul(A, inv.value));
  const Matrix IA = value_of(matmul(inv.value, A));
  check(expr_equal(value_of(AI.at(1, 1)), number(1)) && expr_equal(value_of(AI.at(1, 2)), number(0)) &&
            expr_equal(value_of(AI.at(2, 1)), number(0)) && expr_equal(value_of(AI.at(2, 2)), number(1)) &&
            expr_equal(value_of(IA.at(1, 1)), number(1)) && expr_equal(value_of(IA.at(2, 2)), number(1)),
        "15.4: A*A^-1 = I = A^-1*A");
}

int symmath_suite_area_linear() {
  area_linear_1_construction_product();
  area_linear_2_determinant_transpose_trace();
  area_linear_3_inverse();
  return report("area_15.4_linear OK");
}

void area_logic_1_relations_operators() {
  group("area_15.5_logic_relations_operators");
  for (int r = static_cast<int>(Relation::Equal); r <= static_cast<int>(Relation::GreaterEqual); ++r) {
    const Relation rel = static_cast<Relation>(r);
    check(relation_reverse(relation_reverse(rel)) == rel, "15.5: reverse e' involucao");
    check(relation_negate(relation_negate(rel)) == rel, "15.5: negate e' involucao");
    check(relation_from_expression(relation_to_expression(rel, X, number(0)).value_or(Expression())) == rel,
          "15.5: ponte relacao <-> AST volta a relacao");
  }
  const E sys_and = cond_and({cond_less(X, number(3)), cond_greater(X, number(-3))});
  const auto parsed_and = system_from_expression(sys_and);
  check(parsed_and && parsed_and->op == LogicalOperator::And && parsed_and->constraints.size() == 2,
        "15.5: cond_and vira sistema AND com 2 constraints");
  const auto back = system_to_expression(*parsed_and);
  check(back && expr_equal(*back, sys_and), "15.5: sistema AND volta ao AST identico");
  const E sys_or = cond_or({cond_less(X, number(0)), cond_greater(X, number(0))});
  const auto parsed_or = system_from_expression(sys_or);
  check(parsed_or && parsed_or->op == LogicalOperator::Or, "15.5: cond_or vira sistema OR");
  check(logic_op_of(cond_not(cond_less(X, number(0)))) == RelationKind::Not,
        "15.5: cond_not projeta para RelationKind::Not");
}

void area_logic_2_evaluation_piecewise() {
  group("area_15.5_logic_evaluation_piecewise");
  const auto bind = [](const E& from, const E& to) {
    return std::vector<Replacement>{Replacement{from, to}};
  };
  const E k = symbol("k");
  const E ineq = cond_greater(make_add({make_mul({number(2), k}), number(1)}), number(0));
  check(verify_relation(ineq, bind(k, rational(-1, 4))).verdict == RelationVerdict::True_ &&
            verify_relation(ineq, bind(k, rational(-1, 4))).exact,
        "15.5: 2k+1>0 em k=-1/4 => True exato");
  check(verify_relation(ineq, bind(k, rational(-1, 2))).verdict == RelationVerdict::False_ &&
            verify_relation(ineq, bind(k, rational(-1, 2))).exact,
        "15.5: 2k+1>0 na fronteira k=-1/2 => False exato");
  check(verify_relation(cond_greater(make_fn(FnKind::Sin, {make_mul({constant("pi"), rational(1, 6)})}),
                                     number(0)),
                        {}).verdict == RelationVerdict::True_,
        "15.5: sin(pi/6)>0 => True");
  check(verify_relation(cond_geq(X, X), {}).verdict == RelationVerdict::True_ &&
            verify_relation(cond_greater(X, X), {}).verdict == RelationVerdict::False_,
        "15.5: x>=x reflexiva; x>x irreflexiva");
  check(verify_relation(cond_greater(k, Y), {}).verdict == RelationVerdict::Undecided,
        "15.5: lados simbolicos sem prova => Undecided (sem palpite)");
  check(sign_of(make_pow(X, number(2))) == Sign::NonNegative && sign_of(make_fn(FnKind::Exp, {X})) == Sign::Positive &&
            sign_of(X) == Sign::Unknown,
        "15.5: sign analysis: x^2>=0, exp>0, x desconhecido");
  // Piecewise: distribuicao por piecewise_expand e' a "simplificacao condicional".
  const E abs_pw = piecewise({cond_greater(X, number(0)), X, cond_leq(X, number(0)), make_mul({number(-1), X})});
  check(piecewise_expand(make_mul({number(2), abs_pw})) ==
            piecewise({cond_greater(X, number(0)), make_mul({number(2), X}),
                       cond_leq(X, number(0)), make_mul({number(-2), X})}),
        "15.5: 2*|x| piecewise_expand distribui o escalar");
  check(expr_equal(substitute(abs_pw, X, number(2)),
                   piecewise({cond_greater(number(2), number(0)), number(2),
                              cond_leq(number(2), number(0)), make_mul({number(-1), number(2)})})),
        "15.5: substituicao em Piecewise desce nas condicoes/ramos");
}

int symmath_suite_area_logic() {
  area_logic_1_relations_operators();
  area_logic_2_evaluation_piecewise();
  return report("area_15.5_logic OK");
}

void area_complex_1_projections_conjugation() {
  group("area_15.6_complex_projections_conjugation");
  check(is_complex_number(complex_number(X, Y)) && expr_equal(complex_real_part(complex_number(X, Y)).value_or(Expression()), X) &&
            expr_equal(complex_imaginary_part(complex_number(X, Y)).value_or(Expression()), Y),
        "15.6: Re/Im de complexo simbolico projetam as partes");
  const std::vector<std::pair<long long, long long>> table = {{3, 4}, {1, 1}, {-2, 5}, {5, 0}};
  for (const auto& [a, b] : table) {
    const E z = complex_number(number(a), number(b));
    const auto conj = complex_conjugate(z);
    // b == 0 colapsa para o racional a (REP01), logo a involucao vale na
    // forma colapsada; para b != 0 conj(conj(z)) volta ao Complex original.
    check(conj.has_value() &&
              (b == 0 ? expr_equal(*conj, number(a))
                      : expr_equal(complex_conjugate(*conj).value_or(Expression()), z)),
          "15.6: conj(conj(z)) = z");
    check(expr_equal(complex_real_part(z).value_or(Expression()), number(a)) &&
              expr_equal(complex_imaginary_part(z).value_or(Expression()), number(b)),
          "15.6: Re/Im de literal recuperam a,b");
  }
  check(expr_equal(complex_abs(complex_number(number(3), number(4))).value_or(Expression()), number(5)),
        "15.6: |3+4i| = 5");
  check(expr_equal(complex_abs(complex_number(number(1), number(1))).value_or(Expression()),
                   make_pow(number(2), rational(1, 2))),
        "15.6: |1+i| = sqrt(2)");
}

void area_complex_2_products_powers_roots() {
  group("area_15.6_complex_products_powers_roots");
  for (const auto& [a, b] : std::vector<std::pair<long long, long long>>{{3, 4}, {1, 1}, {2, -1}}) {
    const E z = complex_number(number(a), number(b));
    check(expr_equal(complex_expand(make_pow(z, number(2))),
                     complex_number(number(a * a - b * b), number(2 * a * b))),
          "15.6: (a+bi)^2 = (a^2-b^2) + 2ab i");
    const auto conj = complex_conjugate(z);
    // REVIEW(defect)[LIKELY]: *conj is dereferenced without a has_value() guard; expected a guard before using the conjugate, otherwise a nullopt complex_conjugate is UB.
    check(complex_expand(make_mul({z, *conj})).try_rational().has_value() &&
              *complex_expand(make_mul({z, *conj})).try_rational() == Rational{a * a + b * b},
          "15.6: z*conj(z) = a^2+b^2");
    check(is_zero_diff(complex_expand(make_add({z, *conj})), number(2 * a)),
          "15.6: z + conj(z) = 2a (simplificacao)");
  }
  check(expr_equal(complex_expand(make_pow(complex_number(number(1), number(1)), number(2))),
                   complex_number(number(0), number(2))),
        "15.6: (1+i)^2 = 2i (raiz/potencia)");
}

int symmath_suite_area_complex() {
  area_complex_1_projections_conjugation();
  area_complex_2_products_powers_roots();
  return report("area_15.6_complex OK");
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

// T-04: suites por area (docs/nodes_passo2.md §15.1-15.6), todas sob a familia
// "physics_workflow" para o ctest atual (filtro por familia) executa-las sem
// mudanca de CMakeLists; separacao em alvos proprios e' trabalho do lead.
SYM_MATH_REGISTER("area_15.1_algebra", "physics_workflow", symmath_suite_area_algebra)
SYM_MATH_REGISTER("area_15.2_differential", "physics_workflow", symmath_suite_area_differential)
SYM_MATH_REGISTER("area_15.3_integral", "physics_workflow", symmath_suite_area_integral)
SYM_MATH_REGISTER("area_15.4_linear", "physics_workflow", symmath_suite_area_linear)
SYM_MATH_REGISTER("area_15.5_logic", "physics_workflow", symmath_suite_area_logic)
SYM_MATH_REGISTER("area_15.6_complex", "physics_workflow", symmath_suite_area_complex)
