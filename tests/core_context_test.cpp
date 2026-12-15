// Módulo core-context: hipóteses (Assumptions), atributos de símbolo e função de complexidade.
// Tudo é valor imutável: with() devolve cópia, jamais muta o original.
#include "harness.hpp"

#include <string>
#include <utility>
#include <vector>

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

// --- SHC-024 / GAP-N: corpus diferencial de bijeção nome<->kind ----------------------
// Produto central do card: para CADA nome emitido por catalog_fn_names(), provar (a) kind único,
// (b) reparse pela borda pública fn_kind_of, (c) roundtrip pela forma impressa por format().
// Sem este corpus o fix reproduz a mascaragem que originou o card (api_shape_test enumera à mão
// só a interseção; ABL-C4-1 provou que nenhum teste depende da ausência de and/or/not).

// Amostra canônica POR KIND via fábricas públicas (A1): uma entrada por FnKind nomeado.
std::vector<std::pair<FnKind, Expression>> shc024_corpus() {
  const Expression x = X();
  return {{FnKind::Sin, sin(x)},          {FnKind::Cos, cos(x)},
          {FnKind::Tan, tan(x)},          {FnKind::ArcSin, arcsin(x)},
          {FnKind::ArcCos, arccos(x)},    {FnKind::ArcTan, arctan(x)},
          {FnKind::Sinh, sinh(x)},        {FnKind::Cosh, cosh(x)},
          {FnKind::Tanh, tanh(x)},        {FnKind::Exp, exp(x)},
          {FnKind::Log, log(x)},          {FnKind::Gamma, gamma(x)},
          {FnKind::Abs, symmath::abs(x)},
          // erf/floor/sign: kinds do catálogo SEM fábrica declarada em header público — o
          // caminho público para nó Fn é make_fn(kind, args).
          {FnKind::Erf, make_fn(FnKind::Erf, {x})},
          {FnKind::Floor, make_fn(FnKind::Floor, {x})},
          {FnKind::Sign, make_fn(FnKind::Sign, {x})},
          {FnKind::BigO, make_fn(FnKind::BigO, {x})},
          {FnKind::EvEqual, cond_equal(x, N(1))},
          {FnKind::EvNotEqual, cond_not_equal(x, N(1))},
          {FnKind::EvLess, cond_less(x, N(0))},
          {FnKind::EvGreater, cond_greater(x, N(0))},
          {FnKind::EvAnd, cond_and({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))})},
          {FnKind::EvOr, cond_or({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))})},
          {FnKind::EvNot, cond_not(cond_less(x, N(0)))}};
}

// Cabeçalho impresso de um nó Fn: prefixo até o primeiro '(' (format emite "nome(args,...)").
std::string shc024_head_token(const Expression& expression) {
  const std::string printed = format(expression);
  const auto paren = printed.find('(');
  return paren == std::string::npos ? printed : printed.substr(0, paren);
}

void test_shc024_bijecao_nome_kind() {
  group("shc024_bijecao_nome_kind");
  // M1 (oráculo independente): a verdade é fn_kind_name — o MESMO switch que imprime; não há
  // tabela paralela no teste. Se algum nome casa com != 1 kind ou fn_kind_of desvia, cai aqui.
  const auto emitted = catalog_fn_names();
  bool bijection_ok = !emitted.empty();
  for (const auto name : emitted) {
    int hits = 0;
    FnKind found = FnKind::None;
    for (int k = static_cast<int>(FnKind::None) + 1; k <= static_cast<int>(FnKind::BigO); ++k) {
      const std::string_view text = fn_kind_name(static_cast<FnKind>(k));
      if (!text.empty() && text == name) { ++hits; found = static_cast<FnKind>(k); }
    }
    if (hits != 1 || fn_kind_of(name) != found) bijection_ok = false;
  }
  check(bijection_ok,
        "[SHC-024] cada nome EMITIDO casa com exatamente UM kind e fn_kind_of devolve esse kind"
        " (incluindo and/or/not, ausentes na medição PRE)");
  // O corpus cobre EXATAMENTE os nomes emitidos (cardinalidade + sobreposição), sem pinar contagem:
  // enumeração futura nova força atualização do corpus — é o portão anti-mascaragem dinâmico.
  const auto corpus = shc024_corpus();
  bool covers_all = corpus.size() == emitted.size();
  for (const auto& entry : corpus)
    if (fn_kind_of(fn_kind_name(entry.first)) != entry.first) covers_all = false;
  check(covers_all, "[SHC-024] corpus tem UMA amostra por nome emitido — cobertura total, não interseção");
  // Fora do catálogo segue recusado: a bijeção não alarga o domínio (sec é açúcar DEC-06=B, não nome).
  check(fn_kind_of("sec") == FnKind::None && fn_kind_of("cot") == FnKind::None &&
            fn_kind_of("NaoExiste") == FnKind::None && fn_kind_of("") == FnKind::None,
        "[SHC-024] nomes fora do catálogo continuam None (contrato de borda preservado)");
}

void test_shc024_roundtrip_format_impresso() {
  group("shc024_roundtrip_format_impresso");
  // (b)+(c) por entrada: o cabeçalho IMPRESSO por format() é reparseado pela borda pública
  // fn_kind_of e recompõe a expressão original estruturalmente (make_fn com o kind lido de volta).
  bool roundtrip_ok = true;
  for (const auto& entry : shc024_corpus()) {
    const std::string head = shc024_head_token(entry.second);
    const std::string name(fn_kind_name(entry.first));
    const Expression rebuilt = make_fn(fn_kind_of(head), entry.second.args());
    if (head != name || fn_kind_of(head) != entry.first || !expr_equal(rebuilt, entry.second))
      roundtrip_ok = false;
  }
  check(roundtrip_ok,
        "[SHC-024] format -> token de cabecalho -> fn_kind_of -> make_fn recomposicao identica"
        " para os 24 nomes medidos no catalogo");
}

void test_shc024_card_case_and_or_not() {
  group("shc024_card_case_and_or_not");
  // Os TRES casos literais do card (cases_cycle_004.tsv c4_g1_*).
  const Expression x = X();
  const Expression logic = cond_and({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))});
  check(format(logic) == "and(==(x,1),not(<(x,0)))" &&
            fn_kind_of("and") == FnKind::EvAnd && fn_kind_of("or") == FnKind::EvOr &&
            fn_kind_of("not") == FnKind::EvNot,
        "[SHC-024 c4_g1] os tres nomes antes mortos leem de volta pelo MESMO formato que os emite");
  // Zona morta fechada: custom_function continua barrado, mas agora por DONO NATIVO legível
  // (antes: emitido pelo format e inerte nos dois sentidos — nem núcleo nem usuário).
  EXPECT_REJECT(custom_function(Identifier{"and"}, {X()}),
                "[SHC-024 c4_deadzone] 'and' como custom ainda é colisão — mas agora com dono nativo EvAnd");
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
  scenario("shc024_bijecao_nome_kind", test_shc024_bijecao_nome_kind);
  scenario("shc024_roundtrip_format_impresso", test_shc024_roundtrip_format_impresso);
  scenario("shc024_card_case_and_or_not", test_shc024_card_case_and_or_not);
  return report("core-context valida");
}

SYM_MATH_REGISTER("core_context", "core", symmath_suite_core_context)
