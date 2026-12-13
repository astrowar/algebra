// Programacao linear EXATA por simplex em aritmética racional (lp_detail.hpp).
// Ver include/symmath/linalg/linear_programming.hpp: sentido por enum, dominios explicitos no
// tipo e status Optimal/Infeasible/Unbounded em vez de valor mudo.
//
// Convencao documentada: o custo é MINIMIZADO (convencao LinearProgramming da Wolfram).
//
// MAT-01 — VARIÁVEIS LIMITADAS via SUBSTITUIÇÃO PADRÃO DE BOUNDED VARIABLE, na camada do driver
// (lp_detail permanece agnóstico de domínio): cada variável de decisão é transformada na forma
// canônica não-negativa que build_standard_form já espera:
//   * lower bound finito l (explícito ou default de assume_nonnegative=true): x = l + y, y >= 0.
//     O rhs absorve -A*l, o custo absorve a constante c*l; upper bound finito u vira linha extra
//     y <= u - l (AtMost, com flip de rhs tratado por build_standard_form); variável FIXA
//     (l == u) degenera nessa linha com rhs 0, sem machinery adicional.
//   * sem lower bound (só possível com assume_nonnegative = false): variável LIVRE é separada em
//     diferença x = p - q, p, q >= 0 (colunas expandidas). A degeneracidade resultante
//     (p e q básicos simultâneos em zero) é coberta pela regra de Bland já existente.
// Bound explícito SOBRESCRVE o default de assume_nonnegative para aquela variável; entradas
// duplicadas para a mesma variável: última vence (determinística). lb > ub => reject (D8/D17).
//
// CERTIFICADOS (herdados sem mudança do machinery de fase):
//   * Infeasible — residual das artificiais > 0 ao fim da fase 1 (combinação de Farkas implícita
//     sobre as linhas); bounds negativos/fixed só deslocam rhs, não enfraquecem a prova.
//   * Unbounded — coluna melhorante sem razão positiva (ray explicito no espaço expandido; sua
//     pré-imagem pela substituição é direção de descida verdadeira: e_j -> e_j ou e_p - e_q).
// FRONTIER coberta DEPOIS de MAT-01 (assume_nonnegative × tipo de bound):
//   true  × bounds vazias ......................... suportado (como antes; caminho trivial intacto)
//   true  × lb finito (qualquer sinal), ub ausente/finito, lb==ub ... suportado
//   false × lb explícito por variável ............. suportado
//   false × variável sem lb (livre) ............... suportado via split p - q
// Continua NotSupported (ausência honesta, nunca valor fabricado): qualquer entrada não-racional
// (dados OU bounds com símbolo-livre) — gap MAT-02. Sem certificate novo além dos de fase: se um
// caso exigisse dual/ray publicado, viraria ausência — LpResult não tem campo para isso (hoje).
#include "symmath/linalg/linear_programming.hpp"

#include <optional>
#include <string>
#include <vector>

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

Rational rsub(const Rational& left, const Rational& right) {
  return canon_rat_add(left, canon_rat_neg(right));
}

Rational signed_unit(int sign) {
  return sign > 0 ? Rational{1} : canon_rat_neg(Rational{1});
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

// ---------------------------------------------------------------------------
// MAT-01: leitura dos bounds por variável (three-state: ausente/racional/não-racional).
enum class SideState { Absent, RationalValue, NotRational };

SideState classify_side(const Expression& side, Rational& value) {
  if (side.is_null()) return SideState::Absent;
  const auto parsed = detail::try_rational_entry(side);
  if (!parsed) return SideState::NotRational;   // gap MAT-02: ausencia honesta
  value = *parsed;
  return SideState::RationalValue;
}

struct BoundSet {
  std::vector<std::optional<Rational>> lower;
  std::vector<std::optional<Rational>> upper;
};

std::optional<BoundSet> resolve_bounds(const LinearProgram& program, long long n) {
  BoundSet resolved;
  const std::size_t count = static_cast<std::size_t>(n);
  resolved.lower.assign(count, std::nullopt);
  resolved.upper.assign(count, std::nullopt);
  if (program.assume_nonnegative)
    for (auto& entry : resolved.lower) entry = Rational{0};
  for (const VariableBounds& bound : program.bounds) {
    if (bound.variable_index < 1 || bound.variable_index > n)
      reject("linear_programming: bound fora do alcance das variaveis");
    const auto index = static_cast<std::size_t>(bound.variable_index - 1);
    Rational value;
    const SideState lower_state = classify_side(bound.lower, value);
    if (lower_state == SideState::NotRational) return std::nullopt;
    if (lower_state == SideState::RationalValue) resolved.lower[index] = value;
    const SideState upper_state = classify_side(bound.upper, value);
    if (upper_state == SideState::NotRational) return std::nullopt;
    if (upper_state == SideState::RationalValue) resolved.upper[index] = value;
  }
  for (std::size_t index = 0; index < count; ++index)
    if (resolved.lower[index] && resolved.upper[index] &&
        *resolved.upper[index] < *resolved.lower[index])
      reject("linear_programming: limite inferior maior que o superior (bound inconsistency)");
  return resolved;
}

// ---------------------------------------------------------------------------
// MAT-01: plano de colunas expandidas e montagem do problema equivalente.
struct VariablePlan {
  std::size_t variable = 0;       // indice original (0-based)
  std::size_t first_column = 0;   // coluna expandida de y (shift) ou p (par split)
  bool split = false;             // true: x = p - q com p, q >= 0
  Rational shift;                 // soma de volta nos shiftados (irrelevante em split)
};

struct ColumnRef {
  std::size_t variable = 0;
  int sign = 1;
};

struct Expansion {
  detail::RatGrid matrix;
  detail::RatVec rhs;
  std::vector<ConstraintSense> senses;
  detail::RatVec cost;
  Rational constant;                        // c . l acumulado dos shiftados
  std::vector<ColumnRef> columns;           // coluna expandida -> (variavel, sinal)
  std::vector<VariablePlan> plan;           // variavel original -> coluna(s) expandida(s)
};

void plan_and_cost(const BoundSet& bounds, const detail::RatVec& cost,
                   std::size_t n, Expansion& expansion) {
  for (std::size_t index = 0; index < n; ++index) {
    const std::optional<Rational>& lower = bounds.lower[index];
    if (!lower) {   // livre: split x = p - q, duas colunas nao-negativas
      expansion.plan.push_back({index, expansion.columns.size(), true, Rational{}});
      expansion.columns.push_back({index, 1});
      expansion.columns.push_back({index, -1});
      continue;
    }
    expansion.plan.push_back({index, expansion.columns.size(), false, *lower});
    expansion.columns.push_back({index, 1});
    expansion.constant = canon_rat_add(expansion.constant, canon_rat_mul(cost[index], *lower));
  }
  for (const ColumnRef& column : expansion.columns)
    expansion.cost.push_back(canon_rat_mul(cost[column.variable], signed_unit(column.sign)));
}

void expand_matrix(const detail::RatGrid& matrix, const detail::RatVec& rhs,
                   const std::vector<ConstraintSense>& senses, Expansion& expansion) {
  expansion.senses = senses;
  for (std::size_t row = 0; row < matrix.size(); ++row) {
    detail::RatVec line(expansion.columns.size(), Rational{});
    for (std::size_t column = 0; column < line.size(); ++column) {
      const ColumnRef& reference = expansion.columns[column];
      line[column] = canon_rat_mul(matrix[row][reference.variable], signed_unit(reference.sign));
    }
    Rational right = rhs[row];
    for (const VariablePlan& variable : expansion.plan)
      if (!variable.split)
        right = rsub(right, canon_rat_mul(matrix[row][variable.variable], variable.shift));
    expansion.matrix.push_back(std::move(line));
    expansion.rhs.push_back(right);
  }
}

// Upper bound finito vira linha AtMost extra: y <= u - l (shift) ou p - q <= u (split).
void append_upper_bound_rows(const BoundSet& bounds, Expansion& expansion) {
  for (std::size_t index = 0; index < bounds.upper.size(); ++index) {
    if (!bounds.upper[index]) continue;
    const VariablePlan& variable = expansion.plan[index];
    detail::RatVec line(expansion.columns.size(), Rational{});
    line[variable.first_column] = Rational{1};
    Rational right = *bounds.upper[index];
    if (!variable.split)
      right = rsub(right, variable.shift);            // y <= u - l
    else
      line[variable.first_column + 1] = canon_rat_neg(Rational{1});   // p - q <= u
    expansion.matrix.push_back(std::move(line));
    expansion.rhs.push_back(right);
    expansion.senses.push_back(ConstraintSense::AtMost);
  }
}

Expansion expand_program(const detail::RatGrid& matrix, const detail::RatVec& rhs,
                         const detail::RatVec& cost, const BoundSet& bounds,
                         const std::vector<ConstraintSense>& senses, std::size_t n) {
  Expansion expansion;
  expansion.constant = Rational{};
  plan_and_cost(bounds, cost, n, expansion);
  expand_matrix(matrix, rhs, senses, expansion);
  append_upper_bound_rows(bounds, expansion);
  return expansion;
}

// Pré-imagem do ray/ótimo expandido: x = y + l (shift) ou x = p - q (split).
detail::RatVec reconstruct(const detail::RatVec& values, const std::vector<VariablePlan>& plan) {
  detail::RatVec original;
  for (const VariablePlan& variable : plan) {
    if (variable.split) {
      original.push_back(rsub(values[variable.first_column], values[variable.first_column + 1]));
      continue;
    }
    original.push_back(canon_rat_add(variable.shift, values[variable.first_column]));
  }
  return original;
}

LpResult assemble_bounded_optimal(const detail::SimplexTableau& tableau, const Expansion& expansion) {
  const auto solution = detail::read_solution(tableau);
  if (!solution) return unsupported("leitura da base final falhou");
  LpResult result;
  result.solution = detail::grid_to_vector(reconstruct(*solution, expansion.plan));
  const Rational direct = detail::evaluate_objective(tableau, expansion.cost);
  result.objective = canon_rat_expr(canon_rat_add(expansion.constant, direct));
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

LpResult infeasible_result() {
  LpResult result;
  result.status = LpStatus::Infeasible;   // prova: nenhuma base sem artificiais positivas
  result.failure = FailureKind::None;
  return result;
}

LpResult unbounded_result() {
  LpResult result;
  result.status = LpStatus::Unbounded;   // prova: coluna melhorante sem limite superior
  result.failure = FailureKind::None;
  return result;
}

// Zero restricoes: o domino e todo o cone y >= 0 (+ split). Otimo 0 no origen se nenhum custo
// expandido negativo; senao o ray e_j (ou -e_q) é direcao de descida EXPLICITA.
LpResult solve_without_rows(const Expansion& expansion) {
  for (const Rational& entry : expansion.cost)
    if (entry.is_negative()) return unbounded_result();
  LpResult result;
  const detail::RatVec origin(expansion.columns.size(), Rational{});
  result.solution = detail::grid_to_vector(reconstruct(origin, expansion.plan));
  result.objective = canon_rat_expr(expansion.constant);
  result.status = LpStatus::Optimal;
  result.failure = FailureKind::None;
  return result;
}

LpResult solve_expanded(const Expansion& expansion) {
  if (expansion.matrix.empty()) return solve_without_rows(expansion);
  detail::SimplexTableau tableau =
      detail::build_standard_form(expansion.matrix, expansion.rhs, expansion.senses);
  const std::size_t width = tableau.rows.empty() ? 0 : tableau.rows[0].size();
  detail::RatVec phase_one(width, Rational{});
  for (std::size_t column = tableau.first_artificial; column < width; ++column)
    phase_one[column] = Rational{1};   // fase 1: minimizar a soma das artificiais
  if (detail::run_simplex(tableau, phase_one) != detail::LpOutcome::Optimal)
    return unsupported("fase 1 nao concluiu (imprevisto: objetivo limitado inferiormente por 0)");
  if (!residual_artificials(tableau).is_zero()) return infeasible_result();
  detail::remove_artificials(tableau);
  detail::RatVec phase_two(width, Rational{});
  for (std::size_t index = 0; index < expansion.cost.size(); ++index)
    phase_two[index] = expansion.cost[index];
  if (detail::run_simplex(tableau, phase_two) == detail::LpOutcome::Unbounded)
    return unbounded_result();
  return assemble_bounded_optimal(tableau, expansion);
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
  const long long n = static_cast<long long>(program.cost.size());
  if (!program.constraints.empty() && program.constraints.cols() != n)
    reject("linear_programming: custo e restricoes precisam descrever o mesmo numero de variaveis");
  if (static_cast<long long>(program.rhs.size()) != program.constraints.rows() ||
      static_cast<long long>(program.senses.size()) != program.constraints.rows())
    reject("linear_programming: rhs e senses precisam ter uma entrada por restricao");
  const auto bounds = resolve_bounds(program, n);
  if (!bounds) return unsupported("limites por variavel com entrada nao racional: gap MAT-02");
  const bool legacy_shape = program.bounds.empty() && program.assume_nonnegative;
  if (program.constraints.empty() && legacy_shape) {
    const auto free_costs = detail::try_rational_vector(program.cost);
    if (!free_costs) return unsupported("custo nao racional");
    return trivial_no_constraints(program.cost, *free_costs);
  }
  if (!program_is_rational(program)) return unsupported("dados nao racionais: simplex exige exatos");
  const Expansion expansion = expand_program(*detail::try_rational_grid(program.constraints),
                                            *detail::try_rational_vector(program.rhs),
                                            *detail::try_rational_vector(program.cost),
                                            *bounds, program.senses, static_cast<std::size_t>(n));
  return solve_expanded(expansion);
}

}  // namespace symmath