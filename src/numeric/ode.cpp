// Problemas de valor inicial — FASE 5b. Ver include/symmath/numeric/ode.hpp.
//
// Escopo IMPLEMENTADO: equação ESCALAR de primeira ordem y' = g(x, y) na forma canônica
//   equações:  [ Derivative[1][y] == rhs ]        (rhs usa y como custom_function("y", {x}))
//   condições: [ cond_equal(custom_function("y", {a}), v) ]   (v racional, a âncora do intervalo)
//   unknowns:  [ y ], variable: x
// Método: Runge-Kutta clássico (4 estágios) com NÓS RACIONAIS exatos e valores amostrados em double
// pela trajetória compartilhada (num_detail). Cada valor armazenado sai BoundKind::Unknown: o
// integrador sabe o valor, não o erro — rastreio honesto, nunca prova fingida.
// Singularidade (y' = -1/x^2 perto de 0): o passo encolhe até parar => StepTooSmall com a solução
// parcial preservada nos nós e `reached` indicando até onde foi.
// GAPs declarados: sistemas acoplados, ordens != 1, métodos Adams/BDF/extrapolação e condição
// múltipla ficam fora; forma fora do escopo devolve ausência estruturada, jamais resultado mudo.
#include "symmath/numeric/ode.hpp"

#include <cmath>
#include <utility>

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
  long long digits = options.working_digits;
  if (digits < 1) digits = 1;
  if (digits > 15) digits = 15;
  return digits;
}

struct SystemShape {
  Expression rhs;       // lado direito y' = rhs(x, y)
  Expression unknown;   // o próprio y (identidade estrutural)
  Expression variable;  // x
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

std::optional<SystemShape> scalar_shape(const OdeSystem& system) {
  if (system.equations.size() != 1 || system.unknowns.size() != 1 ||
      system.variable.type() != NodeType::Symbol)
    return std::nullopt;
  const Expression& equation = system.equations.front();
  if (equation.type() != NodeType::Fn || equation.fn_kind() != FnKind::EvEqual) return std::nullopt;
  const auto sides = equation.args();
  if (sides.size() != 2 || !is_derivative(sides[0])) return std::nullopt;
  if (!expr_equal(sides[0].args().front(), system.unknowns.front())) return std::nullopt;
  const auto order = single_unit_order(sides[0]);
  if (!order || *order != 1) return std::nullopt;     // só primeira ordem nesta fase
  return SystemShape{sides[1], system.unknowns.front(), system.variable};
}

// Condição y(a) = v: cond_equal(custom_function(id(y), {a}), v) com a e v racionais.
std::optional<std::pair<Rational, Rational>> initial_condition(const OdeSystem& system) {
  if (system.conditions.size() != 1 || system.unknowns.front().type() != NodeType::Symbol)
    return std::nullopt;
  const Expression& condition = system.conditions.front();
  if (condition.type() != NodeType::Fn || condition.fn_kind() != FnKind::EvEqual) return std::nullopt;
  const auto sides = condition.args();
  if (sides.size() != 2 || !is_custom_function(sides[0])) return std::nullopt;
  const auto arguments = sides[0].args();
  if (arguments.size() != 1) return std::nullopt;
  const auto anchor = arguments.front().try_rational();
  const auto value = sides[1].try_rational();
  if (!anchor || !value) return std::nullopt;
  if (custom_function_name(sides[0]) != system.unknowns.front().symbol_identity()) return std::nullopt;
  return std::make_pair(*anchor, *value);
}

// Substituição estrutural para a avaliação da reta: x -> valor racional do nó, y -> valor atual.
Expression subst_rhs(const Expression& expression, const Expression& var, const Identifier& unknown_id,
                     const Expression& x_value, const Expression& y_value) {
  if (expression.is_null()) return expression;
  if (expression.type() == NodeType::Symbol && expression.symbol_identity() == var.symbol_identity())
    return x_value;
  if (is_custom_function(expression) && custom_function_name(expression) == unknown_id) {
    const auto arguments = expression.args();
    if (arguments.size() == 1 && expr_equal(arguments.front(), var)) return y_value;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (const Expression& argument : expression.args()) {
    const Expression folded = subst_rhs(argument, var, unknown_id, x_value, y_value);
    changed = changed || folded != argument;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expression, children, "ode_subst")) : expression;
}

// Amostra g(x, y) na reta: a árvore recebe o nó x como literal RACIONAL EXATO e o estado y como
// racional de `digits` casas; sem símbolo livre resta amostragem double compartilhada.
std::optional<double> slope_at(const SystemShape& shape, const Identifier& unknown_id,
                               const Rational& t, double y, long long digits) {
  const auto y_expression = rational_of_double(y, digits);
  if (!y_expression) return std::nullopt;
  const Expression substituted =
      subst_rhs(shape.rhs, shape.variable, unknown_id, canon_rat_expr(t),
                canon_rat_expr(*y_expression));
  const auto sampled = sample_double(substituted, Expression(), Rational(0));
  if (!sampled || !std::isfinite(*sampled)) return std::nullopt;
  return sampled;
}

struct RkStages {
  double k1 = 0.0, k2 = 0.0, k3 = 0.0, k4 = 0.0;
  bool ok = false;
};

RkStages rk4_stages(const SystemShape& shape, const Identifier& unknown_id, const Rational& t,
                    double y, const Rational& h, double h_double, long long digits) {
  const Rational half_h = canon_rat_div(h, Rational(2)).value_or(h);
  const auto k1 = slope_at(shape, unknown_id, t, y, digits);
  const auto k2 = slope_at(shape, unknown_id, canon_rat_add(t, half_h), y + h_double / 2.0 * k1.value_or(0.0), digits);
  const auto k3 = slope_at(shape, unknown_id, canon_rat_add(t, half_h), y + h_double / 2.0 * k2.value_or(0.0), digits);
  const auto k4 = slope_at(shape, unknown_id, canon_rat_add(t, h), y + h_double * k3.value_or(0.0), digits);
  RkStages stages;
  stages.ok = k1 && k2 && k3 && k4;
  if (stages.ok) { stages.k1 = *k1; stages.k2 = *k2; stages.k3 = *k3; stages.k4 = *k4; }
  return stages;
}

void append_node(Interpolant& interpolant, const Rational& t, double y, long long digits) {
  const auto value = rational_of_double(y, digits);
  const Approximation tracked{value.value_or(Rational()), value ? decimal_unit(digits) : Rational(0),
                              BoundKind::Unknown};
  interpolant.nodes.push_back(t);
  interpolant.values.front().push_back(tracked);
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
  Identifier unknown_id;
  Rational current;
  Rational target;
  int direction = 1;              // +1 frente, -1 trás (passo carrega o sinal)
  Rational step;
  Rational min_step;
  double y = 0.0;
  long long digits = 15;
  long long step_cap = 0;
  long long steps = 0;
  long long shrinks = 0;
  Interpolant* interpolant = nullptr;
};

// Um passo RK4 completo. Amostra não-finita (polo) => encolhe o passo; abaixo do mínimo => parada
// com a solução parcial preservada nos nós (StepTooSmall é decisão do chamador).
Advance advance_once(WalkState& walk, const SystemShape& shape) {
  const auto stages = rk4_stages(shape, walk.unknown_id, walk.current, walk.y, walk.step,
                                 double_of(walk.step), walk.digits);
  if (!stages.ok) {
    walk.step = halved(walk.step);
    walk.shrinks++;
    if (rat_abs(walk.step) < walk.min_step || walk.shrinks > 512) return Advance::Stalled;
    return Advance::Shrink;
  }
  const double h = double_of(walk.step);
  walk.y += h / 6.0 * (stages.k1 + 2.0 * stages.k2 + 2.0 * stages.k3 + stages.k4);
  walk.current = canon_rat_add(walk.current, walk.step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  append_node(*walk.interpolant, walk.current, walk.y, walk.digits);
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
bool prepare_walk(WalkState& walk, const Expression& unknown,
                  const std::pair<Rational, Rational>& condition, const OdeRange& range,
                  const OdeOptions& options, Interpolant& interpolant) {
  const Rational anchor = condition.first;
  const auto lo = range.lower.try_rational();
  const auto hi = range.upper.try_rational();
  if (!lo || !hi) return false;
  walk.direction = anchor == *lo ? 1 : (anchor == *hi ? -1 : 0);
  if (walk.direction == 0 || !condition.second.numerator().fits_long_long()) return false;
  walk.target = walk.direction > 0 ? *hi : *lo;
  Rational magnitude = options.starting_step.value_or(options.max_step.value_or(Rational(1, 10)));
  if (magnitude.is_negative()) magnitude = canon_rat_neg(magnitude);
  if (options.max_step && rat_abs(*options.max_step) < magnitude) magnitude = rat_abs(*options.max_step);
  walk.unknown_id = unknown.symbol_identity();
  walk.current = anchor;
  walk.step = canon_rat_mul(magnitude, Rational(walk.direction));
  const long long digits = node_digits(options);
  walk.min_step = decimal_unit(digits < 12 ? digits : 12);
  walk.digits = digits;
  walk.y = double_of(condition.second);
  walk.step_cap = options.max_steps > 0 ? options.max_steps : options.limits.max_evaluations / 4;
  walk.interpolant = &interpolant;
  append_node(interpolant, anchor, walk.y, walk.digits);
  return true;
}

OdeSolution run_rk4(const SystemShape& shape, const Expression& unknown,
                    const std::pair<Rational, Rational>& condition, const OdeRange& range,
                    const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(1);
  WalkState walk;
  if (!prepare_walk(walk, unknown, condition, range, options, interpolant)) {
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
  solution.evaluations = walk.steps * 4;
  solution.failure =
      status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  return solution;
}

}  // namespace

OdeSolution ode_solve_numeric(const OdeSystem& system, const OdeRange& range,
                              const OdeOptions& options) {
  const auto shape = scalar_shape(system);
  if (!shape) return OdeSolution{};                   // forma fora do escopo: ausência declarada
  const auto condition = initial_condition(system);
  if (!condition) {
    OdeSolution incomplete;                          // condição insuficiente é ESTADO, não erro mudo
    incomplete.status = NumericStatus::NotConverged;
    incomplete.failure = FailureKind::InvalidArgument;
    return incomplete;
  }
  return run_rk4(*shape, system.unknowns.front(), *condition, range, options);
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