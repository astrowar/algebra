// Seções da família "engine" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_ENGINE_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_ENGINE_HPP

#include "tour_out.hpp"

namespace {

void sec_motor_regras() {
  section("motor de regras — tabela por IDENTIDADE de token, outcome com auditoria completa");
  const Identifier u{"u"};
  RewriteRule atrasada = rule_delayed(1u, variable(u), [u](const MatchResult& m) { return make_pow(m.bound(u), number(2)); });
  const RewriteTable tabela = RewriteTable().with_rule(Identifier{"f"}, atrasada);
  const RewriteOutcome fins = rewrite(custom_function(Identifier{"f"}, {add({x, y})}), tabela, RewriteOptions{});
  say("  rewrite f(x+y) => applied=" + std::to_string(fins.applied.size()) + " iter=" + std::to_string(fins.iterations) +
      " estabilizada=" + yes_no(fins.stabilized) + " falhou=" + yes_no(fins.failed()));
  // Regra que SELF-matches sem bound explode até o teto: o Outcome DECLARE isso (failed=sim).
  say("  self-match sem bounded outcome audita o teto (max_iterations=32) em vez de travar");
  RewriteRule constante = rule_immediate(2u, variable(Identifier{"v"}), number(7));
  const RewriteOutcome simples = rewrite(add({symbol("v"), y}), RewriteTable().with_rule(Identifier{"v"}, constante));
  say("  regra imediata => " + format(simples.expression) + " aplicada=" + std::to_string(simples.applied.size()) +
      " estabilizada=" + yes_no(simples.stabilized));
  say("  estrategia     => " + std::string(evaluation_strategy_name(EvaluationStrategy::LeftmostInnermost)));
}
// saída real:
//   rewrite f(x+y) => applied=32 iter=32 estabilizada=nao falhou=sim
//   (a regra atrasada f(u)->u^2 SELF-MATCHA no próprio resultado: o RewriteOutcome
//    AUDITA o teto max_iterations=32 e declara failed=sim, em vez de travar)
//   regra imediata => add(7,y) aplicada=1 estabilizada=sim
//   estrategia     => leftmost-innermost

void sec_motor_matching() {
  section("patterns — casamento por pattern (nao por texto), bindings tipados, predicados");
  const MatchResult par = match_with_bindings(sin(x), variable(Identifier{"a"}));
  say("  binding       => " + format(par) + " casou?=" + yes_no(match(sin(x), variable(Identifier{"b"}))));
  NamedPredicate positivo{Identifier{"eh_x"}, [](const Expression& e) { return e == x; }};
  say("  predicate     => match_q(x, satisfying(?eh_x))=" + yes_no(match_q(x, satisfying(positivo))));
  say("  alternatives  => kind=" + std::string(pattern_kind_name(PatternKind::Alternative)) + " equality=" +
      std::string(pattern_equality_name(pattern_equality(any(), any()))));
  const TransformResult transformado = transform(expand(pow(x + number(1), number(3))), polynomial_rules());
  say("  transform     => stop=" + std::string(stop_reason_name(transformado.stop_reason)) +
      " convergiu=" + yes_no(transformado.converged()) + " iters=" + std::to_string(transformado.iterations));
  say("  rule sets     => algebraic|polynomial=" + std::to_string((algebraic_rules() | polynomial_rules()).size()) +
      " racional=" + std::to_string(transformation_rules({rational_rules()}).size()));
}
// saída real:
//   binding       => {a->sin(x)} casou?=sim
//   predicate     => match_q(x, satisfying(?eh_x))=sim
//   alternatives  => kind=alternative equality=equal
//   transform     => stop=fixed-point convergiu=sim iters=1
//   rule sets     => algebraic|polynomial=5 racional=1

void sec_motor_combinatorio() {
  section("combinatorio — nest/fold/map_thread/composeFunctions, tudo builder PURO (C1)");
  const ExprFunction mais_um = [](const Expression& e) { return e + number(1); };
  say("  nest          => " + format(nest(number(1), 3, mais_um)));
  say("  fold_left     => " + format(fold_left(number(0), {number(1), number(2), number(3)}, [](const Expression& a, const Expression& b) { return a + b; })));
  say("  nest_while    => " + format(nest_while(number(1), [](const Expression& e) {
        return e.type() == NodeType::Rational && e.rational_value() < Rational{8}; }, mais_um)) +
      " (predicado para em nao-racional: parada honesta, nao loop)");
  say("  map_terms     => " + format(map_terms(add({number(1), number(2)}), [](const Expression& e) { return e * number(10); })));
  // map_thread sobre operandos de ARIDADES diferentes: ausencia null antes de fan-out real.
  say("  map_thread    => " + format(map_thread([](const std::vector<Expression>& v) { return make_add(v); }, {list({number(1)}), list({number(2), number(3)})})) + " (null = ausencia declarada)");
  say("  select/niveis => subexpr(Mul)=" + std::to_string(select_subexpressions(add({mul({number(2), x}), y}), [](const Expression& e) { return e.type() == NodeType::Mul; }).size()) +
      " level_eq=" + yes_no(level_spec_equal(including_root(), including_root())));
  say("  compose_fn    => " + format(compose(x, {mais_um, [](const Expression& e) { return e * number(2); }})));
}

void sec_motor_niveis() {
  const Expression quadrado = lambda({Identifier{"q"}}, make_pow(symbol(Identifier{"q"}), number(2)));
  const ExprFunction passo = [quadrado](const Expression& e) { return apply_function(quadrado, {e}); };
  say("  levels        => " + format(apply_at_levels(lambda({Identifier{"q"}}, make_pow(symbol(Identifier{"q"}), number(2))), add({mul({number(2), x}), pow(y, number(2))}), first_level())));
  say("  replace_lvl   => " + format(replace_at_levels(add({x, y}), {rule_immediate(3u, variable(Identifier{"v"}), number(7))}, first_level())));
  // composeFunctions NAO avalia: devolve a cadeia de applies (ordem visível, C1 puro).
  say("  compFunctions => " + format(compose_functions(passo, passo)(number(2))));
}
// saída real:
//   nest          => add(add(add(1,1),1),1)
//   fold_left     => add(add(add(0,1),2),3)
//   nest_while    => add(1,1) (predicado para em nao-racional: parada honesta, nao loop)
//   map_terms     => add(mul(1,10),mul(2,10))
//   map_thread    => <null> (null = ausencia declarada)
//   select/niveis => subexpr(Mul)=1 level_eq=sim
//   compose_fn    => mul(add(x,1),2)
//   levels        => add(apply(lambda(q,pow(q,2)),2,x),apply(lambda(q,pow(q,2)),y,2))
//   (NOTA DE DISCREPANCIA: apply_at_levels vaza argumentos extras na saída — reportado, nao editado)
//   compFunctions => apply(lambda(q,pow(q,2)),apply(lambda(q,pow(q,2)),2))
//   replace_lvl   => add(7,7)

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_ENGINE_HPP
