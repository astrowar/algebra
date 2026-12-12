// Testes de VIABILIDADE DA API — estagio dummy.
//
// Nao verificam matematica (ela ainda nao existe). Verificam: nomes e aridades,
// encadeamento via operadores, representacao das hipoteses, dump estrutural,
// contrato dos stubs (identidade / vazio) e — o ponto central deste estagio — o
// contrato FUNCIONAL: nenhuma operacao altera seu argumento nem depende de estado
// global, e chamada repetida produz o mesmo resultado.
#include "harness.hpp"

#include <symmath/symmath.hpp>

#include <iostream>
#include <chrono>
#include <optional>
#include <unordered_set>
#include <utility>
#include <vector>
#include <stdexcept>
#include <string>

using namespace symmath;

using namespace symmath::testing;   // check/check_dump/group/X()/Y()/N()


void test_symbol_identity() {
  group("simbolos");
  check(is_symbol(X()), "symbol(\"x\") cria no Symbol");
  check(!is_literal(X()), "simbolo nao e numero");
  check(expr_equal(symbol("x"), symbol("x")), "igualdade por nome");
  check(!expr_equal(symbol("xy"), mul({symbol("x"), symbol("y")})),
        "\"xy\" e x*y permanecem distintos");
  check(expr_equal(symbol("x"), symbol("x")), "symbol() determinístico (sem estado global)");
}

// ---------------------------------------------------------------------------
// D7 — inteiro arbitrário (opção B): validado contra oráculo independente
// ---------------------------------------------------------------------------

// Oráculo usa extensão de 128 bits do compilador: silenciamos só o -Wpedantic neste bloco,
// como já faz src/core/literal.cpp.
#if defined(__SIZEOF_INT128__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif

void test_arbitrary_precision_integer() {
  group("inteiros-arbitrarios");

  const Integer big_product = Integer{9223372036854775807LL} * Integer{9223372036854775807LL};
  check(!big_product.fits_long_long(), "produto de dois LLONG_MAX excede long long (D7 resolvido)");
  check(big_product.to_decimal().size() > 19, "magnitude grande é impressa por inteiro");
  const __int128 expected = static_cast<__int128>(9223372036854775807LL) * 9223372036854775807LL;
  bool matches_oracle = true;
  {
    std::string digits;
    __int128 rest = expected;
    while (rest != 0) {
      digits.insert(digits.begin(), static_cast<char>('0' + static_cast<int>(rest % 10)));
      rest /= 10;
    }
    matches_oracle = digits == big_product.to_decimal();
  }
  check(matches_oracle, "produto bate com __int128 dígito a dígito");

  // Identidade da divisão: a == q*b + r, com |r| < |b| e r do sinal do dividendo.
  const Integer dividend = Integer::from_decimal("123456789012345678901234567890");
  const Integer divisor{7919};
  const IntegerDivision division = dividend.divmod(divisor);
  check(division.quotient * divisor + division.remainder == dividend,
        "identidade a = q*b + r vale para números de 128 bits");
  check((division.remainder.abs()) < divisor, "resto é estritamente menor que o divisor");

  const Integer negative_dividend{-dividend};
  check(negative_dividend.divmod(divisor).remainder.is_negative(),
        "resto acompanha o sinal do DIVIDENDO, não do quociente");

  // Operações puras: operandos intactos após o uso.
  const Integer before_a{40}, before_b{21};
  const Integer sum = before_a + before_b;
  check(before_a == Integer{40} && before_b == Integer{21}, "adicao nao altera os operandos");
  check(sum == Integer{61}, "soma correta");

  // MDC clássico + casos extremos.
  check(gcd(Integer{40}, Integer{21}) == Integer{1}, "gcd de coprimos e 1");
  check(gcd(Integer{1764}, Integer{462}) == Integer{42}, "gcd Euclidiano clássico");
  check(gcd(Integer{0}, Integer{0}).is_zero(), "gcd(0,0) = 0 (convenção documentada)");
  check(gcd(Integer{-462}, Integer{1764}) == Integer{42}, "gcd devolve valor absoluto");

  // LLONG_MIN como magnitude continua sendo caso válido — o teto antigo desapareceu.
  const Integer min_value{-9223372036854775807LL - 1};
  check(min_value.to_long_long() == (-9223372036854775807LL - 1), "LLONG_MIN round-trips");
  // +2^63 NÃO cabe em long long; a saída correta é decimal, não conversion.
  check(!(-min_value).fits_long_long(), "+2^63 excede long long — teto real do tipo assinado");
  check((-min_value).to_decimal() == "9223372036854775808",
        "magnitude além de long long sai por impressão decimal");
  bool rejected = false;
  try { (-min_value).to_long_long(); } catch (const std::overflow_error&) { rejected = true; }
  check(rejected, "converter +2^63 para long long lança em vez de truncar");

  // Borda de parsing: texto só entra aqui; entrada inválida lança.
  check(Integer::from_decimal("-1000") == Integer{-1000}, "parsing decimal com sinal");
  for (const char* bad : {"", "-", "12a", "+"}) {
    bool thrown = false;
    try { Integer::from_decimal(bad); } catch (const std::domain_error&) { thrown = true; }
    check(thrown, std::string("from_decimal(\"") + bad + "\") é recusado");
  }
  bool divide_by_zero = false;
  try { Integer{1}.divmod(Integer{0}); } catch (const std::domain_error&) { divide_by_zero = true; }
  check(divide_by_zero, "divisão por zero lança em vez de devolver lixo");

  // Potenciação por quadrados binários.
  check(Integer{2}.pow(64) == Integer::from_decimal("18446744073709551616"), "2^64 exato");
  check(Integer{3}.pow(0) == Integer{1}, "expoente zero devolve 1");

  // Imutabilidade sob reutilização: mesma base, resultados independentes.
  const Integer base{5};
  const Integer p1 = base.pow(3), p2 = base.pow(4);
  check(p1 == Integer{125} && p2 == Integer{625} && base == Integer{5},
        "potencias derivadas nao contaminam a base");

  // Hash: valores iguais colidem? (mesma entrada => mesmo hash; diferentes != obrigatoriamente).
  const std::unordered_set<Integer> seen{Integer{7}, Integer{7}, Integer::from_decimal(
      "340282366920938463463374607431768211456")};
  check(seen.size() == 2, "hash de Integer é consistente para valores iguais");
  check(hash_integer(Integer{-5}) == hash_integer(Integer{-5}), "hash é determinístico");
}

void test_rationals_as_literals() {
  group("numeros");
  check_dump(N(3), "3", "inteiro como literal");
  check_dump(rational(1, 2), "1/2", "fracao literal preservada");
  check(is_literal(N(0)), "zero e numero");
}

void test_builders() {
  group("construcao");
  check_dump(pow(X(), 3), "pow(x,3)", "pow(x, 3)");
  check_dump(X() + 1, "add(x,1)", "soma");
  check_dump(X() - 1, "add(x,mul(-1,1))", "subtracao");
  check_dump(X() * Y(), "mul(x,y)", "produto");
  check_dump(1 / X(), "mul(1,pow(x,-1))", "divisao");
  check_dump(pow(X() + 1, 3), "pow(add(x,1),3)", "potencia de soma");
  check(count_nodes(pow(X() + 1, 3)) == 5, "contagem de nos da AST (pow, add, x, 1, 3)");
  check(make_add({X(), Y()}) == add({X(), Y()}), "make_add == add");
  check(make_mul({X(), Y()}) == mul({X(), Y()}), "make_mul == mul");
}

void test_functions() {
  group("funcoes");
  check_dump(sin(X()), "sin(x)", "sin disponivel");
  check(sin(X()) != cos(X()), "sin e cos distintos");
  check_dump(gamma(X() + Y()), "gamma(add(x,y))", "gamma com argumento composto");
  check(sqrt(X()).type() == NodeType::Pow, "sqrt representada como potencia");
  check(pi().type() == NodeType::Constant, "pi e constante");
  check(is_constant_named(pi(), "pi"), "nome da constante");
}

void test_assumptions() {
  group("hipoteses");
  auto hyp = assumptions({positive(X()), nonzero(Y()), real(symbol("z"))});
  check(hyp.size() == 3, "assumptions aceita lista");
  check(hyp.has_positive(X()), "positive(x) consultavel");
  check(!hyp.has_positive(Y()), "predicado nao vale para outra variavel");
  check(hyp.has_nonzero(Y()), "nonzero(y) consultavel");
  check(hyp.has_real(symbol("z")), "real(z) consultavel");
  check(hyp.implies_positive(X()), "implies_positive delega ao predicado declarado");
  check(format(hyp).find("positive(x)") != std::string::npos, "representacao textual");
  check(equal(pow(X(), 2) + pow(Y(), 2), N(1)).kind == PredicateKind::Equal,
        "igualdade como hipotese");
  check(predicate_kind_name(PredicateKind::Integer) == std::string("integer"),
        "nomes dos predicados");

  // Pureza: `with` devolve colecao nova sem tocar na original.
  const Assumptions base = assumptions({positive(X())});
  const Assumptions extended = base.with(nonzero(Y()));
  check(base.size() == 1, "original intacto apos with()");
  check(extended.size() == 2, "with() produz novo valor");
  check((base && extended).size() == 3, "conjuncao gera terceiro valor");
  check(base.items()[0].kind == PredicateKind::Positive, "conteudo original preservado");
}

void test_stub_contract() {
  group("contrato-stub");
  const Expression e1 = pow(X() + 1, 3);
  check(expand(e1) == e1, "expand devolve a entrada");
  check(expand_all(e1) == e1, "expand_all devolve a entrada");
  check(factor(pow(X(), 2) - 5 * X() + 6) == (pow(X(), 2) - 5 * X() + 6),
        "factor devolve a entrada");
  check(factor_terms(2 * symbol("a") * X(), X()) == (2 * symbol("a") * X()),
        "factor_terms devolve a entrada");
  check(factor_list(pow(X(), 2) - 5 * X() + 6).empty(), "factor_list vazio");
  check(factor_complete(e1) == e1, "factor_complete devolve a entrada");
  check(factor_terms_list(e1).primitive_part.is_null(),
        "factor_terms_list devolve struct {content, primitivo} vazia");
  check(simplify(e1) == e1, "simplify devolve a entrada");
  check(simplify(e1, assumptions({positive(X())})) == e1, "simplify com hipoteses");
  check(full_simplify(gamma(X()) * gamma(1 - X())) == (gamma(X()) * gamma(1 - X())),
        "full_simplify devolve a entrada");
  check(together(1 / X() + 1 / Y()) == (1 / X() + 1 / Y()), "together (stub)");
  check(apart(1 / (pow(X(), 2) - 1), X()) == (1 / (pow(X(), 2) - 1)), "apart (stub)");
  check(cancel((pow(X(), 2) - 1) / (X() - 1)) == ((pow(X(), 2) - 1) / (X() - 1)),
        "cancel (stub)");
  check(domain_restrictions(cancel(X())).empty(), "domain_restrictions vazio");
  check(collect(3 * pow(X(), 2) + 2 * X() * Y(), X()) == (3 * pow(X(), 2) + 2 * X() * Y()),
        "collect (stub)");
  check(coefficient(pow(X(), 3), X(), 2).is_null(), "coefficient sem resultado");
  check(coefficient_list(pow(X(), 3), X()).empty(), "coefficient_list vazio");
  check(coefficient_rules(pow(X(), 3)).empty(), "coefficient_rules vazio");
  check(monomial_list(pow(X(), 3)).empty(), "monomial_list vazio");
  const DegreeResult no_degree = degree(pow(X(), 3), X());
  check(!no_degree.is_polynomial && no_degree.degree == -1,
        "degree devolve struct com motivo, nao inteiro sobrecarregado");
  check(polynomial_quotient(pow(X(), 2), X(), X()).is_null(), "polynomial_quotient vazio");
  check(polynomial_gcd(pow(X(), 2), X()).is_null(), "polynomial_gcd vazio");
  check(trig_expand(sin(X() + Y())) == sin(X() + Y()), "trig_expand (stub)");
  check(trig_reduce(pow(sin(X()), 2) + pow(cos(X()), 2)) ==
            (pow(sin(X()), 2) + pow(cos(X()), 2)),
        "trig_reduce (stub)");
  check(power_expand(pow(X() * Y(), symbol("a"))) == pow(X() * Y(), symbol("a")),
        "power_expand sem hipoteses");
  check(complex_expand(sin(X() + Y())) == sin(X() + Y()), "complex_expand (stub)");
  check(numerator(1 / X()) == (1 / X()), "numerator devolve a entrada");
  check(evaluate_numeric(X()) == X(), "evaluate_numeric devolve a entrada (renomeado na revisão)");
}

void test_structural() {
  group("estrutura");
  const Expression rational_expr = (pow(X(), 2) - 1) / (X() - 1);
  check(length(rational_expr) == 2, "length conta fatores do produto");
  check(part(rational_expr, position(9)).is_null(), "part fora de alcance devolve null");
  check(substitute(pow(X(), 2), X(), N(3)) == pow(X(), 2), "substitute devolve a entrada");
}

void test_engine_and_status() {
  group("motor-e-status");
  auto rules = transformation_rules({algebraic_rules(), polynomial_rules(),
                                     rational_rules()});
  check(rules.size() == 0, "conjuntos predefinidos ainda vazios");
  TransformResult result = transform(pow(X() + 1, 2), rules);
  check(result.expression == pow(X() + 1, 2), "transform devolve a entrada");
  check(result.stop_reason == StopReason::NoRules, "sem regras -> NoRules");
  check(std::string(stop_reason_name(result.stop_reason)) == "no-rules",
        "nome da causa de parada");

  // Regra pura com resultado explicito: "aplicada" e "nao aplicada" sao distintos.
  const Rule identity_rule{1u, [](const Expression& expression, const TransformContext&) {
    return RuleResult::produced(expression);  // aplicada sem alterar a forma
  }};
  const Rule no_match{2u, [](const Expression&, const TransformContext&) {
    return RuleResult::not_applicable();
  }};
  check(identity_rule.apply(X(), TransformContext{}).applied,
        "RuleResult distingue aplicada de nao-aplicada");
  check(!no_match.apply(X(), TransformContext{}).applied,
        "regra nao aplicavel se declara como tal");
  check(std::string(stop_reason_name(StopReason::CycleDetected)) == "cycle-detected",
        "motivos de parada incluem ciclo");
  check(std::string(stop_reason_name(StopReason::TimeBudget)) == "time-budget",
        "orcamento temporal tem motivo proprio");

  const RuleSet synthetic = RuleSet().with_rule(identity_rule);
  check(synthetic.size() == 1, "with_rule registra regra em conjunto novo");
  check(RuleSet().with_rule(identity_rule).size() == 1,
        "conjunto original permanece inalterado");
  check(synthetic.rules()[0].id == 1u, "regra carrega identidade numerica, nao texto");
  check((algebraic_rules() | polynomial_rules()).empty(), "union_of preserva vacuidade");

  check(std::string(symmath_version()).find("skeleton") != std::string::npos,
        "versao identifica o esqueleto");
  check(is_debug_stub_build(), "build marcado como stub");
  check(operation_is_stub(Operation::Expand), "expand reportado como stub");
  check(!operation_is_stub(Operation::Length), "length reportado como funcional");
  check(!declared_operations().empty(), "operacoes declaradas listadas");
  check(std::string(operation_name(Operation::PolynomialGcd)) == "polynomial_gcd",
        "nomes existem apenas para relatorio");
}

// ---------------------------------------------------------------------------
// Contrato funcional geral: determinismo e ausencia de efeitos colaterais
// ---------------------------------------------------------------------------

void test_purity() {
  group("pureza");
  const Expression source = pow(X() + 1, 3);

  check(expand(source) == source, "expand nao consome nem invalida o argumento");
  check(expand(source) == expand(source), "chamada repetida e determinística");
  // Contagem comparada contra VALOR independente, não contra si mesma: `count_nodes(e) ==
  // count_nodes(e)` só prova que a função é determinística — e mesmo assim trivialmente.
  check(count_nodes(X()) == 1, "nó atômico conta 1");
  check(count_nodes(pow(X() + 1, 3)) == count_nodes(source),
        "construções separadas e structuralmente iguais contam igual");
  check(count_nodes(source) > count_nodes(X()), "contagem cresce com a estrutura");

  const std::string before = format(source);
  factor(simplify(together(apart(source, X()))));
  check(format(source) == before, "cadeia de stubs nao altera a origem");

  check(join({source, X()}, ", ") == format(source) + ", x",
        "join e puro: devolve string, nao escreve em lugar nenhum");
}

// ---------------------------------------------------------------------------
// Semantica tipada: nada de strings na representacao
// ---------------------------------------------------------------------------

void test_typed_representation() {
  group("semantica-tipada");
  check(rational(1, 2).literal_value() == Literal(1, 2), "numero e par de inteiros normalizado");
  check(rational(2, 4).literal_value() == Literal(1, 2), "literal armazenado reduzido");
  check(rational(4, -2).literal_value() == Literal(-2), "sinal normalizado no numerador");
  check(sin(X()).fn_kind() == FnKind::Sin, "funcao elementar e enumerador");
  check(fn_kind_name(tan(X()).fn_kind()) == "tan", "nome da funcao existe so para formatacao");
  check(symbol_of(X()) == Identifier(std::string_view("x")), "simbolo expoe identidade atomica");
  check(symbol_of(X() * Y()).empty(), "produto nao carrega identidade simbolica");
  check(expr_equal(pow(X(), 2), pow(X(), number(2))), "igualdade estrutural entre formas equivalentes");
  check(!expr_equal(pow(X(), 2), pow(X(), 3)), "expoentes distintos nao sao iguais");
  check(Expression().is_null(), "Expression padrao e nula");
  check(count_nodes(Expression()) == 0, "no nulo tem custo zero");
}

// ---------------------------------------------------------------------------
// Funcoes como valores e composicao (ideias de Building Up Calculations)
// ---------------------------------------------------------------------------

void test_functions_and_composition() {
  group("funcoes-e-composicao");

  // lambda({x}, x^2 + 1) e um valor: pode ser guardado, comparado e aplicado.
  const Expression square = lambda({Identifier(std::string_view("x"))}, pow(X(), 2) + 1);
  check(square.type() == NodeType::Lambda, "lambda cria termo de funcao");
  check(expr_equal(square, lambda({Identifier(std::string_view("x"))}, pow(X(), 2) + 1)),
        "termos estruturalmente iguais sao o mesmo valor");

  const Expression applied = apply_function(square, {number(3)});
  check(applied.type() == NodeType::Apply, "apply_function cria aplicacao");
  check(count_nodes(applied) == count_nodes(square) + 2,
        "aplicacao acrescenta o no Apply e o argumento, sem reduzir");

  // Sem reducao beta neste estagio: a aplicacao sobrevive intacta.
  check(!expr_equal(applied, pow(number(3), 2) + 1), "beta-reduction ainda nao existe");

  // map_terms / compose / fixed_point respeitam o contrato de identidade.
  ExprFunction identity = [](const Expression& e) { return e; };
  const Expression source = pow(X() + 1, 3);
  check(map_terms(source, identity) == source, "map_terms devolve a entrada (stub)");
  check(compose(source, {identity, identity}) == source, "compose devolve a entrada (stub)");
  check(fixed_point(source, identity) == source, "fixed_point devolve a entrada (stub)");

  // substitute e o analogo de /. : puro e nao consome a origem.
  const Expression replaced = substitute(pow(X(), 2) + X(), X(), number(7));
  check(replaced == pow(X(), 2) + X(), "substitute devolve a entrada ate haver motor");
}

// ---------------------------------------------------------------------------
// Padroes e regras de reescrita (ideias de Patterns and Transformation Rules)
// ---------------------------------------------------------------------------

void test_patterns() {
  group("padroes-e-regras");

  const Identifier p{std::string_view("p")};
  // Padrao como valor: construivel, comparavel, sem string na semantica.
  check(any().kind == PatternKind::Any, "_ existe como Pattern::Any");
  check(of_type(NodeType::Add).kind == PatternKind::OfType, "_Add e padrao tipado");
  check(variable(p).kind == PatternKind::Variable, "x_ vincula um nome atomico");
  check(pattern_equal(variable(p), variable(p)), "padroes iguais por estrutura");
  check(!pattern_equal(variable(p), of_type(NodeType::Symbol)), "padroes distintos");
  check(alternative({variable(p), of_type(NodeType::Literal)}).parts.size() == 2,
        "alternativa carrega ramos");
  check(sequence_any().kind == PatternKind::SequenceAny, "___ existe");
  check(optional(variable(p), number(1)).fallback == number(1), "opcional tem valor-padrao");
  // Predicados com identidade explicita (D9) versus predicado anonimo.
  const NamedPredicate positive_id{Identifier(std::string_view("pos")),
                                  [](const Expression& e) {
                                    return e.type() == NodeType::Literal &&
                                           !e.literal_value().is_negative();
                                  }};
  check(satisfying(positive_id).predicate_id.debug_text() == "pos",
        "predicado nomeado carrega identidade comparavel");
  const PatternTest anonymous = [](const Expression&) { return true; };
  check(satisfying(NamedPredicate{Identifier{}, anonymous}).test != nullptr,
        "predicado anonimo continua disponivel");

  // pattern_equal e estrutural (reflexivo); pattern_equality e a decisao de tres valores.
  const Pattern anonymous_pattern = satisfying(NamedPredicate{Identifier{}, anonymous});
  check(pattern_equal(anonymous_pattern, anonymous_pattern),
        "pattern_equal preserva a reflexividade mesmo com predicado anonimo");
  check(pattern_equality(anonymous_pattern, anonymous_pattern) == PatternEquality::Indeterminate,
        "igualdade de padrao com predicado anonimo e INDETERMINADA");
  check(pattern_equality(satisfying(positive_id), satisfying(positive_id)) == PatternEquality::Equal,
        "mesma identidade de predicado permite igualdade");
  check(pattern_equality(satisfying(positive_id), anonymous_pattern) ==
            PatternEquality::Indeterminate,
        "identificado vs anonimo nao sao 'diferentes', sao indeterminados");
  const NamedPredicate other_id{Identifier(std::string_view("outro")), anonymous};
  check(pattern_equality(satisfying(positive_id), satisfying(other_id)) ==
            PatternEquality::Different,
        "identidades distintas tornam os padroes diferentes");
  check(std::string(pattern_equality_name(PatternEquality::Indeterminate)) == "indeterminate",
        "resultado de tres valores tem diagnostico");

  // Sem algoritmo de casamento: nada casa ainda.
  check(!match(pow(X(), 2), any()), "match nunca casa no esqueleto");
  check(!match_q(X(), of_type(NodeType::Symbol)), "match_q nunca casa no esqueleto");
  check(!match_with_bindings(X(), variable(p)).matched(), "sem ligacoes produzidas");
  check(format(match_with_bindings(X(), variable(p))) == "<no-match>",
        "formatador trata ausencia de casamento");

  // Regra: padrao a esquerda + construcao pura da nova forma a partir das ligacoes.
  const RewriteRule square_rule{
      7u, variable(p),
      [p](const MatchResult& bindings) {
        return pow(bindings.bound(p), 2);
      },
      false};
  check(square_rule.id == 7u, "regra carrega identidade numerica");
  check(!square_rule.delayed, "regra simples (nao atrasada) por padrao");
  check(replace_all(pow(X() + 1, 2), {square_rule}) == pow(X() + 1, 2),
        "replace_all devolve a entrada (stub)");
  check(replace_part(pow(X(), 2), 0, number(5)) == pow(X(), 2),
        "replace_part devolve a entrada (stub)");
  check(replace_at_levels(pow(X(), 2), {square_rule}, LevelSpec{-1, true}) == pow(X(), 2),
        "replace_at_levels devolve a entrada (stub)");

  // A construcao do lado direito e pura: depende so das ligacoes recebidas.
  const MatchResult synthetic;
  const Expression absent = synthetic.bound(p);

  check(absent.is_null(), "ligacao ausente devolve Expression nula, nao erro");

  // NULO nunca entra como operando: builders lancam (decisao da revisao).

  bool threw = false;

  try { pow(absent, 2); } catch (const std::domain_error&) { threw = true; }

  check(threw, "construir no com operando nulo e entrada invalida");
}

// ---------------------------------------------------------------------------
// Definicoes associadas a simbolos (ideias de Transformation Rules and Definitions)
// ---------------------------------------------------------------------------

void test_definitions() {
  group("definicoes-e-avaliacao");

  const Identifier f{std::string_view("f")};
  const Pattern any_arg = any();

  // lhs -> rhs: valor pronto, capturado na construcao.
  const RewriteRule immediate_rule = rule_immediate(1u, of_type(NodeType::Add), number(0));
  check(!immediate_rule.delayed, "rule_immediate nao e atrasada");
  check(immediate_rule.right(MatchResult::unmatched()) == number(0),
        "lado direito imediato independe das ligacoes");

  // lhs :> rhs: construido quando o padrao casa.
  int evaluations = 0;
  const RewriteRule delayed_rule =
      rule_delayed(2u, variable(Identifier(std::string_view("y"))),
                   [&evaluations](const MatchResult& bindings) {
                     ++evaluations;
                     return pow(bindings.bound(Identifier(std::string_view("y"))), 3);
                   });
  check(delayed_rule.delayed, "rule_delayed e atrasada");
  check(evaluations == 0, "lado direito atrasado nao executa antes do casamento");

  // A INVOCAÇÃO do lado atrasado não é verificável hoje: rewrite() é stub e devolve a
  // entrada sem casar nada. Quando o motor real existir, este ponto deve ganhar
  // check(evaluations >= 1, "o lado atrasado foi invocado quando o padrão casou").


  // Tabela imutavel: com_rule devolve tabela nova.
  const RewriteTable empty_table;
  const RewriteTable table = empty_table.with_rule(f, immediate_rule).with_rule(f, delayed_rule);
  check(empty_table.empty(), "tabela original intacta");
  check(table.size() == 1, "regras do mesmo simbolo agrupam em uma entrada");
  check(table.rules_for(f).size() == 2, "ordem de tentativa preservada");
  check(table.rules_for(Identifier(std::string_view("g"))).empty(),
        "simbolo sem definicao devolve lista vazia");
  check(definition_table({{f, immediate_rule}}).rules_for(f).size() == 1,
        "fabrica aceita lista inicializada");

  // Sem motor ainda: reescrita devolve a entrada e se declara estabilizada.
  const RewriteOutcome outcome = rewrite(pow(X(), 2), table);
  check(outcome.expression == pow(X(), 2), "rewrite devolve a entrada (stub)");
  check(outcome.applied.empty(), "nenhuma regra aplicada no esqueleto");
  check(!outcome.stabilized,

        "stub nao declara estabilizacao — so o motor real pode dizer isso");

  RewriteOptions options;
  options.strategy = EvaluationStrategy::LeftmostOutermost;
  check(std::string(evaluation_strategy_name(options.strategy)) == "leftmost-outermost",
        "estrategia tem identidade tipada");
}

// ---------------------------------------------------------------------------
// Avaliacao: cabecalho, retencao de argumentos e limites (Evaluation of Expressions)
// ---------------------------------------------------------------------------

void test_evaluation_semantics() {
  group("avaliacao");

  // Cabecalho estrutural tipado.
  check(expression_head(X()) == NodeType::Symbol, "cabecalho de simbolo");
  check(expression_head(pow(X(), 2)) == NodeType::Pow, "cabecalho de potencia");
  check(expression_head(number(3)) == NodeType::Literal, "cabecalho de literal");
  check(expression_head(Expression()) == NodeType::Literal, "no nulo tem cabecalho definido");

  // Retencao de argumentos: o modo via enumerador, nunca por texto.
  const Expression held = hold(HoldKind::All, {sin(X()), number(0)});
  check(is_held(held), "hold produz no retido");
  check(hold_kind_of(held) == HoldKind::All, "HoldAll consultavel");
  check(hold_kind_of(X()) == HoldKind::None, "expressao comum nao e retida");
  check(std::string(hold_kind_name(HoldKind::Rest)) == "rest", "nomes dos modos");
  check(!is_held(sin(X())), "funcoes elementares nao seguram argumento no esqueleto");

  // Atributos sao conjuntos imutaveis e enumerados.
  const SymbolAttributes base = attributes({Attribute::Orderless});
  const SymbolAttributes extended = base.with(Attribute::Flat).with(Attribute::OneIdentity);
  check(base.size() == 1, "conjunto original intacto apos with()");
  check(extended.has(Attribute::Flat), "atributo acrescentado");
  check(extended.has(Attribute::Orderless), "atributos anteriores preservados");
  check(base.with(Attribute::Flat).size() == base.with(Attribute::Flat).size(),
        "composicao e deterministica");
  check(base.without(Attribute::Orderless).empty(), "without remove atributo");
  check(base.without(Attribute::Flat).has(Attribute::Orderless) && base.size() == 1,
        "without nao altera o conjunto original");
  check(std::string(attribute_name(Attribute::HoldFirst)) == "HoldFirst",
        "nomes existem apenas para relatorio");

  // Limites de recursos centralizados.
  const ResourceLimits limits = default_limits();
  check(limits.iterations > 0 && limits.max_nodes > 0, "limites padrao definidos");
  check(!limits.exceeds(limits.max_nodes), "orcamento dentro do teto");
  check(limits.exceeds(limits.max_nodes + 1), "orcamento estourado detectado");
  check(std::string(limit_exceeded_name(LimitExceeded::NodeBudget)) == "node-budget",
        "diagnostica de limite e enumerada");
}

// Funcao identidade usada como argumento de teste nos stubs funcionais.
ExprFunction identity_fn();

// ---------------------------------------------------------------------------
// Operacoes funções (ideias de Functional Operations)
// ---------------------------------------------------------------------------

void test_functional_operations() {
  group("operacoes-funcionais");

  // Listas como valores da AST: host de resultados multiplas.
  const Expression coefficients = list({number(1), number(2), number(3)});
  check(is_list(coefficients), "list cria no List");
  check(expression_head(coefficients) == NodeType::List, "cabecalho e tipado");
  check(length(coefficients) == 3, "length conta elementos");
  check(!is_list(X()), "escalar nao eh lista");
  check(expr_equal(list({X()}), list({X()})), "igualdade estrutural entre listas");
  check(!expr_equal(list({X(), Y()}), list({Y(), X()})), "ordem importa na igualdade");
  check(part(list({X(), Y()}), position(1)).is_null(),
        "part segue stub ate existir extracao real de partes");

  // Predicados e operacoes binarias sao valores tipados, nao texto.
  ExpressionPredicate is_power = [](const Expression& e) {
    return e.type() == NodeType::Pow;
  };
  ExprBinary add_numbers = [](const Expression& a, const Expression& b) { return a + b; };

  // Contrato dos stubs: identidade / vazio ate haver traversal.
  const Expression source = pow(X() + 1, 3);
  check(nest(source, 3, identity_fn()) == source, "nest devolve a entrada");
  check(nest_list(source, 3, identity_fn()).empty(), "nest_list devolve lista vazia");
  check(nest_while(source, [](const Expression&) { return true; }, identity_fn()) == source,
        "nest_while devolve a entrada");
  check(fold_left(number(0), {number(1), number(2)}, add_numbers) == number(0),
        "fold_left devolve o valor inicial");
  check(select_subexpressions(source, is_power).empty(),
        "select_subexpressions devolve lista vazia");

  // Composicao de funcoes e um valor: pode ser guardado e reaproveitado.
  ExprFunction step = compose_functions(identity_fn(), identity_fn());
  check(step(source) == source, "compose_functions e pura");
  check(compose(source, {step, step}) == source, "compose aceita funcoes compostas");
}

ExprFunction identity_fn() {
  return [](const Expression& expression) { return expression; };
}

// ---------------------------------------------------------------------------
// Apply (pagina de referencia): aplicar aos argumentos, por nivel, e troca de head
// ---------------------------------------------------------------------------

void test_apply_semantics() {
  group("apply");

  const Identifier f{std::string_view("f")};
  const Expression target = add({X(), Y(), number(3)});

  // Map atua nos elementos; Apply atua nos ARGUMENTOS do no.
  const Expression applied = apply_to_args(symbol("f"), target);
  check(applied.type() == NodeType::Apply, "apply_to_args produz aplicacao");
  check(applied.args().size() == target.args().size() + 1,
        "cabeca aplicada + operandos do alvo");
  check(applied.args()[0] == symbol("f"), "o termo aplicado fica na cabeca");
  check(applied.args()[1] == X(), "primeiro operando do alvo preservado");

  // Apply[f, expr, 0]: trocar apenas o cabecalho, preservando operandos.
  const Expression retyped = rebuild(NodeType::Mul, {X(), Y()});
  check(retyped.type() == NodeType::Mul, "rebuild troca o cabecalho");
  check(retyped.args().size() == 2 && retyped.args()[0] == X(),
        "operandos preservados pelo rebuild");
  check(!expr_equal(add({X(), Y()}), retyped), "cabecalhos distintos nao sao iguais");
  check(expr_equal(rebuild(NodeType::Add, {X(), Y()}), add({X(), Y()})),
        "rebuild com mesmo cabecalho reproduz a expressao");

  // Aplicacao por nivel continua stub ate haver traversal.
  const Expression nested = pow(add({X(), Y()}), 2);
  check(apply_at_levels(symbol("f"), nested, LevelSpec{1, true}) == nested,
        "apply_at_levels devolve a entrada (stub)");
  check(apply_at_levels(symbol("f"), nested, LevelSpec{0, true}) == nested,
        "depth 0 tambem e stub (troca de head existe em rebuild)");
}

// ---------------------------------------------------------------------------
// Map por niveis e MapThread (referencia de Map)
// ---------------------------------------------------------------------------

void test_map_levels() {
  group("map-por-niveis");

  // Nivel e um valor tipado, nao uma lista de inteiros nem texto.
  check(level_spec_equal(first_level(), LevelSpec{1, false}), "padrao de Map eh nivel 1");
  check(level_spec_equal(every_level(), LevelSpec{-1, false}), "todos os niveis");
  check(at_depth(0).include_self, "nivel 0 inclui o proprio no");
  check(!level_spec_equal(at_depth(2), at_depth(3)), "profundidades distintas distinguem");
  check(!level_spec_equal(every_level(), including_root()),
        "incluir a raiz muda a especificacao");

  const Expression nested = pow(add({X(), Y()}), 2);
  ExprFunction identity = [](const Expression& e) { return e; };

  check(map_at_levels(nested, identity, first_level()) == nested,
        "map_at_levels devolve a entrada (stub)");
  check(map_terms(nested, identity) == nested, "map_terms sem nivel tambem e stub");

  // MapThread exige listas alinhadas; sem traversal devolve ausencia de resultado.
  ExprMultiFunction zip = [](const std::vector<Expression>& tuple) {
    return tuple.empty() ? Expression() : tuple[0];
  };
  check(map_thread(zip, {list({X(), Y()}), list({number(1), number(2)})}).is_null(),
        "map_thread devolve null (stub)");
}

// ---------------------------------------------------------------------------
// Enderecos de partes (referencia de Part)
// ---------------------------------------------------------------------------

void test_part_addresses() {
  group("part-enderecos");

  // O endereco declara a especie de selecao; nao e um inteiro solto.
  check(index_equal(position(2), Index{IndexKind::Position, 2, 0}), "position eh 1-based");
  check(index_equal(from_end(1), Index{IndexKind::FromEnd, 1, 0}), "from_end conta do fim");
  check(all().kind == IndexKind::All, "All existe como endereco");
  check(index_equal(span(2, 5), Index{IndexKind::Span, 2, 5}), "span e inclusivo nos limites");
  check(!index_equal(position(1), from_end(1)), "posicao absoluta != relativa ao fim");
  check(!index_equal(all(), span(1, 1)), "All != intervalo trivial");
  check(std::string(index_kind_name(IndexKind::Span)) == "span", "nomes so para relatorio");

  const Expression coefficients = list({number(1), number(2), number(3)});
  check(length(coefficients) == 3, "length continua funcional");

  // Extracao segue stub ate haver traversal: contrato é ausência de resultado.
  check(part(coefficients, position(2)).is_null(), "part por posicao devolve null (stub)");
  check(part(coefficients, from_end(1)).is_null(), "part a partir do fim (stub)");
  check(part(coefficients, all()).is_null(), "Part[..., All] (stub)");
  check(part(coefficients, span(1, 2)).is_null(), "intervalo (stub)");
  check(first(coefficients).is_null(), "first delega a part (stub)");
  check(last(coefficients).is_null(), "last delega a part (stub)");
  check(part_path(coefficients, {position(1), position(1)}).is_null(),
        "caminho aninhado (stub)");
}

// ---------------------------------------------------------------------------
// Simplify/FullSimplify: criterio, transformacoes e orcamento como valores
// ---------------------------------------------------------------------------

void test_simplify_options() {
  group("simplificacao-opcoes");

  // Criterio de complexidade e um valor comparavel.
  const ComplexityFunction count = node_count_cost();
  check(evaluate_cost(count, X()) < evaluate_cost(count, pow(X() + 1, 3)),
        "criterio prefere a forma menor");
  check(evaluate_cost(node_count_cost(), Expression()) == 0, "no nulo tem custo zero");
  check(evaluate_cost(nullptr, X()) == 0, "criterio ausente nao estoura");

  const ComplexityFunction penalized =
      with_penalty(node_count_cost(), [](const Expression& e) {
        return e.type() == NodeType::Pow ? 100 : 0;
      });
  check(evaluate_cost(penalized, pow(X(), 2)) > evaluate_cost(count, pow(X(), 2)),
        "penalidade altera o criterio");

  // Escopos das transformacoes: Automatic (Simplify) vs Extended (FullSimplify).
  check(default_transformations(TransformationScope::Automatic).empty(),
        "preset Automatic ainda vazio");
  check(default_transformations(TransformationScope::Extended).empty(),
        "preset Extended ainda vazio");
  check(std::string(transformation_scope_name(TransformationScope::Extended)) == "extended",
        "escopo tem identidade tipada");

  // Montagem das opcoes: cada campo independe dos demais.
  SimplifyOptions options;
  options.cost = node_count_cost();
  options.scope = TransformationScope::Extended;
  options.limits.time_budget = std::chrono::milliseconds(50);
  options.limits.iterations = 8;
  check(options.transformations.empty(), "lista propria vazia usa preset do escopo");
  check(options.limits.time_budget.count() == 50,
        "TimeConstraint vive em ResourceLimits (compartilhado com transform/rewrite)");
  check(options.limits.max_nodes > 0 && options.limits.iterations == 8,
        "limites ficam na propria struct de opcoes");

  // Contrato dos stubs: identidade e ausencia de novas formas.
  const Expression source = pow(X(), 2) + 2 * X() + 1;
  const Assumptions none;
  check(simplify(source) == source, "simplify devolve a entrada");
  check(full_simplify(source, none, options) == source, "full_simplify com opcoes");
  check(candidate_forms(source, none, options).size() == 1,
        "apenas a propria expressao como candidata");
  check(best_candidate(source, none, options) == source,
        "sem forma melhor, a entrada vence");
  check(refine(sqrt(pow(X(), 2)), assumptions({positive(X())})) == sqrt(pow(X(), 2)),
        "refine devolve a entrada ate haver inferencia");

  // Determinismo: chamadas repetidas produzem o mesmo resultado.
  check(candidate_forms(source, none, options).front() ==
            candidate_forms(source, none, options).front(),
        "geracao de candidatas e deterministica");
}

// ---------------------------------------------------------------------------
// Itens do feedback implementados como contrato
// ---------------------------------------------------------------------------

void test_feedback_contracts() {
  group("contratos-feedback");

  // 3.1 — invariantes de construcao verificaveis.
  check(node_invariants_hold(pow(X(), 2)), "Pow com dois operandos e valido");
  check(node_invariants_hold(Expression()), "no nulo satisfai trivialmente");
  check(!node_invariants_hold(rebuild(NodeType::Pow, {X()})),
        "Pow com um operando viola a invariante");
  check(invariant_violation(rebuild(NodeType::Pow, {X(), X(), X()})) != nullptr,
        "violação e reportavel por diagnostico");
  check(invariant_violation(sin(X())) == nullptr, "sin(x) respeita sua especie");

  // D6 — cabecalho extensível, nao fechado em NodeType.
  check(head(add({X(), Y()})).kind() == HeadKind::Structural, "cabecalho estrutural");
  check(head(X()).kind() == HeadKind::Symbolic &&
            head(X()).symbolic_name().debug_text() == "x",
        "simbolo carrega identidade propria como cabeca");
  check(head(apply_to_args(symbol("f"), add({X()}))).functional_term() != Expression(),
        "termo funcional funciona como cabeca");
  check(head(X()) != head(Y()), "cabecalhos distintos distinguem");
  check(head(sin(X())) != head(cos(X())), "funcoes elementares tem cabecas distintas");

  // D10 — apply_term converte termo simbolico em funcao executavel.
  auto square = lambda({Identifier(std::string_view("x"))}, pow(X(), 2));
  ExprFunction square_fn = apply_term(square);
  check(expr_equal(square_fn(number(3)), apply_function(square, {number(3)})),
        "apply_term preserva a semantica de apply_function");

  // 3.5 — dominio junto do valor.
  const GuardedExpression guarded = cancel_with_domain((pow(X(), 2) - 1) / (X() - 1));
  check(guarded.expression == cancel((pow(X(), 2) - 1) / (X() - 1)),
        "cancel_with_domain devolve a forma simplificada");
  check(guarded.conditions.empty(), "restricoes de dominio ainda vazias (stub)");

  // 5.2/5.3 — resultados estruturados em vez de inteiros sobrecarregados.
  check(degree(X(), X()).degree == -1 && !degree(X(), X()).is_polynomial,
        "DegreeResult carrega o motivo");
  check(factor_terms_list(X()).content.is_null(), "FactorTermsResult tem campos proprios");
}

// ---------------------------------------------------------------------------
// Correcoes pendentes do feedback: 3.3, 3.7, 5.5 e D2 como contrato
// ---------------------------------------------------------------------------

void test_pending_feedback_contracts() {
  group("contratos-pendentes-feedback");

  // 3.3 — tres categorias de falha, com diagnostico enumerado.
  check(std::string(failure_kind_name(FailureKind::None)) == "none",
        "ausencia/exito nao sao falha");
  check(!is_failure(FailureKind::None), "None nao conta como falha");
  check(is_failure(FailureKind::ResourceLimit), "limite computacional e falha estruturada");
  check(is_failure(FailureKind::NotSupported), "stub se declara como nao-suportado");
  check(is_failure(FailureKind::InvalidArgument), "entrada invalida tem categoria propria");

  const TransformResult transform_outcome = transform(X(), algebraic_rules());
  check(transform_outcome.expression == X(), "transform devolve a entrada");
  check(transform_outcome.failure == FailureKind::NotSupported && transform_outcome.failed(),
        "transform se declara not-supported, em vez de fingir sucesso");

  const RewriteOutcome rewrite_outcome = rewrite(pow(X(), 2), RewriteTable());
  check(rewrite_outcome.failure == FailureKind::NotSupported,
        "rewrite reporta NotSupported em vez de fingir sucesso");
  check(rewrite_outcome.failed(), "failed() reflete o motivo");
  check(!rewrite_outcome.stabilized, "estabilizacao tambem nao é simulada aqui");

  // 3.7 — despacho por definicao vs transformacao geral ficam separados.
  const Identifier f{std::string_view("f")};
  const RewriteRule demo_rule = rule_immediate(1u, any(), number(0));
  const RewriteTable definitions = RewriteTable().with_rule(f, demo_rule);
  check(definitions.rules_for(f).size() == 1, "definicao associada ao simbolo");
  check(algebraic_rules().empty() && definitions.size() == 1,
        "RuleSet (geral) nao se mistura com RewriteTable (definicoes)");
  check(definition_table({{f, demo_rule}}).rules_for(f)[0].id == 1u,
        "ordem de insercao preservada na tabela");

  // O percurso vem de LevelSpec, nao da tabela.
  const RewriteOutcome scoped =
      rewrite(pow(add({X(), Y()}), 2), definitions, RewriteOptions{}, at_depth(1));
  check(scoped.expression == pow(add({X(), Y()}), 2),
        "LevelSpec parametriza rewrite sem alterar a tabela");

  // 5.5 — casos extremos de Index registrados como valores.
  check(position(1).kind == IndexKind::Position && position(1).start == 1,
        "position(1) eh a primeira parte");
  check(from_end(1).kind == IndexKind::FromEnd, "from_end conta a partir do fim");
  check(all().kind == IndexKind::All, "All existe");
  check(span(2, 5).start == 2 && span(2, 5).stop == 5, "span guarda limites inclusivos");
  check(span(5, 2).start > span(5, 2).stop, "intervalo invertido fica expresso no valor");

  // D2 — gerador deterministico de identificadores internos, sem estado global.
  const IdentifierGenerator base(symbol_of(X()) /* identidade de x */, 0);
  const Identifier first_token = base.generate();
  check(first_token.debug_text() == "x#0", "primeiro token interno derivado");
  check(base.counter() == 0, "generate nao consome o gerador");
  const IdentifierGenerator next = base.advance();
  check(next.counter() == 1 && base.counter() == 0,
        "advance devolve sucessor imutavel");
  check(next.generate().debug_text() == "x#1", "token subsequente muda");
  // O token entra pelo overload TIPADO: nada de ida-e-volta por texto (C2).
  const Expression renamed = symbol(first_token);
  check(expr_equal(renamed, symbol(first_token)),
        "tokens iguais produzem simbolos estruturalmente iguais");
  check(!expr_equal(renamed, X()),
        "token gerado != simbolo original (renomeacao alfa distinguivel)");
  check(first_token.generated() && first_token.origin() == Identifier::Origin::Generated,
        "token carrega procedência: Generated");
  check(!Identifier{"x"}.generated(), "nome comum não é gerado");
  // Colisões ficam impossíveis por construção: o usuário não consegue escrever x#1.
  bool rejected = false;
  try { symbol("x#1"); } catch (const std::domain_error&) { rejected = true; }
  check(rejected, "symbol(\"x#1\") é recusado: marcador pertence ao gerador");
  check(!(Identifier{"x#1"} == first_token),
        "mesmo texto com procedência diferente NÃO é o mesmo identificador");
}

// ---------------------------------------------------------------------------
// Correcoes derivadas da revisão da API (itens Alta-1 e Media-7)
// ---------------------------------------------------------------------------

void test_feedback_contract_details() {
  group("contratos-dos-feedbacks-anteriores");

  // Variantes defensivas distinguem "nao eh Literal" de "eh zero".
  check(X().try_literal() == std::nullopt, "try_literal em simbolo nao-literal");
  check(number(0).try_literal().has_value() && number(0).try_literal()->is_zero(),
        "try_literal distingue zero legitimo");
  check(X().literal_value().is_zero(), "accessor neutro continua devolvendo zero");
  check(X().try_symbol_identity().has_value() && symbol_of(X()) == *X().try_symbol_identity(),
        "try_symbol_identity para simbolo");
  check(sin(X()).try_fn_kind() == FnKind::Sin, "try_fn_kind para funcao elementar");

  // Overflow de Literal e detectado, nunca silencioso (item Alta-1).
  check(rational(4, -2).literal_value() == Literal(-2), "normalizacao de sinal correta");
  // D7 mudou o contrato aqui: 2^63 deixou de ser "inrepresentável" e passou a ser um número
  // comum. O que fica é a verificação de que o valor saiu CERTO, não que ele lance.
  const Literal beyond_long =
      rational(-9223372036854775807LL - 1, -1).literal_value();               // +2^63
  check(beyond_long.numerator().to_decimal() == "9223372036854775808",
        "+2^63 é representável após D7 — sem overflow silencioso e sem exceção indevida");
  check(!beyond_long.numerator().fits_long_long(),
        "o conversor para long long continua honesto (lança) em vez de truncar");

  // Casos-limite extras do item Alta-1: LLONG_MIN como magnitude e comparação cruzada perto
  // do limite (exercitam o caminho de 128 bits na ordem).
  // Segundo argumento é a MAGNITUDE: /2 é maior que /3 — a comparação só fica correta com
  // aritmética de 128 bits.
  const Literal half{9223372036854775807LL, 2};
  const Literal third{9223372036854775807LL, 3};
  check(third < half, "LLONG_MAX/3 < LLONG_MAX/2 exige largura estendida");
  check(!(half < third), "ordem é consistente nos dois sentidos perto do limite");
  const Literal min_value{-9223372036854775807LL - 1, 1};
  check(min_value.numerator() == Integer{-9223372036854775807LL - 1},
        "LLONG_MIN como numerador negativo é representável");

  // Índices: os casos inválidos documentados devem LANÇAR, não produzir Index silencioso.
  for (const long long bad : {0LL, -1LL}) {
    bool thrown = false;
    try { position(bad); } catch (const std::domain_error&) { thrown = true; }
    check(thrown, std::string("position(") + std::to_string(bad) + ") é inválido e lança");
    thrown = false;
    try { from_end(bad); } catch (const std::domain_error&) { thrown = true; }
    check(thrown, std::string("from_end(") + std::to_string(bad) + ") é inválido e lança");
  }
  check(index_equal(span(5, 5), span(5, 5)), "span degenerado é intervalo válido (um elemento)");

  // Nomes reservados e marcadores de geração são recusados em custom_function.
  for (const char* taken : {"sin", "exp", "log", "add", "pow", "list", "x#1"}) {
    bool thrown = false;
    try { custom_function(Identifier{taken}, {X()}); } catch (const std::domain_error&) { thrown = true; }
    check(thrown, std::string("custom_function(\"") + taken + "\") é recusado");
  }
  check(!custom_function(Identifier{"meu_fun"}, {X()}).is_null(), "nome pessoal é aceito");
  // O catálogo é derivado do mesmo switch que imprime: uma única verdade sobre nomes.

  bool sin_listed = false;
  for (const auto& name : catalog_fn_names())
    if (name == std::string_view("sin")) sin_listed = true;
  check(sin_listed, "catalog_fn_names expõe os nomes nativos (base da recusa de colisão)");
  bool add_listed = false;
  for (const auto& name : catalog_fn_names())
    if (name == std::string_view("add")) add_listed = true;
  check(!add_listed, "construções estruturais não são funções do catálogo");
  check(fn_kind_of("arccos") == FnKind::ArcCos, "borda nome→enumerador continua consistente");
}

// ---------------------------------------------------------------------------
// Superficie de Calculus (tutorial Wolfram) — declaration + stub
// ---------------------------------------------------------------------------

void test_calculus_surface() {
  group("calculus-superficie");

  // Derivacao: assinatura e contrato de identidade.
  const Expression source = sin(pow(X(), 2)) * X();
  check(differentiate(source, X()) == source, "differentiate devolve a entrada (stub)");
  check(differentiate(source, X(), 0) == source, "ordem zero é identidade legítima");
  check(differentiate(source, X(), 2) == source,

        "toda ordem nao negativa devolve a entrada no stub (convencao unica)");

  // Integracao: resultados estruturados, com condicoes e status explícitos.
  const IntegrationResult indefinite = integrate(source, X());   // variavel agora é Expression
  check(!indefinite.resolved(), "integral indeterminada se declara nao resolvida");
  check(indefinite.status == IntegrationStatus::Unresolved,
        "status neutro enquanto for stub");
  check(!indefinite.has_free_constant && !indefinite.needs_conditions(),
        "campos neutros enquanto for stub");
  const IntegrationResult definite = integrate_definite(source, IteratedRange{X(), number(0), number(1)});
  check(definite.value.is_null(), "integral definida sem resultado (stub)");

  // Opcoes da referencia (verificadas na pagina real): tri-estado e constante tipadas.
  IntegrateOptions options;
  check(options.conditions == ConditionPolicy::Automatic,
        "GenerateConditions eh Automatic por padrao, nao booleano");
  check(!options.principal_value, "PrincipalValue desligado por padrao");
  check(options.constants == ConstantPolicy::NamedConstant,
        "GeneratedParameters -> C por padrao");
  options.principal_value = true;
  options.conditions = ConditionPolicy::Never;
  options.constants = ConstantPolicy::None;
  const IntegrationResult with_options = integrate(source, X(), options);
  check(integrate(source, X(), options).status == IntegrationStatus::Unresolved,
        "opcoes não simulam sucesso");
  check(std::string(condition_policy_name(ConditionPolicy::Always)) == "always" &&
            std::string(constant_policy_name(ConstantPolicy::IndexedConstants)) == "indexed",
        "politicas tem nomes diagnosticos");

  // Hazard documentado: sem geracao de condicoes a convergencia pode se perder.
  check(IntegrationResult{}.status == IntegrationStatus::Unresolved &&
            !IntegrationResult{}.unverified(),
        "resultado neutro nao se declara verificado nem nao-verificado");
  IntegrationResult assumed{};
  assumed.status = IntegrationStatus::ConditionalUnchecked;
  check(assumed.unverified(), "ConditionalUnchecked e distinguivel de Converged");

  // Regioes: limites aninhados tem tipo proprio.
  const IteratedRange inner{X(), number(0), number(1)};
  const IteratedRange outer{Y(), number(0), number(2)};
  check(inner.variable == X() && inner.upper == number(1), "IteratedRange guarda intervalo");
  check(integrate_iterated(source, {inner, outer}).value.is_null(),
        "integracao sobre regiao sem resultado (stub)");

  // Divergencia precisa ter representacao propria, nao ausencia silenciosa.
  check(std::string(integration_status_name(IntegrationStatus::Divergent)) ==
            "divergent",
        "divergencia e estado nomeado");
  check(std::string(integration_status_name(IntegrationStatus::Conditional)) ==
            "conditional",
        "resultado condicionado e estado nomeado");

  // Limite: alvo tipado carrega direcao e ponto.
  const LimitPoint two_sided = limit_point(X(), number(0));
  check(two_sided.direction.kind == DirectionKind::TwoSided, "limite bilateral por padrao");
  check(two_sided.variable == X(), "alvo guarda a variavel");
  const LimitPoint one_sided{X(), number(0), Direction{DirectionKind::FromAbove, Expression()}};
  check(std::string(direction_kind_name(one_sided.direction.kind)) == "from-above",
        "direcao tem identidade enumerada");
  check(std::string(direction_kind_name(DirectionKind::Complex)) ==
            "complex",
        "limites no infinito sao casos do mesmo tipo");
  check(limit(source, two_sided).status == LimitStatus::Unknown, "limit devolve status neutro (stub)");
  check(limit(source, two_sided, assumptions({positive(X())})).status == LimitStatus::Unknown,
        "hipoteses alimentam a chamada mas ainda nao o calculo");

  // Series: truncamento com residual tipado, ponto arbitrário (inclusive no infinito).
  const SeriesData expanded = series(source, X(), 3, number(1));
  check(expanded.variable == X() && expanded.order == 3,
        "SeriesData registra variável e a ordem PEDIDA — metadado da consulta, não resultado");
  check(expanded.expansion_point == number(1), "ponto de expansão registrado fielmente");
  check(series(source, X(), 4).expansion_point == number(0),
        "ponto ausente vira 0 por padrao");
  check(taylor(source, X(), 5).expansion_point == number(0), "taylor expande em zero");

  const SeriesData asymptotic = series(source, X(), 6, positive_infinity());
  check(asymptotic.at_infinity(), "expansao no infinito e reconhecivel pelo tipo");
  check(!series(source, X(), 2).at_infinity(), "ponto finito nao eh tratado como infinito");

  const Expression remainder = big_o(X(), 4);
  check(remainder.type() == NodeType::Fn && remainder.fn_kind() == FnKind::BigO,
        "residual O eh no Fn, nunca texto");
  check(fn_kind_name(FnKind::BigO) == "O", "residual tem nome diagnostico");
  check(expr_equal(big_o(X(), 4), make_fn(FnKind::BigO, {make_pow(X(), number(4))})),
        "construcao do residual e deterministica");
  check(has_residual_term(add({sin(X()), big_o(X(), 4)})),
        "residual detectado dentro de uma soma");
  check(!has_residual_term(sin(X())), "expressao comum nao tem residual");

  // O stub devolve exatamente o que havia em SeriesData::expression (vazio aqui).
  check(normal_series(expanded).is_null(), "normal_series nao inventa forma onde nao ha termos");
  const SeriesData with_terms{source, X(), number(0), 3};
  check(normal_series(with_terms) == source,
        "normal_series preserva a parte conhecida enquanto nao trunca");
  check(compose_series(source, sin(X())) == source, "compose_series devolve a externa (stub)");
  check(truncate_to_order(source, X(), 5) == source, "truncate devolve a entrada (stub)");

  // Operador de derivacao como valor (referencia de Derivative).
  const Expression f = symbol("f");
  check(derivative_of(f, {0}) == f, "Derivative[0][f] == f por construcao");

  const Expression first_derivative = derivative_of(f, {1});
  check(is_derivative_operator(first_derivative), "operador reconhecido pelo tipo");
  check(!is_derivative_operator(f), "funcao comum nao e operador");
  check(format(first_derivative) == "derivative(f,list(1))", "dump do operador e estavel");
  check(expr_equal(first_derivative, derivative_of(f, {1})),
        "igualdade estrutural entre operadores iguais");
  check(!expr_equal(first_derivative, derivative_of(f, {2})),
        "ordens distintas distinguem operadores");

  const Expression mixed = derivative_of(f, {1, 0});     // Derivative[1, 0][f]
  check(node_invariants_hold(mixed), "operador respeita a invariante de arity");
  const std::vector<long long> orders = derivative_orders(mixed);
  check(orders.size() == 2 && orders[0] == 1 && orders[1] == 0,
        "ordens por variavel recuperaveis");
  check(total_order(mixed) == 1, "ordem total soma as parciais");
  check(derivative_orders(f).empty(), "funcao comum devolve ordens vazias");

  // Forma-operador: glue puro, sem calculo real.
  ExprFunction form = operator_form(first_derivative);
  check(form(X()) == apply_function(first_derivative, {X()}),
        "operator_form aplica o operador ao argumento (derivacao ainda stub)");
  check(format(form(X())) == format(form(X())), "operator_form e deterministico");

  // Registro enumerado das operacoes novas.
  check(operation_is_stub(Operation::Differentiate), "differentiate reportado como stub");
  check(operation_is_stub(Operation::Limit), "limit reportado como stub");
  check(std::string(operation_name(Operation::SeriesExpansion)) == "series",
        "nomes das operacoes de calculus estao registrados");
}

// ---------------------------------------------------------------------------
// Lacunas do nucleo identificadas na revisão (§A): valores estendidos, funcoes
// indefinidas, forma inerte e casos condicionais
// ---------------------------------------------------------------------------

void test_core_gaps() {
  group("lacunas-do-nucleo");

  // Valores estendidos: fora de Literal, porque ∞ não é racional.
  check(is_extended(positive_infinity()) && extended_kind_of(positive_infinity()) ==
            ExtendedKind::PosInfinity,
        "+∞ é nó Extended, não Literal");
  check(extended_kind_of(negative_infinity()) == ExtendedKind::NegInfinity, "-∞ tipado");
  check(extended_kind_of(indeterminate()) == ExtendedKind::Indeterminate, "Indeterminate tipado");
  check(!is_extended(number(0)), "numero comum nao eh estendido");
  check(format(positive_infinity()) == "+infinity", "dump estavel dos valores estendidos");
  check(node_invariants_hold(positive_infinity()), "estendido nao tem operandos");

  // Funcao indefinida: identidade por Identifier, nunca texto.
  const Expression f = custom_function(Identifier(std::string_view("g")), {X(), Y()});
  check(is_custom_function(f), "funcao de usuario reconhecida");
  check(custom_function_name(f).debug_text() == "g", "identidade recuperavel");
  check(f.fn_kind() == FnKind::None, "funcao de usuario nao polui o catalogo");
  check(format(f) == "g(x,y)", "dump usa a identidade, nao um nome textual arbitrário");
  check(is_custom_function(sin(X())) == false, "funcao do catalogo nao eh de usuario");
  check(node_invariants_hold(f), "funcao de usuario respeita a invariante");

  // Forma inerte: distinta de Hold — embrulha exatamente uma expressao.
  const Expression inert = inactive(X() + number(1));
  check(is_inactive(inert) && !is_held(inert), "inactive != hold");
  check(format(inert) == "inactive(add(x,1))", "dump preserva a estrutura interna");
  check(node_invariants_hold(inert), "inactive tem um unico operando");

  // Casos condicionais: pares (condicao, valor) + padrao opcional.
  // Limitacao registrada (D15): hoje nao existe camada de relacionais/logicos em nivel
  // Expression — `greater`, `less` etc. produzem Assumption, nao Expression. Ate la, as
  // condicoes sao representadas por funcoes com identidade atomica, o que ja e verificavel.
  const Expression positive_condition =
      custom_function(Identifier(std::string_view("gt")), {X(), number(0)});
  const Expression cases = piecewise(
      std::vector<Expression>{positive_condition, number(1),
                              custom_function(Identifier(std::string_view("lt")), {X(), number(0)}),
                              number(-1)},
      number(0));
  check(is_piecewise(cases), "piecewise reconhecido");
  check(cases.args().size() == 5, "quatro nos de par + padrao");
  check(node_invariants_hold(cases), "piecewise com ao menos um par");
  check(custom_function_name(cases.args()[0]).debug_text() == "gt",
        "condicao carrega identidade, nao texto livre");

  // Cobertura de FnKind usada pelos exemplos das paginas.
  check(fn_kind_of("arctan") == FnKind::ArcTan, "arco-tangente no catalogo");
  check(fn_kind_of("erf") == FnKind::Erf, "erf no catalogo");
  check(fn_kind_of("floor") == FnKind::Floor, "piso no catalogo");
  check(fn_kind_of("sinh") == FnKind::Sinh, "hiperbólica no catalogo");

  // Status de limite distingue ausencia de incapacidade.
  check(std::string(limit_status_name(LimitStatus::DoesNotExist)) == "does-not-exist",
        "limite que nao existe != motor que não achou");
  check(std::string(limit_status_name(LimitStatus::Bounded)) == "bounded",
        "caso oscilante tem estado proprio");

  // Integracao iterada declara ordem explicita na documentacao; o tipo guarda variavel
  // como Identifier, coerente com Symbol.
  const IteratedRange outer{Y(), number(0), number(2)};
  check(outer.variable == Y() && !outer.lower.is_null(),
        "IteratedRange guarda a variável como Expression (comparação estrutural)");
  check(numeric::definite_integral(pow(X(), 2), X(), number(0), number(1)).converged == false,
        "caminho numérico declara não convergido (stub)");
}


// ---------------------------------------------------------------------------
// Solver: taxonomia da pagina de indice (eixo exato), com projeções
// ---------------------------------------------------------------------------

void test_solver_surface() {
  group("solver-superficie");

  // Equacoes sao Expressions, nao Assumptions (D15 fechado nesse nível).
  const Expression equation = cond_equal(pow(X(), 2) - number(1), number(0));
  check(is_conditional(equation), "igualdade e reconhecida como condicional");
  check(!is_conditional(X()), "expressao comum nao eh condicional");
  check(format(equation) == "==(add(pow(x,2),mul(-1,1)),0)", "dump do relacional e estavel");

  const Expression system = cond_and({equation, cond_greater(X(), number(0))});
  check(system.fn_kind() == FnKind::EvAnd, "conjuncao logica em nivel Expression");
  check(system.args().size() == 2, "and guarda os operandos");
  check(is_conditional(cond_or({equation, equation})), "disjuncao tambem");
  check(is_conditional(cond_not(equation)), "negacao tambem");

  // Raizes algébricas acima do grau 4 tem tipo proprio.
  const Expression root = root_of(pow(X(), 5) - X() - number(1), 3);
  check(is_root_object(root), "root_of produz no proprio");
  check(node_invariants_hold(root), "root_of tem dois operandos");
  check(format(root).find("rootof(") == 0, "dump prefixado do RootOf");
  check(!node_invariants_hold(rebuild(NodeType::RootOf, {X()})),
        "RootOf com um operando viola a invariante");

  // Núcleo único + projeções: status tipado no lugar de mensagens.
  const std::vector<Expression> equations{equation};
  const std::vector<Expression> unknowns{X()};
  const SolutionSet generic = solve(equations, unknowns, assumptions({positive(X())}),
                                   SolveOptions{SolveMode::Generic, SolveDomain::Real,
                                               ClosedFormPolicy::Radicals, false, {}});
  check(generic.empty(), "nenhuma solucao enquanto for stub");
  check(generic.status == SolveStatus::Unknown && !generic.is_generic(),
        "status neutro, nao 'generico' por padrao");
  check(generic.failure == FailureKind::NotSupported,

        "solve declara NotSupported: lista vazia nao significa que nao ha solucao");

  check(std::string(solve_status_name(SolveStatus::BranchLimited)) == "branch-limited",
        "ramo principal de funcao inversa e estado nomeado");
  check(std::string(solve_domain_name(SolveDomain::Integer)) == "integer", "dominio tipado");
  check(std::string(closed_form_policy_name(ClosedFormPolicy::RootObjects)) == "root-objects",
        "politica de forma fechada mapeia Cubics/Quartics");

  // Projeções devolvem vazios, nunca listas inventadas.
  check(solve_values(equations, unknowns).empty(), "solve_values vazio (stub)");
  const ReductionResult reduction = reduce_equations(equations, unknowns);
  check(!reduction.resolved() && reduction.failure == FailureKind::NotSupported,
        "reduce declara combinação lógica ausente e NotSupported");
  check(!find_instance(equations, unknowns).has_value(), "find_instance sem testemunha (stub)");

  // Caminho numerico fica isolado do núcleo exato.
  check(numeric::bounded_roots(equations, unknowns).empty(),
        "caminho numérico isolado devolve lista vazia (stub)");
  check(!numeric::bracketed_root(equation, X(), number(1)).converged,
        "testemunha numérica declara não convergida");
}

// ---------------------------------------------------------------------------
// Cobertura de símbolos: todo símbolo declarado no header deve ser exercitado.
// Mantida por tools/api_coverage.sh, que falha se aparecer gap novo.
// ---------------------------------------------------------------------------

void test_known_limitations() {
  group("limitacoes-conhecidas");
  // ESTAS ASSERCOES FIXAM LIMITACOES ATUAIS, nao contratos. Quando a decisao abaixo mudar,
  // a correção é atualizar ESTE arquivo: falha aqui significa "decisão avançou", nunca
  // "regressão introduzida".
  //
  //   D3  — equivalência é explícita e ainda não prova nada;
  //   D12 — sem forma canônica, add(x,y) != add(y,x);
  //   D4  — impressão segue a construção, sem simplificação.
  // D3 — equivalencia explicita, separada da igualdade estrutural.
  check(equivalent(X() + Y(), X() + Y()), "igualdade estrutural implica equivalencia");
  check(!equivalent(X() + Y(), Y() + X()),
        "comutatividade NAO e provada no esqueleto (sem forma canonica)");
  EquivalenceQuery query{assumptions({positive(X())}), 64};
  check(!equivalent(sqrt(pow(X(), 2)), X(), query),
        "hipoteses ainda nao alimentam a verificacao de equivalencia");

}

void test_symbol_coverage() {
  group("cobertura-simbolos");

  // Catalogo completo de funcoes elementares: ida e volta nome <-> enumerador.
  const std::vector<std::pair<FnKind, const char*>> catalogue{
      {FnKind::Sin, "sin"},       {FnKind::Cos, "cos"},      {FnKind::Tan, "tan"},
      {FnKind::ArcSin, "arcsin"}, {FnKind::ArcCos, "arccos"}, {FnKind::ArcTan, "arctan"},
      {FnKind::Sinh, "sinh"},     {FnKind::Cosh, "cosh"},    {FnKind::Tanh, "tanh"},
      {FnKind::Exp, "exp"},       {FnKind::Log, "log"},      {FnKind::Gamma, "gamma"},
      {FnKind::Abs, "abs"},       {FnKind::Erf, "erf"},      {FnKind::Floor, "floor"},
      {FnKind::Sign, "sign"},     {FnKind::BigO, "O"}};
  bool catalogue_ok = true;
  for (const auto& entry : catalogue)
    if (std::string(fn_kind_name(entry.first)) != entry.second ||
        fn_kind_of(entry.second) != entry.first)
      catalogue_ok = false;
  check(catalogue_ok, "catalogo fecha ida e volta entre nome e enumerador");
  check(abs(X()).fn_kind() == FnKind::Abs && exp(X()).fn_kind() == FnKind::Exp &&
            log(X()).fn_kind() == FnKind::Log,
        "atalhos abs/exp/log produzem nos Fn");

  // Classificadores e diagnostico de tipo.
  check(is_constant(pi()) && !is_constant(X()), "is_constant distingue constante de simbolo");
  check(is_operator(add({X()})) && is_operator(mul({X()})) && !is_operator(X()),
        "is_operator cobre Add/Mul/Pow");
  check(std::string(node_type_name(NodeType::Extended)) == "extended" &&
            std::string(node_type_name(NodeType::RootOf)) == "rootof",
        "nomes de NodeType cobrem os tipos novos");
  check(std::string(head_kind_name(Head::symbolic(Identifier{"f"}).kind())) == "symbolic",
        "head_kind_name cobre os tres casos");
  check(std::string(extended_kind_name(ExtendedKind::ComplexInfinity)) == "complex-infinity",
        "valores estendidos tem diagnostico proprio");
  check(is_extended(complex_infinity()), "∞ complexo é Extended");
  check(std::string(pattern_kind_name(PatternKind::OptionalPart)) == "optional-part",
        "PatternKind tem diagnostico");

  // Constantes do nucleo.
  check(euler().type() == NodeType::Constant && imaginary_unit().type() == NodeType::Constant,
        "e e i sao constantes tipadas");
  check(is_constant_named(constant("pi"), "pi") && constant("e") != pi(),
        "constant() e comparavel por identidade");

  // MDC sobre inteiros e criterios de custo alternativos.
  check(igcd(Integer{12}, Integer{18}) == Integer{6} &&
      igcd(Integer{-12}, Integer{18}) == Integer{6},
      "igcd trata sinais sem transbordar (agora sobre inteiros arbitrários)");
  check(leaf_count_cost()(pow(X(), 3)) >= node_count_cost()(pow(X(), 3)),
        "criterios de custo devolvem valores comparaveis");

  // Conjuncao de hipoteses produz valor novo.
  check((assumptions({positive(X())}) && assumptions({nonzero(Y())})).size() == 2,
        "conjunction/&& preserva ambos os lados");

  // Relacionais restantes.
  check(cond_less(X(), number(1)).fn_kind() == FnKind::EvLess &&
            cond_not_equal(X(), number(1)).fn_kind() == FnKind::EvNotEqual,
        "cond_less e cond_not_equal distinguiveis");

  // Operador de derivacao pela construcao direta do no.
  const Expression direct = derivative_term(symbol("f"), {2});
  check(is_derivative(direct) && is_derivative_operator(direct),
        "derivative_term e a construcao base de derivative_of");

  // Limite aninhado e multivariado seguem o contrato de ausencia.
  const std::vector<LimitPoint> points{limit_point(X(), number(0)),
                                       limit_point(Y(), number(0))};
  check(limit_nested(pow(X(), 2) + Y(), points).status == LimitStatus::Unknown,
        "limit_nested devolve status neutro (stub)");
  check(limit_multivariate(pow(X(), 2) + Y(), points).status == LimitStatus::Unknown,
        "limit_multivariate devolve status neutro (stub)");

  // Dominio da primitiva e Diagnostico de integracao.
  check(std::string(antiderivative_domain_name(AntiderivativeDomain::Real)) == "real",
        "dominio real tem nome proprio");

  // Stubs trigonometricos, polinomiais e conjuntos de regras permanecem identitarios/vazios.
  check(trig_factor(sin(X())) == sin(X()) && trig_to_exp(sin(X())) == sin(X()),
        "trig_factor e trig_to_exp devolvem a entrada (stub)");
  check(exp_to_trig(cos(X())) == cos(X()) && function_expand(gamma(X())) == gamma(X()),
        "exp_to_trig e function_expand (stub)");
  check(terms_list(pow(X(), 2)).empty() && polynomial_remainder(pow(X(), 2), X(), X()).is_null(),
        "terms_list e polynomial_remainder sem resultado (stub)");
  check(exponent(pow(X(), 4), X()).is_null(), "exponent sem resultado (stub)");
  check(denominator(X()) == X(), "denominator devolve a entrada (stub)");
  check(complex_rules().empty() && trigonometric_rules().empty() &&
            special_function_rules().empty(),
        "conjuntos de regras predefinidos continuam vazios");
}


// ---------------------------------------------------------------------------
// Contratos corrigidos na revisão da documentação
// ---------------------------------------------------------------------------

void test_latest_review_contracts() {
  group("contratos-do-ultimo-ciclo");

  // Ordem negativa é entrada inválida, não silêncio.
  bool threw = false;
  try {
    differentiate(pow(X(), 2), X(), -1);
  } catch (const std::domain_error&) {
    threw = true;
  }
  check(threw, "ordem negativa em differentiate lança domain_error");
  check(differentiate(pow(X(), 2), X(), 0) == pow(X(), 2), "ordem zero é identidade legítima");
  threw = false;
  try {
    derivative_of(symbol("f"), {-1});
  } catch (const std::domain_error&) {
    threw = true;
  }
  check(threw, "ordem negativa não vira integral silenciosamente");

  // Variável e ordem como Expression: derivação quanto a f(x) e ordem simbólica.
  const Expression composite = differentiate(pow(X(), 2), sin(X()));
  check(composite == pow(X(), 2), "variável pode ser expressão composta (stub)");
  const DiffVar symbolic_order = diff_var(X(), symbol("n"));
  check(symbolic_order.order == symbol("n") && diff_var(X()).order == number(1),
        "DiffVar aceita ordem simbólica e padrão 1");

  // Resultado estruturado sempre carrega motivo.
  check(limit(pow(X(), 2), limit_point(X(), number(0))).failure == FailureKind::NotSupported,
        "LimitResult reporta NotSupported");
  check(integrate(pow(X(), 2), X()).failure == FailureKind::NotSupported,
        "IntegrationResult reporta NotSupported");
  check(reduce_equations({cond_equal(X(), number(0))}, {X()}).failure == FailureKind::NotSupported,
        "ReductionResult reporta NotSupported");

  // Política de condições tem o quarto comportamento (recusar resultado condicional).
  check(std::string(condition_policy_name(ConditionPolicy::RejectConditional)) ==
            "reject-conditional",
        "GenerateConditions tem quatro comportamentos");

  // Caminho numérico expressa incerteza no tipo, não em ponto flutuante solto.
  const numeric::BoundedValue bracket = numeric::bracketed_root(cond_equal(X(), number(0)), X(),
                                                              number(1));
  check(!bracket.converged, "testemunha numérica nasce não convergida");
  check(bracket.lower.is_null() && bracket.upper.is_null(), "cotas ausentes enquanto stub");
  check(bracket.midpoint.is_null(), "sem expressão representativa enquanto stub");
  check(numeric::definite_integral(sin(X()), X(), number(0), number(1)).converged == false,
        "integral numérica isolada em solver/numeric.hpp");

  // ReductionResult: a forma lógica é Expression, e o stub se declara ausente.
  const ReductionResult reduction = reduce_equations({cond_equal(X(), number(0))}, {X()});
  check(!reduction.resolved(), "reduce não devolve afirmação lógica ainda");
  check(reduction.conditions.empty(), "sem condições geradas enquanto stub");

  // Os quatro comportamentos de ConditionPolicy têm nome diagnosticável distinto.
  const std::vector<std::pair<ConditionPolicy, const char*>> policies{
      {ConditionPolicy::Automatic, "automatic"},      {ConditionPolicy::Always, "always"},
      {ConditionPolicy::Never, "never"},             {ConditionPolicy::RejectConditional, "reject-conditional"}};
  bool policies_ok = true;
  for (const auto& policy : policies)
    if (std::string(condition_policy_name(policy.first)) != policy.second) policies_ok = false;
  check(policies_ok, "ConditionPolicy tem exatamente os quatro nomes esperados");
}

int main() {
  std::cout << "SymMath " << symmath_version() << " — teste de viabilidade da API\n";

  try {
    test_symbol_identity();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_arbitrary_precision_integer();
    test_rationals_as_literals();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_builders();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_functions();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_assumptions();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_stub_contract();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_structural();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_engine_and_status();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_purity();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_typed_representation();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_functions_and_composition();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_patterns();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_definitions();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_evaluation_semantics();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_functional_operations();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_apply_semantics();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_map_levels();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_part_addresses();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_simplify_options();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_feedback_contracts();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_pending_feedback_contracts();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_feedback_contract_details();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_calculus_surface();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_core_gaps();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_solver_surface();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_symbol_coverage();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  try {
    test_latest_review_contracts();
    test_known_limitations();
  } catch (const std::exception& e) {
    ++testing::checks(); ++testing::failures();
    std::cout << "  ERRO NAO ESPERADO em [" << testing::current_group() << "]: " << e.what() << "\n";
  }
  return testing::report("API viavel: contratos do esqueleto ok");
}
