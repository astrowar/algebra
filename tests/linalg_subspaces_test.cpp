// linalg_subspaces — rank/permanente/adjudante/nullspace/columnspace/rowspace.
// GT independente: SymPy (matrices) e verificação por substituição (A·v = 0).
#include "harness.hpp"

#include <symmath/linalg/solve.hpp>
#include <symmath/linalg/matrix.hpp>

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

bool vec_is(const Vector& v, std::initializer_list<long long> expected) {
  if (v.size() != expected.size()) return false;
  std::size_t i = 0;
  for (const long long x : expected) {
    if (!equivalent(v[i], number(x))) return false;  // valor, não forma dobrada
    ++i;
  }
  return true;
}

bool mat_is(const Matrix& m, std::initializer_list<std::initializer_list<long long>> expected) {
  if (static_cast<std::size_t>(m.rows()) != expected.size()) return false;
  std::size_t r = 0;
  for (const auto& row : expected) {
    if (static_cast<std::size_t>(m.cols()) != row.size()) return false;
    std::size_t c = 0;
    for (const long long x : row) {
      const auto entry = m.try_at(static_cast<long long>(r + 1), static_cast<long long>(c + 1));
      if (!entry || !equivalent(*entry, number(x))) return false;  // valor, não forma dobrada
      ++c;
    }
    ++r;
  }
  return true;
}

void test_rank_permanent_adjugate() {
  group("la01_rank_permanente_adjudante");
  const Matrix a = mat_of({{1, 2, 3}, {0, 1, 4}, {5, 6, 0}});
  check(ok(rank(a)) && value_of(rank(a)) == 3, "[LINALG] rank([[1,2,3],[0,1,4],[5,6,0]]) == 3");
  check(ok(permanent(a)) && value_of(permanent(a)) == number(79),
        "[LINALG] permanent(A) == 79 (GT SymPy)");
  check(ok(permanent(mat_of({{1, 2}, {3, 4}}))) &&
            value_of(permanent(mat_of({{1, 2}, {3, 4}}))) == number(10),
        "[LINALG] permanent([[1,2],[3,4]]) == 10 (ad + bc)");
  check(ok(permanent(std::get<Matrix>(Matrix::identity(5)))) && value_of(permanent(std::get<Matrix>(Matrix::identity(5)))) == number(1),
        "[LINALG] permanent(I_5) == 1");
  check(!ok(permanent(std::get<Matrix>(Matrix::identity(13)))),
        "[LINALG] permanent(I_13) recusado (teto n <= 12, Ryser)");
  const Matrix adj = value_of(adjugate(a));
  check(mat_is(adj, {{-24, 18, 5}, {20, -15, -4}, {-5, 4, 1}}),
        "[LINALG] adjugate(A) == GT SymPy (valores, não forma)");
  const Matrix product = value_of(matmul(a, adj));
  check(determinant(product).value == number(1), "[LINALG] A·adj(A) tem det == det(A)^2 == 1");
  check(mat_is(value_of(adjugate(mat_of({{5}}))), {{1}}),
        "[LINALG] adjugate([[5]]) == [[1]] (convenção 1x1)");
  check(!ok(adjugate(mat_of({{1, 2, 3}, {4, 5, 6}}))),
        "[LINALG] adjugate de retangular recusado");
}

void test_minor_cofactor() {
  group("la02_minor_cofactor");
  const Matrix a = mat_of({{1, 2, 3}, {0, 1, 4}, {5, 6, 0}});
  check(mat_is(value_of(minor(a, 1, 1)), {{1, 4}, {6, 0}}), "[LINALG] minor(A,1,1) exclui linha/coluna 1");
  check(equivalent(value_of(cofactor(a, 1, 1)), number(-24)), "[LINALG] cofactor(A,1,1) == -24");
  check(equivalent(value_of(cofactor(a, 1, 2)), number(20)),
        "[LINALG] cofactor(A,1,2) == +20 (sinal (-1)^3)");
  check(!ok(minor(a, 0, 1)) && !ok(minor(a, 1, 4)),
        "[LINALG] minor com índice fora do intervalo é erro, não corte");
  check(equivalent(value_of(cofactor(mat_of({{7}}), 1, 1)), number(1)),
        "[LINALG] cofactor de 1x1 == 1 (det da matriz vazia)");
}

void test_subspaces() {
  group("la03_subespacos");
  const Matrix c = mat_of({{1, 2, 3}, {2, 4, 6}, {0, 1, 0}});  // posto 2
  check(ok(rank(c)) && value_of(rank(c)) == 2, "[LINALG] rank(C) == 2 (GT SymPy)");
  const auto ns = value_of(nullspace(c));
  check(ns.size() == 1 && vec_is(ns[0], {-3, 0, 1}), "[LINALG] nullspace(C) == span{(-3,0,1)} (GT SymPy)");
  const auto mv = value_of(matvec(c, ns[0]));
  check(mv.size() == 3 && equivalent(mv[0], number(0)) && equivalent(mv[1], number(0)) &&
            equivalent(mv[2], number(0)),
        "[LINALG] A·v == 0 para v no nullspace (verificação por substituição)");
  const auto cs = value_of(columnspace(c));
  check(cs.size() == 2 && vec_is(cs[0], {1, 2, 0}) && vec_is(cs[1], {2, 4, 1}),
        "[LINALG] columnspace(C) == colunas-pivô (GT SymPy)");
  const auto rs = value_of(rowspace(c));
  check(rs.size() == 2 && vec_is(rs[0], {1, 0, 3}) && vec_is(rs[1], {0, 1, 0}),
        "[LINALG] rowspace(C) == linhas da RREF");
  const Matrix full = mat_of({{1, 2}, {3, 4}});
  check(value_of(nullspace(full)).empty(), "[LINALG] nullspace de matriz de posto completo é vazio");
  const Matrix zero = mat_of({{0, 0}, {0, 0}});
  const auto zero_ns = value_of(nullspace(zero));
  check(zero_ns.size() == 2 && vec_is(zero_ns[0], {1, 0}) && vec_is(zero_ns[1], {0, 1}),
        "[LINALG] nullspace da matriz zero é o espaço todo");
}

void test_symbolic_radical_and_order() {
  group("la04_simb_radical_ordem");
  // [RADICAL-ATOMO] det simbólico com entradas de expoente racional: x^(1/2) como
  // átomo opaco => det([[s,1],[1,s]]) = s^2 - 1 (homomorfismo sound, sem identidade extra).
  const Expression s = make_pow(symbol("x"), rational(1, 2));
  const Matrix rad = value_of(Matrix::from_rows({{s, number(1)}, {number(1), s}}));
  const auto det_rad = determinant(rad);
  // Comparação estrutural (equivalent não prova átomos radicais: canon_polynomial sem o flag).
  check(!det_rad.failed() && format(det_rad.value) == format(make_add({make_pow(s, number(2)), number(-1)})),
        "[LINALG] det([[x^(1/2),1],[1,x^(1/2)]]) == (x^(1/2))^2 - 1");
  // Ordem simbólica até 7 (teto kMat03MaxDim): diagonal 7x7 -> produto das diagonais.
  std::vector<Vector> diag7;
  for (int i = 0; i < 7; ++i) {
    Vector line;
    for (int j = 0; j < 7; ++j) line.push_back(i == j ? symbol("v" + std::to_string(i)) : number(0));
    diag7.push_back(std::move(line));
  }
  const auto det7 = determinant(value_of(Matrix::from_rows(diag7)));
  check(!det7.failed(), "[LINALG] det diagonal simbólico 7x7 é resolvido (antes teto 3 recusava)");
  // Expoente simbólico continua fora do domínio: recusa honesta, nunca palpite.
  const Matrix sym_exp = value_of(Matrix::from_rows({{make_pow(symbol("x"), symbol("y")), number(1)},
                                                     {number(1), symbol("x")}}));
  check(determinant(sym_exp).failed(), "[LINALG] det com expoente simbólico x^y recusado");
}

}  // namespace

int symmath_suite_linalg_subspaces() {
  scenario("rank_permanente_adjudante", test_rank_permanent_adjugate);
  scenario("minor_cofactor", test_minor_cofactor);
  scenario("subespacos", test_subspaces);
  scenario("simb_radical_ordem", test_symbolic_radical_and_order);
  return report("linalg_subspaces OK");
}

SYM_MATH_REGISTER("linalg_subspaces", "linalg", symmath_suite_linalg_subspaces)
