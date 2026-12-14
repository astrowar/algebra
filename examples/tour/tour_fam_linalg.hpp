// Seções da família "linalg" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_LINALG_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_LINALG_HPP

#include "tour_out.hpp"

namespace {

void sec_linalg_sistemas() {
  section("linalg — solve linear com RANK/CONSISTENCIA, inversa PARAMETRICA (MAT-03)");
  const LinearSolution sol = linear_solve(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}), {number(5), number(10)});
  std::string linha = "  linear_solve   => rank=" + std::to_string(sol.rank) + " unica=" + yes_no(sol.unique()) +
                      " consist=" + consistency_name(sol.consistency) + " particular=";
  for (const Expression& v : sol.particular) linha += format(v) + " ";
  say(linha + "falta=" + failure_kind_name(sol.failure));
  const Matrix param = Matrix::from_rows({{x, number(1)}, {number(1), x}});
  const LinearSolution cond = linear_solve(param, {number(1), number(0)});
  say("  parametrico    => consist=" + std::string(consistency_name(cond.consistency)) + " cond=" + format(cond.conditions));
  const InverseResult inversa = inverse(param);
  say("  inverse        => status=" + std::string(matrix_status_name(inversa.status)) + " cond=" + format(inversa.conditions) +
      " (det≠0 entra como premissa publica, MAT-03)");
  const InverseResult singular = inverse(Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}}));
  say("  inverse sing.  => status=" + std::string(matrix_status_name(singular.status)) + " falta=" + std::string(failure_kind_name(singular.failure)));
}

void sec_linalg_determinantes() {
  // continua a mesma sessao: matriz parametrica do bloco anterior
  const Matrix param = Matrix::from_rows({{x, number(1)}, {number(1), x}});
  const DetResult numerica = determinant(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}));
  const DetResult simbolica = determinant(param);
  say("  determinant    => numerica=" + format(numerica.value) + " | simbolica: falta=" +
      std::string(failure_kind_name(simbolica.failure)) + " (ausencia honesta, sem fabricar x^2-1)");
  const RowReduceResult rref = row_reduce(Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}}));
  say("  row_reduce     => pivots=" + std::to_string(rref.pivot_columns.size()) + " rref=" + format(to_expression(rref.rref)));
  const LUFactors lu = lu_factor(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}));
  const LinearSolution resolvido = lu_solve(lu, {number(5), number(10)});
  say("  lu             => L=" + format(to_expression(lu.lower)) + " U=" + format(to_expression(lu.upper)) +
      " resolve=" + (resolvido.particular.empty() ? "?" : format(resolvido.particular[0]) + " " + format(resolvido.particular[1])));
  const LinearSystem arrays = coefficient_arrays({x * y + number(1), x - y}, {x, y});
  say("  coeff_arrays   => A=" + format(to_expression(arrays.a)) + " falta=" + std::string(failure_kind_name(arrays.failure)) +
      " (xy+1 NAO e linear: recusa TIPADA, correta)" +
      " roundtrip_try_matrix=" + yes_no(try_matrix(to_expression(param)).has_value()));
}
// saída real:
//   linear_solve   => rank=2 unica=sim consist=consistent particular=1 3 falta=none
//   parametrico    => consist=consistent cond=!=(add(pow(x,2),-1),0)
//   inverse        => status=conditionally-invertible cond=!=(add(pow(x,2),-1),0) (det≠0 entra como premissa publica, MAT-03)
//   inverse sing.  => status=singular falta=none
//   determinant    => numerica=5 | simbolica: falta=not-supported (ausencia honesta, sem fabricar x^2-1)
//   row_reduce     => pivots=1 rref=list(list(1,2),list(0,0))
//   lu             => L=list(list(1,0),list(1/2,1)) U=list(list(2,1),list(0,5/2)) resolve=1 3
//   coeff_arrays   => A=<null> falta=invalid-argument (xy+1 NAO e linear: recusa TIPADA, correta) roundtrip_try_matrix=sim

void sec_matmul_valores() {
  section("matrizes como valores — matmul/trace/dot/matvec/bloco/indice base-1");
  const Matrix m = Matrix::from_rows({{x, number(2)}, {number(3), y}});
  say("  shape          => " + std::to_string(m.rows()) + "x" + std::to_string(m.cols()) +
      " at(1,1)=" + format(m.at(1, 1)) + " try_at(9,9)?=" + yes_no(m.try_at(9, 9).has_value()));
  say("  trace/dot      => " + format(trace(m)) + " | " + format(dot({x, y}, {number(2), number(3)})));
  say("  matvec/bloco   => " + format(matvec(m, {number(1), number(1)})[0]) + " | " + format(m.block(span(1, 1), all()).at(1, 1)));
  say("  identidade pow => " + format(matrix_power(Matrix::identity(2), 3).at(1, 1)) +
      " matmul I mantem forma (sem colapso silencioso)");
  say("  produto I      => " + format(matmul(m, Matrix::identity(2)).at(1, 1)) + " (dump fiel: matmul NAO colapsa a identidade nem soma x*1+2*0)");
}
// saída real:
//   shape          => 2x2 at(1,1)=x try_at(9,9)?=nao
//   trace/dot      => add(x,y) | add(mul(x,2),mul(y,3))
//   matvec/bloco   => add(mul(x,1),mul(2,1)) | x
//   identidade pow => add(mul(add(mul(1,1),mul(0,0)),add(mul(1,1),mul(0,0))),mul(add(mul(1,0),mul(0,1)),add(mul(0,1),mul(1,0)))) matmul I mantem forma (sem colapso silencioso)
//   produto I      => add(mul(x,1),mul(2,0)) (dump fiel: matmul NAO colapsa a identidade nem soma x*1+2*0)

void sec_espectro_lp() {
  section("eigen + LP — charpoly, RootOf p/ Auto, simplex MAT-01/02");
  const EigenResult simetrica = eigensystem(Matrix::from_rows({{number(2), number(1)}, {number(1), number(2)}}));
  std::string linha = "  eigen simetrico => pares=" + std::to_string(simetrica.pairs.size()) +
                      " falta=" + failure_kind_name(simetrica.failure);
  for (const Eigenpair& par : simetrica.pairs)
    linha += " [val=" + format(par.value) + " mult=" + std::to_string(par.algebraic_multiplicity) + "]";
  say(linha);
  say("  charpoly num   => " + format(characteristic_polynomial(Matrix::from_rows({{number(2), number(1)}, {number(1), number(2)}}), symbol("lambda"))));
  // rotacao 90°: autovalores ±i exigem radicals/RootOf — SLD em aksiomas reais; aqui sai i exato.
  const EigenResult rotacao = eigensystem(Matrix::from_rows({{number(0), number(-1)}, {number(1), number(0)}}));
  std::string rotulos = "  eigen rotacao  => ";
  for (const Eigenpair& par : rotacao.pairs) rotulos += format(par.value) + " ";
  say(rotulos + "falta=" + failure_kind_name(rotacao.failure) + " (±i exatos em ClosedForm default)");
}

void sec_lp_simplex() {
  LinearProgram programa;
  programa.cost = {number(-3), number(-2)};
  programa.constraints = Matrix::from_rows({{number(1), number(1)}, {number(1), number(0)}, {number(0), number(1)}});
  programa.rhs = {number(4), number(3), number(2)};
  programa.senses = {ConstraintSense::AtMost, ConstraintSense::AtMost, ConstraintSense::AtMost};
  const LpResult lp = linear_programming(programa);
  std::string linha = std::string("  simplex        => status=") + lp_status_name(lp.status) + " obj=" + format(lp.objective) + " sol=";
  for (const Expression& v : lp.solution) linha += format(v) + " ";
  say(linha + "falta=" + failure_kind_name(lp.failure) + " (max 3x+2y s.t. x+y<=4)");
}
// saída real:
//   eigen simetrico => pares=2 falta=none [val=1 mult=1] [val=3 mult=1]
//   charpoly num   => add(mul(add(mul(1,lambda),-4),lambda),3)
//   eigen rotacao  => 0+1i 0-1i falta=none (±i exatos em ClosedForm default)
//   simplex        => status=optimal obj=-11 sol=3 1 falta=none (max 3x+2y s.t. x+y<=4)

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_LINALG_HPP
