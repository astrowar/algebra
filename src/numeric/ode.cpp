// Problemas de valor inicial — FASE 5b + NUM-03. Ver include/symmath/numeric/ode.hpp.
//
// Escopo IMPLEMENTADO (NUM-03): SISTEMAS ACOPLADOS de qualquer tamanho na forma canônica
// de primeira ordem: equação i descreve y_i' = g_i(x, y_1..y_n) como
//   equações:  [ Derivative[1][y_i] == rhs_i ]     (rhs usa cada y_j como custom_function("y_j",{x}))
//   condições: UMA por componente, cond_equal(custom_function("y_i", {a}), v_i) racionais, mesma âncora
//   unknowns:  [ y_1..y_n ], variable: x
// O pareamento equação↔unknown é BIJETIVO por cabeça da derivada (ordem livre na entrada, saída
// determinística na ordem de unknowns). Método: Runge-Kutta clássico (4 estágios) com NÓS RACIONAIS
// exatos e estado amostrado em double pela trajetória compartilhada (num_detail). Cada valor
// armazenado sai BoundKind::Unknown: o integrador sabe o valor, não o erro — rastreio honesto.
// Singularidade (y' = -1/x^2 perto de 0): o passo encolhe até parar => StepTooSmall com a solução
// parcial preservada nos nós e `reached` indicando até onde foi. ORDEM > 1: NÃO canonicalizada
// automaticamente (ausência estruturada) mas alcançável POR COMPOSIÇÃO pelo canal vetorial —
// y'' = f(x,y,y') vira o par ordenado p=y, q=y' com p'=q, q'=f (golden do oscilador prova isso).
//
// AUDITORIA DE OdeOptions/NumericOptions (NUM-03, regra "campo prometido e ignorado"):
//   honrado:  max_steps (cap), starting_step, max_step, working_digits (dígitos dos nós);
//   CORRIGIDO: method — pedir Adams/BDF/ImplicitRungeKutta/Extrapolation devolve agora ausência
//     estruturada NotSupported (antes rodava RK4 silencioso: fingir integração, classe do CPL-07);
//     só Auto e ExplicitRungeKutta são aceitos; difference_order != 0 também vira ausência (não há
//     diferença discreta neste contrato);
//   GAP documentado: goals.accuracy_digits (dígitos dos nós vinham só de working_digits; respeitar
//     agora quando declarado <= teto), goals.precision_digits (nós já são racionais EXATOS — não há
//     precisão a exigir), record_trace (OdeSolution não tem canal de trace; adicionar campo público
//     é decisão coordenada — gap formal).
// GAPs declarados restantes: ordens != 1 directas, Adams/BDF/extrapolação (multistep exige histórico
// + bootstrapping + estimativa de erro local honesta; F10 proíbe promover Estimated), condição
// múltipla POR componente ou âncora não-racional. Forma fora do escopo devolve ausência estruturada,
// jamais resultado mudo.
#include "symmath/numeric/ode.hpp"

#include <cmath>
#include <utility>
#include <vector>

#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "num_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

const char* ode_method_name(OdeMethod method) {
  switch (method) {
    case OdeMethod::Auto: return "auto";
    case OdeMethod::Adams: return "adams";
    case OdeMethod::BDF: return "bdf";
    case OdeMethod::ExplicitRungeKutta: return "explicit-runge-kutta";
    case OdeMethod::ImplicitRungeKutta: return "implicit-runge-kutta";
    case OdeMethod::Extrapolation: return "extrapolation";
  }
  return "?";
}

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

long long node_digits(const OdeOptions& options) {
  long long digits = options.goals.accuracy_digits.value_or(options.working_digits);
  if (digits < 1) digits = 1;
  if (digits > 15) digits = 15;
  return digits;
}

struct CoupledShape {
  std::vector<Expression> rhs;    // lado direito de cada y_i' (uma por componente)
  std::vector<Identifier> ids;    // identidade estrutural de cada y_i
  Expression variable;            // x
};

std::optional<long long> single_unit_order(const Expression& derivative) {
  const auto parts = derivative.args();               // [função, lista de ordens]
  if (parts.size() != 2 || !is_list(parts[1])) return std::nullopt;
  const auto orders = parts[1].args();
  if (orders.size() != 1) return std::nullopt;
  const auto order = orders.front().try_rational();
  if (!order || !order->is_integer() || !order->numerator().fits_long_long()) return std::nullopt;
  return order->numerator().to_long_long();
}

// Uma equação vale como linha do sistema iff EvEqual(Derivative[1][unknown], rhs).
bool derivative_row_for(const Expression& equation, const Expression& unknown) {
  if (equation.type() != NodeType::Fn || equation.fn_kind() != FnKind::EvEqual) return false;
  const auto sides = equation.args();
  if (sides.size() != 2 || !is_derivative(sides[0])) return false;
  if (!expr_equal(sides[0].args().front(), unknown)) return false;
  const auto order = single_unit_order(sides[0]);
  return order && *order == 1;
}

// Pareamento BIJETIVO: cada unknown casa com exatamente uma linha de primeira ordem. Ordem das
// equações na entrada é livre; a saída segue a ordem DECLARADA de unknowns (determinismo C1).
std::optional<CoupledShape> coupled_shape(const OdeSystem& system) {
  if (system.unknowns.empty() || system.variable.type() != NodeType::Symbol) return std::nullopt;
  if (system.equations.size() != system.unknowns.size()) return std::nullopt;
  CoupledShape shape;
  shape.variable = system.variable;
  std::vector<bool> used(system.equations.size(), false);
  for (const Expression& unknown : system.unknowns) {
    if (unknown.type() != NodeType::Symbol) return std::nullopt;
    long long match = -1;
    for (std::size_t index = 0; index < system.equations.size(); ++index) {
      if (!used[index] && derivative_row_for(system.equations[index], unknown)) {
        match = static_cast<long long>(index);
        break;
      }
    }
    if (match < 0) return std::nullopt;
    used[static_cast<std::size_t>(match)] = true;
    shape.rhs.push_back(system.equations[static_cast<std::size_t>(match)].args()[1]);
    shape.ids.push_back(unknown.symbol_identity());
  }
  return shape;
}

// Condição i: cond_equal(custom_function(id(y_i), {anchor}), value) com anchor/value racionais.
std::optional<std::tuple<Identifier, Rational, Rational>> parse_condition(const Expression& condition) {
  if (condition.type() != NodeType::Fn || condition.fn_kind() != FnKind::EvEqual) return std::nullopt;
  const auto sides = condition.args();
  if (sides.size() != 2 || !is_custom_function(sides[0])) return std::nullopt;
  const auto arguments = sides[0].args();
  if (arguments.size() != 1) return std::nullopt;
  const auto anchor = arguments.front().try_rational();
  const auto value = sides[1].try_rational();
  if (!anchor || !value) return std::nullopt;
  return std::make_tuple(custom_function_name(sides[0]), *anchor, *value);
}

struct InitialValues {
  Rational anchor;
  std::vector<Rational> values;   // em ordem dos unknowns da shape
};

// Condições SUFICIENTES (uma por componente), MESMA âncora racional; faltante/duplicada/não-racional
// devolvem nullopt — o chamador transforma em InvalidArgument (estado explícito, não erro mudo).
std::optional<InitialValues> read_initial(const OdeSystem& system, const CoupledShape& shape) {
  std::vector<std::pair<Identifier, Rational>> found;
  InitialValues initial;
  bool anchored = false;
  for (const Expression& condition : system.conditions) {
    const auto parsed = parse_condition(condition);
    if (!parsed) return std::nullopt;
    const auto [name, anchor, value] = *parsed;
    if (!anchored) { initial.anchor = anchor; anchored = true; }
    else if (!(anchor == initial.anchor)) return std::nullopt;
    for (const auto& seen : found)
      if (seen.first == name) return std::nullopt;          // dois valores para a mesma componente
    found.emplace_back(name, value);
  }
  for (const Identifier& id : shape.ids) {
    std::optional<Rational> value;
    for (const auto& pair : found)
      if (pair.first == id) value = pair.second;
    if (!value) return std::nullopt;                        // condição faltante
    initial.values.push_back(*value);
  }
  return initial;
}

// Substituição estrutural da reta: x -> nó racional EXATO e cada y_j -> racional de `digits` casas.
Expression subst_state(const Expression& expression, const Identifier& var_id,
                       const Expression& x_value,
                       const std::vector<std::pair<Identifier, Expression>>& replacements) {
  if (expression.is_null()) return expression;
  if (expression.type() == NodeType::Symbol && expression.symbol_identity() == var_id)
    return x_value;
  if (is_custom_function(expression)) {
    const auto arguments = expression.args();
    if (arguments.size() == 1 && arguments.front().type() == NodeType::Symbol &&
        arguments.front().symbol_identity() == var_id)
      for (const auto& replacement : replacements)
        if (replacement.first == custom_function_name(expression)) return replacement.second;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (const Expression& argument : expression.args()) {
    const Expression folded = subst_state(argument, var_id, x_value, replacements);
    changed = changed || folded != argument;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expression, children, "ode_subst")) : expression;
}

// Amostra TODAS as retas g_i(x, estado) no nó: cada árvore recebe x literal exato e o estado como
// racional de `digits` casas; sem símbolo livre resta amostragem double compartilhada. Não-finito
// (polo) é SINAL para o controle de passo, igual ao escalar histórico.
std::optional<std::vector<double>> sample_slopes(const CoupledShape& shape, const Rational& t,
                                                 const std::vector<double>& state, long long digits) {
  std::vector<std::pair<Identifier, Expression>> replacements;
  for (std::size_t component = 0; component < state.size(); ++component) {
    const auto value = rational_of_double(state[component], digits);
    if (!value) return std::nullopt;
    replacements.emplace_back(shape.ids[component], canon_rat_expr(*value));
  }
  const Expression x_node = canon_rat_expr(t);
  std::vector<double> slopes;
  for (const Expression& rhs : shape.rhs) {
    const auto substituted =
        subst_state(rhs, shape.variable.symbol_identity(), x_node, replacements);
    const auto sampled = sample_double(substituted, Expression(), Rational(0));
    if (!sampled || !std::isfinite(*sampled)) return std::nullopt;
    slopes.push_back(*sampled);
  }
  return slopes;
}

std::vector<double> state_plus(const std::vector<double>& state, const std::vector<double>& slope,
                               double factor) {
  std::vector<double> next(state.size());
  for (std::size_t component = 0; component < state.size(); ++component)
    next[component] = state[component] + factor * slope[component];
  return next;
}

struct RkStages {
  std::vector<double> k1, k2, k3, k4;
  bool ok = false;
};

RkStages rk4_stages(const CoupledShape& shape, const Rational& t, const std::vector<double>& state,
                    const Rational& h, double h_double, long long digits) {
  RkStages stages;
  const Rational half_h = canon_rat_div(h, Rational(2)).value_or(h);
  const auto k1 = sample_slopes(shape, t, state, digits);
  if (!k1) return stages;
  const auto k2 = sample_slopes(shape, canon_rat_add(t, half_h),
                                state_plus(state, *k1, h_double / 2.0), digits);
  if (!k2) return stages;
  const auto k3 = sample_slopes(shape, canon_rat_add(t, half_h),
                                state_plus(state, *k2, h_double / 2.0), digits);
  if (!k3) return stages;
  const auto k4 = sample_slopes(shape, canon_rat_add(t, h),
                                state_plus(state, *k3, h_double), digits);
  if (!k4) return stages;
  stages.ok = true;
  stages.k1 = *k1;
  stages.k2 = *k2;
  stages.k3 = *k3;
  stages.k4 = *k4;
  return stages;
}

void append_node(Interpolant& interpolant, const Rational& t, const std::vector<double>& state,
                 long long digits) {
  interpolant.nodes.push_back(t);
  for (std::size_t component = 0; component < state.size(); ++component) {
    const auto value = rational_of_double(state[component], digits);
    const Approximation tracked{value.value_or(Rational()), value ? decimal_unit(digits) : Rational(0),
                                BoundKind::Unknown};
    interpolant.values[component].push_back(tracked);
  }
}

Rational rat_abs(const Rational& value) { return value.is_negative() ? canon_rat_neg(value) : value; }

Rational halved(const Rational& value) { return canon_rat_div(value, Rational(2)).value_or(value); }

Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_add(a, canon_rat_neg(b)); }

double double_of(const Rational& value) {
  const auto converted = num_detail::rational_to_double(value);
  return converted.value_or(0.0);
}

enum class Advance { Done, Shrink, Stalled };

struct WalkState {
  Rational current;
  Rational target;
  int direction = 1;              // +1 frente, -1 trás (passo carrega o sinal)
  Rational step;
  Rational min_step;
  std::vector<double> state;      // valores double de todas as componentes
  long long digits = 15;
  long long step_cap = 0;
  long long steps = 0;
  long long shrinks = 0;
  Interpolant* interpolant = nullptr;
};

// Um passo RK4 sobre o ESTADO COMPLETO. Amostra não-finita (polo) => encolhe o passo; abaixo do
// mínimo => parada com a solução parcial preservada nos nós (StepTooSmall é decisão do chamador).
Advance advance_once(WalkState& walk, const CoupledShape& shape) {
  const auto stages = rk4_stages(shape, walk.current, walk.state, walk.step,
                                 double_of(walk.step), walk.digits);
  if (!stages.ok) {
    walk.step = halved(walk.step);
    walk.shrinks++;
    if (rat_abs(walk.step) < walk.min_step || walk.shrinks > 512) return Advance::Stalled;
    return Advance::Shrink;
  }
  const double h = double_of(walk.step);
  for (std::size_t component = 0; component < walk.state.size(); ++component)
    walk.state[component] +=
        h / 6.0 * (stages.k1[component] + 2.0 * stages.k2[component] +
                   2.0 * stages.k3[component] + stages.k4[component]);
  walk.current = canon_rat_add(walk.current, walk.step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  append_node(*walk.interpolant, walk.current, walk.state, walk.digits);
  walk.steps++;
  return Advance::Done;
}

// Interpolação linear entre os nós que cercam `point`: valores em aritmética racional exata sobre
// as amostras; o bound continua Unknown (viés da corda não tem prova aqui — honestidade D10).
Approximation linear_interpolation(const Interpolant& solution, long long component,
                                   const Rational& point) {
  const std::vector<Rational>& nodes = solution.nodes;
  const std::vector<Approximation>& values = solution.values[static_cast<std::size_t>(component)];
  std::size_t index = 0;
  while (index + 1 < nodes.size() && !(point <= nodes[index + 1])) index++;
  if (point == nodes[index] || index + 1 >= nodes.size()) return values[index];
  const Approximation left = values[index], right = values[index + 1];
  const Rational width = rat_sub(nodes[index + 1], nodes[index]);
  const Rational offset = rat_sub(point, nodes[index]);
  const auto fraction = canon_rat_div(offset, width);
  if (!fraction) return left;
  const Rational delta = rat_sub(right.value, left.value);
  const Rational blended = canon_rat_add(left.value, canon_rat_mul(delta, *fraction));
  const Rational error = canon_rat_add(left.error, right.error);
  return Approximation{blended, error, BoundKind::Unknown};
}

// Caminho de integração: âncora precisa ser UMA das bordas do intervalo; passo inicial vem de
// starting_step/max_step ou do padrão 1/10, limitado por max_step quando declarado.
bool prepare_walk(WalkState& walk, const InitialValues& initial, const OdeRange& range,
                  const OdeOptions& options, Interpolant& interpolant) {
  const auto lo = range.lower.try_rational();
  const auto hi = range.upper.try_rational();
  if (!lo || !hi) return false;
  walk.direction = initial.anchor == *lo ? 1 : (initial.anchor == *hi ? -1 : 0);
  if (walk.direction == 0) return false;
  walk.target = walk.direction > 0 ? *hi : *lo;
  Rational magnitude = options.starting_step.value_or(options.max_step.value_or(Rational(1, 10)));
  if (magnitude.is_negative()) magnitude = canon_rat_neg(magnitude);
  if (options.max_step && rat_abs(*options.max_step) < magnitude) magnitude = rat_abs(*options.max_step);
  walk.current = initial.anchor;
  walk.step = canon_rat_mul(magnitude, Rational(walk.direction));
  const long long digits = node_digits(options);
  walk.min_step = decimal_unit(digits < 12 ? digits : 12);
  walk.digits = digits;
  walk.state.clear();
  for (const Rational& value : initial.values) walk.state.push_back(double_of(value));
  walk.step_cap = options.max_steps > 0 ? options.max_steps : options.limits.max_evaluations / 4;
  walk.interpolant = &interpolant;
  append_node(interpolant, walk.current, walk.state, walk.digits);
  return true;
}

OdeSolution run_rk4(const CoupledShape& shape, const InitialValues& initial, const OdeRange& range,
                    const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  if (!prepare_walk(walk, initial, range, options, interpolant)) {
    solution.status = NumericStatus::NotConverged;      // âncora fora das bordas: estado explícito
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  NumericStatus status = NumericStatus::Converged;
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    if (advance_once(walk, shape) == Advance::Stalled) { status = NumericStatus::StepTooSmall; break; }
  }
  if (status == NumericStatus::Converged && walk.current != walk.target)
    status = NumericStatus::EvaluationLimit;            // teto de passos alcançado
  solution.branches.push_back(interpolant);
  solution.status = status;
  solution.reached = walk.current;
  solution.steps = walk.steps;
  solution.evaluations = walk.steps * 4 * initial.values.size();
  solution.failure =
      status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  return solution;
}

}  // namespace

OdeSolution ode_solve_numeric(const OdeSystem& system, const OdeRange& range,
                              const OdeOptions& options) {
  // NUM-03 (method-honesty): multistep/implícito/extrapolação NÃO existem no machinery — devolver
  // RK4 rotulado de outro método seria fingir integração (classe do CPL-07): ausência estruturada.
  if (options.method != OdeMethod::Auto && options.method != OdeMethod::ExplicitRungeKutta)
    return OdeSolution{};
  if (options.difference_order != 0) return OdeSolution{};   // ordem discreta não é este contrato
  const auto shape = coupled_shape(system);
  if (!shape) return OdeSolution{};                   // forma fora do escopo: ausência declarada
  const auto initial = read_initial(system, *shape);
  if (!initial) {
    OdeSolution incomplete;                          // condição insuficiente é ESTADO, não erro mudo
    incomplete.status = NumericStatus::NotConverged;
    incomplete.failure = FailureKind::InvalidArgument;
    return incomplete;
  }
  return run_rk4(*shape, *initial, range, options);
}

Approximation interpolate(const Interpolant& solution, long long component, const Rational& point) {
  if (solution.nodes.empty()) reject("interpolate: interpolante sem nós");
  if (component < 0 || static_cast<std::size_t>(component) >= solution.values.size())
    reject("interpolate: componente fora do alcance");
  if (point < solution.nodes.front() || point > solution.nodes.back())
    reject("interpolate: ponto fora do domínio dos nós (sem extrapolação silenciosa)");
  return linear_interpolation(solution, component, point);
}

}  // namespace symmath