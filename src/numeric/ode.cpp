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
//     só Auto, ExplicitRungeKutta, (EDO-001) AdaptiveRungeKutta, (EDO-007) Adams e (EDO-R-MULT/DEC-35)
//     RungeKuttaFehlberg45 são aceitos; BDF/ImplicitRungeKutta/Extrapolation seguem SEM corpo e
//     devolvem ausência (Bogacki-Shampine 3(2) de propósito NÃO existe no enum: tabela pública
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

const char* ode_method_name(OdeMethod method) {
  switch (method) {
    case OdeMethod::Auto: return "auto";
    case OdeMethod::Adams: return "adams";
    case OdeMethod::BDF: return "bdf";
    case OdeMethod::ExplicitRungeKutta: return "explicit-runge-kutta";
    case OdeMethod::ImplicitRungeKutta: return "implicit-runge-kutta";
    case OdeMethod::Extrapolation: return "extrapolation";
    case OdeMethod::AdaptiveRungeKutta: return "adaptive-runge-kutta";
    case OdeMethod::RungeKuttaFehlberg45: return "runge-kutta-fehlberg-45";   // EDO-R-MULT (DEC-35)
  }
  return "?";
}

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;

// decimal_unit: versão única em num_detail.hpp (num_detail::decimal_unit).
long long node_digits(const OdeOptions& options) {
  long long digits = options.goals.accuracy_digits.value_or(options.working_digits);
  if (digits < 1) digits = 1;
  const long long working_cap = machine_working_digits();   // binary64 → 15 histórico
  if (digits > working_cap) digits = working_cap;
  return digits;
}

struct CoupledShape {
  std::vector<Expression> rhs;    // lado direito de cada y_i' (uma por componente)
  std::vector<Identifier> ids;    // identidade estrutural de cada y_i
  Expression variable;            // x
};

std::optional<long long> single_unit_order(const Expression& derivative) {
  if (ast_arg_count(derivative) != 2 || !is_list(ast_arg_at(derivative, 1))) return std::nullopt;
  const Expression orders = ast_arg_at(derivative, 1);   // [função, lista de ordens]
  if (ast_arg_count(orders) != 1) return std::nullopt;
  const auto order = ast_arg_at(orders, 0).try_rational();
  if (!order || !order->is_integer() || !order->numerator().fits_long_long()) return std::nullopt;
  return order->numerator().to_long_long();
}

// Uma equação vale como linha do sistema iff EvEqual(Derivative[1][unknown], rhs).
bool derivative_row_for(const Expression& equation, const Expression& unknown) {
  if (equation.type() != NodeType::Fn || equation.fn_kind() != FnKind::EvEqual) return false;
  if (ast_arg_count(equation) != 2 || !is_derivative(ast_arg_at(equation, 0))) return false;
  const Expression derivative = ast_arg_at(equation, 0);
  if (ast_arg_count(derivative) == 0 || !expr_equal(ast_arg_at(derivative, 0), unknown)) return false;
  const auto order = single_unit_order(derivative);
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
    shape.rhs.push_back(ast_arg_at(system.equations[static_cast<std::size_t>(match)], 1));
    shape.ids.push_back(unknown.symbol_identity());
  }
  return shape;
}

// Condição i: cond_equal(custom_function(id(y_i), {anchor}), value) com anchor/value racionais.
std::optional<std::tuple<Identifier, Rational, Rational>> parse_condition(const Expression& condition) {
  if (condition.type() != NodeType::Fn || condition.fn_kind() != FnKind::EvEqual) return std::nullopt;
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
    if (ast_arg_count(expression) == 1 && ast_arg_at(expression, 0).type() == NodeType::Symbol &&
        ast_arg_at(expression, 0).symbol_identity() == var_id)
      for (const auto& replacement : replacements)
        if (replacement.first == custom_function_name(expression)) return replacement.second;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression argument = ast_arg_at(expression, ast_arg_i);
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
    const Approximation tracked{value.value_or(Rational()), value ? num_detail::decimal_unit(digits) : Rational(0),
                                BoundKind::Unknown};
    interpolant.values[component].push_back(tracked);
  }
}

// EDO-004 DENSE: guarda a derivada nodal g(x_i,y_i) AMOSTRADA nos estágios já computados na
// aceitação (zero novas avaliações). Guard implícito: só escreve quando `derivs` foi INICIALIZADO
// (âncora amostrável em prepare_walk) — inacionável mantém o interpolante na corda histórica.
void append_slope(Interpolant& interpolant, const std::vector<double>& slopes, long long digits) {
  for (std::size_t component = 0;
       component < slopes.size() && component < interpolant.derivs.size(); ++component) {
    const auto value = rational_of_double(slopes[component], digits);
    const Approximation tracked{value.value_or(Rational()), value ? num_detail::decimal_unit(digits) : Rational(0),
                                BoundKind::Unknown};
    interpolant.derivs[component].push_back(tracked);
  }
}

// rat_abs: versão única em internal/rat_detail.hpp (detail::rat_abs).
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

// Declaração adiantada: o CORTE DE FRONTEIRA é o MESMO mecanismo já validado nas famílias
// adaptativas (`dp_effective_step`, definido mais abaixo) — a rota legada RK4 passa a REUSÁ-LO em vez
// de carregar uma cópia (BUG-SHC-029 / GAP-O).
std::optional<double> dp_effective_step(const WalkState& walk, Rational& step_out);
Advance shrink_after_pole(WalkState& walk, const Rational& step);

// Um passo RK4 sobre o ESTADO COMPLETO. Amostra não-finita (polo) => encolhe o passo; abaixo do
// mínimo => parada com a solução parcial preservada nos nós (StepTooSmall é decisão do chamador).
// BUG-SHC-029: quem manda é o passo EFETIVO, aparado sobre o alvo quando resta menos do que um
// passo — sem o corte, o nó publicado carregava o estado evoluído ATÉ t+h sob o rótulo da borda.
Advance advance_once(WalkState& walk, const CoupledShape& shape) {
  Rational step = walk.step;
  const auto converted = dp_effective_step(walk, step);
  if (!converted || *converted == 0.0) return Advance::Stalled;
  const auto stages = rk4_stages(shape, walk.current, walk.state, step, *converted, walk.digits);
  if (!stages.ok) return shrink_after_pole(walk, step);
  const double h = *converted;
  for (std::size_t component = 0; component < walk.state.size(); ++component)
    walk.state[component] +=
        h / 6.0 * (stages.k1[component] + 2.0 * stages.k2[component] +
                   2.0 * stages.k3[component] + stages.k4[component]);
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  append_node(*walk.interpolant, walk.current, walk.state, walk.digits);
  append_slope(*walk.interpolant, stages.k4, walk.digits);   // EDO-004: k4 é a reta no nó direito
  walk.steps++;
  return Advance::Done;
}

// Interpolação linear entre os nós que cercam `point`: valores em aritmética racional exata sobre
// as amostras; o bound continua Unknown (viés da corda não tem prova aqui — honestidade D10).
// Funciona nos DOIS sentidos de marcha: solução retrogressiva guarda nós descendentes (EDO-002a);
// a razão offset/width carrega os sinais e o blend é idêntico. Monotonicidade é pré-condição
// verificada no chamador (interpolate): nós ambíguos jamais chegam aqui.
// Índice do passo que cerca `point` (monotonicidade é pré-condição verificada no chamador).
std::size_t bracket_index(const std::vector<Rational>& nodes, const Rational& point) {
  const bool descendente = nodes.front() > nodes.back();
  std::size_t index = 0;
  while (index + 1 < nodes.size() &&
         (descendente ? nodes[index + 1] > point : !(point <= nodes[index + 1])))
    index++;
  return index;
}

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

// Caminho de integração: âncora precisa ser UMA das bordas do intervalo; passo inicial vem de
// starting_step/max_step ou do padrão 1/10, limitado por max_step quando declarado.
bool prepare_walk(WalkState& walk, const InitialValues& initial, const OdeRange& range,
                  const OdeOptions& options, Interpolant& interpolant,
                  const CoupledShape& shape) {
  const auto lo = range.lower.try_rational();
  const auto hi = range.upper.try_rational();
  if (!lo || !hi) return false;
  walk.direction = initial.anchor == *lo ? 1 : (initial.anchor == *hi ? -1 : 0);
  if (walk.direction == 0) return false;
  walk.target = walk.direction > 0 ? *hi : *lo;
  Rational magnitude = options.starting_step.value_or(options.max_step.value_or(Rational(1, 10)));
  if (magnitude.is_negative()) magnitude = canon_rat_neg(magnitude);
  if (options.max_step && detail::rat_abs(*options.max_step) < magnitude) magnitude = detail::rat_abs(*options.max_step);
  walk.current = initial.anchor;
  walk.step = canon_rat_mul(magnitude, Rational(walk.direction));
  walk.step_ceiling = magnitude;
  const long long digits = node_digits(options);
  walk.min_step = num_detail::decimal_unit(digits < 12 ? digits : 12);
  walk.digits = digits;
  walk.state.clear();
  for (const Rational& value : initial.values) walk.state.push_back(double_of(value));
  walk.step_cap = options.max_steps > 0 ? options.max_steps : options.limits.max_evaluations / 4;
  walk.interpolant = &interpolant;
  append_node(interpolant, walk.current, walk.state, walk.digits);
  // EDO-004: âncorta a linha DENSE com a derivada da própria âncora (amostrada, sem novo método).
  const auto anchor_slope = sample_slopes(shape, walk.current, walk.state, digits);
  if (anchor_slope) {
    interpolant.derivs.resize(initial.values.size());
    append_slope(interpolant, *anchor_slope, digits);
  }
  return true;
}

OdeSolution run_rk4(const CoupledShape& shape, const InitialValues& initial, const OdeRange& range,
                    const OdeOptions& options) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape)) {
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

double dp_weight(const DpPair& pair) {
  return static_cast<double>(pair.num) / static_cast<double>(pair.den);
}

Rational dp_rat(long long numerator, long long denominator) {
  const auto quotient = canon_rat_div(Rational(numerator), Rational(denominator));
  return quotient.value_or(Rational());   // tabelas acima têm denominadores não-nulos por contrato
}

// Tempo do nó do estágio: t + step·c_i em ARITMÉTICA RACIONAL exata (como o meio-passo do RK4).
Rational stage_node_time(const Rational& t, const Rational& step, int stage,
                         const RkFamily& family) {
  return canon_rat_add(t,
                       canon_rat_mul(step, dp_rat(family.nodes[stage].num, family.nodes[stage].den)));
}

// Estado do estágio: state + h·Σ_j w(stage,j)·k[j] (combinação em double, como o RK4).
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

// Avanço de solução: state + h·Σ_j b_j·k[j] (b = linha de ordem 5 ou do par embarcado).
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

// Norma local escalada: máximo sobre componentes de |y5−y4|/(abs+rel·|y5|). Exceder 1 rejeita.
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

// Uma tentativa completa: 6 estágios amostrados via sample_slopes (nós racionais exatos); polo
// (amostra não-finita) devolve nullopt e quem chama encolhe o passo, como no RK4.
// Uma tentativa completa: `family.stages` estágios amostrados via sample_slopes (nós racionais
// exatos); polo (amostra não-finita) devolve nullopt e quem chama encolhe o passo, como no RK4.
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

// Reta nodal à DIREITA do passo: quem é FSAL usa o estágio já amostrado em t+h (custo zero). Quem
// NÃO é (RKF45 tem último estágio em c=1/2) precisa amostrar f(t+h, y_{n+1}) — sem isso a linha
// Hermite guardaria a reta de OUTRO ponto rotulada como borda do passo.
std::optional<std::vector<double>> right_slope_of(const RkFamily& family, const CoupledShape& shape,
                                                 const WalkState& walk, const Rational& step,
                                                 const std::vector<double>& next,
                                                 const std::vector<double>& stored) {
  if (family.last_stage_at_target) return stored;
  return sample_slopes(shape, canon_rat_add(walk.current, step), next, walk.digits);
}

// Passos ACEITOS no estado completo + nó armazenado (disciplina do RK4: overshoot aparado em
// `current`; o valor carrega a evolução do passo inteiro).
void dp_commit(WalkState& walk, const Rational& step, std::vector<double> next,
               const std::vector<double>& right_slope) {
  walk.state = std::move(next);
  walk.current = canon_rat_add(walk.current, step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  append_node(*walk.interpolant, walk.current, walk.state, walk.digits);
  append_slope(*walk.interpolant, right_slope, walk.digits);   // EDO-004: estágio c=1 já amostrado
  walk.steps++;
}

// Controlador clássico: safety·erro^(-1/5) preso em [1/5, 5]; erro<=zero significa passo perfeito.
double dp_control_factor(double ratio) {
  const double raw = ratio <= 0.0 ? 5.0 : 0.9 * std::pow(ratio, -0.2);
  return std::min(5.0, std::max(0.2, raw));
}

int sign_of(const Rational& value) { return value.sign() < 0 ? -1 : 1; }

// Reconstrói o passo como racional de denominador LIMITADO: mantém nós temporais racionais exatos
// sem permitir que fatores sucessivos inflacionem denominadores sem limite (lição do bug medido).
// O duplo JÁ carrega o sinal do passo — reverte-lo aqui invertia marcha retrograda (bug medido).
Rational dp_resized_step(const Rational& step, double factor) {
  const Rational resized = num_detail::rational_of_double(double_of(step) * factor, 15)
                               .value_or(Rational());
  return resized.is_zero() ? detail::rat_half(step) : resized;
}

// PASSO EFETIVO com CORTE DE FRONTEIRA: perto do alvo o passo é aparado para CAIR EXATAMENTE
// sobre ele — sem corte, o nó final carrega estado evoluído além da borda rotulado como se fosse a
// própria borda. nullopt marca o piso de conversão (parada honesta, nunca passo 0 silencioso).
std::optional<double> dp_effective_step(const WalkState& walk, Rational& step_out) {
  const Rational remaining = detail::rat_sub(walk.target, walk.current);
  step_out = detail::rat_abs(remaining) < detail::rat_abs(walk.step)
               ? canon_rat_mul(detail::rat_abs(remaining), Rational(sign_of(walk.step)))
               : walk.step;
  return num_detail::rational_to_double(step_out);
}

// Polo em qualquer ponto do passo (num estágio interno OU na reta de borda): encolhe pela metade e
// informa se ainda há marcha. Piso alcançado ou encolhimentos sem fim => Stalled (parada honesta,
// jamais passo 0 silencioso). Uniformiza os dois sítios que antes duplicavam este bloco.
Advance shrink_after_pole(WalkState& walk, const Rational& step) {
  walk.step = detail::rat_half(step);
  walk.shrinks++;
  if (detail::rat_abs(walk.step) < walk.min_step || walk.shrinks > 512) return Advance::Stalled;
  return Advance::Shrink;
}

Advance advance_stepper(WalkState& walk, const CoupledShape& shape, const RkFamily& family) {
  Rational step;
  const auto converted = dp_effective_step(walk, step);
  if (!converted || *converted == 0.0) return Advance::Stalled;
  const double h = *converted;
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

// Tolerâncias POR CHAMADA (COB-06): explícitas explicitamente, OU derivadas dos goals NOMEADOS
// (NDSOLVE-PARITY: AccuracyGoal→abs via goals.accuracy_digits, PrecisionGoal→rel via
// goals.precision_digits — dígitos de acurácia ABSOLUTA/precisão RELATIVA buscados), OU das
// dígitas dos nós com piso de certificação 12 — estágios em double não provam menos que isso.
// Prioridade POR CANAL: explícita > goal > deriva-de-dígitos. Sem nada declarado o caminho é o
// HISTÓRICO (byte-a-byte). Zero/negativo/goal≤0/conversão-impossível => ausência tipada InvalidArgument.
bool read_tolerance(const OdeOptions& options, WalkState& walk) {
  const long long certified = walk.digits < 12 ? walk.digits : 12;
  const auto resolve = [&](const std::optional<Rational>& declared,
                           const std::optional<long long>& goal) -> std::optional<double> {
    std::optional<Rational> value = declared;
    if (!value && goal) {
      if (*goal <= 0) return std::nullopt;          // goal ≤ 0 não é "ignorar": é entrada inválida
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
  if (!absolute || !relative) return false;
  walk.tol_abs = *absolute;
  walk.tol_rel = *relative;
  return true;
}

long long adaptive_attempt_cap(const OdeOptions& options, std::size_t components, int stages) {
  const long long per_attempt =
      static_cast<long long>(stages) * static_cast<long long>(components ? components : 1);
  const long long cap = per_attempt > 0 ? options.limits.max_evaluations / per_attempt : 1;
  return cap < 1 ? 1 : cap;
}

OdeSolution run_adaptive(const CoupledShape& shape, const InitialValues& initial,
                         const OdeRange& range, const OdeOptions& options,
                         const RkFamily& family) {
  OdeSolution solution;
  Interpolant interpolant;
  interpolant.values.resize(initial.values.size());
  WalkState walk;
  if (!prepare_walk(walk, initial, range, options, interpolant, shape) || !read_tolerance(options, walk)) {
    solution.status = NumericStatus::NotConverged;    // âncora inválida OU tolerância não-positiva
    solution.failure = FailureKind::InvalidArgument;
    return solution;
  }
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
// Design registrado no card EDO-007 (docs/TODO.md): preditor AB4(55,−59,37,−9)/24 e corretor
// AM4(9,19,−5,1)/24 sobre QUATRO inclinações nodais consecutivas (PECE clássico: prediz com o
// histórico, avalia no nó PREDITO, corrige, REAMOSTRA no nó aceito — o histórico sempre carrega
// a reta consistente g(x_i,y_i)). Histórico < 4 => BOOTSTRAP por RK4 na MESMA grade. Coeficientes
// multistep exigem GRADE UNIFORME: o passo efetivo é span/N com N = ceil(|span|/nominal) — racional
// exato e o último nó cai EXATAMENTE sobre o alvo; polo em meio-corrida não responde encolhendo
// (quebraria o stencil) ⇒ StepTooSmall honesto com a solução parcial preservada (passo variável é
// gap DECLARADO do método, não defeito silente). Nós seguem BoundKind::Unknown: o integrador sabe
// o valor, não o erro — amostragem não é prova, nada aqui certifica.

// Combinação pondendada Σ w_k·f_k sobre todas as componentes, escalada por h/24 (AB4 e AM4
// compartilham o denominador — o /24 vive AQUI, uma vez só).
void abam_blend(std::vector<double>& state, double h, const long long* weights,
                const std::vector<const std::vector<double>*>& terms) {
  for (std::size_t component = 0; component < state.size(); ++component) {
    double accumulator = 0.0;
    for (std::size_t index = 0; index < terms.size(); ++index)
      accumulator += static_cast<double>(weights[index]) * (*terms[index])[component];
    state[component] += h / 24.0 * accumulator;
  }
}

const long long kAB4[4] = {55, -59, 37, -9};   // aplicados a f_n, f_{n−1}, f_{n−2}, f_{n−3}
const long long kAM4[4] = {9, 19, -5, 1};      // aplicados a f_{n+1}, f_n, f_{n−1}, f_{n−2}

struct AdamsRun {
  std::vector<std::vector<double>> history;   // retas nodais g(x_i,y_i), antiga → nova (janela ≤ 4)
  long long evaluations = 0;                  // amostras escalares totais, componentes incluídas
};

void adams_remember(AdamsRun& run, const std::vector<double>& slope) {
  run.history.push_back(slope);
  if (run.history.size() > 4) run.history.erase(run.history.begin());
}

// Preditor AB4: state + h/24·(55·f_n − 59·f_{n−1} + 37·f_{n−2} − 9·f_{n−3}).
std::vector<double> abam_predict(const std::vector<double>& state, double h, const AdamsRun& run) {
  std::vector<double> next = state;
  const std::vector<const std::vector<double>*> window = {
      &run.history[3], &run.history[2], &run.history[1], &run.history[0]};
  abam_blend(next, h, kAB4, window);
  return next;
}

// Corretor AM4: state + h/24·(9·f_{n+1} + 19·f_n − 5·f_{n−1} + f_{n−2}); f_{n+1} vem do nó
// PREDITO (PECE clássico — o estágio de avaliação usa a previsão, nunca o valor corrigido).
std::vector<double> abam_correct(const std::vector<double>& state, double h, const AdamsRun& run,
                                 const std::vector<double>& fresh) {
  std::vector<double> next = state;
  const std::vector<const std::vector<double>*> window = {&fresh, &run.history[3],
                                                         &run.history[2], &run.history[1]};
  abam_blend(next, h, kAM4, window);
  return next;
}

// Aceita um passo da grade: tempo avança em racional EXATO, overshoot defensivo aparado (na grade
// uniforme ele não acontece — span = N·passo exato), nó + reta densa armazenados como no RK4.
void adams_commit(WalkState& walk, const std::vector<double>& next, const std::vector<double>& slope,
                  AdamsRun& run) {
  walk.state = next;
  walk.current = canon_rat_add(walk.current, walk.step);
  const bool overshot = (walk.direction > 0 && walk.current > walk.target) ||
                        (walk.direction < 0 && walk.current < walk.target);
  if (overshot) walk.current = walk.target;
  append_node(*walk.interpolant, walk.current, walk.state, walk.digits);
  append_slope(*walk.interpolant, slope, walk.digits);
  adams_remember(run, slope);
  walk.steps++;
}

// Um passo RK4 NA GRADE MULTISTEP (bootstrap enquanto o histórico tem menos de 4 retas) MAIS a reta
// nodal amostrada no extremo novo — os estágios internos não são a reta f_n do nó. Amostra
// não-finita (polo) antes de completar o nó => false: quem chama para HONESTAMENTE tipado.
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

// Um passo PECE com histórico cheio: prediz (AB4), avalia no nó previsto (E), corrige (AM4) e
// REAMOSTRA no nó aceito — o histórico carrega sempre a reta g(x_{n+1},y_{n+1}) consistente.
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

// Grade uniforme do multistep: N = ceil(|span|/|nominal|), contido na zona segura de long long —
// quociente fora dela (ou conversão impossível) torna a grade INDECLARÁVEL: ausência estruturada,
// jamais truncamento silencioso em overflow.
std::optional<long long> adams_grid_size(const WalkState& walk) {
  const auto span = num_detail::rational_to_double(detail::rat_abs(detail::rat_sub(walk.target, walk.current)));
  const auto magnitude = num_detail::rational_to_double(detail::rat_abs(walk.step));
  if (!span || !magnitude || *magnitude <= 0.0 || *span / *magnitude > 1e12) return std::nullopt;
  return std::max<long long>(1, static_cast<long long>(std::ceil(*span / *magnitude)));
}

enum class AdamsStart { Ready, Invalid, PoleAtAnchor };

// Prepara a corrida multistep: o walk herdado do RK4 (âncora, direção, cap, linha densa) MAIS a
// grade uniforme (passo = span/N racional exato) e a primeira reta do histórico. Estados de saída:
// Invalid (âncora/bordas/conversão inválidas), PoleAtAnchor (polo NA âncora: marcha impossível),
// Ready. Toda falha viaja como ESTADO tipado — nenhum passo fabricado.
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
  if (!adaptive && !adams && !rkf45 && options.method != OdeMethod::Auto &&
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
  if (rkf45) return run_adaptive(*shape, *initial, range, options, kRKF_FAMILY);
  return adaptive ? run_adaptive(*shape, *initial, range, options, kDP_FAMILY)
                  : run_rk4(*shape, *initial, range, options);
}

// Monotonia dos nós em ordem de marcha (ascendente OU descendente, nunca alternância): é a pré-
// condição da interpolação; violação é ENTRADA AMBÍGUA => recusa nomeada, jamais escolha muda.
bool monotone_nodes(const std::vector<Rational>& nodes) {
  for (std::size_t index = 1; index < nodes.size(); ++index)
    if ((nodes[index - 1] < nodes[index]) != (nodes[0] < nodes[1]) || nodes[index] == nodes[index - 1])
      return false;
  return true;
}

// EDO-004: linha DENSE completa quando TODAS as componentes têm derivadas alinhadas aos nós.
bool dense_available(const Interpolant& solution, long long component) {
  return static_cast<std::size_t>(component) < solution.derivs.size() &&
         solution.derivs[static_cast<std::size_t>(component)].size() == solution.nodes.size();
}

// Hermite cúbica no passo [node_i, node_{i+1}] com valores nas bordas + derivadas nodais guardadas
// dos estágios já amostrados na aceitação. Aritmética racional EXATA; o bound permanece Unknown
// (resto local não é provado aqui — honestidade D10/F10). Nos dois sentidos de marcha: width
// carrega o sinal e t = offset/width ∈ [0,1] mantém as bases cúbicas válidas.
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
    return Error{FailureKind::InvalidArgument, "interpolate: interpolante sem nós"};
  if (component < 0 || static_cast<std::size_t>(component) >= solution.values.size())
    return Error{FailureKind::InvalidArgument, "interpolate: componente fora do alcance"};
  const Rational lower = solution.nodes.front() < solution.nodes.back() ? solution.nodes.front()
                                                                        : solution.nodes.back();
  const Rational upper = solution.nodes.front() < solution.nodes.back() ? solution.nodes.back()
                                                                        : solution.nodes.front();
  if (point < lower || point > upper)
    return Error{FailureKind::InvalidArgument,
                 "interpolate: ponto fora do domínio dos nós (sem extrapolação silenciosa)"};
  if (!monotone_nodes(solution.nodes))
    return Error{FailureKind::InvalidArgument,
                 "interpolate: nós não-monotônicos (direção de marcha ambígua)"};
  if (dense_available(solution, component)) {
    const std::size_t index = bracket_index(solution.nodes, point);
    if (point != solution.nodes[index] && index + 1 < solution.nodes.size())
      return hermite_segment(solution, component, index, point);
    return solution.values[static_cast<std::size_t>(component)][index];
  }
  return linear_interpolation(solution, component, point);
}

}  // namespace symmath
