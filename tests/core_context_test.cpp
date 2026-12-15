// Módulo core-context: hipóteses (Assumptions), atributos de símbolo e função de complexidade.
// Tudo é valor imutável: with() devolve cópia, jamais muta o original.
#include "harness.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_assumptions_consulta() {
  const Assumptions context = assumptions({positive(X()), nonzero(X())});
  check(!context.empty(), "hipótese é valor consultável");
  check(context.has_positive(X()) && context.has_nonzero(X()), "consultas por predicado específicas");
  check(!context.has_real(X()), "predicados ausentes respondem false, não lixo");
  check(std::string(predicate_kind_name(PredicateKind::Positive)) == "positive",
        "kind do predicado tem diagnóstico estável");
}

void test_assumptions_imutaveis() {
  const Assumptions base = assumptions({real(X())});
  const Assumptions extended = base.with(positive(X()));
  check(base.size() == 1 && extended.size() == 2, "with() devolve NOVO valor, original intacto");
  check(!base.has_positive(X()) && extended.has_positive(X()), "隔离 entre os dois valores");
  const Assumptions joined = base && assumptions({nonzero(X())});
  check(joined.size() == 2 && conjunction(base, assumptions({integer(N(1))})).size() == 2,
        "operador&& e conjunction produzem conjunção por valor");
}

void test_assumptions_derivacao() {
  // COR-07: unica inferencia sound — greater(x, c) com c racional >= 0 prova positive(x).
  const Assumptions declared = assumptions({positive(X())});
  check(declared.implies_positive(X()), "positivo declarado implica positivo (consulta direta)");
  const Assumptions ordered = assumptions({greater(X(), N(0))});
  check(ordered.implies_positive(X()) && ordered.has_positive(X()),
        "greater(x,0) alimenta a guarda de positivity (inferência sound)");
  const Assumptions ordered_positive_bound = assumptions({greater(X(), rational(3, 2))});
  check(ordered_positive_bound.has_positive(X()), "greater(x, 3/2) tambem prova positive(x)");
  const Assumptions negative_bound = assumptions({greater(X(), N(-1))});
  check(!negative_bound.has_positive(X()) && !negative_bound.implies_positive(X()),
        "adversarial: greater(x,-1) nao prova positivity");
  const Assumptions symbolic_bound = assumptions({greater(X(), Y())});
  check(!symbolic_bound.has_positive(X()), "cota não-racional nada prova (ausência honesta)");
  const Assumptions eq = assumptions({equal(X(), N(2))});
  check(eq.has_equal(X(), N(2)), "igualdade parametrizada é consultável");
  check(!eq.has_positive(X()), "equal(nao-related) permanece intacto");
  check(!format(less(X(), Y())).empty(),
        "impressão de hipótese existe (forma é contrato do formatador)");
}

// [DEC-33 O1] Predicados de propriedade de função no canal de hipóteses:
// Injective/Increasing/Decreasing APPEND-ONLY em PredicateKind + fábricas com ESCOPO
// OBRIGATÓRIO validado na fábrica (escopo nulo => recusa nomeada, nunca valor silencioso).
// Este lote tem ZERO consumidores: afirmação-only (declara/consulta/imutabilidade);
// o contrato "nao ha inferencia neste estagio" do cabeçalho permanece literal.
void test_dec33_enum_append_only() {
  group("dec33_o1_enum_append_only");
  // Discriminante contra reordenação/renumeração: valores numéricos ANTIGOS ficam idênticos
  // bit-a-bit (dump PRE-lote medido em tmp/probe-dec33/enum_PRE.txt: Real=0..Periodic=9;
  // precedente landed c19c8ff append Even/Odd/Periodic sem tocar os anteriores).
  check((int)PredicateKind::Real == 0 && (int)PredicateKind::Integer == 1 &&
        (int)PredicateKind::Positive == 2 && (int)PredicateKind::Nonzero == 3 &&
        (int)PredicateKind::Greater == 4 && (int)PredicateKind::Less == 5 &&
        (int)PredicateKind::Equal == 6 && (int)PredicateKind::Even == 7 &&
        (int)PredicateKind::Odd == 8 && (int)PredicateKind::Periodic == 9,
        "[DEC-33 Q1] APPEND-ONLY: os dez valores antigos mantêm seus números exatos");
  check((int)PredicateKind::Injective == 10 && (int)PredicateKind::Increasing == 11 &&
        (int)PredicateKind::Decreasing == 12,
        "[DEC-33 Q1] novos kinds ENTRAM NO FIM da enumeração (10/11/12)");
  check(std::string(predicate_kind_name(PredicateKind::Injective)) == "injective" &&
        std::string(predicate_kind_name(PredicateKind::Increasing)) == "increasing" &&
        std::string(predicate_kind_name(PredicateKind::Decreasing)) == "decreasing" &&
        std::string(predicate_kind_name(PredicateKind::Periodic)) == "periodic",
        "[DEC-33] nomes impressos seguem a convenção dos existentes (even/odd/periodic)");
}

void test_dec33_escopo_obrigatorio() {
  group("dec33_o1_escopo_recusa_nomeada");
  // M1/A2: toda recusa é AFIRMAÇÃO via EXPECT_REJECT (canal nomeado, ambos os modos).
  // Impossibilidade de claim GLOBAL: não existe overload injective(f)/increasing_on(f,I) sem
  // escopo — a sintaxe já impede; o canal runtime prova o caso escopo-explícito-nulo.
  const Expression f = abstract_function(Identifier{"F"});
  EXPECT_REJECT(injective(f, Expression()),
                "[DEC-33 Q4] injective SEM domínio explícito é RECUSADA (claim global = S1: "
                "sin não é injetora em R e exp não é injetora em C)");
  EXPECT_REJECT(injective(Expression(), X()), "[DEC-33 O1] sujeito nulo é recusado na fábrica");
  EXPECT_REJECT(increasing_on(f, Expression(), N(1)),
                "[DEC-33 Q4] increasing_on exige lhs (limite inferior) não-nulo");
  EXPECT_REJECT(increasing_on(f, N(0), Expression()),
                "[DEC-33 Q4] increasing_on exige rhs (limite superior) não-nulo");
  EXPECT_REJECT(increasing_on(Expression(), N(0), N(1)),
                "[DEC-33 O1] increasing_on com sujeito nulo é recusado");
  EXPECT_REJECT(decreasing_on(f, Expression(), N(1)),
                "[DEC-33 Q4] decreasing_on exige lhs não-nulo");
  EXPECT_REJECT(decreasing_on(f, N(0), Expression()),
                "[DEC-33 Q4] decreasing_on exige rhs não-nulo");
  EXPECT_REJECT(decreasing_on(Expression(), N(0), N(1)),
                "[DEC-33 O1] decreasing_on com sujeito nulo é recusado");
}

void test_dec33_consultas_puras() {
  group("dec33_o1_consultas_puras");
  const Expression f = abstract_function(Identifier{"F"});
  const Assumptions base = assumptions({injective(f, X())});
  // Espelha has_even/has_odd: casa pelas DUAS formas de declaração (token fn_identity ou igualdade estrutural).
  check(base.has_injective(custom_function(Identifier{"F"}, {X()})),
        "[DEC-33] has_injective casa entre forma aplicada e forma abstrata (padrão has_even)");
  check(!base.has_injective(X()) && !base.has_increasing(custom_function(Identifier{"F"}, {})),
        "consultas ausentes respondem false, não lixo");
  const Assumptions extended = base.with(increasing_on(f, N(0), X()));
  check(extended.has_increasing(custom_function(Identifier{"F"}, {})) &&
        !base.has_increasing(custom_function(Identifier{"F"}, {})),
        "imutável: with() ativa a consulta só no NOVO valor (original intacto)");
  const Assumptions joined = base && assumptions({decreasing_on(f, N(0), X())});
  check(joined.has_decreasing(custom_function(Identifier{"F"}, {})) &&
        joined.has_injective(custom_function(Identifier{"F"}, {})),
        "conjunção compõe coleções: só o declarado existe, sem inference extra");
  // Par contraditório increasing+decreasing no MESMO intervalo: no padrão parity_contradiction o
  // canal NOMEADO vive no consumidor (simplify); aqui, sem consumidor neste lote, a dupla fica
  // declarada e INERTE — limite residual documentado, nada colapsa nem recalcula.
  const Assumptions contradicted =
      assumptions({increasing_on(f, N(0), X()), decreasing_on(f, N(0), X())});
  check(contradicted.has_increasing(custom_function(Identifier{"F"}, {})) &&
        contradicted.has_decreasing(custom_function(Identifier{"F"}, {})),
        "[DEC-33] par contraditório convive como declaração pura (zero consumidores = inerte)");
  // Função nativa COM escopo declarado é expressível (axioma do usuário); sem escopo não há canal.
  check(assumptions({injective(sin(X()), X())}).has_injective(sin(X())),
        "[DEC-33] sin injetora SOB domínio declarado entra como axioma (só com escopo)");
}

void test_dec33_nomes_impressos() {
  group("dec33_o1_nomes_impressos");
  // Goldens calculados à mão (M1): rótulo do kind + args nos campos existentes.
  // subject abstrato F imprime "F()" (contrato pinado em api_shape); domínio x imprime "x".
  const Expression f = abstract_function(Identifier{"F"});
  check(format(injective(f, X())) == "injective(F(),x)",
        "[DEC-33] dump de injective(f, dominio): escopo no campo lhs visível");
  check(format(increasing_on(f, N(0), X())) == "increasing(F(),0,x)",
        "[DEC-33] dump de increasing_on(f, lo, hi)");
  check(format(decreasing_on(f, N(1), X())) == "decreasing(F(),1,x)",
        "[DEC-33] dump de decreasing_on(f, lo, hi)");
  // Golden calculado à mão: dump canônico de soma é a forma crua add(lhs,rhs).
  check(format(injective(f, add({X(), N(1)}))) == "injective(F(),add(x,1))",
        "domínio simbólico (qualquer expressão não-nula) imprime sem perda");
}

void test_power_expand_inferencia_golden() {
  // Golden COR-07: Greater(x,0) agora alimenta a guarda do power_expand.
  const Expression result =
      power_expand(pow(mul({X(), Y()}), rational(1, 2)),
                   assumptions({greater(X(), N(0)), positive(Y())}));
  check(result == mul({sqrt(X()), sqrt(Y())}),
        "power_expand: (x·y)^½=√x·√y sob greater(x,0)&&positive(y)");
  check(power_expand(pow(mul({X(), Y()}), rational(1, 2)),
                     assumptions({greater(X(), N(-1)), positive(Y())})) ==
            pow(mul({X(), Y()}), rational(1, 2)),
        "adversarial: greater(x,-1) deixa power_expand fiel à entrada");
}

void test_politicas() {
  check(std::string(condition_policy_name(ConditionPolicy::RejectConditional)) == "reject-conditional",
        "política de condições tem nome diagnosticável");
}

void test_atributos_simbolo() {
  const SymbolAttributes attrs = attributes({Attribute::Orderless, Attribute::Flat});
  check(attrs.has(Attribute::Orderless) && attrs.has(Attribute::Flat), "atributos declarados reconhecidos");
  check(!attrs.has(Attribute::Listable), "atributo ausente responde false");
  const SymbolAttributes narrowed = attrs.without(Attribute::Flat);
  check(narrowed.has(Attribute::Orderless) && !narrowed.has(Attribute::Flat),
        "without() devolve valor novo com um atributo a menos");
  check(std::string(attribute_name(Attribute::Orderless)) != "", "nome do atributo para relatório");
}

void test_complexidade() {
  const ComplexityFunction by_nodes = node_count_cost();
  const ComplexityFunction by_leaves = leaf_count_cost();
  const Expression flat = add({X(), Y(), N(1)});
  const Expression nested = pow(add({X(), Y()}), 3);
  check(evaluate_cost(by_nodes, flat) > evaluate_cost(by_nodes, X()), "custo cresce com a árvore");
  check(evaluate_cost(by_nodes, nested) == evaluate_cost(by_leaves, nested),
        "hoje os dois critérios equivalem — folha/cabeçalho ainda não distingue (declarado no código)");
  const ComplexityFunction penalized = with_penalty(by_nodes,
      [](const Expression& e) { return e.type() == NodeType::Pow ? 100 : 0; });
  check(evaluate_cost(penalized, nested) > evaluate_cost(by_nodes, nested),
        "with_penalty compõe de forma injetável (sem heurística escondida)");
  check(evaluate_cost(by_nodes, X()) == evaluate_cost(by_nodes, X()),
        "avaliação de custo é determinística (contrato funcional C1)");
}

}  // namespace

static int symmath_suite_core_context() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-context\n";
  scenario("assumptions_consulta", test_assumptions_consulta);
  scenario("assumptions_imutaveis", test_assumptions_imutaveis);
  scenario("assumptions_derivacao", test_assumptions_derivacao);
  scenario("power_expand_inferencia", test_power_expand_inferencia_golden);
  scenario("politicas", test_politicas);
  scenario("dec33_o1_enum_append_only", test_dec33_enum_append_only);
  scenario("dec33_o1_escopo_recusa", test_dec33_escopo_obrigatorio);
  scenario("dec33_o1_consultas", test_dec33_consultas_puras);
  scenario("dec33_o1_nomes_impressos", test_dec33_nomes_impressos);
  scenario("atributos_simbolo", test_atributos_simbolo);
  scenario("complexidade", test_complexidade);
  return report("core-context valida");
}

SYM_MATH_REGISTER("core_context", "core", symmath_suite_core_context)
