// Programacao linear EXATA por simplex em aritmética racional (lp_detail.hpp).
// Ver include/symmath/linalg/linear_programming.hpp: sentido por enum, dominios explicitos no
// tipo e status Optimal/Infeasible/Unbounded em vez de valor mudo.
//
// Convencao documentada: o custo é MINIMIZADO (convencao LinearProgramming da Wolfram).
// Escopo fechado desta unidade: assume_nonnegative = true e bounds vazias; qualquer outra
// combinacao vira ausencia estruturada (NotSupported), nunca um algoritmo inventado fora do escopo.
#include "symmath/linalg/linear_programming.hpp"

#include <string>

#include "internal/poly_canon.hpp"
#include "linalg/lp_detail.hpp"
#include "linalg/rat_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

LpResult unsupported(const char* reason) {
  LpResult result;
  result.status = LpStatus::Unknown;
  result.failure = FailureKind::NotSupported;   // motivo explicito: nada de "otimo" silencioso
  (void)reason;
  return result;
}

bool program_is_rational(const LinearProgram& program) {
  return detail::try_rational_vector(program.cost) && detail::try_rational_grid(program.constraints)
         && detail::try_rational_vector(program.rhs);
}

LpResult trivial_no_constraints(const Vector& cost, const detail::RatVec& values) {
  LpResult result;
  bool unbounded_direction = false;
  for (const Rational& entry : values)
    if (entry.is_negative()) unbounded_direction = true;
  result.status = unbounded_direction ? LpStatus::Unbounded : LpStatus::Optimal;
  if (!unbounded_direction) result.objective = canon_rat_expr(Rational{});
  result.failure = FailureKind::None;
  (void)cost;
  return result;
}

LpResult assemble_optimal(const detail::SimplexTableau& tableau, const detail::RatVec& cost) {
  LpResult result;
  const auto solution = detail::read_solution(tableau);
  if (!solution) return unsupported("leitura da base final falhou");
  result.solution = detail::grid_to_vector(*solution);
  result.objective = canon_rat_expr(detail::evaluate_objective(tableau, cost));
  result.status = LpStatus::Optimal;
  result.failure = FailureKind::None;
  return result;
}

// Soma das artificiais basais na base final da fase 1: > 0 é PROVA de_infeasibilidade.
Rational residual_artificials(const detail::SimplexTableau& tableau) {
  Rational total;
  for (std::size_t row = 0; row < tableau.rows.size(); ++row)
    if (tableau.basis[row] >= tableau.first_artificial)
      total = canon_rat_add(total, tableau.rows[row].back());
  return total;
}

LpResult solve_two_phase(const LinearProgram& program, const detail::RatGrid& matrix,
                         const detail::RatVec& rhs, const detail::RatVec& cost) {
  detail::SimplexTableau tableau = detail::build_standard_form(matrix, rhs, program.senses);
  const std::size_t width = tableau.rows.empty() ? 0 : tableau.rows[0].size();
  detail::RatVec phase_one(width, Rational{});
  for (std::size_t column = tableau.first_artificial; column < width; ++column)
    phase_one[column] = Rational{1};   // fase 1: minimizar a soma das artificiais
  if (detail::run_simplex(tableau, phase_one) != detail::LpOutcome::Optimal)
    return unsupported("fase 1 nao concluiu (imprevisto: objetivo limitado inferiormente por 0)");
  if (!residual_artificials(tableau).is_zero()) {
    LpResult result;
    result.status = LpStatus::Infeasible;   // prova: nenhuma base sem artificiais positivas
    result.failure = FailureKind::None;
    return result;
  }
  detail::remove_artificials(tableau);
  detail::RatVec phase_two(width, Rational{});
  for (std::size_t index = 0; index < cost.size(); ++index) phase_two[index] = cost[index];
  const detail::LpOutcome second = detail::run_simplex(tableau, phase_two);
  if (second == detail::LpOutcome::Unbounded) {
    LpResult result;
    result.status = LpStatus::Unbounded;   // provado pela coluna melhorante sem limite
    result.failure = FailureKind::None;
    return result;
  }
  return assemble_optimal(tableau, cost);
}

}  // namespace

const char* constraint_sense_name(ConstraintSense sense) {
  switch (sense) {
    case ConstraintSense::AtLeast: return "at-least";
    case ConstraintSense::Equal: return "equal";
    case ConstraintSense::AtMost: return "at-most";
  }
  return "?";
}

const char* lp_status_name(LpStatus status) {
  switch (status) {
    case LpStatus::Optimal: return "optimal";
    case LpStatus::Infeasible: return "infeasible";
    case LpStatus::Unbounded: return "unbounded";
    case LpStatus::Unknown: return "unknown";
  }
  return "?";
}

LpResult linear_programming(const LinearProgram& program, const LinalgOptions&) {
  if (!program.bounds.empty() || !program.assume_nonnegative)
    return unsupported("limites por variavel e dominios mistos estao fora do escopo deste estagio");
  const long long n = static_cast<long long>(program.cost.size());
  if (!program.constraints.empty() && program.constraints.cols() != n)
    reject("linear_programming: custo e restricoes precisam descrever o mesmo numero de variaveis");
  if (static_cast<long long>(program.rhs.size()) != program.constraints.rows() ||
      static_cast<long long>(program.senses.size()) != program.constraints.rows())
    reject("linear_programming: rhs e senses precisam ter uma entrada por restricao");
  if (program.constraints.empty()) {
    const auto free_costs = detail::try_rational_vector(program.cost);
    if (!free_costs) return unsupported("custo nao racional");
    return trivial_no_constraints(program.cost, *free_costs);
  }
  if (!program_is_rational(program)) return unsupported("dados nao racionais: simplex exige exatos");
  return solve_two_phase(program, *detail::try_rational_grid(program.constraints),
                         *detail::try_rational_vector(program.rhs),
                         *detail::try_rational_vector(program.cost));
}

}  // namespace symmath