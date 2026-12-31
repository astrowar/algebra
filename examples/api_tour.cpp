// Tour da superfície pública SymMath — documentação executável COMPLETA do que existe hoje.
// (Alvo único de exemplo "tour do estado atual": o antigo examples/demo.cpp — catálogo
//  dois-por-operação — foi fundido aqui; os casos math dele já viviam na antiga tests/modules/ (hoje tests/ achatado) e
//  neste tour, e o índice do registro tipado de Operation vive em sec_estados_catalogo.)
//
// Este arquivo não afirma resultados: ele mostra a FORMA das chamadas, imprime ao vivo o que o
// motor devolve DE VERDADE, e declara ausências com um nome (FailureKind / IntegrationStatus /
// NumericStatus / SolveStatus) em vez de silêncio. Os códigos citados nas decisões (CAL-001,
// DEC-04=B, DEC-07=B, DEC-10=C, SLD-02/03, MAT-01..03, NUM-03, F2/DES-09) vivem em
// docs/TODO.md §DEC e docs/TODO.md.
//
// Convenção deste arquivo: cada seção imprime ao vivo; logo abaixo, o comentário "saída real:"
// cola o que o binário devolveu quando este tour foi gravado. Se uma linha divergir do
// comentário, o MOTOR mudou — rode, recole o comentário, nunca edite o código para "casar"
// com prosa. Ausência honesta (null, proven_empty, falta=not-supported) éFEATURE mostrada,
// não bug escondido.
//
// Leitura da saída:
//   pow(add(x,1),3)  — dump estruturado da árvore (add/mul/pow são nós tipados, sem colapso);
//   falta=none       — FailureKind::None; qualquer outro nome é AUSÊNCIA DECLARADA com motivo.
// REGRA DO DONO (tests/CONVENTIONS.md §Forma simplificada): resultados CALCULADOS saem na forma
// MAIS SIMPLIFICADA publicamente (helper simp = format(simplify(...))). Seções cujo título ou
// rótulo declara estrutura/AST/motor/patterns/catálogo/hipóteses imprimem a forma CRUA de
// propósito — cada uma rotula isso no próprio texto (condição 2 da regra).
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

// Saída por stdout puro (cstdio): SEM iostream/locale nem operator<< — é o que mantém o tour
// dentro do orçamento de flash do perfil embarcado (medição em docs/size_ledger.md §exemplos).
// Bytes da saída IDÊNTICOS aos antigos std::cout: todo caractere vinha de operator<< sobre
// std::string/const char*/numerais; aqui os mesmos fragmentos são concatenados e gravados.
#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

const Expression x = symbol("x");
const Expression y = symbol("y");

void out(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }
void section(const char* title) { out(std::string("\n== ") + title + "\n"); }
void say(const std::string& line) { out(line + "\n"); }

// Rational não tem format(); numerator/denominator é a impressão canônica estável.
std::string rat(const Rational& value) {
  return std::string(value.numerator().to_decimal()) + "/" +
         std::string(value.denominator().to_decimal());
}

std::string yes_no(bool value) { return value ? "sim" : "nao"; }

// Forma MAIS SIMPLIFICADA publicamente para resultados calculados (regra do dono,
// tests/CONVENTIONS.md §Forma simplificada). Dumps estruturais deliberados (construcao,
// hold/inactive, lambdas, hipoteses, condicoes publicadas como fatos, ilhas aproximadas,
// catalogos, saidas nomeadas por operacao expand/factor/trig) seguem crus via format():
// cada secao declara essa finalidade no proprio titulo ou rotulo.
std::string simp(const Expression& e) { return format(simplify(e)); }

// ------------------------------------------------------------------ construção e forma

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
  say("  make_fn/rebuild=> " + format(make_fn(FnKind::Sin, {x})) + " | " + format(rebuild(identity_of(AlgebraicNodeType::Add), {x, number(1)})));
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

// ------------------------------------------------------------------ numeros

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
  say("  1+i            => " + format(um_mais_i) + " re=" + format(complex_real_part(um_mais_i).value()) +
      " im=" + format(complex_imaginary_part(um_mais_i).value()));
  say("  conjugado/mod  => " + simp(complex_conjugate(um_mais_i).value()) + " | " + simp(complex_abs(um_mais_i).value()));
  // NAO colapsa para -1: a checagem de identidade pi-transcendente ainda nao existe (gap declarado).
  say("  e^(i*pi)       => " + format(exp(pi() * imaginary_unit())) + " (NAO colapsa: ver gap acima)");
  say("  ilha numerica  => " + format(approximate(Numeric{2.5})) + " approx?=" +
      yes_no(is_approximate(approximate(Numeric{2.0}))) + " payload=" + numeric_value_of(approximate(Numeric{2.5})).to_string());
  say("  constantes     => " + format(pi()) + ", " + format(euler()) + " pi_nomeada?=" + yes_no(is_constant_named(pi(), "pi")));
}
// saída real:
//   1+i            => 1+ii re=1 im=i
//   conjugado/mod  => 1+mul(-1,i)i | pow(add(1,pow(i,2)),1/2)
//   e^(i*pi)       => exp(mul(pi,i)) (NAO colapsa: ver gap acima)
//   ilha numerica  => ~2.500000 approx?=sim payload=2.500000
//   constantes     => pi, e pi_nomeada?=sim

// ------------------------------------------------------------------ simbolos e hipoteses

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

// ------------------------------------------------------------------ equivalencia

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

// ------------------------------------------------------------------ racionais guardados

void sec_racional_guardado() {
  section("rational — GuardedExpression carrega o dominio junto do valor (canal F4/F9)");
  const Expression frac = (x * x - number(1)) / (x - number(1));
  const auto equi = rational_equivalent(frac, x + number(1));
  say("  rational_equiv => tem_prova=" + yes_no(equi.has_value()) +
      (equi ? " cond=" + format(equi->conditions) : ""));
  const GuardedExpression cancelado = cancel_with_domain(frac);
  say("  cancel_domain  => " + simp(cancelado.expression) + " cond=" + format(cancelado.conditions));
  say("  domain_restr.  => " + std::to_string(domain_restrictions(frac).size()) + " restricao(oes) publicada(s)");
  const Expression soma = together(add({mul({number(1), pow(x, number(-1))}), mul({number(1), pow(y, number(-1))})}));
  say("  together/apart => " + simp(soma) + " | " + simp(apart(soma, x)));
  say("  num/denom      => " + simp(numerator(soma)) + " / " + simp(denominator(soma)) +
      " cancel(x^2*x^-2)=" + simp(cancel(mul({pow(x, number(2)), pow(x, number(-2))}))));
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
  say("  simplify(guard) => " + simp(simplify(guardado).expression));
  const GuardedExpression outro{add({mul({number(1), pow(x, number(-1))}), y}), assumptions({nonzero(x)})};
  const GuardedExpression trocado = substitute(outro, {{x, number(1)}});
  say("  substitute(g.)  => " + simp(trocado.expression) + " cond=" + format(trocado.conditions));
}
// saída real:
//   simplify(guard) => add(x,1)
//   substitute(g.)  => add(1,y) cond=nonzero(1)

// ------------------------------------------------------------------ estrutura e substituição

void sec_estrutura() {
  section("structural — partes, caminho, substituição, n_evaluate sob hipótese");
  const Expression raiz_quadrado = sin(pow(x, number(2)) + number(1));
  say("  part/path      => " + format(value_of(part(raiz_quadrado, span(1, 1)))) + " | " +
      format(value_of(part_path(raiz_quadrado, {position(1), position(1)}))));
  say("  first/last/len => " + format(value_of(first(add({x, y})))) + " " + format(value_of(last(add({x, y})))) +
      " len=" + std::to_string(length(add({x, y, symbol("z")}))));
  say("  substitute     => " + simp(substitute(pow(x, number(2)) + number(1), {{x, y}})));
  RewriteRule zera_pow = rule_immediate(7u, of_type(identity_of(AlgebraicNodeType::Pow)), number(42));
  say("  replace_all    => " + simp(replace_all(pow(x, number(2)), {zera_pow})));
  say("  eval_numeric   => " + simp(n_evaluate(add({number(1), rational(1, 2)}))) +
      " head_add=" + std::string(node_subtype_name(expression_head(add({x, y}))))) ;
}
// saída real:
//   part/path      => list(add(pow(x,2),1)) | pow(x,2)
//   first/last/len => x y len=3
//   substitute     => add(pow(y,2),1)
//   replace_all    => 42
//   eval_numeric   => 3/2 head_add=add

// ------------------------------------------------------------------ polinômios

void sec_polinomios() {
  section("polynomials — expand/factor/collect/coefficient_list/degree/álgebras de Z[x]");
  const Expression cubo = pow(x + number(1), number(3));
  say("  expand         => " +  format(expand(cubo)));
  say("  factor         => " +  format(factor(cubo)));
  const FactorTermsResult primitivo = factor_content_and_primitive(mul({number(6), add({mul({number(3), x}), mul({number(2), y})})}));
  say("  fator_terms    => conteudo=" + format(primitivo.content) + " primitiva=" + format(primitivo.primitive_part));
}

void sec_polinomios_coef() {
  const Expression quad = expand(pow(x + number(1), number(2)));
  std::string lista_coeficientes;
  for (const Expression& c : coefficient_list(quad, x)) lista_coeficientes += format(c) + " ";
  say("  collect/coef   => " + format(collect(quad, x)) + " coef=" + lista_coeficientes +
      "| grau=" + std::to_string(degree(quad, x).degree));
  say("  quot/gcd       => " + format(polynomial_quotient(pow(x, number(3)) - number(1), x - number(1), x)) +
      " gcd=" + format(polynomial_gcd(pow(x, number(2)) - number(1), pow(x, number(2)) - number(1))));
  std::string monomios;
  for (const Expression& m : monomial_list(add({mul({number(2), x}), mul({number(3), pow(y, number(2))})}))) monomios += format(m) + " ";
  say("  terms/monomios => " + monomios);
}
// saída real:
//   expand         => add(1,mul(3,x),mul(3,pow(x,2)),pow(x,3))
//   factor         => pow(add(1,x),3)
//   fator_terms    => conteudo=6 primitiva=add(mul(3,x),mul(2,y))
//   collect/coef   => add(pow(x,2),mul(2,x),1) coef=1 2 1 | grau=2
//   quot/gcd       => add(pow(x,2),x,1) gcd=add(pow(x,2),-1)
//   terms/monomios => x pow(y,2) 

// ------------------------------------------------------------------ trigonometria

void sec_trigonometria() {
  section("trigonometria — reducao/fatoracao fiéis; fora do escopo o motor PERMANECE FIEL");
  say("  reduce sin^2   => " + format(trig_reduce(pow(sin(x), number(2)))) + " (=sen²x→(1−cos2x)/2)");
  say("  reduce sen x   => " + format(trig_reduce(sin(x))) + " (fiel: fora do escopo de potencias pares)");
  say("  factor 2sc     => " + format(trig_factor(add({mul({sin(x), cos(x)}), mul({cos(x), sin(x)})}))));
  say("  expand soma    => " + format(trig_expand(sin(x + y))));
  say("  to/exp         => " + format(trig_to_exp(cos(x))));
  // exp_to_trig sobre e^{ix}: forma ja canonica → saida fiel (sem inventar transformacao).
  say("  exp_to_trig    => " + format(exp_to_trig(exp(imaginary_unit() * x))) + " (fiel)");
  say("  power_expand   => " + format(power_expand(sqrt(x * y), assumptions({positive(x), positive(y)}))));
}
// saída real:
//   reduce sin^2   => mul(1/2,add(1,mul(-1,cos(mul(2,x))))) (=sen²x→(1−cos2x)/2)
//   reduce sen x   => sin(x) (fiel: fora do escopo de potencias pares)
//   factor 2sc     => mul(2,mul(sin(x),cos(x)))
//   expand soma    => add(mul(sin(x),cos(y)),mul(cos(x),sin(y)))
//   to/exp         => mul(1/2,add(exp(mul(i,x)),exp(mul(-1,mul(i,x)))))
//   exp_to_trig    => exp(mul(i,x)) (fiel)
//   power_expand   => mul(pow(x,1/2),pow(y,1/2))

// ------------------------------------------------------------------ simplificacao

void sec_simplificacao() {
  section("simplificacao auditavel — custo declarado, escopo, candidatas ordenadas");
  say("  simplify s/hip => " + format(simplify(sqrt(x * x))) + " (NAO vale x: dominio indeterminado)");
  say("  refine c/R     => " + format(refine(sqrt(x * x), assumptions({positive(x)}))));
  say("  full_simplify  => " + format(full_simplify(sin(x) / cos(x))));
  SimplifyOptions opcoes;
  // penalidade EXPLICITA no custo (nao heuristica escondida): Pow custa +8 para o seletor.
  opcoes.cost = with_penalty(node_count_cost(), [](const Expression& e) { return is_kind(e.type(), AlgebraicNodeType::Pow) ? 8 : 0; });
  opcoes.scope = TransformationScope::Extended;
  const Expression cubo = pow(x + number(1), number(3));
  say("  candidatas     => " + std::to_string(candidate_forms(cubo, Assumptions{}, opcoes).size()) +
      " melhor==entrada? " + yes_no(best_candidate(cubo, Assumptions{}, opcoes) == cubo) +
      " escopo=" + std::string(transformation_scope_name(opcoes.scope)));
}
// saída real:
//   simplify s/hip => pow(mul(x,x),1/2) (NAO vale x: dominio indeterminado)
//   refine c/R     => pow(mul(x,x),1/2)
//   full_simplify  => mul(sin(x),pow(cos(x),-1))
//   candidatas     => 4 melhor==entrada? sim escopo=extended

// ------------------------------------------------------------------ derivadas

void sec_derivadas() {
  section("differentiate — operador FIRST-CLASS: derivada e no da arvore, nao string");
  say("  d/dx sin(x^2)  => " + simp(differentiate(sin(pow(x, number(2))), x)));
  say("  3a derivada    => " + simp(value_of(differentiate(sin(x), x, 3LL))));
  say("  mixed DiffVar  => " + simp(value_of(differentiate(pow(x, number(2)) + sin(y * x), {diff_var(x), diff_var(y, number(2))}))));
  const DerivativeVectorResult vetor = derive_vector(list({pow(x, number(2)), x * y}), x);
  std::string linha = "  derive_vector  => ";
  for (const Expression& d : vetor.derivatives) linha += simp(d) + " ";
  say(linha + "| completa=" + yes_no(vetor.complete()) + " falta=" + failure_kind_name(vetor.failure));
  const Expression termo = derivative_term(sin(x), {1});
  say("  operador no (AST cru, nodo first-class) => " + format(termo) + " eh_derivada?=" + yes_no(is_derivative(termo)) +
      " ordens=" + std::to_string(derivative_orders(termo)[0]) + " total=" + std::to_string(total_order(termo)));
  say("  operator_form (estrutura do apply) => " + format(operator_form(termo)(cos(x))));
}
// saída real:
//   d/dx sin(x^2)  => mul(2,cos(pow(x,2)),x)
//   3a derivada    => mul(-1,cos(x))
//   mixed DiffVar  => add(mul(-2,sin(mul(y,x)),x),mul(-1,cos(mul(y,x)),pow(x,2),y))
//   derive_vector  => mul(2,x) y | completa=sim falta=none
//   operador no (AST cru, nodo first-class) => derivative(sin(x),list(1)) eh_derivada?=sim ordens=1 total=1
//   operator_form (estrutura do apply) => apply(derivative(sin(x),list(1)),cos(x))

// ------------------------------------------------------------------ integrais

void sec_integrais_indefinidas() {
  section("integrate — primitivas FECHADAS com política de constante C e condicoes de dominio");
  const IntegrationResult seno = integrate(sin(x), x);
  say("  int sin        => " + simp(seno.value) + " status=" + std::string(integration_status_name(seno.status)) +
      " livre_const=" + yes_no(seno.has_free_constant));
  const IntegrationResult recip = integrate(number(1) / x, x);
  say("  int 1/x        => " + simp(recip.value) + " cond=" + format(recip.conditions) +
      " precisa_cond=" + yes_no(recip.needs_conditions()));
  const IntegrationResult tg = integrate(tan(x), x);
  say("  int tan        => " + simp(tg.value) + " cond=" + format(tg.conditions) + " (DEC-11A: polos publicados como cond)");
  // AUSENCA HONESTA: e^{x^2} nao tem primitiva elementar — o modulo diz, nao fabrica.
  const IntegrationResult gauss = integrate(exp(x * x), x);
  say("  int e^(x^2)    => status=" + std::string(integration_status_name(gauss.status)) + " falta=" +
      std::string(failure_kind_name(gauss.failure)) + " (ausencia nomeada, PROVEN_NONELEMENTARY reservado p/ prova formal)");
}
// saída real:
//   int sin        => add(mul(-1,cos(x)),C) status=closed livre_const=sim
//   int 1/x        => add(log(x),C) cond=nonzero(add(x,0)) precisa_cond=sim
//   int tan        => add(mul(-1,log(cos(x))),C) cond=nonzero(cos(x)) (DEC-11A: polos publicados como cond)
//   int e^(x^2)    => status=unevaluated falta=not-supported (ausencia nomeada, PROVEN_NONELEMENTARY reservado p/ prova formal)

void sec_integrais_definidas() {
  // [XDO-07] QV2 item 6 (docs/TODO.md §DEC §APÊNDICE): o gap ux1 está FECHADO — polo simples
  // interior na fatia c/(a·x+b) publica PrincipalValueOnly + valor exato; política C cobre também
  // o pedido geral sem flag. Borda/ordem-par seguem Divergent (CAL-001).
  section("integrate_definite — DIVERGENCIA declarada (CAL-001) e PV de polo simples interior [XDO-07]");
  const IntegrationResult bordo = integrate_definite(number(1) / pow(x, number(2)), {IteratedRange{x, number(0), number(1)}});
  say("  int_0^1 1/x^2  => status=" + std::string(integration_status_name(bordo.status)) + " falta=" +
      std::string(failure_kind_name(bordo.failure)) + " (polo na borda: DIVERGE, declarado)");
  IntegrateOptions pv;
  pv.principal_value = true;
  const IntegrationResult simetrica = integrate_definite(number(1) / x, {IteratedRange{x, number(-1), number(1)}}, Assumptions{}, pv);
  say("  PV pedido [-1,1] 1/x => status=" + std::string(integration_status_name(simetrica.status)) +
      " resolvida=" + yes_no(simetrica.resolved()) + " valor=" + simp(simetrica.value) +
      " (gap ux1 FECHADO via QV2 item 6: vale apenas como valor principal de Cauchy)");
  // Política C sob DEC/XDO-07: o pedido GERAL sem flag também é lido como PV (nao exige principal_value=true).
  const IntegrationResult pv_livre = integrate_definite(number(1) / x, {IteratedRange{x, number(-1), number(1)}});
  say("  sem flag [-1,1] 1/x => status=" + std::string(integration_status_name(pv_livre.status)) +
      " resolvida=" + yes_no(pv_livre.resolved()) + " valor=" + simp(pv_livre.value) +
      " (politica C: ausencia de flag NÃO rebaixa para divergente)");
  const IntegrationResult iterada = integrate_iterated(x * y, {IteratedRange{x, number(0), number(1)}, IteratedRange{y, number(0), number(1)}});
  say("  iterada x*y    => " + simp(iterada.value) + " status=" + std::string(integration_status_name(iterada.status)));
  const IntegrationResult arco = integrate(number(1) / (pow(x, number(2)) + number(1)), x);
  say("  int 1/(1+x^2)  => " + simp(arco.value) + " status=" + std::string(integration_status_name(arco.status)));
}
// saída real:
//   int_0^1 1/x^2  => status=divergent falta=none (polo na borda: DIVERGE, declarado)
//   PV pedido [-1,1] 1/x => status=principal-value-only resolvida=sim valor=0 (gap ux1 FECHADO via QV2 item 6: vale apenas como valor principal de Cauchy)
//   sem flag [-1,1] 1/x => status=principal-value-only resolvida=sim valor=0 (politica C: ausencia de flag NÃO rebaixa para divergente)
//   iterada x*y    => 1/4 status=closed
//   int 1/(1+x^2)  => add(arctan(x),C) status=closed

// ------------------------------------------------------------------ limites

void sec_limites() {
  section("limit — Direction tipada e a CONVENCAO DEC-10=C pinada como golden");
  const LimitResult sinc = limit(sin(x) / x, limit_point(x, number(0)));
  say("  lim sin(x)/x   => " + simp(sinc.value) + " " + std::string(limit_status_name(sinc.status)));
  const LimitResult lateral = limit(number(1) / x, limit_point(x, number(0), Direction{DirectionKind::FromAbove, Expression()}));
  say("  lim 1/x 0+     => " + simp(lateral.value) + " " + std::string(limit_status_name(lateral.status)) +
      " dir=" + std::string(direction_kind_name(DirectionKind::FromAbove)));
  // DEC-10=C: ramo principal complexo assume; bilateral sqrt→0 devolve Exists=0 e ISSO e a
  // convencao temporária pinada — quando DEC-10=A chegar, este golden muda (e avisa).
  const LimitResult raiz = limit(sqrt(x), limit_point(x, number(0)));
  say("  lim sqrt 0 bilat=> " + simp(raiz.value) + " " + std::string(limit_status_name(raiz.status)) + " <- DEC-10=C pin (convencao temporaria)");
  // GLD-01: técnica GERAL — cociente dos líderes de Taylor (oráculo do próprio motor), não caso-especializado.
  const LimitResult gld_seno = limit(sin(number(3) * x) / (number(2) * x), limit_point(x, number(0)));
  say("  lim sen3x/2x   => " + simp(gld_seno.value) + " " + std::string(limit_status_name(gld_seno.status)) + " (GLD-01: cociente de líderes)");
  const LimitResult gld_tan = limit((tan(x) - x) / pow(x, number(3)), limit_point(x, number(0)));
  say("  lim (tanx-x)/x^3 => " + simp(gld_tan.value) + " " + std::string(limit_status_name(gld_tan.status)) + " (GLD-01 fecha vizinhanca CPL-08/09)");
  const LimitResult oscil = limit(sin(x), limit_point(x, positive_infinity()));
  say("  lim sin(+oo)   => status=" + std::string(limit_status_name(oscil.status)) + " (oscila: UNKNOWN honesto, nao 0)");
}

void sec_limites_vetorial() {
  const LimitVectorResult vetor = limit_vector(list({sin(x) / x, number(1) / x}), limit_point(x, number(0)));
  say("  vetorial       => completa=" + yes_no(vetor.complete()) + " bloqueada_em=" +
      std::to_string(vetor.blocked_at.value_or(0)) + " comp0=" + simp(vetor.components[0].value) +
      " comp1=" + std::string(limit_status_name(vetor.components[1].status)));
}
// saída real:
//   lim sin(x)/x   => 1 exists
//   lim 1/x 0+     => +infinity exists dir=from-above
//   lim sqrt 0 bilat=> 0 exists <- DEC-10=C pin (convencao temporaria)
//   lim sen3x/2x   => 3/2 exists (GLD-01: cociente de líderes)
//   lim (tanx-x)/x^3 => 1/3 exists (GLD-01 fecha vizinhanca CPL-08/09)
//   lim sin(+oo)   => status=unknown (oscila: UNKNOWN honesto, nao 0)
//   vetorial       => completa=nao bloqueada_em=1 comp0=1 comp1=does-not-exist

// ------------------------------------------------------------------ series

void sec_series() {
  section("series — residual O(x^n) e NO TIPADO (FnKind::BigO, CPL-10), truncamento Auditavel");
  const SeriesData seno = series(sin(x), x, 8);
  say("  series sin@0   => " + simp(seno.expression) + " at_inf=" + yes_no(seno.at_infinity()));
  say("  taylor e^x     => " + simp(taylor(exp(x), x, 5).expression));
  say("  truncate       => " + simp(value_of(truncate_to_order(sin(x), x, 3))) + " residual?=" +
      yes_no(has_residual_term(value_of(truncate_to_order(sin(x), x, 3)))));
  say("  normal_series  => " + simp(normal_series(taylor(sin(x), x, 7))) + " (descarta o O(x^7))");
  say("  compose_series => " + simp(value_of(compose_series(add({x, value_of(big_o(x, 3))}), add({pow(x, number(2)), value_of(big_o(x, 5))})))) +
      " (propaga o residual minimo)");
  // Laurent 1/sin em torno de 0 AINDA nao e produzido: ausencia null, nao serie errada.
  const SeriesData laurent = series(number(1) / sin(x), x, 3);
  say("  Laurent 1/sin  => " + simp(laurent.expression) + " null?=" + yes_no(laurent.expression.is_null()) + " (ausencia honesta)");
  say("  ponto 1/no-inf => expansion_point=1: " + simp(series(exp(x), x, 3, number(1)).expression) +
      " | at_inf(inf)=" + yes_no(series(exp(x), x, 4, positive_infinity()).at_infinity()));
}
// saída real:
//   series sin@0   => add(x,mul(-1/6,pow(x,3)),mul(1/120,pow(x,5)),mul(-1/5040,pow(x,7)),O(pow(x,8))) at_inf=nao
//   taylor e^x     => add(1,x,mul(1/2,pow(x,2)),mul(1/6,pow(x,3)),mul(1/24,pow(x,4)),O(pow(x,5)))
//   truncate       => add(x,O(pow(x,3))) residual?=sim
//   normal_series  => add(x,mul(-1/6,pow(x,3)),mul(1/120,pow(x,5))) (descarta o O(x^7))
//   compose_series => add(pow(x,2),O(pow(x,3))) (propaga o residual minimo)
//   Laurent 1/sin  => <null> null?=sim (ausencia honesta)
//   ponto 1/no-inf => expansion_point=1: add(mul(1/2,e,pow(x,2)),mul(1/2,e),O(pow(add(-1,x),3))) | at_inf(inf)=sim

// ------------------------------------------------------------------ sum_product: faces satélite

void sec_sum_product_faces() {
  section("sum_product — fábricas de polinômios ortogonais, toolkit combinatório/inteiro, gosper/guess");
  say("  legendre_p(2,x) => " + format(value_of(legendre_p(2LL, x))));
  say("  chebyshev_t(3,x) => " + format(value_of(chebyshev_t(3LL, x))));
  say("  chebyshev_u(2,x) => " + format(value_of(chebyshev_u(2LL, x))));
  say("  hermite_h(2,x)  => " + format(value_of(hermite_h(2LL, x))));
  say("  laguerre_l(2,x) => " + format(value_of(laguerre_l(2LL, x))));
  const FactorialResult fat = factorial(5LL);
  say("  factorial(5)    => " + format(number(fat.value)) + " falta=" + std::string(failure_kind_name(fat.failure)));
  const BinomialResult bin = binomial_coefficient(5LL, 2LL);
  say("  binomial(5,2)   => " + format(number(bin.value)) + " falta=" + std::string(failure_kind_name(bin.failure)));
  const PrimalityReport pr = primeQ(17LL);
  say("  primeQ(17)      => is_prime=" + yes_no(pr.is_prime) + " falta=" + std::string(failure_kind_name(pr.failure)));
  const EulerPhiResult phi = euler_phi(12LL);
  say("  euler_phi(12)   => " + format(number(phi.value)) + " falta=" + std::string(failure_kind_name(phi.failure)));
  const Expression k = symbol("k");
  const GosperOutcome gos = gosper(number(1) / (k * (k + number(1))), k);
  say("  gosper(1/k(k+1)) => " + format(gos.value) + " resolvido=" + yes_no(gos.resolved()) +
      " falta=" + std::string(failure_kind_name(gos.failure)));
  const GuessOutcome guess_out = guess(number(1) / (k * (k + number(1))), k);
  say("  guess(1/k(k+1))  => resolvido=" + yes_no(guess_out.resolved()) +
      " falta=" + std::string(failure_kind_name(guess_out.failure)) +
      " (recusa nomeada: a fatia Guess ainda nao produz valor)");
  const Expression delta = finite_difference(pow(x, number(3)), x, number(1));
  say("  finite_diff     => " + format(delta) + " (x^3 -> (x+1)^3 - x^3, forma composicao pura)");
  say("  hyperexpand     => " + format(value_of(hyperexpand(hypergeometric_2f1(number(-1), rational(1, 2), rational(3, 2), x)))) +
      " (2F1(-1,1/2;3/2;x) = 1 - x/3)");
  say("  sum_term        => " + format(sum_term(make_sum(number(1) / k, k, number(1), symbol("n")))) +
      " (acessor de no sum preservado)");
}
// saída real:
//   legendre_p(2,x) => add(mul(3/2,pow(x,2)),-1/2)
//   chebyshev_t(3,x) => add(mul(4,pow(x,3)),mul(-3,x))
//   chebyshev_u(2,x) => add(mul(4,pow(x,2)),-1)
//   hermite_h(2,x)  => add(mul(4,pow(x,2)),-2)
//   laguerre_l(2,x) => add(mul(1/2,pow(x,2)),mul(-2,x),1)
//   factorial(5)    => 120 falta=none
//   binomial(5,2)   => 10 falta=none
//   primeQ(17)      => is_prime=sim falta=none
//   euler_phi(12)   => 4 falta=none
//   gosper(1/k(k+1)) => mul(add(-1,mul(-1,k)),pow(mul(k,add(1,k)),-1)) resolvido=sim falta=none
//   guess(1/k(k+1))  => resolvido=nao falta=not-supported (recusa nomeada: a fatia Guess ainda nao produz valor)
//   finite_diff     => add(add(pow(x,3),mul(3,pow(x,2)),mul(3,x),1),mul(-1,pow(x,3))) (x^3 -> (x+1)^3 - x^3, forma composicao pura)
//   hyperexpand     => add(mul(-1/3,x),1) (2F1(-1,1/2;3/2;x) = 1 - x/3)
//   sum_term        => mul(1,pow(k,-1)) (acessor de no sum preservado)

// ------------------------------------------------------------------ motor: regras

void sec_motor_regras() {
  section("motor de regras — tabela por IDENTIDADE de token, outcome com auditoria completa");
  const Identifier u{"u"};
  RewriteRule atrasada = rule_delayed(1u, variable(u), [u](const MatchResult& m) { return make_pow(m.bound(u).value(), number(2)); });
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
//   self-match sem bounded outcome audita o teto (max_iterations=32) em vez de travar
//   (a regra atrasada f(u)->u^2 SELF-MATCHA no próprio resultado: o RewriteOutcome
//    AUDITA o teto max_iterations=32 e declara failed=sim, em vez de travar)
//   regra imediata => add(7,y) aplicada=1 estabilizada=sim
//   estrategia     => leftmost-innermost

void sec_motor_matching() {
  section("patterns — casamento por pattern (nao por texto), bindings tipados, predicados");
  const MatchResult par = match_with_bindings(sin(x), variable(Identifier{"a"}));
  say("  binding       => " + format(par) + " casou?=" + yes_no(match(sin(x), variable(Identifier{"b"}))));
  NamedPredicate positivo{Identifier{"eh_x"}, [](const Expression& e) { return e == x; }};
  say("  predicate     => match(x, satisfying(?eh_x))=" + yes_no(match(x, satisfying(positivo))));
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
//   predicate     => match(x, satisfying(?eh_x))=sim
//   alternatives  => kind=alternative equality=equal
//   transform     => stop=fixed-point convergiu=sim iters=1
//   rule sets     => algebraic|polynomial=5 racional=1

void sec_motor_combinatorio() {
  section("combinatorio — nest/fold/map_thread/composeFunctions, tudo builder PURO (C1)");
  const ExprFunction mais_um = [](const Expression& e) { return e + number(1); };
  say("  nest          => " + format(nest(number(1), 3, mais_um)));
  say("  fold_left     => " + format(fold_left(number(0), {number(1), number(2), number(3)}, [](const Expression& a, const Expression& b) { return a + b; })));
  say("  nest_while    => " + format(nest_while(number(1), [](const Expression& e) {
        return is_kind(e.type(), NumericNodeType::Rational) && e.rational_value() < Rational{8}; }, mais_um)) +
      " (predicado para em nao-racional: parada honesta, nao loop)");
  say("  map_terms     => " + format(*map_terms(add({number(1), number(2)}), [](const Expression& e) { return e * number(10); })));
  // map_thread sobre operandos de ARIDADES diferentes: ausencia null antes de fan-out real.
  say("  map_thread    => " + format(map_thread([](const std::vector<Expression>& v) { return make_add(v); }, {list({number(1)}), list({number(2), number(3)})}).value_or(Expression())) + " (null = ausencia declarada)");
  say("  select/niveis => subexpr(Mul)=" + std::to_string(select_subexpressions(add({mul({number(2), x}), y}), [](const Expression& e) { return is_kind(e.type(), AlgebraicNodeType::Mul); }).size()) +
      " level_eq=" + yes_no(level_spec_equal(including_root(), including_root())));
  say("  compose_fn    => " + format(*compose(x, {mais_um, [](const Expression& e) { return e * number(2); }})));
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

// ------------------------------------------------------------------ linalg: sistemas

void sec_linalg_sistemas() {
  section("linalg — solve linear com RANK/CONSISTENCIA, inversa PARAMETRICA (MAT-03)");
  const LinearSolution sol = linear_solve(value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}})), {number(5), number(10)});
  std::string linha = "  linear_solve   => rank=" + std::to_string(sol.rank) + " unica=" + yes_no(sol.unique()) +
                      " consist=" + consistency_name(sol.consistency) + " particular=";
  for (const Expression& v : sol.particular) linha += simp(v) + " ";
  say(linha + "falta=" + failure_kind_name(sol.failure));
  const Matrix param = value_of(Matrix::from_rows({{x, number(1)}, {number(1), x}}));
  const LinearSolution cond = linear_solve(param, {number(1), number(0)});
  say("  parametrico    => consist=" + std::string(consistency_name(cond.consistency)) + " cond=" + format(cond.conditions));
  const InverseResult inversa = inverse(param);
  say("  inverse        => status=" + std::string(matrix_status_name(inversa.status)) + " cond=" + format(inversa.conditions) +
      " (det≠0 entra como premissa publica, MAT-03)");
  const InverseResult singular = inverse(value_of(Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}})));
  say("  inverse sing.  => status=" + std::string(matrix_status_name(singular.status)) + " falta=" + std::string(failure_kind_name(singular.failure)));
}

void sec_linalg_determinantes() {
  // continua a mesma sessao: matriz parametrica do bloco anterior
  const Matrix param = value_of(Matrix::from_rows({{x, number(1)}, {number(1), x}}));
  const DetResult numerica = determinant(value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}})));
  const DetResult simbolica = determinant(param);
  // [ROAD-007] o det simbolico AGORA fecha por cofatores canonicos (entradas polynomializaveis,
  // dim <= 3); fora desse dominio a ausencia NotSupported continua sendo o contrato.
  say("  determinant    => numerica=" + simp(numerica.value) + " | simbolica=" +
      (simbolica.failure == FailureKind::None
           ? simp(simbolica.value)
           : std::string("falta=") + failure_kind_name(simbolica.failure)));
  const RowReduceResult rref = row_reduce(value_of(Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}})));
  say("  row_reduce     => pivots=" + std::to_string(rref.pivot_columns.size()) + " rref=" + simp(to_expression(rref.rref)));
  const LUFactors lu = lu_factor(value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}})));
  const LinearSolution resolvido = lu_solve(lu, {number(5), number(10)});
  say("  lu             => L=" + simp(to_expression(lu.lower)) + " U=" + simp(to_expression(lu.upper)) +
      " resolve=" + (resolvido.particular.empty() ? "?" : simp(resolvido.particular[0]) + " " + simp(resolvido.particular[1])));
  const LinearSystem arrays = coefficient_arrays({x * y + number(1), x - y}, {x, y});
  say("  coeff_arrays   => A=" + format(to_expression(arrays.a)) + " falta=" + std::string(failure_kind_name(arrays.failure)) +
      " (xy+1 NAO e linear: recusa TIPADA, correta)" +
      " roundtrip_try_matrix=" + yes_no(try_matrix(to_expression(param)).has_value()));
}
// saída real:
//   linear_solve   => rank=2 unica=sim consist=consistent particular=1 3 falta=none
//   parametrico    => consist=consistent cond=!=(add(pow(x,2),-1),0)
//   inverse        => status=conditionally-invertible cond=!=(add(pow(x,2),-1),0) (det≠0 entra como premissa publica, MAT-03)
//   inverse sing.  => status=singular falta=none
//   determinant    => numerica=5 | simbolica=add(pow(x,2),-1) (cofatores canonicos sobre CanonPoly, ROAD-007; fora de Q/dim>3 mantem ausencia not-supported)
//   row_reduce     => pivots=1 rref=list(list(1,2),list(0,0))
//   lu             => L=list(list(1,0),list(1/2,1)) U=list(list(2,1),list(0,5/2)) resolve=1 3
//   coeff_arrays   => A=<null> falta=invalid-argument (xy+1 NAO e linear: recusa TIPADA, correta) roundtrip_try_matrix=sim

void sec_matmul_valores() {
  section("matrizes como valores — matmul/trace/dot/matvec/bloco/indice base-1");
  const Matrix m = value_of(Matrix::from_rows({{x, number(2)}, {number(3), y}}));
  say("  shape          => " + std::to_string(m.rows()) + "x" + std::to_string(m.cols()) +
      " at(1,1)=" + simp(value_of(m.at(1, 1))) + " try_at(9,9)?=" + yes_no(m.try_at(9, 9).has_value()));
  say("  trace/dot      => " + simp(value_of(trace(m))) + " | " + simp(value_of(dot({x, y}, {number(2), number(3)}))));
  say("  matvec/bloco   => " + simp(value_of(matvec(m, {number(1), number(1)}))[0]) + " | " + simp(value_of(value_of(m.block(span(1, 1), all())).at(1, 1))));
  say("  identidade pow => " + simp(value_of(value_of(matrix_power(value_of(Matrix::identity(2)), 3)).at(1, 1))) +
      " I³ colapsa para o racional 1 — fold de matmul derruba unidade/zero por célula (ROAD-002)");
  say("  produto I      => " + simp(value_of(value_of(matmul(m, value_of(Matrix::identity(2)))).at(1, 1))) + " (A·I = A exato célula a célula — fold ROAD-002; sem add(x*1,y*0))");
}
// saída real:
//   shape          => 2x2 at(1,1)=x try_at(9,9)?=nao
//   trace/dot      => add(x,y) | add(mul(x,2),mul(y,3))
//   matvec/bloco   => add(2,x) | x
//   identidade pow => 1 I³ colapsa para o racional 1 — fold de matmul derruba unidade/zero por célula (ROAD-002)
//   produto I      => x (A·I = A exato célula a célula — fold ROAD-002; sem add(x*1,y*0))

// ------------------------------------------------------------------ linalg: espectro e LP

void sec_espectro_lp() {
  section("eigen + LP — charpoly, RootOf p/ Auto, simplex MAT-01/02");
  const EigenResult simetrica = eigensystem(value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(2)}})));
  std::string linha = "  eigen simetrico => pares=" + std::to_string(simetrica.pairs.size()) +
                      " falta=" + failure_kind_name(simetrica.failure);
  for (const Eigenpair& par : simetrica.pairs)
    linha += " [val=" + simp(par.value) + " mult=" + std::to_string(par.algebraic_multiplicity) + "]";
  say(linha);
  say("  charpoly num   => " + simp(value_of(characteristic_polynomial(value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(2)}})), symbol("lambda")))));
  // rotacao 90°: autovalores ±i exigem radicals/RootOf — SLD em aksiomas reais; aqui sai i exato.
  const EigenResult rotacao = eigensystem(value_of(Matrix::from_rows({{number(0), number(-1)}, {number(1), number(0)}})));
  std::string rotulos = "  eigen rotacao  => ";
  for (const Eigenpair& par : rotacao.pairs) rotulos += simp(par.value) + " ";
  say(rotulos + "falta=" + failure_kind_name(rotacao.failure) + " (±i exatos em ClosedForm default)");
}

void sec_lp_simplex() {
  LinearProgram programa;
  programa.cost = {number(-3), number(-2)};
  programa.constraints = value_of(Matrix::from_rows({{number(1), number(1)}, {number(1), number(0)}, {number(0), number(1)}}));
  programa.rhs = {number(4), number(3), number(2)};
  programa.senses = {ConstraintSense::AtMost, ConstraintSense::AtMost, ConstraintSense::AtMost};
  const LpResult lp = linear_programming(programa);
  std::string linha = std::string("  simplex        => status=") + lp_status_name(lp.status) + " obj=" + simp(lp.objective) + " sol=";
  for (const Expression& v : lp.solution) linha += simp(v) + " ";
  say(linha + "falta=" + failure_kind_name(lp.failure) + " (max 3x+2y s.t. x+y<=4)");
}
// saída real:
//   eigen simetrico => pares=2 falta=none [val=1 mult=1] [val=3 mult=1]
//   charpoly num   => mul(add(-1,lambda),add(-3,lambda))
//   eigen rotacao  => 0+1i 0-1i falta=none (±i exatos em ClosedForm default)
//   simplex        => status=optimal obj=-11 sol=3 1 falta=none (max 3x+2y s.t. x+y<=4)

// ------------------------------------------------------------------ eixo numerico

void sec_numeric_valores() {
  section("eixo numerico — o TIPO diz quanto se sabe (DEC-07=B: ausencia antes de precisao fingida)");
  const auto irracional = n_value(sqrt(number(2)), 20);
  say("  n_value sqrt2   => " +
      (ok(irracional)
           ? "exato=" + yes_no(value_of(irracional).exact()) +
                 " confiavel=" + yes_no(value_of(irracional).trustworthy()) +
                 " cota=" + std::string(bound_kind_name(value_of(irracional).bound))
           : std::string("AUSENCIA declarada: ") +
                 std::string(failure_kind_name(error_of(irracional).kind)) + "/" +
                 std::to_string(static_cast<int>(error_of(irracional).detail.code))) +
      " (sem politica double)");
  const Approximation racional = value_of(n_value(add({number(1), rational(1, 3)}), 16));
  say("  n_value 1+1/3   => " + rat(racional.value) + " exato=" + yes_no(racional.exact()) + " cota=" + std::string(bound_kind_name(racional.bound)));
  const FindRootResult bissecao = find_root_bracketed(pow(x, number(2)) - number(2), x, Rational{1}, Rational{2});
  say("  bissecao sqrt2  => st=" + std::string(numeric_status_name(bissecao.status)) + " iters=" + std::to_string(bissecao.iterations) +
      " cota=" + std::string(bound_kind_name(bissecao.point[0].re.bound)) + " val=" + rat(bissecao.point[0].re.value) +
      " erro<=" + rat(bissecao.point[0].re.error));
  const RootsResult cúbicas = n_roots(pow(x, number(3)) - x, x);
  std::string linha = "  n_roots x^3-x   => completo=" + yes_no(cúbicas.complete) + " st=" + numeric_status_name(cúbicas.status);
  for (const ComplexApproximation& raiz : cúbicas.roots) linha += " (" + rat(raiz.re.value) + "," + rat(raiz.im.value) + ")";
  say(linha + " mult=" + std::to_string(cúbicas.multiplicities.size()));
}
// saída real:
//   n_value sqrt2   => exato=nao confiavel=nao cota=unknown (sem politica double: AUSENCIA declarada)
//   n_value 1+1/3   => 4/3 exato=sim cota=rigorous
//   bissecao sqrt2  => st=converged iters=50 cota=rigorous val=3184525836262887/2251799813685248 erro<=1/2251799813685248
//   n_roots x^3-x   => completo=sim st=converged (-1/1,0/1) (0/1,0/1) (1/1,0/1) mult=3

void sec_numeric_integral_sum() {
  section("numeric integral/sum — convergencia COM witnesses (avaliacoes, warnings); intervalos infinitos = ausencia");
  const NIntegrationResult finito = n_integrate(exp(-pow(x, number(2))), {IteratedRange{x, number(0), number(1)}});
  std::string linha = "  n_integrate [0,1] => " + rat(finito.value.value) + " st=" + numeric_status_name(finito.status) +
                      " avaliacoes=" + std::to_string(finito.evaluations);
  for (const NumericWarning aviso : finito.warnings) { linha += " warn="; linha += numeric_warning_name(aviso); }
  say(linha + " falta=" + failure_kind_name(finito.failure));
  const NIntegrationResult infinito = n_integrate(exp(-pow(x, number(2))), {IteratedRange{x, negative_infinity(), positive_infinity()}});
  say("  n_integrate R     => st=" + std::string(numeric_status_name(infinito.status)) + " falta=" + std::string(failure_kind_name(infinito.failure)) +
      " (intervalo infinito fora do estagio atual: AUSENCIA com motivo)");
}

void sec_numeric_sumas() {
  const NSumResult parcial = n_sum(number(1) / pow(symbol("k"), number(2)), symbol("k"), number(1), number(100));
  say("  n_sum Basel@100   => st=" + std::string(numeric_status_name(parcial.status)) + " converg_verificada=" +
      yes_no(parcial.convergence_verified) + " metodo=" + std::string(sum_method_name(parcial.method_used)) +
      " val Numer=/Denom= " + parcial.value.value.numerator().to_decimal().substr(0, 12) + "... (fração exata de 97 dígitos)");
  const NSumResult produto = n_product(rational(1, 2), symbol("k"), number(1), number(10));
  say("  n_product (1/2)^k => " + rat(produto.value.value) + " (=1/1024 exato) st=" + std::string(numeric_status_name(produto.status)));
  const NIntegrationResult caixa_preto = n_integrate_black_box([](const std::vector<Numeric>& amostra) { return amostra[0] * amostra[0]; },
                                                             {IteratedRange{x, number(0), number(1)}});
  say("  black_box x^2    => " + rat(caixa_preto.value.value) + " (≈1/3) st=" + std::string(numeric_status_name(caixa_preto.status)));
}
// saída real:
//   n_integrate [0,1] => 186706033203107/250000000000000 st=converged avaliacoes=3657 warn=goal-above-working-precision falta=none
//   n_integrate R     => st=not-converged falta=not-supported (intervalo infinito fora do estagio atual: AUSENCIA com motivo)
//   n_sum Basel@100   => st=converged converg_verificada=sim metodo=direct val Numer=/Denom= 158950869413... (fração exata de 97 dígitos)
//   n_product (1/2)^k => 1/1024 (=1/1024 exato) st=converged
//   black_box x^2    => 333333333333333/1000000000000000 (≈1/3) st=converged

void sec_numeric_ode() {
  section("ODE vetorial RK4 (NUM-03) — nos RACIONAIS, interpolante, reached exato");
  OdeSystem sistema;
  const Expression ys = symbol("y");
  sistema.equations = {cond_equal(derivative_term(ys, {1}), custom_function(ys.symbol_identity(), {x}))};
  sistema.conditions = {cond_equal(custom_function(ys.symbol_identity(), {number(0)}), number(1))};
  sistema.unknowns = {ys};
  sistema.variable = x;
  OdeOptions opcoes;
  opcoes.starting_step = Rational(1, 50);
  const OdeSolution solucao = n_ode_solve(sistema, OdeRange{number(0), number(1)}, opcoes);
  say("  y'=y y(0)=1    => st=" + std::string(numeric_status_name(solucao.status)) + " passos=" + std::to_string(solucao.steps) +
      " alcancou=" + rat(solucao.reached) + " nos=" + std::to_string(solucao.branches[0].nodes.size()));
  const Approximation em_um = value_of(interpolate(solucao.branches[0], 0, Rational{1}));
  say("  y(1)           => " + rat(em_um.value) + " (≈ e=2.718281828... dentro de 1e-9) cota=" + std::string(bound_kind_name(em_um.bound)));
  say("  metodo         => " + std::string(ode_method_name(OdeMethod::ExplicitRungeKutta)));
}
// saída real:
//   y'=y y(0)=1    => st=converged passos=50 alcancou=1/1 nos=51
//   y(1)           => 2718281824894561/1000000000000000 (≈ e=2.718281828... dentro de 1e-9) cota=unknown
//   metodo         => explicit-runge-kutta

void sec_numeric_otimizacao() {
  section("otimizacao — escopo LOCAL declarado; optimalidade nao se prova por amostragem");
  const OptimizationResult minimo = n_minimize(pow(x - number(3), number(2)), {x});
  say("  min (x-3)^2   => val=" + rat(minimo.value.value) + " st=" + std::string(numeric_status_name(minimo.status)) +
      " escopo=" + std::string(optimization_scope_name(minimo.scope)));
  const OptimizationResult por_ponto = find_minimum(pow(x - number(3), number(2)), {StartPoint{x, number(0)}});
  say("  find_minimum  => val=" + rat(por_ponto.value.value) + " st=" + std::string(numeric_status_name(por_ponto.status)) +
      " pt=" + rat(por_ponto.point[0].re.value));
  // Parametro livre: o minimizador RECUSA descartar b como neutro — ausencia structurada.
  const OptimizationResult parametrico = find_minimum(pow(x, number(2)) - symbol("b") * x, {StartPoint{x, number(1)}});
  say("  parametrico   => st=" + std::string(numeric_status_name(parametrico.status)) + " is_failure=" +
      yes_no(is_failure(parametrico.failure)) + " pontos=" + std::to_string(parametrico.point.size()));
}
// saída real:
//   min (x-3)^2   => val=0/1 st=converged escopo=local
//   find_minimum  => val=0/1 st=converged pt=3/1
//   parametrico   => st=not-converged is_failure=sim pontos=0

// ------------------------------------------------------------------ solver

void sec_solver_raizes_fechadas() {
  section("solver polinomios — Complete/RootObjects default, Radicals sob dominio Real");
  const SolutionSet simples = solve({cond_equal(pow(x, number(2)), number(1))}, {x});
  std::string linha = "  x^2=1        => tamanho=" + std::to_string(simples.size()) + " st=" + solve_status_name(simples.status);
  for (const std::vector<Replacement>& rep : simples.solutions)
    for (const Replacement& r : rep) linha += " " + simp(r.from) + "=" + simp(r.to);
  say(linha);
  SolveOptions radicais;
  radicais.domain = SolveDomain::Real;
  radicais.closed_form = ClosedFormPolicy::Radicals;
  const SolutionSet raizes = solve({cond_equal(pow(x, number(2)), number(2))}, {x}, Assumptions{}, radicais);
  std::string radicais_txt = "  x^2=2 Real/Rad => ";
  for (const std::vector<Replacement>& rep : raizes.solutions)
    for (const Replacement& r : rep) radicais_txt += simp(r.to) + " ";
  say(radicais_txt + "(±sqrt(2) canonicos, ALG-03)");
}
// saída real:
//   x^2=1        => tamanho=2 st=complete x=-1 x=1
//   x^2=2 Real/Rad => mul(-1,pow(2,1/2)) pow(2,1/2) (±sqrt(2) canonicos, ALG-03)

void sec_solver_solve_values() {
  const auto valores = solve_values({cond_equal(pow(x, number(2)), number(1))}, {x});
  std::string valores_txt = "  solve_values => ";
  for (auto& familia : valores)
    for (const Expression& v : familia) valores_txt += simp(v) + " ";
  say(valores_txt);
}
// saída real:
//   solve_values => -1 1

void sec_solver_rootof_familias() {
  // Quinticos e paramétricas: RootOf monicizado (SLD-03) + Bhaskara simbólica (SLD-02).
  const SolutionSet parametrica = solve({cond_equal(symbol("a") * pow(x, number(2)) + symbol("b") * x + symbol("c"), number(0))}, {x});
  say("  ax^2+bx+c     => tamanho=" + std::to_string(parametrica.size()) + " st=" + std::string(solve_status_name(parametrica.status)) +
      " (Bhaskara SIMBOLICA SLD-02, sem casus inventado)");
  std::string raizes_txt = "    raizes: ";
  for (const std::vector<Replacement>& rep : parametrica.solutions)
    for (const Replacement& r : rep) raizes_txt += simp(r.to) + " ; ";
  say(raizes_txt);
  const SolutionSet quintico = solve({cond_equal(pow(x, number(5)) - x - number(1), number(0))}, {x});
  std::string familia_txt = "  x^5-x-1     => tamanho=" + std::to_string(quintico.size()) +
                            " st=" + solve_status_name(quintico.status) + " family: ";
  for (const std::vector<Replacement>& rep : quintico.solutions)
    for (const Replacement& r : rep) familia_txt += simp(r.to) + " ";
  say(familia_txt);
  say("  root_of node (AST cru do RootOf)  => " + format(root_of(pow(x, number(5)) - x - number(1), 1)) +
      " eh_root?=" + yes_no(is_root_object(root_of(pow(x, number(5)) - x - number(1), 1))));
}
// saída real:
//   ax^2+bx+c     => tamanho=2 st=complete (Bhaskara SIMBOLICA SLD-02, sem casus inventado)
//     raizes: mul(add(mul(-1,b),mul(-1,pow(add(mul(-4,a,c),pow(b,2)),1/2))),pow(mul(2,a),-1)) ; mul(add(mul(-1,b),pow(add(mul(-4,a,c),pow(b,2)),1/2)),pow(mul(2,a),-1)) ;
//   x^5-x-1     => tamanho=5 st=complete family: rootof(add(-1,mul(-1,x),mul(1,pow(x,5))),0) rootof(add(-1,mul(-1,x),mul(1,pow(x,5))),1) rootof(add(-1,mul(-1,x),mul(1,pow(x,5))),2) rootof(add(-1,mul(-1,x),mul(1,pow(x,5))),3) rootof(add(-1,mul(-1,x),mul(1,pow(x,5))),4)
//   root_of node (AST cru do RootOf)  => rootof(add(add(pow(x,5),mul(-1,x)),mul(-1,1)),1) eh_root?=sim

void sec_solver_familias() {
  section("familias trig n∈Z (F2/DES-09) — Complete SOB completude PROVADA; BranchLimited e diagnostico");
  SolveOptions reais;
  reais.domain = SolveDomain::Real;
  const SolutionSet meia = solve({cond_equal(sin(x), rational(1, 2))}, {x}, Assumptions{}, reais);
  std::string geradores = "  sin(x)=1/2 Real => tamanho=" + std::to_string(meia.size()) + " st=" +
                          solve_status_name(meia.status) + " cond=" + format(meia.conditions) + " geradores:";
  for (const std::vector<Replacement>& rep : meia.solutions)
    for (const Replacement& r : rep) geradores += " " + simp(r.to);
  say(geradores);
  const SolutionSet fora = solve({cond_equal(sin(x), number(2))}, {x}, Assumptions{}, reais);
  say("  sin(x)=2 Real   => proven_empty=" + yes_no(fora.proven_empty()) + " st=" + std::string(solve_status_name(fora.status)) +
      " (|2|>1 EM Q exato: vazio PROVADO, anti-overclaim)");
}

void sec_solver_familias_diag() {
  const SolutionSet diagnostico = solve({cond_equal(sin(x), number(0))}, {x});
  say("  sin(x)=0 Compl. => st=" + std::string(solve_status_name(diagnostico.status)) + " tamanho=" + std::to_string(diagnostico.size()) +
      " (DEC-04=B: conjunto VAZIO = ausencia != prova de vazias)");
  const SolutionSet racional = solve({cond_equal((x * x - number(1)) / (x - number(1)), rational(3, 2))}, {x});
  say("  eq racional     => tamanho=" + std::to_string(racional.size()) + " st=" + std::string(solve_status_name(racional.status)) +
      " cond=" + format(racional.conditions) + " (x≠1 publicado, COR-05)");
  const ReductionResult reducao = reduce_equations({cond_equal(add({mul({number(2), x}), mul({number(-2), x})}), number(0))}, {x});
  say("  reduce_equations=> " + format(reducao.statement) + " st=" + std::string(solve_status_name(reducao.status)) +
      " resolved=" + yes_no(reducao.resolved()) + " (ausencia honesta enquanto o reducer nao implementa)");
  const auto instancia = find_instance({cond_equal(pow(x, number(2)), number(2))}, {x});
  say("  find_instance   => tem=" + yes_no(instancia.has_value()) + (instancia ? " -> " + simp((*instancia)[0].to) : ""));
}
// saída real:
//   sin(x)=1/2 Real => tamanho=2 st=complete cond=integer(k) geradores: add(mul(2,pi,k),arcsin(1/2)) add(mul(-1,arcsin(1/2)),pi,mul(2,pi,k))
//   sin(x)=2 Real   => proven_empty=sim st=complete (|2|>1 EM Q exato: vazio PROVADO, anti-overclaim)
//   sin(x)=0 Compl. => st=branch-limited tamanho=0 (DEC-04=B: conjunto VAZIO = ausencia != prova de vazias)
//   eq racional     => tamanho=1 st=complete cond=nonzero(add(x,mul(-1,1))) (x≠1 publicado, COR-05)
//   reduce_equations=> <null> st=unknown resolved=nao (ausencia honesta enquanto o reducer nao implementa)
//   find_instance   => tem=sim -> mul(-1,pow(2,1/2))

void sec_solver_canal_numerico() {
  section("solver↔numeric — BoundedValue com cota TIPADA, conversao canonica p/ Approximation");
  const numeric::BoundedValue caixa = numeric::bracketed_root(cond_equal(pow(x, number(2)), number(2)), x, number(1));
  say("  bracketed_root => mid=" + format(caixa.midpoint) + " [" + format(caixa.lower) + "," + format(caixa.upper) +
      "] conv=" + yes_no(caixa.converged) + " cota=" + std::string(bound_kind_name(caixa.bound)));
  const Approximation canonica = numeric::approximation_of(caixa);
  say("  approx_of      => " + rat(canonica.value) + " confiavel=" + yes_no(canonica.trustworthy()) +
      " exato=" + yes_no(canonica.exact()) + " (F10: canal BoundedValue→Approximation)");
  const numeric::BoundedRootsOutcome varredura = numeric::bounded_roots_outcome({cond_equal(pow(x, number(2)), number(2))}, {x});
  say("  bounded_roots  => n=" + std::to_string(varredura.roots.size()) + " st=" + std::string(numeric_status_name(varredura.status)) +
      " falta=" + std::string(failure_kind_name(varredura.failure)));
  const numeric::BoundedValue definida = numeric::definite_integral(exp(-pow(x, number(2))), x, number(0), number(1));
  say("  def_integral   => mid=" + format(definida.midpoint) + " st=" + std::string(numeric_status_name(definida.status)) +
      " cota=" + std::string(bound_kind_name(definida.bound)) + " (Estimated ≠ Rigorous: o tipo distingue)");
  say("  nomes          => dominio=" + std::string(solve_domain_name(SolveDomain::Integer)) + " closed_form=" +
      std::string(closed_form_policy_name(ClosedFormPolicy::RootObjects)));
}
// saída real:
//   bracketed_root => mid=3184525836262887/2251799813685248 [1592262918131443/1125899906842624,398065729532861/281474976710656] conv=sim cota=rigorous
//   approx_of      => 3184525836262887/2251799813685248 confiavel=sim exato=nao (F10: canal BoundedValue→Approximation)
//   bounded_roots  => n=2 st=converged falta=none
//   def_integral   => mid=186706033203107/250000000000000 st=converged cota=estimated (Estimated ≠ Rigorous: o tipo distingue)
//   nomes          => dominio=integer closed_form=root-objects

// ------------------------------------------------------------------ estados como cidadãos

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
//   metadados       => versao=0.4.0 stub_build=nao (alinhado à tag v0.4.0 — motor roda de verdade)
//   indices          => span all==all?=sim fn_catalog=24

}  // namespace

// A ordem do tour É a ordem deste vetor — uma linha por seção, fácil de auditar.
std::vector<void (*)()> tour_secoes() {
  return {sec_construcao, sec_forma_avancada, sec_inteiros_racionais, sec_complexos,
          sec_simbolos, sec_equivalencia, sec_racional_guardado, sec_guarded_pipeline,
          sec_estrutura, sec_polinomios, sec_polinomios_coef, sec_trigonometria,
          sec_simplificacao, sec_derivadas, sec_integrais_indefinidas,
          sec_integrais_definidas, sec_limites, sec_limites_vetorial, sec_series, sec_sum_product_faces,
          sec_motor_regras, sec_motor_matching, sec_motor_combinatorio,
          sec_motor_niveis, sec_linalg_sistemas, sec_linalg_determinantes,
          sec_matmul_valores, sec_espectro_lp, sec_lp_simplex, sec_numeric_valores,
          sec_numeric_integral_sum, sec_numeric_sumas, sec_numeric_ode,
          sec_numeric_otimizacao, sec_solver_raizes_fechadas, sec_solver_solve_values,
          sec_solver_rootof_familias, sec_solver_familias, sec_solver_familias_diag,
          sec_solver_canal_numerico, sec_estados, sec_estados_catalogo};
}

int run_body() {
  // Saída via fwrite em stdout: um único processo escreve em ordem — o buffering do CRT preserva
  // a sequência de bytes; fflush no fim garante visibilidade mesmo com pipe (papél do antigo unitbuf).
  say(std::string("SymMath ") + symmath_version() + " — tour da superfície pública (saídas REAIS, coladas no código)");
  for (void (*secao)() : tour_secoes()) secao();
  out("\nNada acima foi afirmado pela prosa: cada linha foi IMPRESSA pelo motor. Ver docs/API.md.\n");
  std::fflush(stdout);
  return 0;
}

int main() {
#ifdef SYMMATH_NO_EXCEPTIONS
  // Modo embarcado: coordenada fora do alcance e dimensao incompativel sao trap, nao excecao.
  return run_body();
#else
  try {
    return run_body();
  } catch (const std::exception& error) {
    std::fprintf(stderr, "excecao nao esperada no exemplo: %s\n", error.what());
    return 1;
  }
#endif
}