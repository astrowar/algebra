// Otimização numérica — FASE 5b. Ver include/symmath/numeric/optimize.hpp.
//
// Método: busca por padrão (compass search) determinística — varredura coordenada com aceitação
// gulosa de melhoras e semi-passos até resolução minima. Encontra mínimos LOCAIS; o escopo vem no
// resultado (OptimizationScope::Local). ROTULAÇÃO [follow-up medido]: o valor sai com
// BoundKind::ESTIMATED — a semântica de Approximation.error é RAIO EM TORNO DO VALOR
// (|verdadeiro−value|≤error) e num_detail::decimal_unit(digits) É esse raio de resolução, igual aos witness de
// roots.cpp; junto viaja o aviso ConvergenceNotVerified como DADO. NUNCA há BoundKind::Rigorous
// aqui (otimalidade/global não se provam por amostragem — mantém-se vetado); o rotulamento anterior
// Unknown era excessivo e deixava o contrato NumericalResult tratar tout como ausência.
// Restrições [C-G01]: filtro de viabilidade por amostragem — candidatos inviáveis são rejeitados
// (nunca publicados) e a partida viável é procurada numa varredura determinística. O resultado
// continua Local/Estimated com aviso ConvergenceNotVerified: viabilidade por amostragem não prova
// otimalidade restrita. Certificado KKT exato (fatia contida): quando a busca converge com
// restrições, gradientes de f e das restrições são calculados via differentiate e avaliados
// exatamente em Q no ponto publicado; o conjunto ativo é g == 0 exato na forma g <= 0 e os
// multiplicadores são resolvidos por Gauss–Jordan exato sobre Q, publicados (com resíduo de
// estacionariedade, vetor zero) só se a solução for ÚNICA e respeitar mu >= 0 nas desigualdades.
// Singular-consistente publica verdict NonUnique (determined=true, sem multiplicadores) e
// inconsistente publica verdict Inconsistent (determined=false, sem multiplicadores); falha de
// exatidão/sinal => kkt nullopt: nenhum certificado fabricado. O lado do máximo
// (find_maximum/n_maximize, via negação) traduz o certificado de -f para f:
// mu_i = -lambda_i, mesma forma grad f + sum mu_i * grad g_i == 0, logo
// mu_i <= 0 nas desigualdades (recomputado exatamente sobre f antes de publicar).
#include "symmath/numeric/optimize.hpp"
#include "symmath/calculus/differentiate.hpp"  // gradientes do certificado KKT (fatia exata)
#include "calculus/calc_detail.hpp"             // calc_detail::fold_exact (avaliação exata em Q)
#include "symmath/core/machine_precision.hpp"   // tetos/resolução derivam da config única

#include <cmath>
#include <utility>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "symmath/algebra/structural.hpp"   // substitute (versão única de substituição profunda)
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "num_detail.hpp"

namespace symmath {

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;
using num_detail::rational_to_double;

/**
 * @details Substitui as variáveis pelo ponto racional dado na expressão.
 * @param vars variáveis a substituir.
 * @param point coordenadas racionais correspondentes.
 * @return Expressão com as variáveis substituídas por literais racionais.
 * @note Entradas vars que não são símbolos são ignoradas, nunca substituídas.
 */
Expression subst_points(const Expression& expression, const std::vector<Expression>& vars,
                        const std::vector<Rational>& point) {
  std::vector<Replacement> replacements;
  replacements.reserve(vars.size());
  for (std::size_t i = 0; i < vars.size(); ++i)
    if (vars[i].type() == identity_of(AtomicNodeType::Symbol))
      replacements.push_back(Replacement{vars[i], canon_rat_expr(point[i])});
  return substitute(expression, replacements);
}

/**
 * @details Amostra a função objetivo no ponto dado.
 * @return Valor amostrado em double quando finito, ou std::nullopt quando não amostrável ou não finito.
 */
std::optional<double> objective_at(const Expression& objective, const std::vector<Expression>& vars,
                                   const std::vector<Rational>& point) {
  const Expression substituted = subst_points(objective, vars, point);
  const auto sampled = sample_double(substituted, Expression(), Rational(0));
  if (!sampled || !std::isfinite(*sampled)) return std::nullopt;
  return sampled;
}

// --- [C-G01] filtro de viabilidade -----------------------------------------------------------
// Restrição = nó Logic::Relation de aridade 2 (==, <, <=, >, >=). Cada lado é
// substituído pelo ponto racional e amostrado em double (mesma disciplina de
// objective_at). Igualdade usa tolerância relativa de amostragem (1e-9): as
// coordenadas da busca são racionais diádicas, mas a soma amostrada pode
// divergir de 0 em ulps; desigualdades usam a comparação amostrada estrita.
enum class ConstraintStatus { Feasible, Infeasible, Unevaluable };

ConstraintStatus eval_constraint(const Expression& constraint,
                                 const std::vector<Expression>& vars,
                                 const std::vector<Rational>& point) {
  const auto kind = relation_kind_of(constraint);
  if (!kind || ast_arg_count(constraint) != 2) return ConstraintStatus::Unevaluable;
  const auto left = sample_double(subst_points(ast_arg_at(constraint, 0), vars, point),
                                  Expression(), Rational(0));
  const auto right = sample_double(subst_points(ast_arg_at(constraint, 1), vars, point),
                                   Expression(), Rational(0));
  if (!left || !right || !std::isfinite(*left) || !std::isfinite(*right))
    return ConstraintStatus::Unevaluable;
  switch (*kind) {
    case RelationKind::Equal: {
      const double tolerance = 1e-9 * std::max({1.0, std::fabs(*left), std::fabs(*right)});
      return std::fabs(*left - *right) <= tolerance ? ConstraintStatus::Feasible
                                                    : ConstraintStatus::Infeasible;
    }
    case RelationKind::Less: return *left < *right ? ConstraintStatus::Feasible : ConstraintStatus::Infeasible;
    case RelationKind::LessEq: return *left <= *right ? ConstraintStatus::Feasible : ConstraintStatus::Infeasible;
    case RelationKind::Greater: return *left > *right ? ConstraintStatus::Feasible : ConstraintStatus::Infeasible;
    case RelationKind::GreaterEq: return *left >= *right ? ConstraintStatus::Feasible : ConstraintStatus::Infeasible;
    default: return ConstraintStatus::Unevaluable;
  }
}

// Avalia todas as restrições do ponto, registrando o que foi visto (uma
// restrição não amostrável domina o veredito, mas a flag de inviável provada
// é mantida para distinguir "constraint_not_evaluable" de "no_feasible_start").
ConstraintStatus eval_all_constraints(const std::vector<Expression>& constraints,
                                      const std::vector<Expression>& vars,
                                      const std::vector<Rational>& point, bool& saw_unevaluable,
                                      bool& saw_infeasible) {
  bool unevaluable = false;
  bool local_infeasible = false;
  for (const Expression& constraint : constraints) {
    const ConstraintStatus status = eval_constraint(constraint, vars, point);
    if (status == ConstraintStatus::Unevaluable) unevaluable = true;
    if (status == ConstraintStatus::Infeasible) local_infeasible = true;
  }
  if (unevaluable) saw_unevaluable = true;
  if (local_infeasible) saw_infeasible = true;
  if (unevaluable) return ConstraintStatus::Unevaluable;
  return local_infeasible ? ConstraintStatus::Infeasible : ConstraintStatus::Feasible;
}

bool point_feasible(const std::vector<Expression>& constraints,
                    const std::vector<Expression>& vars, const std::vector<Rational>& point) {
  bool saw_unevaluable = false;
  bool saw_infeasible = false;
  return eval_all_constraints(constraints, vars, point, saw_unevaluable, saw_infeasible) ==
         ConstraintStatus::Feasible;
}

bool constraint_form_supported(const Expression& constraint) {
  const auto kind = relation_kind_of(constraint);
  if (!kind || ast_arg_count(constraint) != 2) return false;
  switch (*kind) {
    case RelationKind::Equal:
    case RelationKind::Less:
    case RelationKind::LessEq:
    case RelationKind::Greater:
    case RelationKind::GreaterEq: return true;
    default: return false;
  }
}

struct SearchState {
  std::vector<Expression> vars;
  std::vector<Rational> point;
  std::vector<Rational> step;
  std::vector<Expression> constraints;  // vazio = busca irrestrita (comportamento idêntico)
  double best = 0.0;          // melhor valor visto at� aqui (amostra double)
  const Expression* objective;
  NumericOptions options;
  long long evaluations = 0;
  long long budget = 100000;
};

/**
 * @details Calcula a resolução mínima da busca de padrão.
 * @return Metade dos dígitos de trabalho da configuração, como unidade decimal.
 */
Rational resolution_floor() { return num_detail::decimal_unit(machine_working_digits() / 2); }

// Tenta um candidato completo: filtro de viabilidade primeiro (restrições),
// depois a aceitação relativa de [SHC-213]. Sem restrições o caminho é o
// original (coordenada a coordenada, mesma ordem e mesma contagem).
bool try_candidate(SearchState& state, const std::vector<Rational>& candidate) {
  state.evaluations++;
  if (!state.constraints.empty() &&
      !point_feasible(state.constraints, state.vars, candidate))
    return false;
  const auto value = objective_at(*state.objective, state.vars, candidate);
  if (!value) return false;
  const double magnitude = std::max(std::fabs(state.best), std::fabs(*value));
  const std::optional<double> unit =
      rational_to_double(num_detail::decimal_unit(num_detail::effective_digits(state.options)));
  const double acceptance_floor = unit ? *unit * magnitude : 0.0;
  if (*value < state.best - acceptance_floor) {
    state.point = candidate;
    state.best = *value;
    return true;
  }
  return false;
}

/**
 * @details Executa uma varredura coordenada completa, tentando passos em cada coordenada.
 * @return true quando alguma melhora estrita foi aceita.
 */
bool sweep(SearchState& state) {
  bool improved = false;
  for (std::size_t i = 0; i < state.vars.size(); ++i) {
    for (const Rational& delta : {state.step[i], canon_rat_neg(state.step[i])}) {
      std::vector<Rational> candidate = state.point;
      candidate[i] = canon_rat_add(candidate[i], delta);
      if (try_candidate(state, candidate)) improved = true;
    }
  }
  // [C-G01] Movimentos diagonais (todas as coordenadas ao mesmo passo): a
  // busca coordenada pura não desliza ao longo de fronteiras como x+y>=1
  // (ótimo (1/2,1/2) a partir de (1,0)) nem atravessa variedades de
  // igualdade x+y=1. Só com restrições e n<=4 (2^n candidatos por varredura).
  if (!state.constraints.empty() && state.vars.size() >= 2 && state.vars.size() <= 4) {
    const std::size_t combos = std::size_t{1} << state.vars.size();
    for (std::size_t mask = 0; mask < combos; ++mask) {
      std::vector<Rational> candidate = state.point;
      for (std::size_t i = 0; i < state.vars.size(); ++i)
        candidate[i] = canon_rat_add(candidate[i],
                                     (mask & (std::size_t{1} << i)) ? state.step[i]
                                                                     : canon_rat_neg(state.step[i]));
      if (try_candidate(state, candidate)) improved = true;
    }
  }
  return improved;
}

/**
 * @details Verifica se todos os passos da busca estão abaixo da resolução mínima.
 * @return true quando nenhum passo atinge a resolução mínima.
 */
bool below_resolution(const SearchState& state) {
  for (const Rational& step : state.step)
    if (step >= resolution_floor()) return false;
  return true;
}

/**
 * @details Executa a busca por padrão a partir dos pontos iniciais.
 * @return Estado da busca quando as partidas e o objetivo são amostráveis, ou std::nullopt em caso contrário.
 */
struct PatternSearchOutcome {
  std::optional<SearchState> state;
  FailureDetail refusal_reason = FailureDetail::None;  // enum; None = ausência genérica
};

std::vector<std::vector<Rational>> start_scan_candidates(const std::vector<Rational>& origin) {
  std::vector<std::vector<Rational>> candidates{origin};
  const std::vector<Rational> offsets{Rational(-2), Rational(-1), Rational(-1, 2),
                                      Rational(1, 2), Rational(1), Rational(2)};
  const auto push_unique = [&candidates](std::vector<Rational> candidate) {
    for (const auto& seen : candidates)
      if (seen == candidate) return;
    candidates.push_back(std::move(candidate));
  };
  for (std::size_t i = 0; i < origin.size(); ++i)
    for (const Rational& offset : offsets) {
      std::vector<Rational> candidate = origin;
      candidate[i] = canon_rat_add(candidate[i], offset);
      push_unique(std::move(candidate));
    }
  if (origin.size() <= 3) {
    // Grade cartesiana de deslocamentos {-2,-1,-1/2,0,1/2,1,2} (7^n <= 343).
    const std::vector<Rational> grid{Rational(-2), Rational(-1), Rational(-1, 2), Rational(0),
                                     Rational(1, 2), Rational(1), Rational(2)};
    std::vector<Rational> current(origin.size(), Rational(0));
    const auto build = [&](auto&& self, std::size_t axis) -> void {
      if (axis == origin.size()) {
        std::vector<Rational> candidate = origin;
        for (std::size_t j = 0; j < origin.size(); ++j)
          candidate[j] = canon_rat_add(origin[j], current[j]);
        push_unique(std::move(candidate));
        return;
      }
      for (const Rational& offset : grid) {
        current[axis] = offset;
        self(self, axis + 1);
      }
    };
    build(build, 0);
  } else {
    // n>3: pares de coordenadas deslocadas (1 + n*6 + C(n,2)*36, sem grade 7^n).
    for (std::size_t i = 0; i < origin.size(); ++i)
      for (std::size_t j = i + 1; j < origin.size(); ++j)
        for (const Rational& oi : offsets)
          for (const Rational& oj : offsets) {
            std::vector<Rational> candidate = origin;
            candidate[i] = canon_rat_add(candidate[i], oi);
            candidate[j] = canon_rat_add(candidate[j], oj);
            push_unique(std::move(candidate));
          }
  }
  return candidates;
}

PatternSearchOutcome run_pattern_search(const Expression& objective,
                                        const std::vector<StartPoint>& starts,
                                        const NumericOptions& options,
                                        const std::vector<Expression>& constraints = {}) {
  SearchState state;
  state.objective = &objective;
  state.options = options;
  state.budget = options.limits.max_evaluations;
  state.constraints = constraints;
  // REVIEW(unhandled)[LIKELY]: duplicate variables in `starts` are silently accepted (each gets its own point/step, but subst_points substitutes the variable once per Replacement entry, so the first duplicate coordinate has no effect); expected a duplicate-variable refusal like the roots/ODE diagonal checks.
  for (const StartPoint& start : starts) {
    const auto value = start.start.try_rational();
    if (!value) return PatternSearchOutcome{};           // partida não racional: ausência declarada
    state.vars.push_back(start.variable);
    state.point.push_back(*value);
    state.step.push_back(Rational(1));
  }
  if (state.vars.empty()) return PatternSearchOutcome{};
  if (constraints.empty()) {
    const auto root_value = objective_at(objective, state.vars, state.point);
    if (!root_value) return PatternSearchOutcome{};      // objetivo não amostrável: ausência honesta
    state.evaluations++;
    state.best = *root_value;
  } else {
    // [C-G01] Forma primeiro: restrição fora do escopo é recusa nomeada, sem busca.
    for (const Expression& constraint : constraints)
      if (!constraint_form_supported(constraint))
        return PatternSearchOutcome{std::nullopt, FailureDetail::UnsupportedConstraintForm};
    bool saw_unevaluable = false;
    bool saw_infeasible = false;
    bool accepted_start = false;
    for (const std::vector<Rational>& candidate : start_scan_candidates(state.point)) {
      if (state.evaluations >= state.budget) break;
      state.evaluations++;
      if (eval_all_constraints(constraints, state.vars, candidate, saw_unevaluable,
                               saw_infeasible) != ConstraintStatus::Feasible)
        continue;
      const auto value = objective_at(objective, state.vars, candidate);
      if (!value) continue;  // viável mas objetivo não amostrável: tenta o próximo candidato
      state.point = candidate;
      state.best = *value;
      accepted_start = true;
      break;
    }
    // REVIEW(contract)[LIKELY]: saw_unevaluable/saw_infeasible are accumulated across different start-scan candidates, so a candidate with an unevaluable constraint plus another with an infeasible one returns NoFeasibleStart; expected per-candidate precedence or a documented global-flag rule.
    if (!accepted_start) {
      if (saw_unevaluable && !saw_infeasible)
        return PatternSearchOutcome{std::nullopt, FailureDetail::ConstraintNotEvaluable};
      if (saw_infeasible)
        return PatternSearchOutcome{std::nullopt, FailureDetail::NoFeasibleStart};
      return PatternSearchOutcome{};  // nenhum candidato sequer avaliado (budget): ausência genérica
    }
  }
  while (!below_resolution(state) && state.evaluations < state.budget)
    if (!sweep(state))
      for (Rational& step : state.step) step = detail::rat_half(step);
  return PatternSearchOutcome{std::optional<SearchState>(std::move(state)), FailureDetail::None};
}

/**
 * @details Monta a testemunha complexa de uma coordenada racional.
 * @return ComplexApproximation com parte real Estimated e parte imaginária exata zero.
 * O raio é o piso de resolução da busca (`resolution_floor()`, ~1e-7 para
 * binary64): os passos só são halved até ficar abaixo dele, logo a coordenada
 * não está localizada com o raio de digitalização (1e-15), mas com esse piso.
 */
ComplexApproximation coordinate_witness(const Rational& value, long long digits) {
  (void)digits;
  const Approximation re{value, resolution_floor(), BoundKind::Estimated};
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}

/**
 * @details Monta o resultado de otimização a partir do estado da busca.
 * @param converged indica se a busca atingiu a resolução mínima.
 * @return OptimizationResult com valor Estimated, ponto e canais de status e falha.
 * @note Quando convergido, inclui o aviso ConvergenceNotVerified.
 */
OptimizationResult assemble_result(const SearchState& state, bool converged) {
  OptimizationResult result;
  const long long digits = num_detail::effective_digits(state.options);
  const auto value = rational_of_double(state.best, digits);
  if (!value) {
    // Magnitude fora da ilha de digitalização (|best| >= 1e12): nunca
    // publicar Converged com o default zero. Ausência tipada, como o
    // caminho de assemble_value falho em integrate.cpp.
    result.scope = OptimizationScope::Local;
    result.status = NumericStatus::GoalNotReached;
    result.failure = FailureKind::ResourceLimit;
    result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
    return result;
  }
  result.value = Approximation{*value, num_detail::decimal_unit(digits), BoundKind::Estimated};
  // Estimativa SEM prova: o aviso viaja como DADO (§princípio 4), nunca silêncio nem impressão.
  for (std::size_t i = 0; i < state.point.size(); ++i)
    result.point.push_back(coordinate_witness(state.point[i], digits));
  if (converged) result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  result.scope = OptimizationScope::Local;
  result.status = converged ? NumericStatus::Converged : NumericStatus::EvaluationLimit;
  result.failure = converged ? FailureKind::None : FailureKind::ResourceLimit;
  return result;
}

// --- [C-G01] certificado KKT exato -----------------------------------------------------------
// Avaliação EXATA (nunca double): substitui o ponto racional e dobra com
// fold_exact; só try_rational() após a dobra conta como exato. Qualquer
// resíduo estrutural (raiz irracional, Fn sem valor exato, símbolo livre)
// é ausência — o certificado não é publicado.
std::optional<Rational> exact_at_point(const Expression& expr,
                                       const std::vector<Expression>& vars,
                                       const std::vector<Rational>& point) {
  if (vars.size() != point.size()) return std::nullopt;
  const Expression folded = calc_detail::fold_exact(subst_points(expr, vars, point));
  return folded.try_rational();
}

// Gradiente exato via differentiate, avaliado em Q no ponto. differentiate
// devolve Expression() nula fora das regras formais => ausência.
std::optional<std::vector<Rational>> gradient_at(const Expression& expr,
                                                 const std::vector<Expression>& vars,
                                                 const std::vector<Rational>& point) {
  std::vector<Rational> gradient;
  gradient.reserve(vars.size());
  for (const Expression& var : vars) {
    const Expression derived = differentiate(expr, var);
    if (derived.is_null()) return std::nullopt;
    const auto value = exact_at_point(derived, vars, point);
    if (!value) return std::nullopt;
    gradient.push_back(*value);
  }
  return gradient;
}

// Restrição na forma g(x) <= 0 (igualdade: g = lhs - rhs, sinal livre).
// std::nullopt = forma fora do escopo (não deveria ocorrer após
// constraint_form_supported, mas o certificado nunca presume).
struct LeForm {
  Expression g;
  bool is_equality = false;
};

std::optional<LeForm> constraint_le_form(const Expression& constraint) {
  const auto kind = relation_kind_of(constraint);
  if (!kind || ast_arg_count(constraint) != 2) return std::nullopt;
  const Expression left = ast_arg_at(constraint, 0);
  const Expression right = ast_arg_at(constraint, 1);
  switch (*kind) {
    case RelationKind::Equal: return LeForm{left - right, true};
    case RelationKind::Less:
    case RelationKind::LessEq: return LeForm{left - right, false};
    case RelationKind::Greater:
    case RelationKind::GreaterEq: return LeForm{right - left, false};
    default: return std::nullopt;
  }
}

// Classificação do sistema linear de multiplicadores (Gauss–Jordan exato
// sobre Q): A (rows x cols) * mu = rhs. Única = posto == cols; Não única =
// consistente com posto < cols (núcleo não trivial: mu existe, não é único);
// Inconsistente = linha toda zero em A com rhs != 0 após a eliminação (rhs
// fora do espaço-coluna). A solução só é devolvida no caso único; o chamador
// ainda reconfere o resíduo de estacionariedade antes de publicar.
enum class ExactLinearOutcome { Unique, NonUnique, Inconsistent };

struct ExactLinearSolution {
  ExactLinearOutcome outcome = ExactLinearOutcome::Inconsistent;
  std::optional<std::vector<Rational>> multipliers;  // presente só quando Unique
};

ExactLinearSolution solve_exact_system(std::vector<std::vector<Rational>> matrix,
                                       std::vector<Rational> rhs) {
  ExactLinearSolution result;
  const std::size_t rows = matrix.size();
  const std::size_t cols = rows == 0 ? 0 : matrix[0].size();
  if (cols == 0) {  // sistema vazio (não chamado com conjunto ativo vazio): 0 == rhs?
    for (const Rational& value : rhs)
      if (!value.is_zero()) return result;  // Inconsistent
    result.outcome = ExactLinearOutcome::Unique;
    result.multipliers = std::vector<Rational>{};
    return result;
  }
  std::vector<std::size_t> pivot_row_of_col(cols, rows);
  std::size_t pivot_row = 0;
  for (std::size_t col = 0; col < cols && pivot_row < rows; ++col) {
    std::size_t sel = rows;
    for (std::size_t r = pivot_row; r < rows; ++r)
      if (!matrix[r][col].is_zero()) { sel = r; break; }
    if (sel == rows) continue;
    std::swap(matrix[sel], matrix[pivot_row]);
    std::swap(rhs[sel], rhs[pivot_row]);
    const Rational pv = matrix[pivot_row][col];
    for (auto& value : matrix[pivot_row])
      if (const auto q = canon_rat_div(value, pv)) value = *q;
    if (const auto q = canon_rat_div(rhs[pivot_row], pv)) rhs[pivot_row] = *q;
    for (std::size_t r = 0; r < rows; ++r) {
      if (r == pivot_row || matrix[r][col].is_zero()) continue;
      const Rational factor = matrix[r][col];
      for (std::size_t c = col; c < cols; ++c)
        matrix[r][c] = canon_rat_add(
            matrix[r][c], canon_rat_neg(canon_rat_mul(factor, matrix[pivot_row][c])));
      rhs[r] = canon_rat_add(rhs[r], canon_rat_neg(canon_rat_mul(factor, rhs[pivot_row])));
    }
    pivot_row_of_col[col] = pivot_row;
    ++pivot_row;
  }
  for (std::size_t r = 0; r < rows; ++r) {
    bool all_zero = true;
    for (std::size_t c = 0; c < cols; ++c)
      if (!matrix[r][c].is_zero()) { all_zero = false; break; }
    if (all_zero && !rhs[r].is_zero()) return result;  // Inconsistent
  }
  if (pivot_row < cols) {  // consistente, posto < cols: núcleo não trivial
    result.outcome = ExactLinearOutcome::NonUnique;
    return result;
  }
  std::vector<Rational> solution(cols);
  for (std::size_t col = 0; col < cols; ++col) solution[col] = rhs[pivot_row_of_col[col]];
  result.outcome = ExactLinearOutcome::Unique;
  result.multipliers = std::move(solution);
  return result;
}

std::optional<KktCertificate> compute_kkt_certificate(
    const Expression& objective, const std::vector<Expression>& vars,
    const std::vector<Rational>& point,
    const std::vector<Expression>& constraints) {
  if (constraints.empty() || vars.empty() || vars.size() != point.size()) return std::nullopt;
  const auto grad_f = gradient_at(objective, vars, point);
  if (!grad_f) return std::nullopt;
  std::vector<std::size_t> active_indices;
  std::vector<std::vector<Rational>> active_gradients;
  std::vector<bool> active_is_equality;
  for (std::size_t i = 0; i < constraints.size(); ++i) {
    const auto form = constraint_le_form(constraints[i]);
    if (!form) return std::nullopt;
    const auto value = exact_at_point(form->g, vars, point);
    if (!value) return std::nullopt;
    if (value->is_zero()) {
      const auto grad_g = gradient_at(form->g, vars, point);
      if (!grad_g) return std::nullopt;
      active_indices.push_back(i);
      active_gradients.push_back(*grad_g);
      active_is_equality.push_back(form->is_equality);
    }
  }
  KktCertificate cert;
  cert.active_constraint_indices = active_indices;
  if (active_indices.empty()) {
    // Sem ativo: o sistema de multiplicadores é vazio — estacionariedade é
    // grad f == 0 exato. grad f != 0 não é veredito de multiplicadores
    // (não há sistema a classificar): ausência honesta, como antes.
    for (const Rational& component : *grad_f)
      if (!component.is_zero()) return std::nullopt;
    cert.verdict = KktVerdict::Unique;
    cert.determined = true;
    cert.stationarity_residual = *grad_f;
    return cert;
  }
  std::vector<std::vector<Rational>> matrix(vars.size());
  std::vector<Rational> rhs(vars.size());
  for (std::size_t r = 0; r < vars.size(); ++r) {
    rhs[r] = canon_rat_neg((*grad_f)[r]);
    for (std::size_t c = 0; c < active_gradients.size(); ++c)
      matrix[r].push_back(active_gradients[c][r]);
  }
  const ExactLinearSolution solved = solve_exact_system(matrix, rhs);
  if (solved.outcome == ExactLinearOutcome::NonUnique) {
    // Singular mas consistente: o ponto é estacionário (determined = true),
    // mas mu não é único — NUNCA publicar multiplicador não único.
    cert.verdict = KktVerdict::NonUnique;
    cert.determined = true;
    return cert;
  }
  if (solved.outcome == ExactLinearOutcome::Inconsistent) {
    // Nenhum mu em Q fecha a estacionariedade: veredito nomeado, sem
    // multiplicadores nem resíduo fabricado.
    cert.verdict = KktVerdict::Inconsistent;
    cert.determined = false;
    return cert;
  }
  const auto& multipliers = solved.multipliers;
  if (!multipliers) return std::nullopt;  // defesa: Unique sempre traz solução
  for (std::size_t c = 0; c < multipliers->size(); ++c)
    if (!active_is_equality[c] && (*multipliers)[c].sign() < 0) return std::nullopt;
  std::vector<Rational> residual = *grad_f;
  for (std::size_t c = 0; c < active_gradients.size(); ++c)
    for (std::size_t r = 0; r < vars.size(); ++r)
      residual[r] = canon_rat_add(
          residual[r], canon_rat_mul((*multipliers)[c], active_gradients[c][r]));
  for (const Rational& component : residual)
    if (!component.is_zero()) {
      // Resíduo recomputado não zero com solução "única" só pode ser
      // inconsistência residual (ex.: linha extra contraditória): veredito
      // nomeado, não nullopt genérico.
      cert.verdict = KktVerdict::Inconsistent;
      cert.determined = false;
      return cert;
    }
  cert.verdict = KktVerdict::Unique;
  cert.determined = true;
  cert.multipliers = *multipliers;
  cert.stationarity_residual = residual;
  return cert;
}

// --- [C-G01] tradução do certificado de -f para o máximo de f ------------------
// find_minimum(-f) publica multiplicadores lambda para o objetivo negado:
//   grad(-f) + sum_i lambda_i * grad g_i == 0, lambda_i >= 0 em desigualdades
// (mesma forma e sinal do lado mínimo). Para o máximo de f mantém-se a MESMA
// forma de estacionariedade, grad f + sum_i mu_i * grad g_i == 0 — isto é,
// -grad(-f) + sum_i mu_i * grad g_i == 0 — logo mu_i = -lambda_i, e portanto
// mu_i <= 0 em desigualdades (igualdade: sinal livre, também negado).
// Veredito/consistência/unicidade do sistema são independentes do sinal do
// objetivo (só o lado direito é negado), então NonUnique/Inconsistent são
// publicados como estão, com índices apenas. Só Unique publica multiplicadores,
// e só depois de recomputar grad f e os grad g_i ativos exatos e verificar que
// grad f + sum mu_i * grad g_i é exatamente zero: resíduo não zero ou gradiente
// não exato => ausência (nullopt), nunca multiplicador fabricado.
std::optional<KktCertificate> translate_negated_kkt_certificate(
    const KktCertificate& negated, const Expression& objective,
    const std::vector<Expression>& vars, const std::vector<Rational>& point,
    const std::vector<Expression>& constraints) {
  if (vars.empty() || vars.size() != point.size() || constraints.empty())
    return std::nullopt;
  for (const std::size_t index : negated.active_constraint_indices)
    if (index >= constraints.size()) return std::nullopt;
  KktCertificate cert;
  cert.verdict = negated.verdict;
  cert.determined = negated.determined;
  cert.active_constraint_indices = negated.active_constraint_indices;
  // Multiplicadores/resíduo dos demais vereditos ficam vazios por construção:
  // não há mu único a traduzir.
  if (negated.verdict != KktVerdict::Unique) return cert;
  if (negated.multipliers.size() != negated.active_constraint_indices.size())
    return std::nullopt;
  const auto grad_f = gradient_at(objective, vars, point);
  if (!grad_f) return std::nullopt;
  std::vector<Rational> multipliers;
  multipliers.reserve(negated.multipliers.size());
  for (const Rational& lambda : negated.multipliers)
    multipliers.push_back(canon_rat_neg(lambda));
  std::vector<Rational> residual = *grad_f;
  for (std::size_t c = 0; c < negated.active_constraint_indices.size(); ++c) {
    const auto form = constraint_le_form(constraints[negated.active_constraint_indices[c]]);
    if (!form) return std::nullopt;
    // Sinal do lado do máximo: mu_i <= 0 em desigualdades (o lambda_i >= 0 do
    // lado de -f já foi conferido por compute_kkt_certificate; conferir aqui
    // torna a tradução independente de como `negated` foi produzido).
    if (!form->is_equality && multipliers[c].sign() > 0) return std::nullopt;
    const auto grad_g = gradient_at(form->g, vars, point);
    if (!grad_g) return std::nullopt;
    for (std::size_t r = 0; r < vars.size(); ++r)
      residual[r] = canon_rat_add(residual[r], canon_rat_mul(multipliers[c], (*grad_g)[r]));
  }
  for (const Rational& component : residual)
    if (!component.is_zero()) return std::nullopt;
  cert.multipliers = std::move(multipliers);
  cert.stationarity_residual = std::move(residual);
  return cert;
}

}  // namespace

OptimizationResult find_minimum(const Expression& objective, const std::vector<StartPoint>& starts,
                                const std::vector<Expression>& constraints,
                                const NumericOptions& options) {
  // [C-G01] Restrições consumidas pelo filtro de viabilidade (run_pattern_search).
  // Ausências nomeadas viajam em `reason` (distintas de NotConverged e de ausências
  // genéricas de partida/objetivo, que seguem sem motivo).
  const PatternSearchOutcome outcome = run_pattern_search(objective, starts, options, constraints);
  if (outcome.refusal_reason != FailureDetail::None) {
    OptimizationResult refused;
    refused.reason = outcome.refusal_reason;
    return refused;
  }
  if (!outcome.state) return OptimizationResult{};  // ausência: partida/objetivo fora do amostrável
  bool converged = below_resolution(*outcome.state);
  if (converged && outcome.state->constraints.empty()) {
    /* EB-15-16-02: steps abaixo da resolução NÃO provam extremalidade —
     * tan(x) para junto da assíntota e -exp(x) escoa para -∞ com o valor
     * inchando sem limite; ambos "convergiam" e publicavam um máximo
     * finito espúrio. Sondar vizinhos a 1e-9 (minimização, DENTRO do
     * componente de domínio — raio maior atravessa assíntotas periódicas):
     * vizinho não-avaliável ou estritamente melhor (além do piso de
     * aceitação 1e-15·|best|) ⇒ não é extremo local provado ⇒
     * ResourceLimit honesto, como x^2. Vizinhos TODOS iguais a best==0 ⇒
     * busca escapou para o piso denormal (supremo não atingido). */
    const Rational probe_radius{Rational(1, 1000000000)};
    const auto unit = rational_to_double(num_detail::decimal_unit(
        num_detail::effective_digits(outcome.state->options)));
    const double acceptance_floor =
        (unit ? *unit : 0.0) * std::max(1.0, std::fabs(outcome.state->best));
    bool all_equal_zero = outcome.state->best == 0.0;
    for (std::size_t i = 0; i < outcome.state->vars.size() && converged; ++i) {
      for (const Rational& delta : {probe_radius, canon_rat_neg(probe_radius)}) {
        std::vector<Rational> candidate = outcome.state->point;
        candidate[i] = canon_rat_add(candidate[i], delta);
        const auto value = objective_at(objective, outcome.state->vars, candidate);
        if (!value) { converged = false; break; }                    // fronteira de domínio
        if (*value < outcome.state->best - acceptance_floor) { converged = false; break; }
        if (*value != outcome.state->best) all_equal_zero = false;
      }
    }
    if (converged && all_equal_zero) converged = false;   // piso denormal: supremo não atingido
  }
  OptimizationResult result = assemble_result(*outcome.state, converged);
  if (result.status == NumericStatus::Converged && !constraints.empty())
    result.kkt = compute_kkt_certificate(objective, outcome.state->vars,
                                         outcome.state->point, constraints);
  return result;
}

/**
 * @details Cria os pontos iniciais padrão, com zero em cada variável.
 * @return Um StartPoint por variável, com partida zero.
 */
std::vector<StartPoint> default_starts(const std::vector<Expression>& variables) {
  std::vector<StartPoint> starts;
  for (const Expression& variable : variables) starts.push_back(StartPoint{variable, number(0)});
  return starts;
}

OptimizationResult n_minimize(const Expression& objective, const std::vector<Expression>& variables,
                              const std::vector<Expression>& constraints,
                              const NumericOptions& options) {
  return find_minimum(objective, default_starts(variables), constraints, options);
}

namespace {

/**
 * @details Encontra um máximo local minimizando o negativo da função objetivo.
 * @return Resultado da maximização com o sinal do valor restaurado.
 * @note O escopo permanece Local.
 */
OptimizationResult extremum_via_negation(const Expression& objective,
                                         const std::vector<StartPoint>& starts,
                                         const std::vector<Expression>& constraints,
                                         const NumericOptions& options) {
  OptimizationResult result =
      find_minimum(make_mul({number(-1), objective}), starts, constraints, options);
  // [SHC-214] Sign alignment on EVERY path that carries a negation-derived value (card SHC-214,
  // cycle-43 map §SHC-214): the former Converged-only flip left the EvaluationLimit face publishing
  // the NEGATED-problem value (measured OP4: max 3-x^2 from 1 with max_evaluations=18 stopped at
  // EvaluationLimit and published -3 while the objective at that very point equals +3). The sign is
  // a property of the route (this function minimizes -f), not of the status, so it is restored
  // whenever a point/value was produced at all; absence results (empty points) stay untouched.
  // Status/failure channels keep telling the consumer the budget truth. Severity stays owner-reserved;
  // this is the card's minimal honesty fix, not a policy decision.
  if (!result.point.empty())
    result.value.value = canon_rat_neg(result.value.value);   // volta ao sinal do problema original
  // [C-G01] O certificado KKT (se algum) foi calculado para -f por
  // find_minimum. Traduz-se para f (mu_i = -lambda_i, mesma forma
  // grad f + sum mu_i * grad g_i == 0) em vez de descartar: veredito,
  // determined e índices ativos passam intactos; só Unique republica
  // multiplicadores/resíduo, recomputados exatamente sobre f (ver
  // translate_negated_kkt_certificate). Sem certificado para -f, ou se a
  // recomputação exata falhar, kkt segue nullopt — nunca multiplicador
  // aproximado nem resíduo tolerado.
  if (result.kkt && result.status == NumericStatus::Converged &&
      !constraints.empty() && result.point.size() == starts.size()) {
    const KktCertificate negated = *result.kkt;
    std::vector<Expression> vars;
    vars.reserve(starts.size());
    for (const StartPoint& start : starts) vars.push_back(start.variable);
    std::vector<Rational> point;
    point.reserve(result.point.size());
    for (const ComplexApproximation& coordinate : result.point)
      point.push_back(coordinate.re.value);
    result.kkt = translate_negated_kkt_certificate(negated, objective, vars, point, constraints);
  }
  return result;
}

}  // namespace

OptimizationResult find_maximum(const Expression& objective, const std::vector<StartPoint>& starts,
                                const std::vector<Expression>& constraints,
                                const NumericOptions& options) {
  return extremum_via_negation(objective, starts, constraints, options);
}

OptimizationResult n_maximize(const Expression& objective, const std::vector<Expression>& variables,
                              const std::vector<Expression>& constraints,
                              const NumericOptions& options) {
  return extremum_via_negation(objective, default_starts(variables), constraints, options);
}

}  // namespace symmath