// Módulo linalg: matriz exata por valor, sistemas lineares, autovalores e programação linear.
// Tudo com motivo estruturado: singularidade provada ≠ palpite.
#include "../harness.hpp"

#include <optional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Matrix sample_2x2() {
  return Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}});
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
  check(product.size() == 2 && !product[0].is_null(), "matvec devolve vetor de Expressões");
  check(!dot(column, column).is_null(), "produto interno é Expressão, não double solto");
  EXPECT_REJECT(Matrix::from_rows({{number(1), number(2)}, {number(3)}}),
                "linhas de comprimentos diferentes não formam matriz");
}

void test_ponte_ast() {
  const Expression bridged = to_expression(sample_2x2());
  check(is_list(bridged), "matriz vira List aninhada — tipo já existente no núcleo");
  check(try_matrix(bridged).has_value(), "ponte reversível");
  check(!try_matrix(X()).has_value(), "expressão comum NÃO é matriz (sem coerção mágica)");
}

void test_sistemas_lineares() {
  const LinearSolution solution = linear_solve(sample_2x2(), Vector{number(1), number(0)});
  check(solution.consistency == Consistency::Unknown && is_failure(solution.failure),
        "stub reporta UNKNOWN com motivo — nunca uma solução inventada");
  check(solution.particular.empty(), "solução particular vazia quando não resolvido");
  check(solution.rank == 0, "rank zero até haver eliminação real (sem alegação estrutural)");
  const RowReduceResult reduced = row_reduce(sample_2x2());
  check(is_failure(reduced.failure), "row_reduce declara ausência de implementação");
  const DetResult det = determinant(sample_2x2());
  check(is_failure(det.failure) && det.value.is_null(), "determinante não finge Bareiss ainda");
  const InverseResult inv = inverse(Matrix::diagonal(Vector{number(0)}));
  check(is_failure(inv.failure), "inversão declara ausência (singularidade real virá depois)");
}

void test_zero_test_e_arrays() {
  check(default_zero_test(number(0)) == ZeroKind::Zero, "racional zero é PROVA de zero");
  check(default_zero_test(number(7)) == ZeroKind::NonZero, "racional não-zero também");
  check(default_zero_test(X()) == ZeroKind::Unknown, "expressão genérica é desconhecida, não suposição");
  check(std::string(zero_kind_name(ZeroKind::Unknown)) != "", "kind nomeável para diagnóstico");
  const LinearSystem arrays = coefficient_arrays({cond_equal(add({X(), Y()}), number(0))}, {X(), Y()});
  check(arrays.a.rows() >= 1 || is_failure(arrays.failure),
        "equações lineares viram arrays OU declaram ausência");
}

void test_autovalores_e_lp() {
  const EigenResult eigen = eigensystem(sample_2x2());
  check(eigen.pairs.empty() && is_failure(eigen.failure), "autovalores vazios com motivo explícito");
  check(characteristic_polynomial(sample_2x2(), X()).is_null(),
        "polinômio característico ausente até haver implementação");
  LinearProgram program;
  program.cost = Vector{number(1), number(1)};
  const LpResult lp = linear_programming(program);
  check(lp.status == LpStatus::Unknown && is_failure(lp.failure), "LP reporta UNKNOWN + motivo");
  check(std::string(lp_status_name(LpStatus::Unbounded)) == "unbounded", "status de LP diagnosticável");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo linalg\n";
  scenario("matriz-por-valor", test_matriz_por_valor);
  scenario("matriz-operacoes", test_matriz_operacoes);
  scenario("ponte-ast", test_ponte_ast);
  scenario("sistemas-lineares", test_sistemas_lineares);
  scenario("zero-test-e-arrays", test_zero_test_e_arrays);
  scenario("autovalores-e-lp", test_autovalores_e_lp);
  return report("linalg valida");
}