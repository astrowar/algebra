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
//   EDO-001:   method=AdaptiveRungeKutta => Dormand–Prince RK5(4)7M com tolerâncias abs_tol/rel_tol
//     por chamada (ausentes => derivadas dos dígitos, piso de certificação 12); tolerância
//     não-positiva vira InvalidArgument; orçamento de tentativas ancora em limits.max_evaluations;
//   EDO-007:   method=Adams => PECE AB4(55,−59,37,−9)/AM4(9,19,−5,1) sobre /24 com bootstrap RK4 e
//     grade uniforme N=ceil(|span|/nominal) (ver run_adams mais abaixo); abs_tol/rel_tol são do
//     controlador ADAPTATIVO e permanecem INERTES aqui — Adams não tem estimativa de erro local,
//     logo NÃO promete tolerância nenhuma (pedir é aceitável; prometer seria fingir);
//   CORRIGIDO: method — pedir BDF/ImplicitRungeKutta/Extrapolation devolve ausência
//     estruturada NotSupported (antes rodava RK4 silencioso: fingir integração, classe do CPL-07);
//     só Auto, ExplicitRungeKutta, (EDO-001) AdaptiveRungeKutta, (EDO-007) Adams, (EDO-R-MULT/DEC-35)
//     RungeKuttaFehlberg45, (L-ODE-NUM) Euler/Heun/RK2/RK3 (fixos de baixa ordem) e
//     (L-ODE-NUM/BDF1) BDF1 (Euler implícito, passo fixo, Newton com Jacobiana FD) e
//     (L-ODE-NUM/BDF2) BDF2 (dois passos, passo fixo, Newton com Jacobiana FD, startup BDF1) e
//     (L-ODE-NUM/BDF3) BDF3 (três passos, passo fixo, Newton com Jacobiana FD, startup RK4 x2) e
//     (L-ODE-NUM/Rosenbrock) Rosenbrock (dois estágios linearmente implícitos, ordem 2,
//     passo fixo, UMA Jacobiana FD por passo, sem Newton) são aceitos;
//     BDF (multistep genérico)/ImplicitRungeKutta/Extrapolation seguem SEM corpo e devolvem ausência (Bogacki-Shampine 3(2) de propósito NÃO existe no enum: tabela pública
//     medida inválida, ver o bloco das tabelas mais abaixo — superfície não nasce sem corpo);
//     difference_order != 0 também vira ausência (não há
//     diferença discreta neste contrato);
//   GAP documentado: goals.accuracy_digits (dígitos dos nós vinham só de working_digits; respeitar
//     agora quando declarado <= teto), goals.precision_digits (nós já são racionais EXATOS — não há
//     precisão a exigir), record_trace (OdeSolution não tem canal de trace; adicionar campo público
//     é decisão coordenada — gap formal).
// GAPs declarados restantes: ordens != 1 directas, BDF/extrapolação/implícito, passo variável no
// multistep Adams (coeficientes exigem grade uniforme — polo em meio-corrida vira StepTooSmall),
// condição múltipla POR componente ou âncora não-racional. Forma fora do
// escopo devolve ausência estruturada, jamais resultado mudo.
// EDO-004: interpolação DENSE Hermite cúbica em `interpolate` usando as derivadas nodais guardadas
// dos estágios JÁ amostrados em cada aceitação (zero novas avaliações, sem recomputar); linhas
// densas ausentes/desalinhadas caem na corda linear histórica.
#include "symmath/numeric/ode.hpp"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "num_detail.hpp"
#include "symmath/core/machine_precision.hpp"   // teto de dígitos derivado da config única

namespace symmath {

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;

struct CoupledShape {
  std::vector<Expression> rhs;    // lado direito de cada y_i' (uma por componente)
  std::vector<Identifier> ids;    // identidade estrutural de cada y_i
  Expression variable;            // x
};

/**
 * @details Extrai a ordem única de um Derivative quando é inteira e cabe em long long.
 * @return Ordem do Derivative, ou std::nullopt para forma ou valor inválido.
 */
std::optional<long long> single_unit_order(const Expression& derivative) {
  if (ast_arg_count(derivative) != 2 || !is_list(ast_arg_at(derivative, 1))) return std::nullopt;
  const Expression orders = ast_arg_at(derivative, 1);   // [função, lista de ordens]
  if (ast_arg_count(orders) != 1) return std::nullopt;
  const auto order = ast_arg_at(orders, 0).try_rational();
  if (!order || !order->is_integer() || !order->numerator().fits_long_long()) return std::nullopt;
  return order->numerator().to_long_long();
}

/**
 * @details Verifica se a equação é uma linha de primeira ordem para o unknown dado.
 * @return true quando a equação é EvEqual(Derivative[1][unknown], rhs).
 */
bool derivative_row_for(const Expression& equation, const Expression& unknown) {
  if (relation_kind_of(equation) != RelationKind::Equal) return false;
  if (ast_arg_count(equation) != 2 || !is_derivative(ast_arg_at(equation, 0))) return false;
  const Expression derivative = ast_arg_at(equation, 0);
  if (ast_arg_count(derivative) == 0 || !expr_equal(ast_arg_at(derivative, 0), unknown)) return false;
  const auto order = single_unit_order(derivative);
  return order && *order == 1;
}

/**
 * @details Pareia cada unknown com exatamente uma equação de primeira ordem, na ordem declarada.
 * @return CoupledShape com lados direitos e identidades, ou std::nullopt para forma fora do escopo.
 */
std::optional<CoupledShape> coupled_shape(const OdeSystem& system) {
  if (system.unknowns.empty() || system.variable.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
  if (system.equations.size() != system.unknowns.size()) return std::nullopt;
  CoupledShape shape;
  shape.variable = system.variable;
  std::vector<bool> used(system.equations.size(), false);
  for (const Expression& unknown : system.unknowns) {
    if (unknown.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
    long long match = -1;
    for (std::size_t index = 0; index < system.equations.size(); ++index) {
      if (!used[index] && derivative_row_for(system.equations[index], unknown)) {
        match = static_cast<long long>(index);
        break;
      }
    }
    if (match < 0) return std::nullopt;
    used[static_cast<std::size_t>(match)] = true;
    shape.rhs.push_back(ast_arg_at(system.equations[static_cast<std::size_t>(match)], 1));
    shape.ids.push_back(unknown.symbol_identity());
  }
  return shape;
}

/**
 * @details Lê uma condição como par identificador, âncora e valor racionais.
 * @return Tupla identificador, âncora e valor, ou std::nullopt para forma não canônica.
 */
std::optional<std::tuple<Identifier, Rational, Rational>> parse_condition(const Expression& condition) {
  if (relation_kind_of(condition) != RelationKind::Equal) return std::nullopt;
  if (ast_arg_count(condition) != 2 || !is_custom_function(ast_arg_at(condition, 0)))
    return std::nullopt;
  const Expression arguments = ast_arg_at(condition, 0);
  if (ast_arg_count(arguments) != 1) return std::nullopt;
  const auto anchor = ast_arg_at(arguments, 0).try_rational();
  const auto value = ast_arg_at(condition, 1).try_rational();
  if (!anchor || !value) return std::nullopt;
  return std::make_tuple(custom_function_name(arguments), *anchor, *value);
}

struct InitialValues {
  Rational anchor;
  std::vector<Rational> values;   // em ordem dos unknowns da shape
};

/**
 * @details Lê condições iniciais suficientes na mesma âncora racional, uma por componente.
 * @return InitialValues na ordem dos unknowns, ou std::nullopt para condição faltante, duplicada ou não racional.
 */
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

/**
 * @details Substitui estruturalmente a variável e os estados por valores racionais.
 * @return Expressão com substituições aplicadas, preservada quando nada muda.
 */
Expression subst_symbol_state(const Expression& expression, const Identifier& var_id,
                       const Expression& x_value,
                       const std::vector<std::pair<Identifier, Expression>>& replacements) {
  if (expression.is_null()) return expression;
  if (expression.type() == identity_of(AtomicNodeType::Symbol) && expression.symbol_identity() == var_id)
    return x_value;
  if (is_custom_function(expression)) {
    if (ast_arg_count(expression) == 1 && ast_arg_at(expression, 0).type() == identity_of(AtomicNodeType::Symbol) &&
        ast_arg_at(expression, 0).symbol_identity() == var_id)
      for (const auto& replacement : replacements)
        if (replacement.first == custom_function_name(expression)) return replacement.second;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression argument = ast_arg_at(expression, ast_arg_i);
    const Expression folded = subst_symbol_state(argument, var_id, x_value, replacements);
    changed = changed || folded != argument;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expression, children, "ode_subst")) : expression;
}

/**
 * @details Amostra todas as retas g_i(x, estado) no nó dado.
 * @param digits dígitos de digitalização do estado.
 * @return Retas em double, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<std::vector<double>> sample_slopes(const CoupledShape& shape, const Rational& t,
                                                 const std::vector<double>& state, long long digits) {
  std::vector<std::pair<Identifier, Expression>> replacements;
  // REVIEW(unhandled)[LIKELY]: sample_slopes returns nullopt when any state component has magnitude >= 1e12 (rational_of_double cap), so integration stalls (StepTooSmall / failed step) even though the double state is finite and the ODE is regular there; expected a digitization path for large finite states or a documented magnitude cap.
  for (std::size_t component = 0; component < state.size(); ++component) {
    const auto value = rational_of_double(state[component], digits);
    if (!value) return std::nullopt;
    replacements.emplace_back(shape.ids[component], canon_rat_expr(*value));
  }
  const Expression x_node = canon_rat_expr(t);
  std::vector<double> slopes;
  for (const Expression& rhs : shape.rhs) {
    const auto substituted =
        subst_symbol_state(rhs, shape.variable.symbol_identity(), x_node, replacements);
    const auto sampled = sample_double(substituted, Expression(), Rational(0));
    if (!sampled || !std::isfinite(*sampled)) return std::nullopt;
    slopes.push_back(*sampled);
  }
  return slopes;
}

/**
 * @details Aplica um fator escalar da reta ao estado componente a componente.
 * @return Novo estado state + factor * slope.
 */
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

/**
 * @details Calcula os quatro estágios de RK4 do passo dado.
 * @return RkStages com k1..k4 quando todas as amostras são finitas, ou ok falso.
 */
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

/**
 * @details Acrecenta um nó racional com os valores do estado ao interpolante.
 * @param digits dígitos de digitalização dos valores.
 */
void append_node(Interpolant& interpolant, const Rational& t, const std::vector<double>& state,
                 long long digits) {
  interpolant.nodes.push_back(t);
  for (std::size_t component = 0; component < state.size(); ++component) {
    const auto value = rational_of_double(state[component], digits);
    const Approximation tracked{value.value_or(Rational()), value ? num_detail::decimal_unit(digits) : Rational(0),
                                BoundKind::Unknown};
    interpolant.values[component].push_back(tracked);
  }
}

/**
 * @details Acrecenta derivadas nodais amostradas ao interpolante quando as linhas densas foram inicializadas.
 * @note Sem inicialização da âncora, o interpolante permanece na corda linear histórica.
 */
void append_slope(Interpolant& interpolant, const std::vector<double>& slopes, long long digits) {
  for (std::size_t component = 0;
       component < slopes.size() && component < interpolant.derivs.size(); ++component) {
    const auto value = rational_of_double(slopes[component], digits);
    const Approximation tracked{value.value_or(Rational()), value ? num_detail::decimal_unit(digits) : Rational(0),
                                BoundKind::Unknown};
    interpolant.derivs[component].push_back(tracked);
  }
}

/**
 * @details Converte um racional em double, com zero quando não convertível.
 * @return Valor double do racional, ou 0.0 em caso de ausência.
 */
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
  long long digits = machine_working_digits();   // inicial derives da config (binary64 → 15 histórico)
  long long step_cap = 0;
  long long steps = 0;
  long long shrinks = 0;
  Interpolant* interpolant = nullptr;
  long long attempts = 0;                       // EDO-001: tentativas totais (aceitas+rejeitadas)
  std::optional<Rational> step_ceiling;         // EDO-001: magnitude máxima por passo declarada
  double tol_abs = 0.0;                         // EDO-001: tolerâncias da norma local (double)
  double tol_rel = 0.0;
  // [NDSOLVE-PARITY] testemunha: maior erro local escalado ACEITO até aqui (≤1 por construção do
  // controlador); rejeições não contam — elas NÃO publicam solução, apenas cobram passo menor.
  double witness = 0.0;
};

// [MEM] Gravação opcional da marcha: com `walk.interpolant` nulo a marcha é
// SILENCIOSA — só propaga o estado (O(1)). Usado pelas trials de shooting,
// que só precisam de y(b) para o resíduo; gravar a trajetória delas era
// trabalho descartado que dominava o pico de heap do BVP.
void record_node(WalkState& walk, const Rational& t, const std::vector<double>& state) {
  if (walk.interpolant != nullptr) append_node(*walk.interpolant, t, state, walk.digits);
}
void record_slope(WalkState& walk, const std::vector<double>& slopes) {
  if (walk.interpolant != nullptr) append_slope(*walk.interpolant, slopes, walk.digits);
}

// Declaração adiantada: o CORTE DE FRONTEIRA é o MESMO mecanismo já validado nas famílias
// adaptativas (`dp_effective_step`, definido mais abaixo) — a rota legada RK4 passa a REUSÁ-LO em vez
// de carregar uma cópia (BUG-SHC-029 / GAP-O).
struct EffectiveStep {
  Rational step;
  double h = 0.0;
};
std::optional<EffectiveStep> dp_effective_step(const WalkState& walk);
Advance shrink_after_pole(WalkState& walk, const Rational& step);

struct OneStepResult {
  std::vector<double> next;
  std::vector<double> right_slope;
};

/**
 * @details Executa um passo puro de RK4 a partir de (t, state) com o passo dado, sem tocar
 * na marcha. É a mesma computação que `advance_once` sempre fez; extraída para a bisseção de
 * eventos re-integrar o passo a partir do seu início com passo reduzido e o mesmo método.
 * A reta direita é reamostrada em (t+h, próximo estado) — k4 é amostrada no estado de
 * estágio y + h·k3, não no nó direito — como em `low_order_one_step`.
 * @return OneStepResult com próximo estado e reta direita reamostrada, ou std::nullopt para
 * qualquer amostra não finita.
 */
std::optional<OneStepResult> rk4_one_step(const CoupledShape& shape, const Rational& t,
                                          const std::vector<double>& state, const Rational& step,
                                          double h, long long digits) {
  const auto stages = rk4_stages(shape, t, state, step, h, digits);
  if (!stages.ok) return std::nullopt;
  OneStepResult result;
  result.next = state;
  for (std::size_t component = 0; component < result.next.size(); ++component)
    result.next[component] +=
        h / 6.0 * (stages.k1[component] + 2.0 * stages.k2[component] +
                   2.0 * stages.k3[component] + stages.k4[component]);
  const auto right = sample_slopes(shape, canon_rat_add(t, step), result.next, digits);
  if (!right) return std::nullopt;
  result.right_slope = *right;
  return result;
}

/**
 * @details Executa um passo RK4 sobre o estado completo, usando o passo efetivo aparado ao alvo.
 * @return Advance indicando conclusão, encolhimento ou parada.
 */
Advance advance_once(WalkState& walk, const CoupledShape& shape) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return Advance::Stalled;
  const Rational step = effective->step;
  const auto stepped = rk4_one_step(shape, walk.current, walk.state, step, effective->h, walk.digits);
  if (!stepped) return shrink_after_pole(walk, step);
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);   // EDO-004: reta reamostrada no estado final
  walk.steps++;
  return Advance::Done;
}

/**
 * @details Encontra o índice do passo que cerca o ponto em nós monótonos, em qualquer sentido de marcha.
 * @param nodes nós monótonos, condição verificada pelo chamador.
 * @param point ponto de avaliação.
 * @return Índice do nó inicial do passo que cerca point.
 */
std::size_t bracket_index(const std::vector<Rational>& nodes, const Rational& point) {
  const bool descendente = nodes.front() > nodes.back();
  std::size_t index = 0;
  while (index + 1 < nodes.size() &&
         (descendente ? nodes[index + 1] > point : !(point <= nodes[index + 1])))
    index++;
  return index;
}

/**
 * @details Interpola linearmente entre os nós que cercam o ponto em aritmética racional exata.
 * @return Approximation com bound Unknown, pois a corda não tem prova de viés.
 * @note Nós ambíguos são recusados pelo chamador, nunca chegam aqui.
 */
Approximation linear_interpolation(const Interpolant& solution, long long component,
                                   const Rational& point) {
  const std::vector<Rational>& nodes = solution.nodes;
  const std::vector<Approximation>& values = solution.values[static_cast<std::size_t>(component)];
  if (nodes.size() == 1) return values.front();
  const std::size_t index = bracket_index(nodes, point);
  if (point == nodes[index] || index + 1 >= nodes.size()) return values[index];
  const Approximation left = values[index], right = values[index + 1];
  const Rational width = detail::rat_sub(nodes[index + 1], nodes[index]);
  const Rational offset = detail::rat_sub(point, nodes[index]);
  const auto fraction = canon_rat_div(offset, width);
  if (!fraction) return left;
  const Rational delta = detail::rat_sub(right.value, left.value);
  const Rational blended = canon_rat_add(left.value, canon_rat_mul(delta, *fraction));
  const Rational error = canon_rat_add(left.error, right.error);
  return Approximation{blended, error, BoundKind::Unknown};
}

/**
 * @details Prepara a marcha de integração a partir da âncora, do passo inicial e das opções.
 * @return true quando a âncora é uma borda e a marcha foi preparada.
 */
bool prepare_walk(WalkState& walk, const InitialValues& initial, const OdeRange& range,
                  const OdeOptions& options, Interpolant& interpolant,
                  const CoupledShape& shape, bool record = true) {
  const auto lo = range.lower.try_rational();
  const auto hi = range.upper.try_rational();
  if (!lo || !hi) return false;
  walk.direction = initial.anchor == *lo ? 1 : (initial.anchor == *hi ? -1 : 0);
  if (walk.direction == 0) return false;
  walk.target = walk.direction > 0 ? *hi : *lo;
  Rational magnitude = options.starting_step.value_or(options.max_step.value_or(Rational(1, 10)));
  if (options.requested_steps && *options.requested_steps > 0) {
    // Passo derivado do número de subintervalos desejado: |alvo - âncora| / steps.
    // Usa `initial.anchor` (walk.current só é atribuído abaixo — lê-lo aqui
    // dera span 0 para âncora em hi e passo 0, quebrando o walk para trás).
    const auto derived = canon_rat_div(detail::rat_abs(detail::rat_sub(walk.target, initial.anchor)),
                                       Rational(*options.requested_steps));
    if (derived) magnitude = *derived;
  }
  // REVIEW(contract)[LIKELY]: a negative starting_step is silently negated and a zero step is not rejected (prepare_walk then stalls / invalidates the grid); expected InvalidArgument for starting_step <= 0, as run_second_order_bvp already does.
  if (magnitude.is_negative()) magnitude = canon_rat_neg(magnitude);
  if (options.max_step && detail::rat_abs(*options.max_step) < magnitude) magnitude = detail::rat_abs(*options.max_step);
  walk.current = initial.anchor;
  walk.step = canon_rat_mul(magnitude, Rational(walk.direction));
  walk.step_ceiling = magnitude;
  const long long digits = num_detail::effective_digits(options);
  walk.min_step = num_detail::decimal_unit(digits < 12 ? digits : 12);
  walk.digits = digits;
  walk.state.clear();
  for (const Rational& value : initial.values) walk.state.push_back(double_of(value));
  walk.step_cap = options.max_steps > 0 ? options.max_steps : options.limits.max_evaluations / 4;
  // Marcha silenciosa: nenhum Interpolant — só o estado final interessa (trial de shooting).
  walk.interpolant = record ? &interpolant : nullptr;
  if (!record) return true;
  // [MEM] Reserva pela contagem nominal de passos (faixa/passo inicial): elimina as
  // reálocações por duplicação dos vetores de Approximation (entrada ~104 B; o pico do
  // BVP era dominado por push_back). Estimativa por double é só um hint de capacidade —
  // nunca afeta o resultado; teto absoluto evita reserva absurda em passos minúsculos.
  const double span = double_of(detail::rat_abs(detail::rat_sub(walk.target, walk.current)));
  const double mag = double_of(magnitude);
  if (std::isfinite(span) && std::isfinite(mag) && mag > 0.0) {
    const std::size_t reserve_count =
        std::min(static_cast<std::size_t>(std::ceil(span / mag)) + 1, std::size_t{1} << 18);
    interpolant.nodes.reserve(reserve_count);
    for (auto& component_values : interpolant.values) component_values.reserve(reserve_count);
  }
  append_node(interpolant, walk.current, walk.state, walk.digits);
  // EDO-004: âncorta a linha DENSE com a derivada da própria âncora (amostrada, sem novo método).
  const auto anchor_slope = sample_slopes(shape, walk.current, walk.state, digits);
  if (anchor_slope) {
    interpolant.derivs.resize(initial.values.size());
    for (auto& component_derivs : interpolant.derivs)
      component_derivs.reserve(interpolant.nodes.capacity());
    append_slope(interpolant, *anchor_slope, digits);
  }
  return true;
}

// ============ [L-ODE-NUM/WHEN-EVENT] Detecção de eventos nos métodos FIXOS ============
// Só RK4 clássico (Auto/ExplicitRungeKutta) e Euler/Heun/RK2/RK3: o bracket é o passo fixo
// já dado e a bisseção re-integra a partir do início desse passo com o MESMO método
// (`rk4_one_step`/`low_order_one_step`, passo reduzido). Sem `event_function` o laço abaixo
// é o laço histórico (advance + teto de passos) e `events` sai vazio.
// Declarações adiantadas: as tabelas de baixa ordem vivem na seção seguinte a esta.
enum class LowOrderMethod;
int low_order_stages(LowOrderMethod method);
std::optional<OneStepResult> low_order_one_step(const CoupledShape& shape, const Rational& t,
                                                const std::vector<double>& state,
                                                const Rational& step, double h, long long digits,
                                                LowOrderMethod method);
Advance advance_low_order(WalkState& walk, const CoupledShape& shape, LowOrderMethod method);
constexpr int kEventBisectionMaxIterations = 60;   // teto da bisseção; 2^-60 << 1e-10 (padrão)

enum class FixedStepKind { Rk4, LowOrder };

/**
 * @details Despacha um passo puro para o método fixo da marcha (RK4 ou baixa ordem).
 * @return OneStepResult com próximo estado e reta direita, ou std::nullopt para amostra
 * não finita.
 */
std::optional<OneStepResult> fixed_one_step(FixedStepKind kind, LowOrderMethod method,
                                            const CoupledShape& shape, const Rational& t,
                                            const std::vector<double>& state, const Rational& step,
                                            double h, long long digits) {
  if (kind == FixedStepKind::Rk4)
    return rk4_one_step(shape, t, state, step, h, digits);
  return low_order_one_step(shape, t, state, step, h, digits, method);
}

/**
 * @details Amostra g(t, estado) com a mesma substituição estrutural das retas (variável e
 * custom_functions dos estados por valores racionais digitalizados).
 * @return Valor em double, ou std::nullopt para amostra ausente/não finita (sem palpite).
 */
std::optional<double> sample_event(const CoupledShape& shape, const Expression& event,
                                   const Rational& t, const std::vector<double>& state,
                                   long long digits) {
  std::vector<std::pair<Identifier, Expression>> replacements;
  for (std::size_t component = 0; component < state.size(); ++component) {
    const auto value = rational_of_double(state[component], digits);
    if (!value) return std::nullopt;
    replacements.emplace_back(shape.ids[component], canon_rat_expr(*value));
  }
  const auto substituted =
      subst_symbol_state(event, shape.variable.symbol_identity(), canon_rat_expr(t), replacements);
  const auto sampled = sample_double(substituted, Expression(), Rational(0));
  if (!sampled || !std::isfinite(*sampled)) return std::nullopt;
  return *sampled;
}

/**
 * @details Constrói um evento publicado com o estado digitalizado como os nós (Unknown).
 * @return OdeEventHit com tempo, estado e valor g amostrado.
 */
OdeEventHit make_event_hit(const Rational& t, const std::vector<double>& state, double value,
                           long long digits) {
  OdeEventHit hit;
  hit.time = t;
  hit.value = value;
  for (const double component : state) {
    const auto value_rational = rational_of_double(component, digits);
    hit.state.push_back(Approximation{value_rational.value_or(Rational()),
                                      value_rational ? num_detail::decimal_unit(digits)
                                                     : Rational(0),
                                      BoundKind::Unknown});
  }
  return hit;
}

/**
 * @details Localiza por bisseção um cruzamento já Bracketado (sinais estritos opostos nos
 * extremos). Cada ponto-médio re-integra a partir do INÍCIO do passo com o mesmo método e
 * passo reduzido (t_mid - t_start). Para quando a largura do bracket <= `tolerance` (em t)
 * ou após `kEventBisectionMaxIterations` iterações; publica a ponta com menor |g| amostrada.
 * Zero exato no ponto-médio é aceito de imediato. Falha de re-integração/amostragem não
 * adivinha: devolve outcome sem evento.
 * @return EventBisectionOutcome com `found` true quando um evento foi localizado (em `hits`),
 * juntamente com as tentativas de bisseção consumidas; `found` false em falha, sem publicar.
 */
struct EventBisectionOutcome {
  bool found = false;
  std::vector<OdeEventHit> hits;
  long long bisection_steps = 0;
};

EventBisectionOutcome locate_event_by_bisection(FixedStepKind kind, LowOrderMethod method,
                                                const CoupledShape& shape,
                                                const Expression& event, const Rational& t_start,
                                                const std::vector<double>& state_start,
                                                const Rational& t_end,
                                                const std::vector<double>& state_end, double g_start,
                                                double g_end, long long digits, double tolerance) {
  EventBisectionOutcome outcome;
  if (g_start == 0.0 || g_end == 0.0) return outcome;   // chamador trata zero de nó; aqui só bracket
  Rational lo_t = t_start, hi_t = t_end;
  std::vector<double> lo_state = state_start, hi_state = state_end;
  double lo_g = g_start;
  Rational best_t = std::fabs(g_start) <= std::fabs(g_end) ? t_start : t_end;
  std::vector<double> best_state = std::fabs(g_start) <= std::fabs(g_end) ? state_start : state_end;
  double best_g = std::fabs(g_start) <= std::fabs(g_end) ? g_start : g_end;
  for (int iteration = 0; iteration < kEventBisectionMaxIterations; ++iteration) {
    const auto width = num_detail::rational_to_double(detail::rat_sub(hi_t, lo_t));
    if (!width || std::fabs(*width) <= tolerance) break;
    const auto mid = canon_rat_div(canon_rat_add(lo_t, hi_t), Rational(2));
    if (!mid || *mid == lo_t || *mid == hi_t) break;
    const Rational step = canon_rat_sub(*mid, t_start);
    const auto h = num_detail::rational_to_double(step);
    if (!h || *h == 0.0) break;
    const auto stepped = fixed_one_step(kind, method, shape, t_start, state_start, step, *h,
                                        digits);
    if (!stepped) return outcome;   // re-integração falhou: nunca publicar posição chutada
    ++outcome.bisection_steps;
    const auto g_mid = sample_event(shape, event, *mid, stepped->next, digits);
    if (!g_mid) return outcome;   // g não amostrável no ponto-médio: bracket não decidível
    if (*g_mid == 0.0) {
      outcome.hits.push_back(make_event_hit(*mid, stepped->next, 0.0, digits));
      outcome.found = true;
      return outcome;
    }
    if (std::fabs(*g_mid) < std::fabs(best_g)) {
      best_t = *mid; best_state = stepped->next; best_g = *g_mid;
    }
    if ((*g_mid < 0.0) == (lo_g < 0.0)) {
      lo_t = *mid; lo_state = stepped->next; lo_g = *g_mid;
    } else {
      hi_t = *mid; hi_state = stepped->next;
    }
  }
  outcome.hits.push_back(make_event_hit(best_t, best_state, best_g, digits));
  outcome.found = true;
  return outcome;
}

/**
 * @details Integra por um método FIXO (RK4 ou baixa ordem) com detecção de evento opcional.
 * Sem evento: laço histórico. Com evento: g é amostrado na âncora e em cada nó aceito;
 * zero exato no nó é publicado uma vez (na criação do nó); troca de sinal estrita entre os
 * extremos do passo vai para `locate_event_by_bisection`; `stop_on_event` para após o passo
 * que contém o evento (nó do fim publicado). Amostra não-finita de g desliga a detecção só
 * dos passos adjacentes — sem sinal dos dois lados não há bracket.
 * @return OdeSolution com a branch, status/alcance/passos/avaliações e `events` (quando há).
 */
OdeSolution run_fixed_step(const CoupledShape& shape, const InitialValues& initial,
                           const OdeRange& range, const OdeOptions& options, FixedStepKind kind,
                           LowOrderMethod method) {
  OdeSolution solution;
  if (options.event_function) {
    if (options.event_function->is_null() || !std::isfinite(options.event_tolerance) ||
        options.event_tolerance <= 0.0) {
      solution.status = NumericStatus::NotConverged;
      solution.failure = FailureKind::InvalidArgument;   // evento malformado: sem branches
      return solution;
    }
  }
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
    solution.status = NumericStatus::NotConverged;      // âncora fora das bordas: estado explícito
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  const bool has_event = options.event_function.has_value();
  std::vector<OdeEventHit> hits;
  long long bisection_steps = 0;
  std::optional<double> prev_g;
  bool stopped_on_event = false;
  if (has_event) {
    const auto g_anchor = sample_event(shape, *options.event_function, walk.current, walk.state,
                                       walk.digits);
    if (!g_anchor) {   // g não amostrável na âncora: monitorar seria fingir
      solution.status = NumericStatus::NotConverged;
      solution.failure = FailureKind::InvalidArgument;
      return solution;
    }
    prev_g = *g_anchor;
    if (*g_anchor == 0.0) {
      hits.push_back(make_event_hit(walk.current, walk.state, 0.0, walk.digits));
      if (options.stop_on_event) stopped_on_event = true;
    }
  }
  NumericStatus status = NumericStatus::Converged;
  while (!stopped_on_event && walk.current != walk.target && walk.steps < walk.step_cap) {
    const Rational t_start = walk.current;
    const std::vector<double> state_start = walk.state;
    const Advance advance = kind == FixedStepKind::Rk4 ? advance_once(walk, shape)
                                                       : advance_low_order(walk, shape, method);
    if (advance == Advance::Stalled) { status = NumericStatus::StepTooSmall; break; }
    if (advance != Advance::Done || !has_event || !prev_g) continue;
    const auto g_end = sample_event(shape, *options.event_function, walk.current, walk.state,
                                    walk.digits);
    if (!g_end) { prev_g.reset(); continue; }   // sem sinal do lado direito: sem bracket
    bool found = false;
    if (*g_end == 0.0) {
      hits.push_back(make_event_hit(walk.current, walk.state, 0.0, walk.digits));
      found = true;
    } else if (*prev_g != 0.0 && ((*prev_g < 0.0) != (*g_end < 0.0))) {
      const EventBisectionOutcome outcome =
          locate_event_by_bisection(kind, method, shape, *options.event_function, t_start,
                                    state_start, walk.current, walk.state, *prev_g, *g_end,
                                    walk.digits, options.event_tolerance);
      // Tentativas consumidas contam mesmo quando a bisseção falha (como na passagem
      // por referência original); só a publicação do evento depende de `found`.
      bisection_steps += outcome.bisection_steps;
      if (outcome.found) {
        for (const OdeEventHit& hit : outcome.hits) hits.push_back(hit);
        found = true;
      }
    }
    prev_g = *g_end;
    if (found && options.stop_on_event) stopped_on_event = true;
  }
  if (status == NumericStatus::Converged && walk.current != walk.target && !stopped_on_event)
    status = NumericStatus::EvaluationLimit;            // teto de passos alcançado
  solution.branches.push_back(interpolant);
  solution.status = status;
  solution.reached = walk.current;
  solution.steps = walk.steps;
  const long long stages_per_step =
      kind == FixedStepKind::Rk4 ? 5 : low_order_stages(method) + 1;   // +1 = reamostragem de borda
  solution.evaluations = (walk.steps + bisection_steps) * stages_per_step *
                         static_cast<long long>(initial.values.size());
  solution.events = std::move(hits);
  solution.failure =
      status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  return solution;
}

// `run_rk4` é definido abaixo, na seção de baixa ordem, onde o enumerador LowOrderMethod
// (passado apenas como placeholder no ramo RK4) já está declarado.

// ============ L-ODE-NUM: explícitos de baixa ordem, passo fixo (Euler/Heun/RK2/RK3) ============
// Mesmo contrato de `run_rk4`: `prepare_walk` (âncora/passo inicial), `dp_effective_step`
// (passo aparado ao alvo), `shrink_after_pole` em polo e nós BoundKind::Unknown. Tabelas
// (ordem verificada por condições de ordem, não por memória):
//   Euler: y += h·k1                                                          ordem 1
//   Heun:  y += h/2·(k1 + k2), k2 em (t+h, y + h·k1)                          ordem 2
//   RK2:   y += h·k2, k2 em (t+h/2, y + h/2·k1) [ponto médio]                 ordem 2
//   RK3:   y += h/6·(k1 + 4k2 + k3), k2 em (t+h/2, y + h/2·k1),
//          k3 em (t+h, y − h·k1 + 2h·k2) [Kutta clássico]                     ordem 3
// A reta densa (EDO-004) é reamostrada no estado FINAL do passo — como no PECE do Adams —
// pois os últimos estágios de Heun/RK3 avaliam o estado predito/intermediário, não o final.
// Avaliações por passo aceito = estágios + 1 (reamostragem de borda).
enum class LowOrderMethod { Euler, Heun, RK2, RK3 };

/**
 * @details Devolve quantos estágios o método de baixa ordem amostra por passo.
 * @return Número de estágios (1, 2 ou 3).
 */
int low_order_stages(LowOrderMethod method) {
  switch (method) {
    case LowOrderMethod::Euler: return 1;
    case LowOrderMethod::Heun: return 2;
    case LowOrderMethod::RK2: return 2;
    case LowOrderMethod::RK3: return 3;
  }
  return 1;
}

/**
 * @details Mapeia o OdeMethod público para o método interno de baixa ordem.
 * @return Método correspondente; chamador só invoca para Euler/Heun/RK2/RK3.
 */
LowOrderMethod low_order_method_of(OdeMethod method) {
  switch (method) {
    case OdeMethod::Heun: return LowOrderMethod::Heun;
    case OdeMethod::RK2: return LowOrderMethod::RK2;
    case OdeMethod::RK3: return LowOrderMethod::RK3;
    case OdeMethod::Euler: default: return LowOrderMethod::Euler;
  }
}

/**
 * @details Executa um passo puro explícito de baixa ordem a partir de (t, state), sem tocar
 * na marcha: mesma computação que `advance_low_order` sempre fez (estágios + reamostragem de
 * borda), extraída para a bisseção de eventos re-integrar com o mesmo método.
 * @return OneStepResult com próximo estado e reta direita reamostrada, ou std::nullopt para
 * amostra não finita.
 */
std::optional<OneStepResult> low_order_one_step(const CoupledShape& shape, const Rational& t,
                                                const std::vector<double>& state,
                                                const Rational& step, double h, long long digits,
                                                LowOrderMethod method) {
  OneStepResult result;
  const Rational half_h = canon_rat_div(step, Rational(2)).value_or(step);
  const Rational t_next = canon_rat_add(t, step);
  const auto k1 = sample_slopes(shape, t, state, digits);
  if (!k1) return std::nullopt;
  switch (method) {
    case LowOrderMethod::Euler:
      result.next = state_plus(state, *k1, h);
      break;
    case LowOrderMethod::Heun: {
      const auto k2 = sample_slopes(shape, t_next, state_plus(state, *k1, h), digits);
      if (!k2) return std::nullopt;
      result.next.assign(state.size(), 0.0);
      for (std::size_t component = 0; component < result.next.size(); ++component)
        result.next[component] = state[component] + h / 2.0 * ((*k1)[component] + (*k2)[component]);
      break;
    }
    case LowOrderMethod::RK2: {
      const auto k2 = sample_slopes(shape, canon_rat_add(t, half_h),
                                    state_plus(state, *k1, h / 2.0), digits);
      if (!k2) return std::nullopt;
      result.next = state_plus(state, *k2, h);
      break;
    }
    case LowOrderMethod::RK3: {
      const auto k2 = sample_slopes(shape, canon_rat_add(t, half_h),
                                    state_plus(state, *k1, h / 2.0), digits);
      if (!k2) return std::nullopt;
      const auto k3 = sample_slopes(shape, t_next,
                                    state_plus(state_plus(state, *k1, -h), *k2, 2.0 * h), digits);
      if (!k3) return std::nullopt;
      result.next.assign(state.size(), 0.0);
      for (std::size_t component = 0; component < result.next.size(); ++component)
        result.next[component] = state[component] +
            h / 6.0 * ((*k1)[component] + 4.0 * (*k2)[component] + (*k3)[component]);
      break;
    }
  }
  const auto right = sample_slopes(shape, t_next, result.next, digits);
  if (!right) return std::nullopt;
  result.right_slope = *right;
  return result;
}

/**
 * @details Executa um passo explícito de baixa ordem sobre o estado completo.
 * @return Advance indicando conclusão, encolhimento ou parada (mesmo protocolo de advance_once).
 */
Advance advance_low_order(WalkState& walk, const CoupledShape& shape, LowOrderMethod method) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return Advance::Stalled;
  const Rational step = effective->step;
  const auto stepped =
      low_order_one_step(shape, walk.current, walk.state, step, effective->h, walk.digits, method);
  if (!stepped) return shrink_after_pole(walk, step);
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);
  walk.steps++;
  return Advance::Done;
}

/**
 * @details Integra o sistema por um método explícito de baixa ordem com passo fixo aparado ao alvo.
 * @return OdeSolution com o mesmo contrato de run_rk4 (ramos, status, alcance, passos e avaliações).
 */
OdeSolution run_low_order(const CoupledShape& shape, const InitialValues& initial,
                          const OdeRange& range, const OdeOptions& options,
                          LowOrderMethod method) {
  return run_fixed_step(shape, initial, range, options, FixedStepKind::LowOrder, method);
}

/**
 * @details Integra o sistema por RK4 clássico com passo fixo aparado ao alvo.
 * @return OdeSolution com ramos, status, alcance, passos e avaliações.
 */
OdeSolution run_rk4(const CoupledShape& shape, const InitialValues& initial, const OdeRange& range,
                    const OdeOptions& options) {
  return run_fixed_step(shape, initial, range, options, FixedStepKind::Rk4,
                        LowOrderMethod::Euler);   // método ignorado no ramo RK4
}

// ============ L-ODE-NUM/BDF1: Euler implícito (BDF de ordem 1), passo fixo ============
// y_{n+1} = y_n + h·f(t_{n+1}, y_{n+1})  ⇔  G(y) = y − y_n − h·f(t_{n+1}, y) = 0.
// Passo fixo como nos explícitos de baixa ordem: `prepare_walk` (âncora/passo inicial) e
// `dp_effective_step` (apenas aparado ao alvo); sem encolhimento e sem controle adaptativo.
// Newton com chute inicial preditor de Euler (y_n + h·f(t_n, y_n)) e Jacobiana por DIFERENÇAS
// FINITAS à frente, J = I − h·Df/Dy, perturbação δ_j = 1e-6·max(1, |y_j|) (sem Jacobiana
// analítica): a coluna j vem de UMA amostra extra em y + δ_j·e_j. Convergência medida no
// RESÍDUO (não só no passo): max_i |G_i| ≤ 1e-10, checada antes de cada correção e uma vez
// após a última; teto de 50 correções de Newton. O sistema linear J·correção = −G é
// resolvido por eliminação gaussiana com pivoteo parcial (pivô ≤ 1e-14 ⇒ singular ⇒ falha
// do passo). Nós seguem BoundKind::Unknown, como nos demais métodos fixos.
// Falha de Newton (teto, pivô singular ou amostra não finita) NÃO encolhe o passo nem
// publica trajetória parcial: `run_bdf1` devolve status NotConverged com
// failure == ResourceLimit — o canal que os métodos desta família usam para não-
// convergência — e `branches` VAZIO; teto de passos ⇒ EvaluationLimit, também sem ramo.
// Só uma marcha que atinge o alvo publica a branch.
constexpr int kBdf1NewtonMaxIterations = 50;      // teto de correções de Newton por passo
constexpr double kBdf1NewtonTolerance = 1e-10;    // tolerância do resíduo max_i |G_i|
constexpr double kBdf1JacobianPerturbation = 1e-6;   // δ_j / max(1, |y_j|), diferenças finitas
constexpr double kBdf1PivotFloor = 1e-14;         // pivô gaussiano abaixo disto é singular

struct Bdf1Run {
  long long evaluations = 0;   // amostras escalares contadas (componentes incluídas)
};

/**
 * @details Amostra as retas contando cada chamada no contador de avaliações do BDF1.
 * @return Retas em double, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<std::vector<double>> bdf1_sample(const CoupledShape& shape, const Rational& t,
                                               const std::vector<double>& state, long long digits,
                                               Bdf1Run& run) {
  run.evaluations += static_cast<long long>(state.size());
  return sample_slopes(shape, t, state, digits);
}

struct Bdf1Residual {
  std::vector<double> residual;   // G(y) = y − y_n − h·f(t_{n+1}, y)
  std::vector<double> slope;      // f(t_{n+1}, y) da mesma amostra
};

/**
 * @details Avalia o resíduo G no iterado dado, junto com a reta que o gerou.
 * @return Resíduo e reta, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<Bdf1Residual> bdf1_residual(const CoupledShape& shape, const Rational& t_next,
                                          const std::vector<double>& state,
                                          const std::vector<double>& y_old, double h,
                                          long long digits, Bdf1Run& run) {
  const auto slope = bdf1_sample(shape, t_next, state, digits, run);
  if (!slope) return std::nullopt;
  Bdf1Residual evaluation;
  evaluation.slope = *slope;
  evaluation.residual.assign(state.size(), 0.0);
  for (std::size_t component = 0; component < state.size(); ++component) {
    evaluation.residual[component] =
        state[component] - y_old[component] - h * (*slope)[component];
    if (!std::isfinite(evaluation.residual[component])) return std::nullopt;
  }
  return evaluation;
}

/**
 * @details Resolve J·x = rhs por eliminação gaussiana com pivoteo parcial, em double.
 * @return Solução finita, ou std::nullopt para pivô singular ou entrada não finita.
 */
std::optional<std::vector<double>> solve_dense_system(std::vector<std::vector<double>> matrix,
                                                      std::vector<double> rhs) {
  const std::size_t dimension = rhs.size();
  if (dimension == 0 || matrix.size() != dimension) return std::nullopt;
  for (const std::vector<double>& row : matrix)
    if (row.size() != dimension) return std::nullopt;
  std::vector<double> solution;
  for (std::size_t column = 0; column < dimension; ++column) {
    std::size_t pivot_row = column;
    double best = std::fabs(matrix[column][column]);
    for (std::size_t row = column + 1; row < dimension; ++row)
      if (std::fabs(matrix[row][column]) > best) {
        best = std::fabs(matrix[row][column]);
        pivot_row = row;
      }
    if (!std::isfinite(best) || best <= kBdf1PivotFloor) return std::nullopt;
    if (pivot_row != column) {
      std::swap(matrix[pivot_row], matrix[column]);
      std::swap(rhs[pivot_row], rhs[column]);
    }
    for (std::size_t row = column + 1; row < dimension; ++row) {
      const double factor = matrix[row][column] / matrix[column][column];
      if (factor == 0.0) continue;
      for (std::size_t entry = column; entry < dimension; ++entry)
        matrix[row][entry] -= factor * matrix[column][entry];
      rhs[row] -= factor * rhs[column];
    }
  }
  solution.assign(dimension, 0.0);
  for (std::size_t index = dimension; index-- > 0;) {
    double accumulator = rhs[index];
    for (std::size_t entry = index + 1; entry < dimension; ++entry)
      accumulator -= matrix[index][entry] * solution[entry];
    solution[index] = accumulator / matrix[index][index];
    if (!std::isfinite(solution[index])) return std::nullopt;
  }
  return solution;
}

/**
 * @details Avança um passo de BDF1 por Newton, partindo do preditor de Euler.
 * @return OneStepResult com estado convergido e reta do nó direito, ou std::nullopt em
 * teto, pivô singular ou amostra não finita (o chamador recusa sem publicar trajetória).
 */
std::optional<OneStepResult> bdf1_newton_step(const CoupledShape& shape, const Rational& t,
                                              const std::vector<double>& y_old,
                                              const Rational& step, double h, long long digits,
                                              Bdf1Run& run) {
  const Rational t_next = canon_rat_add(t, step);
  const auto predictor_slope = bdf1_sample(shape, t, y_old, digits, run);
  if (!predictor_slope) return std::nullopt;
  std::vector<double> state = state_plus(y_old, *predictor_slope, h);
  for (int iteration = 0; iteration < kBdf1NewtonMaxIterations; ++iteration) {
    const auto evaluation = bdf1_residual(shape, t_next, state, y_old, h, digits, run);
    if (!evaluation) return std::nullopt;
    double worst = 0.0;
    for (const double value : evaluation->residual) worst = std::max(worst, std::fabs(value));
    if (worst <= kBdf1NewtonTolerance)
      return OneStepResult{state, evaluation->slope};   // reta já amostrada no iterado convergido
    std::vector<std::vector<double>> jacobian(state.size(), std::vector<double>(state.size(), 0.0));
    for (std::size_t column = 0; column < state.size(); ++column) {
      const double delta = kBdf1JacobianPerturbation * std::max(1.0, std::fabs(state[column]));
      std::vector<double> perturbed = state;
      perturbed[column] += delta;
      const auto perturbed_slope = bdf1_sample(shape, t_next, perturbed, digits, run);
      if (!perturbed_slope) return std::nullopt;
      for (std::size_t row = 0; row < state.size(); ++row)
        jacobian[row][column] = (row == column ? 1.0 : 0.0) -
                                h * ((*perturbed_slope)[row] - evaluation->slope[row]) / delta;
    }
    std::vector<double> rhs(state.size());
    for (std::size_t component = 0; component < state.size(); ++component)
      rhs[component] = -evaluation->residual[component];
    const auto correction = solve_dense_system(jacobian, rhs);
    if (!correction) return std::nullopt;
    for (std::size_t component = 0; component < state.size(); ++component) {
      state[component] += (*correction)[component];
      if (!std::isfinite(state[component])) return std::nullopt;
    }
  }
  // Checagem final após a última correção permitida: só publica iterado dentro da tolerância.
  const auto final_evaluation = bdf1_residual(shape, t_next, state, y_old, h, digits, run);
  if (!final_evaluation) return std::nullopt;
  double worst = 0.0;
  for (const double value : final_evaluation->residual) worst = std::max(worst, std::fabs(value));
  if (worst > kBdf1NewtonTolerance) return std::nullopt;
  return OneStepResult{state, final_evaluation->slope};
}

/**
 * @details Executa um passo BDF1 sobre o estado completo, usando o passo efetivo aparado ao alvo.
 * @return true quando o nó foi completado; false em qualquer falha de Newton (sem encolhimento).
 */
bool advance_bdf1(WalkState& walk, const CoupledShape& shape, Bdf1Run& run) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return false;
  const Rational step = effective->step;
  const auto stepped =
      bdf1_newton_step(shape, walk.current, walk.state, step, effective->h, walk.digits, run);
  if (!stepped) return false;
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);
  walk.steps++;
  return true;
}

/**
 * @details Integra o sistema por BDF1 (Euler implícito) com passo fixo aparado ao alvo.
 * @return OdeSolution com a branch apenas quando o alvo é atingido; em qualquer falha,
 *         status não-convergido, failure ResourceLimit e `branches` vazio (sem parcial).
 */
OdeSolution run_bdf1(const CoupledShape& shape, const InitialValues& initial,
                     const OdeRange& range, const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  Bdf1Run run;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
    solution.status = NumericStatus::NotConverged;      // âncora fora das bordas: estado explícito
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  bool newton_failed = false;
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    if (!advance_bdf1(walk, shape, run)) { newton_failed = true; break; }
  }
  solution.status = newton_failed ? NumericStatus::NotConverged
                                  : (walk.current != walk.target ? NumericStatus::EvaluationLimit
                                                                 : NumericStatus::Converged);
  solution.reached = walk.current;   // escalar: último nó aceito, não trajetória publicada
  solution.steps = walk.steps;
  solution.evaluations = run.evaluations;
  solution.failure =
      solution.status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  if (solution.status == NumericStatus::Converged) solution.branches.push_back(interpolant);
  return solution;
}

// ============ L-ODE-NUM/BDF2: BDF de ordem 2, dois passos, passo fixo ============
// (3·y_{n+1} − 4·y_n + y_{n−1})/(2h) = f(t_{n+1}, y_{n+1}) ⇔
// G(y) = 3y − 4·y_n + y_{n−1} − 2h·f(t_{n+1}, y) = 0 no caso uniforme. A grade é a do
// `prepare_walk` / `dp_effective_step` (passo aparado ao alvo); quando o último passo é
// aparado, os coeficientes são os não-uniformes de `bdf2_coefficients` (derivada da
// interpolante quadrática nos três nós, com o passo anterior), preservando a ordem 2.
// Startup: o primeiro passo é o passo BDF1 existente (`advance_bdf1`); a partir de n ≥ 1,
// cada passo é BDF2 sobre (y_{n−1}, y_n). A disciplina de Newton é a do BDF1 — preditor
// (extrapolação linear ao longo do passo corrente, 2·y_n − y_{n−1} no uniforme),
// convergência medida no RESÍDUO max_i |G_i| ≤ 1e-10 checada antes de cada correção e
// uma vez após a última, teto de 50 correções, Jacobiana por DIFERENÇAS FINITAS à frente
// J = c0·I + f_coeff·Df/Dy (c0 = 3, f_coeff = −2h no uniforme), δ_j = 1e-6·max(1, |y_j|)
// — e o sistema linear continua em
// `solve_dense_system` (pivô ≤ 1e-14 ⇒ singular ⇒ falha do passo). Nós seguem
// BoundKind::Unknown, como nos demais métodos fixos.
// Falha de Newton (teto, pivô singular ou amostra não finita) NÃO encolhe o passo nem
// publica trajetória parcial: `run_bdf2` devolve status NotConverged com
// failure == ResourceLimit e `branches` VAZIO; teto de passos ⇒ EvaluationLimit, também
// sem ramo. Só uma marcha que atinge o alvo publica a branch.
constexpr int kBdf2NewtonMaxIterations = kBdf1NewtonMaxIterations;  // teto de correções, como BDF1
constexpr double kBdf2NewtonTolerance = kBdf1NewtonTolerance;       // tolerância do resíduo max_i |G_i|
constexpr double kBdf2JacobianPerturbation = kBdf1JacobianPerturbation;  // δ_j / max(1, |y_j|)
constexpr double kBdf2PivotFloor = kBdf1PivotFloor;                 // piso do pivô (solve_dense_system)

struct Bdf2Run {
  long long evaluations = 0;   // amostras escalares contadas (componentes incluídas)
};

/**
 * @details Amostra as retas contando cada chamada no contador de avaliações do BDF2.
 * @return Retas em double, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<std::vector<double>> bdf2_sample(const CoupledShape& shape, const Rational& t,
                                               const std::vector<double>& state, long long digits,
                                               Bdf2Run& run) {
  run.evaluations += static_cast<long long>(state.size());
  return sample_slopes(shape, t, state, digits);
}

// Coeficientes de BDF2 para passos não-uniformes: com h o passo corrente
// (t_{n+1}-t_n) e h_prev o passo anterior (t_n-t_{n-1}), a derivada da interpolante
// quadrática nos três nós é (w0·y + w1·y_n + w2·y_{n-1}) com
//   w0 = 1/h + 1/(h+h_prev), w1 = -(h+h_prev)/(h·h_prev), w2 = h/(h_prev·(h+h_prev)).
// O resíduo é 2h vezes essa forma menos 2h·f, reduzindo a 3y - 4·y_n + y_{n-1} - 2h·f
// quando h == h_prev (caminho uniforme, coeficientes inteiros exatos).
struct Bdf2Coefficients {
  double c0 = 0.0;
  double c1 = 0.0;
  double c2 = 0.0;
  double f_coeff = 0.0;   // coeficiente de f(t_{n+1}, y) no resíduo escalado
};
std::optional<Bdf2Coefficients> bdf2_coefficients(double h, double h_prev) {
  if (!std::isfinite(h) || !std::isfinite(h_prev) || h == 0.0 || h_prev == 0.0)
    return std::nullopt;
  if (h == h_prev) return Bdf2Coefficients{3.0, -4.0, 1.0, -2.0 * h};
  const double sum = h + h_prev;
  if (sum == 0.0) return std::nullopt;
  return Bdf2Coefficients{2.0 * (2.0 * h + h_prev) / sum, -2.0 * sum / h_prev,
                          2.0 * h * h / (h_prev * sum), -2.0 * h};
}

struct Bdf2Residual {
  std::vector<double> residual;   // G(y) escalado de bdf2_coefficients(h, h_prev)
  std::vector<double> slope;      // f(t_{n+1}, y) da mesma amostra
};

/**
 * @details Avalia o resíduo G do BDF2 no iterado dado, junto com a reta que o gerou.
 * @return Resíduo e reta, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<Bdf2Residual> bdf2_residual(const CoupledShape& shape, const Rational& t_next,
                                          const std::vector<double>& state,
                                          const std::vector<double>& y_old,
                                          const std::vector<double>& y_prev, double h,
                                          double h_prev, long long digits, Bdf2Run& run) {
  const auto coefficients = bdf2_coefficients(h, h_prev);
  if (!coefficients) return std::nullopt;
  const auto slope = bdf2_sample(shape, t_next, state, digits, run);
  if (!slope) return std::nullopt;
  Bdf2Residual evaluation;
  evaluation.slope = *slope;
  evaluation.residual.assign(state.size(), 0.0);
  for (std::size_t component = 0; component < state.size(); ++component) {
    evaluation.residual[component] =
        coefficients->c0 * state[component] + coefficients->c1 * y_old[component] +
        coefficients->c2 * y_prev[component] + coefficients->f_coeff * (*slope)[component];
    if (!std::isfinite(evaluation.residual[component])) return std::nullopt;
  }
  return evaluation;
}

/**
 * @details Avança um passo de BDF2 por Newton, partindo do preditor de extrapolação linear.
 * @return OneStepResult com estado convergido e reta do nó direito, ou std::nullopt em
 * teto, pivô singular ou amostra não finita (o chamador recusa sem publicar trajetória).
 */
std::optional<OneStepResult> bdf2_newton_step(const CoupledShape& shape, const Rational& t,
                                              const std::vector<double>& y_old,
                                              const std::vector<double>& y_prev,
                                              const Rational& step, double h, double h_prev,
                                              long long digits, Bdf2Run& run) {
  const auto coefficients = bdf2_coefficients(h, h_prev);
  if (!coefficients) return std::nullopt;
  const Rational t_next = canon_rat_add(t, step);
  std::vector<double> state(y_old.size());
  for (std::size_t component = 0; component < y_old.size(); ++component)
    // Extrapolação linear ao longo do passo corrente: y_n + (h/h_prev)(y_n - y_{n-1}).
    state[component] = y_old[component] + (h / h_prev) * (y_old[component] - y_prev[component]);
  for (int iteration = 0; iteration < kBdf2NewtonMaxIterations; ++iteration) {
    const auto evaluation =
        bdf2_residual(shape, t_next, state, y_old, y_prev, h, h_prev, digits, run);
    if (!evaluation) return std::nullopt;
    double worst = 0.0;
    for (const double value : evaluation->residual) worst = std::max(worst, std::fabs(value));
    if (worst <= kBdf2NewtonTolerance)
      return OneStepResult{state, evaluation->slope};   // reta já amostrada no iterado convergido
    std::vector<std::vector<double>> jacobian(state.size(), std::vector<double>(state.size(), 0.0));
    for (std::size_t column = 0; column < state.size(); ++column) {
      const double delta = kBdf2JacobianPerturbation * std::max(1.0, std::fabs(state[column]));
      std::vector<double> perturbed = state;
      perturbed[column] += delta;
      const auto perturbed_slope = bdf2_sample(shape, t_next, perturbed, digits, run);
      if (!perturbed_slope) return std::nullopt;
      for (std::size_t row = 0; row < state.size(); ++row)
        jacobian[row][column] = (row == column ? coefficients->c0 : 0.0) +
                                coefficients->f_coeff *
                                    ((*perturbed_slope)[row] - evaluation->slope[row]) / delta;
    }
    std::vector<double> rhs(state.size());
    for (std::size_t component = 0; component < state.size(); ++component)
      rhs[component] = -evaluation->residual[component];
    const auto correction = solve_dense_system(jacobian, rhs);
    if (!correction) return std::nullopt;
    for (std::size_t component = 0; component < state.size(); ++component) {
      state[component] += (*correction)[component];
      if (!std::isfinite(state[component])) return std::nullopt;
    }
  }
  // Checagem final após a última correção permitida: só publica iterado dentro da tolerância.
  const auto final_evaluation =
      bdf2_residual(shape, t_next, state, y_old, y_prev, h, h_prev, digits, run);
  if (!final_evaluation) return std::nullopt;
  double worst = 0.0;
  for (const double value : final_evaluation->residual) worst = std::max(worst, std::fabs(value));
  if (worst > kBdf2NewtonTolerance) return std::nullopt;
  return OneStepResult{state, final_evaluation->slope};
}

/**
 * @details Executa um passo BDF2 sobre o estado completo, usando o passo efetivo aparado ao alvo.
 * @param y_prev estado de dois passos atrás; ao concluir, passa a ser o estado anterior.
 * @param h_prev passo (signed, em double) do passo anterior, para os coeficientes
 * non-uniformes de `bdf2_coefficients` quando o passo corrente foi aparado ao alvo.
 * @return true quando o nó foi completado; false em qualquer falha de Newton (sem encolhimento).
 */
bool advance_bdf2(WalkState& walk, const CoupledShape& shape, std::vector<double>& y_prev,
                  Bdf2Run& run, double h_prev) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return false;
  const Rational step = effective->step;
  const auto stepped = bdf2_newton_step(shape, walk.current, walk.state, y_prev, step,
                                        effective->h, h_prev, walk.digits, run);
  if (!stepped) return false;
  y_prev = walk.state;   // y_n vira o estado de dois passos atrás do próximo passo
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);
  walk.steps++;
  return true;
}

/**
 * @details Integra o sistema por BDF2 (dois passos, startup BDF1) com passo fixo aparado ao alvo.
 * @return OdeSolution com a branch apenas quando o alvo é atingido; em qualquer falha,
 *         status não-convergido, failure ResourceLimit e `branches` vazio (sem parcial).
 */
OdeSolution run_bdf2(const CoupledShape& shape, const InitialValues& initial,
                     const OdeRange& range, const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  Bdf1Run startup_run;
  Bdf2Run run;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
    solution.status = NumericStatus::NotConverged;      // âncora fora das bordas: estado explícito
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  std::vector<double> y_prev;
  bool have_prev = false;
  bool newton_failed = false;
  std::optional<double> previous_h;   // passo aceito mais recente, para BDF2 não-uniforme
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    const auto effective = dp_effective_step(walk);
    if (!have_prev) {
      y_prev = walk.state;   // y_0, antes do primeiro passo
      if (!advance_bdf1(walk, shape, startup_run)) { newton_failed = true; break; }
      if (effective) previous_h = effective->h;
      have_prev = true;
    } else if (!previous_h || !advance_bdf2(walk, shape, y_prev, run, *previous_h)) {
      newton_failed = true; break;
    } else if (effective) {
      previous_h = effective->h;
    }
  }
  solution.status = newton_failed ? NumericStatus::NotConverged
                                  : (walk.current != walk.target ? NumericStatus::EvaluationLimit
                                                                 : NumericStatus::Converged);
  solution.reached = walk.current;   // escalar: último nó aceito, não trajetória publicada
  solution.steps = walk.steps;
  solution.evaluations = startup_run.evaluations + run.evaluations;
  solution.failure =
      solution.status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  if (solution.status == NumericStatus::Converged) solution.branches.push_back(interpolant);
  return solution;
}

// ============ L-ODE-NUM/BDF3: BDF de ordem 3, três passos, passo fixo ============
// (11·y_{n+1} − 18·y_n + 9·y_{n−1} − 2·y_{n−2})/(6h) = f(t_{n+1}, y_{n+1}) ⇔
// G(y) = 11y − 18·y_n + 9·y_{n−1} − 2·y_{n−2} − 6h·f(t_{n+1}, y) = 0 no caso uniforme. A
// grade é a do `prepare_walk` / `dp_effective_step` (passo aparado ao alvo); quando o
// último passo é aparado, os coeficientes são os não-uniformes de `bdf3_coefficients`
// (derivada da interpolante cúbica nos quatro nós, com os dois passos anteriores),
// preservando a ordem 3.
// Startup: os dois primeiros passos são RK4 fixo (`advance_rk4_startup` sobre o helper puro
// `rk4_one_step`, de ordem 4: história com erro global O(h^4), acima da ordem 3 que o BDF3
// precisa para preservar a ordem 3 global) e, a partir de n ≥ 2, cada passo é BDF3 sobre
// (y_{n−2}, y_{n−1}, y_n).
// A disciplina de Newton é a do BDF1/BDF2 — preditor de extrapolação quadrática
// (3·y_n − 3·y_{n−1} + y_{n−2} no uniforme), convergência medida no RESÍDUO
// max_i |G_i| ≤ 1e-10 checada antes de cada correção e uma vez após a última, teto de
// 50 correções, Jacobiana por DIFERENÇAS FINITAS à frente
// J = c0·I + f_coeff·Df/Dy (c0 = 11, f_coeff = −6h no uniforme),
// δ_j = 1e-6·max(1, |y_j|) — e o sistema
// linear continua em `solve_dense_system` (pivô ≤ 1e-14 ⇒ singular ⇒ falha do passo). Nós
// seguem BoundKind::Unknown, como nos demais métodos fixos.
// O startup RK4 não encolhe o passo em polo: amostra não finita falha o passo pelo mesmo
// canal de falha de `run_bdf3` (sem trajetória parcial), preservando a grade fixa.
// Falha de Newton (teto, pivô singular ou amostra não finita) NÃO encolhe o passo nem
// publica trajetória parcial: `run_bdf3` devolve status NotConverged com
// failure == ResourceLimit e `branches` VAZIO; teto de passos ⇒ EvaluationLimit, também
// sem ramo. Só uma marcha que atinge o alvo publica a branch.
constexpr int kBdf3NewtonMaxIterations = kBdf1NewtonMaxIterations;  // teto de correções, como BDF1
constexpr double kBdf3NewtonTolerance = kBdf1NewtonTolerance;       // tolerância do resíduo max_i |G_i|
constexpr double kBdf3JacobianPerturbation = kBdf1JacobianPerturbation;  // δ_j / max(1, |y_j|)
constexpr double kBdf3PivotFloor = kBdf1PivotFloor;                 // piso do pivô (solve_dense_system)

struct Bdf3Run {
  long long evaluations = 0;   // amostras escalares contadas (componentes incluídas)
};

/**
 * @details Amostra as retas contando cada chamada no contador de avaliações do BDF3.
 * @return Retas em double, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<std::vector<double>> bdf3_sample(const CoupledShape& shape, const Rational& t,
                                               const std::vector<double>& state, long long digits,
                                               Bdf3Run& run) {
  run.evaluations += static_cast<long long>(state.size());
  return sample_slopes(shape, t, state, digits);
}

// Coeficientes de BDF3 para passos não-uniformes: com h o passo corrente,
// h_prev o passo anterior e h_prev2 o passo antes dele, a derivada da interpolante
// cúbica nos quatro nós é w0·y + w1·y_n + w2·y_{n-1} + w3·y_{n-2} com
//   w0 = 1/h + 1/(h+h_prev) + 1/(h+h_prev+h_prev2),
//   w1 = -(h+h_prev)(h+h_prev+h_prev2) / (h·h_prev·(h_prev+h_prev2)),
//   w2 = +h(h+h_prev+h_prev2) / ((h+h_prev)·h_prev·h_prev2),
//   w3 = -h(h+h_prev) / ((h+h_prev+h_prev2)·(h_prev+h_prev2)·h_prev2).
// O resíduo é 6h vezes essa forma menos 6h·f, reduzindo a
// 11y − 18·y_n + 9·y_{n−1} − 2·y_{n−2} − 6h·f quando h == h_prev == h_prev2.
struct Bdf3Coefficients {
  double c0 = 0.0;
  double c1 = 0.0;
  double c2 = 0.0;
  double c3 = 0.0;
  double f_coeff = 0.0;   // coeficiente de f(t_{n+1}, y) no resíduo escalado
};
std::optional<Bdf3Coefficients> bdf3_coefficients(double h, double h_prev, double h_prev2) {
  if (!std::isfinite(h) || !std::isfinite(h_prev) || !std::isfinite(h_prev2) || h == 0.0 ||
      h_prev == 0.0 || h_prev2 == 0.0)
    return std::nullopt;
  if (h == h_prev && h_prev == h_prev2)
    return Bdf3Coefficients{11.0, -18.0, 9.0, -2.0, -6.0 * h};
  const double s1 = h + h_prev;
  const double s2 = s1 + h_prev2;
  const double bc = h_prev + h_prev2;
  if (s1 == 0.0 || s2 == 0.0 || bc == 0.0) return std::nullopt;
  return Bdf3Coefficients{
      6.0 * h * (1.0 / h + 1.0 / s1 + 1.0 / s2),
      6.0 * h * (-s1 * s2 / (h * h_prev * bc)),
      6.0 * h * (h * s2 / (s1 * h_prev * h_prev2)),
      6.0 * h * (-h * s1 / (s2 * bc * h_prev2)), -6.0 * h};
}

struct Bdf3Residual {
  std::vector<double> residual;   // G(y) escalado de bdf3_coefficients(h, h_prev, h_prev2)
  std::vector<double> slope;      // f(t_{n+1}, y) da mesma amostra
};

/**
 * @details Avalia o resíduo G do BDF3 no iterado dado, junto com a reta que o gerou.
 * @return Resíduo e reta, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<Bdf3Residual> bdf3_residual(const CoupledShape& shape, const Rational& t_next,
                                          const std::vector<double>& state,
                                          const std::vector<double>& y_old,
                                          const std::vector<double>& y_prev,
                                          const std::vector<double>& y_prev2, double h,
                                          double h_prev, double h_prev2, long long digits,
                                          Bdf3Run& run) {
  const auto coefficients = bdf3_coefficients(h, h_prev, h_prev2);
  if (!coefficients) return std::nullopt;
  const auto slope = bdf3_sample(shape, t_next, state, digits, run);
  if (!slope) return std::nullopt;
  Bdf3Residual evaluation;
  evaluation.slope = *slope;
  evaluation.residual.assign(state.size(), 0.0);
  for (std::size_t component = 0; component < state.size(); ++component) {
    evaluation.residual[component] =
        coefficients->c0 * state[component] + coefficients->c1 * y_old[component] +
        coefficients->c2 * y_prev[component] + coefficients->c3 * y_prev2[component] +
        coefficients->f_coeff * (*slope)[component];
    if (!std::isfinite(evaluation.residual[component])) return std::nullopt;
  }
  return evaluation;
}

/**
 * @details Avança um passo de BDF3 por Newton, partindo do preditor de extrapolação quadrática.
 * @return OneStepResult com estado convergido e reta do nó direito, ou std::nullopt em
 * teto, pivô singular ou amostra não finita (o chamador recusa sem publicar trajetória).
 */
std::optional<OneStepResult> bdf3_newton_step(const CoupledShape& shape, const Rational& t,
                                              const std::vector<double>& y_old,
                                              const std::vector<double>& y_prev,
                                              const std::vector<double>& y_prev2,
                                              const Rational& step, double h, double h_prev,
                                              double h_prev2, long long digits, Bdf3Run& run) {
  const auto coefficients = bdf3_coefficients(h, h_prev, h_prev2);
  if (!coefficients) return std::nullopt;
  const Rational t_next = canon_rat_add(t, step);
  std::vector<double> state(y_old.size());
  for (std::size_t component = 0; component < y_old.size(); ++component) {
    // Extrapolação quadrática ao longo do passo corrente (pesos de Lagrange nos
    // nós y_n, y_{n-1}, y_{n-2} avaliados em h; 3, -3, 1 no caso uniforme).
    const double w_old = (h + h_prev) * (h + h_prev + h_prev2) / (h_prev * (h_prev + h_prev2));
    const double w_prev = -h * (h + h_prev + h_prev2) / (h_prev * h_prev2);
    const double w_prev2 = h * (h + h_prev) / (h_prev2 * (h_prev + h_prev2));
    state[component] = w_old * y_old[component] + w_prev * y_prev[component] +
                       w_prev2 * y_prev2[component];
  }
  for (int iteration = 0; iteration < kBdf3NewtonMaxIterations; ++iteration) {
    const auto evaluation = bdf3_residual(shape, t_next, state, y_old, y_prev, y_prev2, h,
                                          h_prev, h_prev2, digits, run);
    if (!evaluation) return std::nullopt;
    double worst = 0.0;
    for (const double value : evaluation->residual) worst = std::max(worst, std::fabs(value));
    if (worst <= kBdf3NewtonTolerance)
      return OneStepResult{state, evaluation->slope};   // reta já amostrada no iterado convergido
    std::vector<std::vector<double>> jacobian(state.size(), std::vector<double>(state.size(), 0.0));
    for (std::size_t column = 0; column < state.size(); ++column) {
      const double delta = kBdf3JacobianPerturbation * std::max(1.0, std::fabs(state[column]));
      std::vector<double> perturbed = state;
      perturbed[column] += delta;
      const auto perturbed_slope = bdf3_sample(shape, t_next, perturbed, digits, run);
      if (!perturbed_slope) return std::nullopt;
      for (std::size_t row = 0; row < state.size(); ++row)
        jacobian[row][column] = (row == column ? coefficients->c0 : 0.0) +
                                coefficients->f_coeff *
                                    ((*perturbed_slope)[row] - evaluation->slope[row]) / delta;
    }
    std::vector<double> rhs(state.size());
    for (std::size_t component = 0; component < state.size(); ++component)
      rhs[component] = -evaluation->residual[component];
    const auto correction = solve_dense_system(jacobian, rhs);
    if (!correction) return std::nullopt;
    for (std::size_t component = 0; component < state.size(); ++component) {
      state[component] += (*correction)[component];
      if (!std::isfinite(state[component])) return std::nullopt;
    }
  }
  // Checagem final após a última correção permitida: só publica iterado dentro da tolerância.
  const auto final_evaluation = bdf3_residual(shape, t_next, state, y_old, y_prev, y_prev2, h,
                                                h_prev, h_prev2, digits, run);
  if (!final_evaluation) return std::nullopt;
  double worst = 0.0;
  for (const double value : final_evaluation->residual) worst = std::max(worst, std::fabs(value));
  if (worst > kBdf3NewtonTolerance) return std::nullopt;
  return OneStepResult{state, final_evaluation->slope};
}

/**
 * @details Executa um passo BDF3 sobre o estado completo, usando o passo efetivo aparado ao alvo.
 * @param y_prev estado de um passo atrás; ao concluir, passa a ser o estado anterior.
 * @param y_prev2 estado de dois passos atrás; ao concluir, passa a ser o estado de um passo atrás.
 * @param h_prev passo (signed, em double) do passo anterior.
 * @param h_prev2 passo (signed, em double) do passo antes do anterior, para os coeficientes
 * non-uniformes de `bdf3_coefficients` quando o passo corrente foi aparado ao alvo.
 * @return true quando o nó foi completado; false em qualquer falha de Newton (sem encolhimento).
 */
bool advance_bdf3(WalkState& walk, const CoupledShape& shape, std::vector<double>& y_prev,
                  std::vector<double>& y_prev2, Bdf3Run& run, double h_prev, double h_prev2) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return false;
  const Rational step = effective->step;
  const auto stepped = bdf3_newton_step(shape, walk.current, walk.state, y_prev, y_prev2, step,
                                        effective->h, h_prev, h_prev2, walk.digits, run);
  if (!stepped) return false;
  y_prev2 = y_prev;      // y_{n−1} vira o estado de dois passos atrás do próximo passo
  y_prev = walk.state;   // y_n vira o estado de um passo atrás do próximo passo
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);
  walk.steps++;
  return true;
}

/**
 * @details Executa um passo RK4 sobre o estado completo para o startup do BDF3, usando o passo
 * efetivo aparado ao alvo — a mesma computação pura de `rk4_one_step` que `advance_once`
 * usa na marcha fixa, mas sem o encolhimento de polo de `advance_once`: falha de amostra
 * vira falha do passo (mesmo protocolo sem encolhimento de `advance_bdf1`/`advance_bdf2`/
 * `advance_bdf3`), para que o startup preserve a grade fixa e o canal de falha de `run_bdf3`.
 * @return Avaliações escalares consumidas pelo passo (4 estágios + reamostragem de borda,
 * x componentes) quando o nó foi completado; std::nullopt para amostra não finita.
 */
std::optional<long long> advance_rk4_startup(WalkState& walk, const CoupledShape& shape) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return std::nullopt;
  const Rational step = effective->step;
  const auto stepped =
      rk4_one_step(shape, walk.current, walk.state, step, effective->h, walk.digits);
  if (!stepped) return std::nullopt;
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);
  walk.steps++;
  return 5LL * static_cast<long long>(walk.state.size());
}

/**
 * @details Integra o sistema por BDF3 (três passos, startup RK4 x2) com passo fixo aparado ao alvo.
 * @return OdeSolution com a branch apenas quando o alvo é atingido; em qualquer falha,
 *         status não-convergido, failure ResourceLimit e `branches` vazio (sem parcial).
 */
OdeSolution run_bdf3(const CoupledShape& shape, const InitialValues& initial,
                     const OdeRange& range, const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  long long startup_evaluations = 0;   // 4 estágios escalares por passo RK4 do startup
  Bdf3Run run;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
    solution.status = NumericStatus::NotConverged;      // âncora fora das bordas: estado explícito
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  std::vector<double> y_prev;    // após o startup: y_{n−1} (um passo atrás)
  std::vector<double> y_prev2;   // após o startup: y_{n−2} (dois passos atrás)
  bool newton_failed = false;
  std::optional<double> previous_h;    // passo aceito mais recente
  std::optional<double> previous2_h;   // passo aceito antes do mais recente
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    const auto effective = dp_effective_step(walk);
    if (walk.steps == 0) {
      y_prev = walk.state;   // y_0, antes do primeiro passo (RK4)
      const auto added = advance_rk4_startup(walk, shape);
      if (!added) { newton_failed = true; break; }
      startup_evaluations += *added;
      if (effective) previous_h = effective->h;
    } else if (walk.steps == 1) {
      y_prev2 = y_prev;   // y_0, antes do segundo passo (RK4)
      y_prev = walk.state;   // y_1, antes do segundo passo; advance_rk4_startup deixa walk.state = y_2
      const auto added = advance_rk4_startup(walk, shape);
      if (!added) { newton_failed = true; break; }
      startup_evaluations += *added;
      if (effective) {
        previous2_h = previous_h;
        previous_h = effective->h;
      }
    } else if (!previous_h || !previous2_h ||
               !advance_bdf3(walk, shape, y_prev, y_prev2, run, *previous_h, *previous2_h)) {
      newton_failed = true; break;
    } else if (effective) {
      previous2_h = previous_h;
      previous_h = effective->h;
    }
  }
  solution.status = newton_failed ? NumericStatus::NotConverged
                                  : (walk.current != walk.target ? NumericStatus::EvaluationLimit
                                                                 : NumericStatus::Converged);
  solution.reached = walk.current;   // escalar: último nó aceito, não trajetória publicada
  solution.steps = walk.steps;
  solution.evaluations = startup_evaluations + run.evaluations;
  solution.failure =
      solution.status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  if (solution.status == NumericStatus::Converged) solution.branches.push_back(interpolant);
  return solution;
}

// ============ L-ODE-NUM/Rosenbrock: Rosenbrock-Wanner de dois estágios, ordem 2 ============
// Conjunto de coeficientes (forma de Rosenbrock-Wanner de Verwer & Wanner /
// Hairer & Wanner, *Solving ODEs II*): gamma = 1/2, alpha = 1 (abscissa do 2o estágio),
// beta = 1/2 (peso de k1 no argumento de y do 2o estágio), gamma21 = -1/2, b1 = b2 = 1/2:
//   (I - gamma*h*J) * k1 = h*f(t_n, y_n)
//   (I - gamma*h*J) * k2 = h*f(t_n + alpha*h, y_n + beta*k1) + gamma21*h*J*k1
//   y_{n+1} = y_n + b1*k1 + b2*k2
// Condições de ordem 2 satisfeitas: b1 + b2 = 1; b2*alpha = 1/2;
// b1*gamma + b2*(beta + gamma21 + gamma) = 1/2. A condição de ordem 3 em J^2,
// gamma*(gamma + beta + gamma21) = 1/6, NÃO vale (vale 0): a ordem é 2 também nos
// problemas lineares — gamma = (1 + 1/sqrt(3))/2 a satisfaria e daria ordem 3 em
// y' = -y / oscilador, medido e rejeitado por isso (ver cabeçalho em ode.hpp).
// Disciplina herdada dos BDF: passo fixo via `prepare_walk` e `dp_effective_step`
// (só aparado ao alvo, sem encolhimento); UMA Jacobiana por passo, por DIFERENÇAS
// FINITAS à frente em (t_n, y_n), J_{ij} = (f_i(y_n + delta_j e_j) - f_i(y_n))/delta_j,
// delta_j = 1e-6*max(1, |y_j|) — a mesma matriz (I - gamma*h*J) serve aos dois
// estágios, resolvidos por `solve_dense_system` (pivô <= 1e-14 => singular => falha
// do passo); sem iteração de Newton. A reta densa do nó direito é uma amostra extra
// f(t_{n+1}, y_{n+1}) no estado final (como em `low_order_one_step`), pois o 2o
// estágio avalia um estado intermediário. Nós seguem BoundKind::Unknown.
// Falha de estágio (amostra não finita, pivô singular ou incremento não finito) NÃO
// encolhe o passo nem publica trajetória parcial: `run_rosenbrock` devolve status
// NotConverged com failure == ResourceLimit e `branches` VAZIO; teto de passos =>
// EvaluationLimit, também sem ramo. Só uma marcha que atinge o alvo publica a branch.
constexpr double kRosenbrockGamma = 0.5;         // gamma: (I - gamma*h*J) nos dois estágios
constexpr double kRosenbrockAlpha = 1.0;         // abscissa c2: t_n + alpha*h (exato: alpha = 1)
constexpr double kRosenbrockBeta = 0.5;          // peso de k1 no argumento de y do 2o estágio
constexpr double kRosenbrockGamma21 = -0.5;      // gamma2 da tarefa: termo gamma21*h*J*k1
constexpr double kRosenbrockB1 = 0.5;            // peso de k1 na atualização final
constexpr double kRosenbrockB2 = 0.5;            // peso de k2 na atualização final
constexpr double kRosenbrockJacobianPerturbation = kBdf1JacobianPerturbation;  // delta_j / max(1, |y_j|)
// Piso do pivô é o de `solve_dense_system` (kBdf1PivotFloor), como nos BDF.

struct RosenbrockRun {
  long long evaluations = 0;   // amostras escalares contadas (componentes incluídas)
};

/**
 * @details Amostra as retas contando cada chamada no contador de avaliações do Rosenbrock.
 * @return Retas em double, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<std::vector<double>> rosenbrock_sample(const CoupledShape& shape, const Rational& t,
                                                     const std::vector<double>& state,
                                                     long long digits, RosenbrockRun& run) {
  run.evaluations += static_cast<long long>(state.size());
  return sample_slopes(shape, t, state, digits);
}

/**
 * @details Avança um passo de Rosenbrock: UMA Jacobiana FD em (t, state) e dois estágios
 * lineares com a mesma matriz (I - gamma*h*J).
 * @return OneStepResult com estado final e reta do nó direito, ou std::nullopt em amostra
 * não finita, pivô singular ou incremento não finito (o chamador recusa sem publicar).
 */
std::optional<OneStepResult> rosenbrock_step(const CoupledShape& shape, const Rational& t,
                                             const std::vector<double>& state,
                                             const Rational& step, double h, long long digits,
                                             RosenbrockRun& run) {
  const std::size_t dimension = state.size();
  const Rational t_next = canon_rat_add(t, step);   // alpha == 1: t_n + alpha*h == t_n + h
  const auto f0 = rosenbrock_sample(shape, t, state, digits, run);
  if (!f0) return std::nullopt;
  // UMA Jacobiana por passo: diferenças finitas à frente em (t, state), coluna a coluna.
  std::vector<std::vector<double>> jacobian(dimension, std::vector<double>(dimension, 0.0));
  for (std::size_t column = 0; column < dimension; ++column) {
    const double delta = kRosenbrockJacobianPerturbation * std::max(1.0, std::fabs(state[column]));
    std::vector<double> perturbed = state;
    perturbed[column] += delta;
    const auto perturbed_slope = rosenbrock_sample(shape, t, perturbed, digits, run);
    if (!perturbed_slope) return std::nullopt;
    for (std::size_t row = 0; row < dimension; ++row) {
      jacobian[row][column] = ((*perturbed_slope)[row] - (*f0)[row]) / delta;
      if (!std::isfinite(jacobian[row][column])) return std::nullopt;
    }
  }
  // Matriz comum aos dois estágios: I - gamma*h*J.
  std::vector<std::vector<double>> matrix(dimension, std::vector<double>(dimension, 0.0));
  for (std::size_t row = 0; row < dimension; ++row)
    for (std::size_t column = 0; column < dimension; ++column) {
      matrix[row][column] = (row == column ? 1.0 : 0.0) - kRosenbrockGamma * h * jacobian[row][column];
      if (!std::isfinite(matrix[row][column])) return std::nullopt;
    }
  // Estágio 1: (I - gamma*h*J) * k1 = h*f(t_n, y_n).
  std::vector<double> rhs1(dimension);
  for (std::size_t component = 0; component < dimension; ++component) {
    rhs1[component] = h * (*f0)[component];
    if (!std::isfinite(rhs1[component])) return std::nullopt;
  }
  const auto k1 = solve_dense_system(matrix, rhs1);
  if (!k1) return std::nullopt;   // pivô singular / solução não finita
  // Estágio 2: (I - gamma*h*J) * k2 = h*f(t_n + alpha*h, y_n + beta*k1) + gamma21*h*J*k1.
  const auto f_stage = rosenbrock_sample(shape, t_next, state_plus(state, *k1, kRosenbrockBeta),
                                         digits, run);
  if (!f_stage) return std::nullopt;
  std::vector<double> jk1(dimension, 0.0);   // J * k1, para o termo gamma21*h*J*k1
  for (std::size_t row = 0; row < dimension; ++row)
    for (std::size_t column = 0; column < dimension; ++column) jk1[row] += jacobian[row][column] * (*k1)[column];
  std::vector<double> rhs2(dimension);
  for (std::size_t component = 0; component < dimension; ++component) {
    rhs2[component] = h * (*f_stage)[component] + kRosenbrockGamma21 * h * jk1[component];
    if (!std::isfinite(rhs2[component])) return std::nullopt;
  }
  const auto k2 = solve_dense_system(matrix, rhs2);
  if (!k2) return std::nullopt;
  OneStepResult result;
  result.next = state;
  for (std::size_t component = 0; component < dimension; ++component) {
    result.next[component] += kRosenbrockB1 * (*k1)[component] + kRosenbrockB2 * (*k2)[component];
    if (!std::isfinite(result.next[component])) return std::nullopt;
  }
  // Reta densa do nó direito: amostra extra no estado FINAL (o 2o estágio não é o nó).
  const auto right_slope = rosenbrock_sample(shape, t_next, result.next, digits, run);
  if (!right_slope) return std::nullopt;
  result.right_slope = *right_slope;
  return result;
}

/**
 * @details Executa um passo Rosenbrock sobre o estado completo, usando o passo efetivo aparado ao alvo.
 * @return true quando o nó foi completado; false em qualquer falha de estágio (sem encolhimento).
 */
bool advance_rosenbrock(WalkState& walk, const CoupledShape& shape, RosenbrockRun& run) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return false;
  const Rational step = effective->step;
  const auto stepped = rosenbrock_step(shape, walk.current, walk.state, step, effective->h,
                                       walk.digits, run);
  if (!stepped) return false;
  walk.state = stepped->next;
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, stepped->right_slope);
  walk.steps++;
  return true;
}

/**
 * @details Integra o sistema por Rosenbrock (dois estágios, ordem 2) com passo fixo aparado ao alvo.
 * @return OdeSolution com a branch apenas quando o alvo é atingido; em qualquer falha,
 *         status não-convergido/EvaluationLimit, failure ResourceLimit e `branches` vazio.
 */
OdeSolution run_rosenbrock(const CoupledShape& shape, const InitialValues& initial,
                           const OdeRange& range, const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  RosenbrockRun run;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
    solution.status = NumericStatus::NotConverged;      // âncora fora das bordas: estado explícito
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  bool stage_failed = false;
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    if (!advance_rosenbrock(walk, shape, run)) { stage_failed = true; break; }
  }
  solution.status = stage_failed ? NumericStatus::NotConverged
                                 : (walk.current != walk.target ? NumericStatus::EvaluationLimit
                                                                : NumericStatus::Converged);
  solution.reached = walk.current;   // escalar: último nó aceito, não trajetória publicada
  solution.steps = walk.steps;
  solution.evaluations = run.evaluations;
  solution.failure =
      solution.status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  if (solution.status == NumericStatus::Converged) solution.branches.push_back(interpolant);
  return solution;
}

// ============ EDO-001 Dormand–Prince 5(4): adaptativo com estimativa de erro LOCAL ============
//
// A MATRIZ DE ESTÁGIOS é a de Dormand–Prince (linhas verificáveis: somas das linhas reproduzem as
// abscissas c_i EXATAMENTE — pinadas nos testes). O par embarcado NÃO vem de memória: o vetor
// b* = (1/12, 0, 10/21, 5/12, 0, 1/42) tem soma exata 1 e fecha as condições de ordem até ORDEM
// ARBÓREA 3 sob checagem de árvore completa — a ordem 4 NÃO se sustenta para este par: o monômio
// d0·d1³ dá coeficiente exato 1/24 contra 5/66 do b*, e Σ bᵢ·cᵢ⁴ = 119/600 ≠ 1/5 (refinamento
// empírico [3.06 3.03 3.01 3.01]). Verificador PERMANENTE da família: `python tools/order_check.py`
// (rc=0: DP5-b5=5, DP5-b4=3, RKF_B4=4 — a tool nunca fica órfã como fonte única). b* permanece
// válido como ESTIMADOR LOCAL do controlador (erro local |y5−y4|); nada disto é defeito do
// integrador — a garantia pública só afirma o que é provado (disciplina BoundKind::Unknown).
// Sem 7º estágio: o peso dele em ambos os vetores é zero,
// removê-lo é bytes grátis (prioridade TAMANHO do dono). Estimativa local = norma escalada
// max_i |y5−y4|_i / (abs_tol + rel_tol·|y_i|) <= 1 aceita; controlador safety 0.9, expoente −1/5,
// fator preso em [1/5, 5]. Passos saem do controlador em double e voltam a RACIONAIS com denominador
// limitado a 10^15 (rational_of_double): nó temporal permanece racional exato e o denominador nunca
// cresce sem limite entre rejeições sucessivas (bug medido no desenvolvimento: produto de frações
// estoura a conversão e virava passo 0 em silêncio). Nós seguem BoundKind::Unknown: estimativa
// local NÃO é cota global (F10/D10).
struct DpPair { long long num; long long den; };

const DpPair kDP_NODES[5] = {{1, 5}, {3, 10}, {4, 5}, {8, 9}, {1, 1}};   // abscissas c2..c6

// Linha j combina os estágios k1..k(j+1); buracos zerados para forma uniforme 5x5.
const DpPair kDP_ROWS[5][5] = {
    {{1, 5}, {0, 1}, {0, 1}, {0, 1}, {0, 1}},                              // k2
    {{3, 40}, {9, 40}, {0, 1}, {0, 1}, {0, 1}},                            // k3
    {{44, 45}, {-56, 15}, {32, 9}, {0, 1}, {0, 1}},                        // k4
    {{19372, 6561}, {-25360, 2187}, {64448, 6561}, {-212, 729}, {0, 1}},   // k5
    {{9017, 3168}, {-355, 33}, {46732, 5247}, {49, 176}, {-5103, 18656}},  // k6
};

const DpPair kDP_B5[6] = {{35, 384}, {0, 1}, {500, 1113}, {125, 192}, {-2187, 6784}, {11, 84}};
const DpPair kDP_B4[6] = {{1, 12}, {0, 1}, {10, 21}, {5, 12}, {0, 1}, {1, 42}};   // par embutido

// ============ EDO-R-MULT (DEC-35): RKF 4(5) de Fehlberg sobre o MESMO machinery adaptativo ============
//
// DECISÃO VINCULANTE (DEC-35 = opção B do STOP-and-report): só ESTA família entra no lote.
// `BogackiShampine32` NÃO foi reservado no enum — a tabela que circula foi medida INVÁLIDA nesta
// frente (ordem empírica ~1 sob DUAS convenções de tempo de nó e momento de ordem 3 FALSE), logo
// exige derivação de coeficientes antes de existir superfície. Superfície só nasce junto com corpo.
//
// As tabelas abaixo são EXATAS (inteiros num/den) e auto-verificáveis por identidade interna:
//   * cada linha soma EXATAMENTE à abscissa do estágio que alimenta (sum(kRKF_ROWS[s]) ==
//     kRKF_NODES[s]), mesma disciplina dos pins do DP5;
//   * Σb5 = Σb4 = 1 e os momentos Σ b_i·c_i^k = 1/(k+1) fecham até ordem 5 (b5) e ordem 4 (par);
//   * ORDEM EMPÍRICA medida por refinamento em y'=-y contra exp(-1): taxa log2 ≈ 5.03–5.11 para
//     b5 e 4.07–4.27 para o par embarcado; controle negativo com um coeficiente corrupto cai a
//     ~1 (prova de que a medição consegue falhar).
// ARMADILHA registrada: a soma da linha que alimenta o estágio k5 vale 12/13, NÃO o 12/16 (=3/4)
// frequentemente publicado em tabelas secundárias. 12/13 é o valor CONSISTENTE (reproduzido pelas
// identidades acima e pela ordem empírica); copiar 12/16 quebraria a coluna de nós.
typedef const DpPair (*RkfRows)[5];
struct RkFamily {
  const DpPair* nodes;              // abscissas c2..c6 na convenção histórica deste arquivo
  RkfRows rows;                     // linha s combina estágios 0..s-1 e alimenta o estágio s+1
  const DpPair* high;               // estimador de ordem alta (usada como solução publicada)
  const DpPair* low;                // par embarcado de ordem baixa (base da estimativa local)
  int stages;                       // estágios amostrados por tentativa
  bool last_stage_at_target;        // true quando o último estágio já cai em t+h (FSAL do DP5)
};

const DpPair kRKF_NODES[5] = {{1, 4}, {3, 8}, {12, 13}, {1, 1}, {1, 2}};   // c2..c6

const DpPair kRKF_ROWS[5][5] = {
    {{1, 4}, {0, 1}, {0, 1}, {0, 1}, {0, 1}},                                // k2
    {{3, 32}, {9, 32}, {0, 1}, {0, 1}, {0, 1}},                              // k3
    {{1932, 2197}, {-7200, 2197}, {7296, 2197}, {0, 1}, {0, 1}},             // k4
    {{439, 216}, {-8, 1}, {3680, 513}, {-845, 4104}, {0, 1}},                // k5
    {{-8, 27}, {2, 1}, {-3544, 2565}, {1859, 4104}, {-11, 40}},              // k6
};

const DpPair kRKF_B5[6] = {{16, 135}, {0, 1}, {6656, 12825}, {28561, 56430}, {-9, 50}, {2, 55}};
const DpPair kRKF_B4[6] = {{25, 216}, {0, 1}, {1408, 2565}, {2197, 4104}, {-1, 5}, {0, 1}};

// Família = tabelas + política de linha densa. O machinery de passo é compartilhado e a ordem dos
// operadores em double NÃO muda para nenhuma das duas famílias (DP5 passa a própria família), logo
// os valores publicados dele não mudam um bit — drift-zero medido por corpus congelado PRE-vs-POST.
const RkFamily kDP_FAMILY = {kDP_NODES, kDP_ROWS, kDP_B5, kDP_B4, 6, true};
const RkFamily kRKF_FAMILY = {kRKF_NODES, kRKF_ROWS, kRKF_B5, kRKF_B4, 6, false};

/**
 * @details Converte um DpPair em peso double.
 * @return num / den como double.
 */
double dp_weight(const DpPair& pair) {
  return static_cast<double>(pair.num) / static_cast<double>(pair.den);
}

/**
 * @details Converte um numerador e denominador long long em Rational.
 * @return Rational correspondente, ou default quando a divisão não é possível.
 */
Rational dp_rat(long long numerator, long long denominator) {
  const auto quotient = canon_rat_div(Rational(numerator), Rational(denominator));
  return quotient.value_or(Rational());   // tabelas acima têm denominadores não-nulos por contrato
}

/**
 * @details Calcula o tempo racional exato do nó de um estágio.
 * @return t + step * c_i para o estágio dado.
 */
Rational stage_node_time(const Rational& t, const Rational& step, int stage,
                         const RkFamily& family) {
  return canon_rat_add(t,
                       canon_rat_mul(step, dp_rat(family.nodes[stage].num, family.nodes[stage].den)));
}

/**
 * @details Calcula o estado de um estágio combinando estágios anteriores pela família.
 * @return Estado do estágio em double.
 */
std::vector<double> stage_state_from_rows(const std::vector<double>& state, double h,
                                          const std::vector<std::vector<double>>& stages, int stage,
                                          const RkFamily& family) {
  std::vector<double> next(state.size());
  for (std::size_t component = 0; component < state.size(); ++component) {
    double acc = state[component];
    for (int weight_index = 0; weight_index <= stage; ++weight_index)
      acc += h * dp_weight(family.rows[stage][weight_index]) * stages[weight_index][component];
    next[component] = acc;
  }
  return next;
}

/**
 * @details Aplica os pesos de solução ao estado e aos estágios.
 * @return Estado avançado state + h * soma ponderada dos estágios.
 */
std::vector<double> dp_solution_vector(const std::vector<double>& state, double h,
                                       const std::vector<std::vector<double>>& stages,
                                       const DpPair* weights) {
  std::vector<double> next(state.size());
  for (std::size_t component = 0; component < state.size(); ++component) {
    double acc = state[component];
    for (int stage = 0; stage < 6; ++stage)
      acc += h * dp_weight(weights[stage]) * stages[stage][component];
    next[component] = acc;
  }
  return next;
}

/**
 * @details Calcula a norma local escalada entre as soluções de ordem alta e do par embarcado.
 * @return Máximo escalado sobre as componentes, maior que 1 indica rejeição.
 */
double dp_error_norm(const std::vector<double>& fifth, const std::vector<double>& fourth,
                     double abs_tol, double rel_tol) {
  double worst = 0.0;
  for (std::size_t component = 0; component < fifth.size(); ++component)
    worst = std::max(worst, std::fabs(fifth[component] - fourth[component]) /
                                (abs_tol + rel_tol * std::fabs(fifth[component])));
  return worst;
}

struct DpAttempt {
  std::vector<double> next;
  std::vector<double> right;   // EDO-004: estágio de abscissa c=1 — a reta no nó direito do passo
  double error_ratio = 0.0;
};

/**
 * @details Executa uma tentativa completa da família de Runge-Kutta adaptativo.
 * @return DpAttempt com próximo estado, reta direita e razão de erro, ou std::nullopt para polo.
 */
std::optional<DpAttempt> stepper_attempt(const CoupledShape& shape, const Rational& t,
                                         const std::vector<double>& state, const Rational& step,
                                         double h, long long digits, const WalkState& walk,
                                         const RkFamily& family) {
  std::vector<std::vector<double>> stages(static_cast<std::size_t>(family.stages));
  const auto first = sample_slopes(shape, t, state, digits);
  if (!first) return std::nullopt;
  stages[0] = *first;
  for (int stage = 1; stage < family.stages; ++stage) {
    const auto slope = sample_slopes(shape, stage_node_time(t, step, stage - 1, family),
                                     stage_state_from_rows(state, h, stages, stage - 1, family),
                                     digits);
    if (!slope) return std::nullopt;
    stages[static_cast<std::size_t>(stage)] = *slope;
  }
  DpAttempt attempt;
  attempt.next = dp_solution_vector(state, h, stages, family.high);
  attempt.right = stages[static_cast<std::size_t>(family.stages - 1)];
  const auto lower = dp_solution_vector(state, h, stages, family.low);
  attempt.error_ratio = dp_error_norm(attempt.next, lower, walk.tol_abs, walk.tol_rel);
  return attempt;
}

/**
 * @details Devolve a reta nodal à direita do passo, usando o estágio FSAL quando disponível.
 * @return Reta direita amostrada, ou std::nullopt para amostra ausente ou não finita.
 */
std::optional<std::vector<double>> right_slope_of(const RkFamily& family, const CoupledShape& shape,
                                                 const WalkState& walk, const Rational& step,
                                                 const std::vector<double>& next,
                                                 const std::vector<double>& stored) {
  if (family.last_stage_at_target) return stored;
  return sample_slopes(shape, canon_rat_add(walk.current, step), next, walk.digits);
}

/**
 * @details Confirma um passo aceito no estado completo e armazena o nó e a reta.
 * @note Overshoot é aparado em current.
 */
void dp_commit(WalkState& walk, const Rational& step, std::vector<double> next,
               const std::vector<double>& right_slope) {
  walk.state = std::move(next);
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, right_slope);   // EDO-004: estágio c=1 já amostrado
  walk.steps++;
}

/**
 * @details Calcula o fator do controlador adaptativo a partir da razão de erro.
 * @return Fator preso em [1/5, 5], com 5.0 para erro zero.
 */
double dp_control_factor(double ratio) {
  const double raw = ratio <= 0.0 ? 5.0 : 0.9 * std::pow(ratio, -0.2);
  return std::min(5.0, std::max(0.2, raw));
}

/**
 * @details Devolve o sinal de um racional como -1 ou 1.
 * @return -1 quando negativo, 1 caso contrário.
 */
int sign_of(const Rational& value) { return value.sign() < 0 ? -1 : 1; }

/**
 * @details Redimensiona o passo por um fator como racional de denominador limitado.
 * @return Passo redimensionado, ou metade do passo quando o resultado é zero.
 */
Rational dp_resized_step(const Rational& step, double factor) {
  const Rational resized = num_detail::rational_of_double(double_of(step) * factor, 15)
                               .value_or(Rational());
  return resized.is_zero() ? detail::rat_half(step) : resized;
}

/**
 * @details Calcula o passo efetivo aparado para cair exatamente sobre o alvo.
 * @return EffectiveStep com o passo racional efetivo e sua conversão em double, ou
 * std::nullopt no piso de conversão.
 */
std::optional<EffectiveStep> dp_effective_step(const WalkState& walk) {
  const Rational remaining = detail::rat_sub(walk.target, walk.current);
  const Rational step = detail::rat_abs(remaining) < detail::rat_abs(walk.step)
                            ? canon_rat_mul(detail::rat_abs(remaining), Rational(sign_of(walk.step)))
                            : walk.step;
  const auto h = num_detail::rational_to_double(step);
  if (!h) return std::nullopt;
  return EffectiveStep{step, *h};
}

/**
 * @details Encolhe o passo pela metade após um polo e informa se ainda há marcha.
 * @return Advance Shrink quando há marcha, ou Stalled no piso ou após muitos encolhimentos.
 */
Advance shrink_after_pole(WalkState& walk, const Rational& step) {
  walk.step = detail::rat_half(step);
  walk.shrinks++;
  if (detail::rat_abs(walk.step) < walk.min_step || walk.shrinks > 512) return Advance::Stalled;
  return Advance::Shrink;
}

/**
 * @details Executa um passo do integrador adaptativo, rejeitando ou confirmando pela razão de erro.
 * @return Advance indicando conclusão, encolhimento ou parada.
 */
Advance advance_stepper(WalkState& walk, const CoupledShape& shape, const RkFamily& family) {
  const auto effective = dp_effective_step(walk);
  if (!effective || effective->h == 0.0) return Advance::Stalled;
  const Rational step = effective->step;
  const double h = effective->h;
  const auto attempt =
      stepper_attempt(shape, walk.current, walk.state, step, h, walk.digits, walk, family);
  if (!attempt) return shrink_after_pole(walk, step);
  const auto right = right_slope_of(family, shape, walk, step, attempt->next, attempt->right);
  if (!right) return shrink_after_pole(walk, step);
  walk.attempts++;
  if (attempt->error_ratio > 1.0) {                   // REJEITA: erro>1 ⇒ fator do controlador < 1
    walk.step = dp_resized_step(step, dp_control_factor(attempt->error_ratio));
    if (detail::rat_abs(walk.step) < walk.min_step) return Advance::Stalled;
    return Advance::Shrink;
  }
  dp_commit(walk, step, attempt->next, *right);
  // [NDSOLVE-PARITY] testemunha alcançada: só etapas ACEITAS contam (ratio ≤ 1 na aceitação por
  // construção do controlador; rejeições pagam passo menor e nunca publicam solução).
  if (attempt->error_ratio > walk.witness) walk.witness = attempt->error_ratio;
  double grown = dp_control_factor(attempt->error_ratio);
  if (walk.step_ceiling && walk.current != walk.target) {
    const double limit = double_of(*walk.step_ceiling) / std::fabs(h);
    if (grown > limit) grown = limit;
  }
  walk.step = dp_resized_step(step, grown);
  return Advance::Done;
}

struct Tolerances {
  double abs = 0.0;
  double rel = 0.0;
};

/**
 * @details Resolve as tolerâncias absolutas e relativas por chamada, com prioridade explícita, goal e deriva de dígitos.
 * @return Tolerâncias resolvidas, finitas e positivas, ou std::nullopt quando alguma falha.
 */
std::optional<Tolerances> read_tolerance(const OdeOptions& options, const WalkState& walk) {
  const long long certified = walk.digits < 12 ? walk.digits : 12;
  const auto resolve = [&](const std::optional<Rational>& declared,
                           const std::optional<long long>& goal) -> std::optional<double> {
    std::optional<Rational> value = declared;
    if (!value && goal) {
      if (*goal <= 0) return std::nullopt;          // goal ≤ 0 não é "ignorar": é entrada inválida
      // REVIEW(defect)[LIKELY]: read_tolerance passes an uncapped goal (e.g. accuracy_digits = 10^9) straight to decimal_unit, which then computes Integer(10).pow(huge); expected a cap at machine_working_digits / the certified floor before decimal_unit.
      value = num_detail::decimal_unit(static_cast<unsigned>(*goal));
    }
    if (!value) value = num_detail::decimal_unit(certified);    // caminho histórico inalterado
    if (value->sign() <= 0) return std::nullopt;    // zero/negativo => ausência tipada
    const auto converted = num_detail::rational_to_double(*value);
    if (!converted || !std::isfinite(*converted)) return std::nullopt;
    return *converted;
  };
  const auto absolute = resolve(options.abs_tol, options.goals.accuracy_digits);
  const auto relative = resolve(options.rel_tol, options.goals.precision_digits);
  if (!absolute || !relative) return std::nullopt;
  return Tolerances{*absolute, *relative};
}

/**
 * @details Calcula o teto de tentativas adaptativas a partir do orçamento de avaliações.
 * @return Teto de tentativas, no mínimo 1.
 */
long long adaptive_attempt_cap(const OdeOptions& options, std::size_t components, int stages) {
  const long long per_attempt =
      static_cast<long long>(stages) * static_cast<long long>(components ? components : 1);
  const long long cap = per_attempt > 0 ? options.limits.max_evaluations / per_attempt : 1;
  return cap < 1 ? 1 : cap;
}

/**
 * @details Integra o sistema por família adaptativa de Runge-Kutta com tolerâncias por chamada.
 * @return OdeSolution com ramos, status, alcance, passos, avaliações e testemunha de erro.
 */
OdeSolution run_adaptive(const CoupledShape& shape, const InitialValues& initial,
                         const OdeRange& range, const OdeOptions& options,
                         const RkFamily& family) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
    solution.status = NumericStatus::NotConverged;    // âncora inválida
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  const auto tolerances = read_tolerance(options, walk);
  if (!tolerances) {
    solution.status = NumericStatus::NotConverged;    // tolerância não-positiva
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
  walk.tol_abs = tolerances->abs;
  walk.tol_rel = tolerances->rel;
  NumericStatus status = NumericStatus::Converged;
  const long long attempt_cap =
      adaptive_attempt_cap(options, initial.values.size(), family.stages);
  while (walk.current != walk.target && walk.steps < walk.step_cap && walk.attempts < attempt_cap) {
    if (advance_stepper(walk, shape, family) == Advance::Stalled) {
      status = NumericStatus::StepTooSmall;
      break;
    }
  }
  if (status == NumericStatus::Converged && walk.current != walk.target)
    status = NumericStatus::EvaluationLimit;          // orçamento alcançado: ausência honesta
  solution.branches.push_back(interpolant);
  solution.status = status;
  solution.reached = walk.current;
  solution.steps = walk.steps;
  // Amostras escalares totais: estágios por tentativa MAIS a amostra extra de borda que famílias
  // sem FSAL gastam por passo aceito (RKF45 tem último estágio em c=1/2 e precisa dela para a linha
  // densa). Contar só os estágios subnotaria o custo real desta frente.
  const long long per_step =
      family.last_stage_at_target ? 0 : static_cast<long long>(walk.steps);
  solution.evaluations =
      (walk.attempts * static_cast<long long>(family.stages) + per_step) *
      static_cast<long long>(initial.values.size());
  // [NDSOLVE-PARITY] rótulo da trajetória: origem machine (digitização honesta dos nós) +
  // testemunha do maior erro local escalado ACEITO (0.0 quando nada foi medido/aceito ainda).
  solution.origin = NumericOrigin::MachineApproximation;
  solution.error_witness = walk.witness;
  solution.failure =
      status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  return solution;
}

// ============ EDO-007 Adams–Bashforth/Adams–Moulton PECE (multistep de ordem 4) ============
//
// Design registrado no card EDO-007: preditor AB4(55,−59,37,−9)/24 e corretor
// AM4(9,19,−5,1)/24 sobre QUATRO inclinações nodais consecutivas (PECE clássico: prediz com o
// histórico, avalia no nó PREDITO, corrige, REAMOSTRA no nó aceito — o histórico sempre carrega
// a reta consistente g(x_i,y_i)). Histórico < 4 => BOOTSTRAP por RK4 na MESMA grade. Coeficientes
// multistep exigem GRADE UNIFORME: o passo efetivo é span/N com N = ceil(|span|/nominal) — racional
// exato e o último nó cai EXATAMENTE sobre o alvo; polo em meio-corrida não responde encolhendo
// (quebraria o stencil) ⇒ StepTooSmall honesto com a solução parcial preservada (passo variável é
// gap DECLARADO do método, não defeito silente). Nós seguem BoundKind::Unknown: o integrador sabe
// o valor, não o erro — amostragem não é prova, nada aqui certifica.

/**
 * @details Aplica a combinação ponderada dos termos escalada por h/24.
 * @param weights pesos AB4 ou AM4.
 * @param terms retas nodais na ordem dos pesos.
 */
std::vector<double> abam_blend(const std::vector<double>& state, double h,
                               const long long* weights,
                               const std::vector<const std::vector<double>*>& terms) {
  std::vector<double> blended = state;
  for (std::size_t component = 0; component < blended.size(); ++component) {
    double accumulator = 0.0;
    for (std::size_t index = 0; index < terms.size(); ++index)
      accumulator += static_cast<double>(weights[index]) * (*terms[index])[component];
    blended[component] += h / 24.0 * accumulator;
  }
  return blended;
}

const long long kAB4[4] = {55, -59, 37, -9};   // aplicados a f_n, f_{n−1}, f_{n−2}, f_{n−3}
const long long kAM4[4] = {9, 19, -5, 1};      // aplicados a f_{n+1}, f_n, f_{n−1}, f_{n−2}

struct AdamsRun {
  std::vector<std::vector<double>> history;   // retas nodais g(x_i,y_i), antiga → nova (janela ≤ 4)
  long long evaluations = 0;                  // amostras escalares totais, componentes incluídas
};

/**
 * @details Acrecenta uma reta ao histórico Adams, mantendo no máximo quatro retas.
 * @param run estado Adams atualizado pela função.
 */
void adams_remember(AdamsRun& run, const std::vector<double>& slope) {
  run.history.push_back(slope);
  if (run.history.size() > 4) run.history.erase(run.history.begin());
}

/**
 * @details Prediz o próximo estado por AB4 a partir das quatro retas do histórico.
 * @return Estado predito em double.
 */
std::vector<double> abam_predict(const std::vector<double>& state, double h, const AdamsRun& run) {
  const std::vector<const std::vector<double>*> window = {
      &run.history[3], &run.history[2], &run.history[1], &run.history[0]};
  return abam_blend(state, h, kAB4, window);
}

/**
 * @details Corrige o estado por AM4 usando a reta do nó predito.
 * @param fresh reta avaliada no nó predito.
 * @return Estado corrigido em double.
 */
std::vector<double> abam_correct(const std::vector<double>& state, double h, const AdamsRun& run,
                                 const std::vector<double>& fresh) {
  const std::vector<const std::vector<double>*> window = {&fresh, &run.history[3],
                                                         &run.history[2], &run.history[1]};
  return abam_blend(state, h, kAM4, window);
}

/**
 * @details Confirma um passo da grade uniforme, armazenando nó e reta.
 * @param run estado Adams atualizado pela função.
 */
void adams_commit(WalkState& walk, const std::vector<double>& next, const std::vector<double>& slope,
                  AdamsRun& run) {
  walk.state = next;
  walk.current = canon_rat_add(walk.current, walk.step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  record_node(walk, walk.current, walk.state);
  record_slope(walk, slope);
  adams_remember(run, slope);
  walk.steps++;
}

/**
 * @details Executa um passo RK4 na grade multistep enquanto o histórico tem menos de quatro retas.
 * @return true quando o nó foi completado, ou false para polo antes de completar.
 */
bool adams_bootstrap_step(WalkState& walk, const CoupledShape& shape, AdamsRun& run) {
  const auto stages = rk4_stages(shape, walk.current, walk.state, walk.step,
                                 double_of(walk.step), walk.digits);
  if (!stages.ok) return false;
  run.evaluations += static_cast<long long>(4) * static_cast<long long>(walk.state.size());
  std::vector<double> next(walk.state.size());
  const double sixth = double_of(walk.step) / 6.0;
  for (std::size_t component = 0; component < next.size(); ++component)
    next[component] = walk.state[component] + sixth *
        (stages.k1[component] + 2.0 * stages.k2[component] +
         2.0 * stages.k3[component] + stages.k4[component]);
  const auto slope = sample_slopes(shape, canon_rat_add(walk.current, walk.step), next, walk.digits);
  if (!slope) return false;
  run.evaluations += static_cast<long long>(walk.state.size());
  adams_commit(walk, next, *slope, run);
  return true;
}

/**
 * @details Executa um passo PECE com histórico cheio: prediz, avalia, corrige e reamostra.
 * @return true quando o nó foi completado, ou false para polo.
 */
bool adams_pece_step(WalkState& walk, const CoupledShape& shape, AdamsRun& run) {
  const double h = double_of(walk.step);
  const Rational t_next = canon_rat_add(walk.current, walk.step);
  const auto predicted = abam_predict(walk.state, h, run);
  const auto slope_pred = sample_slopes(shape, t_next, predicted, walk.digits);
  if (!slope_pred) return false;
  run.evaluations += static_cast<long long>(walk.state.size());
  const auto corrected = abam_correct(walk.state, h, run, *slope_pred);
  const auto slope_final = sample_slopes(shape, t_next, corrected, walk.digits);
  if (!slope_final) return false;
  run.evaluations += static_cast<long long>(walk.state.size());
  adams_commit(walk, corrected, *slope_final, run);
  return true;
}

/**
 * @details Calcula o tamanho da grade uniforme como teto da razão span por passo nominal.
 * @return Número de passos da grade, ou std::nullopt quando a grade é indeclarável.
 */
std::optional<long long> adams_grid_size(const WalkState& walk) {
  const auto span = num_detail::rational_to_double(detail::rat_abs(detail::rat_sub(walk.target, walk.current)));
  const auto magnitude = num_detail::rational_to_double(detail::rat_abs(walk.step));
  if (!span || !magnitude || *magnitude <= 0.0 || *span / *magnitude > 1e12) return std::nullopt;
  return std::max<long long>(1, static_cast<long long>(std::ceil(*span / *magnitude)));
}

enum class AdamsStart { Ready, Invalid, PoleAtAnchor };

/**
 * @details Prepara a corrida Adams com grade uniforme e primeira reta do histórico.
 * @return AdamsStart Ready, Invalid ou PoleAtAnchor.
 */
AdamsStart adams_prime(WalkState& walk, AdamsRun& run, const CoupledShape& shape,
                       const InitialValues& initial, const OdeRange& range,
                       const OdeOptions& options, Interpolant& interpolant) {
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) return AdamsStart::Invalid;
  const auto grid = adams_grid_size(walk);
  if (!grid) return AdamsStart::Invalid;
  const auto exact = canon_rat_div(detail::rat_sub(walk.target, walk.current), Rational(*grid));
  if (!exact) return AdamsStart::Invalid;
  walk.step = *exact;
  const auto anchor_slope = sample_slopes(shape, walk.current, walk.state, walk.digits);
  if (!anchor_slope) return AdamsStart::PoleAtAnchor;
  adams_remember(run, *anchor_slope);
  run.evaluations += static_cast<long long>(walk.state.size());
  return AdamsStart::Ready;
}

/**
 * @details Integra o sistema por Adams PECE AB4/AM4 com bootstrap RK4.
 * @return OdeSolution com ramos, status, alcance, passos e avaliações.
 */
OdeSolution run_adams(const CoupledShape& shape, const InitialValues& initial, const OdeRange& range,
                      const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  AdamsRun run;
  const AdamsStart start = adams_prime(walk, run, shape, initial, range, options, interpolant);
  if (start != AdamsStart::Ready) {
    solution.status = start == AdamsStart::Invalid ? NumericStatus::NotConverged
                                                   : NumericStatus::StepTooSmall;
    solution.failure = start == AdamsStart::Invalid ? FailureKind::InvalidArgument
                                                    : FailureKind::ResourceLimit;
    // REVIEW(contract)[LIKELY]: Adams start failure pushes an interpolant that may contain only the anchor node (or none, if prepare_walk failed early), unlike BDF runners that return branches empty on failure; expected no branch or a documented partial-branch contract.
    solution.branches.push_back(interpolant);
    solution.reached = walk.current;
    return solution;
  }
  NumericStatus status = NumericStatus::Converged;
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    const bool advanced = run.history.size() < 4
        ? adams_bootstrap_step(walk, shape, run)
        : adams_pece_step(walk, shape, run);
    if (!advanced) { status = NumericStatus::StepTooSmall; break; }
  }
  if (status == NumericStatus::Converged && walk.current != walk.target)
    status = NumericStatus::EvaluationLimit;          // teto de passos alcançado: ausência honesta
  solution.branches.push_back(interpolant);
  solution.status = status;
  solution.reached = walk.current;
  solution.steps = walk.steps;
  solution.evaluations = run.evaluations;
  solution.failure =
      status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
  return solution;
}

// ============ L-ODE-NUM/BVP: segunda ordem, Dirichlet, shooting com RK4 fixo ============
// y''(t) = f(t, y(t)) em [a, b], y(a) = y_a, y(b) = y_b. Cada tentativa de shooting é um IVP
// de primeira ordem (y' = v, v' = f(t, y)) integrado pelo RK4 clássico EXISTENTE:
// `prepare_walk` + `advance_once` (passo fixo aparado ao alvo, polo encolhe como em run_rk4).
// O laço externo resolve g(s) = y(b; s) - y_b = 0 para s = y'(a) por Newton salvaguardado:
// derivada por DIFERENÇAS FINITAS à frente; chute de Newton fora do bracket aberto, não finito
// ou com derivada ausente/zero cai para o ponto médio (bisseção). O bracket estreita só com
// troca de sinal com uma ponta conhecida. Teto: max_shooting_iterations (padrão 50);
// convergência: |g(s)| <= shooting_tolerance (padrão 1e-6). Tentativa que falha torna g(s)
// indefinido: recusa, não chute. Na convergência, uma integração fresca em s publica a
// branch. Não-convergência: NotConverged/ResourceLimit, branches VAZIO, reached = a.
constexpr double kBvpDefaultBracketLo = -1.0;
constexpr double kBvpDefaultBracketHi = 1.0;

/**
 * @details Verifica se f(t, y) usa só a variável e y como custom_function("y", {t}).
 * @return true sem Derivative, símbolo estranho ou custom_function estranha.
 */
bool second_order_rhs_is_valid(const Expression& expression, const Identifier& var_id,
                               const Identifier& y_id) {
  if (expression.is_null() || is_derivative(expression)) return false;
  if (is_custom_function(expression)) {
    if (custom_function_name(expression) != y_id || ast_arg_count(expression) != 1) return false;
    const Expression argument = ast_arg_at(expression, 0);
    return argument.type() == identity_of(AtomicNodeType::Symbol) &&
           argument.symbol_identity() == var_id;
  }
  if (expression.type() == identity_of(AtomicNodeType::Symbol) &&
      expression.symbol_identity() != var_id)
    return false;
  for (std::size_t index = 0; index < ast_arg_count(expression); ++index)
    if (!second_order_rhs_is_valid(ast_arg_at(expression, index), var_id, y_id)) return false;
  return true;
}

struct SecondOrderBvpShape {
  CoupledShape coupled;   // componentes [y, v]: y' = v, v' = f(t, y)
  Rational lower;
  Rational upper;
  Rational y_at_lower;
  Rational y_at_upper;
};

/**
 * @details Lê a forma segunda ordem e as duas condições Dirichlet nas bordas do intervalo.
 * @return Shape com bordas e valores, ou std::nullopt para forma/condição fora do recorte.
 */
std::optional<SecondOrderBvpShape> second_order_bvp_shape(const OdeSystem& system,
                                                          const OdeRange& range) {
  if (system.unknowns.size() != 1 || system.equations.size() != 1 ||
      system.unknowns[0].type() != identity_of(AtomicNodeType::Symbol) ||
      system.variable.type() != identity_of(AtomicNodeType::Symbol))
    return std::nullopt;
  const auto lo = range.lower.try_rational();
  const auto hi = range.upper.try_rational();
  if (!lo || !hi || !(*lo < *hi)) return std::nullopt;
  const Expression& equation = system.equations[0];
  if (relation_kind_of(equation) != RelationKind::Equal || ast_arg_count(equation) != 2 ||
      !is_derivative(ast_arg_at(equation, 0))) return std::nullopt;
  const Expression derivative = ast_arg_at(equation, 0);
  if (ast_arg_count(derivative) == 0 ||
      !expr_equal(ast_arg_at(derivative, 0), system.unknowns[0])) return std::nullopt;
  const auto order = single_unit_order(derivative);
  if (!order || *order != 2) return std::nullopt;
  const Expression rhs = ast_arg_at(equation, 1);
  const Identifier y_id = system.unknowns[0].symbol_identity();
  if (!second_order_rhs_is_valid(rhs, system.variable.symbol_identity(), y_id)) return std::nullopt;
  if (system.conditions.size() != 2) return std::nullopt;
  std::optional<Rational> y_at_lower, y_at_upper;
  for (const Expression& condition : system.conditions) {
    const auto parsed = parse_condition(condition);
    if (!parsed) return std::nullopt;
    const auto [name, anchor, value] = *parsed;
    if (name != y_id) return std::nullopt;
    if (anchor == *lo) {
      if (y_at_lower) return std::nullopt;
      y_at_lower = value;
    } else if (anchor == *hi) {
      if (y_at_upper) return std::nullopt;
      y_at_upper = value;
    } else {
      return std::nullopt;
    }
  }
  if (!y_at_lower || !y_at_upper) return std::nullopt;
  const Identifier v_id = symbol("y_prime").symbol_identity();
  if (v_id == y_id) return std::nullopt;
  SecondOrderBvpShape shape;
  shape.lower = *lo;
  shape.upper = *hi;
  shape.y_at_lower = *y_at_lower;
  shape.y_at_upper = *y_at_upper;
  shape.coupled.variable = system.variable;
  shape.coupled.ids = {y_id, v_id};
  shape.coupled.rhs = {custom_function(v_id, {system.variable}), rhs};
  return shape;
}

struct BvpTrial {
  bool ok = false;
  double y_at_upper = 0.0;   // y(b) em double; válido só quando ok
  Interpolant interpolant;
  long long steps = 0;
  long long evaluations = 0;
};

/**
 * @details Integra um chute s pelo RK4 fixo existente (prepare_walk + advance_once).
 * @return Trial com a trajetória quando o alvo é atingido; ok=false para qualquer falha.
 */
BvpTrial shoot_once(const CoupledShape& shape, const OdeRange& range, const Rational& lower,
                    const Rational& y_at_lower, double slope,
                    const SecondOrderBvpOptions& options, bool record = true) {
  BvpTrial trial;
  // Trial silenciosa: só o estado final (y(b)) interessa — sem Interpolant.
  if (record) trial.interpolant.values.resize(2);
  const long long digits = num_detail::effective_digits(options);
  const auto slope_rational = num_detail::rational_of_double(slope, digits);
  if (!slope_rational) return trial;
  InitialValues initial;
  initial.anchor = lower;
  initial.values = {y_at_lower, *slope_rational};
  WalkState walk;
  if (!prepare_walk(walk, initial, range, options, trial.interpolant, shape, record)) return trial;
  while (walk.current != walk.target && walk.steps < walk.step_cap) {
    if (advance_once(walk, shape) == Advance::Stalled) return trial;
  }
  if (walk.current != walk.target) return trial;   // teto de passos sem atingir b
  trial.ok = true;
  trial.y_at_upper = walk.state[0];
  trial.steps = walk.steps;
  trial.evaluations = walk.steps * 4 * 2;
  return trial;
}

/**
 * @details Integra por shooting de segunda ordem com RK4 fixo e Newton salvaguardado.
 * @return OdeSolution com a branch apenas na convergência; senão status/failure de recusa.
 */
OdeSolution run_second_order_bvp(const OdeSystem& system, const OdeRange& range,
                                 const SecondOrderBvpOptions& options) {
  OdeSolution solution;
  const auto invalid = [&solution]() {
    solution.status = NumericStatus::NotConverged;
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  };
  if (options.difference_order != 0) return invalid();   // ordem discreta não é este contrato
  if (options.event_function) return invalid();   // WHEN-EVENT é do IVP fixo, não do shooting
  if (options.method != OdeMethod::Auto && options.method != OdeMethod::ExplicitRungeKutta)
    return invalid();
  if (options.slope_bracket_lo.has_value() != options.slope_bracket_hi.has_value())
    return invalid();
  if (options.slope_bracket_lo &&
      (!std::isfinite(*options.slope_bracket_lo) || !std::isfinite(*options.slope_bracket_hi) ||
       !(*options.slope_bracket_lo < *options.slope_bracket_hi)))
    return invalid();
  if (options.initial_slope && !std::isfinite(*options.initial_slope)) return invalid();
  if (!std::isfinite(options.shooting_tolerance) || options.shooting_tolerance <= 0.0)
    return invalid();
  if (options.max_shooting_iterations < 1) return invalid();
  if (!std::isfinite(options.shooting_derivative_step) || options.shooting_derivative_step <= 0.0)
    return invalid();
  if (options.starting_step && options.starting_step->sign() <= 0) return invalid();
  if (options.max_step && options.max_step->sign() <= 0) return invalid();
  const auto shape = second_order_bvp_shape(system, range);
  if (!shape) return invalid();
  const double bracket_lo = options.slope_bracket_lo.value_or(kBvpDefaultBracketLo);
  const double bracket_hi = options.slope_bracket_hi.value_or(kBvpDefaultBracketHi);
  double lo = bracket_lo;
  double hi = bracket_hi;
  long long evaluations = 0;
  const double y_upper = double_of(shape->y_at_upper);
  const auto non_converged = [&solution, &evaluations, &shape]() {
    solution.status = NumericStatus::NotConverged;
    solution.failure = FailureKind::ResourceLimit;
    solution.reached = shape->lower;   // escalar: nenhuma trajetória publicada
    solution.steps = 0;
    solution.evaluations = evaluations;
    return solution;
  };
  // Reuse the trial already computed for this slope (the caller has
  // verified ok + tolerance): re-shooting it here duplicated a full
  // integration on every successful BVP solve.
  // [MEM] Consome o trial por move: copiar o Interpolant inteiro (vetores de
  // Approximation) a cada publicação duplicava o pico do BVP.
  const auto try_publish = [&](BvpTrial&& final_trial) -> std::optional<OdeSolution> {
    if (!final_trial.ok ||
        std::fabs(final_trial.y_at_upper - y_upper) > options.shooting_tolerance)
      return std::nullopt;
    OdeSolution published;
    published.branches.push_back(std::move(final_trial.interpolant));
    published.status = NumericStatus::Converged;
    published.reached = shape->upper;
    published.steps = final_trial.steps;
    published.evaluations = evaluations;
    published.failure = FailureKind::None;
    return std::move(published);
  };
  std::optional<double> g_lo, g_hi;
  for (const double endpoint : {bracket_lo, bracket_hi}) {
    const BvpTrial trial = shoot_once(shape->coupled, range, shape->lower, shape->y_at_lower,
                                      endpoint, options, /*record=*/false);
    evaluations += trial.evaluations;
    if (!trial.ok) continue;   // ponta indefinida: bracket vira só guarda, não prova
    const double residual = trial.y_at_upper - y_upper;
    if (endpoint == bracket_lo) g_lo = residual; else g_hi = residual;
    // Sem aceite nas pontas: |g| pequeno numa ponta pode ser degenerescência de g
    // (ex. y''=-y em pi, onde g é quase constante), não a inclinação certa. As pontas
    // só semeiam o sinal do bracket; o laço principal decide a partir do chute inicial.
  }
  double slope = options.initial_slope.value_or((lo + hi) / 2.0);
  for (long long iteration = 0; iteration < options.max_shooting_iterations; ++iteration) {
    BvpTrial trial =
        shoot_once(shape->coupled, range, shape->lower, shape->y_at_lower, slope, options);
    evaluations += trial.evaluations;
    if (!trial.ok) return non_converged();   // g(s) indefinido: não há raiz certificável aqui
    const double residual = trial.y_at_upper - y_upper;
    if (std::fabs(residual) <= options.shooting_tolerance) {
      // Sem `const`: std::move a partir de const invocaria o COPY ctor do
      // OdeSolution (duplicando o Interpolant inteiro) em vez do move.
      if (auto published = try_publish(std::move(trial))) return std::move(*published);
      return non_converged();
    }
    if (slope > lo && slope < hi) {   // estreita só com troca de sinal com uma ponta conhecida
      if (g_lo && *g_lo != 0.0 && ((residual < 0.0) != (*g_lo < 0.0))) { hi = slope; g_hi = residual; }
      else if (g_hi && *g_hi != 0.0 && ((residual < 0.0) != (*g_hi < 0.0))) { lo = slope; g_lo = residual; }
    }
    double candidate = (lo + hi) / 2.0;   // bisseção: fallback por construção
    const double delta = options.shooting_derivative_step * std::max(1.0, std::fabs(slope));
    const BvpTrial perturbed = shoot_once(shape->coupled, range, shape->lower, shape->y_at_lower,
                                          slope + delta, options, /*record=*/false);
    evaluations += perturbed.evaluations;
    if (perturbed.ok) {
      const double derivative = ((perturbed.y_at_upper - y_upper) - residual) / delta;
      if (std::isfinite(derivative) && derivative != 0.0) {
        const double newton = slope - residual / derivative;
        if (std::isfinite(newton) && newton > lo && newton < hi) candidate = newton;
      }
    }
    if (candidate == slope) return non_converged();   // estagnação: bisseção também parou
    slope = candidate;
  }
  return non_converged();
}

}  // namespace

OdeSolution n_ode_solve(const OdeSystem& system, const OdeRange& range,
                              const OdeOptions& options) {
  // NUM-03 (method-honesty): implícito/extrapolação NÃO existem no machinery — devolver RK4 rotulado
  // de outro método seria fingir integração (classe do CPL-07): ausência estruturada.
  // EDO-001: AdaptiveRungeKutta (Dormand–Prince 5(4)) existe e ganha rota própria.
  // EDO-007: Adams (multistep PECE AB4/AM4 c/ bootstrap RK4) existe e ganha rota própria.
  if (options.difference_order != 0) return OdeSolution{};   // ordem discreta não é este contrato
  const bool adaptive = options.method == OdeMethod::AdaptiveRungeKutta;
  const bool adams = options.method == OdeMethod::Adams;    // slot do enum JÁ existia (preenchido)
  const bool rkf45 = options.method == OdeMethod::RungeKuttaFehlberg45;   // EDO-R-MULT (DEC-35)
  const bool low_order = options.method == OdeMethod::Euler || options.method == OdeMethod::Heun ||
                         options.method == OdeMethod::RK2 || options.method == OdeMethod::RK3;
  const bool bdf1 = options.method == OdeMethod::BDF1;   // [L-ODE-NUM/BDF1] Euler implícito
  const bool bdf2 = options.method == OdeMethod::BDF2;   // [L-ODE-NUM/BDF2] dois passos, ordem 2
  const bool bdf3 = options.method == OdeMethod::BDF3;   // [L-ODE-NUM/BDF3] três passos, ordem 3
  const bool rosenbrock = options.method == OdeMethod::Rosenbrock;   // [L-ODE-NUM/Rosenbrock] dois estágios, ordem 2
  if (!adaptive && !adams && !rkf45 && !low_order && !bdf1 && !bdf2 && !bdf3 && !rosenbrock &&
      options.method != OdeMethod::Auto &&
      options.method != OdeMethod::ExplicitRungeKutta)
    return OdeSolution{};   // BDF (multistep)/ImplicitRungeKutta/Extrapolation: sem corpo, ausência
  // [L-ODE-NUM/WHEN-EVENT] Detecção de eventos só existe nos métodos FIXOS (RK4 / baixa
  // ordem): com evento declarado em método adaptativo/Adams/BDF, devolver ausência em vez
  // de integrar sem monitorar (campo prometido e ignorado seria fingir).
  if (options.event_function && !low_order && options.method != OdeMethod::Auto &&
      options.method != OdeMethod::ExplicitRungeKutta)
    return OdeSolution{};
  const auto shape = coupled_shape(system);
  if (!shape) return OdeSolution{};                   // forma fora do escopo: ausência declarada
  const auto initial = read_initial(system, *shape);
  if (!initial) {
    OdeSolution incomplete;                          // condição insuficiente é ESTADO, não erro mudo
    incomplete.status = NumericStatus::NotConverged;
    incomplete.failure = FailureKind::InvalidArgument;
    return incomplete;
  }
  if (adams) return run_adams(*shape, *initial, range, options);
  if (bdf1) return run_bdf1(*shape, *initial, range, options);
  if (bdf2) return run_bdf2(*shape, *initial, range, options);
  if (bdf3) return run_bdf3(*shape, *initial, range, options);
  if (rosenbrock) return run_rosenbrock(*shape, *initial, range, options);
  if (low_order) return run_low_order(*shape, *initial, range, options, low_order_method_of(options.method));
  if (rkf45) return run_adaptive(*shape, *initial, range, options, kRKF_FAMILY);
  return adaptive ? run_adaptive(*shape, *initial, range, options, kDP_FAMILY)
                  : run_rk4(*shape, *initial, range, options);
}

OdeSolution n_ode_solve_bvp(const OdeSystem& system, const OdeRange& range,
                            const SecondOrderBvpOptions& options) {
  return run_second_order_bvp(system, range, options);
}

/**
 * @details Verifica se os nós são monótonos em ordem de marcha, ascendente ou descendente.
 * @return true quando cada passo preserva a direção e não há repetição.
 */
bool monotone_nodes(const std::vector<Rational>& nodes) {
  for (std::size_t index = 1; index < nodes.size(); ++index)
    if ((nodes[index - 1] < nodes[index]) != (nodes[0] < nodes[1]) || nodes[index] == nodes[index - 1])
      return false;
  return true;
}

/**
 * @details Verifica se a linha densa da componente está alinhada aos nós.
 * @return true quando derivs cobre a componente com tamanho igual ao de nodes.
 */
bool dense_available(const Interpolant& solution, long long component) {
  return static_cast<std::size_t>(component) < solution.derivs.size() &&
         solution.derivs[static_cast<std::size_t>(component)].size() == solution.nodes.size();
}

/**
 * @details Interpola por Hermite cúbica no segmento entre nós consecutivos.
 * @return Approximation com bound Unknown, calculada em aritmética racional exata.
 */
Approximation hermite_segment(const Interpolant& solution, long long component,
                              std::size_t index, const Rational& point) {
  const std::vector<Approximation>& y = solution.values[static_cast<std::size_t>(component)];
  const std::vector<Approximation>& m = solution.derivs[static_cast<std::size_t>(component)];
  const Rational width = detail::rat_sub(solution.nodes[index + 1], solution.nodes[index]);
  const auto t = canon_rat_div(detail::rat_sub(point, solution.nodes[index]), width);
  if (!t) return y[index];
  const Rational s = *t, s2 = canon_rat_mul(s, s), s3 = canon_rat_mul(s2, s);
  const Rational h00 = canon_rat_add(Rational(1), canon_rat_mul(s2,
                        canon_rat_add(canon_rat_mul(s, Rational(2)), Rational(-3))));
  const Rational h10 = canon_rat_add(s, canon_rat_mul(s2, canon_rat_add(s, Rational(-2))));
  const Rational blended =
      canon_rat_add(canon_rat_mul(h00, y[index].value),
                    canon_rat_mul(canon_rat_add(Rational(1), canon_rat_neg(h00)), y[index + 1].value));
  const Rational tangentas = canon_rat_mul(width, canon_rat_add(
      canon_rat_mul(h10, m[index].value),
      canon_rat_mul(detail::rat_sub(s3, s2), m[index + 1].value)));
  return Approximation{canon_rat_add(blended, tangentas),
                       canon_rat_add(y[index].error, y[index + 1].error), BoundKind::Unknown};
}

Result<Approximation> interpolate(const Interpolant& solution, long long component,
                                  const Rational& point) {
  if (solution.nodes.empty())
    return Error{FailureKind::InvalidArgument, FailureDetail::InterpolateInterpolanteSemNos};
  if (component < 0 || static_cast<std::size_t>(component) >= solution.values.size())
    return Error{FailureKind::InvalidArgument, FailureDetail::InterpolateComponenteForaDoAlcance};
  const Rational lower = solution.nodes.front() < solution.nodes.back() ? solution.nodes.front()
                                                                        : solution.nodes.back();
  const Rational upper = solution.nodes.front() < solution.nodes.back() ? solution.nodes.back()
                                                                        : solution.nodes.front();
  if (point < lower || point > upper)
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::InterpolatePontoForaDoDominioDosNosSemExtrapolacaoSilenciosa};
  if (!monotone_nodes(solution.nodes))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::InterpolateNosNaoMonotonicosDirecaoDeMarchaAmbigua};
  if (dense_available(solution, component)) {
    const std::size_t index = bracket_index(solution.nodes, point);
    if (point != solution.nodes[index] && index + 1 < solution.nodes.size())
      return hermite_segment(solution, component, index, point);
    return solution.values[static_cast<std::size_t>(component)][index];
  }
  return linear_interpolation(solution, component, point);
}

}  // namespace symmath
