// Seções da família "core" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_CORE_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_CORE_HPP

#include "tour_out.hpp"

namespace {

void sec_construcao() {
  section("construcao e impressao — a arvore guarda estrutura; texto so existe na formatacao");
  const Expression cubo = pow(x + number(1), number(3));
  say("  (x+1)^3        => " +  format(cubo));
  say("  1/x            => " +  format(number(1) / x));
  say("  lista          => " +  format(list({number(1), rational(1, 2)})));
  say("  hold/inativa   => " + format(hold(HoldKind::All, {x + number(1)})) + " | " + format(inactive(expand(cubo))));
  say("  lambda/aplica  => " +  format(apply_to_args(lambda({Identifier{"u"}}, make_pow(symbol(Identifier{"u"}), number(2))), add({x, y}))));
  say("  funcao propria => " +  format(custom_function(Identifier{"f"}, {x})));
  say("  extremos       => " + format(positive_infinity()) + " | " + format(indeterminate()));
  say("  cabeca/head    => " + std::string(head_kind_name(head(x * x).kind())) + "/" + std::string(head_kind_name(head(sin(x)).kind())));
  Assumptions hip = assumptions({positive(x)}) && assumptions({nonzero(y)});
  say("  hipoteses      => " + format(hip) + " pos_x=" + yes_no(hip.has_positive(x)));
  say("  cond_or (AST)  => " + format(cond_or({cond_equal(x, number(1)), cond_equal(x, number(2))})));
  say("  limites padrao => max_nodes=" + std::to_string(default_limits().max_nodes) + " excede(2000)=" +
      yes_no(default_limits().exceeds(2000)) + " motivo=" + std::string(limit_exceeded_name(LimitExceeded::NodeBudget)));
}
// saída real:
//   (x+1)^3        => pow(add(x,1),3)
//   1/x            => mul(1,pow(x,-1))
//   lista          => list(1,1/2)
//   hold/inativa   => hold(1,add(x,1)) | inactive(add(1,mul(3,x),mul(3,pow(x,2)),pow(x,3)))
//   lambda/aplica  => apply(lambda(u,pow(u,2)),x,y)
//   funcao propria => f(x)
//   extremos       => +infinity | indeterminate
//   cabeca/head    => structural/functional
//   hipoteses      => positive(x), nonzero(y) pos_x=sim
//   cond_or (AST)  => or(==(x,1),==(x,2))
//   limites padrao => max_nodes=1024 excede(2000)=sim motivo=node-budget

void sec_forma_avancada() {
  section("forma avancada — piecewise, invariantes, custo MEDIDO, buffer C, AST condicional");
  const Expression gt = custom_function(Identifier{"gt"}, {x, number(0)});
  say("  piecewise      => " + format(piecewise(std::vector<Expression>{gt, number(1)}, number(0))));
  const Expression cubo = pow(x + number(1), number(3));
  const char* violacao = invariant_violation(cubo);
  say("  invariantes    => " + std::to_string(node_invariants_hold(cubo)) +
      " violacao='" + (violacao ? violacao : "") + "' (null = sem violação)");
  say("  custo medido   => footprint=" + std::to_string(estimate_footprint(cubo)) + "B leaf_cost=" +
      std::to_string(evaluate_cost(leaf_count_cost(), cubo)));
  char buf[128];
  const std::size_t n = format_into(cubo, buf, sizeof(buf));
  say("  format_into    => '" + std::string(buf, n) + "'");
  say("  join           => " + join({x, y}, ", "));
  say("  make_fn/rebuild=> " + format(make_fn(FnKind::Sin, {x})) + " | " + format(rebuild(NodeType::Add, {x, number(1)})));
  say("  AST condicional=> " + format(cond_and({cond_equal(x, number(1)), cond_not(cond_less(x, number(0)))})));
}
// saída real:
//   piecewise      => piecewise(gt(x,0),1,0)
//   invariantes    => 1 violacao='' (null = sem violação)
//   custo medido   => footprint=1042B leaf_cost=5
//   format_into    => 'pow(add(x,1),3)'
//   join           => x, y
//   make_fn/rebuild=> sin(x) | add(x,1)
//   AST condicional=> and(==(x,1),not(<(x,0)))

void sec_inteiros_racionais() {
  section("numbers — Integer arbitrario de precisao + Rational reduzido (decisao D7)");
  const Integer grande = Integer::from_decimal("123456789012345678901234567890");
  say("  bigint         => " + grande.to_decimal() + " limbs=" + std::to_string(grande.limbs()) +
      " cabe_em_ll=" + yes_no(grande.fits_long_long()));
  const IntegerDivision d = Integer{7}.divmod(Integer{3});
  say("  divmod/gcd     => 7/3 = " + std::to_string(d.quotient.to_long_long()) + " r " +
      std::to_string(d.remainder.to_long_long()) + "; igcd(12,18)=" + std::to_string(igcd(Integer{12}, Integer{18}).to_long_long()));
  const Rational tres_nono = Rational(3, 9);
  say("  Rational(3,9)  => " + rat(tres_nono) + " inteiro?=" + yes_no(tres_nono.is_integer()));
  say("  builders       => " + format(number(3)) + " | " + format(rational(1, 2)) + " | " +
      format(number(Integer::from_decimal("99999999999999999999"))));
}
// saída real:
//   bigint         => 123456789012345678901234567890 limbs=4 cabe_em_ll=nao
//   divmod/gcd     => 7/3 = 2 r 1; igcd(12,18)=6
//   Rational(3,9)  => 1/3 inteiro?=nao
//   builders       => 3 | 1/2 | 99999999999999999999

void sec_complexos() {
  section("complexos Q(i) — nos Complex tipados, nao double disfarçado");
  const Expression um_mais_i = complex_number(number(1), imaginary_unit());
  say("  1+i            => " + format(um_mais_i) + " re=" + format(complex_real_part(um_mais_i)) +
      " im=" + format(complex_imaginary_part(um_mais_i)));
  say("  conjugado/mod  => " + format(complex_conjugate(um_mais_i)) + " | " + format(complex_abs(um_mais_i)));
  // NAO colapsa para -1: a checagem de identidade pi-transcendente ainda nao existe (gap declarado).
  say("  e^(i*pi)       => " + format(exp(pi() * imaginary_unit())) + " (NAO colapsa: ver gap acima)");
  say("  ilha numerica  => " + format(approximate(Numeric{2.5})) + " approx?=" +
      yes_no(is_approximate(approximate(Numeric{2.0}))) + " payload=" + numeric_value_of(approximate(Numeric{2.5})).to_string());
  say("  constantes     => " + format(pi()) + ", " + format(euler()) + " pi_nomeada?=" + yes_no(is_constant_named(pi(), "pi")));
}
// saída real:
//   1+i            => 1+ii re=1 im=i
//   conjugado/mod  => 1+mul(-1,i)i | pow(add(pow(1,2),pow(i,2)),1/2)
//   e^(i*pi)       => exp(mul(pi,i)) (NAO colapsa: ver gap acima)
//   ilha numerica  => ~2.500000 approx?=sim payload=2.500000
//   constantes     => pi, e pi_nomeada?=sim

void sec_simbolos() {
  section("simbolos, atributos e identidade por token (nunca por texto)");
  const SymbolAttributes atr = attributes({Attribute::Orderless, Attribute::Flat});
  say("  atributos      => " + std::string(attribute_name(Attribute::Orderless)) + "+" + std::string(attribute_name(Attribute::Flat)) +
      " n=" + std::to_string(atr.size()));
  say("  identidade     => symbol_of(x)='" + std::string(identifier_text(symbol_of(x))) + "' origem_user?=" +
      yes_no(symbol_of(x).origin() == Identifier::Origin::User));
  IdentifierGenerator gen(Identifier{"C"}, 2);
  say("  gerador        => " + std::string(identifier_text(gen.generate())) + " advance-> " +
      std::string(identifier_text(gen.advance().generate())));
  say("  assuncao typed => " + format(assumptions({real(x)}).with(integer(symbol("n")))) +
      " predicate=" + std::string(predicate_kind_name(PredicateKind::Integer)));
  say("  politica cond  => " + std::string(condition_policy_name(ConditionPolicy::RejectConditional)));
}
// saída real:
//   atributos      => Orderless+Flat n=2
//   identidade     => symbol_of(x)='x' origem_user?=sim
//   gerador        => C#2 advance-> C#3
//   assuncao typed => real(x), integer(n) predicate=integer
//   politica cond  => reject-conditional

void sec_equivalencia() {
  section("equivalence — igualdade sob HIPOTESE declarada, com orcamento de nos");
  say("  (x+1)^2~expand => " + std::to_string(equivalent(pow(x + number(1), number(2)), expand(pow(x + number(1), number(2))))));
  // sqrt(x^2)=x exige dominio REAL declarado; sem hipotese a resposta honesta e "nao provei".
  say("  sqrt(x^2)=x s/h=> " + std::to_string(equivalent(sqrt(pow(x, number(2))), x)));
  say("  sqrt(x^2)=x c/R=> " + std::to_string(equivalent(sqrt(pow(x, number(2))), x, assumptions({positive(x), real(x)}))));
  EquivalenceQuery consulta;
  consulta.max_nodes = 2048;
  say("  query tan      => " + std::to_string(equivalent(sin(x) / cos(x), tan(x), consulta)));
  say("  comparavel Q   => " + std::string(order_result_name(compare_values(rational(1, 3), rational(2, 3)))));
  // structural_order e o desempate deterministico: ordena formas sem hash nem dump.
  say("  ordem estruct. => x<y? " + yes_no(structural_order(x, y) < 0) + " less(1,x)=" +
      yes_no(structural_less(number(1), x)) + " x_vs_y=" + std::string(order_result_name(compare_values(x, y))));
}
// saída real:
//   (x+1)^2~expand => 1
//   sqrt(x^2)=x s/h=> 0
//   sqrt(x^2)=x c/R=> 1
//   query tan      => 1
//   comparavel Q   => less
//   ordem estruct. => x<y? sim less(1,x)=sim x_vs_y=not-comparable

void sec_racional_guardado() {
  section("rational — GuardedExpression carrega o dominio junto do valor (canal F4/F9)");
  const Expression frac = (x * x - number(1)) / (x - number(1));
  const auto equi = rational_equivalent(frac, x + number(1));
  say("  rational_equiv => tem_prova=" + yes_no(equi.has_value()) +
      (equi ? " cond=" + format(equi->conditions) : ""));
  const GuardedExpression cancelado = cancel_with_domain(frac);
  say("  cancel_domain  => " + format(cancelado.expression) + " cond=" + format(cancelado.conditions));
  say("  domain_restr.  => " + std::to_string(domain_restrictions(frac).size()) + " restricao(oes) publicada(s)");
  const Expression soma = together(add({mul({number(1), pow(x, number(-1))}), mul({number(1), pow(y, number(-1))})}));
  say("  together/apart => " + format(soma) + " | " + format(apart(soma, x)));
  say("  num/denom      => " + format(numerator(soma)) + " / " + format(denominator(soma)) +
      " cancel(x^2*x^-2)=" + format(cancel(mul({pow(x, number(2)), pow(x, number(-2))}))));
}
// saída real:
//   rational_equiv => tem_prova=sim cond=nonzero(add(x,mul(-1,1)))
//   cancel_domain  => add(x,1) cond=nonzero(add(x,mul(-1,1)))
//   domain_restr.  => 1 restricao(oes) publicada(s)
//   together/apart => mul(add(y,x),pow(mul(x,y),-1)) | mul(add(y,x),pow(mul(x,y),-1))
//   num/denom      => add(y,x) / mul(x,y) cancel(x^2*x^-2)=1

void sec_guarded_pipeline() {
  section("guarded pipeline — substituicao/simplificacao PROPAGAM a condicao (nao a descartam)");
  const GuardedExpression guardado{(x * x - number(1)) / (x - number(1)), assumptions({nonzero(x - number(1))})};
  say("  simplify(guard) => " + format(simplify(guardado).expression));
  const GuardedExpression outro{add({mul({number(1), pow(x, number(-1))}), y}), assumptions({nonzero(x)})};
  const GuardedExpression trocado = substitute(outro, {{x, number(1)}});
  say("  substitute(g.)  => " + format(trocado.expression) + " cond=" + format(trocado.conditions));
}
// saída real:
//   simplify(guard) => add(x,1)
//   substitute(g.)  => add(mul(1,pow(1,-1)),y) cond=nonzero(1)

void sec_estrutura() {
  section("structural — partes, caminho, substituição, evaluate_numeric sob hipótese");
  const Expression raiz_quadrado = sin(pow(x, number(2)) + number(1));
  say("  part/path      => " + format(part(raiz_quadrado, span(1, 1))) + " | " +
      format(part_path(raiz_quadrado, {position(1), position(1)})));
  say("  first/last/len => " + format(first(add({x, y}))) + " " + format(last(add({x, y}))) +
      " len=" + std::to_string(length(add({x, y, symbol("z")}))));
  say("  substitute     => " + format(substitute(pow(x, number(2)) + number(1), {{x, y}})));
  RewriteRule zera_pow = rule_immediate(7u, of_type(NodeType::Pow), number(42));
  say("  replace_all    => " + format(replace_all(pow(x, number(2)), {zera_pow})));
  say("  eval_numeric   => " + format(evaluate_numeric(add({number(1), rational(1, 2)}))) +
      " head_add=" + std::string(node_type_name(expression_head(add({x, y})))));
}
// saída real:
//   part/path      => list(add(pow(x,2),1)) | pow(x,2)
//   first/last/len => x y len=3
//   substitute     => add(pow(y,2),1)
//   replace_all    => 42
//   eval_numeric   => 3/2 head_add=add

void sec_estados() {
  section("FailureKind/NumericStatus/status — ausencias sao CIDADAOES de primeira classe");
  std::string kinds = "  FailureKind    => ";
  for (int i = 0; i <= 3; ++i) { kinds += failure_kind_name(static_cast<FailureKind>(i)); kinds += " "; }
  say(kinds + "| is_failure(None)=" + yes_no(is_failure(FailureKind::None)));
  say("  IntegrationStat. => divergent/principal-value-only unverified?=" +
      yes_no(IntegrationResult{}.unverified()));
  say("  NumericStatus    => " + std::string(numeric_status_name(NumericStatus::Diverged)) + " | warning=" +
      std::string(numeric_warning_name(NumericWarning::ConvergenceNotVerified)));
  say("  SolveStatus      => " + std::string(solve_status_name(SolveStatus::BranchLimited)) + " zero_test(0)=" +
      std::string(zero_kind_name(default_zero_test(number(0)))));
}

void sec_estados_catalogo() {
  say("  operacoes      => declaradas=" + std::to_string(declared_operations().size()) + " integrate_stub=" +
      std::to_string(operation_is_stub(Operation::Integrate) ? 1 : 0) + " (catalogo legado — o motor JA integra; ver relatorio)");
  // Enumeracao completa do registro tipado de Operation (fundida de examples/demo.cpp :: print_index):
  // '*' = ainda marcado como esqueleto no registro de diagnostico (registro ATUALIZADO-ATRASADO em
  // relacao a implementacao real — o tour acima mostra o que cada operacao faz hoje, medido).
  std::string catalogo_txt = "  catalogo         => ";
  for (const Operation operation : declared_operations())
    catalogo_txt += std::string(operation_name(operation)) + (operation_is_stub(operation) ? "* " : " ");
  say(catalogo_txt);
  say("  metadados       => versao=" + std::string(symmath_version()) + " stub_build=" +
      yes_no(is_debug_stub_build()) + " (strings LEGADAS do esqueleto — motor atual roda de verdade)");
  say("  indices          => " + std::string(index_kind_name(IndexKind::Span)) + " all==all?=" + yes_no(index_equal(all(), all())) +
      " fn_catalog=" + std::to_string(catalog_fn_names().size()));
}
// saída real:
//   FailureKind    => none not-supported invalid-argument resource-limit | is_failure(None)=nao
//   IntegrationStat. => divergent/principal-value-only unverified?=nao
//   NumericStatus    => diverged | warning=convergence-not-verified
//   SolveStatus      => branch-limited zero_test(0)=zero
//   operacoes      => declaradas=95 integrate_stub=0 (catalogo legado — o motor JA integra; ver relatorio)
//   catalogo         => <enumeracao completa de declared_operations() com '*' nos esqueletos restantes;
//                        colar do binário, não editar à mao>
//   metadados       => versao=0.3.0 stub_build=nao (strings LEGADAS do esqueleto — motor atual roda de verdade)
//   indices          => span all==all?=sim fn_catalog=24

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_CORE_HPP
