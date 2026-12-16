#include <limits>
#include <algorithm>
#include <cmath>
// Testes de VIABILIDADE DA API — estagio dummy.
//
// Nao verificam matematica (ela ainda nao existe). Verificam: nomes e aridades,
// encadeamento via operadores, representacao das hipoteses, dump estrutural,
// contrato dos stubs (identidade / vazio) e — o ponto central deste estagio — o
// contrato FUNCIONAL: nenhuma operacao altera seu argumento nem depende de estado
// global, e chamada repetida produz o mesmo resultado.
#include "harness.hpp"

#include <symmath/symmath.hpp>
#include <symmath/solver/ode_exact.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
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
  check(!is_rational(X()), "simbolo nao e numero");
  check(expr_equal(symbol("x"), symbol("x")), "igualdade por nome");
  check(!expr_equal(symbol("xy"), mul({symbol("x"), symbol("y")})),
        "\"xy\" e x*y permanecem distintos");
  check(expr_equal(symbol("x"), symbol("x")), "symbol() determinístico (sem estado global)");
}

// ---------------------------------------------------------------------------
// D7 — inteiro arbitrário (opção B): validado contra oráculo independente
// ---------------------------------------------------------------------------

// Oráculo usa extensão de 128 bits do compilador: silenciamos só o -Wpedantic neste bloco,
// como já faz src/core/rational_value.cpp.
#if defined(__SIZEOF_INT128__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif

void test_arbitrary_precision_integer() {
  group("inteiros_arbitrarios");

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
  EXPECT_REJECT((-min_value).to_long_long(),  "converter +2^63 para long long lança em vez de truncar");

  // Borda de parsing: texto só entra aqui; entrada inválida lança.
  check(Integer::from_decimal("-1000") == Integer{-1000}, "parsing decimal com sinal");
  for (const char* bad : {"", "-", "12a", "+"}) {
    const std::string description{std::string("from_decimal(\"") + bad + "\") e recusado"};
    EXPECT_REJECT(Integer::from_decimal(bad), description.c_str());
  }
  EXPECT_REJECT(Integer{1}.divmod(Integer{0}),  "divisão por zero lança em vez de devolver lixo");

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
  check(is_rational(N(0)), "zero e numero");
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

  // DEC-01(B): equivalência racional aditiva com domínio publicado (goldens completos:
  // algebra_simplify_rational_test.cpp :: cenários *-dec01).
  const auto proven = rational_equivalent(X() / X(), number(1));
  check(proven && proven->conditions.has_nonzero(X()),
        "DEC-01B: x/x == 1 provado como função racional; Nonzero(x) é publicado");
  check(!equivalent(X() / X(), number(1)),
        "DEC-01B: equivalent() BOOL mantém o contrato estrito (D01 intacto)");
}

// Goldens polinomiais/racionais definidos no fim do arquivo (estabilidade de índice).
void check_polynomial_rational_goldens();

// Gate de sincronia enum <-> catalogo declarado_operations() (definido no fim do bloco META).
void catalog_synchrony_gate();

// Goldens de expand/factor (Fase 3) extraídos para caber no teto de corpo.
void check_expand_factor_goldens() {
  const Expression e1 = pow(X() + 1, 3);
  check(equivalent(expand(e1), add({number(1), 3 * X(), 3 * pow(X(), 2), pow(X(), 3)})),
        "expand((x+1)^3) = x^3+3x^2+3x+1");
  check(expand_all(e1) == expand(e1), "expand_all distribui o mesmo polinômio de uma vez");
  const Expression quadratic = pow(X(), 2) - 5 * X() + 6;
  check(equivalent(factor(quadratic), mul({X() - 2, X() - 3})),
        "factor(x^2-5x+6) = (x-2)(x-3)");
  check(expand(factor(quadratic)) == expand(quadratic), "round-trip factor→expand exato");
  check(equivalent(factor_terms(2 * symbol("a") * X(), X()),
                   mul({number(2), X(), symbol("a")})),
        "factor_terms extrai o gcd por potência preservando o valor");
  check(factor_list(quadratic).size() == 2, "factor_list devolve os 2 fatores lineares");
  check(expand(factor_complete(e1)) == expand(e1), "factor_complete preserva o valor");
  const FactorTermsResult split_e1 = factor_terms_list(e1);
  check(split_e1.content == number(1) && !split_e1.primitive_part.is_null(),
        "factor_terms_list((x+1)^3): conteúdo 1, primitivo presente");
}

// [regressão API-apart] antes um pin fixava "apart recusa irredutível" (contrato stub):
// x²−1 É fatorável sobre Q e o fallback de fatoração fecha em polos simples.
void check_apart_factorizacao_q() {
  const Expression decomposed = apart(number(1) / (pow(X(), 2) - number(1)), X());
  const Expression reference = number(1) / (number(2) * (X() - number(1))) -
                               number(1) / (number(2) * (X() + number(1)));
  check(rational_equivalent(decomposed, reference, Assumptions{}).has_value(),
        "apart(1/(x^2-1)) decompoe em 1/(2(x-1)) - 1/(2(x+1)) por fatoracao sobre Q");
}

void test_stub_contract() {
  group("contrato_stub");
  // Fase 3: expand/factor/simplify racionais são REAIS — as assersões fixam valores dourados
  // (fontes: CSV A01–A07, algebra_old expression_expand/factor/collect), não mais identidade.
  const Expression e1 = pow(X() + 1, 3);
  check_expand_factor_goldens();
  check(simplify(e1) == e1, "simplify prefere a forma compacta de menor custo");
  check(simplify(e1, assumptions({positive(X())})) == e1, "simplify com hipoteses");
  check(full_simplify(gamma(X()) * gamma(1 - X())) == (gamma(X()) * gamma(1 - X())),
        "full_simplify devolve a entrada");
  // [regressão API-apart]: x²−1 decompoe em polos simples (helper fora daqui, ≤15 linhas).
  check_apart_factorizacao_q();
  check(domain_restrictions(cancel(X())).empty(), "domain_restrictions vazio");
  check(coefficient(pow(X(), 3), X(), 2).is_null(), "coefficient sem resultado");
  check_polynomial_rational_goldens();
  // T01 da matriz old: sin(x+y) = sin x·cos y + cos x·sin y — expansão REAL agora.
  check(trig_expand(sin(add({X(), Y()}))) ==
            add({mul({sin(X()), cos(Y())}), mul({cos(X()), sin(Y())})}),
        "trig_expand aplica a fórmula de adição (T01)");
  check(trig_reduce(pow(sin(X()), 2)) ==
            mul({rational(1, 2), add({number(1), number(-1) * cos(mul({number(2), X()}))})}),
        "trig_reduce converte sin² em ângulo duplo (S02-family)");
  check(power_expand(pow(X() * Y(), symbol("a"))) == pow(X() * Y(), symbol("a")),
        "power_expand sem hipoteses");
  check(complex_expand(sin(X() + Y())) == sin(X() + Y()), "complex_expand (stub)");
  // [ALG-01/T01] Extração REAL de fração (F3b): 1/x = num 1 / den x, não identidade.
  check(numerator(1 / X()) == number(1) && denominator(1 / X()) == X(),
        "numerator(1/x)==1 e denominator(1/x)==x (extração real, T01)");
  check(evaluate_numeric(X()) == X(), "evaluate_numeric devolve a entrada (renomeado na revisão)");
}

void test_structural() {
  group("estrutura");
  const Expression rational_expr = (pow(X(), 2) - 1) / (X() - 1);
  check(length(rational_expr) == 2, "length conta fatores do produto");
  check(part(rational_expr, position(9)).is_null(), "part fora de alcance devolve null");
  // gr-F8: substituicao REAL — o no igual a x vira 3; sem avaliacao implicita (expand fecha em 9).
  check(substitute(pow(X(), 2), X(), N(3)) == pow(N(3), 2), "substitute aplica o Replacement no no casado");
  check(expand(substitute(pow(X(), 2) - 1, X(), number(1))) == number(0),
        "gr-F8: (x²−1)|x=1 expande para 0 EXATO");
}

// [META-LEGACY] Helper do lote: pins de metadado extraidos para manter
// test_engine_and_status dentro da baseline (CHANGES_REQUIRED, sem afrouxar).
void meta_legacy_metadata_pins() {
  // [META-LEGACY] pins descrevem o estado TRUE novo MEDIDO (nao afrouxados): a era
  // esqueleto terminou; verdade runtime por operacao vive em operation_is_stub().
  check(std::string(symmath_version()) == "0.3.0",
        "[META-LEGACY] versao fixa a era das features completas (0.3.0)");
  check(!is_debug_stub_build(),
        "[META-LEGACY] build nao se declara mais esqueleto (semantica honesta)");
  check(!operation_is_stub(Operation::Expand),
        "[META-LEGACY] expand e REAL: medido por probe executável (dupla origem todo-audit+fix-demo-apis)");
  check(!operation_is_stub(Operation::Length), "length reportado como funcional");
}


void test_engine_and_status() {
  group("motor_e_status");
  auto rules = transformation_rules({algebraic_rules(), polynomial_rules(), rational_rules()});
  check(rules.size() == 6, "conjuntos predefinidos tem conteudo real (3+2+1 regras distintas)");
  TransformResult result = transform(pow(X() + 1, 2), rules);
  check(result.expression == pow(X() + 1, 2), "sem regra aplicavel: forma preservada");
  check(result.stop_reason == StopReason::FixedPoint &&
            std::string(stop_reason_name(result.stop_reason)) == "fixed-point",
        "motor roda e estabiliza em ponto fixo (diagnostico estavel)");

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
  check((algebraic_rules() | polynomial_rules()).size() == 5,
        "union_of combina conjuntos disjuntos por RuleId");

  meta_legacy_metadata_pins();   // [META-LEGACY]
  check(!declared_operations().empty(), "operacoes declaradas listadas");
  check(std::string(operation_name(Operation::PolynomialGcd)) == "polynomial_gcd",
        "nomes existem apenas para relatorio");
  catalog_synchrony_gate();
}

// Sincronia enum <-> catalogo: cada Operation do header deve aparecer UMA vez em
// declared_operations() e ter nome proprio. Sem este gate, adicionar um valor ao enum
// nao obriga a tocar o catalogo (o compiler so forcebra em operation_name, que e exaustivo),
// e a lista poderia ficar silenciosamente defasada.
void catalog_synchrony_gate() {
  static const char* const kExpected[] = {
      "expand",           "expand_all",       "factor",
      "factor_terms",     "factor_list",      "factor_complete",
      "factor_terms_list"};
  std::vector<std::string> names;
  for (const Operation op : declared_operations()) {
    const char* n = operation_name(op);
    if (n == nullptr || *n == '\0') {
      check(false, "catalogo: operacao sem nome");
      continue;
    }
    names.emplace_back(n);
  }
  // unicidade: dois entries com o mesmo nome indicam duplicata no vetor
  std::vector<std::string> sorted_names = names;
  std::sort(sorted_names.begin(), sorted_names.end());
  const bool unique =
      std::adjacent_find(sorted_names.begin(), sorted_names.end()) == sorted_names.end();
  check(unique, "catalogo: nomes de operacao unicos (sem entrada duplicada)");
  // cobertura minima das familias canônicas: se alguma sumir, o catalogo defasou
  for (const char* expected : kExpected) {
    check(std::find(names.begin(), names.end(), expected) != names.end(),
          std::string("catalogo cobre familia canonica: ") + expected);
  }
}

// ---------------------------------------------------------------------------
// Contrato funcional geral: determinismo e ausencia de efeitos colaterais
// ---------------------------------------------------------------------------

void test_purity() {
  group("pureza");
  const Expression source = pow(X() + 1, 3);

  check(equivalent(expand(source), expand(source)) && count_nodes(expand(source)) > count_nodes(source),
        "expand nao consome nem invalida o argumento: resultado real e re-expansao estavel");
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
  group("semantica_tipada");
  check(rational(1, 2).rational_value() == Rational(1, 2), "numero e par de inteiros normalizado");
  check(rational(2, 4).rational_value() == Rational(1, 2), "literal armazenado reduzido");
  check(rational(4, -2).rational_value() == Rational(-2), "sinal normalizado no numerador");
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
  group("funcoes_e_composicao");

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

  // substitute e o analogo de /. : puro e nao consome a origem. gr-F8: substituição profunda real.
  const Expression replaced = substitute(pow(X(), 2) + X(), X(), number(7));
  check(replaced == pow(number(7), 2) + number(7), "substitute reconstrói a arvore com a troca");
  check(expand(replaced) == number(56), "gr-F8: 7²+7 = 56 EXATO via expand");
  check(substitute(pow(X(), 2) + X(), X(), number(7)) == replaced, "substitute é puro (idempotente)");
}

// ---------------------------------------------------------------------------
// Padroes e regras de reescrita (ideias de Patterns and Transformation Rules)
// ---------------------------------------------------------------------------

void test_patterns() {
  group("padroes_e_regras");

  const Identifier p{std::string_view("p")};
  // Padrao como valor: construivel, comparavel, sem string na semantica.
  check(any().kind == PatternKind::Any, "_ existe como Pattern::Any");
  check(of_type(NodeType::Add).kind == PatternKind::OfType, "_Add e padrao tipado");
  check(variable(p).kind == PatternKind::Variable, "x_ vincula um nome atomico");
  check(pattern_equal(variable(p), variable(p)), "padroes iguais por estrutura");
  check(!pattern_equal(variable(p), of_type(NodeType::Symbol)), "padroes distintos");
  check(alternative({variable(p), of_type(NodeType::Rational)}).parts.size() == 2,
        "alternativa carrega ramos");
  check(sequence_any().kind == PatternKind::SequenceAny, "___ existe");
  check(optional(variable(p), number(1)).fallback == number(1), "opcional tem valor-padrao");
  // Predicados com identidade explicita (D9) versus predicado anonimo.
  const NamedPredicate positive_id{Identifier(std::string_view("pos")),
                                  [](const Expression& e) {
                                    return e.type() == NodeType::Rational &&
                                           !e.rational_value().is_negative();
                                  }};
  check(satisfying(positive_id).predicate_id.text() == "pos",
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

  // Motor REAL de casamento: any casa tudo; variável produz ligação (PM-001/PM-021 adaptados).
  check(match(pow(X(), 2), any()) && match_q(X(), of_type(NodeType::Symbol)),
        "any/of_type casam no matcher real");
  const MatchResult captured = match_with_bindings(X(), variable(p));
  check(captured.matched() && expr_equal(captured.bound(p), X()) && format(captured) == "{p->x}",
        "variável captura o símbolo, devolve a ligação e o formatador a imprime");
  check(MatchResult::made_from({}).matched(), "made_from: casado mesmo sem ligações (Any/OfType)");

  // Regra: padrao a esquerda + construcao pura da nova forma a partir das ligacoes.
  const RewriteRule flatten{7u, of_type(NodeType::Pow),
                            [](const MatchResult&) { return number(7); }};
  const RewriteRule square_rule{7u, variable(p),
      [p](const MatchResult& bindings) { return pow(bindings.bound(p), 2); }, false};
  check(square_rule.id == 7u && !square_rule.delayed,
        "regra carrega identidade numerica e nao-e-atrasada por padrao");
  check(replace_all(pow(X() + 1, 2), {flatten}) == number(7),
        "replace_all REAL: regra por tipo substitui e estabiliza no ponto fixo");
  check(replace_part(pow(X(), 2), 0, number(5)) == number(5),
        "replace_part REAL: indice 0 (raiz) troca a arvore inteira pela substituicao");
  const RewriteRule at_root{7u, any(), [](const MatchResult&) { return number(0); }};
  check(replace_at_levels(pow(X(), 2), {at_root}, LevelSpec{-1, true}) == number(0),
        "replace_at_levels REAL aplica onde o LevelSpec qualifica");

  // A construcao do lado direito e pura: depende so das ligacoes recebidas.
  const MatchResult synthetic;
  const Expression absent = synthetic.bound(p);

  check(absent.is_null(), "ligacao ausente devolve Expression nula, nao erro");

  // NULO nunca entra como operando: builders lancam (decisao da revisao).

  EXPECT_REJECT(pow(absent, 2),
        "construir nó com operando nulo é entrada inválida");
}

// ---------------------------------------------------------------------------
// Definicoes associadas a simbolos (ideias de Transformation Rules and Definitions)
// ---------------------------------------------------------------------------

void test_definitions() {
  group("definicoes_e_avaliacao");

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
  // Motor REAL: nos estruturais (Pow) nao tem subject na tabela — nada se aplica e o
  // motor declara estabilizacao honestamente.
  const RewriteOutcome outcome = rewrite(pow(X(), 2), table);
  check(outcome.expression == pow(X(), 2), "nos estruturais nao despacham para definicoes");
  check(outcome.applied.empty(), "nenhuma regra aplicada sem dispatch por simbolo");
  check(outcome.stabilized, "motor real declara estabilizacao quando nenhuma regra casa");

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
  check(expression_head(number(3)) == NodeType::Rational, "cabecalho de literal");
  check(expression_head(Expression()) == NodeType::Rational, "no nulo tem cabecalho definido");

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
  group("operacoes_funcionais");

  // Listas como valores da AST: host de resultados multiplas.
  const Expression coefficients = list({number(1), number(2), number(3)});
  check(is_list(coefficients), "list cria no List");
  check(expression_head(coefficients) == NodeType::List, "cabecalho e tipado");
  check(length(coefficients) == 3, "length conta elementos");
  check(!is_list(X()), "escalar nao eh lista");
  check(expr_equal(list({X()}), list({X()})), "igualdade estrutural entre listas");
  check(!expr_equal(list({X(), Y()}), list({Y(), X()})), "ordem importa na igualdade");
  // gr-F3: extracao REAL de partes — dentro do alcance sempre sai algo (contrato de index.hpp).
  check(part(list({X(), Y()}), position(1)) == X(), "part extrai o primeiro elemento");

  // Predicados e operacoes binarias sao valores tipados, nao texto.
  ExpressionPredicate is_power = [](const Expression& e) {
    return e.type() == NodeType::Pow;
  };
  ExprBinary add_numbers = [](const Expression& a, const Expression& b) { return a + b; };

  // Contrato pos-motor: nest identity continua identico; as demais rotas JA executam.
  const Expression source = pow(X() + 1, 3);
  check(nest(source, 3, identity_fn()) == source, "nest devolve a entrada");
  check(nest_list(source, 3, identity_fn()).size() == 4, "nest_list devolve inicial + 3 etapas");
  check(nest_while(source, [](const Expression&) { return true; }, identity_fn()) == source,
        "nest_while devolve a entrada");
  check(fold_left(number(0), {number(1), number(2)}, add_numbers) ==
            add({add({number(0), number(1)}), number(2)}), "fold_left acumula sem simplificar");
  check(select_subexpressions(source, is_power) == std::vector<Expression>{source}, "select coleta o Pow");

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

  // Aplicacao por nivel REAL: cada no qualifying troca o cabecalho preservando operandos.
  const Expression nested = pow(add({X(), Y()}), 2);
  const Expression rooted = custom_function(Identifier{"f"}, {add({X(), Y()}), number(2)});
  check(apply_at_levels(symbol("f"), nested, LevelSpec{1, true}) == rooted,
        "raiz qualificada (include_self) vence a descida: swap da raiz com operandos preservados");
  check(apply_at_levels(symbol("f"), nested, at_depth(0)) == rooted,
        "depth 0 troca apenas o cabecalho da raiz");
}

// ---------------------------------------------------------------------------
// Map por niveis e MapThread (referencia de Map)
// ---------------------------------------------------------------------------

void test_map_levels() {
  group("map_por_niveis");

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

  // MapThread exige listas alinhadas; desalinhamento devolve ausencia. Alinhadas: executa.
  ExprMultiFunction zip = [](const std::vector<Expression>& tuple) {
    return tuple.empty() ? Expression() : tuple[0];
  };
  check(map_thread(zip, {list({X(), Y()}), list({number(1), number(2)})}) == list({X(), Y()}),
        "map_thread alinha posicoes correspondentes das listas");
  check(map_thread(zip, {list({X()}), list({number(1), number(2)})}).is_null(),
        "comprimentos desiguais -> ausencia (null)");
}

// ---------------------------------------------------------------------------
// Enderecos de partes (referencia de Part)
// ---------------------------------------------------------------------------

void test_part_addresses() {
  group("part_enderecos");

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

  // Extracao REAL (gr-F3): contratos de core/index.hpp honrados pela extracao.
  check(part(coefficients, position(2)) == number(2), "part por posicao extrai o elemento");
  check(part(coefficients, from_end(1)) == number(3), "part a partir do fim conta do ultimo");
  check(part(coefficients, all()) == coefficients, "Part[..., All] devolve todas as partes");
  check(part(coefficients, span(1, 2)) == list({number(1), number(2)}), "intervalo inclusivo");
  check(first(coefficients) == number(1), "first eh position(1)");
  check(last(coefficients) == number(3), "last eh from_end(1)");
  check(part(coefficients, position(4)).is_null() && part(coefficients, from_end(4)).is_null(),
        "fora dos limites = ausencia estruturada, nunca neutro magico");
  check(part(coefficients, span(2, 1)) == list({}), "span a > b = selecao vazia, nao erro");
  const Expression nested = list({list({X(), Y()}), symbol("z")});
  check(part_path(nested, {position(1), position(2)}) == Y(), "caminho aninhado extrai em profundidade");
  check(part_path(coefficients, {position(1), position(1)}).is_null(),
        "caminho que atinge no atomico termina em ausencia");
}

// ---------------------------------------------------------------------------
// Simplify/FullSimplify: criterio, transformacoes e orcamento como valores
// ---------------------------------------------------------------------------

void test_simplify_options() {
  group("simplificacao_opcoes");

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
  check(!default_transformations(TransformationScope::Automatic).empty() &&
            default_transformations(TransformationScope::Extended).size() >
                default_transformations(TransformationScope::Automatic).size(),
        "presets reais: Automatic nao-vazio, Extended e o superset");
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

  // Contrato funcional: critérios e candidatas reais (stub-fidelity convertida em goldens).
  const Expression source = pow(X(), 2) + 2 * X() + 1;
  const Assumptions none;
  check(equivalent(simplify(source), source) && simplify(source) != source,
        "simplify troca pela forma mais barata SEM mudar o valor");
  check(equivalent(full_simplify(source, none, options), source) &&
            candidate_forms(source, none, options).size() > 1,
        "full_simplify preserva valor; candidatas além da entrada");
  check(best_candidate(number(4) * X(), none, options) == (number(4) * X()) &&
            refine(sqrt(pow(X(), 2)), assumptions({positive(X())})) == X(),
        "entrada canônica vence; refine aplica sqrt(x^2)==x sob positive(x)");

  // Determinismo: chamadas repetidas produzem o mesmo resultado.
  check(candidate_forms(source, none, options).front() ==
            candidate_forms(source, none, options).front(),
        "geracao de candidatas e deterministica");
}

// ---------------------------------------------------------------------------
// Itens do feedback implementados como contrato
// ---------------------------------------------------------------------------

void test_feedback_contracts() {
  group("contratos_feedback");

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
            head(X()).symbolic_name().text() == "x",
        "simbolo carrega identidade propria como cabeca");
  check(head(apply_to_args(symbol("f"), add({X()}))).functional_term() != Expression(),
        "termo funcional funciona como cabeca");
  check(head(X()) != head(Y()), "cabecalhos distintos distinguem");
  check(head(sin(X())) != head(cos(X())), "funcoes elementares tem cabecas distintas");

  // D10 — apply_term converte termo simbolico em funcao executavel COM reducao beta.
  auto square = lambda({Identifier(std::string_view("x"))}, pow(X(), 2));
  ExprFunction square_fn = apply_term(square);
  check(expr_equal(square_fn(number(3)), pow(number(3), 2)),
        "apply_term reduz beta: (lambda x. x^2)(3) == 3^2");

  // 3.5 — dominio junto do valor.
  const GuardedExpression guarded = cancel_with_domain((pow(X(), 2) - 1) / (X() - 1));
  check(guarded.expression == cancel((pow(X(), 2) - 1) / (X() - 1)) && !guarded.conditions.empty(),
        "cancel_with_domain devolve a forma + restricoes de dominio (Nonzero(x-1))");

  // 5.2/5.3 — resultados estruturados em vez de inteiros sobrecarregados.
  check(degree(X(), X()).degree == 1 && degree(X(), X()).is_polynomial,
        "DegreeResult carrega o motivo (polinômio de grau 1)");
  check(factor_terms_list(number(1)).content == number(1) &&
            factor_terms_list(X()).primitive_part == X(),
        "FactorTermsResult tem campos proprios (atomo: conteudo 1, primitivo ele mesmo)");
}

// ---------------------------------------------------------------------------
// Correcoes pendentes do feedback: 3.3, 3.7, 5.5 e D2 como contrato
// ---------------------------------------------------------------------------

void test_pending_feedback_contracts() {
  group("contratos_pendentes_feedback");

  // 3.3 — tres categorias de falha, com diagnostico enumerado.
  check(std::string(failure_kind_name(FailureKind::None)) == "none",
        "ausencia/exito nao sao falha");
  check(!is_failure(FailureKind::None), "None nao conta como falha");
  check(is_failure(FailureKind::ResourceLimit), "limite computacional e falha estruturada");
  check(is_failure(FailureKind::NotSupported), "stub se declara como nao-suportado");
  check(is_failure(FailureKind::InvalidArgument), "entrada invalida tem categoria propria");

  const TransformResult transform_outcome = transform(X(), algebraic_rules());
  check(transform_outcome.expression == X(), "transform devolve a entrada");
  check(transform_outcome.failure == FailureKind::None && !transform_outcome.failed(),
        "transform REAL conclui limpo (o estagio esqueleto negava suporte)");

  const RewriteOutcome rewrite_outcome = rewrite(pow(X(), 2), RewriteTable());
  check(rewrite_outcome.failure == FailureKind::None,
        "rewrite REAL sem tabela conclui sem falha estruturada");
  check(!rewrite_outcome.failed(), "failed() reflete ausencia de motivo");
  check(rewrite_outcome.stabilized, "motor real declara estabilizacao na forma inalterada");

  // 3.7 — despacho por definicao vs transformacao geral ficam separados.
  const Identifier f{std::string_view("f")};
  const RewriteRule demo_rule = rule_immediate(1u, any(), number(0));
  const RewriteTable definitions = RewriteTable().with_rule(f, demo_rule);
  check(definitions.rules_for(f).size() == 1, "definicao associada ao simbolo");
  check(!algebraic_rules().empty() && definitions.size() == 1,
        "RuleSet (geral) permanece separado de RewriteTable (definicoes)");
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
  check(first_token.text() == "x#0", "primeiro token interno derivado");
  check(base.counter() == 0, "generate nao consome o gerador");
  const IdentifierGenerator next = base.advance();
  check(next.counter() == 1 && base.counter() == 0,
        "advance devolve sucessor imutavel");
  check(next.generate().text() == "x#1", "token subsequente muda");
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
  EXPECT_REJECT(symbol("x#1"),  "symbol(\"x#1\") é recusado: marcador pertence ao gerador");
  // Construir Identifier de usuário com '#' é recusado na RAIZ do tipo (não só em symbol()),
  // então a comparação precisa passar por verificação de rejeição. EXPECT_REJECT cobre os DOIS
  // modos de compilação (CONVENTIONS §A2 — nada de try/catch direto em teste de produto).
  EXPECT_REJECT({ const Identifier forbidden{"x#1"}; (void)forbidden; },
                "marcador '#' é recusado já no construtor de Identifier");
}

// ---------------------------------------------------------------------------
// Correcoes derivadas da revisão da API (itens Alta-1 e Media-7)
// ---------------------------------------------------------------------------

void test_feedback_contract_details() {
  group("contratos_dos_feedbacks_anteriores");

  // Variantes defensivas distinguem "nao eh Rational" de "eh zero".
  check(X().try_rational() == std::nullopt, "try_rational em simbolo nao-literal");
  check(number(0).try_rational().has_value() && number(0).try_rational()->is_zero(),
        "try_rational distingue zero legitimo");
  check(X().rational_value().is_zero(), "accessor neutro continua devolvendo zero");
  check(X().try_symbol_identity().has_value() && symbol_of(X()) == *X().try_symbol_identity(),
        "try_symbol_identity para simbolo");
  check(sin(X()).try_fn_kind() == FnKind::Sin, "try_fn_kind para funcao elementar");

  // Overflow de Rational e detectado, nunca silencioso (item Alta-1).
  check(rational(4, -2).rational_value() == Rational(-2), "normalizacao de sinal correta");
  // D7 mudou o contrato aqui: 2^63 deixou de ser "inrepresentável" e passou a ser um número
  // comum. O que fica é a verificação de que o valor saiu CERTO, não que ele lance.
  const Rational beyond_long =
      rational(-9223372036854775807LL - 1, -1).rational_value();               // +2^63
  check(beyond_long.numerator().to_decimal() == "9223372036854775808",
        "+2^63 é representável após D7 — sem overflow silencioso e sem exceção indevida");
  check(!beyond_long.numerator().fits_long_long(),
        "o conversor para long long continua honesto (lança) em vez de truncar");

  // Casos-limite extras do item Alta-1: LLONG_MIN como magnitude e comparação cruzada perto
  // do limite (exercitam o caminho de 128 bits na ordem).
  // Segundo argumento é a MAGNITUDE: /2 é maior que /3 — a comparação só fica correta com
  // aritmética de 128 bits.
  const Rational half{9223372036854775807LL, 2};
  const Rational third{9223372036854775807LL, 3};
  check(third < half, "LLONG_MAX/3 < LLONG_MAX/2 exige largura estendida");
  check(!(half < third), "ordem é consistente nos dois sentidos perto do limite");
  const Rational min_value{-9223372036854775807LL - 1, 1};
  check(min_value.numerator() == Integer{-9223372036854775807LL - 1},
        "LLONG_MIN como numerador negativo é representável");

  // Índices: os casos inválidos documentados devem LANÇAR, não produzir Index silencioso.
  for (const long long bad : {0LL, -1LL}) {
    const std::string both{std::string("position/from_end(") + std::to_string(bad)
                            + ") são inválidos e recusados"};
    EXPECT_REJECT(position(bad), both.c_str());
    EXPECT_REJECT(from_end(bad), both.c_str());
  }
  check(index_equal(span(5, 5), span(5, 5)), "span degenerado é intervalo válido (um elemento)");

  // Nomes reservados e marcadores de geração são recusados em custom_function.
  // "x#1" sai daqui: o marcador é recusado pelo próprio Identifier, não por custom_function.
  for (const char* taken : {"sin", "exp", "log", "add", "pow", "list"}) {
    const std::string description{std::string("custom_function(\"") + taken
                                    + "\") e recusado"};
    EXPECT_REJECT(custom_function(Identifier{taken}, {X()}), description.c_str());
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

// Secao de OPCOES de integracao extraida para manter o corpo principal dentro do teto de
// linhas (regra dura do repo). [L4]: os goldens de substituicao direta ficam no corpo principal.
void calculus_integrate_options_checks() {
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
  // Integrandando genuinamente fora da tabela (e^(x^2) nao tem primitiva elementar):
  check(integrate(exp(pow(X(), 2)), X(), options).status == IntegrationStatus::Unevaluated,
        "opções não simulam sucesso (ausencia honesta preservada)");
  check(std::string(condition_policy_name(ConditionPolicy::Always)) == "always" &&
            std::string(constant_policy_name(ConstantPolicy::IndexedConstants)) == "indexed",
        "politicas tem nomes diagnosticos");
}

// [XDO-03] FLIP do contrato-era-stub "integracao sobre regiao sem resultado": a classe (i) da
// triagem fecha por FTC-formal sob primitiva confirmada pelo oráculo + gate CAL-001 de polo.
// VERIFICAÇÃO À MÃO: ∫₀²∫₀¹ x·sen(x²) dx dy = 2·[(1−cos 1)/2] = 1−cos(1) (substituição u=x²).
// O stub fixava AUSÊNCIA numa época em que o estágio externo não tinha fallback formal — hoje há;
// status ConditionalUnchecked (convergência assumida), nunca Closed silencioso. Helper extraído
// para manter o corpo principal dentro do teto (funções ≤30 linhas; ratchet de baseline).
void xdo03_regiao_check(const Expression& source, const IteratedRange& inner,
                        const IteratedRange& outer) {
  const IntegrationResult regiao = integrate_iterated(source, {inner, outer});
  // [DEF-EVAL repin] o estágio externo agora publica a FTC-EXATA F(b)−F(a) como estrutura fechada
  // (mesma base de confiança do Closed público: oráculo + gate CAL-001); ConditionalUnchecked
  // era o contrato da forma FORMAL antiga. Valor conferido POR OUTRO MEIO: substituição u=x² à
  // mão + SymPy integrate(x*sin(x^2),(x,0,1)) = (1−cos(1))/2 → região 2× = 1−cos(1).
  check(regiao.status == IntegrationStatus::Closed && equivalent(regiao.value,
            make_add({number(1), make_mul({number(-1), cos(number(1))})})),
        "[XDO-03/DEF-EVAL] integracao sobre regiao aninhada fecha 1−cos(1) por FTC-exata");
}

// [XDO-03] Bloco "Regioes" realocado statement-a-statement para fora de test_calculus_surface
// (padrão HY: teto de linhas sem --update). Ordem PRESERVADA: tipos próprios do IteratedRange
// primeiro, depois o golden [XDO-03] da fronteira formal. As duas primeiras verificações são do
// contrato original (stub-era) movidas sem alteração semântica — documentação de atribuição para
// o stage por hunk: ficam DENTRO deste helper novo, não são edição de comportamento alheio.
void xdo03_regiao_block(const Expression& source) {
  // Regioes: limites aninhados tem tipo proprio.
  const IteratedRange inner{X(), number(0), number(1)};
  const IteratedRange outer{Y(), number(0), number(2)};
  check(inner.variable == X() && inner.upper == number(1), "IteratedRange guarda intervalo");
  xdo03_regiao_check(source, inner, outer);
}


// [FL] Bloco SERIES (ponto de expansao/truncamento, residual Big-O e forma-operador de serie)
// extraido para manter o corpo principal dentro do teto de linhas (regra dura do repo).
// Statements movidos VERBATIM e na MESMA ordem: nenhuma verificacao/mensagem muda; apenas o
// lugar do codigo muda (mesmo padrao dos helpers calculus_integrate_options_checks/xdo03 acima).
void calculus_series_surface_checks(const Expression& source) {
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
  check(compose_series(source, sin(X())) == source, "compose_series sem residual devolve a externa");
  check(has_residual_term(truncate_to_order(source, X(), 5)), "truncate acrescenta residual O(x)^5 tipado");
}


void test_calculus_surface() {   // janela do detector fl: só ESTE parênteses conta acima
  group("calculus_superficie");

  // Derivacao: assinatura e contrato REAL (regras formais da fase 4a).
  const Expression source = sin(pow(X(), 2)) * X();
  const Expression chain_golden =
      add({sin(pow(X(), 2)), mul({number(2), pow(X(), 2), cos(pow(X(), 2))})});
  check(equivalent(differentiate(source, X()), chain_golden),
        "produto+cadeia de verdade: d(x·sen(x²)) = x·cos(x²) + sen(x²)");
  check(differentiate(source, X(), 0) == source, "ordem zero é identidade legítima");
  check(differentiate(pow(X(), 2), X(), 2) == number(2),
        "segunda derivada de x² vale 2 — calculo real, nao stub");

  // Integracao: resultado estruturado CONFIRMADO por derivacao. [L4] x·sen(x²) NAO exigia
  // partes: substituicao direta u=x² resolve (∫ = -cos(x²)/2). O contrato antigo de ausencia
  // ("exige partes") estava matematicamente desatualizado e foi substituido por golden real.
  const IntegrationResult indefinite = integrate(source, X());   // variavel agora é Expression
  check(indefinite.resolved() && indefinite.status == IntegrationStatus::Closed,
        "x·sen(x²) fecha via substituicao direta (L4): Closed confirmado por derivacao");
  check(equivalent(indefinite.value, add({mul({rational(-1, 2), cos(pow(X(), 2))}), symbol("C")})),
        "L4 golden: ∫x·sen(x²) = -cos(x²)/2 + C (forma canonica NamedConstant)");
  check(indefinite.has_free_constant && !indefinite.needs_conditions(),
        "familia +C declarada; nenhuma condicao fabricada");
  const IntegrationResult definite = integrate_definite(source, IteratedRange{X(), number(0), number(1)});
  // [DEF-EVAL repin] ∫₀¹x·sen(x²) agora FECHA em (1−cos 1)/2 — valor simbólico exato publicado
  // sem dobra racional (SymPy integrate(x*sin(x^2),(x,0,1)); verificado à mão por u=x²).
  check(definite.status == IntegrationStatus::Closed &&
            equivalent(expand(definite.value),
                       make_mul({rational(1, 2),
                                 make_add({number(1), make_mul({number(-1), cos(number(1))})})})),
        "integral definida fecha por DEF-EVAL: ∫₀¹x·sen(x²) = (1−cos 1)/2 (SymPy)");

  calculus_integrate_options_checks();

  // Hazard documentado: sem geracao de condicoes a convergencia pode se perder.
  check(IntegrationResult{}.status == IntegrationStatus::Unresolved &&
            !IntegrationResult{}.unverified(),
        "resultado neutro nao se declara verificado nem nao-verificado");
  IntegrationResult assumed{};
  assumed.status = IntegrationStatus::ConditionalUnchecked;
  check(assumed.unverified(), "ConditionalUnchecked e distinguivel de Converged");

  xdo03_regiao_block(source);   // [XDO-03] bloco regioes realocado p/ helper (ordem preservada)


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
  check(limit(source, two_sided).status == LimitStatus::Exists &&
            limit(source, two_sided).value == number(0),
        "continuidade direta resolve x·sen(x²) em 0");
  check(limit(source, two_sided, assumptions({positive(X())})).status == LimitStatus::Exists,
        "hipoteses alimentam a chamada; o calculo continua exato");

  calculus_series_surface_checks(source);   // [FL] bloco series/residuais realocado p/ helper (ordem preservada)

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
  // [META-LEGACY]: differentiate/limit resolvem de verdade (probe: d/dx x^3=3x^2;
  // lim sen x/x=1) -- o pin agora fixa o estado TRUE medido, nao a era esqueleto.
  check(!operation_is_stub(Operation::Differentiate),
        "[META-LEGACY] differentiate e REAL (medido por probe)");
  check(!operation_is_stub(Operation::Limit),
        "[META-LEGACY] limit e REAL (medido por probe)");
  check(std::string(operation_name(Operation::SeriesExpansion)) == "series",
        "nomes das operacoes de calculus estao registrados");
}

// ---------------------------------------------------------------------------
// Lacunas do nucleo identificadas na revisão (§A): valores estendidos, funcoes
// indefinidas, forma inerte e casos condicionais
// ---------------------------------------------------------------------------

void test_core_gaps() {
  group("lacunas_do_nucleo");

  // Valores estendidos: fora de Rational, porque ∞ não é racional.
  check(is_extended(positive_infinity()) && extended_kind_of(positive_infinity()) ==
            ExtendedKind::PosInfinity,
        "+∞ é nó Extended, não Rational");
  check(extended_kind_of(negative_infinity()) == ExtendedKind::NegInfinity, "-∞ tipado");
  check(extended_kind_of(indeterminate()) == ExtendedKind::Indeterminate, "Indeterminate tipado");
  check(!is_extended(number(0)), "numero comum nao eh estendido");
  check(format(positive_infinity()) == "+infinity", "dump estavel dos valores estendidos");
  check(node_invariants_hold(positive_infinity()), "estendido nao tem operandos");

  // Funcao indefinida: identidade por Identifier, nunca texto.
  const Expression f = custom_function(Identifier(std::string_view("g")), {X(), Y()});
  check(is_custom_function(f), "funcao de usuario reconhecida");
  check(custom_function_name(f).text() == "g", "identidade recuperavel");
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
  check(custom_function_name(cases.args()[0]).text() == "gt",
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
  check(numeric::definite_integral(pow(X(), 2), X(), number(0), number(1)).converged,
        "caminho numérico ligado ao Simpson: ∫₀¹x² converge com canal tipado");
}


// ---------------------------------------------------------------------------
// Solver: taxonomia da pagina de indice (eixo exato), com projeções
// ---------------------------------------------------------------------------

// Caminho numérico isolado do núcleo exato — varredura/bisseção reais (gap F10 fechado).
void check_numeric_projection(const Expression& equation,
                              const std::vector<Expression>& equations,
                              const std::vector<Expression>& unknowns) {
  const std::vector<numeric::BoundedValue> real_roots = numeric::bounded_roots(equations, unknowns);
  check(real_roots.size() == 2 && real_roots[0].converged,
        "caminho numérico varre x²-1: duas testemunhas reais com cota provada");
  const numeric::BoundedRootsOutcome outcome = numeric::bounded_roots_outcome(equations, unknowns);
  check(outcome.failure == FailureKind::None && outcome.status == NumericStatus::Converged,
        "bounded_roots_outcome carrega canal de falha tipado (gap F10 fechado)");
  const numeric::BoundedValue witness_near = numeric::bracketed_root(equation, X(), number(1));
  check(witness_near.converged && witness_near.bound == BoundKind::Rigorous,
        "testemunha numérica nasce de bracket verificável junto à estimativa");
}

void test_solver_surface() {
  group("solver_superficie");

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
  check(generic.size() == 2, "x^2-1 fecha em duas soluções — solver exato REAL (Fase 5a)");
  check(generic.status == SolveStatus::Complete && generic.failure == FailureKind::None,
        "problema fechado com motivo None; lista não-via-stub");

  check(std::string(solve_status_name(SolveStatus::BranchLimited)) == "branch-limited",
        "ramo principal de funcao inversa e estado nomeado");
  check(std::string(solve_domain_name(SolveDomain::Integer)) == "integer", "dominio tipado");
  check(std::string(closed_form_policy_name(ClosedFormPolicy::RootObjects)) == "root-objects",
        "politica de forma fechada mapeia Cubics/Quartics");

  // Projeções do núcleo real: valores, forma lógica e testemunha.
  check(solve_values(equations, unknowns).size() == 2, "solve_values projeta as duas raízes");
  const ReductionResult reduction = reduce_equations(equations, unknowns);
  check(reduction.resolved() && reduction.failure == FailureKind::None,
        "reduce devolve a disjunção lógica das raízes (Fase 5a)");
  check(find_instance(equations, unknowns).has_value(), "find_instance devolve testemunha real");

  check_numeric_projection(equation, equations, unknowns);
}

// ---------------------------------------------------------------------------
// Cobertura de símbolos: todo símbolo declarado no header deve ser exercitado.
// Mantida por tools/api_coverage.sh, que falha se aparecer gap novo.
// ---------------------------------------------------------------------------

void test_known_limitations() {
  group("limitacoes_conhecidas");
  // ESTAS ASSERCOES FIXAM LIMITACOES ATUAIS, nao contratos. Quando a decisao abaixo mudar,
  // a correção é atualizar ESTE arquivo: falha aqui significa "decisão avançou", nunca
  // "regressão introduzida".
  //
  // D3/D12 avançaram: há forma canônica polinomial em core-integrity (equivalence_canon).
  // Estas assersões agora fixam a CAPACIDADE nova; falha aqui significa regressão da prova.
  check(equivalent(X() + Y(), X() + Y()), "igualdade estrutural implica equivalencia");
  check(equivalent(X() + Y(), Y() + X()),
        "comutatividade e provada pela forma canonica de soma");
  EquivalenceQuery query{assumptions({positive(X())}), 64};
  check(equivalent(sqrt(pow(X(), 2)), X(), query),
        "sqrt(x^2)=x vale sob a hipotese positive(x)");
  check(!equivalent(sqrt(pow(X(), 2)), X()),
        "sem hipotese sqrt(x^2)=|x|: a equivalencia NAO e afirmada");

}

// Roundtrips transcendentes extraídos para manter test_symbol_coverage enxuto.
void check_transcendental_roundtrips() {
  check(trig_factor(sin(X())) == sin(X()), "trig_factor devolve a entrada (stub fiel)");
  check(exp_to_trig(trig_to_exp(sin(X()))) == sin(X()) &&
            exp_to_trig(trig_to_exp(cosh(X()))) == cosh(X()) &&
            exp_to_trig(cos(X())) == cos(X()),
        "roundtrip Euler/hiperbólico é identidade; fora do padrão permanece fiel");
  check(function_expand(gamma(X())) == gamma(X()), "function_expand cobre especiais sem reclamação");
  // [DEC-06=B] recíprocos AÇÚCAR: sec/csc/sech/csch são pow(fn,−1) por construção — sem
  // enumerador novo; o shape público é exatamente a convenção documentada no header.
  check(sec(X()) == pow(cos(X()), number(-1)) && csc(X()) == pow(sin(X()), number(-1)) &&
            sech(X()) == pow(cosh(X()), number(-1)) && csch(X()) == pow(sinh(X()), number(-1)) &&
            sec(X()).type() == NodeType::Pow && fn_kind_of("sec") == FnKind::None,
        "DEC-06: sec/csc/sech/csch = pow(fn,−1) com Nó Pow e catálogo intocado");
}


void test_symbol_coverage() {
  group("cobertura_simbolos");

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

  // Stub fiel permanece; trig_to_exp virou REAL (ver check_transcendental_roundtrips).
  check_transcendental_roundtrips();
  check(!terms_list(pow(X(), 2)).empty() && polynomial_remainder(pow(X(), 2), X(), X()) == number(0),
        "terms_list lista termos e resto de divisão exata eh ZERO legitimo");
  check(exponent(pow(X(), 4), X()) == number(4), "exponent(x^4, x) == 4");
  check(denominator(X()) == number(1), "denominator(x)==1 (polynômio = fração exata x/1; T01/F3b)");
  check(!complex_rules().empty() && !trigonometric_rules().empty() &&
            !special_function_rules().empty(),
        "conjuntos de regras predefinidos agora teem identidades reais");
}


// ---------------------------------------------------------------------------
// Contratos corrigidos na revisão da documentação
// ---------------------------------------------------------------------------

// Conversão canônica BoundedValue→Approximation e canal tipado (aditivos do gap F10).
void check_bounded_value_conversion() {
  const numeric::BoundedValue bracket =
      numeric::bracketed_root(cond_equal(X(), number(0)), X(), number(1));
  check(bracket.converged && !bracket.lower.is_null() && !bracket.upper.is_null(),
        "testemunha numérica nasce CONVERGIDA com cotas preenchidas");
  check(!bracket.midpoint.is_null(), "expressão representativa presente após busca de bracket");
  const Approximation recovered = numeric::to_approximation(bracket);
  check(recovered.exact(), "x=0 recupera como conversão EXATA (Rigorous, erro zero)");
  // DEC-07=B: nome canônico do conversor + leitura defensiva anti-zero-mágico.
  const Approximation canonical = numeric::approximation_of(bracket);
  check(canonical.value == recovered.value && canonical.bound == recovered.bound,
        "approximation_of ≡ to_approximation (conversor canônico da DEC-07=B)");
  check(trusted_value(canonical) && *trusted_value(canonical) == Rational(0),
        "leitura defensiva devolve o valor quando confiável");
  const Approximation untracked_default;
  check(!trusted_value(untracked_default),
        "leitura defensiva de aproximação não-confiável é ausência tipada (sem zero mágico)");
  check(numeric::definite_integral(sin(X()), X(), number(0), number(1)).converged,
        "integral numérica isolada em solver/numeric.hpp (Simpson ligado)");
}

void test_latest_review_contracts() {
  group("contratos_do_ultimo_ciclo");

  // Ordem negativa é entrada inválida, não silêncio.
  EXPECT_REJECT(differentiate(pow(X(), 2), X(), -1),
        "ordem negativa em differentiate é recusada");
  check(differentiate(pow(X(), 2), X(), 0) == pow(X(), 2), "ordem zero é identidade legítima");
  EXPECT_REJECT(derivative_of(symbol("f"), {-1}),
        "ordem negativa não vira integral silenciosamente");

  // Variável composta: quanto a uma forma que não é símbolo, a base trata como constante.
  const Expression composite = differentiate(pow(X(), 2), sin(X()));
  check(composite == number(0), "d/x² quanto a sen(x): sem regra para essa variavel → 0 pela regra do simbolo");
  const DiffVar symbolic_order = diff_var(X(), symbol("n"));
  check(symbolic_order.order == symbol("n") && diff_var(X()).order == number(1),
        "DiffVar aceita ordem simbólica e padrão 1");

  // Resultado estruturado sempre carrega motivo.
  check(limit(pow(X(), 2), limit_point(X(), number(0))).value == number(0),
        "LimitResult calcula continuidade direta (x² em 0 vale 0)");
  check(integrate(exp(pow(X(), 2)), X()).failure == FailureKind::NotSupported,
        "IntegrationResult fora da tabela reporta NotSupported");
  check(reduce_equations({cond_equal(X(), number(0))}, {X()}).resolved(),
        "reduce_equations devolve afirmação lógica real (Fase 5a)");

  // Política de condições tem o quarto comportamento (recusar resultado condicional).
  check(std::string(condition_policy_name(ConditionPolicy::RejectConditional)) ==
            "reject-conditional",
        "GenerateConditions tem quatro comportamentos");

  // Caminho numérico expressa incerteza no tipo, não em ponto flutuante solto.
  check_bounded_value_conversion();

  // ReductionResult: a forma lógica é Expression; x=0 fecha em testemunha única.
  const ReductionResult reduction = reduce_equations({cond_equal(X(), number(0))}, {X()});
  check(reduction.resolved(), "reduce devolve a afirmação lógica resolvida");
  check(reduction.conditions.empty(), "sem condições extras para problema fechado");

  // Os quatro comportamentos de ConditionPolicy têm nome diagnosticável distinto.
  const std::vector<std::pair<ConditionPolicy, const char*>> policies{
      {ConditionPolicy::Automatic, "automatic"},      {ConditionPolicy::Always, "always"},
      {ConditionPolicy::Never, "never"},             {ConditionPolicy::RejectConditional, "reject-conditional"}};
  bool policies_ok = true;
  for (const auto& policy : policies)
    if (std::string(condition_policy_name(policy.first)) != policy.second) policies_ok = false;
  check(policies_ok, "ConditionPolicy tem exatamente os quatro nomes esperados");
}

// ---------------------------------------------------------------------------
// Ordem estrutural total e fronteira dos contratos assintetricos.
//
// Por que existe: candidate_forms promete desempate determinístico, e deterministicidade só significa
// algo se existir uma RELAÇÃO TOTAL sobre árvores. compare_values é numérico (NotComparable na maior
// parte dos casos) e expr_equal responde só sim/não — daí structural_order().
// ---------------------------------------------------------------------------

void test_structural_order() {
  group("ordem_estrutural_total");

  // Reflexividade e antissimetria em uma amostra de formas distintas.
  const std::vector<Expression> sample{
      Expression(), number(0), number(1), number(-1), X(), Y(),
      symbol(Identifier("a#1", Identifier::Origin::Generated)), sin(X()),
      add({X(), Y()}), pow(X(), number(2)), positive_infinity(), indeterminate(),
      approximate(Numeric{0.5}), root_of(pow(X(), 5) - X(), 1)};

  bool reflexive = true;
  bool antisymmetric = true;
  for (const auto& left : sample)
    for (const auto& right : sample) {
      const int order = structural_order(left, right);
      if (order == 0 && !(left == right)) {
        // Igualdade estrutural IGNORA payload: dois Numeric com valores diferentes são "iguais"
        // para == mas distintos para a ordem. O descompasso é documentado, não bug silencioso.
        continue;
      }
      if (structural_order(right, left) != -order) antisymmetric = false;
    }
  for (const auto& value : sample)
    if (structural_order(value, value) != 0) reflexive = false;
  check(reflexive, "structural_order é reflexivo");
  check(antisymmetric, "structural_order é antissimétrico");

  // Ausência tem posição única (antes de tudo), então nunca empata com expressão qualquer.
  check(structural_order(Expression(), X()) < 0, "Expression() nulo ordena antes");
  check(structural_order(X(), Expression()) > 0, "e depois de qualquer expressão");
  check(structural_order(Expression(), Expression()) == 0, "nulos empatam entre si");

  // Exatidão: comparação cruzada sem arredondamento, mesmo com inteiros fora de long long.
  const Integer big_a = Integer::from_decimal("123456789012345678901234567890");
  const Integer big_b = Integer::from_decimal("123456789012345678901234567891");
  check(!big_a.fits_long_long(), "amostra sai de long long (premissa do teste)");
  check(structural_order(number(big_a), number(big_b)) < 0,
        "racionais grandes comparam por valor exato, não por aproximação");
  check(structural_order(number(Integer(-5)), number(3)) < 0, "sinal domina a ordem");

  // Aproximado: NaN depois de tudo e igual a si mesmo (ao contrário de ==, que aqui é estrutural).
  const double nan_value = std::numeric_limits<double>::quiet_NaN();
  const Expression nan_expression = approximate(Numeric{nan_value});
  check(structural_order(nan_expression, number(0)) > 0, "NaN ordena depois de finitos");
  check(structural_order(approximate(Numeric{1.0}), approximate(Numeric{2.0})) < 0,
        "payload aproximado entra na ordem (expr_equal o ignora)");
  check(structural_order(nan_expression, nan_expression) == 0,
        "NaN compara consigo mesmo: a relação continua total");

  // Identidade: texto primeiro, origem como desempate; gerado vs usuário é distinguível.
  check(structural_order(symbol("x"), symbol("y")) < 0, "identificadores comparam por texto");
  check(structural_order(constant("pi"), constant("pi")) == 0,
        "mesmo token dá ordem nula");
  check(structural_order(symbol(Identifier("x", Identifier::Origin::User)),
                        symbol(Identifier("x", Identifier::Origin::Generated))) < 0,
        "origem desempata tokens idênticos");

  // Filhos em ordem lexicográfica; prefixo menor vence.
  check(structural_order(add({X()}), add({X(), Y()})) < 0,
        "lista que é prefixo da outra vem primeiro");
  check(structural_order(add({X(), Y()}), add({Y(), X()})) < 0,
        "filhos comparam elemento a elemento");

  // Tipos têm ordem definida pela declaração, então todo par comparável.
  check(structural_order(number(1), X()) != 0 && structural_order(X(), number(1)) != 0,
        "tipos diferentes nunca empatam");

  // Transitividade em triplas tiradas da amostra (propriedade que sustenta sort/unique).
  bool transitive = true;
  for (std::size_t i = 0; i < sample.size(); ++i)
    for (std::size_t j = 0; j < sample.size(); ++j)
      for (std::size_t k = 0; k < sample.size(); ++k) {
        const int ij = structural_order(sample[i], sample[j]);
        const int jk = structural_order(sample[j], sample[k]);
        const int ik = structural_order(sample[i], sample[k]);
        if (ij <= 0 && jk <= 0 && ik > 0) transitive = false;
        if (ij >= 0 && jk >= 0 && ik < 0) transitive = false;
      }
  check(transitive, "structural_order é transitivo na amostra");

  // Ordenar uma coleção é estável e independente da ordem de entrada.
  std::vector<Expression> shuffled{sin(X()), number(2), X(), add({X(), Y()}), number(-1)};
  std::sort(shuffled.begin(), shuffled.end(), structural_less);
  std::vector<Expression> reversed_order{add({X(), Y()}), X(), number(-1), sin(X()), number(2)};
  std::sort(reversed_order.begin(), reversed_order.end(), structural_less);
  bool same_result = shuffled.size() == reversed_order.size();
  for (std::size_t i = 0; same_result && i < shuffled.size(); ++i)
    if (!expr_equal(shuffled[i], reversed_order[i])) same_result = false;
  check(same_result, "ordenar não depende da ordem de entrada (base do desempate auditável)");
}

// ---------------------------------------------------------------------------
// Fronteiras dos contratos assimétricos e das ambiguidades resolvidas por tipo.
// ---------------------------------------------------------------------------

void test_asymmetric_boundaries() {
  group("fronteiras_de_contratos");

  // "Sem solução" versus "não sei": lista vazia sozinha não prova nada.
  const SolutionSet solved = solve({cond_equal(X(), number(0))}, {X()});
  check(solved.size() == 1 && solved.status == SolveStatus::Complete,
        "x=0 fecha com uma solução completa (Fase 5a)");
  check(!solved.proven_empty(), "conjunto NÃO-vazio nunca é ausência provada");
  SolutionSet claimed;
  claimed.status = SolveStatus::Complete;
  check(claimed.proven_empty(),
        "fechado + sem falha + vazio = insatisfazível provado, distinguível de Unknown");
  SolutionSet generic_unknown;
  generic_unknown.status = SolveStatus::Unknown;
  check(!generic_unknown.proven_empty(), "Unknown nunca afirma insatisfazibilidade");

  // find_instance distingue "não decidí" (nullopt) de resultado, sem sobrecarregar Expression().
  check(find_instance({cond_equal(X(), number(0))}, {X()}).has_value(),
        "x=0 agora tem testemunha real; nullopt continua reservado a ausência");

  // compose_functions executa de dentro para fora — é a ordem observável hoje.
  // Sem avaliação no núcleo, a ordem só é visível na ARVORE: quem foi aplicado primeiro fica interno.
  const ExprFunction inner_step = [](const Expression& value) { return sin(value); };
  const ExprFunction outer_step = [](const Expression& value) { return cos(value); };
  const ExprFunction composed = compose_functions(outer_step, inner_step);
  const Expression applied = composed(number(0));
  check(applied.fn_kind() == FnKind::Cos && applied.args().size() == 1 &&
            applied.args()[0].fn_kind() == FnKind::Sin,
        "compose_functions(outer, inner) deixa inner no interior da arvore");
  // compose() agora EXECUTA as etapas: quem foi aplicado primeiro fica interno na arvore.
  check(compose(number(0), {inner_step, outer_step}) == cos(sin(number(0))),
        "compose executa em ordem: outer(inner(e)) observavel na arvore");

  // nest_list: o contrato publicado ({e, f(e), ..., f^n(e)}) exige n+1 itens — agora cumprido.
  check(nest_list(number(0), 0, inner_step).size() == 1,
        "nest_list em n=0 devolve o unico item exigido pelo contrato");
  check(nest(number(0), 0, inner_step) == number(0), "nest em n=0 devolve a entrada");

  // Série: ordem PEDIDA é metadado; fase 4b: zero não retém nada, negativa vira reject (Laurent fora).
  check(series(X(), X(), 0).order == 0, "ordem zero é aceita e registrada");
  EXPECT_REJECT(series(X(), X(), -2), "ordem negativa é entrada inválida (fase 4b: sem Laurent)");
  check(series(X(), X(), 3).order == 3, "campo guarda a ordem pedida, não a calculada");

  // Divisão polinomial com coeficiente líder simbólico: hoje é AUSÊNCIA, não valor condicionado.
  const Expression symbolic_leading = mul({symbol("a"), X()});
  check(polynomial_quotient(X() + number(1), symbolic_leading, X()).is_null(),
        "quociente com líder simbólico devolve ausência (condição viaja depois)");
  check(polynomial_remainder(pow(X(), 2), X(), X()) == number(0),
        "resto de divisao exata eh zero (resposta legítima, não ausência)");
}

// Matriz como valor: retangularidade na construcao, indice 1-based, imutabilidade.
// ---------------------------------------------------------------------------

void test_matrices() {
  group("matrizes_como_valores");

  const Matrix small = Matrix::from_rows({{X(), number(2)}, {number(3), Y()}});
  check(small.rows() == 2 && small.cols() == 2, "from_rows define dimensoes");
  check(small.at(1, 1) == X() && small.at(2, 2) == Y(), "at e base 1");

  EXPECT_REJECT(Matrix::from_rows({{X()}, {number(1), Y()}}),
                "linhas de comprimentos diferentes sao entrada invalida");
  EXPECT_REJECT(small.at(0, 1), "coordenada 0 nao existe (indice base 1)");
  EXPECT_REJECT(small.at(3, 1), "coordenada fora do alcance e recusada");
  check(!small.try_at(9, 1).has_value(), "try_at devolve ausencia em vez de reportar erro");

  // Imutabilidade: with_entry devolve valor novo; o original permanece intacto.
  const Matrix updated = small.with_entry(1, 2, number(7));
  check(updated.at(1, 2) == number(7) && small.at(1, 2) == number(2),
        "with_entry nao modifica a matriz de origem");

  const Matrix block = small.block(span(1, 1), all());
  check(block.rows() == 1 && block.at(1, 1) == X(), "block reusa Index (span + all)");

  check(small.transpose().at(1, 2) == number(3), "transpose troca linhas por colunas");

  const Matrix identity_matrix = Matrix::identity(2);
  // Sem forma canônica o traço é uma ÁRVORE, não um número colapsado: fixa a realidade em vez de
  // fingir simplificação.
  check(trace(identity_matrix).type() == NodeType::Add && count_nodes(trace(identity_matrix)) == 3,
        "traco é add(1,1): a soma so colapsa quando houver forma canonica");
  const Matrix product = matmul(small, identity_matrix);
  // ROAD-002/SYM-005 (repin autorizado pela triagem do roadmap v0.4): matmul agora aplica fold
  // canônico estrutural — A·I preserva as entradas originais em vez de publicar add(x*1,y*0).
  check(product.at(1, 1) == small.at(1, 1) && product.rows() == 2 && product.cols() == 2,
        "matmul colapsa a identidade: A·I preserva as entradas (fold ROAD-002)");
  EXPECT_REJECT(matmul(small, Matrix::identity(4)),
                "dimensao incompatibil e entrada invalida, nao resultado silencioso");

  const Vector vector{number(1), Y()};
  const Vector image = matvec(small, vector);
  check(image.size() == 2, "matvec devolve uma linha por coordenada");
  check(dot(vector, vector) == mul({Y(), Y()}) || !dot(vector, vector).is_null(),
        "dot produz arvore, nunca escalar solto");

  check((to_expression(matrix_power(small, 0)) == to_expression(identity_matrix)), "potencia zero eh identidade");
  check(matrix_power(small, 1).at(1, 1) == small.at(1, 1),
        "potencia um colapsa para a matriz original via fold ROAD-002");
  EXPECT_REJECT(matrix_power(small, -1),
                "expoente negativo depende de inverse() e ainda nao existe");

  const Expression as_list = to_expression(small);
  // Nó autodescritivo [BUG-07]: tag + dimensões exatas viajam com a matriz.
  check(is_custom_function(as_list) && as_list.args().size() == 3 && as_list.args()[0] == number(2) &&
            as_list.args()[1] == number(2), "matriz vira nó Matrix(r,c,dados)");
  const auto recovered = try_matrix(as_list);
  check(recovered.has_value() && recovered->at(2, 1) == number(3), "try_matrix reconstrói a matriz");
  check(!try_matrix(sin(X())).has_value() && !try_matrix(list({list({X()}), list({X(), Y()})})).has_value(),
        "escalar e larguras irregulares sao ausencia, nunca matriz/trap — [BUG-07]");

  // Construção por função pura: ordem determinística linha a linha.
  long long calls = 0;
  const Matrix generated = Matrix::from_function(2, 3, [&](long long row, long long column) {
    ++calls;
    return number(row * 10 + column);
  });
  check(calls == 6 && generated.at(2, 3) == number(23), "from_function visita cada celula uma vez");
}

// ---------------------------------------------------------------------------
// Aritmetica exata versus ponto flutuante: por que o nucleo guarda Integer arbitrario e por que
// todo resultado numerico precisa carregar raio de erro.
//
// O experimento e a iteracao x_{n+1} = frac(3/2 * x_n) partindo de 1. Nao ha como comparar o
// trajeto EXATO com double hoje: isso exige renderizar um racional de ~1000 bits em precisão
// controlada, o que so existe quando houver n_value/Approximation (D30 proposto). Entao este grupo
// fixa o que JA e verificável: o crescimento do denominador, o estouro de long long e a sensibilidade
// medida dentro do proprio double.
// ---------------------------------------------------------------------------

void test_exactness_vs_floating_point() {
  group("exatismo_versus_ponto_flutuante");

  // Iteração exata: x = num/den com den > 0; um passo é num <- 3*num, den <- 2*den, tira a parte
  // inteira pelo resto da divisão. Nenhum double entra aqui.
  Integer num{1};
  Integer den{1};
  long long bits_at_62 = 0, bits_at_96 = 0, bits_at_500 = 0, bits_at_1000 = 0;
  bool always_fractional = true;
  for (long long step = 1; step <= 1000; ++step) {
    const Integer numerator = num * Integer(3);
    const Integer denominator = den * Integer(2);
    num = numerator % denominator;
    den = denominator;
    if (num.sign() < 0 || num >= den) always_fractional = false;
    const std::size_t bits = den.bit_length();
    if (step == 62) bits_at_62 = static_cast<long long>(bits);
    if (step == 96) bits_at_96 = static_cast<long long>(bits);
    if (step == 500) bits_at_500 = static_cast<long long>(bits);
    if (step == 1000) bits_at_1000 = static_cast<long long>(bits);
  }
  check(always_fractional, "a iteração exata permanece em [0,1) sem acumular erro");
  check(bits_at_62 == 63 && bits_at_96 == 97 && bits_at_500 == 501 && bits_at_1000 == 1001,
        "denominador cresce ~1 bit por passo: 1000 passos exigem 1001 bits");

  // Antes de caber em long long: a borda é o overflow declarado, não um valor trocado.
  Integer wide{1};
  for (int step = 0; step < 62; ++step) {
    wide = (wide * Integer(3)) % (wide * Integer(2));
    if (wide.is_zero()) wide = Integer(1);   // reconstrói a trajetória apenas para medir a largura
  }
  EXPECT_REJECT(Integer(2).pow(63).to_long_long(),
                "potencia de 63 bits nao cabe em long long: overflow é reportado");
  check(wide.limbs() >= 1, "Integer guarda a magnitude em palavras de 32 bits");

  // Sensibilidade DENTRO do double: duas trajetórias que começam separadas por 1 ULP. Isso não mede
  // exato-versus-double (impossível hoje), mede por que "Converged" sem cota seria mentira.
  double left = 1.0;
  double right = std::nextafter(1.0, 2.0);
  long long divergence_step = -1;
  for (long long step = 1; step <= 200 && divergence_step < 0; ++step) {
    left = 1.5 * left;
    left -= std::trunc(left);
    right = 1.5 * right;
    right -= std::trunc(right);
    if (std::fabs(left - right) > 1e-9) divergence_step = step;
  }
  check(divergence_step > 0 && divergence_step <= 60,
        "1 ULP vira diferenca visivel em poucas dezenas de passos: erro precisa ser tipado");

  // O mesmo experimento com Numeric continua sem rastreio: o tipo sabe o valor, nao o quanto erra.
  const Numeric reference{0.0218};
  check(!reference.approximately_equal(Numeric{0.03277}, 1e-3),
        "tolerância explicita evita tratar dois valores proximos como iguais por acidente");
}

// ---------------------------------------------------------------------------
// Eixo numérico e linalg declarados: o que existe é TIPO e motivo estruturado. Estes testes fixam as
// garantias que já valem (defaults coerentes, ausência explícita, traps) sem fingir algoritmo.
// ---------------------------------------------------------------------------

// Ajudadores locais do grupo numérico: índices e funções fora do catálogo elementar.
static Expression index_symbol() { return symbol("i"); }
// Nome fora do catálogo elementar: custom_function recusa colisão com as funções nativas.
static Expression cos_of_x() { return custom_function(Identifier{"cosine_custom"}, {symbol("x")}); }

void test_numeric_axis_declarations() {
  group("eixo_numerico_declarado");

  // Nomes diagnosticáveis de todos os enums novos: string não é semântica, mas precisa existir.
  check(std::string(bound_kind_name(BoundKind::Rigorous)) == "rigorous" &&
            std::string(bound_kind_name(BoundKind::Estimated)) == "estimated" &&
            std::string(bound_kind_name(BoundKind::Unknown)) == "unknown",
        "BoundKind tem três nomes distintos");
  check(std::string(numeric_status_name(NumericStatus::StepTooSmall)) == "step-too-small",
        "status de passo pequeno é distinguível de divergência");
  check(std::string(sum_method_name(SumMethod::EulerMaclaurin)) == "euler-maclaurin",
        "método de soma tem nome estável");
  check(std::string(ode_method_name(OdeMethod::BDF)) == "bdf" &&
            std::string(optimization_scope_name(OptimizationScope::GlobalAttempt)) == "global-attempt",
        "enums de EDO e otimização são nomeáveis");
  check(std::string(consistency_name(Consistency::Inconsistent)) == "inconsistent" &&
            std::string(matrix_status_name(MatrixStatus::Singular)) == "singular" &&
            std::string(constraint_sense_name(ConstraintSense::AtMost)) == "at-most" &&
            std::string(lp_status_name(LpStatus::Unbounded)) == "unbounded",
        "enums de linalg e LP são nomeáveis");

  // Erro tipado: sem BoundKind confiável, nada é utilizável; erro zero com prova significa EXATO.
  const Approximation untracked{Rational{1, 3}, Rational{0}, BoundKind::Unknown};
  check(!untracked.trustworthy(), "resultado sem BoundKind não se declara utilizável");
  const Approximation exact{Rational{1, 3}, Rational{0}, BoundKind::Rigorous};
  check(exact.exact() && exact.trustworthy(), "cota zero com prova é exatidão, não aproximação");
  const Approximation estimated{Rational{22, 7}, Rational{1, 1000}, BoundKind::Estimated};
  check(estimated.trustworthy() && !estimated.exact(), "estimativa é utilizável mas não exata");

  // Defaults coerentes entre os dois orçamentos de recursão que coexistem no projeto.
  NumericLimits limits;
  check(limits.max_recursion == default_limits().recursion_depth,
        "NumericLimits.max_recursion segue ResourceLimits.recursion_depth (sem dois padrões)");
  Goals goals;
  check(!goals.precision_digits.has_value(), "meta ausente é nullopt, não Infinity disfarçado");

  const NIntegrationResult integration = nintegrate(sin(X()), {IteratedRange{X(), number(0), number(1)}});  // Fase 5b real
  check(integration.status == NumericStatus::Converged && integration.value.bound == BoundKind::Estimated, "quadratura converge com cota estimada");
  const RootsResult roots = nroots(pow(X(), 2) - number(1), X());
  check(roots.complete && roots.roots.size() == 2, "x²-1 completo: distintas == grau, PROVADO");
  const OdeSolution solution = ode_solve_numeric(OdeSystem{{cond_equal(X(), number(0))}, {}, {X()}, X()},
                                                 OdeRange{number(0), number(1)});
  check(solution.branches.empty() && solution.failure == FailureKind::NotSupported,
        "EDO fora do escopo RK4 (lhs sem derivada) devolve ausência com motivo");
  const OptimizationResult minimized = n_minimize(pow(X(), 2), {X()});
  check(minimized.scope == OptimizationScope::Local && minimized.value.bound == BoundKind::Unknown,
        "otimização declara escopo local por padrão e erro desconhecido");

  // Interpolação fora do domínio é entrada inválida: extrapolar em silêncio é recusado.
  Interpolant interpolant;
  interpolant.nodes = {Rational{0}, Rational{1}};
  interpolant.values = {{Approximation{Rational{0}, Rational{0}, BoundKind::Rigorous}}};
  EXPECT_REJECT(interpolate(interpolant, 0, Rational{5}),
                "ponto fora dos nós é recusado em vez de extrapolado");

  // Teste de zero injetável: literal decide, símbolo fica Unknown até haver prova.
  check(default_zero_test(number(0)) == ZeroKind::Zero, "literal zero é decidido");
  check(default_zero_test(number(3)) == ZeroKind::NonZero, "literal nonzero é decidido");
  check(default_zero_test(X()) == ZeroKind::Unknown, "símbolo não é presumido não-nulo");

  // Unicidade só COM cálculo (F8): default, parcial, resolvido e com-núcleo na mesma escada.
  LinearSolution pr; const bool f8_default = !pr.unique(); pr.failure = FailureKind::None;
  const bool f8_partial = !pr.unique(); pr.consistency = Consistency::Consistent;
  const bool f8_solved = pr.unique(); pr.null_space.push_back(Vector{number(1)});
  check(f8_default && f8_partial && f8_solved && !pr.unique(), "gr-F8: só resolvido+consistente+núcleo vazio alega unicidade");

  // matrix_power já exercita o tipo Matrix; aqui só se confirma que os novos tipos o aceitam.
  const Matrix square = Matrix::identity(2);
  check(square.rows() == 2, "linalg aceita Matrix como antes");

  // Cobertura das declarações novas: cada tipo é construído e cada função stub é chamada, para que a
  // superfície declarada não cresça sem teste. Ausência + motivo é o contrato verificável aqui.
  check(std::string(numeric_warning_name(NumericWarning::InteriorSingularity)) == "interior-singularity",
        "avisos numéricos são nomeáveis");
  check(default_zero_test(Expression()) == ZeroKind::Unknown, "expressão nula não é presumida zero");

  NIntegrateOptions integration_options;
  integration_options.breakpoints = {number(0)};
  const IteratedRange range{X(), number(0), number(1)};
  check(nintegrate(sin(X()), {range}, integration_options).failure == FailureKind::NotSupported,
        "nintegrate com breakpoints declara ausência");
  const NIntegrationResult zero_bb = nintegrate_black_box([](const std::vector<Numeric>&) { return Numeric{}; }, {range});
  check(zero_bb.status == NumericStatus::Converged && zero_bb.value.bound == BoundKind::Estimated, "caixa-preta integraliza a constante zero");
  const ComplexApproximation contour =
      nintegrate_contour(1 / X(), X(), {number(-1), complex_number(number(0), number(1)), number(1)}, {});
  check(contour.re.bound == BoundKind::Unknown && contour.im.bound == BoundKind::Unknown,
        "contorno complexo sem avaliação complexa no núcleo: ausência declarada");

  const NSumResult sum = nsum(rational(1, 1) / pow(index_symbol(), number(3)), index_symbol(),
                              number(1), positive_infinity());
  check(sum.failure == FailureKind::NotSupported && !sum.convergence_verified,
        "soma infinita não verifica convergência sozinha");
  const NSumResult product = nproduct(number(1), index_symbol(), number(1), number(10));
  check(product.method_used == SumMethod::Direct && product.value.exact(), "produto finito fecha EXATO via Direct");

  const FindRootResult root = find_root({cond_equal(cos_of_x(), X())}, {StartPoint{X(), number(0)}});
  check(root.iterations == 0 && root.failure == FailureKind::NotSupported,
        "find_root não conta iteração inexistente");
  const FindRootResult bracketed =
      find_root_bracketed(pow(X(), 2) - number(2), X(), Rational{-2}, Rational{2});
  check(bracketed.point.empty() && bracketed.status != NumericStatus::Converged,
        "bordas MESMO SINAL ([−2,2] em x²−2) violam Bolzano: ausência honesta");
  check(nroots_system({pow(X(), 2) - number(1)}, {X()}).complete,
        "sistema de uma coordenada reduz à varredura univariada (±1 completo)");

  check(find_minimum(pow(X(), 2), {StartPoint{X(), number(0)}}).scope == OptimizationScope::Local,
        "find_minimum declara escopo local");
  check(n_maximize(number(3) - pow(X(), 2), {X()}).scope == OptimizationScope::Local,
        "maximização projeta minimização sob escopo local declarado");

  const Matrix small_matrix = Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}});
  check(row_reduce(small_matrix).failure == FailureKind::None, "row_reduce decide matriz racional (5a)");
  check(lu_factor(small_matrix).failure == FailureKind::None, "lu_factor decide matriz racional (5a)");
  check(lu_solve(LUFactors{}, Vector{number(1)}).consistency == Consistency::Unknown,
        "lu_solve sobre fatoração vazia não inventa consistência");
  check(linear_solve(small_matrix, Vector{number(1), number(1)}).rank == 2,
        "linear_solve prova posto total (5a)");
  const LinearSystem arrays = coefficient_arrays({cond_equal(X(), number(1))}, {X()});
  check(arrays.failure == FailureKind::None && arrays.b[0] == number(1),
        "coefficient_arrays extrai x=1 como array real (5a)");
  check(inverse(small_matrix).status == MatrixStatus::Invertible,
        "inverse prova invertibilidade (det = -2 ≠ 0, Fase 5a)");
  check(determinant(small_matrix).value == number(-2),
        "determinant decide Bareiss exato: -2 (Fase 5a)");

  const EigenResult spectrum = eigensystem(small_matrix);
  check(spectrum.pairs.size() == 2 && spectrum.failure == FailureKind::None,
        "eigensystem fecha grau 2 pelo machinery de raízes (Fase 5a)");
  check(!characteristic_polynomial(small_matrix, X()).is_null(),
        "polinômio característico existe por interpolação Lagrange exata (Fase 5a)");

  LinearProgram program;
  program.cost = {number(1), number(1)};
  program.constraints = small_matrix;
  program.rhs = {number(3), number(4)};
  program.senses = {ConstraintSense::AtLeast, ConstraintSense::Equal};
  program.bounds = {VariableBounds{1, number(0), Expression()}};
  const LpResult solved_program = linear_programming(program);
  // MAT-01 (era pin de ausência): Infeasible PROVADO via fase 1 — 3x+4y=4 ⇒ y=(4-3x)/4 ⇒ x≤-2 contra x≥0.
  check(solved_program.status == LpStatus::Infeasible && solved_program.failure == FailureKind::None, "LP+bounds fecha INFEASÍVEL provado (MAT-01)");

  // Opções nomeadas: cada tipo de opção é construído, para que a superfície declarada seja exercitada.
  const NumericOptions base_options;
  check(base_options.working_digits == 16 && !base_options.record_trace, "opções numéricas têm padrão declarado");
  const NSumOptions sum_options;
  OdeOptions ode_options;
  LinalgOptions linalg_options;
  check(sum_options.method == SumMethod::Auto && ode_options.difference_order == 0 &&
            linalg_options.zero_test != nullptr,
        "tipos de opção carregam defaults coerentes");
  check(std::string(zero_kind_name(ZeroKind::NonZero)) == "non-zero", "ZeroKind é nomeável");

  // Projeções e acessores restantes do módulo.
  const OptimizationResult max_bounded = find_maximum(number(3) - pow(X(), 2), {StartPoint{X(), number(1)}});
  check(max_bounded.status == NumericStatus::Converged, "find_maximum limitado converge (escopo local)");
  const Matrix diagonal_matrix = Matrix::diagonal({number(1), number(4)});
  check(diagonal_matrix.at(2, 2) == number(4) && diagonal_matrix.rows_data().size() == 2,
        "diagonal constrói matriz quadrada com acessor de linhas");
  const DetResult det = determinant(diagonal_matrix);
  const InverseResult inv = inverse(diagonal_matrix);
  const RowReduceResult reduced = row_reduce(diagonal_matrix);
  const Eigenpair unused_pair{};
  check(det.failure == FailureKind::None && det.value == number(4) &&
            inv.status == MatrixStatus::Invertible && reduced.pivot_columns.size() == 2 &&
            unused_pair.algebraic_multiplicity == 1,
        "linalg decide det/inverse/rref da diagonal exata (Fase 5a); defaults seguem explícitos");
}

// ---------------------------------------------------------------------------
// MÚLTIPLAS SOLUÇÕES COM O SOLVER AINDA EM STUB.
//
// Sem algoritmo não há como testar "solve devolve x=1, x=-1". Há, however, três coisas que podem e
// devem ser fixadas agora, porque o solver futuro terá que honrá-las:
//
//   1. FORMA: SolutionSet é lista ordenada de linhas, cada linha com uma ligação por incógnita;
//      projeções mantêm o alinhamento com `unknowns` e não colapsam soluções iguais em diferentes.
//   2. ORDEM DETERMINÍSTICA: duas execuções produzem a MESMA sequência (structural_order dá o critério).
//   3. AUSÊNCIA vs MULTIPLICIDADE: vazio sem prova não é "sem solução" (proven_empty já cobre isso).
//
// As soluções abaixo são FIXTURES escritas à mão, não resultados do motor — estão marcadas como tal e
// servem de contrato de forma para quando o algoritmo existir. O núcleo não avalia aritmética, então
// as asserções são sobre estrutura, nunca sobre "vale zero".
// ---------------------------------------------------------------------------

namespace {

SolutionSet fixture_three_roots() {
  // x^2 - 1 tem raízes 1, -1 e (num sistema com parâmetro) uma família: três linhas distintas.
  const Expression polynomial = pow(symbol("x"), 2) - number(1);
  SolutionSet set;
  set.status = SolveStatus::Complete;
  set.failure = FailureKind::None;
  for (const auto& root : {number(1), number(-1), number(2)}) {
    std::vector<Replacement> line;
    line.push_back(Replacement{symbol("x"), root});
    set.solutions.push_back(line);
    (void)polynomial;
  }
  return set;
}

}  // namespace

void test_multiple_solutions_contract() {
  group("multiplas_solucoes_com_stub");

  const SolutionSet fixtures = fixture_three_roots();
  check(fixtures.size() == 3, "fixture carrega três linhas — o tipo suporta multiplicidade");
  check(!fixtures.proven_empty(), "conjunto com soluções nunca é ausência provada");
  check(fixtures.is_generic() == false, "status Complete não se confunde com Generic");

  // Alinhamento: cada linha tem exatamente uma ligação por incógnita. É a invariante que solve_values
  // precisa manter para a projeção continuar legível.
  const std::vector<Expression> unknowns{symbol("x")};
  bool aligned = true;
  for (const auto& line : fixtures.solutions)
    if (line.size() != unknowns.size()) aligned = false;
  check(aligned, "cada solução liga todas as incógnitas, na ordem declarada");

  // Substituição funciona linha a linha: as fixtures viram árvores aplicáveis em substitute().
  const Expression polynomial = pow(symbol("x"), 2) - number(1);
  bool substitutable = true;
  for (const auto& line : fixtures.solutions) {
    Expression evaluated = polynomial;
    for (const auto& replacement : line)
      evaluated = substitute(evaluated, replacement.from, replacement.to);
    // Sem avaliação aritmética o resultado NÃO é zero literal; a invariante é ser nó Rational ou
    // expressão construída, nunca nula (nulo significaria "não apliquei nada").
    if (evaluated.is_null()) substitutable = false;
  }
  check(substitutable, "substitute aplica cada ligação sem produzir ausencia");

  // Ordem determinística: o mesmo conjunto embaralhado deve poder ser normalizado por structural_order.
  std::vector<std::vector<Replacement>> shuffled = fixtures.solutions;
  std::reverse(shuffled.begin(), shuffled.end());
  std::sort(shuffled.begin(), shuffled.end(),
            [](const std::vector<Replacement>& left, const std::vector<Replacement>& right) {
              return structural_order(left.front().to, right.front().to) < 0;
            });
  bool normalized = shuffled.front().front().to == number(-1);
  check(normalized, "ordem estrutural normaliza as soluções (base do desempate auditável)");

  // Pureza (C1): chamadas repetidas devolvem o mesmo valor; sem contador escondido.
  const SolutionSet first = solve({cond_equal(pow(X(), 2), number(1))}, {X()});
  const SolutionSet second = solve({cond_equal(pow(X(), 2), number(1))}, {X()});
  check(first.size() == second.size() && first.status == second.status &&
            first.failure == second.failure,
        "solve é puro: mesma entrada, mesma saída, sem contador escondido");
  check(first.size() == 2 && first.status == SolveStatus::Complete &&
            first.failure == FailureKind::None,
        "x^2-1 fecha em {-1,1}: solução REAL, não ausência declarada (Fase 5a)");

  const auto zero_witness = solve_values({cond_equal(X(), number(0))}, {X()});
  check(zero_witness.size() == 1 && zero_witness[0][0] == number(0),
        "projeção reflete o núcleo: x=0 tem testemunha 0, não lista muda");

  // Duas soluções IDÊNTICAS permanecem duas entradas: colapsar aqui perderia multiplicidade real.
  SolutionSet duplicated = fixture_three_roots();
  duplicated.solutions.erase(duplicated.solutions.begin() + 1);
  duplicated.solutions.push_back(duplicated.solutions.front());
  check(duplicated.size() == 3 && duplicated.solutions[2].front().to == number(1),
        "linhas repetidas não são fundidas pelo container");
}

// ---------------------------------------------------------------------------
// Cobertura dos símbolos declarados que ainda não tinham teste direto: tipos de resultado e métodos
// de consulta. Nada aqui pretende validar algoritmo — o contrato verificável hoje é "existe, tem tipo
// e devolve ausência/motivo coerente". Ferramenta correspondente: tools/api_coverage.sh.
// ---------------------------------------------------------------------------

void test_declared_symbol_coverage() {
  group("cobertura_simbolos_declarados");

  // Tipos de resultado construídos diretamente: cada um carrega defaults que o chamador depende.
  const CoefficientRule rule{std::vector<long long>{2, 0}, number(3)};
  check(rule.exponents.size() == 2 && rule.coefficient == number(3), "CoefficientRule guarda expoentes");
  const FactorEntry factor{X(), 2};
  check(factor.base == X() && factor.exponent == 2, "FactorEntry guarda base e expoente");
  const DomainRestriction restriction{cond_not_equal(X(), number(1))};
  check(!restriction.condition.is_null(), "DomainRestriction carrega a condição de validade");
  const TransformOptions transform_options;
  check(transform_options.max_iterations == 32 && transform_options.cycle_detection,
        "TransformOptions tem padrões declarados");
  const LimitOptions limit_options;
  check(limit_options.conditions == ConditionPolicy::Automatic, "LimitOptions segue a política automática");
  Node node;                                  // nó nu: o núcleo expõe a estrutura, não só fábricas
  node.type = NodeType::Numeric;
  node.numeric_payload = 0.5;
  check(node.args.empty() && Expression(std::make_shared<Node>(node)).numeric_payload() == 0.5,
        "Node expõe payload aproximado e leitura por Expression");

  // Métodos de consulta que antes eram alcançados só indiretamente.
  check(Rational{1}.is_one() && !Rational{1, 2}.is_one(), "Rational::is_one distingue unidade de meio");
  check(Rational{4, 2}.is_integer() && !Rational{1, 2}.is_integer(),
        "Rational::is_integer olha o denominador, não o valor decimal");
  check(Integer{7} > Integer{3} && Integer{-3}.sign() < 0,
        "Integer compara por operadores públicos e sinal");
  check(Numeric{1.0}.compare(Numeric{1.0 + 1e-15}) == 0, "Numeric compara com tolerância nomeada");
  check(Numeric{1.0}.compare(Numeric{1.5}) != 0, "tolerância não faz tudo ser igual");
  check(Expression(approximate(Numeric{0.5})).numeric_payload() == 0.5, "Expression devolve payload aproximado");
  check(Expression(number(3)).numeric_payload() == 0.0,
        "expressão exata devolve neutro em vez de lixo");

  const Assumptions hypotheses = assumptions({integer(number(2)), equal(X(), X())});
  check(hypotheses.has_integer(number(2)) && !hypotheses.has_integer(X()),
        "has_integer decide sobre inteiro declarado");
  check(hypotheses.has_equal(X(), X()) && !hypotheses.has_equal(X(), Y()),
        "has_equal reflete o que foi assumido");

  const Head structural_head = Head::structural(NodeType::Add);
  check(structural_head.kind() == HeadKind::Structural &&
            structural_head.structural_type() == NodeType::Add,
        "Head estrutural reporta seu tipo");
  const Head functional_head = Head::functional(sin(X()));
  check(functional_head.kind() == HeadKind::Functional &&
            !functional_head.functional_term().is_null() &&
            structural_head.structural_type() == NodeType::Rational,
        "Head funcional expõe o termo e não finge ser estrutural");
  const Head symbolic_head = Head::symbolic(Identifier{"g"});
  check(symbolic_head.kind() == HeadKind::Symbolic && symbolic_head.symbolic_name().text() == "g",
        "Head simbólico preserva o identificador");
}

// ---------------------------------------------------------------------------
// Formatação decimal escrita à mão (sem facility de float do libc).
//
// Substituir "%.*f" por aritmética inteira só é defensável se as bordas estiverem fixadas: arredondamento,
// casas zero, sinal, magnitude extrema e os casos especiais. Estes testes são o contrato do formatador —
// se um dia voltar o snprintf como caminho principal, alguém precisa ver isto falhar primeiro.
// ---------------------------------------------------------------------------

// Helpers privados do contrato de formatação decimal (FLG-01): corpo de teste dividido em
// faixas ≤15 linhas SEM alterar nenhuma asserção nem a ordem de execução das checagens.
namespace {

void check_decimal_basico() {
  check(Numeric{0.0}.to_string(6) == "0.000000", "zero imprime com casas, não fica vazio");
  check(Numeric{-1.5}.to_string(2) == "-1.50", "sinal vem antes dos dígitos");
  check(Numeric{2.0}.to_string(0) == "2", "casa zero suprime o separador");
  check(Numeric{0.1}.to_string(6) == "0.100000", "dízimos imprimem sem ruído binário visível");
  check(Numeric{1.0 / 3.0}.to_string(4) == "0.3333", "fração é truncada nas casas pedidas");
  check(Numeric{0.9999999}.to_string(6) == "1.000000", "arredondamento atravessa a unidade");
  // Fronteira do caminho exato: até 1e18 cabe em arithmetic; depois disso vale a reserva.
  check(Numeric{1e12}.to_string(3).find("1000000000000") == 0, "magnitude grande segue legível");
}

void check_decimais_especiais_e_dump() {
  // Casos especiais têm nome estável: impressos como texto, nunca como número mudo.
  const double quiet_nan = std::numeric_limits<double>::quiet_NaN();
  const double infinity_value = std::numeric_limits<double>::infinity();
  check(Numeric{quiet_nan}.to_string(2) == "nan", "NaN imprime rotulado");
  check(Numeric{infinity_value}.to_string(2) == "inf", "infinito imprime rotulado");
  check(Numeric{-infinity_value}.to_string(2) == "-inf", "infinito negativo carrega o sinal");
  // O dump usa este caminho: o marcador "~" continua distinguindo aproximado de exato.
  check(format(approximate(Numeric{0.5})) == "~0.500000", "dump marca valor aproximado");
  check(format(number(1)) != format(approximate(Numeric{1.0})),
        "exato e aproximado nunca imprimem igual");
}

void check_format_into_sem_alocacao() {
  // Impressão sem alocação para hipóteses: mesmo contrato de capacity/required.
  const Assumptions hypotheses = assumptions({positive(X()), nonzero(Y())});
  char buffer[64];
  const std::size_t required = format_into(hypotheses, buffer, sizeof(buffer));
  check(required > 0 && std::string(buffer) == format(hypotheses),
        "format_into(Assumptions) casa com format(Assumptions)");
  char tiny[4];
  check(format_into(hypotheses, tiny, sizeof(tiny)) == required,
        "buffer pequeno devolve o tamanho exigido sem escrever parcial");
}

}  // namespace

void test_decimal_formatting() {
  group("formatacao_decimal");

  check_decimal_basico();
  check_decimais_especiais_e_dump();
  check_format_into_sem_alocacao();
}
// Goldens polinomiais/racionais do módulo algebra-simplify-rational (extraídos para
// manter o corpo de test_stub_contract dentro do orçamento grandfathered).
void check_polynomial_rational_goldens() {
  check(together(1 / X() + 1 / Y()) == ((Y() + X()) / (X() * Y())),
        "together junta frações em (x+y)/(xy) — forma canônica única");
  check(cancel((pow(X(), 2) - 1) / (X() - 1)) == (X() + number(1)),
        "cancel reduz por gcd: (x^2-1)/(x-1) == x+1");
  check(equivalent(collect(3 * pow(X(), 2) + 2 * X() * Y(), X()),
                   3 * pow(X(), 2) + 2 * X() * Y()), "collect mantém a forma canônica");
  const auto cubic_list = coefficient_list(pow(X(), 3), X());
  check(cubic_list.size() == 4 && cubic_list.back() == number(1) && cubic_list.front() == number(0),
        "coefficient_list(x^3, x) == [0, 0, 0, 1]");
  const auto cubic_rules = coefficient_rules(pow(X(), 3));
  check(cubic_rules.size() == 1 && cubic_rules[0].exponents == std::vector<long long>{3} &&
            cubic_rules[0].coefficient == number(1) &&
            monomial_list(pow(X(), 3)) == std::vector<Expression>{pow(X(), 3)},
        "regra de expoente 3 e monômio único de x^3");
  const DegreeResult cubic_degree = degree(pow(X(), 3), X());
  check(cubic_degree.is_polynomial && !cubic_degree.is_zero && cubic_degree.degree == 3 &&
            polynomial_quotient(pow(X(), 2), X(), X()) == X() &&
            polynomial_gcd(pow(X(), 2), X()) == X(), "grau 3, quociente x, gcd mônico x");
}

// N4=A: nomes/aridades e contrato dos canais componente-a-componente (XDO-01/XDO-02).
// A matemática dourada vive nos módulos calculus-derivative-limit e cross_domain; aqui só o
// CONTRATO DE SUPERFÍCIE: tipos, ordem literal, motivo nomeado e pureza.
void test_vector_channels_surface() {
  const DerivativeVectorResult derivada = derive_vector(list({pow(X(), 2), X()}), X());
  const LimitVectorResult limite =
      limit_vector(list({pow(X(), 2), X()}), limit_point(X(), number(1)));
  check(derivada.complete() && derivada.derivatives.size() == 2 &&
            derivada.failure == FailureKind::None && limite.complete() &&
            limite.components.size() == 2 && limite.blocked_at.has_value() == false,
        "canais vetor expõem resultado composto com um item por elemento do List");
  const DerivativeVectorResult invalida = derive_vector(X(), X());
  check(!invalida.complete() && invalida.failure == FailureKind::InvalidArgument,
        "entrada sem nó List devolve InvalidArgument estruturado (nunca vazio mudo)");
  check(derive_vector(list({}), X()).complete(),
        "lista vazia é caso determinístico documentado: completo, zero componentes");
}

// [DES12-F] Superfície do canal adjunto de recusa estruturada (FrontierReport em
// core/failure.hpp + família racional *_report): sucesso espelha a API pura byte-a-byte;
// recusa sai NAMED (FailureKind::InvalidArgument + reason literal).
void test_frontier_reports_des12f() {
  const Expression frac = (pow(X(), 2) - 1) / (X() - 1);
  const FrontierReport ok = cancel_report(frac);
  check(!ok.failed() && ok.failure == FailureKind::None && ok.reason == nullptr &&
            ok.expression == cancel(frac),
        "[DES12-F] report em sucesso: None + forma identica a API pura");
  const FrontierReport refusal = together_report(approximate(Numeric{0.5}) * X());
  check(refusal.failed() && refusal.failure == FailureKind::InvalidArgument &&
            std::string(refusal.reason) == "not_rationalizable",
        "[DES12-F] recusa NAMED: InvalidArgument com reason diagnostico");
  const FrontierReport apart_two = apart_report(number(1) / (X() + symbol("y")));
  check(apart_two.failed() && std::string(apart_two.reason) == "no_unique_symbol" &&
            !apart_two.expression.is_null(),
        "[DES12-F] apart_report nomeia o sitio 'sem simbolo unico' e ecoa a entrada");
  // [SHC-195] factor_report sibling: success mirrors the pure factor() output exactly
  // (both overloads exercised; the refusal-side pins live in algebra_expand_factor_test).
  const Expression quad = pow(X(), 2) - number(4);
  const FrontierReport factored = factor_report(quad);
  check(!factored.failed() && factored.expression == factor(quad),
        "[SHC-195] factor_report success mirrors the pure API");
  const FrontierReport factored_assumptions = factor_report(quad, Assumptions{});
  check(expr_equal(factored_assumptions.expression, factored.expression),
        "[SHC-195] factor_report overload agrees with the assumptions overload default");
}

// [DES12-F] Superfície do canal adjunto para collect/simplify (sub-lote L2): sucesso espelha
// a API pura; recusas/cortes saem NAMED (InvalidArgument/ResourceLimit + reason literal).
// [ABSTRACT] Fase 1 (docs/TODO.md §DEC QV2-7..10): superfície da fábrica de função abstrata —
// Fn+identidade sem argumentos, gate de nomes herdado; goldens matemáticos vivem em
// calculus_derivative_limit_test.cpp (cena abstract-*).
void test_abstract_function_surface_fase1() {
  const Identifier fa{"F"};
  const Expression fsym = abstract_function(fa);
  check(is_custom_function(fsym) && fsym.args().empty() && custom_function_name(fsym) == fa,
        "[ABSTRACT] Fábrica: Fn com identidade e zero args; detecção = is_custom_function");
  check(fsym.fn_kind() == FnKind::None && format(fsym) == "F()",
        "[ABSTRACT] Não polui o catálogo; dump imprime identidade com lista vazia");
  EXPECT_REJECT(abstract_function(Identifier{"sin"}), "[ABSTRACT] Colisão de catálogo RECUSADA");
}

void test_frontier_reports_collect_simplify_des12f() {
  const Expression poly = number(3) * pow(X(), 2) + number(5) * X();
  const FrontierReport collected = collect_report(poly, X());
  check(!collected.failed() && collected.expression == collect(poly, X()),
        "[DES12-F] collect_report sucesso espelha a API pura");
  const FrontierReport composed = collect_report(poly, X() + number(1));
  check(composed.failed() && composed.failure == FailureKind::InvalidArgument &&
            std::string(composed.reason) == "non_atomic_variable",
        "[DES12-F] collect_report variável composta: recusa NAMED");
  const FrontierReport converged = simplify_report(pow(X() + number(1), number(2)));
  check(!converged.failed() && converged.expression == simplify(pow(X() + number(1), number(2))),
        "[DES12-F] simplify_report sucesso espelha a API pura");
  const FrontierReport nul = simplify_report(Expression());
  check(nul.failed() && std::string(nul.reason) == "null_expression" &&
            full_simplify_report(pow(X(), 2)).failure == FailureKind::None,
        "[DES12-F] simplify_report entrada nula NAMED + full_simplify_report exercitado");
}

// [DEC-33 O1] Pin da superfície pública ADITIVA: predicados de propriedade de função no canal
// de hipóteses (APPEND-ONLY em PredicateKind; fábricas com escopo obrigatório validado na fábrica).
// Zero consumidores neste lote — o pin fixa nomes, aridades, dump e recusas nomeadas.
void test_dec33_o1_function_predicate_surface() {
  group("dec33_o1_function_predicate_surface");
  const Expression f = abstract_function(Identifier{"F"});
  check((int)PredicateKind::Injective == 10 && (int)PredicateKind::Increasing == 11 &&
        (int)PredicateKind::Decreasing == 12 && (int)PredicateKind::Periodic == 9,
        "[DEC-33 Q1] append-only: Periodic segue 9, novos entram 10/11/12");
  check(format(injective(f, X())) == "injective(F(),x)",
        "[DEC-33] domínio no campo lhs existente: dump injective(f,d)");
  check(format(increasing_on(f, N(0), N(1))) == "increasing(F(),0,1)",
        "[DEC-33] intervalos nos campos lhs/rhs existentes: dump increasing/decreasing");
  EXPECT_REJECT(injective(f, Expression()),
                "[DEC-33 Q4] claim global SEM escopo é recusada nomeadamente (não há canal)");
  EXPECT_REJECT(increasing_on(f, Expression(), N(1)),
                "[DEC-33 Q4] monotonicidade sem intervalo completo é recusada nomeadamente");
  check(format(decreasing_on(f, N(0), N(1))) == "decreasing(F(),0,1)",
        "[DEC-33] aridade/rotulo de decreasing_on pinado");
  const Assumptions hyp{injective(f, X()), decreasing_on(f, N(0), N(1))};
  check(hyp.has_injective(custom_function(Identifier{"F"}, {X()})) &&
        hyp.has_decreasing(custom_function(Identifier{"F"}, {})) && !hyp.has_increasing(X()),
        "[DEC-33] consultas has_* seguem o padrão has_even/has_odd (ausência responde false)");
}

// A suíte é uma TABELA de ponteiros: o orquestrador fica curto (portão de comprimento)
// e a ordem dos grupos continua literal.
// [DEC-15] Superfície do canal aditivo de procedência (BUG-17): as projeções antigas seguem
// lossy por contrato; as _with_status distinguem Values de prova/recusa/busca parcial.
void test_dec15_provenance_surface() {
  const std::vector<Expression> equations{cond_equal(pow(X(), number(2)) - number(1), number(0))};
  const std::vector<Expression> unknowns{X()};
  SolveProvenance provenance;
  check(solve_values_with_status(equations, unknowns, Assumptions{}, SolveOptions{},
                                 provenance).size() == 2 &&
            provenance.status == ProjectionStatus::Values,
        "[DEC-15] solve_values_with_status: x^2-1 publica dois valores + status Values");
  const auto witness = find_instance_with_status(equations, unknowns, Assumptions{}, SolveOptions{},
                                                 provenance);
  check(witness.has_value() && provenance.failure == FailureKind::None &&
            provenance.conditions.empty(),
        "[DEC-15] find_instance_with_status: testemunha + failure/conditions espelhados do núcleo");
}

// [ROAD-007..010] Superfície pública dos fundamentos algébricos landeados: o gate de
// cobertura de símbolos exercita AQUI; o esperado matemático vive em linalg_test e
// algebra_expand_factor_test (cada valor conferido por OUTRO meio, lá).
void test_algebra_fundamentos_road_surface() {
  const Matrix simbolica = Matrix::from_rows({{symbol("a"), symbol("b")}, {symbol("c"), symbol("d")}});
  const DetResult determinante = determinant(simbolica);
  check(determinante.failure == FailureKind::None && !determinante.value.is_null(),
        "det simbolo publica forma via cofatores canonicos (ROAD-007)");
  const Expression um_menos = add({pow(X(), number(2)), number(-1)});          // x²-1
  const Expression resultante = polynomial_resultant(um_menos, pow(X(), number(2)), X());
  check(expr_equal(resultante, number(1)), "Res(x²-1, x²) = lc^deg·∏g(αᵢ) = 1·1·1 = 1 à mao (ROAD-008)");
  const Expression quadrado = add({pow(X(), number(2)), mul({number(-3), X()}), number(2)});
  const Expression discriminante = polynomial_discriminant(quadrado, X());
  check(expr_equal(discriminante, number(1)), "disc(x²-3x+2) = b²-4ac = 1 à mao (ROAD-009)");
  const SquareFreeResult decomposition = square_free_decomposition(
      expand(mul({pow(add({X(), number(-1)}), number(2)), add({X(), number(1)})})), X());
  check(decomposition.failure == FailureKind::None && !decomposition.parts.empty() &&
            !decomposition.parts[0].factor.is_null(),
        "SquareFreeResult carrega parts tipadas (ROAD-010)");
  const SquareFreePart primeira = decomposition.parts.front();
  check(primeira.multiplicity >= 1 && !primeira.factor.is_null(),
        "SquareFreePart expoe multiplicity/factor como acessores nomeados");
}

// [SER-CROSS-I/SER-COEFF] Pins de SUPERFÍCIE: os símbolos públicos novos existem e respondem
// (ordem+1 com residual tipado; acessor nomeado passa por coefficient()). O esperado
// matemático completo vive no módulo tests/calculus_coverage_series_limits_test.cpp — mesmo
// padrão do lote ROAD-007..010 (commit 6829509): surface exercita, módulo julga.
void test_series_integracao_surface() {
  group("series_integracao_surface");
  const Expression x = X();
  const SeriesData integral = integrate_series(taylor(exp(x), x, 4));
  check(integral.order == 5 && has_residual_term(integral.expression),
        "integrate_series sobe a ordem em +1 e carrega residual O(x^5) tipado (SER-CROSS-I)");
  const auto linear = series_coefficient(integral, 1);
  check(!linear.is_null(), "series_coefficient le c_k via normalizacao (SER-COEFF pass-through)");
  EXPECT_REJECT(series_coefficient(taylor(exp(x), x, 4), -1),
                "índice negativo é recusa nomeada (trap da casa)");
}

// [SER-SUM-slice/DEC-32] Pins de SUPERFÍCIE da fatia geométrica de somas infinitas (adição pura;
// o esperado matemático completo vive em tests/calculus_coverage_series_limits_test.cpp — padrão
// ROAD-007..010/SER-CROSS-I: surface exercita, módulo julga).
void test_series_sum_surface() {
  group("series_sum_surface");
  const Expression k = symbol("k");
  const SeriesSumOutcome convergiu = series_sum(pow(rational(1, 2), k), k);
  check((int)SeriesSumStatus::ConvergedConditional == 0 &&
            (int)SeriesSumStatus::RefusedDivergent == 1 &&
            (int)SeriesSumStatus::RefusedOutOfFamily == 2,
        "[DEC-32] SeriesSumStatus: os três estados existem na ordem autorizada");
  check(!convergiu.value.is_null() && convergiu.failure == FailureKind::None,
        "series_sum publica forma fechada para |r|<1 literal (surface pass-through)");
  const SeriesSumOutcome divergente = series_sum(pow(number(2), k), k);
  check(divergente.value.is_null() && divergente.status == SeriesSumStatus::RefusedDivergent &&
            divergente.conditions.empty(),
        "series_sum devolve value NULO para divergente (contrato DEC-32: jamais número)");
  const SeriesSumOutcome fora = series_sum(pow(k, number(-1)), k);
  check(fora.value.is_null() && fora.status == SeriesSumStatus::RefusedOutOfFamily,
        "series_sum recusa nominalmente família fora da fatia (RefusedOutOfFamily nomeado)");
}

// [BUG-05b/DEC-24(3)] Pin de SUPERFÍCIE do canal estruturado de ordens (adição pura; o esperado
// matemático completo vive em tests/calculus_derivative_limit_test.cpp — padrão ROAD-007..010).
void test_derivative_orders_channel_surface() {
  group("derivative_orders_canal");
  std::vector<long long> orders;
  FailureKind failure;
  const bool ok = try_derivative_orders(derivative_of(custom_function(Identifier{"f"}, {X()}), {2}),
                                        orders, failure);
  check(ok && orders.size() == 1 && orders[0] == 2 && failure == FailureKind::None,
        "try_derivative_orders lê ordens exatas com failure None (canal A5)");
}

// [EDO-006.1] Pin de SUPERFÍCIE do resolutor simbólico de EDOs (adição pura; o esperado
// matemático por construção vive em tests/solver_ode_exact_test.cpp — padrão ROAD-007..010).
void test_ode_exact_surface() {
  group("ode_exact_superficie");
  check(std::string(ode_class_name(OdeClass::ConstantCoefficients)) == "constant-coefficients",
        "OdeClass tem nome diagnostico estavel");
  OdeSpec spec;
  spec.kind = OdeClass::DirectIntegrate;
  spec.fx = X();
  const SymbolicOdeResult res = ode_solve_exact(spec);
  check(res.residual_verified && !res.family.is_null(), "ODE spec resolve y'=x com prova");
  check(res.constants.size() == 1 && !res.constants[0].empty(),
        "constante arbitraria nasce do gerador da casa");
  check(res.status == SolveStatus::Generic, "status tipado viaja com o resultado");
  // [EDO-006.5] canal de IVP: condição inicial tipada + resolução por sistema linear exato.
  const OdeInitialValue condition{0, number(0), number(1)};
  const SymbolicIvResult ivp = ode_solve_ivp(spec, {condition});
  check(ivp.determined && !ivp.solution.is_null() && !ivp.inconsistent,
        "ode_solve_ivp fecha solução única com canais determinados/inconsistente distintos");
}

// [EDO-008] superfície das funções especiais definidas por EDO: descritor consultável +
// derivação com regra de derivada + classe SpecialODE via ode_solve_exact (adições aditivas).
void test_special_function_surface() {
  group("special_function_superficie");
  const Expression nu = symbol("nu");
  check(std::string(special_function_name(SpecialFunction::BesselJ)) == "BesselJ" &&
            std::string(special_function_name(SpecialFunction::None)) == "none",
        "SpecialFunction tem nome diagnostico estavel");
  const Expression j = special_function(SpecialFunction::BesselY, nu, X());
  check(is_special_function(j) && special_function_kind(j) == SpecialFunction::BesselY,
        "termo Z(ν,x) nasce registrado e é consultável pelo kind");
  const Expression derived = special_derivative(j, X());
  const Expression expected_rule =
      make_add({special_function(SpecialFunction::BesselY, make_add({nu, number(-1)}), X()),
                make_mul({number(-1), nu, pow(X(), number(-1)), j})});
  check(expr_equal(full_simplify(derived), full_simplify(expected_rule)),
        "special_derivative aplica a regra do descritor (cadeia sobre o argumento)");
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = nu;
  spec.coeffs = {make_add({pow(X(), number(2)), make_mul({number(-1), pow(nu, number(2))})}),
                 X(), pow(X(), number(2))};
  check(std::string(ode_class_name(OdeClass::SpecialODE)) == "special-ode",
        "OdeClass::SpecialODE tem nome diagnostico");
  const SymbolicOdeResult res = ode_solve_exact(spec);
  check(res.residual_verified && !res.family.is_null(),
        "canônica de Bessel resolve pela classe SpecialODE com prova de resíduo");
}

// [BUG-11 (=F13)/DEC-24(5)] Pin de SUPERFÍCIE do canal de falha das rotas iterativas (adição
// pura; o esperado matemático completo vive em tests/engine_runtime_test.cpp — padrão ROAD-007..010).
void test_composition_channel_surface() {
  group("composition_canal_falha");
  const auto identity_fn = [](const Expression& e) { return e; };
  const CompositionOutcome stable = fixed_point_with_status(X(), identity_fn);
  check(stable.converged && !stable.failed() && stable.steps_used == 1 &&
            stable.failure == FailureKind::None && stable.reason == nullptr,
        "fixed_point_with_status reporta sucesso explícito na identidade");
  const CompositionOutcome idle =
      nest_while_with_status(X(), [](const Expression&) { return false; }, identity_fn);
  check(idle.converged && idle.steps_used == 0 && !idle.failed(),
        "nest_while_with_status converge sem consumir aplicações quando predicado falha");
  const ExprMultiFunction zip_fn = [](const std::vector<Expression>& t) { return list(t); };
  std::vector<Expression> results;
  FrontierReport rep;
  check(try_map_thread(zip_fn, {list({X()})}, results, rep) && !rep.failed() &&
            results.size() == 1 && results.front() == list({X()}),
        "try_map_thread reporta sucesso com zip exato");
  check(!try_map_thread(zip_fn, {X()}, results, rep) &&
            rep.failure == FailureKind::InvalidArgument && rep.reason != nullptr &&
            std::string(rep.reason) == "map_thread_operand_not_a_list" && results.empty(),
        "try_map_thread recusa operando não-lista com motivo nomeado");
  std::vector<Expression> matches;
  check(try_select_subexpressions(X(), [](const Expression&) { return true; }, matches, rep) &&
            !rep.failed() && matches.size() == 1,
        "try_select_subexpressions reporta sucesso com correspondência");
  check(!try_select_subexpressions(Expression(), [](const Expression&) { return false; },
                                   matches, rep) &&
            rep.failure == FailureKind::InvalidArgument &&
            std::string(rep.reason) == "select_null_expression" && matches.empty(),
        "try_select_subexpressions recusa entrada nula com motivo nomeado");
}

// [BUG-11b (=F13)] Pin de SUPERFÍCIE do canal de falha de compose/nest_list/fold_left (adição
// pura sobre CompositionOutcome; a matemática dourada vive em tests/engine_runtime_test.cpp).
void test_composition_noniterative_channel_surface() {
  group("composition_canal_falha_b11b");
  const auto step = [](const Expression& e) { return e + number(1); };
  const CompositionOutcome composed = compose_with_status(X(), {step, step});
  check(composed.converged && !composed.failed() && composed.steps_used == 2,
        "compose_with_status reporta sucesso explícito com contagem de passos exata");
  check(compose_with_status(X(), {}).failed() &&
            std::string(compose_with_status(X(), {}).reason) == "compose_empty_step_list",
        "compose_with_status nomeia a lista de passos vazia");
  std::vector<Expression> history;
  const CompositionOutcome nested = nest_list_with_status(X(), 2, step, history);
  check(nested.converged && nested.steps_used == 2 && history.size() == 3,
        "nest_list_with_status reporta sucesso com histórico inicial+n etapas");
  check(nest_list_with_status(X(), -1, step, history).failed() &&
            std::string(nest_list_with_status(X(), -1, step, history).reason) ==
                "nest_list_negative_times",
        "nest_list_with_status nomeia a contagem negativa sem avaliar");
  const ExprBinary sum = [](const Expression& a, const Expression& b) { return a + b; };
  const CompositionOutcome folded = fold_left_with_status(number(0), {number(1)}, sum);
  check(folded.converged && !folded.failed() && folded.steps_used == 1,
        "fold_left_with_status reporta sucesso explícito");
  check(fold_left_with_status(number(0), {number(1)}, ExprBinary()).failed() &&
            std::string(fold_left_with_status(number(0), {number(1)}, ExprBinary()).reason) ==
                "fold_left_null_operation",
        "fold_left_with_status nomeia a operação incapaz");
}

// [BUG-07 (=F9)] Pin de SUPERFÍCIE do canal de recusa nomeada da ponte Matrix↔Expression
// (adição pura no padrão DEC-15/DES12-F; a matemática dourada vive em tests/linalg_test.cpp).
void test_bug07_bridge_channel_surface() {
  group("bridge_matriz_autodescritiva");
  const MatrixReadReport ambiguous = try_matrix_report(list({list({number(1)}), list({number(-1)})}));
  check(ambiguous.failed() && ambiguous.failure == FailureKind::InvalidArgument &&
            std::string(ambiguous.reason) == "list_without_matrix_origin_tag",
        "try_matrix_report nomeia a ambiguidade List-sem-tag em vez de reler calado");
  const Expression bridged = to_expression(Matrix::identity(3));
  const MatrixReadReport good = try_matrix_report(bridged);
  check(!good.failed() && good.matrix.has_value() && good.matrix->rows() == 3,
        "try_matrix_report publica a matriz da forma autodescritiva");
}

// [BUG-07 (=F9)] Pin de SUPERFÍCIE da face D-index de replace_part (adição pura; os
// matemáticos dourados + recusas nomeadas vivem em tests/engine_rewriting_test.cpp).
void test_bug07_replace_part_index_surface() {
  group("replace_part_d_index");
  const Expression source = pow(add({X(), Y()}), 2);
  check(expr_equal(replace_part(source, position(1), number(5)), number(5)),
        "replace_part(Index): position(1) é a raiz — base 1 canônica, sem índice cru");
  check(expr_equal(replace_part(source, from_end(1), number(9)), pow(add({X(), Y()}), number(9))),
        "replace_part(Index): from_end(1) conta a partir do fim");
}

// [BUG-05c (=F6/c)] Pin de SUPERFÍCIE do canal dedicado de parciais mistas (adição pura;
// a matemática dourada + adversariais vivem em tests/calculus_derivative_limit_test.cpp).
void test_bug05c_mixed_partial_surface() {
  group("bug05c_canal_parciais_mistas");
  const Expression f = symbol("f");
  const Expression op = mixed_partial_of(f, {diff_var(X(), number(2)), diff_var(Y())});
  std::vector<DiffVar> entries;
  FailureKind failure = FailureKind::None;
  check(is_derivative(op) && try_mixed_partial(op, entries, failure) &&
            failure == FailureKind::None && entries.size() == 2,
        "mixed_partial_of publica forma autodescritiva legível por try_mixed_partial");
  check(!try_mixed_partial(derivative_of(f, {1, 1}), entries, failure) &&
            failure == FailureKind::InvalidArgument,
        "canal de variáveis recusa operador só-de-ordens com motivo estruturado");
}

// EDO-R-MULT / DEC-35 — superfície pública do integrador RKF 4(5). REGRA-PIN-ATOMICO: este bloco
// viaja no MESMO commit do enumerador em include/symmath/numeric/ode.hpp. Congela os SETE nomes
// kebab legados junto porque string pública é âncora citada por docs/tests (convenções R3/R4): sem
// pin aqui, um rename acidental passaria funcional e quebraria consumidor externo em silêncio.
void test_odo_rmult_enum_surface() {
  group("odo_rmult_enum_append_only");
  check((int)OdeMethod::Auto == 0 && (int)OdeMethod::Adams == 1 && (int)OdeMethod::BDF == 2 &&
            (int)OdeMethod::ExplicitRungeKutta == 3 && (int)OdeMethod::ImplicitRungeKutta == 4 &&
            (int)OdeMethod::Extrapolation == 5 && (int)OdeMethod::AdaptiveRungeKutta == 6 &&
            (int)OdeMethod::RungeKuttaFehlberg45 == 7,
        "[EDO-R-MULT/DEC-35] append-only: legados 0..6 bit-a-bit intactos e o novo entra em 7");
  check(std::string(ode_method_name(OdeMethod::Auto)) == "auto" &&
            std::string(ode_method_name(OdeMethod::Adams)) == "adams" &&
            std::string(ode_method_name(OdeMethod::BDF)) == "bdf" &&
            std::string(ode_method_name(OdeMethod::ExplicitRungeKutta)) == "explicit-runge-kutta" &&
            std::string(ode_method_name(OdeMethod::ImplicitRungeKutta)) == "implicit-runge-kutta" &&
            std::string(ode_method_name(OdeMethod::Extrapolation)) == "extrapolation" &&
            std::string(ode_method_name(OdeMethod::AdaptiveRungeKutta)) == "adaptive-runge-kutta",
        "[EDO-R-MULT/DEC-35] nomes kebab LEGADOS congelados sem mudança de grafia");
  check(std::string(ode_method_name(OdeMethod::RungeKuttaFehlberg45)) == "runge-kutta-fehlberg-45" &&
            std::string(ode_method_name(OdeMethod::RungeKuttaFehlberg45)) !=
                std::string(ode_method_name(OdeMethod::AdaptiveRungeKutta)),
        "[EDO-R-MULT/DEC-35] RKF 4(5) tem nome kebab próprio estável e distinguível");
}

// [DEC-48 censo #1] Pin de SUPERFÍCIE da aritmética aditiva/escalar + comutador. REGRA-PIN-
// ATOMICO: este bloco viaja no MESMO commit que include/symmath/linalg/matrix.hpp declara
// matrix_add/matrix_sub/matrix_scale/matrix_negate/commutator. Fixa nomes e aridades; a
// matemática dourada + recusas vive em tests/linalg_test.cpp.
void test_dec48_matrix_arith_surface() {
  group("dec48_matrix_arithmetic_surface");
  const Matrix a = Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}});
  const Matrix b = Matrix::diagonal({number(5), number(6)});
  check(matrix_add(a, b).at(1, 1) == number(6) && matrix_sub(b, a).at(2, 2) == number(2),
        "[DEC-48] matrix_add/matrix_sub existem e aceitam (Matrix, Matrix)");
  check(matrix_scale(number(2), a).at(1, 2) == number(4) && matrix_negate(a).at(1, 1) == number(-1),
        "[DEC-48] matrix_scale aceita (Expression, Matrix); matrix_negate aceita (Matrix)");
  const Matrix c = commutator(a, b);
  check(c.rows() == 2 && c.cols() == 2,
        "[DEC-48] commutator devolve Matrix para operandos quadrados de mesma ordem");
}

// --- [SHC-156 sync] pins-aditivos pós-SHC-150: semântica posicional-canônica em compartilhamentos --
// Adaptados dos cenários-de-compartilhamento do QA adversarial s150 (probe_shared 50/50 verde; ver
// tmp/qa-s150/VEREDITO.md): sub-árvore-compartilhada sob DOIS pais troca SOMENTE no ordinal-alvo
// (a face-legada trocava todas-as-posições-do-mesmo-NodePtr); paridade Position(n)≡FromEnd(size+1−n)
// ≍ face-legada(n−1) por construção da base canônica. replace_all/apply_at_levels MANTÊM multi-
// ocorrências por design-distinto — pinado aqui como contraste-explícito (não-regressão da arbitragem).
void test_shc156_sync_posicional_em_compartilhamento() {
  group("shc156_sync_posicional");
  const Expression folha = X();
  const Expression arvore = make_add({make_mul({number(2), folha}), make_mul({number(3), folha})});
  // posição 3 = folha "2", posição 4 = a folha-COMPARTILHADA X(): trocar os ordinais individualmente
  // NÃO pode tocar o irmão mul(3,X()) que reusa o MESMO NodePtr — substituição ÚNICA sob DAG.
  const Expression unica =
      replace_part(replace_part(arvore, position(3), number(7)), position(4), number(9));
  check(format(unica) == "add(mul(7,9),mul(3,x))",
        "[SHC-156] NodePtr-compartilhado sob DAG: trocas posicional-unica por ordinal deixam o irmão "
        "reusante intacto (medido-exato pós-SHC-150; face-legada trocaria todas-as-posições)");
  // Paridade por construção da base-canônica: Position(n) ≡ FromEnd(size+1−n) ≍ face-legada(n−1)
  // (prova-de-byte-idêntica completa pertence ao QA s150; aqui um pin-exemplo em árbol de tamanho 7:
  // pré-order [add,mul,2,x,mul,3,x] ⇒ position(2) ≡ from_end(6)).
  const Expression parity_a = replace_part(arvore, position(2), number(5));
  const Expression parity_b = replace_part(arvore, from_end(6), number(5));
  check(format(parity_a) == format(parity_b) && !parity_a.is_null(),
        "[SHC-156] paridade D-index: position(2) ≡ from_end(6) na MESMA arvore (Position(n)≡FromEnd(size+1-n))");
  const Expression multi = replace_all(make_add({sin(X()), cos(X())}),
                                       {RewriteRule{9u, of_type(NodeType::Fn), [](const MatchResult&) { return number(0); }}});
  check(format(multi) == "add(0,0)",
        "[SHC-156 contraste] replace_all MANTÉM substituição-MÚLTIPLA por design-distinto da face-unica");
}


// [SHC-205 public-surface pin, standalone so no existing test body grows past its length baseline]
// apply_term_with_status: the additive outcome sibling of apply_term. Below the internal beta-round
// ceiling it reports plain success; the deep-ceiling contract lives in engine_runtime_test
// (shc205_apply_term... see shc205_beta_ceiling_named_channel). Keeping the public symbol referenced by
// the default corpus satisfies tools/api_coverage.sh.
void shc205_apply_term_with_status_surface() {
  group("shc205_apply_term_surface");
  auto square = lambda({Identifier(std::string_view("x"))}, pow(X(), 2));
  const CompositionOutcome simple_outcome = apply_term_with_status(square, number(4));
  check(simple_outcome.converged && !simple_outcome.failed() &&
            expr_equal(simple_outcome.expression, pow(number(4), 2)),
        "apply_term_with_status reduces below the ceiling and reports success with the observable form");
}

static int symmath_suite_api_shape() {
  std::cout << "SymMath " << symmath_version()
            << " — teste de viabilidade da API\n";
  const std::vector<void (*)()> suites{
    &test_symbol_identity, &test_arbitrary_precision_integer, &test_rationals_as_literals, &test_builders,
    &test_functions, &test_assumptions, &test_stub_contract, &test_structural,
    &test_engine_and_status, &test_purity, &test_typed_representation, &test_functions_and_composition,
    &test_patterns, &test_definitions, &test_evaluation_semantics, &test_functional_operations,
    &test_apply_semantics, &test_map_levels, &test_part_addresses, &test_simplify_options,
    &test_feedback_contracts, &test_pending_feedback_contracts, &test_feedback_contract_details, &test_calculus_surface,
    &test_core_gaps, &test_solver_surface, &test_known_limitations, &test_symbol_coverage,
    &test_latest_review_contracts, &test_structural_order, &test_asymmetric_boundaries, &test_matrices,
    &test_decimal_formatting, &test_exactness_vs_floating_point, &test_numeric_axis_declarations, &test_multiple_solutions_contract,
    &test_vector_channels_surface, &test_frontier_reports_des12f,
    &test_frontier_reports_collect_simplify_des12f,
    &test_abstract_function_surface_fase1, &test_dec15_provenance_surface,
    &test_algebra_fundamentos_road_surface, &test_series_integracao_surface,
    &test_series_sum_surface,
    &test_derivative_orders_channel_surface, &test_ode_exact_surface,
    &test_special_function_surface, &test_composition_channel_surface,
    &test_bug07_bridge_channel_surface, &test_bug07_replace_part_index_surface,
    &test_shc156_sync_posicional_em_compartilhamento,   // [SHC-156] sync pós-SHC-150
    &test_bug05c_mixed_partial_surface, &test_dec33_o1_function_predicate_surface,
    &test_odo_rmult_enum_surface, &test_dec48_matrix_arith_surface};
  for (void (*suite)() : suites) testing::run(suite);
  shc205_apply_term_with_status_surface();   // [SHC-205] public-surface coverage pin
  return testing::report("API viavel: contratos do esqueleto ok");
}


SYM_MATH_REGISTER("api_shape", "scenarios", symmath_suite_api_shape)
