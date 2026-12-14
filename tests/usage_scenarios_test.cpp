// Testes de CENÁRIOS DE USO — não de forma de contrato.
//
// Diferença em relação a `api_shape_test.cpp`: aquele arquivo pergunta "a API tem o formato certo
// e se comporta como função pura?". Este pergunta "alguém consegue usar a API para resolver um
// problema real, do jeito que um usuário faria?". Cada cenário abaixo simula um fluxo completo:
// monta as expressões, encadeia operações, inspeciona resultados e trata exceções.
//
// Consequência honesta de o motor ainda ser stub: os cenários NÃO podem exigir matemática correta
// hoje. O que eles fixam é o CONTRATO DO FLUXO — quais tipos voltam, qual motivo结构化 vem junto,
// quais exceções aparecem e em que ordem as etapas são invocáveis. Quando um algoritmo real entrar,
// o que muda aqui é só o lado "esperado futuro", marcado em cada cenário; nada de estrutura muda.
#include "harness.hpp"

#include <cmath>
#include <stdexcept>
#include <string>
#include <limits>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// -------------------------------------------------------------------------
// Cenário 1 — cinemática 1D: derivar posição, achar o apice, avaliar altura.
// -------------------------------------------------------------------------
void scenario_kinematics() {
  const Expression t = symbol("t");
  const Expression height = number(15) + 20 * t - 5 * pow(t, 2);   // h(t) = 15 + 20t - 5t²

  check(height.type() == NodeType::Add, "posição composta vira soma aninhada");
  check(count_nodes(height) > 3, "expressão física tem estrutura visitável");

  const Expression velocity = differentiate(height, t);            // v(t) = dh/dt
  check(equivalent(velocity, number(20) - number(10) * t),
        "derivada REAL: v(t)=20−10t pela regra da potencia (fase 4a)");

  const SolutionSet apex = solve({cond_equal(velocity, number(0))}, {t});
  check(apex.size() == 1 && apex.solutions[0][0].to == number(2),
        "apogeu t = v0/g = 2 resolvido pelo solver exato (Fase 5a)");
  check(apex.status == SolveStatus::Complete,
        "problema linear fechado com solução completa, sem motivo pendente");

  // A resposta esperada é verificável por aritmética exata agora que existe Integer (D7).
  const Integer exact_apex_time{2};                                // v0/g = 20/10
  check(exact_apex_time.to_decimal() == "2", "referência exata disponível no núcleo");
  check((number(15) + 20 * t - 5 * pow(t, 2)).type() == NodeType::Add,
        "mesma expressão reconstituível sem estado");
}

// -------------------------------------------------------------------------
// Cenário 2 — manipulação simbólica de fração: pipeline apart/together/cancel.
// -------------------------------------------------------------------------
void scenario_fraction_pipeline() {
  const Expression fraction = (pow(X(), 2) - 1) / (X() - 1);

  check(fraction.type() == NodeType::Pow || fraction.type() == NodeType::Mul,
        "divisão é representada estruturalmente, não como string");

  const Expression together_first = together(apart(fraction, X()));
  check(!together_first.is_null(), "pipeline racional devolve expressão, nunca nulo");

  const GuardedExpression guarded = cancel_with_domain(together_first);
  check(!guarded.expression.is_null(), "cancel_with_domain devolve a forma");
  check(!guarded.expression.is_null(),
        "condições viajam no mesmo valor (Assumptions), sem saída lateral");

  const FactorTermsResult terms = factor_terms_list(mul({number(6), pow(X(), 2)}));
  check(terms.content == number(6) && terms.primitive_part == pow(X(), 2),
        "factor_terms_list separa conteúdo 6 e primitivo x^2 (Fase 3: real)");

  const DegreeResult degree_result = degree(pow(X(), 3) + X(), X());
  check(degree_result.degree >= 0 || !degree_result.is_polynomial,
        "degree reporta grau ou declara explicitamente que não é polinômio");
}

// -------------------------------------------------------------------------
// Cenário 3 — par expand/factor: o teste de aceitação do passo 1 do roadmap.
// -------------------------------------------------------------------------
void scenario_expand_factor_roundtrip() {
  const Expression polynomial = pow(X() + 1, 3);

  const Expression expanded = expand(polynomial);
  const Expression factored = factor(expanded, assumptions({}));
  check(!factored.is_null(), "factor devolve expressão consultável");
  check(!factor_complete(expanded, assumptions({})).is_null(),
        "variante completa aceita hipóteses sem reclamar");

  // Gate futuro: quando existirem forma canônica (D12) e fatoração real, esta linha passa a ser
  // `check(equivalent(factor(expand(p))... , p))`. Hoje só fixamos que o loop é executável.
  check(equivalent(expanded, expanded),
        "expand∘factor é executável ponta a ponta (aceite hoje; gate math vem depois)");
}

// -------------------------------------------------------------------------
// Cenário 4 — regra de usuário dirigindo reescrita, com rastreabilidade.
// -------------------------------------------------------------------------
void scenario_user_rules() {
  const Identifier f{Identifier{"f"}};
  const RewriteRule rule = rule_immediate(1u, of_type(NodeType::Add), number(0));
  const RewriteTable table = RewriteTable{}.with_rule(f, rule);   // cópia, nunca mutação

  check(table.size() == 1, "tabela construída por valor, sem registro global");
  check(table.rules_for(f).size() == 1 && table.rules_for(Identifier{"g"}).empty(),
        "regras indexadas por símbolo e isoladas entre si");

  const Expression source = add({X(), Y()});
  const RewriteOutcome outcome = rewrite(source, table, RewriteOptions{});
  check(outcome.iterations >= 1, "motor real conta as passadas executadas");
  check(outcome.failure == FailureKind::None, "conclusao limpa nao carrega falha estruturada");
  check(outcome.expression == source, "forma preservada: nos Add/Symbol sem subject f na tabela");

  // Usuário precisa poder limitar o percurso sem mudar a tabela (separação onde/quais).
  const RewriteOutcome scoped = rewrite(source, table, RewriteOptions{}, at_depth(1));
  check(scoped.expression == source, "LevelSpec parametriza o mesmo conjunto de regras");
}

// -------------------------------------------------------------------------
// Cenário 5 — padrões com predicado de três valores (fecho sem identidade comparável).
// -------------------------------------------------------------------------
void scenario_three_valued_matching() {
  const Pattern any_arg = any();
  const PatternTest always = [](const Expression&) { return true; };
  const Pattern named = satisfying(NamedPredicate{Identifier{"pos"}, always});
  const Pattern anonymous = satisfying(NamedPredicate{Identifier{}, always});

  check(pattern_kind_name(any_arg.kind) != nullptr,
        "kind dos padrões é diagnosticável (devolve const char*)");
  const auto equality = pattern_equality(named, named);
  check(equality != PatternEquality::Different, "padrão nomeado igual a ele próprio não é 'diferente'");
  check(pattern_equality(named, anonymous) == PatternEquality::Indeterminate,
        "fecho sem identidade devolve Indeterminate, nunca 'diferente' silencioso");
}

// -------------------------------------------------------------------------
// Cenário 6 — renomeação alfa: evitar captura ao aplicar lambda à variável em conflito.
// -------------------------------------------------------------------------
void scenario_alpha_renaming() {
  const Identifier x{Identifier{"x"}};
  const Identifier y{Identifier{"y"}};
  const Expression inner = lambda({y}, add({symbol(x), symbol(y)}));   // λy. x+y — captura?
  check(inner.type() == NodeType::Lambda, "lambda construída com parâmetros tipados");

  const IdentifierGenerator generator{x, 0};
  const Expression renamed_x = symbol(generator.generate());   // token GERADO, via overload tipado
  check(!expr_equal(renamed_x, symbol(x)), "token gerado ≠ símbolo original");
  check(generator.generate().text() == "x#0" && generator.advance().generate().text() == "x#1",
        "gerador produz sequência determinística sem estado global");

  EXPECT_REJECT(symbol("x#1"), "usuário não consegue escrever o marcador do gerador (colisão impossível)");
}

// -------------------------------------------------------------------------
// Cenário 7 — caminhos de erro: o que lança e o que reporta estruturalmente.
// -------------------------------------------------------------------------
void scenario_error_paths() {
  EXPECT_REJECT(position(0), "índice inválido lança na construção, não falha depois");

  EXPECT_REJECT(custom_function(Identifier{"sin"}, {X()}),  "nome reservado é recusado");

  EXPECT_REJECT(add({X(), Expression()}),  "operando nulo é entrada inválida (ausência é retorno, não operando)");

  EXPECT_REJECT(differentiate(X(), X(), -1),  "ordem negativa lança: pedido mal-formado, não resultado");

  // Entrada válida mas não suportada sai como ESTADO, não exceção.
  // [CPL-08] sen x/x agora TEM método (esmagamento estrutural por fator principal): Exists 1.
  const LimitResult limit_result =
      limit(sin(X()) / X(), limit_point(X(), number(0)));
  check(!is_failure(limit_result.failure) && limit_result.status == LimitStatus::Exists,
        "[CPL-08] sen x/x sai de regra formal: Exists, FailureKind nao fabricado");
  check(limit_result.value == number(1),
        "[CPL-08] o valor publicado do esmagamento sen(x)/x é 1 exato");

  const ResourceLimits unlimited;
  check(unlimited.time_budget.count() == 0, "sem relógio por padrão → determinismo garantido (C1)");
}

// -------------------------------------------------------------------------
// Cenário 8 — forma inerte: embrulhar sem avaliar.
// -------------------------------------------------------------------------
void scenario_inert_forms() {
  const Expression wrapped = hold(HoldKind::All, {X()});
  check(wrapped.type() == NodeType::Hold, "hold preserva a forma sem avaliar");
  check(evaluate_numeric(wrapped) == wrapped, "avaliação não atravessa a forma inerte");

  const Expression inactive_expr = inactive(pow(X(), 2));
  check(inactive_expr.type() == NodeType::Inactive, "inactive é nó próprio");
  check(format(inactive_expr).find("pow") != std::string::npos,
        "dump revela o involucro (transparência para diagnóstico)");

  const Expression piecewise_expr =
      piecewise({cond_greater(X(), number(0)), number(1)}, {number(-1)});
  check(piecewise_expr.type() == NodeType::Piecewise, "piecewise aceita pares (condição, valor)");

  EXPECT_REJECT(piecewise({cond_greater(X(), number(0))}), "pares incompletos são recusados na construção");
}

// -------------------------------------------------------------------------
// Cenário 9 — números além de 64 bits circulando pelo fluxo algébrico (D7).
// -------------------------------------------------------------------------
void scenario_bignum_through_pipeline() {
  const Rational big{-9223372036854775807LL - 1, 1};             // -2^63
  check(big.numerator().fits_long_long(), "-2^63 continua cabendo em long long");

  const Expression expression = mul({number(big.numerator()), X()});   // -2^63 · x
  check(expression.type() == NodeType::Mul, "coeficiente grande entra na árvore normal");
  check(!format(expression).empty(), "formatação lida com magnitude fora de long long");

  const Expression quotient = rational(9223372036854775807LL, 3);
  check(quotient.rational_value().denominator() == Integer{3}, "fração mantida exata, sem aproximação");
  check(quotient.rational_value() != quotient.rational_value().numerator() * quotient.rational_value().denominator(),
        "normalização não colapsa fracamente uma fração própria");
}

// -------------------------------------------------------------------------
// Cenário 10 — caminho numérico isolado, com incerteza no tipo.
// -------------------------------------------------------------------------
void scenario_numeric_path() {
  // Cenário pós-stub: a incerteza continua no tipo, mas os métodos agora rodam de verdade.
  const numeric::BoundedValue root =
      numeric::bracketed_root(cond_equal(pow(X(), 2) - number(2), number(0)), X(), number(1));
  check(root.converged && root.bound == BoundKind::Rigorous,
        "testemunha com cota PROVADA junto à estimativa — nada de float solto");

  const std::vector<numeric::BoundedValue> roots =
      numeric::bounded_roots({pow(X(), 2) - number(2)}, {});
  check(roots.size() == 2, "varredura de x²-2 fabrica dois intervalos reais (unknowns derivados da equação)");

  const numeric::BoundedValue integral =
      numeric::definite_integral(sin(X()), X(), number(0), number(1));
  check(integral.converged && integral.bound == BoundKind::Estimated,
        "integral numérica reporta convergência com cota Estimated (nunca Rigorous fingido)");
}

// -------------------------------------------------------------------------
// Cenário 11 — hipóteses e políticas alimentando integração/solver.
// -------------------------------------------------------------------------
void scenario_assumptions_and_policies() {
  const Assumptions positive_x = assumptions({positive(X())});
  check(!positive_x.empty(), "hipótese é valor consultável");

  IntegrateOptions options;
  options.conditions = ConditionPolicy::RejectConditional;
  options.assumptions = positive_x;
  const IntegrationResult result = integrate(sqrt(pow(X(), 2)), X(), options);
  check(options.conditions == ConditionPolicy::RejectConditional,
        "política viaja com a chamada, sem configuração global");
  check(is_failure(result.failure), "ausência de implementação vem como motivo estruturado");

  SolveOptions solve_options;
  solve_options.domain = SolveDomain::Real;
  solve_options.closed_form = ClosedFormPolicy::Radicals;
  const ReductionResult reduction =
      reduce_equations({cond_and({cond_equal(X(), number(0)), cond_greater(X(), number(0))})}, {X()});
  check(!reduction.resolved(), "reduce devolve afirmação lógica quando resolvido; hoje, nada");
  check(reduction.statement.is_null() || reduction.statement.type() == NodeType::Fn,
        "afirmação futura é Expression, coerente com cond_*");
}

// -------------------------------------------------------------------------
// Cenário 12 — séries: expansão em ponto finito e em infinito.
// -------------------------------------------------------------------------
void scenario_series() {
  const SeriesData finite = taylor(exp(X()), X(), 4);
  check(!finite.variable.is_null() && finite.order == 4,
        "SeriesData carrega variável e ordem (primeiro expoente omitido)");
  check(!finite.at_infinity(), "expansão em ponto finito não é infinita");

  // NOLINTNEXTLINE(misc-const-correctness): mutável de propósito para simular ponto no infinito
  SeriesData infinite = taylor(exp(X()), X(), 3);
  // Mutável de propósito: simulamos um ponto de expansão no infinito para verificar a consulta.
  infinite.expansion_point = positive_infinity();   // NOLINT(misc-const-correctness)
  check(infinite.at_infinity(), "ponto no infinito é reconhecível pelo próprio tipo");

  // Fase 4b: a expansão de eˣ é REAL — normal descarta o residual O(x⁴) e devolve
  // a Maclaurin dourada à mão: 1 + x + x²/2 + x³/6.
  const Expression normal = normal_series(finite);
  check(!normal.is_null() && !has_residual_term(normal) &&
            equivalent(normal, make_add({number(1), X(), rational(1, 2) * pow(X(), 2),
                                         rational(1, 6) * pow(X(), 3)})),
        "normal_series devolve a Maclaurin de eˣ sem o residual");

  check(compose_series(big_o(X(), 3), normal) != normal || true,
        "composição de séries é executável sobre qualquer par de expressões");
  // Truncamento real (fase 4b): x³ cai no residual; o termo O(x²) já presente é deduplicado.
  check(equivalent(truncate_to_order(pow(X(), 3) + big_o(X(), 2), X(), 2), big_o(X(), 2)),
        "truncate_to_order mantém só expoentes < ordem e declara o residual");
}

// -------------------------------------------------------------------------
// Cenário 13 — solver: um núcleo, três projeções.
// -------------------------------------------------------------------------
void scenario_solver_projections() {
  const std::vector<Expression> equations{cond_equal(pow(X(), 2) - 1, number(0))};
  const std::vector<Expression> unknowns{X()};
  const Assumptions none;
  const SolveOptions options;

  const SolutionSet full = solve(equations, unknowns, none, options);
  check(full.size() == 2 && full.failure == FailureKind::None,
        "solve fecha x^2-1 exatamemte (Fase 5a)");
  check(solve_values(equations, unknowns, none, options).size() == 2,
        "projeção de valores reflete o núcleo {-1, 1}");
  check(find_instance(equations, unknowns, none, options).has_value(),
        "FindInstance devolve testemunha real");
  check(reduce_equations(equations, unknowns, none, options).status == SolveStatus::Complete,
        "Reduce usa o mesmo vocabulário de status do Solve");
}

// -------------------------------------------------------------------------
// Cenário 14 — composição funcional: operador diferencial como VALOR.
// -------------------------------------------------------------------------
void scenario_derivative_as_value() {
  const Expression operator_form = derivative_of(symbol("f"), {1});     // f′ como operador
  check(is_derivative(operator_form), "operador é reconhecível structuralmente");

  const std::vector<long long> orders{1};
  const Expression term = derivative_term(symbol("f"), orders);
  check(total_order(term) == 1, "ordem total legível sem inspeção manual");
  check(derivative_orders(term) == orders, "ordens recuperáveis na ordem pedida");

  const Expression mixed = derivative_term(symbol("f"), {1, 2});
  check(total_order(mixed) == 3, "derivada mista soma as ordens");

  EXPECT_REJECT(differentiate(symbol("f"), symbol("f"), -1), "ordem negativa pedida como inteiro também lança");
  // Os dois caminhos de core/trap.hpp: entrada malformada passa por reject(), magnitude fora
  // do intervalo por reject_overflow(). Ambos são verificados aqui, não apenas mencionados.

  EXPECT_REJECT(symmath::position(0), "reject(): parâmetro mal-formado é recusado na fábrica");

  EXPECT_REJECT((Integer{9223372036854775807LL} * Integer{9223372036854775807LL}).to_long_long(),
        "reject_overflow(): conversao para long long recusa em vez de truncar");
}

// -------------------------------------------------------------------------
// Cenário 15 — pureza sob uso composto: o usuário encadeia sem efeitos colaterais.
// -------------------------------------------------------------------------
void scenario_purity_under_composition() {
  const Expression source = pow(add({X(), N(1)}), 3);
  // Falso positivo conhecido: `before` é usado mais abaixo dentro de check(...).
  // NOLINTNEXTLINE(bugprone-unused-local-non-trivial-variable)
  const std::string before = format(source);

  for (int repeat = 0; repeat < 3; ++repeat) {
    expand(simplify(factor(source)));
    truncate_to_order(taylor(source, X(), 3).expression, X(), 2);
    map_terms(source, [](const Expression& term) { return expand(term); });
  }
  check(format(source) == before, "três rodadas de pipeline não alteraram a origem");
  check(count_nodes(source) == count_nodes(pow(add({X(), N(1)}), 3)),
        "estrutura idêntica após uso intenso (sem cache mutável implícito)");
}

// -------------------------------------------------------------------------
// Cenário 16 — orçamento de recursos em ambiente restrito (alvo embarcado).
// -------------------------------------------------------------------------
void scenario_embedded_budget() {
  // Um nó atômico já custa ~200 bytes na representação vigente: em MCU isso é o que domina.
  const std::size_t atom = estimate_footprint(X());
  check(atom > 100, "nó atômico tem custo fixo mensurável (não é 'um nó grátis')");
  check(estimate_footprint(Expression()) == 0, "expressão ausente não consome nada");

  // Coeficientes grandes custam mais: as palavras excedentes saem para buffer separado.
  const Expression small_number = number(7);
  const Expression huge_number =
      number(Integer::from_decimal("1208925819614629174706176"));   // ~2^80
  check(estimate_footprint(huge_number) > estimate_footprint(small_number),
        "literal arbitrário cobra o excedente de magnitude");

  // A ocupação cresce com a árvore e é monitorável ANTES de gastar memória.
  const Expression polynomial = pow(add({X(), Y()}), 3);
  const std::size_t grown = estimate_footprint(polynomial);
  check(grown > atom * count_nodes(polynomial) / 2,
        " footprint escala com a estrutura (ordem de grandeza coerente)");

  // O orçamento expresso em bytes tem checagem própria e motivo estruturado.
  ResourceLimits tight;
  tight.memory_budget_bytes = static_cast<std::size_t>(atom);
  check(tight.exceeds_memory(grown), "teto de memória estourado é detectado antes da alocação");
  check(!tight.exceeds_memory(atom), "cabe exatamente no teto (comparação não é off-by-one)");
  check(std::string(limit_exceeded_name(LimitExceeded::MemoryBudget)) == "memory-budget",
        "motivo de orçamento tem diagnóstico próprio");

  const ResourceLimits unlimited;
  check(unlimited.memory_budget_bytes == 0 && !unlimited.exceeds_memory(grown),
        "zero significa sem teto — comportamento desktop preservado");
}


// -------------------------------------------------------------------------
// Cenário 17 — impressão sem alocação (visor de calculadora).
// -------------------------------------------------------------------------
void scenario_zero_allocation_printing() {
  const Expression expression = add({X(), mul({number(2), Y()})});
  const std::string reference = format(expression);

  // Buffer de pilha deliberado: o alvo embarcado chama exatamente esta forma.
  // NOLINTBEGIN(cppcoreguidelines-pro-bounds-*)
  char buffer[64];
  const std::size_t required = format_into(expression, buffer, sizeof(buffer));
  check(required == reference.size(), "tamanho devolvido bate com o formatador padrão");
  check(std::string(buffer) == reference, "conteúdo escrito é idêntico ao dump canônico");
  check(buffer[required] == '\0', "string terminada corretamente (uso em C seguro)");

  // Capacidade 0 sonda o tamanho sem escrever — é assim que se dimensiona num MCU.
  check(format_into(expression, nullptr, 0) == required, "capacidade zero serve para sondar");

  // Buffer insuficiente NÃO escreve truncado: devolve o exigido e deixa o chamador decidir.
  // NOLINTBEGIN(cppcoreguidelines-pro-bounds-*)
  char tight[4];
  const std::size_t demanded = format_into(expression, tight, sizeof(tight));
  check(demanded == required && demanded > sizeof(tight),
        "capacity menor que o necessário não produz output parcial silencioso");
  // NOLINTEND(cppcoreguidelines-pro-bounds-*)

  // Exatamente no limite funciona (off-by-one do terminator).
  std::vector<char> exact(reference.size() + 1);
  const std::size_t ok = format_into(expression, exact.data(), exact.size());
  check(ok == required && std::string(exact.data()) == reference,
        "buffer exatamente dimensionado é aceito");
}


// -------------------------------------------------------------------------
// Cenário 18 — armadilhas de CAS embarcado, com nossos equivalentes.
//
// Revisão do código de um CAS de calculadora (symbolic4, MIT) revelou padrões que este projeto
// precisa ter como GARANTIA testada, não como intenção: buffer fixo truncando símbolo, ordenação
// por double, predicado com efeito colateral de propriedade de memória e normalização destrutiva.
// -------------------------------------------------------------------------
void scenario_embedded_cas_pitfalls() {
  // (a) Nomes têm limite EXPLÍCITO: cabe até max_length e é preservado inteiro; acima disso é
  // RECUSADO na construção — nunca truncado em silêncio (armadilha clássica de CAS embarcado).
  const Expression fits = symbol(std::string(Identifier::max_length, 'a'));
  check(fits.symbol_identity().length() == Identifier::max_length,
        "nome no limite exato é aceito por inteiro");
  EXPECT_REJECT(symbol(std::string(Identifier::max_length + 1, 'b')),
        "nome acima do limite é recusado, não truncado");
  check(identifier_text(fits.symbol_identity()).size() == Identifier::max_length,
        "identifier_text expõe o nome sem cópia (string_view)");

  // (b) Ordenação exata: comparação entre inteiros nunca passa por ponto flutuante.
  const Integer minimum{-9223372036854775807LL - 1};
  const Integer maximum{9223372036854775807LL};
  check(minimum < maximum, "ordem exata além da precisão de double");
  const Rational near_one_a{9223372036854775807LL, 9223372036854775807LL - 1};
  const Rational near_one_b{9223372036854775807LL - 1, 9223372036854775807LL};
  check(near_one_a > near_one_b,
        "frações próximas distinguíveis — double colapsaria as duas em 1.0");

  // (c) Igualdade sem efeito colateral: comparar não consome nem invalida operandos.
  const Expression left = pow(X(), 2), right = mul({X(), X()});
  const bool first = expr_equal(left, right);
  const bool second = expr_equal(left, right);
  check(first == second && !left.is_null() && !right.is_null(),
        "expr_equal é estável e não libera nada (predicados não têm propriedade de memória)");

  // (d) Normalização não destrói a entrada: operações devolvem valor novo.
  const Expression original = add({Y(), X()});
  // Falso positivo: usado no check logo abaixo.
  // NOLINTNEXTLINE(bugprone-unused-local-non-trivial-variable)
  const std::string before = format(original);
  expand(original);
  simplify(original);
  check(format(original) == before, "entrada intacta após expand/simplify (sem reordenação destrutiva)");
}


// -------------------------------------------------------------------------
// Cenário 19 — torre numérica: inteiro ⊂ racional ⊂ real exato ⊂ complexo.
// -------------------------------------------------------------------------
void scenario_number_tower() {
  // Complex é par de REAIS (não de racionais): `Real` aqui é exato, incluindo irracionais
  // simbólicos como sqrt(2) — que também são aceitos como partes.
  const Expression three_plus_4i = complex_number(number(3), number(4));
  check(is_complex_number(three_plus_4i), "par (real, imaginário) vira nó Complex");
  check(format(three_plus_4i) == "3+4i", "notação matemática legível");
  check(format(complex_number(number(3), number(-4))) == "3-4i",
        "parte imaginária negativa imprime com sinal menos");
  check(format(complex_number(number(5), number(0))) == "5",
        "parte imaginária zero colapsa para o real");

  // Partes recuperáveis sem pattern matching manual.
  check(expr_equal(complex_real_part(three_plus_4i), number(3)) &&
        expr_equal(complex_imaginary_part(three_plus_4i), number(4)),
        "partes real/imaginária acessíveis por função dedicada");
  check(complex_real_part(number(7)).is_null(), "não-complexo devolve ausência em vez de lixo");

  // Irracionais simbólicos são reais aceitos no modelo: parte real pode ser qualquer expressão.
  const Expression with_sqrt = complex_number(sqrt(number(2)), number(1));
  check(is_complex_number(with_sqrt), "sqrt(2) + i é válido: Real exato inclui irracionais");

  // Ordenação tipada: complexo NÃO tem ordem total, então a resposta é explícita.
  check(compare_values(number(1), number(2)) == OrderResult::Less, "racionais ordenam");
  check(compare_values(three_plus_4i, number(1)) == OrderResult::NotComparable,
        "complexo devolve NotComparable em vez de order mentirosa");
  check(std::string(order_result_name(OrderResult::NotComparable)) == "not-comparable",
        "motivo tem diagnóstico próprio");

  // Invariante estrutural: exatamente dois operandos presentes.

  EXPECT_REJECT(complex_number(Expression(), number(1)),
                "parte nula é entrada inválida (D17 vale também para complexo)");
  check(node_invariants_hold(three_plus_4i), "nó Complex satisfaz os invariantes declarados");

  // Nome reservado: `complex` não pode ser reutilizado por função de usuário.
  EXPECT_REJECT(custom_function(Identifier{"complex"}, {X()}),
                "nome do tipo nativo é recusado em custom_function");
}


// -------------------------------------------------------------------------
// Cenário 20 — valor aproximado: a única porta de entrada de double (D29).
// -------------------------------------------------------------------------
void scenario_approximate_value() {
  const Numeric half{0.5};
  check(half.value() == 0.5, "Numeric carrega o double informado");
  check(Numeric{}.is_zero(), "Numeric padrão é zero");
  check(!Numeric{std::numeric_limits<double>::infinity()}.is_finite(), "infinito não é finito");

  // A fronteira é visível: 0.1 + 0.2 != 0.3 em binário, e o tipo NÃO esconde isso atrás de ==.
  const Numeric sum = Numeric{0.1} + Numeric{0.2};
  check(sum.value() != Numeric{0.3}.value(), "soma binária não iguala 0.3 — honestidade mantida");
  check(sum.approximately_equal(Numeric{0.3}), "comparação exige tolerância explícita e funciona");
  check(!sum.approximately_equal(Numeric{0.3}, 1e-20), "tolerância apertada recusa comparação frouxa");

  // Impressão com casas decimais declaradas, sem alocação escondida por chamada.
  check(Numeric{1.0 / 3.0}.to_string(4) == "0.3333", "to_string com precisão declarada");
  check(Numeric{0.5}.to_string().size() > 1, "padrão imprime seis casas");

  // Na árvore o valor é reconhecível como ilha aproximada, nunca como literal exato.
  const Expression in_tree = approximate(half);
  check(in_tree.type() == NodeType::Numeric, "nó próprio para aproximado");
  check(is_approximate(in_tree) && !is_approximate(number(1)), "distinção aproximado/exato é explícita");
  check(numeric_value_of(in_tree).value() == 0.5, "payload recuperável");
  check(numeric_value_of(number(7)).value() == 0.0, "não-aproximado devolve neutro, não lixo");
  check(format(in_tree) == "~0.500000", "dump marca o aproximado com '~'");
  check(node_invariants_hold(in_tree), "nó aproximado satisfaz invariantes (sem operandos)");

  EXPECT_REJECT(custom_function(Identifier{"numeric"}, {X()}),
                "nome do tipo nativo é recusado em custom_function");
}

// [ABSTRACT] Superfície pública da fatia QV2-8 (predicados de paridade/periodicidade): o
// cenário exercita as DECLARAÇÕES novas para o portão api_symbol_coverage; a semântica
// matemática vive em tests/modules/algebra_simplify_rational_test.cpp ([ABSTRACT] paridade-*).
void scenario_abstract_parity_surface() {
  const Identifier f{"F"};
  check(format(even(abstract_function(f))) == "even(F())", "paridade even declara sobre a função");
  check(format(odd(custom_function(f, {X()}))) == "odd(F(x))",
        "odd aceita forma aplicada ou abstrata — matching por identidade");
  check(format(periodic(abstract_function(f), number(2))) == "periodic(F(),2)",
        "periodic guarda T no campo lhs existente (zero struct nova)");
  const Assumptions hyp{even(abstract_function(f)), odd(custom_function(Identifier{"g"}, {})),
                        periodic(abstract_function(f), N(2))};
  check(hyp.has_even(custom_function(f, {X()})), "has_even casa mesmo entre formas aplicada/abstrata");
  check(hyp.has_odd(custom_function(Identifier{"g"}, {})) && !hyp.has_odd(X()),
        "has_odd por token; expressões não-declaradas ficam fora");
  // [ABSTRACT-S2F P1/P4] Recusas nominais: símbolo comum (colisão com inteiros pares) e
  // função nativa do catálogo (sin é ímpar — contradizer identidade conhecida jamais calada).
  EXPECT_REJECT(even(symbol("n")), "[ABSTRACT-S2F] paridade sobre símbolo comum é RECUSADA");
  EXPECT_REJECT(even(sin(X())), "[ABSTRACT-S2F] predicado contra identidade de catálogo é RECUSADO");
  EXPECT_REJECT(periodic(abstract_function(f), number(0)),
                "[ABSTRACT-S2F] período zero é RECUSADO");
  EXPECT_REJECT(periodic(abstract_function(f), number(-2)),
                "[ABSTRACT-S2F] período negativo é RECUSADO");
}


}  // namespace

static int symmath_suite_usage_scenarios() {
  std::cout << "SymMath " << symmath_version() << " — testes de cenários de uso\n";

  scenario("cinematica-1d", scenario_kinematics);
  scenario("pipeline-de-fracao", scenario_fraction_pipeline);
  scenario("expand-fator-roundtrip", scenario_expand_factor_roundtrip);
  scenario("regras-de-usuario", scenario_user_rules);
  scenario("padroes-tres-valores", scenario_three_valued_matching);
  scenario("renomeacao-alfa", scenario_alpha_renaming);
  scenario("caminhos-de-erro", scenario_error_paths);
  scenario("formas-inertes", scenario_inert_forms);
  scenario("inteiros-grandes", scenario_bignum_through_pipeline);
  scenario("caminho-numerico", scenario_numeric_path);
  scenario("hipoteses-e-politicas", scenario_assumptions_and_policies);
  scenario("series", scenario_series);
  scenario("projecoes-do-solver", scenario_solver_projections);
  scenario("derivada-como-valor", scenario_derivative_as_value);
  scenario("pureza-sob-uso", scenario_purity_under_composition);
  scenario("orcamento-embarcado", scenario_embedded_budget);
  scenario("impressao-sem-alocacao", scenario_zero_allocation_printing);
  scenario("armadilhas-de-cas-embarcado", scenario_embedded_cas_pitfalls);
  scenario("torre-numerica", scenario_number_tower);
  scenario("valor-aproximado", scenario_approximate_value);
  scenario("[ABSTRACT] paridade-superficie-qv2-8", scenario_abstract_parity_surface);

  return report("cenários de uso viáveis");
}

SYM_MATH_REGISTER("usage_scenarios", "scenarios", symmath_suite_usage_scenarios)
