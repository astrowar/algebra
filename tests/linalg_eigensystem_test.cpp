// linalg_eigensystem — pins de lib de `eigensystem` em matrizes SINGULARES
// (TEST_IMPROVEMENT_PLAN P1): determinante zero não é recusa — é o caso em
// que o autovalor 0 e a deficiência geométrica (base menor que a
// multiplicidade algébrica) aparecem. Verificação por substituição
// independente: para cada par publicado, A·v == λ·v com λ racional, e a
// contagem de base é conferida contra a multiplicidade geométrica
// conhecida (GT: álgebra linear elementar, não saída do próprio motor).
#include "harness.hpp"

#include <symmath/linalg/eigen.hpp>
#include <symmath/linalg/matrix.hpp>
#include <symmath/linalg/solve.hpp>

#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Matrix mat_of(std::initializer_list<std::vector<long long>> rows) {
  std::vector<Vector> v;
  for (const auto& r : rows) {
    Vector line;
    for (const long long x : r) line.push_back(number(x));
    v.push_back(std::move(line));
  }
  return std::get<Matrix>(Matrix::from_rows(v));
}

Matrix nilp_placeholder() { return mat_of({{0, 1}, {0, 0}}); }

bool value_is_rational(const Expression& e, long long expected) {
  return equivalent(e, number(expected));
}

// A·v == λ·v componente a componente (λ inteiro). Usado para TODOS os
// pares publicados: o pin não confia na forma da base, só na equação.
// REVIEW(defect)[likely]: loop over eigenspace_basis is vacuous when the basis is empty, so an empty basis would pass; expected a !eigenspace_basis.empty() guard in the helper.
bool satisfies_eigen_equation(const Matrix& a, const Eigenpair& pair, long long lambda) {
  if (!value_is_rational(pair.value, lambda)) return false;
  for (const Vector& v : pair.eigenspace_basis) {
    const auto av = value_of(matvec(a, v));
    if (av.size() != v.size()) return false;
    for (std::size_t i = 0; i < v.size(); ++i) {
      if (!equivalent(av[i], make_mul({number(lambda), v[i]}))) return false;
    }
  }
  return true;
}

void test_singular_zero_matrix() {
  group("eigen_singular_zero");
  const Matrix zero = mat_of({{0, 0}, {0, 0}});
  const EigenResult r = eigensystem(zero);
  check(r.failure == FailureKind::None && r.origin == ProofOrigin::ExactComputation,
        "matriz zero publica com origem exata (não é recusa)");
  check(r.pairs.size() == 1 && r.pairs[0].algebraic_multiplicity == 2 &&
            r.pairs[0].eigenspace_basis.size() == 2,
        "zero 2x2: único autovalor 0, mult. alg. 2 = geom. 2 (base completa)");
  check(r.pairs.size() == 1 && satisfies_eigen_equation(zero, r.pairs[0], 0),
        "zero 2x2: A·v == 0·v para cada vetor da base");
  const Matrix zero3 = mat_of({{0, 0, 0}, {0, 0, 0}, {0, 0, 0}});
  const EigenResult r3 = eigensystem(zero3);
  check(r3.failure == FailureKind::None && r3.pairs.size() == 1 &&
            r3.pairs[0].algebraic_multiplicity == 3 && r3.pairs[0].eigenspace_basis.size() == 3,
        "zero 3x3: autovalor 0 com mult. 3 e base de 3 vetores");
  const EigenResult r1 = eigensystem(mat_of({{0}}));
  check(r1.failure == FailureKind::None && r1.pairs.size() == 1 &&
            r1.pairs[0].algebraic_multiplicity == 1 && r1.pairs[0].eigenspace_basis.size() == 1 &&
            satisfies_eigen_equation(mat_of({{0}}), r1.pairs[0], 0),
        "zero 1x1: par (0, base unitária)");
}

void test_singular_rank_one_and_nilpotent() {
  group("eigen_singular_rank1_nilpotente");
  // [[1,1],[1,1]]: det 0; autovalores 0 e 2, cada um com base de 1 vetor.
  const Matrix rank1 = mat_of({{1, 1}, {1, 1}});
  const EigenResult r = eigensystem(rank1);
  check(r.failure == FailureKind::None && r.pairs.size() == 2,
        "rank-1 singular publica dois autovalores");
  // REVIEW(defect)[likely]: flags are only set for multiplicity-1, size-1 pairs; an extra duplicate eigenvalue pair would still pass; expected pairs.size()==2 combined with both flags in one check (size check is a separate check above).
  bool saw_zero = false, saw_two = false;
  for (const Eigenpair& p : r.pairs) {
    if (p.algebraic_multiplicity == 1 && p.eigenspace_basis.size() == 1) {
      if (value_is_rational(p.value, 0)) {
        saw_zero = satisfies_eigen_equation(rank1, p, 0);
      } else if (value_is_rational(p.value, 2)) {
        saw_two = satisfies_eigen_equation(rank1, p, 2);
      }
    }
  }
  check(saw_zero && saw_two,
        "rank-1: autovalores {0, 2}, bases de dimensão 1, A·v == λ·v conferido");
  // Nilpotente [[0,1],[0,0]]: autovalor 0 duplo, base de dimensão 1 (defeito).
  const Matrix nilp = mat_of({{0, 1}, {0, 0}});
  const EigenResult rn = eigensystem(nilp);
  check(rn.failure == FailureKind::None && rn.pairs.size() == 1 &&
            rn.pairs[0].algebraic_multiplicity == 2 && rn.pairs[0].eigenspace_basis.size() == 1,
        "nilpotente: mult. alg. 2 com base de 1 vetor (deficiência geométrica, sem preenchimento)");
  check(rn.pairs.size() == 1 && satisfies_eigen_equation(nilp, rn.pairs[0], 0),
        "nilpotente: vetor da base satisfaz A·v == 0");
}

void test_singular_jordan_block() {
  group("eigen_singular_jordan");
  // [[2,1],[0,2]]: Jordan — autovalor 2 duplo, um só autovetor.
  const Matrix jordan = mat_of({{2, 1}, {0, 2}});
  const EigenResult r = eigensystem(jordan);
  check(r.failure == FailureKind::None && r.pairs.size() == 1 &&
            r.pairs[0].algebraic_multiplicity == 2 && r.pairs[0].eigenspace_basis.size() == 1,
        "Jordan 2x2: mult. alg. 2, base geométrica 1 — nunca preenchida com zero");
  check(r.pairs.size() == 1 && satisfies_eigen_equation(jordan, r.pairs[0], 2),
        "Jordan: autovetor satisfaz A·v == 2·v");
  // charpoly da matriz singular: det(xI - A) = x² para nilpotente e rank-1.
  check(equivalent(value_of(characteristic_polynomial(nilp_placeholder(), symbol("x"))),
                   make_pow(symbol("x"), number(2))),
        "charpoly(nilpotente) == x² (raiz dupla em 0)");
}

void test_proof_channel() {
  group("eigen_proof_channel");
  // T-06/P-01: `origin` deriva de proof.all_proven(), não de failure == None.
  // 1×1 e 2×2 racionais passam pelo MESMO gate de resíduo A·v == λ·v.
  const EigenResult one = eigensystem(mat_of({{5}}));
  check(one.failure == FailureKind::None && one.proof.all_proven() &&
            one.origin == ProofOrigin::ExactComputation &&
            !one.proof.gates.empty() &&
            one.proof.gates[0].kind == EigenGateKind::ResidualZero &&
            one.proof.gates[0].outcome == EigenGateOutcome::Proven &&
            std::string(eigen_gate_kind_name(EigenGateKind::ResidualZero)) == "residual-zero" &&
            std::string(eigen_gate_outcome_name(EigenGateOutcome::Proven)) == "proven",
        "1×1: gate ResidualZero provado sustenta origin ExactComputation");
  const EigenResult rank1 = eigensystem(mat_of({{1, 1}, {1, 1}}));
  check(rank1.failure == FailureKind::None && rank1.proof.all_proven() &&
            rank1.origin == ProofOrigin::ExactComputation && rank1.pairs.size() == 2,
        "2×2 rank-1: ambos os pares com gate de resíduo provado");
  // Grau >= 3: gates Multiplicity + Distinctness conferidos em finish_higher.
  const EigenResult zero3 = eigensystem(mat_of({{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}));
  // REVIEW(defect)[likely]: only gates[0] kind (Multiplicity) is asserted; the Distinctness gate named in the comment is never checked; expected gates[1].kind == Distinctness.
  check(zero3.proof.all_proven() && zero3.origin == ProofOrigin::ExactComputation &&
            zero3.proof.gates.size() >= 2 &&
            zero3.proof.gates[0].kind == EigenGateKind::Multiplicity,
        "3×3 zero: gates Multiplicity/Distinctness provados");
  // Recusa não tem gates: canal vazio não prova nada (origin Unverified).
  const EigenResult empty = eigensystem(Matrix{});
  check(empty.failed() && empty.proof.gates.empty() && !empty.proof.all_proven() &&
            empty.origin == ProofOrigin::Unverified,
        "0×0: sem gates, origin Unverified (None nunca basta)");
}

void test_recusals() {
  group("eigen_recusas");
  const EigenResult non_square = eigensystem(mat_of({{1, 2, 3}, {4, 5, 6}}));
  check(non_square.failed() && non_square.failure == FailureKind::InvalidArgument &&
            non_square.pairs.empty(),
        "não-quadrada: recusa InvalidArgument sem pares");
  const EigenResult empty = eigensystem(Matrix{});
  check(empty.failed() && empty.failure == FailureKind::NotSupported && empty.pairs.empty(),
        "matriz 0x0: recusa nomeada NotSupported (sem pares vazios fingidos)");
  const auto cp = characteristic_polynomial(mat_of({{1, 2, 3}, {4, 5, 6}}), symbol("x"));
  check(!ok(cp) && error_of(cp).kind == FailureKind::InvalidArgument &&
            error_of(cp).detail == FailureDetail::CharacteristicPolynomialExigeMatrizQuadrada,
        "charpoly não-quadrada: Error nomeado");
  const auto cp_null_var = characteristic_polynomial(mat_of({{1, 2}, {3, 4}}), Expression{});
  check(!ok(cp_null_var) && error_of(cp_null_var).kind == FailureKind::InvalidArgument,
        "charpoly com variável nula: recusa InvalidArgument");
}

}  // namespace

void test_diagonalize() {
  group("diagonalize");
  // Ex 8.30: C = [[3,0,0],[1,2,0],[0,0,2]] diagonalizavel; prova independente A·P == P·D.
  const Matrix c = mat_of({{3, 0, 0}, {1, 2, 0}, {0, 0, 2}});
  const DiagonalizationReport rc = diagonalize(c);
  check(rc.decided && rc.diagonalizable && rc.failure == FailureKind::None &&
            rc.p.rows() == 3 && rc.d.rows() == 3,
        "diagonalize Ex 8.30: diagonalizable com P e D 3x3");
  // REVIEW(defect)[likely]: A*P == P*D and the diagonal set do not pin P: P=0 would satisfy both with D=diag(3,2,2); expected P invertibility / non-zero columns checked.
  const auto ap = value_of(matmul(c, rc.p));
  const auto pd = value_of(matmul(rc.p, rc.d));
  bool ap_eq_pd = true;
  for (long long r = 1; r <= 3; ++r)
    for (long long col = 1; col <= 3; ++col)
      ap_eq_pd = ap_eq_pd && equivalent(value_of(ap.at(r, col)), value_of(pd.at(r, col)));
  check(ap_eq_pd, "diagonalize Ex 8.30: A·P == P·D conferido por matmul");
  bool diag_set_ok = false;
  {
    long long count3 = 0, count2 = 0;
    for (long long i = 1; i <= 3; ++i) {
      if (equivalent(value_of(rc.d.at(i, i)), number(3))) ++count3;
      if (equivalent(value_of(rc.d.at(i, i)), number(2))) ++count2;
    }
    diag_set_ok = count3 == 1 && count2 == 2;
  }
  check(diag_set_ok, "diagonalize Ex 8.30: D = diag(3,2,2) a menos de ordem");
  // Shear: autovalor 1 duplo, dim E1 = 1 => nao diagonalizavel (GT WL).
  const DiagonalizationReport shear = diagonalize(mat_of({{1, 1}, {0, 1}}));
  check(shear.decided && !shear.diagonalizable && shear.failure == FailureKind::None &&
            shear.reason == FailureDetail::NotDiagonalizable && shear.p.empty() && shear.d.empty(),
        "diagonalize shear: false decidido (dim E1=1 < mult. alg. 2)");
  // Rotacao: autovalores ±i, real-only => false com recusa nomeada.
  const DiagonalizationReport rot = diagonalize(mat_of({{0, -1}, {1, 0}}));
  check(rot.decided && !rot.diagonalizable &&
            rot.reason == FailureDetail::DiagonalizeRealOnly,
        "diagonalize rotacao: real-only (autovalores ±i)");
  // Nao-quadrada: failure do eigensystem propaga, decidido=false (nao e prova).
  const DiagonalizationReport ns = diagonalize(mat_of({{1, 2, 3}, {4, 5, 6}}));
  check(!ns.decided && !ns.diagonalizable && ns.failed() &&
            ns.reason == FailureDetail::EigensystemFailed,
        "diagonalize nao-quadrada: decidido=false com failure propagado");
}

int symmath_suite_linalg_eigensystem() {
  test_singular_zero_matrix();
  test_singular_rank_one_and_nilpotent();
  test_singular_jordan_block();
  test_proof_channel();
  test_recusals();
  test_diagonalize();
  return report("linalg_eigensystem OK");
}

SYM_MATH_REGISTER("linalg_eigensystem", "linalg", symmath_suite_linalg_eigensystem)
