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
  // REVIEW(defect)[likely]: only !ok() is asserted, so any refusal reason passes; expected the n<=12 cap reason/kind checked.
  check(!ok(permanent(std::get<Matrix>(Matrix::identity(13)))),
        "[LINALG] permanent(I_13) recusado (teto n <= 12, Ryser)");
  const Matrix adj = value_of(adjugate(a));
  check(mat_is(adj, {{-24, 18, 5}, {20, -15, -4}, {-5, 4, 1}}),
        "[LINALG] adjugate(A) == GT SymPy (valores, não forma)");
  const Matrix product = value_of(matmul(a, adj));
  // REVIEW(contract)[confirmed]: det(A*adj) == det(A)^3, not det(A)^2; the '== 1' holds only because det(A)=1 here, and determinant().value is read without checking failure; expected failure check and det(A)^3 wording.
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
  // REVIEW(unhandled)[likely]: cofactor signs are only pinned at (1,1) and (1,2); expected (1,3) == -5 and a (2,*) sign checked to cover (-1)^(i+j) fully.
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
  // REVIEW(defect)[confirmed]: only !failed() is asserted, never the value; expected det7.value == v0*v1*...*v6 (probe confirms that value).
  check(!det7.failed(), "[LINALG] det diagonal simbólico 7x7 é resolvido (antes teto 3 recusava)");
  // Expoente simbólico continua fora do domínio: recusa honesta, nunca palpite.
  const Matrix sym_exp = value_of(Matrix::from_rows({{make_pow(symbol("x"), symbol("y")), number(1)},
                                                     {number(1), symbol("x")}}));
  check(determinant(sym_exp).failed(), "[LINALG] det com expoente simbólico x^y recusado");
}

// --- A.14 / L-LIN-RECT: face retangular linear_solve_rectangular -------------------
// As tres verificacoes exatas da arbitragem, em cada sistema consistente:
// A*x_p == b, A*N == 0 (cada vetor da base) e dim N == n - rank.
// O caminho quadrado de linear_solve permanece intocado (pin de regressao abaixo).

Vector vec_of(std::initializer_list<long long> values) {
  Vector out;
  for (const long long x : values) out.push_back(number(x));
  return out;
}

bool vec_is_rational(const Vector& v,
                     std::initializer_list<std::pair<long long, long long>> expected) {
  if (v.size() != expected.size()) return false;
  std::size_t i = 0;
  for (const auto& [num, den] : expected) {
    if (!equivalent(v[i], rational(num, den))) return false;
    ++i;
  }
  return true;
}

bool matvec_equals(const Matrix& a, const Vector& v, const Vector& expected) {
  const auto product = matvec(a, v);
  if (!ok(product)) return false;
  const Vector product_vec = value_of(product);
  if (product_vec.size() != expected.size()) return false;
  for (std::size_t i = 0; i < expected.size(); ++i)
    if (!equivalent(product_vec[i], expected[i])) return false;
  return true;
}

bool matvec_is_zero(const Matrix& a, const Vector& v, long long rows) {
  Vector zeros(static_cast<std::size_t>(rows), number(0));
  return matvec_equals(a, v, zeros);
}

void check_rectangular_consistent(const RectangularLinearSolution& sol, const Matrix& a,
                                  const Vector& b, long long cols, const char* label) {
  check(!sol.failed() && sol.failure == FailureKind::None &&
            sol.consistency == Consistency::Consistent &&
            static_cast<long long>(sol.particular.size()) == cols,
        std::string("[LIN-RECT] ") + label + ": consistente, sem falha, particular de tamanho n");
  check(sol.null_space.size() + static_cast<std::size_t>(sol.rank) == static_cast<std::size_t>(cols),
        std::string("[LIN-RECT] ") + label + ": dim N == n - rank");
  if (!sol.failed() && sol.particular.size() == static_cast<std::size_t>(cols))
    check(matvec_equals(a, sol.particular, b),
          std::string("[LIN-RECT] ") + label + ": A*x_p == b exato");
  bool kernel_zero = true;
  for (const Vector& basis_vector : sol.null_space)
    kernel_zero = kernel_zero && static_cast<long long>(basis_vector.size()) == cols &&
                                  matvec_is_zero(a, basis_vector, a.rows());
  check(kernel_zero, std::string("[LIN-RECT] ") + label + ": A*N == 0 exato para cada vetor");
}

void test_rectangular_underdetermined() {
  group("lin_rect_subdeterminado");
  // Posto 1 em 3 colunas: 2x3, dim N = 3-1 = 2.
  const Matrix a = mat_of({{1, 2, 3}, {2, 4, 6}});
  const Vector b = vec_of({1, 2});
  const RectangularLinearSolution sol = linear_solve_rectangular(a, b);
  check_rectangular_consistent(sol, a, b, 3, "subdeterminado 2x3 posto 1");
  check(sol.rank == 1 && vec_is(sol.particular, {1, 0, 0}) && sol.null_space.size() == 2 &&
            vec_is(sol.null_space[0], {-2, 1, 0}) && vec_is(sol.null_space[1], {-3, 0, 1}),
        "[LIN-RECT] 2x3: particular (1,0,0), N = span{(-2,1,0),(-3,0,1)}");
  check(!sol.unique(), "[LIN-RECT] 2x3 subdeterminado: sem unicidade alegada");
  // Posto 2 em 3 colunas: particular (1,0,2), dim N = 1.
  const Matrix c = mat_of({{1, 1, 1}, {1, -1, 0}});
  const Vector d = vec_of({3, 1});
  const RectangularLinearSolution sol2 = linear_solve_rectangular(c, d);
  check_rectangular_consistent(sol2, c, d, 3, "subdeterminado 2x3 posto 2");
  check(sol2.rank == 2 && vec_is(sol2.particular, {2, 1, 0}) && sol2.null_space.size() == 1 &&
            vec_is_rational(sol2.null_space[0], {{-1, 2}, {-1, 2}, {1, 1}}),
        "[LIN-RECT] 2x3 posto 2: particular (2,1,0), N = span{(-1/2,-1/2,1)}");
  // Linha zero: posto 1, particular (0,0,1), dim N = 2.
  const Matrix z = mat_of({{0, 0, 0}, {1, 0, 2}});
  const Vector zb = vec_of({0, 2});
  const RectangularLinearSolution solz = linear_solve_rectangular(z, zb);
  check_rectangular_consistent(solz, z, zb, 3, "linha zero 2x3");
  check(solz.rank == 1 && vec_is(solz.particular, {2, 0, 0}) && solz.null_space.size() == 2 &&
            vec_is(solz.null_space[0], {0, 1, 0}) && vec_is(solz.null_space[1], {-2, 0, 1}),
        "[LIN-RECT] linha zero: particular (2,0,0), N = span{(0,1,0),(-2,0,1)}");
}

void test_rectangular_overdetermined() {
  group("lin_rect_sobredeterminado");
  // Consistente: 3x2 posto 2, dim N = 0, solucao unica (2,1).
  const Matrix a = mat_of({{1, 1}, {1, -1}, {2, 1}});
  const Vector b = vec_of({3, 1, 5});
  const RectangularLinearSolution sol = linear_solve_rectangular(a, b);
  check_rectangular_consistent(sol, a, b, 2, "sobredeterminado consistente 3x2");
  check(sol.rank == 2 && vec_is(sol.particular, {2, 1}) && sol.null_space.empty() && sol.unique(),
        "[LIN-RECT] 3x2 consistente: x_p=(2,1), N vazio, unico");
  // Consistente com particular fracionario: 3x2 posto 2, x_p = (0, 1/2), dim N = 0.
  const Matrix frac = mat_of({{1, 2}, {2, 4}, {1, 0}});
  const Vector frac_b = vec_of({1, 2, 0});
  const RectangularLinearSolution frac_sol = linear_solve_rectangular(frac, frac_b);
  check_rectangular_consistent(frac_sol, frac, frac_b, 2, "sobredeterminado fracionario 3x2");
  check(frac_sol.rank == 2 && vec_is_rational(frac_sol.particular, {{0, 1}, {1, 2}}) &&
            frac_sol.null_space.empty(),
        "[LIN-RECT] 3x2 fracionario: x_p=(0,1/2), N vazio");
  // Inconsistente com posto deficiente: prova de 0 = nao-zero da eliminacao;
  // particular e nucleo ficam vazios (convencao Inconsistent), posto 1.
  const Matrix inc = mat_of({{1, 1}, {1, 1}, {2, 2}});
  const RectangularLinearSolution bad = linear_solve_rectangular(inc, vec_of({1, 2, 3}));
  check(!bad.failed() && bad.failure == FailureKind::None &&
            bad.consistency == Consistency::Inconsistent && bad.rank == 1 &&
            bad.particular.empty() && bad.null_space.empty(),
        "[LIN-RECT] 3x2 inconsistente: Inconsistent, posto 1, particular/nucleo vazios");
  check(std::string(consistency_name(bad.consistency)) == "inconsistent",
        "[LIN-RECT] inconsistente diagnosticavel por consistency_name");
}

void test_rectangular_refusals_and_symbolic() {
  group("lin_rect_recusas_e_simbolico");
  // Gate de LINHAS: rhs de tamanho == cols (3) mas != rows (2) e recusa, nao UB.
  const RectangularLinearSolution mismatch =
      linear_solve_rectangular(mat_of({{1, 2, 3}, {2, 4, 6}}), vec_of({1, 2, 3}));
  check(mismatch.failed() && mismatch.failure == FailureKind::InvalidArgument &&
            mismatch.particular.empty(),
        "[LIN-RECT] rhs tamanho cols != rows: InvalidArgument");
  const RectangularLinearSolution empty = linear_solve_rectangular(Matrix{}, Vector{});
  check(empty.failed() && empty.failure == FailureKind::InvalidArgument,
        "[LIN-RECT] matriz vazia: InvalidArgument");
  // Simbolico retangular 2x3: a*x + y = 2, z = 3 — particular/nucleo sob condicao a != 0,
  // rank 2, dim N = 3-2 = 1 (RREF parametrica MAT-04, sem palpite de pivo).
  const Matrix sym = value_of(Matrix::from_rows(
      {Vector{symbol("a"), number(1), number(0)}, Vector{number(0), number(0), number(1)}}));
  const RectangularLinearSolution s = linear_solve_rectangular(sym, vec_of({2, 3}));
  // REVIEW(defect)[likely]: symbolic case asserts only rank, sizes and non-null conditions, never particular/null_space values or A*x_p == b; expected substitution and condition content checked.
  check(!s.failed() && s.consistency == Consistency::Consistent && s.rank == 2 &&
            s.particular.size() == 3 && s.null_space.size() == 1 && !s.conditions.is_null(),
        "[LIN-RECT] simbolico 2x3: consistente sob condicao, rank 2, dim N == n - rank == 1");
}

void test_square_face_unchanged() {
  group("lin_rect_face_quadrada_intocada");
  // Regressao: linear_solve quadrado continua exato e unico.
  const LinearSolution sq = linear_solve(mat_of({{1, 2}, {3, 4}}), vec_of({5, 11}));
  check(!sq.failed() && sq.unique() && sq.rank == 2 && vec_is(sq.particular, {1, 2}),
        "[LIN-RECT] pin: linear_solve 2x2 (1,2) unico");
  // Regressao: linear_solve retangular continua recusado (a face nova e separada).
  const LinearSolution refused = linear_solve(mat_of({{1, 2, 3}, {2, 4, 6}}), vec_of({1, 2}));
  check(refused.failed() && refused.failure == FailureKind::InvalidArgument,
        "[LIN-RECT] pin: linear_solve retangular ainda recusado, face nova e separada");
  // O exemplo inconsistente quadrado do documento de decisoes continua igual.
  const LinearSolution inc = linear_solve(mat_of({{1, 1}, {1, 1}}), vec_of({1, 2}));
  check(!inc.failed() && inc.consistency == Consistency::Inconsistent && inc.particular.empty(),
        "[LIN-RECT] pin: [[1,1],[1,1]]*x=(1,2) Inconsistent em linear_solve");
}

void test_s11_typed_refusals_and_options() {
  group("s11_refusais_tipadas");
  const Matrix singular = mat_of({{1, 1}, {2, 2}});
  // Singularidade PROVADA (coluna zero após pivoteamento): SingularityEncountered +
  // status Singular — nunca InvalidArgument (S-11, §6 revalidação).
  const LUFactors sing = lu_factor(singular);
  check(sing.failed() && sing.failure == FailureKind::SingularityEncountered &&
            sing.status == FactorizationStatus::Singular &&
            std::string(factorization_status_name(sing.status)) == "singular",
        "[S-11] lu_factor singular: SingularityEncountered + status Singular");
  // lu_solve propaga a recusa tipada da fatoração (não o default NotSupported).
  const LinearSolution via_lu = lu_solve(sing, vec_of({1, 2}));
  check(via_lu.failed() && via_lu.failure == FailureKind::SingularityEncountered,
        "[S-11] lu_solve propaga SingularityEncountered da fatoração recusada");
  // Fatoração vazia (sem prova): NotProven, não NotSupported.
  check(lu_solve(LUFactors{}, vec_of({1, 2})).failure == FailureKind::NotProven,
        "[S-11] lu_solve(LUFactors{}): NotProven (fatoração incompleta)");
  // Fatoração bem-sucedida carrega status Factored.
  check(lu_factor(mat_of({{2, 1}, {1, 3}})).status == FactorizationStatus::Factored,
        "[S-11] lu_factor invertível: status Factored");
  // Determinante singular é PROVA: failure None com valor 0.
  const DetResult det_sing = determinant(singular);
  check(!det_sing.failed() && det_sing.value == number(0),
        "[S-11] determinant singular == 0 com failure None (prova, não recusa)");
  // options.limits é lido: max_nodes abaixo da contagem de entradas => BudgetExhausted.
  LinalgOptions tight;
  tight.limits.max_nodes = 1;
  check(determinant(mat_of({{2, 1}, {1, 3}}), tight).failure == FailureKind::BudgetExhausted,
        "[S-11] determinant com max_nodes=1: BudgetExhausted");
  check(row_reduce(mat_of({{2, 1}, {1, 3}}), tight).failure == FailureKind::BudgetExhausted,
        "[S-11] row_reduce com max_nodes=1: BudgetExhausted");
  // zero_test injetado é lido: teste invertido contradiz a prova exata de
  // literais => NotProven (nunca substituído silenciosamente).
  LinalgOptions inverted;
  inverted.zero_test = [](const Expression& e) {
    const auto rational = e.try_rational();
    if (!rational) return ZeroKind::Unknown;
    return rational->is_zero() ? ZeroKind::NonZero : ZeroKind::Zero;
  };
  check(linear_solve(mat_of({{1, 0}, {0, 1}}), vec_of({1, 2}), inverted).failure ==
            FailureKind::NotProven,
        "[S-11] zero_test invertido: linear_solve => NotProven");
  check(lu_factor(mat_of({{1, 0}, {0, 1}}), inverted).failure == FailureKind::NotProven,
        "[S-11] zero_test invertido: lu_factor => NotProven");
  // O default continua intacto: mesmo sistema com options default resolve.
  check(!linear_solve(mat_of({{1, 0}, {0, 1}}), vec_of({1, 2})).failed(),
        "[S-11] default options: identidade resolve normalmente");
  // [§33/E-05] default-construido nao e "nao implementado": os sete resultados de
  // solve.hpp nascem com failure == None (neutro), e as recusas tipadas
  // (BudgetExhausted/NotProven/SingularityEncountered acima) so surgem de faces.
  check(LinearSolution{}.failure == FailureKind::None && !LinearSolution{}.unique() &&
            LUFactors{}.failure == FailureKind::None &&
            RowReduceResult{}.failure == FailureKind::None &&
            LinearSystem{}.failure == FailureKind::None &&
            RectangularLinearSolution{}.failure == FailureKind::None &&
            InverseResult{}.failure == FailureKind::None && DetResult{}.failure == FailureKind::None,
        "[§33] defaults de LinearSolution/LUFactors/RowReduceResult/LinearSystem/"
        "RectangularLinearSolution/InverseResult/DetResult: failure == None");
}

}  // namespace

int symmath_suite_linalg_subspaces() {
  scenario("rank_permanente_adjudante", test_rank_permanent_adjugate);
  scenario("minor_cofactor", test_minor_cofactor);
  scenario("subespacos", test_subspaces);
  scenario("simb_radical_ordem", test_symbolic_radical_and_order);
  scenario("lin_rect_subdeterminado", test_rectangular_underdetermined);
  scenario("lin_rect_sobredeterminado", test_rectangular_overdetermined);
  scenario("lin_rect_recusas_e_simbolico", test_rectangular_refusals_and_symbolic);
  scenario("lin_rect_face_quadrada_intocada", test_square_face_unchanged);
  scenario("s11_refusais_tipadas", test_s11_typed_refusals_and_options);
  return report("linalg_subspaces OK");
}

SYM_MATH_REGISTER("linalg_subspaces", "linalg", symmath_suite_linalg_subspaces)
