// Characterization pins for the consolidation audit (T0.4): behaviors that must
// NOT change when SC-02/SC-08/SC-20/SC-29 implementations are consolidated.
// These pins record CURRENT behavior on the unmodified baseline; a consolidation
// batch that breaks one of them changed a contract, not just an implementation.
// Internal helpers are pinned directly (precedent: core_integrity_test.cpp).
#include "harness.hpp"

#include "internal/poly_canon.hpp"   // canon_rat_* — única verdade aritmética racional
#include "internal/rat_detail.hpp"   // detail::rat_abs/rat_sub/rat_half — donos únicos

#include "symmath/algebra/simplify.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/linalg/solve.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_canon_rat_division_and_arithmetic() {
  group("characterization_canon_rat");
  check(!canon_rat_div(Rational(1), Rational(0)).has_value(), "canon_rat_div por zero e nullopt");
  check(!canon_rat_div(Rational(0), Rational(0)).has_value(), "canon_rat_div 0/0 e nullopt");
  const auto half = canon_rat_div(Rational(1), Rational(2));
  check(half && *half == Rational(1, 2), "canon_rat_div(1,2) == 1/2");
  check(canon_rat_add(Rational(1, 2), Rational(1, 3)) == Rational(5, 6), "canon_rat_add(1/2,1/3) == 5/6");
  check(canon_rat_sub(Rational(1, 2), Rational(1, 3)) == Rational(1, 6), "canon_rat_sub(1/2,1/3) == 1/6");
  check(canon_rat_mul(Rational(2, 3), Rational(3, 4)) == Rational(1, 2), "canon_rat_mul(2/3,3/4) == 1/2");
  check(canon_rat_neg(Rational(3, 4)) == Rational(-3, 4), "canon_rat_neg(3/4) == -3/4");
}

void test_detail_rat_helpers() {
  group("characterization_detail_rat");
  check(detail::rat_abs(Rational(-3, 2)) == Rational(3, 2), "rat_abs(-3/2) == 3/2");
  check(detail::rat_abs(Rational(0)) == Rational(0), "rat_abs(0) == 0");
  check(detail::rat_abs(Rational(5)) == Rational(5), "rat_abs(5) == 5");
  check(detail::rat_sub(Rational(1, 2), Rational(1, 3)) == Rational(1, 6), "rat_sub(1/2,1/3) == 1/6");
  check(detail::rat_half(Rational(1, 2)) == Rational(1, 4), "rat_half(1/2) == 1/4");
  check(detail::rat_half(Rational(3)) == Rational(3, 2), "rat_half(3) == 3/2");
}

void test_expr_equal_basics() {
  group("characterization_expr_equal");
  check(expr_equal(symbol("x"), symbol("x")), "expr_equal(x, x)");
  check(!expr_equal(symbol("x"), symbol("y")), "!expr_equal(x, y)");
  check(!expr_equal(number(1), number(2)), "!expr_equal(1, 2)");
  check(!expr_equal(number(1), symbol("x")), "!expr_equal(1, x)");
  check(expr_equal(number(1), number(1)), "expr_equal(1, 1)");
}

void test_simplify_power_fusion() {
  group("characterization_simplify_power_fusion");
  // Medido em simplify.cpp: 2 passes nao fundem pow(pow(k,1/3),2) -> pow(k,2/3);
  // o teto de 4 passes existe para isto. Pin da fusao (SC-20).
  const Expression fused = simplify(pow(pow(symbol("k"), rational(1, 3)), number(2)));
  check(format(fused) == format(pow(symbol("k"), rational(2, 3))),
        "simplify(pow(pow(k,1/3),2)) == pow(k,2/3), obtido: " + format(fused));
  const Expression tower = simplify(pow(pow(symbol("y"), rational(1, 2)), number(-1)));
  check(format(tower) == format(pow(symbol("y"), rational(-1, 2))),
        "simplify(pow(pow(y,1/2),-1)) == pow(y,-1/2), obtido: " + format(tower));
}

void test_linear_solve_and_rref() {
  group("characterization_linear_solve");
  // 2x + y = 5 ; x + 3y = 6  =>  x = 9/5, y = 7/5.
  const Matrix a = value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}));
  const Vector b = Vector{number(5), number(6)};
  const LinearSolution sol = linear_solve(a, b);
  check(!sol.failed() && sol.unique(), "linear_solve 2x2 invertivel: unico, sem falha");
  check(sol.particular.size() == 2 && format(sol.particular[0]) == "9/5",
        "linear_solve: x == 9/5, obtido: " +
            (sol.particular.size() == 2 ? format(sol.particular[0]) : std::string("<vazio>")));
  check(sol.particular.size() == 2 && format(sol.particular[1]) == "7/5",
        "linear_solve: y == 7/5, obtido: " +
            (sol.particular.size() == 2 ? format(sol.particular[1]) : std::string("<vazio>")));
  check(sol.rank == 2, "linear_solve: rank == 2");
  // Singular: x + y = 1 ; 2x + 2y = 2 — rank 1, nucleo de dimensao 1.
  const Matrix singular = value_of(Matrix::from_rows({{number(1), number(1)}, {number(2), number(2)}}));
  const LinearSolution sing = linear_solve(singular, Vector{number(1), number(2)});
  check(!sing.failed() && sing.consistency == Consistency::Consistent,
        "linear_solve singular consistente");
  check(sing.rank == 1 && sing.null_space.size() == 1, "singular: rank 1, nucleo 1-dim");
  // Valor da base (nao so o tamanho): RD04 (sinal do nucleo) sobrevive a um pin so de
  // tamanho — base do nucleo de x+y=0 e (-1, 1) nesta convencao.
  check(sing.null_space.size() == 1 && sing.null_space[0].size() == 2 &&
            format(sing.null_space[0][0]) == "-1" && format(sing.null_space[0][1]) == "1",
        "singular: base do nucleo == (-1, 1)");
  const RowReduceResult rr = row_reduce(singular);
  check(!rr.failed() && rr.pivot_columns == std::vector<long long>{1},
        "row_reduce singular: pivô apenas na coluna 1 (1-based), obtido: " +
            (rr.pivot_columns.empty() ? std::string("<vazio>") : std::to_string(rr.pivot_columns[0])));
}

void test_determinant_lu_inverse() {
  group("characterization_determinant_lu_inverse");
  // det [[2,1],[1,3]] = 5 (caminho Bareiss via rat_determinant/integer_lcm).
  const Matrix a = value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}));
  const DetResult det = determinant(a);
  check(!det.failed() && format(det.value) == "5",
        "determinant([[2,1],[1,3]]) == 5, obtido: " + format(det.value));
  const DetResult det_sing =
      determinant(value_of(Matrix::from_rows({{number(1), number(1)}, {number(2), number(2)}})));
  check(!det_sing.failed() && format(det_sing.value) == "0",
        "determinant singular == 0, obtido: " + format(det_sing.value));
  // LU: L*U == A (com permutacao 1-based) e lu_solve recupera x=9/5, y=7/5.
  const LUFactors lu = lu_factor(a);
  check(!lu.failed(), "lu_factor([[2,1],[1,3]]) sem falha");
  const LinearSolution via_lu = lu_solve(lu, Vector{number(5), number(6)});
  check(!via_lu.failed() && via_lu.particular.size() == 2 && format(via_lu.particular[0]) == "9/5" &&
            format(via_lu.particular[1]) == "7/5",
        "lu_solve: x == 9/5, y == 7/5");
  // Inversa de [[2,1],[1,3]] = (1/5)*[[3,-1],[-1,2]].
  const InverseResult inv = inverse(a);
  check(!inv.failed() && inv.status == MatrixStatus::Invertible,
        "inverse([[2,1],[1,3]]) invertivel");
  if (!inv.failed() && inv.status == MatrixStatus::Invertible) {
    check(format(value_of(inv.value.at(1, 1))) == "3/5", "inversa[1][1] == 3/5");
    check(format(value_of(inv.value.at(1, 2))) == "-1/5", "inversa[1][2] == -1/5");
    check(format(value_of(inv.value.at(2, 2))) == "2/5", "inversa[2][2] == 2/5");
  }
}

void test_mutation_guided_pins() {
  group("characterization_mutation_guided");
  // G04: try_rational_entry(null) deve ser nullopt, nunca trap (guarda is_null).
  check(!detail::try_rational_entry(Expression()).has_value(),
        "try_rational_entry(null) == nullopt");
  check(detail::try_rational_entry(number(3)) == std::optional<Rational>(Rational(3)),
        "try_rational_entry(3) == 3");
  // G07: rat_gauss_solve com grade vazia / coluna vazia e decidido e consistente.
  const detail::ExactGauss empty_gauss = detail::rat_gauss_solve({}, {});
  check(empty_gauss.decided && empty_gauss.consistent && empty_gauss.particular.empty(),
        "rat_gauss_solve({}) decidido e consistente");
  const detail::ExactGauss zero_col = detail::rat_gauss_solve({{}}, {});
  check(zero_col.decided && zero_col.consistent, "rat_gauss_solve({{}}) decidido e consistente");
  // G08: determinante exigindo troca de linha (pivo zero em k=0): det[[0,1],[1,0]] == -1.
  const DetResult swap_det =
      determinant(value_of(Matrix::from_rows({{number(0), number(1)}, {number(1), number(0)}})));
  check(!swap_det.failed() && format(swap_det.value) == "-1",
        "determinant([[0,1],[1,0]]) == -1 (troca de linha), obtido: " + format(swap_det.value));
  const DetResult det3 = determinant(value_of(Matrix::from_rows(
      {{number(0), number(1), number(2)}, {number(1), number(0), number(3)}, {number(4), number(5), number(0)}})));
  check(!det3.failed() && format(det3.value) == "22",
        "determinant 3x3 == 22, obtido: " + format(det3.value));
  // G14: determinante da matriz vazia e 1 (identidade multiplicativa).
  check(detail::rat_determinant({}) == Rational(1), "rat_determinant({}) == 1");
  // G16/G17/G18: interpolacao de Lagrange de f(x)=1+2x+x^2 nos pontos 0,1,2.
  const auto coeffs = detail::lagrange_coefficients({Rational(0), Rational(1), Rational(2)},
                                                    {Rational(1), Rational(4), Rational(9)});
  check(coeffs.size() == 3 && coeffs[0] == Rational(1) && coeffs[1] == Rational(2) &&
            coeffs[2] == Rational(1),
        "lagrange_coefficients(0,1,2; 1,4,9) == [1,2,1]");
}

int symmath_suite_consolidation_characterization() {
  test_canon_rat_division_and_arithmetic();
  test_detail_rat_helpers();
  test_expr_equal_basics();
  test_simplify_power_fusion();
  test_linear_solve_and_rref();
  test_determinant_lu_inverse();
  test_mutation_guided_pins();
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("consolidation_characterization", "algebra", symmath_suite_consolidation_characterization)
}  // namespace
