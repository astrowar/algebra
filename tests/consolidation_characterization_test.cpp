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
  const RowReduceResult rr = row_reduce(singular);
  check(!rr.failed() && rr.pivot_columns == std::vector<long long>{1},
        "row_reduce singular: pivô apenas na coluna 1 (1-based), obtido: " +
            (rr.pivot_columns.empty() ? std::string("<vazio>") : std::to_string(rr.pivot_columns[0])));
}

int symmath_suite_consolidation_characterization() {
  test_canon_rat_division_and_arithmetic();
  test_detail_rat_helpers();
  test_expr_equal_basics();
  test_simplify_power_fusion();
  test_linear_solve_and_rref();
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("consolidation_characterization", "algebra", symmath_suite_consolidation_characterization)
}  // namespace
