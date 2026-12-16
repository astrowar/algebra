// Módulo linalg (FASE 5): matriz exata por valor, sistemas/solvers EXATOS (Rational/Integer),
// autovalores até grau 2 e LP por simplex racional. TUDO exato — nenhuma tolerância float nesta
// fase. Validação das raízes do solver simbólico usa substituição privada + expand() canônico
// (o core ainda não tem substitute real; ver gap documentado no relatório da missão).
#include "harness.hpp"

#include <algorithm>
#include "internal/poly_canon.hpp"   // SLD-05: oracle canônico p/ provas paramétricas EXACTAS nos asserts (precedente: calculus_integral_series_test)

#include <cmath>
#include <map>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Matrix sample_2x2() {
  return Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}});
}

Expression sym_z() { return symbol("z"); }

// Substituição estrutural privada: único caminho de verificacao ate o core ter substitute real.
Expression subst_expr(const Expression& expression, const Expression& from, const Expression& to) {
  if (expr_equal(expression, from)) return to;
  std::vector<Expression> children;
  bool changed = false;
  for (const Expression& child : expression.args()) {
    const Expression replaced = subst_expr(child, from, to);
    changed = changed || !(replaced == child);
    children.push_back(replaced);
  }
  return changed ? rebuild(expression.type(), children) : expression;
}

// Raiz PROVA: p(r) reduzido por expand() deve ser EXATAMENTE zero (sem float, sem tolerancia).
bool root_satisfies(const Expression& polynomial, const Expression& variable,
                    const Expression& value) {
  return expr_equal(expand(subst_expr(polynomial, variable, value)), number(0));
}

Expression poly_x2_minus_1() { return X() * X() - number(1); }

bool matrices_equal(const Matrix& left, const Matrix& right) {
  if (left.rows() != right.rows() || left.cols() != right.cols()) return false;
  for (long long row = 1; row <= left.rows(); ++row)
    for (long long column = 1; column <= left.cols(); ++column)
      if (!expr_equal(expand(left.at(row, column)), right.at(row, column))) return false;
  return true;
}

void test_matriz_por_valor() {
  const Matrix matrix = sample_2x2();
  check(matrix.rows() == 2 && matrix.cols() == 2 && !matrix.empty(), "dimensões legíveis");
  check(expr_equal(matrix.at(1, 1), number(1)), "acesso é base 1 e bate com as linhas dadas");
  EXPECT_REJECT(matrix.at(3, 1), "coordenada fora do alcance LANÇA (índice base 1)");
  check(!matrix.try_at(0, 0).has_value(), "try_at responde nullopt em vez de lançar");
  const Matrix modified = matrix.with_entry(1, 1, number(9));
  check(expr_equal(matrix.at(1, 1), number(1)), "with_entry devolve NOVA matriz, original intacta");
  check(expr_equal(modified.at(1, 1), number(9)), "entrada alterada visível na cópia");
}

void test_matriz_operacoes() {
  const Matrix identity = Matrix::identity(3);
  check(expr_equal(identity.at(2, 2), number(1)) && expr_equal(identity.at(1, 2), number(0)),
        "identidade construída célula a célula");
  const Matrix transposed = sample_2x2().transpose();
  check(expr_equal(transposed.at(1, 2), number(3)), "transpose troca linha por coluna");
  const Vector column{number(1), number(1)};
  const Vector product = matvec(sample_2x2(), column);
  check(expr_equal(expand(product[0]), number(3)) && expr_equal(expand(product[1]), number(7)),
        "matvec [[1,2],[3,4]]·(1,1) = (3,7) EXATO (via expand canonico)");
  check(expr_equal(expand(dot(column, column)), number(2)), "produto interno (1,1)·(1,1) = 2");
  EXPECT_REJECT(Matrix::from_rows({{number(1), number(2)}, {number(3)}}),
                "linhas de comprimentos diferentes não formam matriz");
}

void test_ponte_ast() {
  const Expression bridged = to_expression(sample_2x2());
  check(is_custom_function(bridged) && custom_function_name(bridged).text() == "Matrix",
        "matriz vira nó autodescritivo Matrix(r,c,dados) — [BUG-07] tag de origem no próprio nó");
  check(try_matrix(bridged).has_value(), "ponte reversível");
  check(!try_matrix(X()).has_value(), "expressão comum NÃO é matriz (sem coerção mágica)");
}

void test_determinante_pequeno() {
  const DetResult det = determinant(sample_2x2());
  check(det.failure == FailureKind::None && expr_equal(det.value, number(-2)),
        "GOLDEN det[[1,2],[3,4]] = -2 (exato)");
  const Matrix three_by_three = Matrix::from_rows(
      {{number(1), number(2), number(3)}, {number(4), number(5), number(6)},
       {number(7), number(8), number(10)}});
  check(expr_equal(determinant(three_by_three).value, number(-3)),
        "det 3x3 = -3 (expansão de Laplace confere)");
  const DetResult singular = determinant(Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}}));
  check(expr_equal(singular.value, number(0)), "linhas dependentes: det = 0 PROVADO");
}

void test_determinante_fracoes_e_bareiss() {
  const Matrix fractions = Matrix::from_rows({{rational(1, 2), rational(1, 3)},
                                              {rational(1, 5), rational(1, 7)}});
  check(expr_equal(determinant(fractions).value, rational(1, 210)),
        "det com frações: 1/14 - 1/15 = 1/210 EXATO (sem float)");
  // Bareiss com coeficiente > 2^63: inteiros arbitrários via Integer, sem overflow int64.
  const Integer huge = Integer::from_decimal("12345678901234567890");
  const Matrix big = Matrix::from_rows({{number(huge), number(3)}, {number(0), number(7)}});
  check(expr_equal(determinant(big).value, number(huge * Integer{7})),
        "Bareiss > 2^63: det = 7·12345678901234567890 exato");
  EXPECT_REJECT(determinant(Matrix::from_rows({{number(1), number(2)}, {number(3)}})),
                "determinante de matriz nao quadrada é entrada invalida");
}

void test_sistema_unico_3x3() {
  // GOLDEN algebra_old S1: x+y+z=6, x-y=1, y-z=1 -> (3,2,1).
  const Matrix system = Matrix::from_rows(
      {{number(1), number(1), number(1)}, {number(1), number(-1), number(0)},
       {number(0), number(1), number(-1)}});
  const LinearSolution solution = linear_solve(system, Vector{number(6), number(1), number(1)});
  check(solution.consistency == Consistency::Consistent && solution.unique(),
        "S1: sistema unico com decisao de posto");
  check(solution.rank == 3 && solution.particular.size() == 3, "posto 3 => solucao unica");
  check(expr_equal(solution.particular[0], number(3)) &&
            expr_equal(solution.particular[1], number(2)) &&
            expr_equal(solution.particular[2], number(1)),
        "GOLDEN S1: (x,y,z) = (3,2,1) EXATO — algebra_old Gauss n×n {3,2,1}");
}

void test_sistemas_fracoes_e_infinito() {
  const Matrix fractions = Matrix::from_rows({{rational(1, 2), rational(1, 3)},
                                              {rational(1, 5), rational(1, 7)}});
  const LinearSolution unique = linear_solve(fractions, Vector{number(1), number(1)});
  check(expr_equal(unique.particular[0], number(-40)) && expr_equal(unique.particular[1], number(63)),
        "sistema de fracoes: (-40, 63) EXATO — fracoes se mantem reduzidas");
  const Matrix dependent = Matrix::from_rows({{number(1), number(1)}, {number(2), number(2)}});
  const LinearSolution infinite = linear_solve(dependent, Vector{number(3), number(6)});
  check(infinite.consistency == Consistency::Consistent && infinite.rank == 1 && !infinite.unique(),
        "linhas dependentes consistentes: posto 1, familia infinita expressa");
  check(infinite.null_space.size() == 1, "base do nucleo tem cols - rank = 1 vetor");
  const Vector kernel = infinite.null_space[0];
  check(expr_equal(expand(matvec(dependent, kernel)[0]), number(0)) &&
            expr_equal(expand(matvec(dependent, kernel)[1]), number(0)),
        "vetor do nucleo satisfaz A·n = 0 EXATO");
  check(expr_equal(expand(matvec(dependent, infinite.particular)[0]), number(3)),
        "solucao particular satisfe: primeira equação vale 3");
}

// BUG-12 (LIN-RECT-UB): sistemas m×n com m≠n NÃO podem alcançar o Gauss racional-exato —
// rhs[row] indexaria fora de bounds quando linhas > colunas (leitura OOB = UB). Correção
// conservadora: rejeição estruturada no portão de linear_solve (mesmo padrão de require_square
// já usado por lu_factor/determinant); a variante ACCEPT (rhs tamanho m com gate) permanece
// decisão humana registrada em docs/TODO.md §BUG-12. Controles: quadrados intactos.
void test_linear_solve_retangular_rejeitado() {
  // m>n com rhs tamanho n (cols): exatamente o caminho que indexava OOB.
  const Matrix wide = Matrix::from_rows({{number(1), number(2), number(3)},
                                         {number(4), number(5), number(6)}});
  EXPECT_REJECT(linear_solve(wide, Vector{number(1), number(2)}),
                "BUG-12: sistema 2x3 RACIONAL é entrada invalida (nao alcanca rat_gauss_solve)");
  // m<n com rhs tamanho n: tambem fora da dobra quadrada do Gauss com particular unica.
  const Matrix tall = Matrix::from_rows({{number(1), number(2)},
                                         {number(3), number(4)},
                                         {number(5), number(6)}});
  EXPECT_REJECT(linear_solve(tall, Vector{number(1), number(2)}),
                "BUG-12: sistema 3x2 RACIONAL e entrada invalida pelo mesmo porteiro");
  // CONTROLE POSITIVO: quadrados continuam resolvendo exatamente como antes.
  const LinearSolution square = linear_solve(
      Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}}),
      Vector{number(5), number(6)});
  check(square.consistency == Consistency::Consistent && square.unique(),
        "BUG-12 controle: quadrado 2x2 segue consistente+unico (comportamento inalterado)");
}

void test_sistema_inconsistente() {
  const Matrix rows = Matrix::from_rows({{number(1), number(1)}, {number(1), number(1)}});
  const LinearSolution solution = linear_solve(rows, Vector{number(1), number(2)});
  check(solution.consistency == Consistency::Inconsistent,
        "0 = nonzero emergente da eliminacao e PROVA de inconsistencia");
  check(solution.particular.empty(), "sem solucao particular quando inconsistente");
  check(std::string(consistency_name(Consistency::Inconsistent)) == "inconsistent",
        "status diagnosticável");
}

void test_inversao_round_trip() {
  const InverseResult inverse_2x2 = inverse(sample_2x2());
  check(inverse_2x2.status == MatrixStatus::Invertible && !inverse_2x2.value.empty(),
        "[[1,2],[3,4]] invertivel com status honesto");
  check(matrices_equal(matmul(sample_2x2(), inverse_2x2.value), Matrix::identity(2)),
        "round-trip A·A^-1 = I EXATO (fracoes -2, 1, 3/2, -1/2 exatas)");
  const Matrix three = Matrix::from_rows({{number(2), number(1), number(0)},
                                          {number(0), number(2), number(1)},
                                          {number(1), number(0), number(3)}});
  check(matrices_equal(matmul(three, inverse(three).value), Matrix::identity(3)),
        "round-trip 3x3 EXATO");
}

void test_inversao_singular_e_potencias() {
  const InverseResult singular = inverse(
      Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}}));
  check(singular.status == MatrixStatus::Singular && singular.value.empty(),
        "singularidade EXATA e PROVA: status Singular, nunca devolver a entrada");
  const Matrix inverted_power = matrix_power(sample_2x2(), -1);
  check(expr_equal(inverted_power.at(1, 1), number(-2)) &&
            expr_equal(inverted_power.at(2, 1), rational(3, 2)),
        "matrix_power(A,-1) usa inverse() EXATO: A^-1 = [-2,1;3/2,-1/2]");
  check(expr_equal(expand(matrix_power(sample_2x2(), 3).at(1, 1)), number(37)),
        "A^3[1,1] = 37 exato (via expand canonico da AST de matmul)");
}

void test_row_reduce_e_lu() {
  const RowReduceResult reduced = row_reduce(sample_2x2());
  check(reduced.failure == FailureKind::None && reduced.pivot_columns.size() == 2,
        "RREF de matriz invertivel: dois pivôs");
  check(expr_equal(reduced.rref.at(1, 1), number(1)) && expr_equal(reduced.rref.at(1, 2), number(0)),
        "Echelon REDUZIDA com pivo unitário exato");
  const RowReduceResult dependent = row_reduce(
      Matrix::from_rows({{number(2), number(4)}, {number(-1), number(-2)}}));
  check(dependent.pivot_columns.size() == 1 &&
            expr_equal(dependent.rref.at(2, 1), number(0)) &&
            expr_equal(dependent.rref.at(2, 2), number(0)),
        "linha dependente zera sem palpite: [1,2;0,0]");
  check(lu_factor(Matrix::from_rows({{number(4), number(3)}, {number(6), number(3)}})).failure
            == FailureKind::None, "LU com pivotamento parcial conclui");
  const Matrix a = Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}});
  const Vector rhs{number(5), number(7)};
  const LinearSolution direct = linear_solve(a, rhs);
  const LinearSolution factored = lu_solve(lu_factor(a), rhs);
  check(factored.particular.size() == direct.particular.size() &&
            expr_equal(factored.particular[0], direct.particular[0]),
        "lu_solve coincide com linear_solve");
  check(expr_equal(direct.particular[0], rational(8, 5)) &&
            expr_equal(direct.particular[1], rational(9, 5)),
        "(x,y) = (8/5, 9/5) EXATO");
}

void test_zero_test_e_arrays() {
  check(default_zero_test(number(0)) == ZeroKind::Zero, "racional zero é PROVA de zero");
  check(default_zero_test(number(7)) == ZeroKind::NonZero, "racional não-zero também");
  check(default_zero_test(X()) == ZeroKind::Unknown, "símbolo é desconhecido, não suposição");
  const LinearSystem arrays = coefficient_arrays({cond_equal(X() + Y() - number(1), number(0))},
                                                 {X(), Y()});
  check(arrays.failure == FailureKind::None && arrays.a.rows() == 1,
        "equação linear x+y-1=0 vira array 1x2");
  check(expr_equal(arrays.a.at(1, 1), number(1)) && expr_equal(arrays.b[0], number(1)),
        "coeficientes (1,1) e lado direito 1 EXTRAÍDOS");
  const LinearSystem nonlinear = coefficient_arrays({cond_equal(sin(X()), number(0))}, {X()});
  check(is_failure(nonlinear.failure), "nao-linearidade e motivo estruturado, nao silencioso");
}

void test_polynomial_caracteristico() {
  const Expression poly = characteristic_polynomial(sample_2x2(), X());
  const Expression target = X() * X() - number(5) * X() - number(2);
  check(!poly.is_null() && expr_equal(expand(poly), expand(target)),
        "GOLDEN charpoly[[1,2],[3,4]] = x^2 - 5x - 2 EXATO (Bareiss + Lagrange)");
  const Expression mono = characteristic_polynomial(Matrix::diagonal(Vector{number(7)}), X());
  check(expr_equal(expand(mono), expand(X() - number(7))), "charpoly 1x1 = x - 7");
  check(characteristic_polynomial(Matrix::from_rows({{sqrt(number(2))}}), X()).is_null(),
        "entrada nao racional: ausencia honesta do polinomio");
}

// [SHC-097] Colisao de binder em characteristic_polynomial(A; var): quando um token Symbol da
// matriz carrega o MESMO nome da variavel, det(varI-A) colapsa var-var -> 0 e a funcao publicava
// literalmente 0 (afirmacao-falsa-silenciosa S1 medido PRE-fix: tmp/exec-shc097/probe_red_pre.txt;
// espelho QA tmp/qa-spec/evidence/probe_current.txt). Esperados daqui: RECUSA-NOMEADA (o proprio
// sympy tambem publica 0 para det(xI-A) colidente — a entrada e genuinamente mal-posta porque
// exige entradas constantes RELATIVAS a variavel; DEC-04/DEC-10 vetam interpretacao silenciosa).
void test_shc097_recusas_nomeadas() {
  // CASO CENTRAL do card: [[x,1],[0,y]] com variavel x. PRE-fix publicava Rational zero.
  EXPECT_REJECT(characteristic_polynomial(
                    Matrix::from_rows({{X(), number(1)}, {number(0), symbol("y")}}), X()),
                "[SHC-097 central] binder-colisao charpoly([[x,1],[0,y]],x): recusa-nomeada, "
                "JAMAIS publicar 0 (era S1 false-silent)");
  // VIZINHO colisao simetrica: a variavel colide com o OUTRO simbolo da diagonal.
  EXPECT_REJECT(characteristic_polynomial(
                    Matrix::from_rows({{X(), number(1)}, {number(0), symbol("y")}}), symbol("y")),
                "[SHC-097 vizinho] colisao simetrica (variavel y vs simbolo y): recusa-nomeada");
  // VIZINHO colisao PARCIAL em 3x3: o conflito esta no elemento off-diagonal (a,x na linha 1).
  EXPECT_REJECT(characteristic_polynomial(
                    Matrix::from_rows({{symbol("a"), X(), number(0)},
                                       {number(0), symbol("b"), number(1)},
                                       {number(1), number(0), symbol("c")}}), X()),
                "[SHC-097 vizinho] colisao parcial 3x3 (off-diagonal x == var): recusa-nomeada");
  // VIZINHO conservador: binder dentro de atomo OPAco sin(x) tambem colide (percorre tokens
  // aninhados — ausencia sobre suposicao, mesma traversal do gate Q(atomos-livres) DEC-51).
  EXPECT_REJECT(characteristic_polynomial(
                    Matrix::from_rows({{sin(X()), number(1)}, {number(0), symbol("b")}}), X()),
                "[SHC-097 vizinho] binder aninhado em atomo opaco sin(x): recusa-nomeada");
  // NEGATIVOS ja pinados seguem recusando (guarda nova nao pode engolir as recusas existentes).
  EXPECT_REJECT(characteristic_polynomial(Matrix::from_rows({{symbol("a"), symbol("b")}}), X()),
                "[SHC-097 negativo] matriz nao-quadrada segue reject");
  EXPECT_REJECT(characteristic_polynomial(
                    Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}}),
                    number(2)),
                "[SHC-097 negativo] variavel nao-Symbol segue reject");
}

void test_shc097_vizinhos_verdes_e_invariante() {
  // VIZINHO SEM colisao continua funcionando (goldens atuais intactos): var t livre sobre {a,b}
  // com esperado INDEPENDENTE (sympy: a*b - a*t - b*t + t**2, trace/det classico).
  const Expression a = symbol("a");
  const Expression b = symbol("b");
  const Expression t = symbol("t");
  const Expression poly = characteristic_polynomial(
      Matrix::from_rows({{a, number(1)}, {number(0), b}}), t);
  const Expression target =
      make_add({make_pow(t, number(2)), make_mul({number(-1), t, make_add({a, b})}),
                make_mul({a, b})});
  check(!poly.is_null() && equivalent(expand(poly), expand(target)),
        "[SHC-097 vizinho] sem colisao (a,b;t): charpoly = t^2-(a+b)t+ab EXATO (golden vivo)");
  // negctl interno (discriminacao): alvo CORROMPIDO (+t(a+b) no lugar de -t(a+b)) DIVERGE.
  check(!equivalent(expand(poly),
                    expand(make_add({make_pow(t, number(2)),
                                     make_mul({t, make_add({a, b})}), make_mul({a, b})}))),
        "[SHC-097 negctl] controle corrompido DIVERGE — verificador discrimina");
  // INVARIANTE raizes(charpoly)==autovalores nos casos validos (DEC-51): substituir cada
  // autovalor de eigensystem([[a,1],[0,b]]) em charpoly ZERA exato (esperado via sympy abaixo).
  const EigenResult eigen = eigensystem(Matrix::from_rows({{a, number(1)}, {number(0), b}}));
  check(eigen.failure == FailureKind::None && eigen.pairs.size() == 2,
        "[SHC-097 invariante] eigensystem triangular simbolico publica 2 pares");
  for (const auto& pair : eigen.pairs)
    check(equivalent(simplify(substitute(poly, t, pair.value)), number(0)),
          "[SHC-097 invariante] raiz(charpoly) substituida ZERA (raizes==autovalores)");
}

void test_autovalores_irracionais() {
  const EigenResult eigen = eigensystem(sample_2x2());
  check(eigen.pairs.size() == 2 && eigen.failure == FailureKind::None,
        "[[1,2],[3,4]] fecha pelo machinery de raizes do solver");
  const Expression half_sqrt = make_mul({rational(1, 2), sqrt(number(33))});
  const Expression lambda_plus = rational(5, 2) + half_sqrt;
  const Expression lambda_minus = rational(5, 2) - half_sqrt;
  check(expr_equal(eigen.pairs[0].value, lambda_minus) &&
            expr_equal(eigen.pairs[1].value, lambda_plus),
        "GOLDEN: lambda = (5 -+ sqrt(33))/2 exatos (trace 5, det -2)");
  check(eigen.pairs[0].algebraic_multiplicity == 1 && eigen.pairs[1].algebraic_multiplicity == 1,
        "raizes distintas: multiplicidade algébrica 1 cada");
  check(eigen.pairs[0].eigenspace_basis.size() == 1 &&
            expr_equal(eigen.pairs[0].eigenspace_basis[0][0], number(2)),
        "base geometrica (2, lambda-1) por construcao algebrica");
}

void test_autovalores_racionais_e_gap() {
  const EigenResult diagonal = eigensystem(
      Matrix::from_rows({{number(2), number(0)}, {number(0), number(5)}}));
  check(diagonal.pairs.size() == 2 &&
            expr_equal(diagonal.pairs[0].value, number(2)) &&
            expr_equal(diagonal.pairs[1].value, number(5)),
        "diag(2,5): autovalores racionais EXATOS em ordem crescente");
  check(expr_equal(diagonal.pairs[0].eigenspace_basis[0][0], number(1)) &&
            expr_equal(diagonal.pairs[0].eigenspace_basis[0][1], number(0)),
        "autovetor de 2 e (1,0)");
  const EigenResult jordan = eigensystem(
      Matrix::from_rows({{number(1), number(1)}, {number(0), number(1)}}));
  check(jordan.pairs.size() == 1 && jordan.pairs[0].algebraic_multiplicity == 2 &&
            jordan.pairs[0].eigenspace_basis.size() == 1,
        "bloco de Jordan: multiplicidade 2, espaco proprio REAL de dimensao 1");
  // SLD-01: ANTES este check pinava AUSÊNCIA honesta ("grau >= 3: gap NotSupported") para
  // identity(3); o caminho charpoly+deflação agora fecha o caso com prova: lambda=1 com
  // multiplicidade algébrica 3 e espaço próprio DIM 3 (identidade => nucleos de A-I = R^3).
  const EigenResult cubic = eigensystem(Matrix::identity(3));
  check(cubic.pairs.size() == 1 && cubic.failure == FailureKind::None &&
            expr_equal(cubic.pairs[0].value, number(1)) &&
            cubic.pairs[0].algebraic_multiplicity == 3 &&
            cubic.pairs[0].eigenspace_basis.size() == 3,
        "SLD-01 GOLDEN (pin atualizado): identity(3) -> lambda=1 mult 3 com base completa do espaco proprio");
}

// --- [SHC-210] pure-power characteristic polynomials (t-r)^n, n >= 4 --------------------------
// The tried-set deflation stalled on cubic residuals whose remaining roots are copies of one
// already-probed value; the multiplicity-completing retry (src/linalg/eigen.cpp deflate_rationals)
// closes the wall via read-only reuse of the solver-side probe. Expected values re-measured pre-pin
// against the pristine library and independently verified by the auditor's WALL-arith check
// (sympy roots {2:4}, {3:5}; evidence tmp/briefs/reports/shc_cycle_042_linalg_internals_map.md §3).
// Publication invariants preserved: total multiplicity == degree; per-root kernel proofs guard.
void test_shc210_pure_power_walls_close() {
  group("shc210_pure_power_walls");
  const EigenResult id4 = eigensystem(Matrix::identity(4));
  check(id4.pairs.size() == 1 && id4.failure == FailureKind::None &&
            expr_equal(id4.pairs[0].value, number(1)) &&
            id4.pairs[0].algebraic_multiplicity == 4 && id4.pairs[0].eigenspace_basis.size() == 4,
        "[SHC-210][CONTRACT] identity(4): charpoly (t-1)^4 publishes lambda=1 mult 4 with the full "
        "eigenspace R^4 (total multiplicity == degree)");
  const EigenResult id5 = eigensystem(Matrix::identity(5));
  check(id5.pairs.size() == 1 && expr_equal(id5.pairs[0].value, number(1)) &&
            id5.pairs[0].algebraic_multiplicity == 5 && id5.pairs[0].eigenspace_basis.size() == 5,
        "[SHC-210][CONTRACT] identity(5): (t-1)^5 publishes mult 5 with basis 5");
  const EigenResult d24 = eigensystem(
      Matrix::diagonal({number(2), number(2), number(2), number(2)}));
  check(d24.pairs.size() == 1 && expr_equal(d24.pairs[0].value, number(2)) &&
            d24.pairs[0].algebraic_multiplicity == 4 && d24.pairs[0].eigenspace_basis.size() == 4,
        "[SHC-210][CONTRACT] diag(2,2,2,2): (t-2)^4 publishes lambda=2 mult 4 (auditor sympy {2:4})");
  const EigenResult jordan4 = eigensystem(Matrix::from_rows({
      {number(2), number(1), number(0), number(0)},
      {number(0), number(2), number(1), number(0)},
      {number(0), number(0), number(2), number(1)},
      {number(0), number(0), number(0), number(2)}}));
  check(jordan4.pairs.size() == 1 && expr_equal(jordan4.pairs[0].value, number(2)) &&
            jordan4.pairs[0].algebraic_multiplicity == 4 &&
            jordan4.pairs[0].eigenspace_basis.size() == 1,
        "[SHC-210][CONTRACT] Jordan block J4(2): algebraic mult 4 with the REAL geometric space of "
        "dimension 1 (no zero-padded basis fabrication — header contract honored)");
}

// Controls that MUST stay byte-identical across the fix (measured identical pre/post: the wall was
// specific to n>=4 pure powers; these paths took other branches and were untouched).
void test_shc210_controls_stay_identical() {
  group("shc210_controls_identical");
  const EigenResult c1 = eigensystem(Matrix::diagonal({number(1), number(1), number(2)}));
  const EigenResult c2 = eigensystem(Matrix::diagonal({number(2), number(2), number(2)}));
  const EigenResult c3 = eigensystem(
      Matrix::diagonal({number(1), number(1), number(1), number(2)}));
  const EigenResult c4 = eigensystem(
      Matrix::diagonal({number(2), number(2), number(2), number(3)}));
  check(c1.pairs.size() == 2 && c1.pairs[0].algebraic_multiplicity == 2 &&
            c1.pairs[1].algebraic_multiplicity == 1 && c2.pairs.size() == 1 &&
            c2.pairs[0].algebraic_multiplicity == 3 && c3.pairs.size() == 2 &&
            c3.pairs[0].algebraic_multiplicity == 3 && c3.pairs[1].algebraic_multiplicity == 1 &&
            c4.pairs.size() == 2 && c4.pairs[0].algebraic_multiplicity == 3 &&
            c4.pairs[1].algebraic_multiplicity == 1,
        "[SHC-210][CHARACTERIZATION] success controls diag(1,1,2)/diag(2,2,2)/diag(1,1,1,2)/"
        "diag(2,2,2,3) keep their published spectra unchanged by the fix");
  const EigenResult nilpotent = eigensystem(Matrix::from_rows({
      {number(0), number(1), number(0)},
      {number(0), number(0), number(1)},
      {number(0), number(0), number(0)}}));
  check(nilpotent.pairs.size() == 1 && nilpotent.pairs[0].algebraic_multiplicity == 3 &&
            nilpotent.pairs[0].eigenspace_basis.size() == 1,
        "[SHC-210][CHARACTERIZATION] nilpotent t^3 control stays published (mult 3, dim-1 space)");
}

void test_lp_optimal_infeasible_unbounded() {
  LinearProgram program;
  program.cost = Vector{number(1), number(1)};
  program.constraints = Matrix::from_rows({{number(1), number(1)}, {number(1), number(0)}});
  program.rhs = Vector{number(2), number(5)};
  program.senses = {ConstraintSense::AtLeast, ConstraintSense::AtMost};
  const LpResult optimal = linear_programming(program);
  check(optimal.status == LpStatus::Optimal && expr_equal(optimal.objective, number(2)),
        "min x+y s.a. x+y>=2, x<=5: otimo EXATO 2 (simplex racional)");
  const Rational x = optimal.solution[0].rational_value();
  const Rational y = optimal.solution[1].rational_value();
  const Rational sum(x.numerator() * y.denominator() + y.numerator() * x.denominator(),
                     x.denominator() * y.denominator());
  check(x >= Rational{0} && y >= Rational{0} && sum == Rational{2} && x <= Rational{5},
        "vértice viável, nao-negativo e saturando x+y=2 (aritmetica canonica)");
  LinearProgram infeasible;
  infeasible.cost = Vector{number(1)};
  infeasible.constraints = Matrix::from_rows({{number(1)}, {number(1)}});
  infeasible.rhs = Vector{number(2), number(1)};
  infeasible.senses = {ConstraintSense::AtLeast, ConstraintSense::AtMost};
  check(linear_programming(infeasible).status == LpStatus::Infeasible,
        "x>=2 e x<=1 ao mesmo tempo: INFEASIVEL provado pela fase 1");
  LinearProgram unbounded;
  unbounded.cost = Vector{number(-1)};
  unbounded.constraints = Matrix::from_rows({{number(1)}});
  unbounded.rhs = Vector{number(1)};
  unbounded.senses = {ConstraintSense::AtLeast};
  check(linear_programming(unbounded).status == LpStatus::Unbounded,
        "min -x s.a. x>=1: UNBOUNDED detectado pela coluna melhorante");
  check(std::string(lp_status_name(LpStatus::Unbounded)) == "unbounded",
        "status de LP diagnosticável");
}

// --- MAT-01: variáveis limitadas (substituição padrão de bounded variable) ---------------

Rational lp_value(const LpResult& result, std::size_t index) {
  return result.solution[index].rational_value();
}

void test_lp_mat01_lower_bound_negativo() {
  // GOLDEN A1: min x + y s.a. x + 2y >= 3, x >= -5 (bound explícito), y >= 0 (default nn).
  // CÁLCULO À MÃO: na reta ativa x = 3 - 2y o custo vale 3 - y; minimizar => maximizar y,
  // limitado por x >= -5 => 3 - 2y >= -5 => y <= 4 => ótimo (x,y) = (-5, 4), custo 3 - 4 = -1.
  LinearProgram program;
  program.cost = Vector{number(1), number(1)};
  program.constraints = Matrix::from_rows({{number(1), number(2)}});
  program.rhs = Vector{number(3)};
  program.senses = {ConstraintSense::AtLeast};
  program.bounds = {VariableBounds{1, number(-5), Expression()}};
  const LpResult res = linear_programming(program);
  check(res.status == LpStatus::Optimal && expr_equal(res.objective, number(-1)),
        "MAT-01 GOLDEN A1: min x+y s.a. x+2y>=3, x>=-5 -> ótimo EXATO -1");
  check(lp_value(res, 0) == Rational{-5} && lp_value(res, 1) == Rational{4},
        "A1: ponto publicado (-5, 4) exato em Racional");
  const Rational probe = canon_rat_add(lp_value(res, 0), lp_value(res, 1));
  check(probe == res.objective.rational_value(),
        "A1 verificação independente: custo avaliado no ponto == objetivo publicado");
  check(canon_rat_add(lp_value(res, 0), canon_rat_mul(Rational{2}, lp_value(res, 1))) >=
            Rational{3} &&
            lp_value(res, 0) >= Rational{-5} && lp_value(res, 1) >= Rational{0},
        "A1: ponto viável, com x+2y=3 e x=-5 saturados (aritmetica canônica)");
}

void test_lp_mat01_ub_ativo_dupla_restricao() {
  // GOLDEN A2 (adversarial: DUPLA RESTRIÇÃO ATIVA): min x + y s.a. x + y >= 4 com x <= 3.
  // CÁLCULO À MÃO: o custo empurra x+y até 4; a ub trava x <= 3 => ótimo (3,1), custo 4,
  // com DUAS ativas: x+y=4 E x=3 (vértice definido por duas retas simultaneamente).
  LinearProgram program;
  program.cost = Vector{number(1), number(1)};
  program.constraints = Matrix::from_rows({{number(1), number(1)}});
  program.rhs = Vector{number(4)};
  program.senses = {ConstraintSense::AtLeast};
  program.bounds = {VariableBounds{1, Expression(), number(3)}};
  const LpResult res = linear_programming(program);
  check(res.status == LpStatus::Optimal && expr_equal(res.objective, number(4)),
        "MAT-01 GOLDEN A2: ub ativa na ótima -> custo EXATO 4 em (3,1)");
  check(lp_value(res, 0) == Rational{3} && lp_value(res, 1) == Rational{1},
        "A2: ponto (3,1) exato — dupla restrição ativa x+y=4 e x=3");
  check(canon_rat_add(lp_value(res, 0), lp_value(res, 1)) == Rational{4} &&
            lp_value(res, 0) <= Rational{3},
        "A2 verificação independente: ambas as restrições satisfeitas com igualdade na soma");
}

void test_lp_mat01_degenerado_e_fixada_inviavel() {
  // GOLDEN B2 (adversarial: vértice DEGENERADO): max-x-y equiv. a min -x-y s.a. x+y<=4,
  // x<=2 e y<=2 (ubs via bounds). CÁLCULO À MÃO: maximizar x+y com soma<=4 e cada<=2 força
  // x=y=2 (único ótimo, custo -4); TRÊS desigualdades ativas em dimensão 2 => vértice
  // degenerado (teste da razão com empate resolvido por Bland, terminância garantida).
  LinearProgram program;
  program.cost = Vector{number(-1), number(-1)};
  program.constraints = Matrix::from_rows({{number(1), number(1)}});
  program.rhs = Vector{number(4)};
  program.senses = {ConstraintSense::AtMost};
  program.bounds = {VariableBounds{1, Expression(), number(2)},
                    VariableBounds{2, Expression(), number(2)}};
  const LpResult res = linear_programming(program);
  check(res.status == LpStatus::Optimal && expr_equal(res.objective, number(-4)),
        "MAT-01 GOLDEN B2: problema degenerado fecha em -4");
  check(lp_value(res, 0) == Rational{2} && lp_value(res, 1) == Rational{2},
        "B2: único ótimo (2,2) — três restrições ativas num vértice 2D");
  // PROVA B1: variável FIXADA x == 5 (lb==ub) contra a restrição x <= 3.
  // CÁLCULO À MÃO: a única atribuição possível é x=5, que viola 5<=3 — INFEASÍVEL PROVADO
  // pelo residual positivo das artificiais da fase 1 (resposta sonora, não ausência).
  LinearProgram conflitante;
  conflitante.cost = Vector{number(1)};
  conflitante.constraints = Matrix::from_rows({{number(1)}});
  conflitante.rhs = Vector{number(3)};
  conflitante.senses = {ConstraintSense::AtMost};
  conflitante.bounds = {VariableBounds{1, number(5), number(5)}};
  check(linear_programming(conflitante).status == LpStatus::Infeasible,
        "MAT-01 PROVA B1: variável fixa x=5 vs x<=3 -> INFEASÍVEL provado pela fase 1");
}

void test_lp_mat01_variaveis_livres_split() {
  // GOLDEN C1: assume_nonnegative=false; min -x s.a. x <= 5 — sem lb default, x LIVRO vira
  // par p - q (split). CÁLCULO À MÃO: max x sob x<=5 => x*=5, custo -5.
  LinearProgram program;
  program.cost = Vector{number(-1)};
  program.constraints = Matrix::from_rows({{number(1)}});
  program.rhs = Vector{number(5)};
  program.senses = {ConstraintSense::AtMost};
  program.assume_nonnegative = false;
  const LpResult res = linear_programming(program);
  check(res.status == LpStatus::Optimal && expr_equal(res.objective, number(-5)) &&
            lp_value(res, 0) == Rational{5},
        "MAT-01 GOLDEN C1: variável LIVRE (split p-q) min -x s.a. x<=5 -> x=5, custo -5");
}

void test_lp_mat01_ray_do_split_e_mix() {
  // Ausência/PROVA C2: min x sobre x LIVRE sem restrição — direcao de descida explícita
  // (aumenta q => x cai sem limite): UNBOUNDED certificado pela coluna melhorante do split.
  LinearProgram livre;
  livre.cost = Vector{number(1)};
  livre.assume_nonnegative = false;
  check(linear_programming(livre).status == LpStatus::Unbounded,
        "MAT-01 PROVA C2: min x em R sem restrição -> UNBOUNDED provado pelo ray do split");
  // GOLDEN C3 (shift + split + ub combinados): x em [-5, 2], y LIVRO; min -x - y s.a. y - x <= 0.
  // CÁLCULO À MÃO: y <= x <= 2; maximizar x+y dá x*=2 e y*=x*=2; custo -(2+2) = -4.
  LinearProgram mix;
  mix.cost = Vector{number(-1), number(-1)};
  mix.constraints = Matrix::from_rows({{number(-1), number(1)}});
  mix.rhs = Vector{number(0)};
  mix.senses = {ConstraintSense::AtMost};
  mix.bounds = {VariableBounds{1, number(-5), number(2)}};
  mix.assume_nonnegative = false;
  const LpResult misto = linear_programming(mix);
  check(misto.status == LpStatus::Optimal && expr_equal(misto.objective, number(-4)) &&
            lp_value(misto, 0) == Rational{2} && lp_value(misto, 1) == Rational{2},
        "MAT-01 GOLDEN C3: shift([-5,2]) + livre-split fecham em (2,2), custo -4");
  check(lp_value(misto, 1) <= lp_value(misto, 0) && lp_value(misto, 0) <= Rational{2},
        "C3 verificação independente: y<=x<=2 satisfeitas com ambas saturadas");
}

void test_lp_mat01_ausencias_honestas() {
  // MAT-02 PERMANECE FORA: bound SIMBÓLICO e dado não racional seguem NotSupported (ausência
  // honesta — nunca valor plausível). Ver também cross_domain XD-integrate (pin intacto).
  LinearProgram simbolico;
  simbolico.cost = Vector{number(1)};
  simbolico.constraints = Matrix::from_rows({{number(1)}});
  simbolico.rhs = Vector{number(1)};
  simbolico.senses = {ConstraintSense::AtLeast};
  simbolico.bounds = {VariableBounds{1, symbol("a"), Expression()}};
  const LpResult com_simbolo = linear_programming(simbolico);
  check(com_simbolo.status == LpStatus::Unknown && com_simbolo.failure == FailureKind::NotSupported,
        "MAT-01/MAT-02: bound não racional -> ausência honesta (gap MAT-02)");
  LinearProgram dados;
  dados.cost = Vector{number(1)};
  dados.constraints = Matrix::from_rows({{symbol("b")}});
  dados.rhs = Vector{number(1)};
  dados.senses = {ConstraintSense::AtLeast};
  dados.bounds = {VariableBounds{1, number(0), Expression()}};
  check(linear_programming(dados).failure == FailureKind::NotSupported,
        "MAT-01/MAT-02: matriz com símbolo + bounds válidos -> ainda NotSupported");
}

void test_lp_mat01_limites_malformados_rejeitam() {
  // Malformado (política D8/D17): índice fora do alcance e limites contraditórios LANÇAM.
  // Visão MESCLADA também pega contradição ENTRE entries (x>=2 num, x<=1 noutro): lb>ub final.
  LinearProgram fora;
  fora.cost = Vector{number(1), number(1)};
  fora.bounds = {VariableBounds{3, number(0), Expression()}};
  EXPECT_REJECT(linear_programming(fora), "MAT-01: índice de bound fora do alcance REJEITA");
  LinearProgram invertido;
  invertido.cost = Vector{number(1)};
  invertido.bounds = {VariableBounds{1, number(2), number(1)}};
  EXPECT_REJECT(linear_programming(invertido), "MAT-01: lb>ub num mesmo entry REJEITA");
  LinearProgram cruzado;
  cruzado.cost = Vector{number(1)};
  cruzado.bounds = {VariableBounds{1, number(2), Expression()},
                    VariableBounds{1, Expression(), number(1)}};
  EXPECT_REJECT(linear_programming(cruzado),
                "MAT-01: x>=2 num entry e x<=1 noutro REJEITA (visão mesclada contradictória)");
}

void test_lp_mat01_limites_sem_restricoes() {
  // DETERMINISMO D6: entries duplicados para a mesma variável — ÚLTIMO VENCE (documentado).
  // CÁLCULO À MÃO: min x s.a. x >= 2 (sobrevivente do merge) => ótimo 2 no ponto x=2;
  // sem linhas de restrição o domino é todo o cone deslocado — origem expandida é a ótima.
  LinearProgram sobrescrito;
  sobrescrito.cost = Vector{number(1)};
  sobrescrito.bounds = {VariableBounds{1, number(0), Expression()},
                        VariableBounds{1, number(2), Expression()}};
  const LpResult res = linear_programming(sobrescrito);
  check(res.status == LpStatus::Optimal && expr_equal(res.objective, number(2)) &&
            lp_value(res, 0) == Rational{2},
        "MAT-01 D6: bounds duplicados determinísticos (último vence): x>=2 -> ótimo 2");
}

void test_solver_linear_e_quadraticas() {
  const SolutionSet linear = solve({cond_equal(number(2) * X() + number(6), number(0))}, {X()});
  check(linear.size() == 1 && linear.status == SolveStatus::Complete,
        "GOLDEN algebra_old: 2x+6=0 fecha com uma solucao");
  check(root_satisfies(number(2) * X() + number(6), X(), linear.solutions[0][0].to),
        "raiz verificada por substituicao + expand EXATO");
  const SolutionSet shifted = solve({cond_equal(X() - number(5), number(0))}, {X()});
  check(expr_equal(shifted.solutions[0][0].to, number(5)), "x-5=0 -> x=5 exato");
  const SolutionSet quadratic = solve({cond_equal(poly_x2_minus_1(), number(0))}, {X()});
  check(quadratic.size() == 2, "GOLDEN missão: x^2-1=0 tem duas soluções");
  check(expr_equal(quadratic.solutions[0][0].to, number(-1)) &&
            expr_equal(quadratic.solutions[1][0].to, number(1)),
        "ordem deterministica ascendente: {-1, 1}");
  check(root_satisfies(poly_x2_minus_1(), X(), quadratic.solutions[0][0].to) &&
            root_satisfies(poly_x2_minus_1(), X(), quadratic.solutions[1][0].to),
        "cada solução SATISFAZ a equação (substitute+expand estrutural)");
}

void test_solver_goldens_algebra_old() {
  struct GoldenCase { const char* source; Expression polynomial; std::vector<long long> roots; };
  const std::vector<GoldenCase> cases{
      {"expression_solve_tests: 3x-9", number(3) * X() - number(9), {3}},
      {"expression_solve_tests: -4x+12", N(-4) * X() + number(12), {3}},
      {"expression_solve_tests: x^2-5x+6", X() * X() - number(5) * X() + number(6), {2, 3}},
      {"expression_solve_tests: x^2+2x+1 (dupla)", X() * X() + number(2) * X() + number(1), {-1}},
      {"expression_solve_tests: x^3-6x^2+11x-6",
       X() * X() * X() - number(6) * X() * X() + number(11) * X() - number(6), {1, 2, 3}},
      {"expression_solve_tests: x^3+x^2-4x-4",
       X() * X() * X() + X() * X() - number(4) * X() - number(4), {-2, -1, 2}},
  };
  for (const GoldenCase& golden : cases) {
    const SolutionSet solved = solve({cond_equal(golden.polynomial, number(0))}, {X()});
    bool matches = solved.size() == golden.roots.size();
    for (std::size_t index = 0; matches && index < golden.roots.size(); ++index)
      matches = expr_equal(solved.solutions[index][0].to, number(golden.roots[index]));
    check(matches && solved.proven_empty() == false, std::string("GOLDEN portado: ") + golden.source);
  }
}

void test_solver_raizes_simbolicas_e_complexas() {
  const SolutionSet irrational = solve({cond_equal(X() * X() - number(2), number(0))}, {X()});
  check(irrational.size() == 2, "x^2-2: duas raizes (disc 8 nao eh quadrado perfeito)");
  // ALG-03 resolvido: normalizacao radical canonica — disc 8 com coeff 1/2 dobra para
  // sqrt(2) dentro de signed_sqrt (√8 → 2√2 acontece na construcao da arvore).
  const Expression expected = sqrt(number(2));
  check(expr_equal(irrational.solutions[1][0].to, expected),
        "raiz radical exata: sqrt(2) como forma canonica (ALG-03; antes pinava (1/2)*sqrt(8))");
  const SolutionSet complex_roots = solve({cond_equal(X() * X() + number(1), number(0))}, {X()});
  check(complex_roots.size() == 2, "x^2+1: par complexo completo no dominio Complex");
  check(is_complex_number(complex_roots.solutions[0][0].to) &&
            expr_equal(complex_real_part(complex_roots.solutions[0][0].to), number(0)),
        "raizes ±i com slot im = coeficiente REAL (gr-X01 cross-domain)");
  SolveOptions real_options;
  real_options.domain = SolveDomain::Real;
  const SolutionSet real_only = solve({cond_equal(X() * X() + number(1), number(0))}, {X()},
                                      Assumptions{}, real_options);
  check(real_only.proven_empty(), "domínio Real: análise FECHADA sem raízes reais");
}

void test_solver_graus_superiores_e_gaps() {
  // Fila §2 item #8 (frente-C): irredutiveis fecham em root_of(p,k) sob a política padrão
  // RootObjects — enumeração formal COMPLETA, não mais ausência NotSupported.
  const SolutionSet quintic = solve({cond_equal(pow(X(), 5) - number(1), number(0))}, {X()});
  bool all_root_objects = quintic.size() == 5 && quintic.status == SolveStatus::Complete;
  for (const std::vector<Replacement>& bindings : quintic.solutions)
    all_root_objects = all_root_objects && !bindings.empty() &&
                       bindings.front().to.type() == NodeType::RootOf;
  check(all_root_objects,
        "x^5-1: raiz racional ABSORVIDA pela enumeração formal root_of(p,0..4) completa");
  const SolutionSet cubic_gap = solve({cond_equal(pow(X(), 3) - X() - number(1), number(0))}, {X()});
  bool cubic_roots = cubic_gap.size() == 3 && cubic_gap.status == SolveStatus::Complete;
  for (const std::vector<Replacement>& bindings : cubic_gap.solutions)
    cubic_roots = cubic_roots && !bindings.empty() &&
                  bindings.front().to.type() == NodeType::RootOf;
  check(cubic_roots,
        "x^3-x-1 sem raizes racionais: 3 RootOf coerentes sob RootObjects (Cardano nos radicais fica em solver_solve_test)");
  const SolutionSet intersection = solve(
      {cond_equal(poly_x2_minus_1(), number(0)), cond_equal(X() - number(1), number(0))}, {X()});
  check(intersection.size() == 1 && expr_equal(intersection.solutions[0][0].to, number(1)),
        "interseção x^2-1=0 e x-1=0 fecha exatamente em {1}");
}

void test_solver_sistemas_lineares_multipllos() {
  // GOLDEN algebra_old solve_system: x+y+z-6, x-y-1, y-z-1 -> (3,2,1).
  const SolutionSet system = solve(
      {cond_equal(X() + Y() + sym_z() - number(6), number(0)),
       cond_equal(X() - Y() - number(1), number(0)),
       cond_equal(Y() - sym_z() - number(1), number(0))},
      {X(), Y(), sym_z()});
  check(system.size() == 1 && system.status == SolveStatus::Complete,
        "sistema 3x3 unico vira UMA ligacao multipla");
  check(expr_equal(system.solutions[0][0].to, number(3)) &&
            expr_equal(system.solutions[0][1].to, number(2)),
        "(x,y) = (3,2) EXATO via Gauss do solver");
  const SolutionSet inconsistent = solve(
      {cond_equal(X() + Y() - number(1), number(0)), cond_equal(X() + Y() - number(3), number(0))},
      {X(), Y()});
  check(inconsistent.proven_empty(), "0 = 2 emergente: proven_empty legitimo, nao silencio");
  const SolutionSet parametric = solve({cond_equal(symbol("a") * X() + symbol("b"), number(0))}, {X()});
  // [F1 sub-lote, missao_solver_engine] PIN ATUALIZADO (era: NotSupported "gap vs algebra_old"):
  // o grau-1 paramétrico agora fecha — a·x+b=0 ⇒ x→−b/a sob Nonzero(a) publicada (DEC-09=A;
  // precedentes SOLV-002/4cc3b5c; catálogo prep F1 §3).
  check(parametric.failure == FailureKind::None && parametric.status == SolveStatus::Complete &&
            parametric.size() == 1 && parametric.conditions.has_nonzero(symbol("a")),
        "coeficientes parametricos: linear grau-1 fecha Completa com raiz −b/a + Nonzero(a)");
  const SolutionSet invalid = solve({X() * X()}, {X()});
  check(invalid.failure == FailureKind::InvalidArgument,
        "equacao sem forma cond_equal e entrada invalida estruturada");
}

void test_projecoes_solve_values_instance_reduce() {
  const std::vector<std::vector<Expression>> values =
      solve_values({cond_equal(poly_x2_minus_1(), number(0))}, {X()});
  check(values.size() == 2 && expr_equal(values[0][0], number(-1)),
        "solve_values projeta {-1, 1} na forma vetorial");
  const auto witness = find_instance({cond_equal(poly_x2_minus_1(), number(0))}, {X()});
  check(witness.has_value() && root_satisfies(poly_x2_minus_1(), X(), witness->front().to),
        "find_instance devolve TESTEMUNHA que satisfaz a equação");
  const ReductionResult reduced = reduce_equations({cond_equal(poly_x2_minus_1(), number(0))}, {X()});
  check(reduced.resolved() && reduced.statement.type() == NodeType::Fn &&
            reduced.statement.fn_kind() == FnKind::EvOr,
        "reduce_equations devolve disjuncao completa das soluções");
}

// ============ Cenários dourados da missão de inter-módulos (achados F*) ============

// F8 item 1: entrada SIMBÓLICA quadrada fecha CONDICIONALMENTE desde SLD-05 (antes: ausência);
// a unicidade incondicional segue PROIBIDA enquanto houver condition publicada.
void test_gr_f8_unicidade_so_com_calculo() {
  const Matrix symbolic = Matrix::from_rows({{X(), number(1)}, {number(2), Y()}});
  const LinearSolution solved = linear_solve(symbolic, Vector{number(1), number(1)});
  check(solved.failure == FailureKind::None && solved.consistency == Consistency::Consistent &&
            solved.rank == 2 && solved.particular.size() == 2,
        "gr-F8/SLD-05: entrada simbólica agora fecha condicionalmente (det=X·Y−2 ≠ 0)");
  check(!solved.conditions.is_null() && !solved.unique(),
        "gr-F8: sob CONDITION publicada não se alega unicidade incondicional (unique()==false)");
  const LinearSolution inconsistent = linear_solve(
      Matrix::from_rows({{number(1), number(1)}, {number(1), number(1)}}),
      Vector{number(1), number(2)});
  check(inconsistent.consistency == Consistency::Inconsistent && !inconsistent.unique(),
        "gr-F8: inconsistente fecha o problema mas NÃO tem solução única");
  const LinearSolution proved =
      linear_solve(Matrix::identity(3), Vector{number(1), number(2), number(3)});
  check(proved.unique() && proved.rank == 3 && proved.particular.size() == 3 &&
            proved.null_space.empty(),
        "gr-F8: resolvido com núcleo vazio alega unicidade COM cálculo preenchido");
}

// F8 item 3: pipeline Solve→Replacement→substitute vivo nas DUAS pontas — a testemunha do
// solver zera a equação original via substitute PÚBLICO + expand (sem motor privado).
void test_gr_f8_solucao_zera_equacao_via_substitute() {
  const Expression polynomial = X() * X() - number(1);
  const auto witness = find_instance({cond_equal(polynomial, number(0))}, {X()});
  check(witness.has_value() && witness->size() == 1,
        "gr-F8: testemunha x²−1=0 existe como Replacement");
  bool zeros_every_solution = witness.has_value();
  if (witness.has_value())
    for (const Replacement& replacement : *witness)
      zeros_every_solution =
          zeros_every_solution &&
          expr_equal(expand(substitute(polynomial, replacement.from, replacement.to)), number(0));
  check(zeros_every_solution,
        "gr-F8: substitute público aplica a solução e a equação fecha em 0 EXATO");
}

// [BUG-07] Helpers privados por grupo de cenário (corpo ≤30; mesmos asserts/cenários).
void check_bug07_forma_ambigua_recusada() {
  // {{1},{−1}} nu tem a MESMA forma de uma matriz 2×1 (coleção de soluções de solver): agora
  // vira ausência em try_matrix e recusa NOMEADA em try_matrix_report — nenhuma interpretação
  // silenciosa sob hipótese não declarada.
  const Expression solution_like = list({list({number(1)}), list({number(-1)})});
  check(!try_matrix(solution_like).has_value(),
        "BUG-07: {{1},{-1}} sem tag NÃO é mais relido como matriz 2×1");
  const MatrixReadReport ambiguous = try_matrix_report(solution_like);
  check(ambiguous.failed() && ambiguous.failure == FailureKind::InvalidArgument &&
            std::string_view(ambiguous.reason) == "list_without_matrix_origin_tag" &&
            !ambiguous.matrix.has_value(),
        "BUG-07: forma ambígua recusada com motivo NOMEADO (sem escolha silenciosa)");
  check(!try_matrix(list({number(1), number(2)})).has_value(),
        "vetor plano continua recusado (ausência estruturada)");
}

void check_bug07_canal_nomeado_adversarial() {
  // Negativos adversariais do canal nomeado: payload malformado e não-List.
  const MatrixReadReport malformed = try_matrix_report(
      custom_function(Identifier("Matrix"), {number(2), number(1), list({})}));
  check(malformed.failed() && std::string_view(malformed.reason) == "matrix_tag_payload_malformed",
        "BUG-07: nó Matrix com dimensões incoerentes vs payload → recusa nomeada");
  const MatrixReadReport not_list = try_matrix_report(X());
  check(not_list.failed() && std::string_view(not_list.reason) == "expression_not_a_list",
        "BUG-07: escalar → recusa nomeada expression_not_a_list");
  // Positivo: leitura legítima com sucesso explícito; esperados construídos À MÃO
  // (I₂: diagonal 1, fora da diagonal 0 — construction exata, sem copiar do engine).
  const MatrixReadReport good = try_matrix_report(to_expression(Matrix::identity(2)));
  check(!good.failed() && good.reason == nullptr && good.matrix.has_value() &&
            good.matrix->at(2, 2) == number(1) && good.matrix->at(2, 1) == number(0),
        "BUG-07: nó Matrix(2,2) legítimo publica a matriz lida (Identity conferida à mão)");
}

// F9: contratos da ponte Matrix↔Expression pós-[BUG-07] fixados — leitura só pela forma
// autodescritiva; a forma ambígua é RECUSADA com motivo nomeado, nunca relida calada.
void test_gr_f9_ponte_matrix_expression_fixado() {
  check_bug07_forma_ambigua_recusada();
  check_bug07_canal_nomeado_adversarial();
  // [BUG-07 sub-item 2] 0×0 legítimo sobrevive à ponte: forma preservada, NÃO ausência.
  const Expression zero_block = to_expression(Matrix{}.block(span(2, 1), all()));
  check(!zero_block.is_null() && is_custom_function(zero_block) &&
            zero_block.args().size() == 3 && zero_block.args()[0] == number(0) &&
            zero_block.args()[1] == number(0),
        "BUG-07: block(span(2,1),all()) bridgeia como Matrix(0,0,{}) — legítimo ≠ null");
  const auto back_zero = try_matrix(zero_block);
  check(back_zero.has_value() && back_zero->rows() == 0 && back_zero->cols() == 0,
        "BUG-07: 0×0 relido como 0×0 exato (dimensões preservadas pela tag)");
  const auto back_default = try_matrix(to_expression(Matrix{}));
  check(back_default.has_value() && back_default->empty(),
        "BUG-07: Matrix{} preserva a forma vazia pela ponte");
  // [stub-ok] imutabilidade sob composição da ponte.
  const Matrix original = Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}});
  const Matrix updated = original.with_entry(1, 1, number(99));
  check(original.at(1, 1) == number(1) && updated.at(1, 1) == number(99),
        "gr-F9: with_entry não muta o original (cadeia ponte pura)");
}

// ============ MAT-05 — autovalores paramétricos de grau 2 (dupla verificação) ============

// Canal (ii): avaliação numérica da árvore Rational/Symbol/Add/Mul/Pow sob atribuição racional.
// Ferramenta PRIVADA do teste: o core não tem avaliador float público (gap registrado).
double eval_double(const Expression& expression, const std::map<std::string, double>& values) {
  if (expression.type() == NodeType::Rational) {
    const Rational value = expression.rational_value();
    return static_cast<double>(value.numerator().to_long_long()) /
           static_cast<double>(value.denominator().to_long_long());
  }
  if (expression.type() == NodeType::Symbol) {
    const auto found = values.find(std::string(expression.symbol_identity().text()));
    return found == values.end() ? std::nan("") : found->second;
  }
  if (expression.type() == NodeType::Pow)
    return std::pow(eval_double(expression.args()[0], values),
                    eval_double(expression.args()[1], values));
  double accumulator = expression.type() == NodeType::Mul ? 1.0 : 0.0;
  for (const Expression& child : expression.args()) {
    const double part = eval_double(child, values);
    accumulator = expression.type() == NodeType::Mul ? accumulator * part : accumulator + part;
  }
  return accumulator;
}

// Dupla verificação por autovetor publicado:
//   (i)  residual A·v − λ·v ≡ 0 EXATO via expand quando o residual é polinomial (sem radical);
//   (ii) |A·v − λ·v| < 1e-10 em atribuição racional de parâmetros (decimal explícito).
// No canal (i) dos casos COM radical, a prova simbólica vive na biblioteca (redução modular
// s² = disc que gateia a publicação); aqui ela é auditada pelo failure==None + canal (ii).
void check_eigen_claim(const Matrix& matrix, const Expression& lambda, const Vector& vector,
                       const std::map<std::string, double>& values, bool expect_polynomial) {
  const Vector product = matvec(matrix, vector);
  for (std::size_t row = 0; row < vector.size(); ++row) {
    const Expression residual = product[row] - lambda * vector[row];
    if (expect_polynomial)
      check(expr_equal(expand(residual), number(0)),
            "MAT-05 (i): A·v − λ·v ≡ 0 EXATO por expand (residual polinomial)");
    check(std::fabs(eval_double(residual, values)) < tol_decimal,
          "MAT-05 (ii): A·v − λ·v ≈ 0 em atribuição racional (< 1e-10)");
  }
}

void test_autovalores_parametricos_diag() {
  const Matrix matrix = Matrix::from_rows({{symbol("a"), number(0)}, {number(0), symbol("b")}});
  const EigenResult result = eigensystem(matrix);
  check(result.pairs.size() == 2 && result.failure == FailureKind::None,
        "MAT-05 GOLDEN: diag(a,b) com parâmetros fecha com base publicada (antes: ausência)");
  check(expr_equal(result.pairs[0].value, symbol("a")) &&
            expr_equal(result.pairs[1].value, symbol("b")),
        "autovalores paramétricos a e b em ordem estrutural das linhas");
  check(expr_equal(result.pairs[0].eigenspace_basis[0][0], number(1)) &&
            expr_equal(result.pairs[0].eigenspace_basis[0][1], number(0)),
        "GOLDEN: autovetor de a é (1,0) exato");
  check(expr_equal(result.pairs[1].eigenspace_basis[0][0], number(0)) &&
            expr_equal(result.pairs[1].eigenspace_basis[0][1], number(1)),
        "GOLDEN: autovetor de b é (0,1) exato");
  const std::map<std::string, double> values{{"a", 3.0}, {"b", -7.0}};
  for (const Eigenpair& pair : result.pairs)
    check_eigen_claim(matrix, pair.value, pair.eigenspace_basis[0], values, true);
  const EigenResult repeated =
      eigensystem(Matrix::from_rows({{symbol("a"), number(0)}, {number(0), symbol("a")}}));
  check(repeated.pairs.size() == 1 && repeated.pairs[0].algebraic_multiplicity == 2 &&
            repeated.pairs[0].eigenspace_basis.size() == 2,
        "diag(a,a): raiz dupla com espaço próprio DIM 2 (plano inteiro, sem preenchimento)");
}

void test_autovalores_parametricos_triangulares() {
  const Matrix upper = Matrix::from_rows({{symbol("a"), number(3)}, {number(0), symbol("b")}});
  const EigenResult result = eigensystem(upper);
  check(result.pairs.size() == 2 && result.failure == FailureKind::None,
        "MAT-05 GOLDEN: triangular superior [[a,3],[0,b]] fecha (caso XD9 promovido a base)");
  check(result.pairs.size() == 2 &&
            expr_equal(result.pairs[0].value, symbol("a")) &&
            expr_equal(result.pairs[1].value, symbol("b")),
        "autovalores diagonais a e b (charpoly fatorada (t−a)(t−b))");
  check(result.pairs.size() == 2 &&
            expr_equal(result.pairs[1].eigenspace_basis[0][0], number(3)) &&
            expr_equal(result.pairs[1].eigenspace_basis[0][1], symbol("b") - symbol("a")),
        "autovetor de b é (3, b−a) por construção clássica");
  const std::map<std::string, double> values{{"a", 2.0}, {"b", 5.0}};
  if (result.pairs.size() == 2)
    for (const Eigenpair& pair : result.pairs)
      check_eigen_claim(upper, pair.value, pair.eigenspace_basis[0], values, true);
}

void test_autovalores_parametric_triangulares_inferior() {
  const Matrix lower = Matrix::from_rows({{symbol("a"), number(0)}, {symbol("c"), symbol("b")}});
  const EigenResult mirrored = eigensystem(lower);
  check(mirrored.pairs.size() == 2 && mirrored.failure == FailureKind::None &&
            expr_equal(mirrored.pairs[0].eigenspace_basis[0][0], symbol("a") - symbol("b")) &&
            expr_equal(mirrored.pairs[0].eigenspace_basis[0][1], symbol("c")),
        "triangular inferior espelha: autovetor de a é (a−b, c)");
  check(mirrored.pairs.size() == 2 &&
            expr_equal(mirrored.pairs[1].eigenspace_basis[0][0], number(0)) &&
            expr_equal(mirrored.pairs[1].eigenspace_basis[0][1], number(1)),
        "autovetor de b no inferior é (0,1)");
  const std::map<std::string, double> lower_values{{"a", 2.0}, {"b", 5.0}, {"c", -4.0}};
  if (mirrored.pairs.size() == 2)
    for (const Eigenpair& pair : mirrored.pairs)
      check_eigen_claim(lower, pair.value, pair.eigenspace_basis[0], lower_values, true);
  const EigenResult jordan_like =
      eigensystem(Matrix::from_rows({{symbol("a"), number(4)}, {number(0), symbol("a")}}));
  check(jordan_like.pairs.size() == 1 && jordan_like.pairs[0].algebraic_multiplicity == 2 &&
            jordan_like.pairs[0].eigenspace_basis.size() == 1 &&
            expr_equal(jordan_like.pairs[0].eigenspace_basis[0][0], number(1)),
        "bloco paramétrico [[a,4],[0,a]]: multiplicidade algébrica 2, espaço geométrico DIM 1");
}

void test_autovalores_parametricos_gerais() {
  const Matrix matrix =
      Matrix::from_rows({{symbol("a"), symbol("b")}, {symbol("c"), symbol("d")}});
  const EigenResult result = eigensystem(matrix);
  check(result.pairs.size() == 2 && result.failure == FailureKind::None,
        "MAT-05 GOLDEN: [[a,b],[c,d]] paramétrico completo fecha por Bhaskara PROVADO");
  check(result.pairs.size() == 2 &&
            result.pairs[0].algebraic_multiplicity == 1 &&
            result.pairs[1].algebraic_multiplicity == 1 &&
            result.pairs[0].eigenspace_basis.size() == 1 &&
            result.pairs[1].eigenspace_basis.size() == 1,
        "raízes formais distintas: multiplicity 1 cada, base unitária verificada");
  // CROSS-GOLDEN contra o pin racional [[1,2],[3,4]]: atribuir (a,b,c,d)=(1,2,3,4) deve reproduzir
  // (5−±√33)/2 — mesma verdade para o machinery racional e o paramétrico.
  const std::map<std::string, double> values{{"a", 1.0}, {"b", 2.0}, {"c", 3.0}, {"d", 4.0}};
  const double half_sqrt33 = std::sqrt(33.0) / 2.0;
  check(result.pairs.size() == 2 &&
            std::fabs(eval_double(result.pairs[0].value, values) - (2.5 - half_sqrt33)) < tol_decimal &&
            std::fabs(eval_double(result.pairs[1].value, values) - (2.5 + half_sqrt33)) < tol_decimal,
        "CROSS-GOLDEN: raízes paramétricas em (1,2,3,4) coincidem com (5−+√33)/2 pinned");
  if (result.pairs.size() != 2) return;
  for (const Eigenpair& pair : result.pairs)
    check_eigen_claim(matrix, pair.value, pair.eigenspace_basis[0], values, false);
}

void test_autovalores_parametric_slot_unico() {
  // Parâmetro em slot único com fechamento quadrático: [[1,t],[3,4]] -> disc = 9+12t.
  const Matrix slot = Matrix::from_rows({{number(1), symbol("t")}, {number(3), number(4)}});
  const EigenResult single = eigensystem(slot);
  check(single.pairs.size() == 2 && single.failure == FailureKind::None,
        "MAT-05: parâmetro t linearmente no det fecha ((5±√(9+12t))/2)");
  const std::map<std::string, double> slot_values{{"t", 1.0}};
  const double half_sqrt21 = std::sqrt(21.0) / 2.0;
  check(single.pairs.size() == 2 &&
            std::fabs(eval_double(single.pairs[0].value, slot_values) - (2.5 - half_sqrt21)) < tol_decimal &&
            std::fabs(eval_double(single.pairs[1].value, slot_values) - (2.5 + half_sqrt21)) < tol_decimal,
        "CROSS-GOLDEN: t=1 dá (5−+√21)/2 exatamente como a fórmula característica prevê");
  if (single.pairs.size() != 2) return;
  for (const Eigenpair& pair : single.pairs)
    check_eigen_claim(slot, pair.value, pair.eigenspace_basis[0], slot_values, false);
}

void test_autovalores_parametricos_gaps() {
  const EigenResult cubic = eigensystem(Matrix::from_rows(
      {{symbol("a"), number(1), number(0)},
       {number(0), symbol("b"), number(1)},
       {number(0), number(0), symbol("c")}}));
  check(cubic.pairs.empty() && cubic.failure == FailureKind::NotSupported,
        "grau 3 paramétrico: AUSÊNCIA honesta (Cardano/STURM fora do escopo MAT-05)");
  const EigenResult composite =
      eigensystem(Matrix::from_rows({{X() + Y(), number(1)}, {number(0), X()}}));
  check(composite.pairs.empty() && composite.failure == FailureKind::NotSupported,
        "entrada composta (não Symbol/Rational literal): fora do domínio paramétrico");
  const EigenResult approximated = eigensystem(
      Matrix::from_rows({{approximate(Numeric{0.5}), number(0)}, {number(0), number(2)}}));
  check(approximated.pairs.empty() && is_failure(approximated.failure),
        "valor aproximado: ausência estruturada (ilha numérica fora do caminho exato)");
}

// Registros MAT-05 agrupados para manter o corpo de main abaixo do teto de linhas.
void register_mat05_scenarios() {
  scenario("autovalores_parametricos_diag", test_autovalores_parametricos_diag);
  scenario("autovalores_parametricos_triangulares", test_autovalores_parametricos_triangulares);
  scenario("autovalores_parametric_tri_inferior", test_autovalores_parametric_triangulares_inferior);
  scenario("autovalores_parametricos_gerais", test_autovalores_parametricos_gerais);
  scenario("autovalores_parametric_slot_unico", test_autovalores_parametric_slot_unico);
  scenario("autovalores_parametricos_gaps", test_autovalores_parametricos_gaps);
}

// ============ MAT-03 — inversao paramétrica e canal ConditionallyInvertible (DEC-05 fase 2) ============

// Atribuição racional de parâmetros na matriz simbólica (substituição estrutural privada).
Matrix bind_params(const Matrix& matrix, const std::map<std::string, Expression>& values) {
  std::vector<Vector> rows;
  for (long long row = 1; row <= matrix.rows(); ++row) {
    Vector line;
    for (long long column = 1; column <= matrix.cols(); ++column) {
      Expression entry = matrix.at(row, column);
      for (const auto& binding : values)
        entry = subst_expr(entry, symbol(binding.first), binding.second);
      line.push_back(entry);
    }
    rows.push_back(std::move(line));
  }
  return Matrix::from_rows(rows);
}

// Verificação INDEPENDENTE: sob atribuição racional com det≠0, A·A⁻¹ = I EXATO em Racional
// (igualdade estrutural pós-normalização canônica; tolerância zero — sem float nesta fase).
// Dupla normalização: dobras internas (ex.: mul(2,3)→6 dentro de pow) só materializam na 2ª passada.
bool inversion_proven_at(const Matrix& matrix, const Matrix& candidate,
                         const std::map<std::string, Expression>& values) {
  const Matrix product = matmul(bind_params(matrix, values), bind_params(candidate, values));
  if (product.rows() != matrix.rows() || product.cols() != matrix.cols()) return false;
  for (long long row = 1; row <= product.rows(); ++row)
    for (long long column = 1; column <= product.cols(); ++column)
      if (!expr_equal(expand(expand(product.at(row, column))), number(row == column ? 1 : 0)))
        return false;
  return true;
}

// Canal (i): a condition carrega o PREDICADO det ≠ 0 correto (conteúdo verificado, não só status):
// nó EvNotEqual(det, 0) com o det canonicamente igual ao esperado via expand.
bool condition_is_nonzero_of(const Expression& conditions, const Expression& subject) {
  if (conditions.type() != NodeType::Fn || conditions.fn_kind() != FnKind::EvNotEqual)
    return false;
  const auto operands = conditions.args();
  return operands.size() == 2 && expr_equal(expand(operands[0]), expand(subject)) &&
         expr_equal(operands[1], number(0));
}

void test_mat03_condicional_triangular() {
  const Matrix matrix = Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}});
  const InverseResult result = inverse(matrix);
  check(result.status == MatrixStatus::ConditionallyInvertible && result.failure == FailureKind::None,
        "MAT-03 GOLDEN: [[a,1],[0,b]] passa a publicar ConditionallyInvertible (antes: ausência)");
  check(condition_is_nonzero_of(result.conditions, symbol("a") * symbol("b")),
        "MAT-03 (i): condition carrega Nonzero(a·b) — det exato publicado, não só o status");
  check(result.status != MatrixStatus::Invertible,
        "MAT-03: sem prova de det≠0 NÃO se alega invertibilidade incondicional");
  // Canal (ii) independente: atribuições racionais com det≠0 fecham A·A⁻¹ = I EXATO.
  check(inversion_proven_at(matrix, result.value, {{"a", number(2)}, {"b", number(3)}}),
        "MAT-03 (ii): a=2, b=3 (det=6) => A·A⁻¹ = I EXATO em Racional");
  check(inversion_proven_at(matrix, result.value, {{"a", number(1)}, {"b", N(-7)}}),
        "MAT-03 (ii): a=1, b=−7 (det=−7) => segunda instância exata");
}

void test_mat03_geral_2x2() {
  const Matrix matrix = Matrix::from_rows(
      {{symbol("a"), symbol("b")}, {symbol("c"), symbol("d")}});
  const InverseResult result = inverse(matrix);
  check(result.status == MatrixStatus::ConditionallyInvertible && result.failure == FailureKind::None,
        "MAT-03 GOLDEN: [[a,b],[c,d]] geral fecha como ConditionallyInvertible provado");
  check(condition_is_nonzero_of(result.conditions,
                                symbol("a") * symbol("d") - symbol("b") * symbol("c")),
        "MAT-03 (i): condition carrega Nonzero(a·d − b·c) — adjugada/det sobre o det canônico");
  // CROSS-GOLDEN contra o pin racional [[1,2],[3,4]]: mesma verdade para os dois caminhos.
  check(inversion_proven_at(matrix, result.value, {{"a", number(1)}, {"b", number(2)},
                                                   {"c", number(3)}, {"d", number(4)}}),
        "MAT-03 (ii): (a,b,c,d)=(1,2,3,4) reproduz o round-trip exato do pin racional");
  check(inversion_proven_at(matrix, result.value, {{"a", number(2)}, {"b", N(-1)},
                                                   {"c", number(3)}, {"d", number(5)}}),
        "MAT-03 (ii): (2,−1,3,5) (det=13) fecha exato também");
}

void test_mat03_tres_por_tres() {
  const Matrix matrix = Matrix::from_rows(
      {{symbol("a"), number(1), number(0)}, {number(0), number(2), symbol("b")},
       {number(1), number(0), number(3)}});
  const InverseResult result = inverse(matrix);
  check(result.status == MatrixStatus::ConditionallyInvertible && result.failure == FailureKind::None,
        "MAT-03 GOLDEN: 3×3 assimétrico [[a,1,0],[0,2,b],[1,0,3]] fecha (cofatores sinal/confere)");
  check(condition_is_nonzero_of(result.conditions, symbol("a") * number(6) + symbol("b")),
        "MAT-03 (i): condition carrega Nonzero(6a+b) — expansão de Laplace pelo motor canônico");
  check(inversion_proven_at(matrix, result.value, {{"a", number(1)}, {"b", number(2)}}),
        "MAT-03 (ii): (a,b)=(1,2) (det=8) => A·A⁻¹ = I EXATO 3×3");
  check(inversion_proven_at(matrix, result.value, {{"a", number(2)}, {"b", N(-1)}}),
        "MAT-03 (ii): (a,b)=(2,−1) (det=11) => segunda instância exata");
}

void test_mat03_singular_parametrico_e_regressao() {
  const InverseResult dependent =
      inverse(Matrix::from_rows({{symbol("a"), symbol("a")}, {symbol("a"), symbol("a")}}));
  check(dependent.status == MatrixStatus::Singular && dependent.failure == FailureKind::None &&
            dependent.value.empty(),
        "MAT-03: det ≡ 0 como polinômio é PROVA de singularidade — nunca Invertible, value vazio");
  const InverseResult proportional =
      inverse(Matrix::from_rows({{symbol("a"), symbol("b")}, {symbol("a"), symbol("b")}}));
  check(proportional.status == MatrixStatus::Singular && proportional.value.empty(),
        "MAT-03: linhas parametricamente proporcionais (det = a·b − b·a ≡ 0) fecham Singular");
  // REGRESSÃO: matrizes racionais não singulares seguem Invertible exatamente como antes.
  const InverseResult rational = inverse(sample_2x2());
  check(rational.status == MatrixStatus::Invertible && rational.failure == FailureKind::None &&
            rational.conditions.is_null(),
        "REGRESSÃO MAT-03: [[1,2],[3,4]] segue Invertible puro, sem conditions (pins intactos)");
}

void test_mat03_gaps_honestos() {
  const InverseResult composite =
      inverse(Matrix::from_rows({{X() + Y(), number(1)}, {number(0), symbol("b")}}));
  check(composite.status == MatrixStatus::Unknown && composite.failure == FailureKind::NotSupported,
        "MAT-03 gap: entrada composta (Add) fora do domínio Racional|Symbol => ausência atual");
  const InverseResult approximated =
      inverse(Matrix::from_rows({{approximate(Numeric{0.5}), number(1)}, {number(0), symbol("b")}}));
  check(approximated.failure == FailureKind::NotSupported,
        "MAT-03 gap: valor aproximado NS-05 permanece ausência estruturada");
  const InverseResult large = inverse(
      Matrix::diagonal(Vector{symbol("a"), symbol("b"), symbol("c"), symbol("d")}));
  check(large.failure == FailureKind::NotSupported,
        "MAT-03 gap: n=4 paramétrico é gap documentado (teto kMat03MaxDim=3), nada fabricado");
}

// Registros MAT-03 agrupados para manter o corpo de main abaixo do teto de linhas.
void register_mat03_scenarios() {
  scenario("mat03_condicional_triangular", test_mat03_condicional_triangular);
  scenario("mat03_geral_2x2", test_mat03_geral_2x2);
  scenario("mat03_tres_por_tres", test_mat03_tres_por_tres);
  scenario("mat03_singular_parametrico_regressao", test_mat03_singular_parametrico_e_regressao);
  scenario("mat03_gaps_honestos", test_mat03_gaps_honestos);
}

// ============ SLD-05 — sistemas lineares paramétricos (símbolos livres nas entradas) ============

// Canal (i): A·x − b ≡ 0 como FUNÇÃO RACIONAL sobre Q(átomos) — EXATO pelo oracle canônico
// compartilhado (produto cruzado); sem float, sem palpite.
bool sld05_residual_proven(const Matrix& matrix, const Vector& unknowns_x, const Vector& rhs) {
  CanonBudget budget{65536};
  for (std::size_t row = 0; row < rhs.size(); ++row) {
    Expression accumulator;
    for (std::size_t column = 0; column < unknowns_x.size(); ++column) {
      const Expression term =
          matrix.at(static_cast<long long>(row + 1), static_cast<long long>(column + 1)) *
          unknowns_x[column];
      accumulator = accumulator.is_null() ? term : accumulator + term;
    }
    if (!canon_rat_functions_equal(accumulator, rhs[row], Assumptions{}, budget)) return false;
  }
  return true;
}

// Canal (ii) INDEPENDENTE: atribuição racional de parâmetros deve reproduzir — em racionali­smo
// exato avaliado com tolerância decimal explícita — o que a ELIMINAÇÃO RACIONAL (pins vigentes)
// calcula no sistema vinculado. O caminho paramétrico nunca decide contra o racional.
void sld05_cross_check(const Matrix& matrix, const Vector& rhs, const Vector& published,
                       const std::map<std::string, Expression>& bindings) {
  Vector bound_rhs;
  for (const Expression& entry : rhs) {
    Expression value = entry;
    for (const auto& binding : bindings) value = subst_expr(value, symbol(binding.first), binding.second);
    bound_rhs.push_back(value);
  }
  const LinearSolution reference = linear_solve(bind_params(matrix, bindings), bound_rhs);
  std::map<std::string, double> values;
  for (const auto& binding : bindings) {
    const Rational value = binding.second.rational_value();
    values[binding.first] = static_cast<double>(value.numerator().to_long_long()) /
                            static_cast<double>(value.denominator().to_long_long());
  }
  bool matches = reference.failure == FailureKind::None &&
                 reference.particular.size() == published.size();
  for (std::size_t index = 0; matches && index < published.size(); ++index)
    matches = matches && std::fabs(eval_double(published[index], values) -
                                             eval_double(reference.particular[index], {})) < tol_decimal;
  check(matches, "SLD-05 (ii): atribuição racional coincide com a eliminação racional (<1e-10)");
}

// Contagem de fatos Nonzero na condição publicada (nós EvNotEqual em qualquer profundidade).
std::size_t sld05_count_nonzero_facts(const Expression& conditions) {
  if (conditions.is_null() || conditions.type() != NodeType::Fn) return 0;
  std::size_t total = conditions.fn_kind() == FnKind::EvNotEqual ? 1 : 0;
  for (const Expression& child : conditions.args()) total += sld05_count_nonzero_facts(child);
  return total;
}

void test_sld05_audit_trigger() {
  // CASE promovido da auditoria: linear_solve([[a,1],[0,b]], [1,2]) era ausência estruturada.
  const Matrix system = Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}});
  const Vector rhs{number(1), number(2)};
  const LinearSolution solution = linear_solve(system, rhs);
  check(solution.failure == FailureKind::None &&
            solution.consistency == Consistency::Consistent && solution.rank == 2 &&
            solution.null_space.empty() && solution.particular.size() == 2,
        "SLD-05 GOLDEN: triangular [[a,1],[0,b]] fecha (era ausência NotSupported estruturada)");
  check(condition_is_nonzero_of(solution.conditions, symbol("a") * symbol("b")),
        "SLD-05 (i): condition carrega Nonzero(a·b) — fronteira exata de publicação (det ≠ 0)");
  check(!solution.unique(),
        "SLD-05/F8: sob condição NÃO se alega unicidade incondicional (unique()==false)");
  check(sld05_residual_proven(system, solution.particular, rhs),
        "SLD-05 (i): A·x − b ≡ 0 como função racional — prova EXATA via oracle canônico");
  sld05_cross_check(system, rhs, solution.particular, {{"a", number(2)}, {"b", number(4)}});
  if (solution.particular.size() == 2) {
    const std::map<std::string, double> values{{"a", 2.0}, {"b", 4.0}};
    check(std::fabs(eval_double(solution.particular[0], values) - 0.25) < tol_decimal &&
              std::fabs(eval_double(solution.particular[1], values) - 0.5) < tol_decimal,
          "GOLDEN numérico: a=2,b=4 => x=(1/4, 1/2) dentro de 1e-10");
  }
}

void test_sld05_geral_2x2() {
  const Matrix system =
      Matrix::from_rows({{symbol("m"), symbol("n")}, {symbol("p"), symbol("q")}});
  const Vector rhs{symbol("e"), symbol("f")};
  const LinearSolution solution = linear_solve(system, rhs);
  check(solution.failure == FailureKind::None && solution.rank == 2 && !solution.unique(),
        "SLD-05 GOLDEN: [[m,n],[p,q]]·x=(e,f) geral fecha condicionalmente (Cramer provado)");
  check(condition_is_nonzero_of(solution.conditions,
                                symbol("m") * symbol("q") - symbol("n") * symbol("p")),
        "SLD-05 (i): condition carrega Nonzero(m·q − n·p) — det exato publicado");
  check(sld05_residual_proven(system, solution.particular, rhs),
        "SLD-05 (i): substituição de volta zera EXATO via canonicalização (oracle interno)");
  // CROSS-GOLDEN: o pin racional vigente [[2,1],[1,3]]·x=(5,7)=(8/5,9/5) é recuperado pela
  // mesma verdade paramétrica instanciada (verificação independente por eliminação racional).
  sld05_cross_check(system, rhs, solution.particular,
                    {{"m", number(2)}, {"n", number(1)}, {"p", number(1)}, {"q", number(3)},
                     {"e", number(5)}, {"f", number(7)}});
  if (solution.particular.size() == 2) {
    const std::map<std::string, double> values{{"m", 2.0}, {"n", 1.0}, {"p", 1.0}, {"q", 3.0},
                                               {"e", 5.0}, {"f", 7.0}};
    check(std::fabs(eval_double(solution.particular[0], values) - 1.6) < tol_decimal &&
              std::fabs(eval_double(solution.particular[1], values) - 1.8) < tol_decimal,
          "GOLDEN numérico: (m,n,p,q,e,f)=(2,1,1,3,5,7) => x=(8/5, 9/5) dentro de 1e-10");
  }
}

void test_sld05_tres_por_tres() {
  const Matrix system = Matrix::from_rows(
      {{symbol("a"), number(1), number(0)}, {number(0), number(2), symbol("b")},
       {number(1), number(0), number(3)}});
  const Vector rhs{number(6), number(5), number(1)};
  const LinearSolution solution = linear_solve(system, rhs);
  check(solution.failure == FailureKind::None && solution.rank == 3 && solution.particular.size() == 3,
        "SLD-05 GOLDEN: 3×3 paramétrico assimétrico fecha com posto 3 (teto kMat03MaxDim)");
  check(condition_is_nonzero_of(solution.conditions, symbol("a") * number(6) + symbol("b")),
        "SLD-05 (i): condition carrega Nonzero(6a+b) — mesmo det pinado por MAT-03");
  check(sld05_residual_proven(system, solution.particular, rhs),
        "SLD-05 (i): A·x − b ≡ 0 EXATO via oracle canônico (3 equações)");
  sld05_cross_check(system, rhs, solution.particular, {{"a", number(1)}, {"b", number(2)}});
  if (solution.particular.size() == 3) {
    const std::map<std::string, double> values{{"a", 1.0}, {"b", 2.0}};
    check(std::fabs(eval_double(solution.particular[0], values) - 2.875) < tol_decimal &&
              std::fabs(eval_double(solution.particular[1], values) - 3.125) < tol_decimal &&
              std::fabs(eval_double(solution.particular[2], values) + 0.625) < tol_decimal,
          "GOLDEN numérico: a=1,b=2 => x=(23/8, 25/8, −5/8) dentro de 1e-10");
  }
}

// Declarações adiantadas: cenários curtos compõem casos menores (teto de 30 linhas por corpo).
void sld05_rr_triangular_case();
void sld05_rr_dependent_case();
void sld05_rr_fraction_case();
void sld05_domain_gaps();
void sld05_structural_boundaries();

void test_sld05_row_reduce_parametrico() {
  sld05_rr_triangular_case();
  sld05_rr_dependent_case();
  sld05_rr_fraction_case();
  const RowReduceResult composite = row_reduce(
      Matrix::from_rows({{X() + Y(), number(0)}, {number(1), number(2)}}));
  check(composite.failure == FailureKind::NotSupported,
        "gap: entrada composta (Add) fora do domínio Racional|Symbol permanece ausência");
}

void sld05_rr_triangular_case() {
  const RowReduceResult reduced = row_reduce(
      Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}}));
  check(reduced.failure == FailureKind::None && reduced.pivot_columns.size() == 2 &&
            reduced.pivot_columns[0] == 1 && reduced.pivot_columns[1] == 2,
        "SLD-05 GOLDEN row_reduce: [[a,1],[0,b]] reduz com pivôs 1-based [1,2] (era NotSupported)");
  check(reduced.conditions.type() == NodeType::Fn &&
            reduced.conditions.fn_kind() == FnKind::EvAnd &&
            reduced.conditions.args().size() == 2 &&
            condition_is_nonzero_of(reduced.conditions.args()[0], symbol("a")) &&
            condition_is_nonzero_of(reduced.conditions.args()[1], symbol("b")),
        "SLD-05 (i): condição é And(Nonzero(a), Nonzero(b)) — todo pivô simbólico carrega hipótese");
  check(expr_equal(expand(reduced.rref.at(1, 1)), number(1)) &&
            expr_equal(expand(reduced.rref.at(1, 2)), number(0)) &&
            expr_equal(expand(reduced.rref.at(2, 1)), number(0)) &&
            expr_equal(expand(reduced.rref.at(2, 2)), number(1)),
        "rref sob hipótese é a identidade EXATA (pivôs unitários, colunas limpas)");
}

void sld05_rr_dependent_case() {
  const RowReduceResult dependent = row_reduce(
      Matrix::from_rows({{symbol("a"), symbol("a")}, {symbol("a"), symbol("a")}}));
  check(dependent.failure == FailureKind::None && dependent.pivot_columns.size() == 1 &&
            dependent.pivot_columns[0] == 1 && sld05_count_nonzero_facts(dependent.conditions) == 1 &&
            condition_is_nonzero_of(dependent.conditions, symbol("a")),
        "posto-condicional: [[a,a],[a,a]] reduz com um único pivô sob Nonzero(a)");
  check(expr_equal(expand(dependent.rref.at(1, 1)), number(1)) &&
            expr_equal(expand(dependent.rref.at(1, 2)), number(1)) &&
            expr_equal(expand(dependent.rref.at(2, 1)), number(0)) &&
            expr_equal(expand(dependent.rref.at(2, 2)), number(0)),
        "rref [[1,1],[0,0]] EXATO sob hipótese (linha dependente zerada por prova formal)");
}

void sld05_rr_fraction_case() {
  // Corpo fracionário REAL: [[a,1],[1,b]] cria denominadores durante a eliminação.
  const RowReduceResult fractioned = row_reduce(
      Matrix::from_rows({{symbol("a"), number(1)}, {number(1), symbol("b")}}));
  check(fractioned.failure == FailureKind::None && fractioned.pivot_columns.size() == 2 &&
            sld05_count_nonzero_facts(fractioned.conditions) == 2,
        "corpo de frações: [[a,1],[1,b]] reduz com 2 pivôs condicionados (não há palpite)");
  const RowReduceResult reference = row_reduce(
      Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}));
  const Matrix bound = bind_params(fractioned.rref, {{"a", number(2)}, {"b", number(3)}});
  bool matches = reference.failure == FailureKind::None;
  for (long long row = 1; matches && row <= 2; ++row)
    for (long long column = 1; matches && column <= 2; ++column)
      matches = std::fabs(eval_double(bound.at(row, column), {}) -
                          eval_double(reference.rref.at(row, column), {})) < tol_decimal;
  check(matches, "SLD-05 (ii): a=2,b=3 reproduz o rref racional da identidade (<1e-10)");
}

void test_sld05_ausencias_adversariais() {
  sld05_domain_gaps();
  sld05_structural_boundaries();
}

void sld05_lu_conditional_boundaries();

void sld05_domain_gaps() {
  // [MAT-04] composta (Add) agora RESOLVE: o caminho permissivo canon_polynomial vale APENAS no
  // linear_solve paramétrico; o predicado estreito Symbol|Rational de MAT-03 NÃO foi alterado
  // (inverse/det mantêm contrato vigente). [[x+y,1],[0,b]]·(x,y)=(1,1): det=(x+y)·b ⇒ rank 2
  // Consistent sob (x+y)≠0 ∧ b≠0 — publicado com prova de resíduo A·x−b ≡ 0 no corpo.
  const LinearSolution composite = linear_solve(
      Matrix::from_rows({{X() + Y(), number(1)}, {number(0), symbol("b")}}),
      Vector{number(1), number(1)});
  check(composite.failure == FailureKind::None &&
            composite.consistency == Consistency::Consistent && composite.rank == 2,
        "[MAT-04] composta (x+y) resolvida por eliminação no corpo Q(x,y,b) — era ausência honesta");
  const LinearSolution approximated = linear_solve(
      Matrix::from_rows({{approximate(Numeric{0.5}), number(1)}, {number(0), symbol("b")}}),
      Vector{number(1), number(1)});
  check(approximated.failure == FailureKind::NotSupported,
        "SLD-05 gap: valor aproximado NS-05 permanece ausência estruturada");
  // [MAT-04] n=4 agora RESOLVE: o teto kMat03MaxDim protegia o custo COMBINATÓRIO de Cramer/
  // cofatores (MAT-03); a eliminação é O(n³) polinomial com budget canônico de 65536 ops que
  // esgota em AUSÊNCIA honesta — ninguém readmita o teto no caminho rref sem motivo novo.
  // diag(a,b,c,d)·x=(1,1,1,1): x_i = 1/param_i sob Nonzero de cada parâmetro (cálculo à mão).
  const LinearSolution large = linear_solve(
      Matrix::diagonal(Vector{symbol("a"), symbol("b"), symbol("c"), symbol("d")}),
      Vector{number(1), number(1), number(1), number(1)});
  check(large.failure == FailureKind::None && large.consistency == Consistency::Consistent &&
            large.rank == 4 && large.particular.size() == 4,
        "[MAT-04] n=4 diagonal paramétrica resolve por eliminação (era teto de Cramer)");
}

void sld05_structural_boundaries() {
  // [MAT-04] família singular (det≡0) agora RESOLVE como INCONSISTÊNCIA PROVADA: eliminando
  // linha2−linha1 obtém-se 0 = −1 SEM nenhuma divisão — contradição INDEPENDENTE de valores.
  // NOTA DE CONSERVADORISMO (exigência do orquestrador): publicamos sob cond Nonzero(a) por
  // construção do caminho de eliminação normalizado (pivô a); a inconsistência VALE
  // UNCONDITIONALMENTE (com a=0 as equações viram 0=1 e 0=2, igualmente contraditórias).
  // Quem ler daqui que a=0 daria sistema consistente está inferindo ERRADO.
  const LinearSolution singular_family = linear_solve(
      Matrix::from_rows({{symbol("a"), symbol("a")}, {symbol("a"), symbol("a")}}),
      Vector{number(1), number(2)});
  check(singular_family.failure == FailureKind::None &&
            singular_family.consistency == Consistency::Inconsistent &&
            singular_family.particular.empty(),
        "[MAT-04] família singular: linha2−linha1 dá 0=−1 — INCONSISTÊNCIA PROVADA (era AUSÊNCIA)");
  const LinearSolution rectangular = linear_solve(
      Matrix::from_rows({{symbol("a"), number(1)}, {number(1), symbol("a")},
                         {number(1), number(1)}}),
      Vector{number(1), number(2)});
  check(rectangular.failure == FailureKind::NotSupported,
        "sistema SOBREDETERMINADO paramétrico: ausência (consistência exigiria comparar linhas com pivôs simbólicos — MAT-04)");
  sld05_lu_conditional_boundaries();
}

// [MAT-04] fronteira LU (extraída para manter os corpos sob o teto de linhas).
void sld05_lu_conditional_boundaries() {
  // [MAT-04] LU triangular RESOLVE por DOOLITTLE condicional (sem permutação): valor REAL medido:
  // failure=None · permutation identidade · L=[[1,0],[0,1]] (L₁₀ = 0/a = 0 — A é triangular) ·
  // U nas formas NÃO-REDUZIDAS a·1⁻¹ e (a·b)·a⁻¹ — funcionalmente [[a,1],[0,b]]; a forma sai
  // não-reduzida porque o caminho de eliminação guarda num/den sem cancelar fatores comuns (NÃO é
  // bug de canonicalização: o oracle prova L·U ≡ A entrada a entrada, inclusive (2,1)=0).
  const LUFactors factored = lu_factor(
      Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}}));
  check(factored.failure == FailureKind::None && factored.permutation.size() == 2 &&
            factored.permutation[0] == 1 && factored.permutation[1] == 2,
        "[MAT-04] LU([[a,1],[0,b]]) fecha como Doolittle condicional com permutação identidade");
  // Domínio publicado and(!=(a,0),!=(a·b,0)): os fatos vêm dos PIVÔS da eliminação normalizada
  // (a e ab/a), NÃO de escolha arbitrária; funcionalmente idêntico a {a≠0 ∧ b≠0}.
  check(sld05_count_nonzero_facts(factored.conditions) == 2 && !factored.conditions.is_null(),
        "[MAT-04] condição carrega exatamente os 2 fatos Nonzero dos pivôs do caminho");
  // REGRESSÃO: caminho racional puro mantém contrato F8 intacto (unique()==true sem condições).
  const LinearSolution rational = linear_solve(sample_2x2(), Vector{number(5), number(7)});
  check(rational.unique() && rational.conditions.is_null() &&
            expr_equal(rational.particular[0], number(-3)) &&
            expr_equal(rational.particular[1], number(4)),
        "REGRESSÃO SLD-05: [[1,2],[3,4]]·x=(5,7) => (−3,4) EXATO com unicidade pura");
}

// Registros SLD-05 agrupados para manter o corpo de main abaixo do teto de linhas.
void register_sld05_scenarios() {
  scenario("sld05_audit_trigger", test_sld05_audit_trigger);
  scenario("sld05_geral_2x2", test_sld05_geral_2x2);
  scenario("sld05_tres_por_tres", test_sld05_tres_por_tres);
  scenario("sld05_row_reduce_parametrico", test_sld05_row_reduce_parametrico);
  scenario("sld05_ausencias_adversariais", test_sld05_ausencias_adversariais);
}

// ============ MAT-02 — LP paramétrico com custo simbólico certificado (rowspace Farkas) ============

double eval_double(const Expression& expression, const std::map<std::string, double>& values);

void test_lp_mat02_parametric_equalidade() {
  // GOLDEN P1: min a·x + a·y s.a. x + y == 3 (nn default => x,y >= 0).
  // CÁLCULO À MÃO: em TODO ponto viável o custo vale a·(x+y) = 3a — o monômio 'a' tem vetor
  // direcional (1,1) = 1·linha de igualdade => constante no viável (lambda=1 exato), independente
  // do sinal de 'a'. Ótimo publicado: qualquer vértice da reta; objetivo EXATO 3a.
  LinearProgram program;
  program.cost = Vector{symbol("a"), symbol("a")};
  program.constraints = Matrix::from_rows({{number(1), number(1)}});
  program.rhs = Vector{number(3)};
  program.senses = {ConstraintSense::Equal};
  const LpResult res = linear_programming(program);
  check(res.status == LpStatus::Optimal && expr_equal(res.objective, number(3) * symbol("a")),
        "MAT-02 GOLDEN P1: min a·x+a·y s.a. x+y==3 -> objetivo EXATO 3a (constância provada)");
  const Rational sum = canon_rat_add(lp_value(res, 0), lp_value(res, 1));
  check(sum == Rational{3} && lp_value(res, 0) >= Rational{0} && lp_value(res, 1) >= Rational{0},
        "P1: vértice viável exato (x+y=3, nn) — ótimo por constância, não por pivô");
  // Verificação independente por ATRIBUIÇÃO racional: a:=2 => objetivo numérico 6 = 3·2 à mão.
  const double evaluated = eval_double(res.objective, {{"a", 2.0}});
  check(std::fabs(evaluated - 6.0) < tol_decimal,
        "P1 verificação independente: avaliando o objetivo publicado em a=2 dá 6 (= 3·2 à mão)");
}

void test_lp_mat02_linhas_forcadas_e_mista() {
  // GOLDEN P2: bounds FIXAS forçam o sistema: x==4 e y==5 sem nenhuma restrição de matriz;
  // custo a·x + b·y. CÁLCULO À MÃO: único ponto viável (4,5); objetivo = 4a + 5b exato.
  // As linhas forcadas lb==ub entram no rowspace como igualdades (e_1|4 e e_2|5).
  LinearProgram fixado;
  fixado.cost = Vector{symbol("a"), symbol("b")};
  fixado.bounds = {VariableBounds{1, number(4), number(4)},
                   VariableBounds{2, number(5), number(5)}};
  const LpResult res = linear_programming(fixado);
  check(res.status == LpStatus::Optimal &&
            expr_equal(expand(res.objective), expand(number(4) * symbol("a") + number(5) * symbol("b"))) &&
            lp_value(res, 0) == Rational{4} && lp_value(res, 1) == Rational{5},
        "MAT-02 GOLDEN P2: bounds fixas force (4,5); objetivo 4a+5b exato");
  // GOLDEN P3 (monômio constante misturado): min (a+1)·x + a·y s.a. x==2, y==5.
  // CÁLCULO À MÃO: (a+1)·2 + a·5 = 7a + 2; dupla contagem interna: {} -> lambda=(1,0), escalar 2;
  // 'a' -> lambda=(1,1), escalar 7 — ambos BATEM com a avaliação no ponto publicado.
  LinearProgram misto;
  misto.cost = Vector{symbol("a") + number(1), symbol("a")};
  misto.constraints = Matrix::from_rows({{number(1), number(0)}, {number(0), number(1)}});
  misto.rhs = Vector{number(2), number(5)};
  misto.senses = {ConstraintSense::Equal, ConstraintSense::Equal};
  const LpResult valor = linear_programming(misto);
  check(valor.status == LpStatus::Optimal &&
            expr_equal(expand(valor.objective), expand(number(7) * symbol("a") + number(2))) &&
            lp_value(valor, 0) == Rational{2} && lp_value(valor, 1) == Rational{5},
        "MAT-02 GOLDEN P3: monômio constante + símbolo fecham em 7a+2 (dupla contagem λ·b == δ)");
}

void test_lp_mat02_ausencias_indecidiveis() {
  // ADVERSARIAL A1: min a·x SEM igualdades que fixem x — o ótimo depende do SINAL de 'a'
  // (x*=0 se a>=0, ray se a<0). Sem decisão de sinal legítima: AUSÊNCIA honesta, nunca palpite.
  LinearProgram livre;
  livre.cost = Vector{symbol("a")};
  const LpResult sem_fixacao = linear_programming(livre);
  check(sem_fixacao.status == LpStatus::Unknown && sem_fixacao.failure == FailureKind::NotSupported,
        "MAT-02 adversarial A1: custo fora do rowspace (sinal indecidível) -> NotSupported");
  // ADVERSARIAL A2: desigualdade não entra no rowspace — min -a·x s.a. x<=5 segue indeciso.
  LinearProgram desigual;
  desigual.cost = Vector{symbol("a")};
  desigual.constraints = Matrix::from_rows({{number(1)}});
  desigual.rhs = Vector{number(5)};
  desigual.senses = {ConstraintSense::AtMost};
  check(linear_programming(desigual).failure == FailureKind::NotSupported,
        "MAT-02 adversarial A2: só desigualdades =>.rowspace vazio -> ausência honesta");
  // ADVERSARIAL A3: símbolo-livre em RESTRICAÇÃO exige decidir pivôs/sinais — fronteira R1 barrada.
  LinearProgram restrita;
  restrita.cost = Vector{number(1), number(1)};
  restrita.constraints = Matrix::from_rows({{symbol("c"), number(1)}});
  restrita.rhs = Vector{number(1)};
  restrita.senses = {ConstraintSense::AtLeast};
  check(linear_programming(restrita).failure == FailureKind::NotSupported,
        "MAT-02 fronteira R1: símbolo em restrição -> NotSupported (pivô indecidível)");
  // ADVERSARIAL A4: forma NÃO polynomializável (divisão por átomo) -> ausência honesta.
  LinearProgram opaco;
  opaco.cost = Vector{number(1) / symbol("d")};
  check(linear_programming(opaco).failure == FailureKind::NotSupported,
        "MAT-02 adversarial A4: 1/d não polynomializável -> NotSupported (sem chute)");
}

void test_lp_mat02_inviabilidade_com_certificado() {
  // PROVA P4: Infeasible NÃO depende do custo — fase 1 prova sozinho mesmo com custo simbólico.
  // CÁLCULO À MÃO: x+y >= 2 e x+y <= 1 é impossível em Q; o residual das artificiais > 0 é a prova.
  LinearProgram conflitante;
  conflitante.cost = Vector{symbol("a"), symbol("a")};
  conflitante.constraints = Matrix::from_rows({{number(1), number(1)}, {number(1), number(1)}});
  conflitante.rhs = Vector{number(2), number(1)};
  conflitante.senses = {ConstraintSense::AtLeast, ConstraintSense::AtMost};
  const LpResult res = linear_programming(conflitante);
  check(res.status == LpStatus::Infeasible && res.failure == FailureKind::None,
        "MAT-02 PROVA P4: x+y>=2 e x+y<=1 -> INFEASÍVEL provado com custo simbólico");
}

void test_lp_mat02_chave_ambigua_rejeitada() {
  // ADVERSARIAL A5 (repro do revisor, CHANGES_REQUIRED): min x·y s.a. x==3 com y livre.
  // Semântica real: viável {x=3, y∈R} e o custo vale 3y — NÃO limitado inferiormente; publicar
  // Optimal+3xy seria FALSO. Chaves ambíguas (produto/potência de átomos) têm leitura dupla
  // parâmetro-vs-variável na API posicional => guarda de sonoridade devolve AUSÊNCIA estruturada.
  LinearProgram ambiguo;
  ambiguo.cost = Vector{symbol("x") * symbol("y")};
  ambiguo.constraints = Matrix::from_rows({{number(1)}});
  ambiguo.rhs = Vector{number(3)};
  ambiguo.senses = {ConstraintSense::Equal};
  const LpResult res = linear_programming(ambiguo);
  check(res.status == LpStatus::Unknown && res.failure == FailureKind::NotSupported &&
            res.solution.empty(),
        "MAT-02 adversarial A5: min x·y s.a. x==3 (y livre) -> NotSupported estruturado, nunca Optimal");
  // Variante de potência única (a²): mesma ambiguidade de chave => ausência honesta.
  LinearProgram quadrado;
  quadrado.cost = Vector{symbol("a") * symbol("a")};
  quadrado.constraints = Matrix::from_rows({{number(1)}});
  quadrado.rhs = Vector{number(2)};
  quadrado.senses = {ConstraintSense::Equal};
  check(linear_programming(quadrado).failure == FailureKind::NotSupported,
        "MAT-02 adversarial A5b: monômio a² também é ambíguo -> NotSupported (conservador)");
}

// ============ MAT-04 — decisão plena no corpo Q(atoms): família/LU cheia/adversariais ======

void test_mat04_familia_publicada() {
  // GOLDEN M1: [[a,a],[a,a]]·(x,y)=(2a,2a) sob a≠0 é FAMÍLIA: as linhas colapsam em x+y=2.
  // CÁLCULO À MÃO: particular canônico da RREF = (2,0); núcleo gerado por (−1,1) (a RREF publica
  // (−a/a, 1), igualdade FUNCIONAL). Verificação independente: a:=2 dá (2,0) e (−1,1), e
  // A·(−1,1) = −a+a = 0 à mão — coerente com o resíduo provado pela biblioteca.
  const Matrix system = Matrix::from_rows({{symbol("a"), symbol("a")}, {symbol("a"), symbol("a")}});
  const LinearSolution familia = linear_solve(system, Vector{symbol("a") + symbol("a"),
                                                             symbol("a") + symbol("a")});
  check(familia.failure == FailureKind::None &&
            familia.consistency == Consistency::Consistent && familia.rank == 1 &&
            familia.null_space.size() == 1 && !familia.unique(),
        "MAT-04 GOLDEN M1: det≡0 vira FAMÍLIA provada (rank 1 + base do núcleo), F8 intacto");
  const std::map<std::string, double> a_dois{{"a", 2.0}};
  check(std::fabs(eval_double(familia.particular[0], a_dois) - 2.0) < tol_decimal &&
            std::fabs(eval_double(familia.particular[1], a_dois)) < tol_decimal &&
            std::fabs(eval_double(familia.null_space[0][0], a_dois) + 1.0) < tol_decimal &&
            std::fabs(eval_double(familia.null_space[0][1], a_dois) - 1.0) < tol_decimal,
        "M1(ii): atribuição a=2 reproduz (2,0) e núcleo (−1,1) — cálculo à mão (<1e-10)");
}

void test_mat04_lu_cheia_condicional() {
  // GOLDEN M2 [MAT-04]: LU CHEIA [[a,1],[1,b]] (A₂₁=1 ⇒ L₁₀ = 1/a; NÃO confundir com o pin
  // triangular acima, onde A₂₁=0 ⇒ L₁₀=0). PROVA manual de L·U ≡ A entrada a entrada:
  //   (2,1) = (1/a)·a + 1·0 = 1 = A₂₁ ✓   (2,2) = 1/a + (ab−1)/a = (1+ab−1)/a = b ✓
  const Matrix system = Matrix::from_rows({{symbol("a"), number(1)}, {number(1), symbol("b")}});
  const LUFactors factors = lu_factor(system);
  check(factors.failure == FailureKind::None &&
            sld05_count_nonzero_facts(factors.conditions) == 2,
        "MAT-04 GOLDEN M2: LU cheia fecha condicional com 2 fatos Nonzero dos pivôs");
  CanonBudget budget{4096};
  const Expression l21 = number(1) / symbol("a");           // L₁₀ = A₂₁/A₁₀ = 1/a à mão
  const Expression u22 = (symbol("a") * symbol("b") - number(1)) / symbol("a");   // (ab−1)/a
  const bool produto_ok =
      canon_rat_functions_equal(l21 * symbol("a") + number(1) * number(0), number(1),
                                Assumptions{}, budget) &&
      canon_rat_functions_equal(l21 * number(1) + number(1) * u22, symbol("b"),
                                Assumptions{}, budget);
  check(produto_ok,
        "M2(i): produto reconstruído À MÃO bate com A via oracle EXATO (1/a·a=1; 1/a+(ab−1)/a=b)");
}

void test_mat04_adversariais_ausentes() {
  // ADVERSARIAL M3: diagonal formalmente zero [[0,p],[p,0]] exige TROCA de linhas; escolher a
  // troca exigiria ORDEM POR MÓDULO entre símbolos — indecidível sem hipóteses. Heurística
  // disfarçada de prova é proibida nesta casa => AUSÊNCIA honesta tipada.
  const Expression p = symbol("p");
  const LUFactors troca = lu_factor(Matrix::from_rows({{number(0), p}, {p, number(0)}}));
  check(troca.failure == FailureKind::NotSupported && troca.lower.empty() && troca.upper.empty(),
        "MAT-04 adversarial M3: LU exige permutação (diagonal zero formal) -> NotSupported nomeado");
  // ADVERSARIAL M4: rhs não polynomializável mantém ausência mesmo quando o resto fecharia.
  const LinearSolution aproximado = linear_solve(
      Matrix::from_rows({{symbol("a"), symbol("a")}, {symbol("a"), symbol("a")}}),
      Vector{approximate(Numeric{0.5}), number(1)});
  check(aproximado.failure == FailureKind::NotSupported,
        "MAT-04 adversarial M4: rhs NS-05 permanece ausente (eliminação não inventa domínio)");
}

// MAT-01/MAT-02: cenários de LP (trio clássico + variáveis limitadas + paramétrico provado),
// agrupados para main() ≤ teto.
void register_mat01_scenarios() {
  scenario("lp_optimal_infeasible_unbounded", test_lp_optimal_infeasible_unbounded);
  scenario("lp_mat01_lower_bound_negativo", test_lp_mat01_lower_bound_negativo);
  scenario("lp_mat01_ub_ativa_dupla_restricao", test_lp_mat01_ub_ativo_dupla_restricao);
  scenario("lp_mat01_degenerado_e_fixada_inviavel", test_lp_mat01_degenerado_e_fixada_inviavel);
  scenario("lp_mat01_variaes_livres_split", test_lp_mat01_variaveis_livres_split);
  scenario("lp_mat01_ray_do_split_e_mix", test_lp_mat01_ray_do_split_e_mix);
  scenario("lp_mat01_ausencias_honestas", test_lp_mat01_ausencias_honestas);
  scenario("lp_mat01_limites_malformados", test_lp_mat01_limites_malformados_rejeitam);
  scenario("lp_mat01_limites_sem_restricoes", test_lp_mat01_limites_sem_restricoes);
  scenario("lp_mat02_parametric_equalidade", test_lp_mat02_parametric_equalidade);
  scenario("lp_mat02_linhas_forcadas_e_mista", test_lp_mat02_linhas_forcadas_e_mista);
  scenario("lp_mat02_ausencias_indecidiveis", test_lp_mat02_ausencias_indecidiveis);
  scenario("lp_mat02_inviabilidade_com_certificado", test_lp_mat02_inviabilidade_com_certificado);
  scenario("lp_mat02_chave_ambigua_rejeitada", test_lp_mat02_chave_ambigua_rejeitada);
}

// ============ SLD-01 — autovalores grau >= 3 racionais (charpoly geral + Cardano/Ferrari) ============

// Companion matricial de polinômio MÔNICO: linha final carrega -a_0..-a_{n-1}, subdiagonal 1.
// det(tI - C) = t^n + a_{n-1}t^{n-1} + ... + a_0 (convenção verificada em n=2 contra o pin vigente).
Matrix monic_companion(const std::vector<long long>& low_coeffs) {
  const std::size_t n = low_coeffs.size();
  std::vector<Vector> rows;
  for (std::size_t r = 0; r < n; ++r) {
    Vector line;
    for (std::size_t c = 0; c < n; ++c)
      line.push_back(c == n - 1 ? number(-low_coeffs[r])
                  : (c + 1 == r ? number(1) : number(0)));
    rows.push_back(std::move(line));
  }
  return Matrix::from_rows(rows);
}

// Canal (ii) independente para VALORES publicados: avaliação decimal das árvores sob atribuição
// vazia (só racionais/radicais numéricos), comparada contra o valor esperado à mão (<1e-10).
bool sld01_values_match(const EigenResult& result, const std::vector<double>& expected_sorted) {
  std::vector<double> got;
  for (const Eigenpair& pair : result.pairs) got.push_back(eval_double(pair.value, {}));
  std::sort(got.begin(), got.end());
  if (got.size() != expected_sorted.size()) return false;
  for (std::size_t index = 0; index < got.size(); ++index)
    if (std::fabs(got[index] - expected_sorted[index]) > tol_decimal) return false;
  return true;
}

void test_sld01_cubico_split_racional() {
  // CROSS-GOLDEN algebra_old (pin solver-goldens-algebra-old): x^3-6x^2+11x-6 -> {1,2,3}.
  const Matrix matrix = monic_companion({-6, 11, -6});
  const EigenResult result = eigensystem(matrix);
  check(result.pairs.size() == 3 && result.failure == FailureKind::None,
        "SLD-01 GOLDEN: companion de (t-1)(t-2)(t-3) fecha os 3 autovalores racionais");
  bool ordered = result.pairs.size() == 3;
  for (std::size_t index = 0; ordered && index < 3; ++index)
    ordered = expr_equal(result.pairs[index].value, number(static_cast<long long>(index + 1))) &&
              result.pairs[index].algebraic_multiplicity == 1 &&
              result.pairs[index].eigenspace_basis.size() == 1;
  check(ordered, "SLD-01: raizes 1,2,3 em ordem crescente, multiplicity 1, base DIM 1 cada");
  const std::map<std::string, double> none;
  for (const Eigenpair& pair : result.pairs)
    check_eigen_claim(matrix, pair.value, pair.eigenspace_basis[0], none, true);
  // Invariantes globais independentes: soma das raizes = trace = 6; produto = det = 6.
  check(sld01_values_match(result, {1.0, 2.0, 3.0}),
        "SLD-01 (ii): valores avaliados numericamente coincidem com {1,2,3} (<1e-10)");
  check(std::fabs(determinant(matrix).value.rational_value().numerator().to_long_long()) == 6,
        "SLD-01: det(companion) = 6 bate com o produto das raizes encontradas");
}

void test_sld01_jordan_defeituoso() {
  const Matrix matrix = Matrix::from_rows(
      {{number(1), number(1), number(0)}, {number(0), number(1), number(1)},
       {number(0), number(0), number(1)}});
  const EigenResult result = eigensystem(matrix);
  check(result.pairs.size() == 1 && result.pairs[0].algebraic_multiplicity == 3 &&
            expr_equal(result.pairs[0].value, number(1)),
        "SLD-01: bloco de Jordan 3x3 -> lambda=1 com multiplicidade algébrica 3");
  if (result.pairs.size() != 1) return;
  check(result.pairs[0].eigenspace_basis.size() == 1,
        "SLD-01: espaco proprio REAL tem dimensao 1 (defeituosa) — sem preenchimento");
  const std::map<std::string, double> none;
  check_eigen_claim(matrix, result.pairs[0].value, result.pairs[0].eigenspace_basis[0], none, true);
}

void test_sld01_bloco_simetrico_mix() {
  const Matrix matrix = Matrix::from_rows(
      {{number(3), number(1), number(0)}, {number(1), number(3), number(0)},
       {number(0), number(0), number(5)}});
  const EigenResult result = eigensystem(matrix);
  bool spectrum = result.pairs.size() == 3 && result.failure == FailureKind::None;
  const long long expected[] = {2, 4, 5};
  for (std::size_t index = 0; spectrum && index < 3; ++index)
    spectrum = expr_equal(result.pairs[index].value, number(expected[index])) &&
               result.pairs[index].algebraic_multiplicity == 1 &&
               result.pairs[index].eigenspace_basis.size() == 1;
  check(spectrum,
        "SLD-01 GOLDEN: bloco [[3,1],[1,3]]+diag(5) -> espectro {2,4,5} com bases unitarias");
  const std::map<std::string, double> none;
  for (const Eigenpair& pair : result.pairs)
    check_eigen_claim(matrix, pair.value, pair.eigenspace_basis[0], none, true);
}

void test_sld01_radical_residuo_quadratico() {
  const Matrix matrix = Matrix::from_rows(
      {{number(0), number(2), number(0)}, {number(1), number(0), number(0)},
       {number(0), number(0), number(1)}});
  const EigenResult result = eigensystem(matrix);
  check(result.pairs.size() == 3 && result.failure == FailureKind::None,
        "SLD-01 GOLDEN: charpoly (t^2-2)(t-1) fecha mix racional+radical com prova");
  check(result.pairs.size() == 3 &&
            expr_equal(result.pairs[0].value, number(1)) &&
            result.pairs[0].eigenspace_basis.size() == 1,
        "SLD-01: autovalor racional 1 ganha base do nucleos provada");
  // CROSS-CHECK estrutural contra o caminho 2x2 vigente (mesma fabrica quadratic_roots):
  // as duas arvores de radical devem ser IDENTICAS estrutura a estrutura.
  const EigenResult block = eigensystem(
      Matrix::from_rows({{number(0), number(2)}, {number(1), number(0)}}));
  check(result.pairs.size() == 3 && block.pairs.size() == 2 &&
            expr_equal(result.pairs[1].value, block.pairs[0].value) &&
            expr_equal(result.pairs[2].value, block.pairs[1].value),
        "SLD-01 CROSS-CHECK: valores radicales idênticos aos que o caminho 2x2 já publica");
  check(result.pairs.size() == 3 && result.pairs[1].eigenspace_basis.empty() &&
            result.pairs[2].eigenspace_basis.empty(),
        "SLD-01: autovalores radicais publicam base VAZIA — ausência geométrica honesta");
  check(sld01_values_match(result, {-std::sqrt(2.0), 1.0, std::sqrt(2.0)}),
        "SLD-01 (ii): avaliacoes numericas = {-sqrt2, 1, sqrt2} dentro de 1e-10");
  const std::map<std::string, double> none;
  check_eigen_claim(matrix, result.pairs[0].value, result.pairs[0].eigenspace_basis[0], none, true);
}

void test_sld01_bicuadratica_e_multiplicidade() {
  // ADVERSARIAL de certificacao: t^4-5t^2+6 = (t^2-2)(t^2-3) — 4 valores simples.
  const EigenResult simple = eigensystem(monic_companion({6, 0, -5, 0}));
  check(simple.pairs.size() == 4 && simple.failure == FailureKind::None,
        "SLD-01 GOLDEN: bicustrata (t^2-2)(t^2-3) fecha os 4 radicais com prova");
  bool all_simple = simple.pairs.size() == 4;
  for (const Eigenpair& pair : simple.pairs)
    all_simple = all_simple && pair.algebraic_multiplicity == 1 &&
                 pair.eigenspace_basis.empty();
  check(all_simple, "SLD-01: cada raiz com multiplicity 1 e base vazia (ausência honesta)");
  check(sld01_values_match(simple, {-std::sqrt(3.0), -std::sqrt(2.0),
                                    std::sqrt(2.0), std::sqrt(3.0)}),
        "SLD-01 (ii): valores = -+sqrt2, -+sqrt3 dentro de 1e-10");
  // ADVERSARIAL: t^4-4t^2+4 = (t^2-2)^2 — raizes DOBLAS fora de Q exigem certificacao por
  // divisao exata pelo polinomio minimo (teste por derivadas nao seria sound com atomos opacos).
  const EigenResult doubled = eigensystem(monic_companion({4, 0, -4, 0}));
  bool certified_double = doubled.pairs.size() == 2 && doubled.failure == FailureKind::None;
  for (const Eigenpair& pair : doubled.pairs)
    certified_double = certified_double && pair.algebraic_multiplicity == 2;
  check(certified_double,
        "SLD-01 GOLDEN adversarial: (t^2-2)^2 -> {-sqrt2, sqrt2} cada um com multiplicidade 2 PROVADA");
  check(sld01_values_match(doubled, {-std::sqrt(2.0), std::sqrt(2.0)}),
        "SLD-01 (ii): valores duplicados avaliados = -+sqrt2 (<1e-10)");
}

void test_sld01_ferrari_quartico_real() {
  // t^4-9t^2-6t-1 = (t^2+3t+1)(t^2-3t-1): resolvente z^3-18z^2+85z-36 tem raiz z0=9 QUADRADA
  // => s=3 racional => quatro raizes reais radicales por formula quadratica.
  const Matrix matrix = monic_companion({-1, -6, -9, 0});
  const EigenResult result = eigensystem(matrix);
  check(result.pairs.size() == 4 && result.failure == FailureKind::None,
        "SLD-01 GOLDEN: quartico via Ferrari (resolvente 9=3^2) fecha as 4 raizes reais");
  bool all_simple = result.pairs.size() == 4;
  for (const Eigenpair& pair : all_simple ? result.pairs : std::vector<Eigenpair>{})
    all_simple = all_simple && pair.algebraic_multiplicity == 1 &&
                 pair.eigenspace_basis.empty();
  check(all_simple, "SLD-01: 4 raizessimples com multiplicidade 1 e bases vazias (honestas)");
  check(sld01_values_match(result,
                           {(-3.0 - std::sqrt(5.0)) / 2.0, (-3.0 + std::sqrt(5.0)) / 2.0,
                            (3.0 - std::sqrt(13.0)) / 2.0, (3.0 + std::sqrt(13.0)) / 2.0}),
        "SLD-01 (ii): valores = (-3-+sqrt5)/2 e (3-+sqrt13)/2 dentro de 1e-10");
  // Invariante global: soma das raizes = 0 (= -a_3 da companion) dentro de 1e-10.
  double total = 0.0;
  for (const Eigenpair& pair : result.pairs) total += eval_double(pair.value, {});
  check(std::fabs(total) < tol_decimal, "SLD-01: soma das raizes ferrari = trace = 0 (<1e-10)");
}

void test_sld01_ausencias_honestas() {
  const EigenResult cubic = eigensystem(monic_companion({-1, -1, 0}));   // t^3 - t - 1 irredutivel
  check(cubic.pairs.empty() && cubic.failure == FailureKind::NotSupported,
        "SLD-01 barreira: cubico irredutivel (casus um-real, delta<0): raiz Cardano-cubo + par "
        "conjugado D28 — classificação é decidida pelo sinal de delta, mas publicar exigiria prova "
        "de resíduo multi-átomo: AUSÊNCIA honesta (STURM segue gap formal)");
  const EigenResult quintic = eigensystem(monic_companion({-1, -1, 0, 0, 0}));   // t^5-t-1
  check(quintic.pairs.empty() && quintic.failure == FailureKind::NotSupported,
        "SLD-01 barreira: grau >= 5 Abel-Ruffini — RootOf coerente end-to-end é o gap SLD-03");
  const EigenResult symbolic = eigensystem(Matrix::from_rows(
      {{X() + Y(), number(1), number(0)}, {number(0), number(1), number(0)},
       {number(0), number(0), number(2)}}));
  check(symbolic.pairs.empty() && symbolic.failure == FailureKind::NotSupported,
        "SLD-01 barreira: entradas compostas fora do domínio Racional permanecem ausência");
  const EigenResult approximated = eigensystem(Matrix::from_rows(
      {{approximate(Numeric{0.5}), number(1), number(0)}, {number(0), number(1), number(0)},
       {number(0), number(0), number(2)}}));
  check(approximated.pairs.empty() && is_failure(approximated.failure),
        "SLD-01 barreira: valor aproximado NS-05 permanece ausência estruturada");
}

// Registros SLD-01 agrupados para manter o corpo de main abaixo do teto de linhas.
void register_sld01_scenarios() {
  scenario("sld01_cubico_split_racional", test_sld01_cubico_split_racional);
  scenario("sld01_jordan_defeituoso", test_sld01_jordan_defeituoso);
  scenario("sld01_bloco_simetrico_mix", test_sld01_bloco_simetrico_mix);
  scenario("sld01_radical_residuo_quadratico", test_sld01_radical_residuo_quadratico);
  scenario("sld01_bicuadratica_e_multiplicidade", test_sld01_bicuadratica_e_multiplicidade);
  scenario("sld01_ferrari_quartico_real", test_sld01_ferrari_quartico_real);
  scenario("sld01_ausencias_honestas", test_sld01_ausencias_honestas);
}

// Registros SLD-05+SLD-01+MAT-04 juntos: mantém main() dentro do teto de linhas (edição mínima).
void register_sld05_and_sld01_scenarios() {
  register_sld05_scenarios();
  register_sld01_scenarios();
  scenario("mat04_familia_publicada", test_mat04_familia_publicada);
  scenario("mat04_lu_cheia_condicional", test_mat04_lu_cheia_condicional);
  scenario("mat04_adversariais_ausentes", test_mat04_adversariais_ausentes);
  // BUG-12 (LIN-RECT-UB): fronteira retangular do caminho linear — mesma família de decisões.
  scenario("linear_solve_retangular_rejeitado", test_linear_solve_retangular_rejeitado);
}

// ---------------------------------------------------------------------------
// ROAD-002/SYM-005: matmul faz fold canônico estrutural (identidade/zero/unidade e
// racionais exatos). Esperado construído INDEPENDENTEMENTE por definição (A·I = A,
// produtos diagonais célula a célula, colunas nulas ⇒ 0); módulo 100% racional EXATO.
void test_matmul_fold_simbolicos_road002() {
  const Matrix a = Matrix::from_rows({{symbol("a"), number(2)}, {number(3), symbol("b")}});
  const Matrix ai = matmul(a, Matrix::identity(2));
  check(expr_equal(ai.at(1, 1), symbol("a")) && expr_equal(ai.at(2, 2), symbol("b")),
        "R1: A·I preserva entradas simbólicas colapsadas (sem add(x*1,y*0))");
  check(expr_equal(ai.at(1, 2), number(2)) && expr_equal(ai.at(2, 1), number(3)),
        "R2: A·I preserva entradas numéricas exatas");
  const Matrix ia = matmul(Matrix::identity(2), a);
  check(expr_equal(ia.at(1, 1), symbol("a")) && expr_equal(ia.at(2, 2), symbol("b")),
        "R3: I·A também colapsa (identidade dos dois lados)");
  const Matrix compound = Matrix::from_rows({{X() + Y()}});
  const Matrix cp = matmul(compound, Matrix::identity(1));
  check(expr_equal(cp.at(1, 1), X() + Y()),
        "R4: entrada composta (x+y)·1 permanece a entrada — fator unidade cai");
}

void test_matmul_fold_zero_diagonal_road002() {
  const Matrix zeros = Matrix::from_rows({{number(0), number(0)}, {number(0), number(0)}});
  const Matrix a = Matrix::from_rows({{X(), number(2)}, {number(3), Y()}});
  const Matrix az = matmul(a, zeros);
  check(expr_equal(az.at(1, 1), number(0)) && expr_equal(az.at(2, 2), number(0)) &&
            expr_equal(az.at(1, 2), number(0)) && expr_equal(az.at(2, 1), number(0)),
        "R5: coluna nula ⇒ todas as entradas colapsam para o racional 0 EXATO");
  const Matrix d1 = Matrix::from_rows({{symbol("p"), number(0)}, {number(0), symbol("q")}});
  const Matrix d2 = Matrix::from_rows({{symbol("r"), number(0)}, {number(0), symbol("s")}});
  const Matrix dd = matmul(d1, d2);
  check(expr_equal(dd.at(1, 1), mul({symbol("p"), symbol("r")})) &&
            expr_equal(dd.at(2, 2), mul({symbol("q"), symbol("s")})),
        "R6: diagonal × diagonal = produto escalar por célula (termos zero caem)");
  check(expr_equal(dd.at(1, 2), number(0)) && expr_equal(dd.at(2, 1), number(0)),
        "R7: fora da diagonal colapsa para 0 (todos os termos são zero)");
  const Matrix numeric = matmul(sample_2x2(), Matrix::identity(2));
  check(expr_equal(numeric.at(1, 1), number(1)) && expr_equal(numeric.at(1, 2), number(2)) &&
            expr_equal(numeric.at(2, 1), number(3)) && expr_equal(numeric.at(2, 2), number(4)),
        "R8: matriz racional · I mantém os racionais EXATOS (sem AST solta)");
}

// Agrupador de cenarios solver/Golden-GR (bloco contiguo movido para caber no teto de 30 linhas
// da funcao-suite sem perder ordem nem nomes — padrao register_* ja usado nos lotes MAT/SLD).
void register_solver_gr_scenarios() {
  scenario("solver_linear_e_quadraticas", test_solver_linear_e_quadraticas);
  scenario("solver_goldens_algebra_old", test_solver_goldens_algebra_old);
  scenario("solver_raizes_simbolicas_e_complexas", test_solver_raizes_simbolicas_e_complexas);
  scenario("solver_graus_superiores_e_gaps", test_solver_graus_superiores_e_gaps);
  scenario("solver_sistemas_lineares_mult", test_solver_sistemas_lineares_multipllos);
  scenario("projecoes_solve_values_instance_reduce", test_projecoes_solve_values_instance_reduce);
  scenario("gr_f8_unicidade_so_com_calculo", test_gr_f8_unicidade_so_com_calculo);
  scenario("gr_f8_solucao_zera_equacao_via_substitute", test_gr_f8_solucao_zera_equacao_via_substitute);
  scenario("gr_f9_ponte_matrix_expression_fixado", test_gr_f9_ponte_matrix_expression_fixado);
}

// [ROAD-007] Determinante SIMBOLICO: entradas polynomializaveis viram CanonPoly e o det fecha
// pela mesma verdade aritmetica dos cofatores (mat03_det). Esperado por OUTRO meio:
// (i) formula ad-bc escrita a mao; (ii) substituicao EXATA de racionais conferida contra
// Bareiss racional (algoritmos distintos, mesmo resultado — sem float).
void test_determinante_simbolico_road007() {
  const Matrix abcd = Matrix::from_rows({{symbol("a"), symbol("b")}, {symbol("c"), symbol("d")}});
  const DetResult geral = determinant(abcd);
  const Expression formula = make_add({make_mul({symbol("a"), symbol("d")}),
                                       make_mul({number(-1), symbol("b"), symbol("c")})});
  check(geral.failure == FailureKind::None && expr_equal(expand(geral.value), expand(formula)),
        "GOLDEN det[[a,b],[c,d]] = a·d − b·c EXATO (cofator canonico, ROAD-007)");
  const Matrix diag_x = Matrix::from_rows({{X(), number(1)}, {number(0), X()}});
  const DetResult polinomial = determinant(diag_x);
  check(polinomial.failure == FailureKind::None &&
            expr_equal(expand(polinomial.value), expand(make_pow(X(), number(2)))),
        "det[[x,1],[0,x]] = x^2 EXATO (entradas polinomiais, nao só symbols)");
  const DetResult singular = determinant(Matrix::from_rows({{X(), X()}, {X(), X()}}));
  check(singular.failure == FailureKind::None && expr_equal(singular.value, number(0)),
        "det[[x,x],[x,x]] = 0 PROVADO (canon zero renderiza 0 exato)");
}

void test_determinante_simbolico_conferencia_bareiss() {
  // numeric-evidence (substituicao exata): cada avaliacao rational do det simbolico deve
  // coincidir com o Bareiss racional da matriz substituida — dois algoritmos independentes.
  const Matrix abcd = Matrix::from_rows({{symbol("a"), symbol("b")}, {symbol("c"), symbol("d")}});
  const DetResult simbolico = determinant(abcd);
  struct Ponto { long long an, bd, cn, dd; };
  const std::vector<Ponto> pontos = {{3, 5, 7, 2}, {-1, 4, 6, 0}, {1, 3, 2, 5}};
  bool tudo = simbolico.failure == FailureKind::None;
  for (const Ponto& p : pontos) {
    Expression avaliado = simbolico.value;
    avaliado = subst_expr(avaliado, symbol("a"), number(p.an));
    avaliado = subst_expr(avaliado, symbol("b"), number(p.bd));
    avaliado = subst_expr(avaliado, symbol("c"), number(p.cn));
    avaliado = subst_expr(avaliado, symbol("d"), number(p.dd));
    const Matrix concreta = Matrix::from_rows(
        {{number(p.an), number(p.bd)}, {number(p.cn), number(p.dd)}});
    const DetResult bareiss = determinant(concreta);
    tudo = tudo && expr_equal(expand(avaliado), bareiss.value);
  }
  check(tudo, "det simbolico avaliado em 3 pontos racionais EXATOS == Bareiss (outro meio)");
}

void test_determinante_simbolico_recusas() {
  // Ausencia honesta tipada: fora do dominio polynomializavel ou acima do teto declarado.
  const DetResult radical = determinant(Matrix::from_rows({{sqrt(X())}}));
  check(radical.value.is_null() && radical.failure == FailureKind::NotSupported,
        "entrada sqrt(x) NAO polynomializavel: ausencia NotSupported (sem fabricar raiz)");
  const Matrix quatro = Matrix::from_rows(
      {{symbol("w"), number(1), number(0), number(0)}, {number(0), symbol("w"), number(1), number(0)},
       {number(0), number(0), symbol("w"), number(1)}, {number(1), number(0), number(0), symbol("w")}});
  const DetResult grande = determinant(quatro);
  check(grande.value.is_null() && grande.failure == FailureKind::NotSupported,
        "dim 4 acima do teto kMat03MaxDim=3: ausencia honesta documentada (custo combinatorio)");
  EXPECT_REJECT(determinant(Matrix::from_rows({{symbol("a"), symbol("b")}, {symbol("c")}})),
                "simbolico continua exigindo matriz QUADRADA (reject nomeado)");
}

void register_determinante_simbolico_scenarios() {
  scenario("determinante_simbolico_road007", test_determinante_simbolico_road007);
  scenario("determinante_simbolico_conferencia_bareiss", test_determinante_simbolico_conferencia_bareiss);
  scenario("determinante_simbolico_recusas", test_determinante_simbolico_recusas);
}

}  // namespace

namespace {

// ---------------------------------------------------------------------------
// [DEC-48 censo #1] Aritmetica aditiva/escalar publica + COMUTADOR.
// Esperados INDEPENDENTES [exact]: aritmetica racional/inteira calculada a mao (ver
// tmp/exec-linalg-arith/REPORT.md); nunca derivada da saida do codigo sob teste. O matmul nao
// se verifica (MAT-NOTA docs/TODO.md): o oraculo aqui e aritmética separada + controles
// discriminantes por caso (uma publicacao errada troca valores concretos e fica vermelha).
Matrix eval_at(const Matrix& matrix,
               const std::vector<std::pair<Expression, Expression>>& substituicoes) {
  std::vector<Vector> linhas;
  for (long long linha = 1; linha <= matrix.rows(); ++linha) {
    Vector valores;
    for (long long coluna = 1; coluna <= matrix.cols(); ++coluna) {
      Expression valor = matrix.at(linha, coluna);
      for (const auto& par : substituicoes) valor = subst_expr(valor, par.first, par.second);
      valores.push_back(expand(valor));
    }
    linhas.push_back(valores);
  }
  return Matrix::from_rows(linhas);
}

Matrix eval_xy(const Matrix& matrix, long long valor_x, long long valor_y) {
  return eval_at(matrix, {{X(), number(valor_x)}, {Y(), number(valor_y)}});
}
void test_dec48_soma_sub_exatos() {
  const Matrix a = sample_2x2();   // [[1,2],[3,4]]
  const Matrix b = Matrix::from_rows({{number(5), number(6)}, {number(7), number(8)}});
  const Matrix sum_expected = Matrix::from_rows(
      {{number(6), number(8)}, {number(10), number(12)}});              // (1+5,2+6;3+7,4+8) a mao
  const Matrix sub_expected = Matrix::from_rows(
      {{number(-4), number(-4)}, {number(-4), number(-4)}});            // (1-5;...) a mao
  check(matrices_equal(matrix_add(a, b), sum_expected), "A+B EXATO [exact] (esperado a mao)");
  check(matrices_equal(matrix_sub(a, b), sub_expected), "A-B EXATO [exact] (esperado a mao)");
  check(!matrices_equal(matrix_add(a, b), a),
        "controle discriminante: soma ≠ lhs — largar o lado direito ficaria vermelho");
  check(matrices_equal(matrix_add(b, a), sum_expected), "soma e comutativa em operandos exatos");
  check(a.at(1, 1) == number(1) && b.at(2, 2) == number(8),
        "C1: argumentos permanecem intactos (imutabilidade)");
}

void test_dec48_fold_e_escalar() {
  const Matrix diagonal_simbolica =
      Matrix::from_rows({{X(), number(0)}, {number(0), Y()}});
  const Matrix complementar =
      Matrix::from_rows({{number(0), number(0)}, {number(1), number(1)}});
  const Matrix folded = matrix_add(diagonal_simbolica, complementar);
  check(expr_equal(folded.at(1, 1), X()) && expr_equal(folded.at(2, 1), number(1)),
        "fold definicional (política ROAD-002): zero some definicionalmente (x+0→x, 0+1→1)");
  check(expr_equal(folded.at(1, 2), number(0)), "0+0 permanece number(0) (nao colapsa para ausente)");
  check(matrices_equal(eval_xy(folded, 3, 4),
            Matrix::from_rows({{number(3), number(0)}, {number(1), number(5)}})),
        "fold avaliado em x=3,y=4 = [[3,0],[1,5]] [exact]: y+1→5 medido a mao");
  const Matrix escalada = matrix_scale(number(3), sample_2x2());
  check(matrices_equal(escalada, Matrix::from_rows(
            {{number(3), number(6)}, {number(9), number(12)}})),
        "3·[[1,2],[3,4]]=[[3,6],[9,12]] EXATO [exact] (esperado a mao)");
  const Matrix anulada = matrix_scale(number(0), diagonal_simbolica);
  check(anulada.at(1, 1) == number(0) && anulada.at(2, 2) == number(0),
        "escalar ZERO anula toda a matriz simbólica para number(0)");
  check(matrices_equal(matrix_scale(number(1), sample_2x2()), sample_2x2()),
        "escalar UM preserva entradas estruturalmente");
}


void test_dec48_negacao_e_escalar_simbolico() {
  const Matrix mista = Matrix::from_rows({{number(1), number(-2)}, {number(0), number(3)}});
  check(matrices_equal(matrix_negate(mista),
            Matrix::from_rows({{number(-1), number(2)}, {number(0), number(-3)}})),
        "-(mista) EXATO [exact]: sinais trocados entrada a entrada (esperado a mao)");
  check(matrices_equal(matrix_negate(matrix_negate(mista)), mista),
        "--A = A (controle: negação unica sem inversao ficaria vermelho)");
  const Matrix diagonal = Matrix::from_rows({{X(), number(0)}, {number(0), Y()}});
  const Matrix escalada_simbolica = matrix_scale(symbol("k"), diagonal);
  const Matrix concretizada = eval_at(
      escalada_simbolica, {{symbol("k"), number(3)}, {X(), number(3)}, {Y(), number(4)}});
  check(matrices_equal(concretizada,
            Matrix::from_rows({{number(9), number(0)}, {number(0), number(12)}})),
        "k·diag(x,y) avaliado em k=3,x=3,y=4 = diag(9,12) [exact] (3·3 e 3·4 medidos a mao)");
}

void test_dec48_commutator_par_medido() {
  const Matrix a = sample_2x2();   // [[1,2],[3,4]]
  const Matrix b = Matrix::from_rows({{number(0), number(1)}, {number(0), number(0)}});
  const Matrix ab = matmul(a, b);  // medido a mao: [[0,1],[0,3]]
  const Matrix ba = matmul(b, a);  // medido a mao: [[3,4],[0,0]]
  check(ab.at(1, 2) == number(1) && ba.at(1, 2) == number(4),
        "[DEC-48] par AB≠BA MEDIDO: (AB)12=1 contra (BA)12=4 — valores concretos distintos");
  check(matrices_equal(commutator(a, b),
            Matrix::from_rows({{number(-3), number(-3)}, {number(0), number(3)}})),
        "[exact] [A,B]=AB−BA=[[-3,-3],[0,3]] — cada entrada medida a mao, nunca presumida");
  check(expr_equal(expand(trace(commutator(a, b))), number(0)),
        "tr([A,B])=0 apos expand (trace legado nao folda; MAT-NOTA) — segundo oraculo independente");
  check(matrices_equal(commutator(b, a),
            Matrix::from_rows({{number(3), number(3)}, {number(0), number(-3)}})),
        "[exact] [B,A]=-[A,B] medido: sinal inverte entrada a entrada");
}

void test_dec48_commutator_simbolico() {
  const Matrix a = Matrix::from_rows({{X(), number(0)}, {number(0), Y()}});
  const Matrix b = Matrix::from_rows({{number(0), number(1)}, {number(1), number(0)}});
  const Matrix c = commutator(a, b);
  // Medido a mao: AB=[[0,x],[y,0]], BA=[[0,0],[x,0]] ⇒ [A,B]=[[0,x-y],[y-x,0]].
  check(c.at(1, 2) != number(0),
        "controle discriminante: (1,2)≠0 — publicar BA no lugar de AB ficaria vermelho");
  check(matrices_equal(eval_xy(c, 5, 2),
            Matrix::from_rows({{number(0), number(3)}, {number(-3), number(0)}})),
        "[exact] [A,B] em x=5,y=2 = [[0,3],[-3,0]] (substituicao independente)");
  check(matrices_equal(eval_xy(c, 1, 4),
            Matrix::from_rows({{number(0), number(-3)}, {number(3), number(0)}})),
        "[exact] [A,B] em x=1,y=4 = [[0,-3],[3,0]] — segundo ponto, anti-ponto-fixo");
}

void test_dec48_recusas_nomeadas() {
  const Matrix dois_por_tres =
      Matrix::from_rows({{number(1), number(2), number(3)}, {number(4), number(5), number(6)}});
  const Matrix tres_por_dois =
      Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}, {number(5), number(6)}});
  EXPECT_REJECT(matrix_add(dois_por_tres, tres_por_dois),
                "[DEC-48] formas transpose 2x3+3x2 RECUSAM — dimensao errada nunca publica");
  EXPECT_REJECT(matrix_add(sample_2x2(), dois_por_tres),
                "[DEC-48] mesmas linhas mas colunas diferentes RECUSA");
  EXPECT_REJECT(commutator(dois_por_tres, sample_2x2()),
                "[DEC-48] comutador exige lado QUADRADO (esquerdo 2x3 recusa)");
  EXPECT_REJECT(commutator(sample_2x2(), Matrix::identity(3)),
                "[DEC-48] comutador de ordens quadradas diferentes RECUSA");
  EXPECT_REJECT(matrix_scale(Expression{}, sample_2x2()),
                "[DEC-48] escalar ausente RECUSA em vez de publicar nulo calado");
}

void test_dec48_bordas() {
  const Matrix cinco_um_por_um = Matrix::from_rows({{number(5)}});
  const Matrix sete_um_por_um = Matrix::from_rows({{number(7)}});
  check(matrix_add(cinco_um_por_um, sete_um_por_um).at(1, 1) == number(12),
        "borda 1x1: 5+7=12 [exact]");
  check(matrices_equal(commutator(cinco_um_por_um, sete_um_por_um),
            Matrix::from_rows({{number(0)}})),
        "comutador 1x1 e sempre [[0]] — escalares comutam (medido: 35-35)");
  const Matrix linha = Matrix::from_rows({{number(1), number(2), number(3)}});
  check(matrices_equal(matrix_scale(number(2), linha),
            Matrix::from_rows({{number(2), number(4), number(6)}})),
        "borda 1xN: 2·[1,2,3]=[2,4,6] [exact]");
  const Matrix vazia;
  check(matrix_add(vazia, vazia).empty() && matrix_add(vazia, vazia).rows() == 0,
        "0x0 ⊕ 0x0 = 0x0 — forma definida, nao ausencia colapsada");
  EXPECT_REJECT(matrix_add(vazia, sample_2x2()),
                "[DEC-48] 0x0 contra 2x2 e divergencia de forma: RECUSA");
}

void register_dec48_arith_scenarios() {
  scenario("dec48_soma_sub_exatos", test_dec48_soma_sub_exatos);
  scenario("dec48_fold_e_escalar", test_dec48_fold_e_escalar);
  scenario("dec48_negacao_e_escalar_simbolico", test_dec48_negacao_e_escalar_simbolico);
  scenario("dec48_commutator_par_medido", test_dec48_commutator_par_medido);
  scenario("dec48_commutator_simbolico", test_dec48_commutator_simbolico);
  scenario("dec48_recusas_nomeadas", test_dec48_recusas_nomeadas);
  scenario("dec48_bordas", test_dec48_bordas);
}

}  // namespace
static int symmath_suite_linalg() {
  std::cout << "SymMath " << symmath_version() << " — modulo linalg\n";
  scenario("matriz_por_valor", test_matriz_por_valor);
  scenario("matriz_operacoes", test_matriz_operacoes);
  scenario("ponte_ast", test_ponte_ast);
  scenario("determinante_pequeno", test_determinante_pequeno);
  scenario("determinante_fracoes_bareiss", test_determinante_fracoes_e_bareiss);
  scenario("sistema_unico_3x3", test_sistema_unico_3x3);
  scenario("sistemas_fracoes_e_infinito", test_sistemas_fracoes_e_infinito);
  scenario("sistema_inconsistente", test_sistema_inconsistente);
  scenario("inversao_round_trip", test_inversao_round_trip);
  scenario("inversao_singular_e_potencias", test_inversao_singular_e_potencias);
  scenario("row_reduce_e_lu", test_row_reduce_e_lu);
  scenario("zero_test_e_arrays", test_zero_test_e_arrays);
  scenario("polinomio_caracteristico", test_polynomial_caracteristico);
  scenario("shc097_recusas_nomeadas", test_shc097_recusas_nomeadas);
  scenario("shc097_vizinhos_verdes_e_invariante", test_shc097_vizinhos_verdes_e_invariante);
  scenario("autovalores_irracionais", test_autovalores_irracionais);
  scenario("autovalores_racionais_e_gap", test_autovalores_racionais_e_gap);
  scenario("shc210_pure_power_walls", test_shc210_pure_power_walls_close);   // [SHC-210]
  scenario("shc210_controls_identical", test_shc210_controls_stay_identical);  // [SHC-210]
  register_solver_gr_scenarios();
  scenario("matmul_fold_simbolicos_road002", test_matmul_fold_simbolicos_road002);
  scenario("matmul_fold_zero_diagonal_road002", test_matmul_fold_zero_diagonal_road002);
  register_determinante_simbolico_scenarios();
  register_mat01_scenarios();
  register_mat05_scenarios();
  register_mat03_scenarios();
  register_sld05_and_sld01_scenarios();
  register_dec48_arith_scenarios();
  return report("linalg valida");
}

SYM_MATH_REGISTER("linalg", "linalg", symmath_suite_linalg)
