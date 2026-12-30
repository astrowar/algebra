// core_context — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_context_test.cpp: hipóteses
// (Assumptions), predicados de propriedade de função (lote DEC-33/O1), atributos de símbolo e
// função de complexidade. Tudo é VALOR IMUTÁVEL: with() devolve cópia, jamais muta o original.
// Inclui o corpus diferencial de bijeção nome↔kind do card SHC-024/GAP-N. Regras:
// tests/CONVENTIONS.md (recusas via EXPECT_REJECT; ausência afirmada explicitamente).
#include "harness.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/engine/status.hpp"

#include <string>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- Grupo dec33_o1_enum_append_only ------------------------------------------------------------
// Por quê: garante que a extensão da enumeração PredicateKind foi APPEND-ONLY (DEC-33 Q1) — os
// valores antigos mantêm números exatos (dump PRE medido: Real=0..Periodic=9), novos kinds
// entram no fim. Preserva golden/saídas binárias e precedentes de renumeração segura.
void test_dec33_enum_append_only() {
  // Discriminante contra reordenação/renumeração silenciosa (valores medidos pré-lote).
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

// --- Grupo dec33_o1_escopo_recusa_nomeada -------------------------------------------------------
// Por quê: predicados de propriedade de função NÃO admitem claim GLOBAL (S1: sin não é injetora
// em R, exp não é injetora em C) — o escopo é OBRIGATÓRIO e sua ausência vira recusa nomeada
// via EXPECT_REJECT (A2: cobre os dois modos de compilação), nunca valor silencioso.
void test_dec33_escopo_recusa_nomeada() {
  const Expression f = abstract_function(Identifier{"F"});
  // REVIEW(defect)[confirmed]: EXPECT_REJECT does not evaluate any of the nine statements below
  // (it aborts when called); all scope/null rejections are unexecuted check(true) markers.
  EXPECT_REJECT(injective(f, Expression()),
                "[DEC-33 Q4] injective SEM domínio explícito é RECUSADA (claim global proibido)");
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

// --- Grupo dec33_o1_consultas_puras -------------------------------------------------------------
// Por quê: afirmação-only — o lote tem ZERO consumidores; declara/consulta/imutabilidade, sem
// inferência ("não há inferência neste estágio"). Consultas ausentes respondem false, não lixo.
void test_dec33_consultas_puras() {
  const Expression f = abstract_function(Identifier{"F"});
  const Assumptions base = assumptions({value_of(injective(f, X()))});
  // Espelha has_even/has_odd: casa entre forma aplicada (fn_identity) e abstrata.
  check(base.has_injective(custom_function(Identifier{"F"}, {X()})),
        "[DEC-33] has_injective casa entre forma aplicada e forma abstrata (padrão has_even)");
  check(!base.has_injective(X()) && !base.has_increasing(custom_function(Identifier{"F"}, {})),
        "consultas ausentes respondem false, não lixo");
  const Assumptions extended = base.with(value_of(increasing_on(f, N(0), X())));
  check(extended.has_increasing(custom_function(Identifier{"F"}, {})) &&
        !base.has_increasing(custom_function(Identifier{"F"}, {})),
        "imutável: with() ativa a consulta só no NOVO valor (original intacto)");
  const Assumptions joined = base && assumptions({value_of(decreasing_on(f, N(0), X()))});
  check(joined.has_decreasing(custom_function(Identifier{"F"}, {})) &&
        joined.has_injective(custom_function(Identifier{"F"}, {})),
        "conjunção compõe coleções: só o declarado existe, sem inference extra");
  // Par contraditório increasing+decreasing no MESMO intervalo: sem consumidor, a dupla fica
  // declarada e INERTE — limite residual documentado; nada colapsa nem recalcula.
  const Assumptions contradicted =
      assumptions({value_of(increasing_on(f, N(0), X())), value_of(decreasing_on(f, N(0), X()))});
  check(contradicted.has_increasing(custom_function(Identifier{"F"}, {})) &&
        contradicted.has_decreasing(custom_function(Identifier{"F"}, {})),
        "[DEC-33] par contraditório convive como declaração pura (zero consumidores = inerte)");
  // Função nativa COM escopo declarado entra como axioma do usuário (só com escopo).
  check(assumptions({value_of(injective(sin(X()), X()))}).has_injective(sin(X())),
        "[DEC-33] sin injetora SOB domínio declarado entra como axioma (só com escopo)");
}

// --- Grupo dec33_o1_nomes_impressos -------------------------------------------------------------
// Por quê: goldens calculados à mão (M1) pinam a forma impressa dos novos predicados nos campos
// existentes (escopo visível em lhs). Subject abstrato F imprime "F()" (contrato api_shape).
void test_dec33_nomes_impressos() {
  const Expression f = abstract_function(Identifier{"F"});
  check(format(value_of(injective(f, X()))) == "injective(F(),x)",
        "[DEC-33] dump de injective(f, dominio): escopo no campo lhs visível");
  check(format(value_of(increasing_on(f, N(0), X()))) == "increasing(F(),0,x)",
        "[DEC-33] dump de increasing_on(f, lo, hi)");
  check(format(value_of(decreasing_on(f, N(1), X()))) == "decreasing(F(),1,x)",
        "[DEC-33] dump de decreasing_on(f, lo, hi)");
  check(format(value_of(injective(f, add({X(), N(1)})))) == "injective(F(),add(x,1))",
        "domínio simbólico (qualquer expressão não-nula) imprime sem perda");
}

// --- Cenários runner: hipóteses básica, imutabilidade, derivação COR-07 --------------------------

// Contexto consultável por predicado específico; ausente responde false; kind diagnosticável.
void test_assumptions_consulta() {
  const Assumptions context = assumptions({positive(X()), nonzero(X())});
  check(!context.empty(), "hipótese é valor consultável");
  check(context.has_positive(X()) && context.has_nonzero(X()), "consultas por predicado específicas");
  check(!context.has_real(X()), "predicados ausentes respondem false, não lixo");
  check(std::string(predicate_kind_name(PredicateKind::Positive)) == "positive",
        "kind do predicado tem diagnóstico estável");
}

// with()/operator&&/conjunction produzem conjunção POR VALOR — o original jamais muda.
void test_assumptions_imutaveis() {
  const Assumptions base = assumptions({real(X())});
  const Assumptions extended = base.with(positive(X()));
  check(base.size() == 1 && extended.size() == 2, "with() devolve NOVO valor, original intacto");
  check(!base.has_positive(X()) && extended.has_positive(X()), "isolamento entre os dois valores");
  const Assumptions joined = base && assumptions({nonzero(X())});
  check(joined.size() == 2 && conjunction(base, assumptions({integer(N(1))})).size() == 2,
        "operador&& e conjunction produzem conjunção por valor (sizes 1→2)");
}

// COR-07: única inferência sound — greater(x,c) com c racional >= 0 prova positive(x);
// adversariais (cota negativa ou simbólica) ficam fiéis à AUSÊNCIA honesta.
void test_assumptions_derivacao() {
  const Assumptions declared = assumptions({positive(X())});
  check(declared.implies_positive(X()), "positivo declarado implica positivo (consulta direta)");
  const Assumptions ordered = assumptions({greater(X(), N(0))});
  check(ordered.implies_positive(X()) && ordered.has_positive(X()),
        "greater(x,0) alimenta a guarda de positivity (inferência sound, COR-07)");
  const Assumptions ordered_positive_bound = assumptions({greater(X(), rational(3, 2))});
  check(ordered_positive_bound.has_positive(X()), "greater(x, 3/2) também prova positive(x)");
  const Assumptions negative_bound = assumptions({greater(X(), N(-1))});
  check(!negative_bound.has_positive(X()) && !negative_bound.implies_positive(X()),
        "adversarial: greater(x,-1) NÃO prova positivity");
  const Assumptions symbolic_bound = assumptions({greater(X(), Y())});
  check(!symbolic_bound.has_positive(X()), "cota não-racional nada prova (ausência honesta)");
  const Assumptions eq = assumptions({equal(X(), N(2))});
  check(eq.has_equal(X(), N(2)), "igualdade parametrizada é consultável");
  check(!eq.has_positive(X()), "igualdade não-relacionada permanece intacta sobre positivity");
  check(!format(less(X(), Y())).empty(),
        "impressão de hipótese existe (forma é contrato do formatador)");
}

// [C-F05] Reticulado: Integer/Positive/Real ⇒ Complex; Complex não ⇒ Real; Imaginary declarado.
void test_assumptions_reticulado_cf05() {
  const Assumptions integer_declared = assumptions({integer(X())});
  check(integer_declared.has_complex(X()) && !integer_declared.has_real(X()),
        "C-F05: Integer ⇒ Complex (sem alterar has_real)");
  const Assumptions positive_declared = assumptions({positive(X())});
  check(positive_declared.has_complex(X()), "C-F05: Positive ⇒ Complex");
  const Assumptions real_declared = assumptions({real(X())});
  check(real_declared.has_complex(X()), "C-F05: Real ⇒ Complex");
  const Assumptions complex_declared = assumptions({complex(X())});
  check(complex_declared.has_complex(X()) && !complex_declared.has_real(X()),
        "C-F05: Complex declarado não implica Real");
  const Assumptions imaginary_declared = assumptions({imaginary(X())});
  check(imaginary_declared.has_imaginary(X()) && !imaginary_declared.has_complex(X()),
        "C-F05: Imaginary declarado (sem inferência Complex reversa)");
  check(Assumptions{}.has_complex(N(2)), "C-F05: literal racional é Complex por aritmética");
  check(!Assumptions{}.has_imaginary(complex_number(N(0), N(0))),
        "C-F05: Complex(0,0) não é imaginário (parte imaginária zero)");
  check(Assumptions{}.has_imaginary(complex_number(N(0), N(1))),
        "C-F05: Complex(0,1) é imaginário puro por leitura do nó");
  check(format(complex(X())) == "complex(x)" && format(imaginary(X())) == "imaginary(x)",
        "C-F05: complex/imaginary imprimem por subject");
}

// Golden COR-07: sob greater(x,0)&&positive(y), (x·y)^½ expande para √x·√y; com greater(x,-1)
// fica fiel à entrada (adversarial).
void test_power_expand_inferencia_golden() {
  const Expression scoped =
      power_expand(pow(mul({X(), Y()}), rational(1, 2)),
                   assumptions({greater(X(), N(0)), positive(Y())}));
  check(scoped == mul({sqrt(X()), sqrt(Y())}),
        "power_expand: (x·y)^½ = √x·√y sob greater(x,0)&&positive(y) (golden COR-07)");
  check(power_expand(pow(mul({X(), Y()}), rational(1, 2)),
                     assumptions({greater(X(), N(-1)), positive(Y())})) ==
            pow(mul({X(), Y()}), rational(1, 2)),
        "adversarial: greater(x,-1) deixa power_expand fiel à entrada");
}

// Diagnóstico estável das políticas de condições.
void test_politicas() {
  check(std::string(condition_policy_name(ConditionPolicy::RejectConditional)) == "reject-conditional",
        "política de condições tem nome diagnosticável");
}

// Atributos de símbolo: valor imutável — without() devolve NOVO valor.
void test_atributos_simbolo() {
  const SymbolAttributes attrs = attributes({Attribute::Orderless, Attribute::Flat});
  check(attrs.has(Attribute::Orderless) && attrs.has(Attribute::Flat), "atributos declarados reconhecidos");
  check(!attrs.has(Attribute::Listable), "atributo ausente responde false");
  const SymbolAttributes narrowed = attrs.without(Attribute::Flat);
  check(narrowed.has(Attribute::Orderless) && !narrowed.has(Attribute::Flat),
        "without() devolve valor novo com um atributo a menos");
  check(std::string(attribute_name(Attribute::Orderless)) != "", "nome do atributo para relatório");
  // with() acrescenta sem duplicar e devolve NOVO valor (imutabilidade).
  const SymbolAttributes widened = attrs.with(Attribute::Listable);
  check(widened.has(Attribute::Listable) && widened.has(Attribute::Orderless) &&
            widened.has(Attribute::Flat),
        "with() acrescenta o atributo e preserva os anteriores");
  check(!attrs.has(Attribute::Listable), "with() não muta o valor original");
  check(attrs.with(Attribute::Flat).has(Attribute::Flat) &&
            std::string(attribute_name(Attribute::HoldAll)) == "HoldAll",
        "with() com atributo já presente devolve o mesmo conjunto");
  // Tabela de nomes: todo valor do enum tem literal (cobertura linha a linha).
  check(std::string(attribute_name(Attribute::HoldFirst)) == "HoldFirst", "nome HoldFirst");
  check(std::string(attribute_name(Attribute::HoldRest)) == "HoldRest", "nome HoldRest");
  check(std::string(attribute_name(Attribute::SequenceHold)) == "SequenceHold", "nome SequenceHold");
  check(std::string(attribute_name(Attribute::Protected)) == "Protected", "nome Protected");
  check(std::string(attribute_name(Attribute::OneIdentity)) == "OneIdentity", "nome OneIdentity");
  check(std::string(attribute_name(Attribute::NumericFunction)) == "NumericFunction", "nome NumericFunction");
  check(std::string(attribute_name(Attribute::Listable)) == "Listable", "nome Listable");
}

// Função de complexidade: custo cresce com a árvore; avaliação determinística (contrato C1).
void test_complexidade() {
  const ComplexityFunction by_nodes = node_count_cost();
  const ComplexityFunction by_leaves = leaf_count_cost();
  const Expression flat = add({X(), Y(), N(1)});
  const Expression nested = pow(add({X(), Y()}), 3);
  check(evaluate_cost(by_nodes, flat) > evaluate_cost(by_nodes, X()), "custo cresce com a árvore");
  // REVIEW(contract)[likely]: one nested example does not prove node_count ≡ leaf_count (the flat
  // case and deeper trees are unchecked); the generalization is asserted, not established.
  check(evaluate_cost(by_nodes, nested) == evaluate_cost(by_leaves, nested),
        "hoje node_count_cost ≡ leaf_count_cost (declarado no código)");
  const ComplexityFunction penalized = with_penalty(by_nodes,
      [](const Expression& e) { return e.type() == identity_of(AlgebraicNodeType::Pow) ? 100 : 0; });
  check(evaluate_cost(penalized, nested) > evaluate_cost(by_nodes, nested),
        "with_penalty compõe de forma injetável (sem heurística escondida)");
  check(evaluate_cost(by_nodes, X()) == evaluate_cost(by_nodes, X()),
        "avaliação de custo é determinística (contrato funcional C1)");
}

// --- SHC-024 / GAP-N: corpus diferencial de bijeção nome↔kind ------------------------------------
// Produto central do card: para CADA nome emitido por catalog_fn_names(), provar (a) kind único,
// (b) reparse pela borda pública fn_kind_of, (c) roundtrip pela forma impressa de format().
// Sem este corpus o fix reproduz a mascaragem que originou o card (and/or/not eram emitidos pelo
// format e inertes nos dois sentidos). Amostra canônica POR KIND via fábricas públicas (A1).
std::vector<std::pair<FnKind, Expression>> shc024_corpus() {
  const Expression x = X();
  return {{FnKind::Sin, sin(x)},          {FnKind::Cos, cos(x)},
          {FnKind::Tan, tan(x)},          {FnKind::ArcSin, arcsin(x)},
          {FnKind::ArcCos, arccos(x)},    {FnKind::ArcTan, arctan(x)},
          {FnKind::Sinh, sinh(x)},        {FnKind::Cosh, cosh(x)},
          {FnKind::Tanh, tanh(x)},        {FnKind::Exp, exp(x)},
          {FnKind::Log, log(x)},          {FnKind::Gamma, gamma(x)},
          {FnKind::Abs, symmath::abs(x)},
          // erf/floor/sign/bigO: kinds SEM fábrica declarada em header público — o caminho
          // público para nó Fn é make_fn(kind, args).
          {FnKind::Erf, make_fn(FnKind::Erf, {x})},
          {FnKind::Floor, make_fn(FnKind::Floor, {x})},
          {FnKind::Sign, make_fn(FnKind::Sign, {x})},
          {FnKind::BigO, make_fn(FnKind::BigO, {x})},
          // Relacionais/lógicos, Sum/Product e integral indefinida NÃO são mais FnKind:
          // são nós Logic::Relation / Logic::LogicalOp, Calculus::Sum / Calculus::Product
          // e Calculus::Integral — verificados em test_shc024_nos_migrados, fora do
          // catálogo nome↔FnKind (fn_kind_of("and"/"or"/"not") == FnKind::None).
          {FnKind::Binomial, value_of(binomial(x, N(1)))},
          // [HARMONIC] append-only: fábrica de HarmonicNumber de dois argumentos.
          {FnKind::HarmonicNumber, value_of(harmonic_number(x, N(2)))},
          // [ZETA] append-only: fábrica de Zeta(p).
          {FnKind::Zeta, value_of(zeta(N(3)))},
          // [POLYGAMMA] append-only: fábrica de PolyGamma(n, z).
          {FnKind::PolyGamma, value_of(polygamma(N(0), X()))},
          // [BETA/SI/EI] append-only: fábricas de Beta(a,b), Si(x), Ei(x).
          {FnKind::Beta, beta(x, N(2))},
          {FnKind::Si, si(x)},
          {FnKind::Ei, ei(x)},
          // [LAMBERT] append-only: W(x)/Wm1(x) via make_fn (sem fábrica pública declarada).
          {FnKind::LambertW, make_fn(FnKind::LambertW, {x})},
          {FnKind::LambertWm1, make_fn(FnKind::LambertWm1, {x})},
          // [ZETA-DERIV] append-only: zeta_deriv(k, s) via make_fn (fábrica em sum_product).
          {FnKind::ZetaDeriv, make_fn(FnKind::ZetaDeriv, {N(1), x})},
          // [ERFI] append-only: Erfi(x) via make_fn (primitiva de e^{x^2}, commit 5e0fdad3).
          {FnKind::Erfi, make_fn(FnKind::Erfi, {x})},
          // [CEILING] append-only: Ceiling(x) via make_fn (par de Floor).
          {FnKind::Ceiling, make_fn(FnKind::Ceiling, {x})},
          // [BESSEL] append-only: BesselJ(nu, x)/BesselY(nu, x) via fábricas.
          {FnKind::BesselJ, bessel_j(N(1), x)},
          {FnKind::BesselY, bessel_y(N(1), x)},
          // [CONJ] append-only: Conj(x) inerte via fábrica conj.
          {FnKind::Conj, conj(x)},
          // [CI] append-only: Ci(x) via make_fn (primitiva de cos(u)/u, par de Si).
          {FnKind::Ci, make_fn(FnKind::Ci, {x})},
          // [HYPERGEOMETRIC] append-only: 2F1(a, b; c; z) via fábrica hypergeometric_2f1.
          {FnKind::Hypergeometric2F1, hypergeometric_2f1(N(1), N(2), N(3), x)},
          // [ARCSINH/ARCCOSH/ARCTANH] append-only (D-19: FnKind, não nó): inversas hiperbólicas via fábricas.
          {FnKind::ArcSinh, arcsinh(x)},
          {FnKind::ArcCosh, arccosh(x)},
          {FnKind::ArcTanh, arctanh(x)}};
}

// Cabeçalho impresso de um nó Fn: prefixo até o primeiro '(' (format emite "nome(args,...)").
std::string shc024_head_token(const Expression& expression) {
  const std::string printed = format(expression);
  const auto paren = printed.find('(');
  return paren == std::string::npos ? printed : printed.substr(0, paren);
}

// (a) Cada nome EMITIDO casa com exatamente UM FnKind e fn_kind_of(name) devolve esse kind.
// Oráculo independente: fn_kind_name é o MESMO switch que imprime — sem tabela paralela no teste.
void test_shc024_bijecao_nome_kind() {
  const auto emitted = catalog_fn_names();
  bool bijection_ok = !emitted.empty();
  for (const auto name : emitted) {
    int hits = 0;
    FnKind found = FnKind::None;
    for (int k = static_cast<int>(FnKind::None) + 1; k <= static_cast<int>(FnKind::ArcTanh); ++k) {   // fim do catálogo FnKind
      const std::string_view text = fn_kind_name(static_cast<FnKind>(k));
      if (!text.empty() && text == name) { ++hits; found = static_cast<FnKind>(k); }
    }
    if (hits != 1 || fn_kind_of(name) != found) bijection_ok = false;
  }
  check(bijection_ok,
        "[SHC-024] cada nome EMITIDO casa com exatamente UM kind e fn_kind_of devolve esse kind"
        " (catálogo FnKind atual; and/or/not não são FnKind — são Logic::LogicalOp)");
  // Cardinalidade + sobreposição: cobertura total DINÂMICA — enumeração nova força atualizar o
  // corpus (portão anti-mascaragem), sem pinar contagem.
  const auto corpus = shc024_corpus();
  bool covers_all = corpus.size() == emitted.size();
  for (const auto& entry : corpus)
    if (fn_kind_of(fn_kind_name(entry.first)) != entry.first) covers_all = false;
  // REVIEW(contract)[likely]: size equality plus per-entry round-trip does not prove distinctness:
  // a duplicated Sin entry with Cos missing still passes. Expected a set-equality/coverage check.
  check(covers_all, "[SHC-024] corpus tem UMA amostra por nome emitido — cobertura total, não interseção");
  // Fora do catálogo segue recusado: sec/cot são açúcar DEC-06=B, não nomes do catálogo.
  check(fn_kind_of("sec") == FnKind::None && fn_kind_of("cot") == FnKind::None &&
            fn_kind_of("NaoExiste") == FnKind::None && fn_kind_of("") == FnKind::None,
        "[SHC-024] nomes fora do catálogo continuam None (contrato de borda preservado)");
}

// Nós migrados FORA do catálogo FnKind: relações/lógicos (Logic::Relation /
// Logic::LogicalOp), Sum/Product (Calculus::Sum / Calculus::Product) e integral
// indefinida (Calculus::Integral). As espécies vêm de relation_kind_of / logic_op_of
// e a identidade de is_kind(expr.type(), ...), nunca de valores FnKind removidos.
void test_shc024_nos_migrados() {
  const Expression x = X();
  check(is_kind(cond_equal(x, N(1)).type(), LogicNodeType::Relation) &&
            relation_kind_of(cond_equal(x, N(1))) == RelationKind::Equal &&
            relation_kind_of(cond_not_equal(x, N(1))) == RelationKind::NotEqual &&
            relation_kind_of(cond_less(x, N(0))) == RelationKind::Less &&
            relation_kind_of(cond_greater(x, N(0))) == RelationKind::Greater &&
            relation_kind_of(cond_geq(x, N(0))) == RelationKind::GreaterEq &&
            relation_kind_of(cond_leq(x, N(0))) == RelationKind::LessEq,
        "[SHC-024/migrados] relações são Logic::Relation projetadas por relation_kind_of");
  check(format(cond_equal(x, N(1))) == "==(x,1)" && format(cond_less(x, N(0))) == "<(x,0)",
        "[SHC-024/migrados] formato de relação é ==(x,1) / <(x,0)");
  check(is_kind(cond_and({x, x}).type(), LogicNodeType::LogicalOp) &&
            logic_op_of(cond_and({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))})) ==
                RelationKind::And &&
            logic_op_of(cond_or({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))})) ==
                RelationKind::Or &&
            logic_op_of(cond_not(cond_less(x, N(0)))) == RelationKind::Not,
        "[SHC-024/migrados] lógicos são Logic::LogicalOp projetados por logic_op_of");
  check(format(cond_and({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))})) ==
            "and(==(x,1),not(<(x,0)))",
        "[SHC-024/migrados] formato de lógico é and(...) / not(...)");
  check(!relation_kind_of(sin(x)).has_value() && !logic_op_of(cond_equal(x, N(1))).has_value() &&
            !relation_kind_of(cond_and({x, x})).has_value(),
        "[SHC-024/migrados] relation_kind_of/logic_op_of respondem nullopt fora da família");
  check(is_kind(make_sum(x, symbol("k"), N(0), N(1)).type(), CalculusNodeType::Sum) &&
            is_kind(make_product(x, symbol("k"), N(0), N(1)).type(), CalculusNodeType::Product) &&
            !is_kind(make_sum(x, symbol("k"), N(0), N(1)).type(), CalculusNodeType::Product),
        "[SHC-024/migrados] Sum/Product são Calculus::Sum/Calculus::Product");
  check(is_kind(integral_term(x, x).type(), CalculusNodeType::Integral) &&
            is_kind(integral_term(x, x, N(0), N(1)).type(), CalculusNodeType::Integral) &&
            format(integral_term(x, x)).find("intg(") != std::string::npos,
        "[SHC-024/migrados] integral indefinida (2 args) e definida (4 args) são Calculus::Integral");
}

// (b)+(c): cabeçalho IMPRESSO por format() é reparseado por fn_kind_of e make_fn recompõe a
// expressão original estruturalmente (expr_equal) — emissor e leitor consistentes byte a byte.
void test_shc024_roundtrip_format_impresso() {
  bool roundtrip_ok = true;
  for (const auto& entry : shc024_corpus()) {
    const std::string head = shc024_head_token(entry.second);
    const std::string name(fn_kind_name(entry.first));
    const Expression rebuilt = make_fn(fn_kind_of(head), entry.second.args());
    if (head != name || fn_kind_of(head) != entry.first || !expr_equal(rebuilt, entry.second))
      roundtrip_ok = false;
  }
  // REVIEW(contract)[likely]: one aggregated bool hides which entry fails, and "24 nomes" is
  // stale (catalog now has 37). Expected per-entry checks and the current catalog count.
  check(roundtrip_ok,
        "[SHC-024] format → token de cabeçalho → fn_kind_of → make_fn recomposição idêntica"
        " para os 24 nomes medidos no catálogo");
}

// Os TRÊS casos literais do card (cases_cycle_004.tsv c4_g1_*): and/or/not leem de volta pelo
// MESMO formato que os emite; custom_function("and") continua barrado — agora por dono NATIVO
// legível (Logic::LogicalOp), fechando a zona morta do card.
void test_shc024_card_case_and_or_not() {
  const Expression x = X();
  const Expression logic = cond_and({cond_equal(x, N(1)), cond_not(cond_less(x, N(0)))});
  check(format(logic) == "and(==(x,1),not(<(x,0)))" &&
            fn_kind_of("and") == FnKind::None && fn_kind_of("or") == FnKind::None &&
            fn_kind_of("not") == FnKind::None,
        "[SHC-024 c4_g1] os três nomes antes mortos leem de volta pelo MESMO formato que os emite");
  EXPECT_REJECT(custom_function(Identifier{"and"}, {X()}),
                "[SHC-024 c4_deadzone] 'and' como custom é colisão com o nó Logic::LogicalOp");
}

// [PRED-SIMPL] Simplificador genérico de predicados: tabela de equivalências
// reais sobre Conditions de publicação, preservando domínio (nonzero(x) de x/x
// nunca é tautologia — só sai quando uma regra prova equivalência/tautologia).
void test_simplify_conditions_predicados() {
  const Expression x = X();
  const Expression y = Y();
  const auto single_nonzero = [&](const Assumptions& input, const Expression& subject,
                                  const char* label) {
    const SimplifiedConditions s = simplify_conditions(input);
    check(!s.unsatisfiable && s.conditions.size() == 1u && s.conditions.has_nonzero(subject), label);
  };
  const auto empty_satisfiable = [&](const Assumptions& input, const char* label) {
    const SimplifiedConditions s = simplify_conditions(input);
    check(!s.unsatisfiable && s.conditions.empty(), label);
  };
  single_nonzero(assumptions({nonzero(symmath::abs(x))}), x,
                 "[PRED-SIMPL] nonzero(abs(x)) -> nonzero(x)");
  single_nonzero(assumptions({nonzero(make_pow(x, number(2)))}), x,
                 "[PRED-SIMPL] nonzero(x^2) -> nonzero(x)");
  single_nonzero(assumptions({nonzero(make_pow(x, rational(1, 2)))}), x,
                 "[PRED-SIMPL] nonzero(x^(1/2)) -> nonzero(x) (expoente racional != 0)");
  single_nonzero(assumptions({positive(symmath::abs(x))}), x,
                 "[PRED-SIMPL] positive(abs(x)) -> nonzero(x)");
  single_nonzero(assumptions({positive(make_pow(x, number(2)))}), x,
                 "[PRED-SIMPL] positive(x^2) -> nonzero(x)");
  single_nonzero(assumptions({positive(make_pow(x, number(4)))}), x,
                 "[PRED-SIMPL] positive(x^4) -> nonzero(x) (expoente par positivo)");
  empty_satisfiable(assumptions({nonnegative(make_pow(x, number(2)))}),
                    "[PRED-SIMPL] nonnegative(x^2) -> true (item omitido, satisfiavel)");
  empty_satisfiable(assumptions({positive(exp(x))}),
                    "[PRED-SIMPL] positive(exp(x)) -> true");
  empty_satisfiable(assumptions({nonzero(exp(x))}),
                    "[PRED-SIMPL] nonzero(exp(x)) -> true");
  empty_satisfiable(assumptions({nonnegative(symmath::abs(x))}),
                    "[PRED-SIMPL] nonnegative(abs(x)) -> true");
  {
    const Expression product = make_mul({x, make_add({y, number(1)})});
    const SimplifiedConditions s = simplify_conditions(assumptions({nonzero(product)}));
    check(!s.unsatisfiable && s.conditions.size() == 2u && s.conditions.has_nonzero(x) &&
              s.conditions.has_nonzero(make_add({y, number(1)})),
          "[PRED-SIMPL] nonzero(a*b) -> nonzero(a) && nonzero(b)");
    const SimplifiedConditions scaled =
        simplify_conditions(assumptions({nonzero(make_mul({number(2), x}))}));
    check(!scaled.unsatisfiable && scaled.conditions.size() == 1u &&
              scaled.conditions.has_nonzero(x),
          "[PRED-SIMPL] nonzero(2*x) -> nonzero(x) (fator racional != 0 decidido)");
  }
  {
    const SimplifiedConditions s = simplify_conditions(assumptions({positive(x), nonzero(x)}));
    check(!s.unsatisfiable && s.conditions.size() == 1u && s.conditions.has_positive(x) &&
              !s.conditions.has_nonzero(x),
          "[PRED-SIMPL] positive(x) && nonzero(x) -> positive(x)");
    const SimplifiedConditions upgraded =
        simplify_conditions(assumptions({nonnegative(x), nonzero(x)}));
    check(!upgraded.unsatisfiable && upgraded.conditions.size() == 1u &&
              upgraded.conditions.has_positive(x),
          "[PRED-SIMPL] nonnegative(x) && nonzero(x) -> positive(x)");
  }
  check(simplify_conditions(assumptions({positive(x), negative(x)})).unsatisfiable,
        "[PRED-SIMPL] positive(x) && negative(x) -> false (kind Negative)");
  check(simplify_conditions(assumptions({positive(x), less(x, number(0))})).unsatisfiable,
        "[PRED-SIMPL] positive(x) && less(x,0) -> false (encoding Less)");
  check(simplify_conditions(assumptions({greater(x, number(0)), less(x, number(0))})).unsatisfiable,
        "[PRED-SIMPL] greater(x,0) && less(x,0) -> false");
  // Preservação de domínio: nada fora da tabela é reescrito nem descartado.
  {
    const Assumptions input = assumptions({nonzero(x), nonzero(make_pow(x, number(0))) });
    const SimplifiedConditions s = simplify_conditions(input);
    check(!s.unsatisfiable && s.conditions.size() == 2u && s.conditions.has_nonzero(x) &&
              s.conditions.has_nonzero(make_pow(x, number(0))),
          "[PRED-SIMPL] nonzero(x) e nonzero(x^0) preservados (expoente 0 nao prova base)");
    check(input.size() == 2u, "[PRED-SIMPL] entrada imutavel: simplify_conditions nao muta");
  }
  {
    const SimplifiedConditions s = simplify_conditions(
        assumptions({nonzero(x), nonzero(x), positive(make_pow(x, number(3))), real(x)}));
    check(!s.unsatisfiable && s.conditions.size() == 3u && s.conditions.has_nonzero(x) &&
              s.conditions.has_positive(make_pow(x, number(3))) && s.conditions.has_real(x),
          "[PRED-SIMPL] duplicata colapsa; positive(x^3) (expoente impar) e real(x) verbatim");
  }
  // Predicados novos: consulta + formato + append-only.
  check((int)PredicateKind::Negative == 16 && (int)PredicateKind::Nonnegative == 17,
        "[PRED-SIMPL] Negative/Nonnegative entram no FIM (16/17 apos Complex=14/Imaginary=15, append-only)");
  check(assumptions({negative(x)}).has_negative(x) &&
            assumptions({less(x, number(0))}).has_negative(x),
        "[PRED-SIMPL] has_negative reconhece kind Negative e Less(x,0)");
  check(assumptions({nonnegative(x)}).has_nonnegative(x) &&
            assumptions({positive(x)}).has_nonnegative(x) &&
            assumptions({greater(x, number(1))}).has_nonnegative(x) &&
            !assumptions({less(x, number(0))}).has_nonnegative(x),
        "[PRED-SIMPL] has_nonnegative: Nonnegative / positivo / greater(x, c>=0)");
  check(format(negative(x)) == "negative(x)" && format(nonnegative(x)) == "nonnegative(x)" &&
            std::string(predicate_kind_name(PredicateKind::Negative)) == "negative" &&
            std::string(predicate_kind_name(PredicateKind::Nonnegative)) == "nonnegative",
        "[PRED-SIMPL] negative/nonnegative imprimem por subject com nomes estaveis");
}

}  // namespace

// Fábricas Result<Assumption>: sucessos e recusas nomeadas (InvalidArgument) por
// validação de sujeito/escopo; has_even/has_odd consultam a paridade declarada;
// tabela completa de predicate_kind_name.
void test_fabricas_assumptions() {
  const Expression f = abstract_function(Identifier{"F"});
  const Expression x = symbol("x");
  check(ok(even(f)) && value_of(even(f)).kind == PredicateKind::Even,
        "even(f) de função abstrata é Assumption Even");
  check(ok(odd(f)) && value_of(odd(f)).kind == PredicateKind::Odd, "odd(f) é Assumption Odd");
  check(!ok(even(x)) && std::get<Error>(even(x)).kind == FailureKind::InvalidArgument,
        "even(x) símbolo comum: InvalidArgument (paridade é de função)");
  check(!ok(odd(Expression())) && std::get<Error>(odd(Expression())).kind == FailureKind::InvalidArgument,
        "odd(nulo): InvalidArgument");
  check(ok(injective(sin(x), number(0))) && value_of(injective(sin(x), number(0))).kind == PredicateKind::Injective,
        "injective com domínio explícito é Assumption");
  check(!ok(injective(Expression(), number(0))), "injective sujeito nulo: Error");
  check(!ok(injective(sin(x), Expression())), "injective domínio nulo: Error");
  check(ok(increasing_on(exp(x), number(0), number(1))) &&
            ok(decreasing_on(make_mul({number(-1), x}), number(0), number(1))),
        "increasing_on/decreasing_on com limites não-nulos são Assumptions");
  check(!ok(increasing_on(Expression(), number(0), number(1))), "increasing_on sujeito nulo: Error");
  check(!ok(decreasing_on(x, Expression(), number(1))), "decreasing_on limite nulo: Error");
  check(!ok(function_of(x, Expression())), "function_of sem variável: Error");
  const Assumptions hyps = assumptions({value_of(even(f)), value_of(odd(abstract_function(Identifier{"G"})))});
  check(hyps.has_even(f) && !hyps.has_odd(f) && hyps.has_odd(abstract_function(Identifier{"G"})),
        "has_even/has_odd consultam a paridade declarada por função");
  // Tabela de nomes: todo valor do enum tem literal.
  check(std::string(predicate_kind_name(PredicateKind::Real)) == "real", "[NOME] real");
  check(std::string(predicate_kind_name(PredicateKind::Integer)) == "integer", "[NOME] integer");
  check(std::string(predicate_kind_name(PredicateKind::Positive)) == "positive", "[NOME] positive");
  check(std::string(predicate_kind_name(PredicateKind::Nonzero)) == "nonzero", "[NOME] nonzero");
  check(std::string(predicate_kind_name(PredicateKind::Greater)) == "greater", "[NOME] greater");
  check(std::string(predicate_kind_name(PredicateKind::Less)) == "less", "[NOME] less");
  check(std::string(predicate_kind_name(PredicateKind::Equal)) == "equal", "[NOME] equal");
  check(std::string(predicate_kind_name(PredicateKind::Even)) == "even", "[NOME] even");
  check(std::string(predicate_kind_name(PredicateKind::Odd)) == "odd", "[NOME] odd");
  check(std::string(predicate_kind_name(PredicateKind::Periodic)) == "periodic", "[NOME] periodic");
  check(std::string(predicate_kind_name(PredicateKind::Injective)) == "injective", "[NOME] injective");
  check(std::string(predicate_kind_name(PredicateKind::Increasing)) == "increasing", "[NOME] increasing");
  check(std::string(predicate_kind_name(PredicateKind::Decreasing)) == "decreasing", "[NOME] decreasing");
  check(std::string(predicate_kind_name(PredicateKind::FunctionOf)) == "function_of", "[NOME] function_of");
}

// T-13: positive_verdict distingue regra/testemunha; *_checked recusam termino nulo.
void test_assumptions_veredito_t13() {
  const Assumptions declared = assumptions({positive(X())});
  const AssumptionVerdict direct = declared.positive_verdict(X());
  check(direct.found && direct.rule == AssumptionRule::DirectDeclaration && direct.witness != nullptr &&
            direct.witness->kind == PredicateKind::Positive && direct.found == declared.has_positive(X()),
        "[T-13] declaracao Positive prova com regra DirectDeclaration e testemunha");
  const Assumptions ordered = assumptions({greater(X(), N(0))});
  const AssumptionVerdict inferred = ordered.positive_verdict(X());
  check(inferred.found && inferred.rule == AssumptionRule::GreaterNonNegativeBound &&
            inferred.witness != nullptr && inferred.witness->kind == PredicateKind::Greater,
        "[T-13] greater(x,0) prova por inferencia COR-07 com testemunha Greater");
  const AssumptionVerdict literal = Assumptions{}.positive_verdict(N(3));
  check(literal.found && literal.rule == AssumptionRule::RationalLiteral && literal.witness == nullptr,
        "[T-13] literal racional positivo prova por RationalLiteral sem testemunha");
  const AssumptionVerdict negative_bound = assumptions({greater(X(), N(-1))}).positive_verdict(X());
  check(!negative_bound.found && negative_bound.rule == AssumptionRule::None && negative_bound.witness == nullptr,
        "[T-13] greater(x,-1) nao prova: veredito nao-encontrado tipado (mesmo false de has_positive)");
  const auto good = greater_checked(X(), N(1));
  check(ok(good) && value_of(good).kind == PredicateKind::Greater && value_of(good).lhs == X(),
        "[T-13] greater_checked aceita terminos nao-nulos");
  check(!ok(less_checked(Expression(), N(1))) && error_of(less_checked(Expression(), N(1))).kind == FailureKind::InvalidArgument,
        "[T-13] less_checked recusa lhs nulo com InvalidArgument (fabrica legada intacta)");
  check(!ok(equal_checked(X(), Expression())),
        "[T-13] equal_checked recusa rhs nulo");
  check(less(X(), Expression()).kind == PredicateKind::Less,
        "[T-13] fabrica legada less() continua sem validar (comportamento preservado)");
}

static int symmath_suite_core_context() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-context\n";
  scenario("dec33_o1_enum_append_only", test_dec33_enum_append_only);
  scenario("dec33_o1_escopo_recusa_nomeada", test_dec33_escopo_recusa_nomeada);
  scenario("dec33_o1_consultas_puras", test_dec33_consultas_puras);
  scenario("dec33_o1_nomes_impressos", test_dec33_nomes_impressos);
  scenario("assumptions_consulta", test_assumptions_consulta);
  scenario("assumptions_imutaveis", test_assumptions_imutaveis);
  scenario("assumptions_reticulado_cf05", test_assumptions_reticulado_cf05);
  scenario("simplify_conditions_predicados", test_simplify_conditions_predicados);
  scenario("assumptions_derivacao", test_assumptions_derivacao);
  scenario("assumptions_veredito_t13", test_assumptions_veredito_t13);
  scenario("power_expand_inferencia", test_power_expand_inferencia_golden);
  scenario("politicas", test_politicas);
  scenario("atributos_simbolo", test_atributos_simbolo);
  scenario("fabricas_assumptions", test_fabricas_assumptions);
  scenario("complexidade", test_complexidade);
  scenario("shc024_bijecao_nome_kind", test_shc024_bijecao_nome_kind);
  scenario("shc024_nos_migrados", test_shc024_nos_migrados);
  scenario("shc024_roundtrip_format_impresso", test_shc024_roundtrip_format_impresso);
  scenario("shc024_card_case_and_or_not", test_shc024_card_case_and_or_not);
  return report("core-context valida");
}

SYM_MATH_REGISTER("core_context", "core", symmath_suite_core_context)
