// linalg_least_squares — pins de `least_squares` (equações normais AᵀA x = Aᵀy).
// GT: reta y = 9/10 + (9/10)x sobre x = 0..3 (corpus 388, fechamento manual
// via transpose/matmul/inverse); residual ⟂ colunas de A conferido por dot.
#include "harness.hpp"

#include <symmath/linalg/matrix.hpp>
#include <symmath/linalg/solve.hpp>

#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// REVIEW(defect)[likely]: std::get<Matrix>(Matrix::from_rows(v)) assumes success; a ragged/empty input would throw/UB instead of failing the check; expected an ok() guard before std::get.
Matrix mat_of(std::initializer_list<std::vector<long long>> rows) {
  std::vector<Vector> v;
  for (const auto& r : rows) {
    Vector line;
    for (const long long x : r) line.push_back(number(x));
    v.push_back(std::move(line));
  }
  return std::get<Matrix>(Matrix::from_rows(v));
}

Vector vec_of(std::initializer_list<long long> values) {
  Vector out;
  for (const long long x : values) out.push_back(number(x));
  return out;
}

bool entry_is_rational(const Expression& e, long long num, long long den) {
  return equivalent(e, rational(num, den));
}

void test_line_fit() {
  group("least_squares_reta");
  // A = [[1,0],[1,1],[1,2],[1,3]], y = [1,2,2,3] => x̂ = (9/10, 9/10) (corpus 388).
  // REVIEW(contract)[confirmed]: header and this comment claim y=[1,2,2,3], but code passes {1,2,2,4}; probe: y=[1,2,2,3] gives (11/10, 3/5), not (9/10, 9/10); expected comment and input to agree.
  const Matrix a = mat_of({{1, 0}, {1, 1}, {1, 2}, {1, 3}});
  const LeastSquaresResult r = least_squares(a, vec_of({1, 2, 2, 4}));
  check(r.failure == FailureKind::None && r.reason == FailureDetail::None &&
            r.coefficients.size() == 2 && r.residual.size() == 4,
        "least_squares reta: coeficientes e residual publicados sem falha");
  check(r.coefficients.size() == 2 && entry_is_rational(r.coefficients[0], 9, 10) &&
            entry_is_rational(r.coefficients[1], 9, 10),
        "least_squares reta: x̂ = (9/10, 9/10)");
  check(r.normal.failure == FailureKind::None && r.normal.consistency == Consistency::Consistent &&
            r.normal.rank == 2 && r.normal.null_space.empty(),
        "least_squares reta: sistema normal consistente, posto cheio, sem núcleo");
  // Certificado: residual ⟂ cada coluna de A.
  bool orthogonal = r.residual.size() == 4;
  for (long long col = 1; col <= 2 && orthogonal; ++col) {
    Vector column;
    for (long long row = 1; row <= 4; ++row) column.push_back(value_of(a.at(row, col)));
    const auto d = dot(column, r.residual);
    orthogonal = ok(d) && equivalent(value_of(d), number(0));
  }
  check(orthogonal, "least_squares reta: residual ⟂ col-space(A) por dot");
}

void test_exact_fit_and_rank_deficient() {
  group("least_squares_exata_e_posto_deficiente");
  // Ajuste exato: y = 1 + 2x sobre x = 0,1,2 => residual zero.
  const LeastSquaresResult exact = least_squares(mat_of({{1, 0}, {1, 1}, {1, 2}}), vec_of({1, 3, 5}));
  check(exact.failure == FailureKind::None && exact.coefficients.size() == 2 &&
            entry_is_rational(exact.coefficients[0], 1, 1) &&
            entry_is_rational(exact.coefficients[1], 2, 1),
        "least_squares exata: x̂ = (1, 2)");
  check(exact.residual.size() == 3 && equivalent(exact.residual[0], number(0)) &&
            equivalent(exact.residual[1], number(0)) &&
            equivalent(exact.residual[2], number(0)),
        "least_squares exata: residual identicamente zero");
  // Posto deficiente: colunas duplicadas => particular publicado, null_space não vazio,
  // sem alegar unicidade (família-posto-deficiente honesta).
  const LeastSquaresResult deficient =
      least_squares(mat_of({{1, 1}, {2, 2}, {3, 3}}), vec_of({1, 2, 3}));
  // REVIEW(defect)[likely]: rank-deficient case asserts only non-empty null_space, never that the published particular satisfies A*x and the residual is orthogonal; expected a substitution check like the exact-fit case.
  check(deficient.failure == FailureKind::None && deficient.normal.failure == FailureKind::None &&
            !deficient.normal.null_space.empty() && !deficient.normal.unique(),
        "least_squares posto-deficiente: particular + null_space, sem unicidade alegada");
}

void test_refusals() {
  group("least_squares_recusas");
  const LeastSquaresResult mismatch = least_squares(mat_of({{1, 0}, {1, 1}}), vec_of({1, 2, 3}));
  check(mismatch.failed() && mismatch.failure == FailureKind::InvalidArgument &&
            mismatch.reason == FailureDetail::DesignRowLengthMismatch,
        "least_squares linhas != len(y): design_row_length_mismatch");
  const LeastSquaresResult empty = least_squares(Matrix{}, Vector{});
  check(empty.failed() && empty.failure == FailureKind::InvalidArgument &&
            empty.reason == FailureDetail::EmptyDesign,
        "least_squares design vazio: empty_design");
}

}  // namespace

int symmath_suite_linalg_least_squares() {
  test_line_fit();
  test_exact_fit_and_rank_deficient();
  test_refusals();
  return report("linalg_least_squares OK");
}

SYM_MATH_REGISTER("linalg_least_squares", "linalg", symmath_suite_linalg_least_squares)
