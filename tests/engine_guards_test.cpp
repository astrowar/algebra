// engine_guards — pins P2 dos ramos de guarda de `src/engine/rules.cpp`
// (tetos de iteração/nós/memória, ciclo, regra vazia), `src/internal/walk.cpp`
// (LevelSpec: profundidade, include_self, nulo, pos-ordem) e
// `src/calculus/differentiate.cpp` (ordem negativa, |x| sem hipótese,
// funções sem regra, derive_vector bloqueado). Cada expectativa foi
// medida contra o motor rebuildado — guarda é contrato, não acidente.
#include "harness.hpp"

#include "internal/walk.hpp"

#include <symmath/calculus/differentiate.hpp>
#include <symmath/engine/rules.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression fn1(FnKind kind, const Expression& arg) {
  return make_fn(kind, std::vector<Expression>{arg});
}

void test_transform_guards() {
  group("guards_transform");
  const Expression x = symbol("x");
  // RuleSet vazio: NoRules sem falha — o motor existe, não há o que aplicar.
  const TransformResult empty = transform(make_add({x, number(1)}), RuleSet{});
  check(empty.stop_reason == StopReason::NoRules && empty.failure == FailureKind::None &&
            !empty.converged() && equivalent(empty.expression, make_add({x, number(1)})),
        "RuleSet vazio: NoRules sem falha, entrada preservada");
  // max_iterations=0: teto estourado antes de qualquer passada.
  TransformOptions zero_iter;
  zero_iter.max_iterations = 0;
  const TransformResult r0 = transform(make_add({x, number(0)}), algebraic_rules(), zero_iter);
  check(r0.stop_reason == StopReason::MaxIterations && r0.failure == FailureKind::ResourceLimit &&
            r0.iterations == 0,
        "max_iterations=0: MaxIterations + ResourceLimit");
  // max_iterations=1: uma passada aplica x+0 -> x, mas o ponto fixo não
  // é confirmado sem a segunda passada => teto, não convergência.
  TransformOptions one_iter;
  one_iter.max_iterations = 1;
  const TransformResult r1 = transform(make_add({x, number(0)}), algebraic_rules(), one_iter);
  // REVIEW(defect)[likely]: r1.iterations == 1 is not asserted (only r0 checks iterations); expected the pass count pinned here.
  check(r1.stop_reason == StopReason::MaxIterations && r1.failure == FailureKind::ResourceLimit &&
            equivalent(r1.expression, x),
        "max_iterations=1: aplica e para no teto (sem ponto fixo provado)");
  // Sem teto apertado: ponto fixo em 2 passadas.
  const TransformResult fixed = transform(make_add({x, number(0)}), algebraic_rules());
  check(fixed.stop_reason == StopReason::FixedPoint && fixed.failure == FailureKind::None &&
            fixed.converged() && fixed.iterations == 2 && equivalent(fixed.expression, x),
        "x+0 sob algebraic_rules: FixedPoint em 2 passadas");
  // max_nodes=1 abaixo do tamanho inicial => NodeLimit.
  TransformOptions tiny_nodes;
  tiny_nodes.max_nodes = 1;
  const TransformResult rn = transform(make_add({make_add({x, number(1)}), number(2)}),
                                       algebraic_rules(), tiny_nodes);
  check(rn.stop_reason == StopReason::NodeLimit && rn.failure == FailureKind::ResourceLimit,
        "max_nodes=1: NodeLimit");
  // max_nodes=0 é o desligamento explícito (sem teto), não zero-nós.
  TransformOptions no_nodes;
  no_nodes.max_nodes = 0;
  // REVIEW(defect)[likely]: max_nodes=0 case asserts only failure==None, not stop_reason, iterations or expression; expected FixedPoint and unchanged x+1 checked.
  check(transform(make_add({x, number(1)}), algebraic_rules(), no_nodes).failure ==
            FailureKind::None,
        "max_nodes=0: ilimitado (desligamento explícito)");
  // Orçamento de memória de 1 byte => MemoryBudget.
  TransformOptions tiny_mem;
  tiny_mem.memory_budget_bytes = 1;
  const TransformResult rm = transform(make_add({x, number(1)}), algebraic_rules(), tiny_mem);
  check(rm.stop_reason == StopReason::MemoryBudget && rm.failure == FailureKind::ResourceLimit,
        "memory_budget_bytes=1: MemoryBudget");
  // Entrada nula: ponto fixo trivial, sem falha.
  const TransformResult null_in = transform(Expression{}, algebraic_rules());
  check(null_in.stop_reason == StopReason::FixedPoint && null_in.failure == FailureKind::None &&
            null_in.expression.is_null(),
        "entrada nula: FixedPoint trivial");
}

void test_transform_cycle_and_growth() {
  group("guards_transform_ciclo_crescimento");
  const Expression x = symbol("x"), y = symbol("y");
  RuleSet cycle;
  cycle = cycle.with_rule(Rule{1, [](const Expression& e, const TransformContext&) {
                 if (expr_equal(e, symbol("x"))) return RuleResult::produced(symbol("y"));
                 return RuleResult::not_applicable();
               }});
  cycle = cycle.with_rule(Rule{2, [](const Expression& e, const TransformContext&) {
                 if (expr_equal(e, symbol("y"))) return RuleResult::produced(symbol("x"));
                 return RuleResult::not_applicable();
               }});
  const TransformResult detected = transform(x, cycle);
  check(detected.stop_reason == StopReason::CycleDetected &&
            detected.failure == FailureKind::ResourceLimit,
        "x<->y com detecção: CycleDetected, não convergência");
  TransformOptions no_detect;
  no_detect.cycle_detection = false;
  no_detect.max_iterations = 5;
  const TransformResult undetected = transform(x, cycle, no_detect);
  // REVIEW(defect)[likely]: undetected cycle expression is not asserted; expected undetected.expression == y after 5 passes from x (probe confirms).
  check(undetected.stop_reason == StopReason::MaxIterations &&
            undetected.failure == FailureKind::ResourceLimit && undetected.iterations == 5,
        "ciclo sem detecção: teto de iterações governa");
  // Regra crescente (x -> x+1): nunca estabiliza; teto nomeia o fim.
  RuleSet grow;
  grow = grow.with_rule(Rule{7, [](const Expression& e, const TransformContext&) {
           if (e.type() == identity_of(AtomicNodeType::Symbol)) return RuleResult::produced(make_add({e, number(1)}));
           return RuleResult::not_applicable();
         }});
  TransformOptions four;
  four.max_iterations = 4;
  const TransformResult grown = transform(x, grow, four);
  // REVIEW(defect)[likely]: grown expression is not asserted; expected x+1+1+1+1 after 4 passes (probe confirms); expected value check here.
  check(grown.stop_reason == StopReason::MaxIterations && grown.iterations == 4,
        "regra crescente: MaxIterations em 4 passadas");
  // Literais de stop_reason_name (tabela completa).
  check(std::string(stop_reason_name(StopReason::FixedPoint)) == "fixed-point" &&
            std::string(stop_reason_name(StopReason::MaxIterations)) == "max-iterations" &&
            std::string(stop_reason_name(StopReason::NodeLimit)) == "node-limit" &&
            std::string(stop_reason_name(StopReason::RecursionLimit)) == "recursion-limit" &&
            std::string(stop_reason_name(StopReason::CycleDetected)) == "cycle-detected" &&
            std::string(stop_reason_name(StopReason::TimeBudget)) == "time-budget" &&
            std::string(stop_reason_name(StopReason::NoRules)) == "no-rules" &&
            std::string(stop_reason_name(StopReason::MemoryBudget)) == "memory-budget",
        "stop_reason_name: oito literais estáveis");
}

// mul_zero recusa fator Pow(0,0) (DEC-13, como pow_zero_rule); trig unaria
// exige exatamente um argumento (sin(0,5) nao vira 0 descartando o 2o).
void test_rules_zero_pow_zero_e_trig_unaria() {
  group("guards_rules_zero_pow_zero_trig");
  const Expression x = symbol("x");
  const Expression zero_zero = make_mul({number(0), make_pow(number(0), number(0))});
  const TransformResult refused = transform(zero_zero, algebraic_rules());
  check(refused.failure == FailureKind::None && refused.stop_reason == StopReason::FixedPoint &&
            equivalent(refused.expression, zero_zero),
        "mul_zero recusa 0*Pow(0,0) (indeterminado DEC-13, permanece intacto)");
  const TransformResult nested = transform(
      make_mul({number(0), make_add({make_pow(number(0), number(0)), number(1)})}), algebraic_rules());
  check(equivalent(nested.expression,
                   make_mul({number(0), make_add({make_pow(number(0), number(0)), number(1)})})),
        "mul_zero recusa Pow(0,0) aninhado em outro fator");
  check(equivalent(transform(make_mul({number(0), x}), algebraic_rules()).expression, number(0)),
        "controle: 0*x ainda vira 0");
  const Expression sin_two = make_fn(FnKind::Sin, {number(0), number(5)});
  check(equivalent(transform(sin_two, trigonometric_rules()).expression, sin_two),
        "trig_zero exige aridade 1: sin(0,5) permanece intacto");
  check(equivalent(transform(make_fn(FnKind::Sin, {number(0)}), trigonometric_rules()).expression,
                   number(0)),
        "controle: sin(0) ainda vira 0");
  check(equivalent(transform(make_fn(FnKind::Cos, {number(0), number(5)}), trigonometric_rules()).expression,
                   make_fn(FnKind::Cos, {number(0), number(5)})),
        "trig_zero exige aridade 1: cos(0,5) permanece intacto");
}

void test_walk_guards() {
  group("guards_walk");
  const Expression expr = make_add({make_mul({symbol("x"), number(2)}), number(3)});
  // Profundidade 0 sem include_self: nada qualifica, árvore intacta.
  const Expression untouched = rewrite_levels(
      expr, LevelSpec{0, false},
      [](const Expression&, long long) -> std::optional<Expression> {
        return std::optional<Expression>(number(99));
      });
  check(expr_equal(untouched, expr), "LevelSpec{0,false}: nenhum nó qualifica");
  // Profundidade 0 com include_self: só a raiz é substituída.
  const Expression root_only = rewrite_levels(
      expr, LevelSpec{0, true},
      [](const Expression&, long long) -> std::optional<Expression> {
        return std::optional<Expression>(number(99));
      });
  check(expr_equal(root_only, number(99)), "LevelSpec{0,true}: só a raiz qualifica");
  // Profundidade 1: filhos sim, raiz não.
  const Expression depth1 = rewrite_levels(
      expr, LevelSpec{1, false},
      [](const Expression& e, long long) -> std::optional<Expression> {
        if (e.type() == identity_of(AlgebraicNodeType::Mul)) return std::optional<Expression>(number(42));
        return std::nullopt;
      });
  check(expr_equal(depth1, make_add({number(42), number(3)})),
        "LevelSpec{1,false}: filho Mul substituído, raiz intacta");
  // Nulo: identidade, sem visita.
  const Expression null_out = rewrite_levels(
      Expression{}, LevelSpec{-1, true},
      [](const Expression&, long long) -> std::optional<Expression> {
        return std::optional<Expression>(number(1));
      });
  check(null_out.is_null(), "rewrite_levels(nulo) devolve nulo");
  // Pos-ordem: filhos antes do pai (Mul vira 42 antes de a raiz ser vista).
  const Expression post = rewrite_postorder(
      expr, LevelSpec{-1, true},
      [](const Expression& e) -> std::optional<Expression> {
        if (e.type() == identity_of(AlgebraicNodeType::Mul)) return std::optional<Expression>(number(42));
        return std::nullopt;
      });
  // REVIEW(defect)[confirmed]: handler returns nullopt for Add, so a pre-order traversal gives the same add(42,3); expected a handler that distinguishes child-before-parent (e.g. records visit order).
  check(expr_equal(post, make_add({number(42), number(3)})),
        "rewrite_postorder: filho Mul substituído, raiz reconstruída");
  // Índice linear pré-ordem: add, mul, x, 2, 3.
  // REVIEW(defect)[likely]: only size 5 is asserted, not the claimed pre-order sequence add,mul,x,2,3; expected node-type sequence checked.
  check(linear_index(expr).size() == 5, "linear_index: 5 nós em pré-ordem");
  check(linear_index(Expression{}).empty(), "linear_index(nulo) é vazio");
}

void test_differentiate_guards() {
  group("guards_differentiate");
  const Expression x = symbol("x"), y = symbol("y");
  check(differentiate(Expression{}, x).is_null(), "derivada de nulo: ausência");
  check(differentiate(x, Expression{}).is_null(), "derivada wrt variável nula: ausência");
  const auto negative = differentiate(make_pow(x, number(2)), x, -1);
  check(!ok(negative) && error_of(negative).kind == FailureKind::InvalidArgument &&
            error_of(negative).detail == FailureDetail::DifferentiateNegativeOrder,
        "ordem negativa: Error nomeado (não integral disfarçada)");
  check(equivalent(value_of(differentiate(make_pow(x, number(2)), x, 0)), make_pow(x, number(2))),
        "ordem 0: identidade");
  // |x| sem hipótese: ausência; com nonzero(x) declarado: sign(x).
  check(differentiate(abs(x), x).is_null(), "D|x| sem hipótese: ausência honesta");
  check(equivalent(differentiate(abs(x), x, Assumptions{}.with(nonzero(x))), fn1(FnKind::Sign, x)),
        "D|x| sob nonzero(x): sign(x)");
  // log(|x|): a fórmula v′/v vale exatamente onde log|v| é definida — sem guarda.
  check(equivalent(differentiate(log(abs(x)), x), make_pow(x, number(-1))),
        "D log(|x|): x^(-1) (cadeia Abs ensinada)");
  check(equivalent(differentiate(log(abs(x)), x, Assumptions{}.with(nonzero(x))), make_pow(x, number(-1))),
        "D log(|x|) sob nonzero(x): x^(-1)");
  // |2x+1| só deriva sob guarda sobre a BASE (nonzero(2x+1)), não sobre x.
  const Expression base = make_add({make_mul({number(2), x}), number(1)});
  check(equivalent(differentiate(abs(base), x, Assumptions{}.with(nonzero(base))),
                   make_mul({fn1(FnKind::Sign, base), number(2)})),
        "D|2x+1| sob nonzero(2x+1): 2·sign(2x+1)");
  check(differentiate(abs(base), x, Assumptions{}.with(nonzero(x))).is_null(),
        "D|2x+1| sob nonzero(x) só: ausência (guarda precisa ser da base)");
  // Gamma sem regra no catálogo: ausência genérica (reason nulo no canal
  // differentiate_with_reason — o literal é do consumidor).
  check(differentiate(fn1(FnKind::Gamma, x), x).is_null(), "D Gamma(x): ausência (sem regra)");
  FailureDetail reason = FailureDetail::None;
  const Expression gamma_deriv =
      differentiate_with_reason(fn1(FnKind::Gamma, x), x, Assumptions{}, &reason);
  check(gamma_deriv.is_null() && reason == FailureDetail::None,
        "differentiate_with_reason(Gamma): reason None (ausência genérica)");
  // Cadeia de trig: D sin(sin(x)) existe (regra da cadeia).
  check(!differentiate(fn1(FnKind::Sin, fn1(FnKind::Sin, x)), x).is_null(),
        "D sin(sin(x)): regra da cadeia publica");
  // Parciais mistas com ordem negativa: Error, não silêncio.
  const auto mixed_neg = differentiate(make_pow(x, number(2)), {diff_var(x, number(0)),
                                                                diff_var(y, number(-1))});
  // REVIEW(defect)[likely]: only !ok() is asserted for the mixed negative-order case; expected error kind/detail pinned like the univariate negative-order check above.
  check(!ok(mixed_neg), "parcial mista com ordem negativa: Error");
  check(equivalent(value_of(differentiate(make_pow(x, number(2)), {diff_var(x, number(2))})),
                   number(2)),
        "segunda derivada de x²: 2");
  // derive_vector: primeiro componente fora do domínio bloqueia o canal.
  const DerivativeVectorResult blocked = derive_vector(
      list(std::vector<Expression>{make_pow(x, number(2)), fn1(FnKind::Gamma, x)}), x);
  // REVIEW(defect)[likely]: blocked.derivatives[0] value is never checked; expected derivatives[0] == 2 (derivative of x^2) asserted.
  check(blocked.failure == FailureKind::NotSupported && !blocked.complete() &&
            blocked.blocked_at.has_value() && *blocked.blocked_at == 1 &&
            blocked.derivatives.size() == 1,
        "derive_vector com Gamma: bloqueia no índice 1, prefixo preservado");
  const DerivativeVectorResult non_list = derive_vector(make_pow(x, number(2)), x);
  check(non_list.failure == FailureKind::InvalidArgument && !non_list.complete(),
        "derive_vector não-List: InvalidArgument");
  const DerivativeVectorResult empty = derive_vector(list(std::vector<Expression>{}), x);
  check(empty.failure == FailureKind::None && empty.complete() && empty.derivatives.empty(),
        "derive_vector List vazia: sucesso completo com zero componentes");
}

}  // namespace

int symmath_suite_engine_guards() {
  test_rules_zero_pow_zero_e_trig_unaria();
  test_transform_guards();
  test_transform_cycle_and_growth();
  test_walk_guards();
  test_differentiate_guards();
  return report("engine_guards OK");
}

SYM_MATH_REGISTER("engine_guards", "engine_guards", symmath_suite_engine_guards)
