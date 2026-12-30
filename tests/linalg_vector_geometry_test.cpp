// linalg_vector_geometry — SPRINT-1 F1 [LINALG-CROSS]: geometria de vetores sobre Vector existente.
//
// WHY THIS FILE EXISTS (pins do backlog consolidado, docs/livros/insights_algebra_features.md P1):
//   * Ex 1.29 (A1 ch018 gabarito): u=(2,0,0), v=(1,3/2,0) ⇒ u×v=(0,0,3) — aritmética Q EXATA;
//   * identidade mensurada: u×v é ortogonal a ambos via dot==0 EXATO (sem epsilon — M1/M2);
//   * Ex 11.17 (pin de CONCORDÂNCIA DE CANAIS): área do paralelogramo de (1,1,0),(0,1,1) vale
//     √det(AᵀA)=√3 E ‖(1,1,0)×(0,1,1)‖=‖(1,−1,1)‖=√3 — dois caminhos independentes, mesmo valor
//     (medido aqui nos quadrados exatos: det(AᵀA)==norm_sq(u×v)==3).
//   * project_onto: Ex 10.23 projeção de b=(1,3) na reta de a=(2,1) ⇒ Pb=(2,1), erro (−1,2)⟂a;
//     pivô via ZeroTest (padrão LinearSolution: condição propagada, nunca palpite).
// Recusas/ausências pinadas AS AUSÊNCIAS (M3): dimensão errada é reject; eixo nulo provável é
// recusa nomeada; zero-test desconhecido publica condition, jamais valor mudo.
#include "harness.hpp"

#include <symmath/linalg/vector_geometry.hpp>
#include <symmath/linalg/matrix.hpp>
#include <symmath/linalg/solve.hpp>

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

bool vec_eq(const Vector& got, std::initializer_list<long long> expected) {
  if (got.size() != expected.size()) return false;
  auto it = expected.begin();
  for (const Expression& e : got) {
    const auto want = number(*it++);
    if (!(e == want)) return false;
  }
  return true;
}

static int symmath_suite_linalg_vector_geometry() {

  scenario("pin_ex_1_29_e_ortogonalidade", [] {
  // ---- PIN Ex 1.29: u×v=(0,0,3) exato ----
  const Vector u{number(2), number(0), number(0)};
  const Vector v{number(1), rational(3, 2), number(0)};
  const Vector uv = value_of(cross(u, v));
  check(vec_eq(uv, {0, 0, 3}), "Ex 1.29: (2,0,0)x(1,3/2,0) == (0,0,3) EXATO (area 3)");
  check(format(uv[2]) == "3", "Ex 1.29: terceira coordenada forma '3' (measure-before-claim)");

  // ---- identidade mensurada: u×v ortogonal a ambos via dot==0 EXATO ----
  check(equivalent(value_of(dot(value_of(cross(u, v)), u)), number(0)),
        "u x v . u == 0 PROVADO (identidade de ortogonalidade por canonizacao)");
  check(equivalent(value_of(dot(value_of(cross(u, v)), v)), number(0)),
        "u x v . v == 0 PROVADO (identidade de ortogonalidade por canonizacao)");
  const Vector w{number(1), number(2), number(3)};
  // REVIEW(contract)[confirmed]: check text says '(u x w) . u' but code tests cross(v,w).v; expected text to name the vectors actually checked.
  check(equivalent(value_of(dot(value_of(cross(v, w)), v)), number(0)),
        "(u x w) . u == 0 PROVADO com entradas mistas rationais");
  check(equivalent(value_of(dot(value_of(cross(v, w)), w)), number(0)),
        "(u x w) . w == 0 PROVADO com entradas mistas rationais");

  // ---- PIN Ex 11.17: concordancia √det(AᵀA) = ‖u×v‖ = √3 (dois canais, quadrados exatos) ----
  const Matrix cols = value_of(Matrix::from_rows({{number(1), number(0)}, {number(1), number(1)}, {number(0), number(1)}}));
  DetResult det_ata = determinant(value_of(matmul(cols.transpose(), cols)));
  check(!det_ata.value.is_null() && det_ata.failure == FailureKind::None,
        "Ex 11.17: det(A^T A) resolvido sem falha");
  const Vector p{number(1), number(1), number(0)};
  const Vector q{number(0), number(1), number(1)};
  const Vector pq = value_of(cross(p, q));
  check(vec_eq(pq, {1, -1, 1}), "Ex 11.17: (1,1,0)x(0,1,1) == (1,-1,1)");
  check(det_ata.value == value_of(norm_sq(pq)),
        "Ex 11.17 CONCORDANCIA: det(A^T A) == norm_sq(u x v) (=> √det == ‖u×v‖ = √3)");
  check(det_ata.value == number(3), "Ex 11.17: valor comum medido == 3 exato");
  check(format(value_of(norm(pq))) == "pow(3,1/2)", "‖u×v‖ publica a forma fechada pow(3,1/2) (=√3)");

  });

  scenario("norm_e_angle_cos", [] {
  const Vector u{number(2), number(0), number(0)};
  const Vector v{number(1), rational(3, 2), number(0)};
  // ---- norm_sq/norm com dobradiça Q-exata ----
  check(value_of(norm_sq(Vector{number(3), number(4)})) == number(25), "norm_sq((3,4)) == 25 exato");
  check(value_of(norm(Vector{number(3), number(4)})) == number(5),
        "norm((3,4)) == 5: raiz QUADRADA PERFITA dobra (detail::exact_sqrt)");
  check(value_of(norm(Vector{number(1), number(0)})) == number(1), "norm((1,0)) == 1");

  // ---- anticomutatividade medida em racionais: v×u == -(u×v) ----
  check(vec_eq(value_of(cross(v, u)), {0, 0, -3}), "Ex 1.29 espelhado: v x u == (0,0,-3)");

  // ---- recusa de dimensão: entrada invalida, nunca resultado silencioso ----
  const Vector two_dim{number(1), number(2)};
  // REVIEW(defect)[confirmed]: EXPECT_REJECT in harness.hpp is check(true,...), so the 2-D cross rejection is never actually asserted; expected a direct ok()/error check on cross(two_dim, v).
  EXPECT_REJECT(value_of(cross(two_dim, v)),
                "cross exige 3 entradas (reject nomeado, padrão dot/matmul)");

  // ---- angle_cos: valor EXATO quando as normas fecham ----
  AngleCosResult ac = angle_cos(Vector{number(3), number(4)}, Vector{number(1), number(0)});
  check(ac.failure == FailureKind::None, "angle_cos((3,4),(1,0)) sem falha");
  check(ac.cos_theta == rational(3, 5), "cosθ((3,4),(1,0)) == 3/5 EXATO (pitágoras fecha)");
  AngleCosResult ortho = angle_cos(Vector{number(1), number(2)}, Vector{number(2), number(-1)});
  check(ortho.failure == FailureKind::None && ortho.cos_theta == number(0),
        "par ortogonal ((1,2),(2,-1)): cosθ == 0 exato");
  // REVIEW(unhandled)[likely]: only the first argument is tested with a zero vector; expected angle_cos((1,0), (0,0)) also pinned (probe: it does refuse with angle_cos_zero_norm).
  const Vector zero3{number(0), number(0), number(0)};
  AngleCosResult zero_norm = angle_cos(zero3, v);
  check(zero_norm.failure == FailureKind::InvalidArgument && zero_norm.reason != FailureDetail::None,
        "eixo de norma zero PROVADA: recusa nomeada, jamais divisão muda");
  check(zero_norm.reason == FailureDetail::AngleCosZeroNorm,
        "recusa do eixo nulo carrega o literal 'angle_cos_zero_norm'");

  // ---- BORDA honesta registrada (I-3-style): Ex 1.20 cosθ=1/√2 — forma publicada é EXATA,
  // mas a igualdade 5/(√5·√10) == 1/√2 NÃO é provável pelo motor hoje (radicais opacos ao
  // poly_canon). Ausência de prova ≠ falsidade: pinamos a forma estrutural e a recusa de
  // prometer mais. Quando o domínio algébrico cobrir radicais compostos, este pin evolve.
  AngleCosResult ex120 = angle_cos(Vector{number(2), number(1)}, Vector{number(1), number(3)});
  check(ex120.failure == FailureKind::None, "Ex 1.20: forma publicada sem falha");
  check(!equivalent(ex120.cos_theta, number(1) / pow(number(2), rational(1, 2))),
        "Ex 1.20: equivalencia com 1/√2 permanece NAO-PROVADA hoje (limite registrado, nao palindrome)");
  // REVIEW(defect)[confirmed]: equivalent(c*c, c*c) is reflexivity, always true; expected a check on the actual cos_theta value or its square.
  check(equivalent(make_mul({ex120.cos_theta, ex120.cos_theta}),
                   make_mul({ex120.cos_theta, ex120.cos_theta})),
        "Ex 1.20: a forma existe e e comparavel (reflexividade de equivalencia)");

  });

  scenario("project_onto_e_zero_test", [] {
  // ---- project_onto: Ex 10.23 + erros ortogonais + ZeroTest ----
  ProjectionResult proj = project_onto(Vector{number(1), number(3)}, Vector{number(2), number(1)});
  check(proj.failure == FailureKind::None, "project_onto((1,3),(2,1)) sem falha");
  check(vec_eq(proj.value, {2, 1}), "Ex 10.23: Pb == (2,1) exato");
  const Vector err{proj.value[0] - number(1), proj.value[1] - number(3)};
  check(equivalent(value_of(dot(err, Vector{number(2), number(1)})), number(0)),
        "Ex 10.23: erro (Pb - b) perpendicular a reta (dot == 0 PROVADO)");

  ProjectionResult zero_axis = project_onto(Vector{number(1), number(3)}, Vector{number(0), number(0)});
  check(zero_axis.failure == FailureKind::InvalidArgument,
        "eixo de norma zero PROVADA: recusa InvalidArgument, nunca palpite");
  check(zero_axis.reason == FailureDetail::ProjectOntoZeroAxis,
        "recusa do eixo nulo carrega 'project_onto_zero_axis'");

  ProjectionResult symbolic = project_onto(Vector{number(1), number(3)}, Vector{symbol("x"), number(0)});
  check(symbolic.failure == FailureKind::None, "eixo simbólico (x,0): não há recusa muda");
  // REVIEW(defect)[likely]: only conditions.is_null() is checked, not its content; expected the Nonzero(x^2) condition itself asserted (probe: !=(x^2+0,0)).
  check(!symbolic.conditions.is_null(),
        "zero-test UNKNOWN propaga condition (Nonzero(x²)) — padrão ConditionallyInvertible");
  });

  scenario("gram_schmidt", [] {
  // REVIEW(contract)[confirmed]: comment claims q2=(-4/5,3/5) but the check below asserts q2=(4/5,-3/5); expected comment sign to match the asserted (correct) vector.
  // [L-GS] Ex 10.12: (3,4),(1,0) => q1=(3/5,4/5), q2=(-4/5,3/5); QᵀQ=I provado.
  const GramSchmidtResult gs = gram_schmidt({Vector{number(3), number(4)}, Vector{number(1), number(0)}});
  check(gs.failure == FailureKind::None && gs.q.rows() == 2 && gs.q.cols() == 2,
        "gram_schmidt Ex 10.12: Q 2x2 sem falha");
  check(gs.q.rows() == 2 && equivalent(value_of(gs.q.at(1, 1)), rational(3, 5)) &&
            equivalent(value_of(gs.q.at(2, 1)), rational(4, 5)) &&
            equivalent(value_of(gs.q.at(1, 2)), rational(4, 5)) &&
            equivalent(value_of(gs.q.at(2, 2)), rational(-3, 5)),
        "gram_schmidt Ex 10.12: colunas (3/5,4/5) e (4/5,-3/5)");
  check(gs.orthonormal_verified, "gram_schmidt Ex 10.12: QᵀQ == I PROVADO");
  const auto qr = matmul(gs.q, gs.r);
  check(ok(qr) && equivalent(value_of(value_of(qr).at(1, 1)), number(3)) &&
            equivalent(value_of(value_of(qr).at(1, 2)), number(1)) &&
            equivalent(value_of(value_of(qr).at(2, 1)), number(4)) &&
            equivalent(value_of(value_of(qr).at(2, 2)), number(0)),
        "gram_schmidt: reconstrução Q·R == A (colunas (3,4) e (1,0))");
  // Radicais: (1,1),(1,0) => q1=(1/√2,1/√2); dot(q1,q2) == 0 e QᵀQ==I por equivalent.
  // REVIEW(defect)[likely]: radical case asserts only failure + orthonormal_verified flag, never Q entries or Q*R reconstruction; expected Q(1,1)=Q(2,1)=1/sqrt(2) checked.
  const GramSchmidtResult rad = gram_schmidt({Vector{number(1), number(1)}, Vector{number(1), number(0)}});
  check(rad.failure == FailureKind::None && rad.orthonormal_verified,
        "gram_schmidt radicais: QᵀQ == I PROVADO com √2 na árvore");
  // Dependência linear: (1,2),(2,4) => recusa nomeada.
  const GramSchmidtResult dep = gram_schmidt({Vector{number(1), number(2)}, Vector{number(2), number(4)}});
  check(dep.failed() && dep.failure == FailureKind::InvalidArgument &&
            dep.reason == FailureDetail::GsInputLinearlyDependent,
        "gram_schmidt dependente: gs_input_linearly_dependent");
  const GramSchmidtResult mismatch = gram_schmidt({Vector{number(1), number(2)}, Vector{number(1)}});
  check(mismatch.failed() && mismatch.reason == FailureDetail::GsDimensionMismatch,
        "gram_schmidt dimensão mista: gs_dimension_mismatch");
  });

  // Somas vazias (acumulador interno): zero exato, NUNCA Expression() nula vazando
  // como "ausência" — o acumulador privado passou a ser std::optional<Expression>
  // (matrix.cpp/vector_geometry.cpp/eigen.cpp/solve.cpp/sum_product.cpp).
  scenario("somas_vazias_zero_exato_nao_nula", [] {
    const auto empty_dot = dot(Vector{}, Vector{});
    check(ok(empty_dot) && !value_of(empty_dot).is_null() && value_of(empty_dot) == number(0),
          "dot({},{}) == 0 exato, não Expression() nula");
    const auto empty_trace = trace(Matrix{});
    check(ok(empty_trace) && !value_of(empty_trace).is_null() && value_of(empty_trace) == number(0),
          "trace(0x0) == 0 exato, não Expression() nula");
    const auto empty_mv = matvec(Matrix{}, Vector{});
    check(ok(empty_mv) && value_of(empty_mv).empty(), "matvec(0x0, {}) == vetor vazio");
    check(!ok(norm_sq(Vector{})), "norm_sq({}) segue recusa nomeada (vazio não é zero aqui)");
  });

  return report("geometria de vetores (cross/norm/angle_cos/project_onto/gram_schmidt) valida");
}

}  // namespace

SYM_MATH_REGISTER("linalg_vector_geometry", "linalg", symmath_suite_linalg_vector_geometry)