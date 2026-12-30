// core_integrity — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_integrity_test.cpp: equivalência por
// CANONIZAÇÃO REAL (goldens portados da suíte antiga de igualdade e da matriz
// FORMULA_MANIPULATION_TEST_MATRIX.csv), ordem total estrutural sobre TODOS os NodeTypes,
// invariantes por espécie, cabeçalhos, índices, motivos de falha e trap. Tudo EXATO (inteiros/
// racionais arbitrários) — não há epsilon porque a prova é algébrica, não numérica (M2).
// Regras: tests/CONVENTIONS.md (recusas via EXPECT_REJECT; ausência afirmada explicitamente).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/core/head.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

#include "internal/poly_canon.hpp"   // pin da fusão de torre na camada canônica compartilhada (legado A3: sem face pública equivalente p/ Q^{-1/2})

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression z_symbol() { return symbol("z"); }

// Estabilidade da igualdade estrutural: expr_equal é consulta pura e não consome operandos.
void test_igualdade_estavel() {
  const Expression left = pow(X(), 2), right = mul({X(), X()});
  const bool first = expr_equal(left, right);
  const bool second = expr_equal(left, right);
  // REVIEW(contract)[likely]: only stability is asserted; first (pow(x,2) vs x*x) is never pinned
  // to false, so a folding expr_equal returning true would pass. Expected check(!first).
  check(first == second && !left.is_null() && !right.is_null(),
        "expr_equal é estável e não consome operandos");
  check(equivalent(left, left), "equivalent aceita forma idêntica");
}

// Equivalência canônica EQ-01..04 + PL-01: comutatividade/associatividade/identidades/aditiva
// provadas via forma canônica; PL-01 fixa o determinismo puro (sem cache/estado global).
void test_equivalencia_canonica() {
  const Expression zs = z_symbol();
  check(equivalent(add({X(), Y()}), add({Y(), X()})), "EQ-01 x+y ≡ y+x (comutatividade provada)");
  check(equivalent(add({add({X(), Y()}), zs}), add({X(), add({Y(), zs})})),
        "EQ-02 (x+y)+z ≡ x+(y+z) (associatividade provada)");
  check(equivalent(add({X(), N(0)}), X()), "EQ-03 x+0 ≡ x");
  check(equivalent(mul({X(), N(1)}), X()), "EQ-04 x·1 ≡ x");
  check(equivalent(-(-X()), X()), "dupla negação −(−x) ≡ x");
  check(equivalent(add({mul({N(2), X()}), mul({X(), Y()})}),
                   add({mul({X(), Y()}), mul({N(2), X()})})),
        "AC misto 2x+xy ≡ xy+2x");
  check(equivalent(mul({X(), Y(), zs}), mul({zs, X(), Y()})), "produto triplo reordenado xyz ≡ zxy");
  const bool first = equivalent(add({X(), Y()}), add({Y(), X()}));
  for (int repeat = 0; repeat < 3; ++repeat)
    check(equivalent(add({X(), Y()}), add({Y(), X()})) == first && first,
          "PL-01 reexecução dá mesmo resultado (função pura, sem cache/estado)");
}

// Pins DEC-09=A (expoente zero): x^0≡1 SEM hipótese é AUSÊNCIA honesta (em x=0, 0⁰ é
// indeterminado); com Nonzero(x) declarado a identidade vale condicionalmente. Adversarial:
// diff_detail::tidy dobra pow(_,0) SINTATICAMENTE antes do kernel — a sintaxe de diferenciação
// segue sem hipóteses (caminho distinto do equivalent/canon).
void dec09_zero_exponent_pins() {
  check(!equivalent(pow(X(), 0), N(1)),
        "DEC-09=A: x^0 ≢ 1 SEM hipótese Nonzero(x) — ausência honesta, não convenção (0⁰ indet.)");
  check(equivalent(pow(X(), 0), N(1), assumptions({nonzero(X())})),
        "DEC-09=A: x^0 ≡ 1 COM Nonzero(x) declarado — provada condicionalmente");
  check(differentiate(X(), X()) == N(1),
        "DEC-09=A adv: d/dx x = 1 sem hipótese (fold sintático de tidy antes do kernel)");
  check(differentiate(pow(X(), 3), X()) == mul({N(3), pow(X(), 2)}),
        "DEC-09=A adv: d/dx x^3 = 3x² sem hipótese (regra n·x^(n−1) intacta)");
}

// Equivalência polinomial EQ-05..08/EQ-27 + termos semelhantes + coeficiente racional + PL-11/
// NS-04 em racionais EXATOS. pins DEC-09=A anexados ao final (mesmo tier).
void test_equivalencia_polinomial() {
  check(equivalent(pow(X(), 2), mul({X(), X()})), "EQ-05 x·x ≡ x²");
  check(equivalent(pow(add({X(), N(1)}), 2),
                   add({pow(X(), 2), mul({number(2), X()}), N(1)})),
        "EQ-06 (x+1)² ≡ x²+2x+1");
  check(equivalent(mul({add({X(), Y()}), add({X(), -Y()})}),
                   add({pow(X(), 2), -pow(Y(), 2)})),
        "EQ-07 (x+y)(x−y) ≡ x²−y²");
  check(equivalent(add({mul({number(2), X()}), mul({number(3), X()})}),
                   mul({number(5), X()})),
        "EQ-08 2x+3x ≡ 5x (coeficientes exatos somam)");
  check(equivalent(mul({X(), add({Y(), z_symbol()})}),
                   add({mul({X(), Y()}), mul({X(), z_symbol()})})),
        "EQ-27 x(y+z) ≡ xy+xz (distributividade provada)");
  check(equivalent(add({X(), X()}), mul({number(2), X()})), "termos semelhantes x+x ≡ 2x");
  check(equivalent(mul({rational(1, 2), X()}), mul({X(), rational(1, 2)})),
        "coeficiente racional 1/2·x ≡ x·1/2 (aritmética exata de Integer)");
  check(equivalent(add({rational(1, 3), rational(1, 6)}), rational(1, 2)),
        "PL-11/NS-04 1/3+1/6 ≡ 1/2 em racionais EXATOS (sem ponto flutuante)");
  dec09_zero_exponent_pins();
}

// Disequivalências DECIDIDAS pela diferença não-nula — é PROVA, não falha. EQ-23: aplicação de
// função é OPACA no núcleo (f(x+y) vs f(y+x) não provado).
void test_nao_equivalencias() {
  check(!equivalent(add({pow(X(), 2), N(1)}), add({pow(X(), 2), N(2)})),
        "EQ-09 x²+1 vs x²+2 DISTINTOS (prova por diferença ≠ 0)");
  check(!equivalent(pow(X(), 2), X()), "EQ-10 x² vs x distintos");
  check(!equivalent(add({X(), Y()}), add({X(), z_symbol()})), "variáveis livres distintas x+y vs x+z");
  check(!equivalent(mul({pow(X(), 2), Y()}), mul({X(), pow(Y(), 2)})),
        "multivariado x²y vs xy² distintos");
  check(!equivalent(sin(X()), sin(Y())), "sin(x) e sin(y) são átomos distintos");
  check(!equivalent(sin(add({X(), Y()})), sin(add({Y(), X()}))),
        "EQ-23: aplicação de função é OPACA no núcleo — f(x+y) vs f(y+x) não provado");
}

// Domínio/adversarial D01–D04: divisão não é polynomializável (DEC-01=B mantém o contrato BOOL
// intacto; a prova vive no canal aditivo rational_equivalent); sqrt(x²)=|x| só sob positive;
// ilha aproximada NEVER entra em raciocínio exato (NS-05); Integer decide além de int64 (NS-07);
// 0⁰ nunca vira 1 disfarçado.
void test_equivalencia_dominio() {
  check(!equivalent(X() / X(), N(1)), "D01/D02 x/x vs 1 não provado igual — domínio sem prova; "
        "DEC-01(B) mantém contrato BOOL intacto (porta aditiva prova sob Nonzero publicadamente)");
  check(!equivalent(make_fn(FnKind::Log, {mul({X(), Y()})}),
                    add({make_fn(FnKind::Log, {X()}), make_fn(FnKind::Log, {Y()})})),
        "D03 log(xy) vs log(x)+log(y): quebra para x,y<0 — não unconditionally equivalent");
  check(!equivalent(mul({N(0), pow(X(), -1LL)}), N(0)),
        "D04 0·(1/x) vs 0: normalizador valida TODOS os fatores antes do zero absorver");
  check(!equivalent(sqrt(pow(X(), 2)), X()), "radix classic: sqrt(x²) vs x SEM hipótese não provado");
  check(!equivalent(sqrt(pow(X(), 2)), X(), assumptions({nonzero(X())})),
        "sqrt(x²) vs x sob nonzero apenas: |x|≠x ainda — não provado (anti-alavanca)");
  check(equivalent(sqrt(pow(X(), 2)), X(), assumptions({positive(X())})),
        "sqrt(x²) ≡ x sob positive(x) — hipótese habilita regra segura ((b^m)^q→b^(mq))");
  check(!equivalent(approximate(Numeric{0.5}), rational(1, 2)),
        "NS-05: ilha aproximada (Numeric 0.5) NEVER entra em raciocínio exato (Rational 1/2)");
  const Expression big_coeff = number(Integer::from_decimal("1000000000000000000"));
  check(!equivalent(mul({pow(X(), 2), big_coeff, big_coeff}), N(0)),
        "NS-07 x²·10^18·10^18 vs 0: FALSO DECIDIDO — Integer arbitrário decide sem overflow");
  check(!equivalent(pow(N(0), 0), N(1)), "0⁰ é indeterminado — ausente, nunca 1 disfarçado");
}

// Fusão de torre em poly_canon ((u^r)^n → u^{r·n}): sound só com expoente EXTERNO inteiro
// (log principal não cruza ramo). O limite fica pinado nos dois lados — ausência > palpite.
void test_torre_soundness_pins() {
  check(!equivalent(pow(pow(X(), 2), rational(1, 2)), X()),
        "(x²)^{1/2} vs x SEM hipótese: expoente externo fracionário NÃO funde (|x|≠x)");
  const Expression q = pow(X(), 2) + number(1);
  CanonBudget budget{4096};
  check(canon_rat_functions_equal(pow(q, rational(-1, 2)),
                                  pow(pow(q, rational(1, 2)), -1LL), Assumptions{}, budget),
        "torre: Q^{-1/2} ≡ (√Q)^{-1} provado na camada canônica (destrava provas L6)");
}

// Matriz FORMULA_MANIPULATION A01–A06: expansão/fatoração prováveis provadas pela diferença nula.
// A05/A06 permanecem NÃO-provados no equivalent() BOOL por DEC-01=B; desde lá existem PROVADOS
// pelo canal aditivo rational_equivalent (goldens em algebra_simplify_rational_test).
void test_matriz_formulas() {
  const Expression xs = X();
  check(equivalent(mul({add({xs, N(1)}), add({xs, N(2)})}),
                   add({pow(xs, 2), mul({N(3), xs}), N(2)})),
        "A01 (x+1)(x+2) ≡ x²+3x+2 (expansão provada pela diferença nula)");
  check(equivalent(pow(add({xs, Y()}), 3),
                   add({pow(xs, 3), mul({N(3), pow(xs, 2), Y()}),
                        mul({N(3), xs, pow(Y(), 2)}), pow(Y(), 3)})),
        "A02 (x+y)³ ≡ x³+3x²y+3xy²+y³ (binômio completo)");
  check(equivalent(add({pow(xs, 2), -N(1)}), mul({add({xs, -N(1)}), add({xs, N(1)})})),
        "A03 x²−1 ≡ (x−1)(x+1) (diferença de quadrados)");
  check(equivalent(add({mul({N(6), pow(xs, 2)}), mul({N(9), xs})}),
                   mul({mul({N(3), xs}), add({mul({N(2), xs}), N(3)})})),
        "A04 6x²+9x ≡ 3x(2x+3) (factor_terms)");
  check(!equivalent(add({rational(1, 1) / X(), rational(1, 1) / Y()}),
                    (X() + Y()) / mul({X(), Y()})),
        "A05 1/x+1/y vs (x+y)/(xy): GAP no equivalent() BOOL por DEC-01=B (provado no canal "
        "aditivo rational_equivalent — goldens algebra_simplify_rational_test)");
  check(!equivalent(rational(1, 1) / mul({X(), add({X(), N(1)})}),
                    add({rational(1, 1) / X(), rational(1, 1) / -add({X(), N(1)})})),
        "A06 1/(x(x+1)) vs 1/x−1/(x+1): idem A05 — não provado no BOOL, provado no canal aditivo");
}

// Degradação graciosa: orçamento esgotado produz AUSÊNCIA (false), nunca palpite; identidade
// estrutural bypassa orçamento (já é prova); expoente gigante decide/aborta sem explosionar memória.
void test_equivalencia_budget() {
  EquivalenceQuery tiny{Assumptions{}, 4};
  check(!equivalent(add({X(), Y()}), add({Y(), X()}), tiny),
        "orçamento interno (4 nós) esgota: resultado é AUSÊNCIA (false), nunca palpite");
  EquivalenceQuery free{Assumptions{}, 0};
  check(equivalent(add({X(), Y()}), add({X(), Y()}), free),
        "igualdade estrutural com max_nodes=0 bypassa orçamento (identidade já é prova)");
  check(!equivalent(add({X(), Y()}), add({Y(), X()}), free),
        "max_nodes=0 veda normalização: formas distintas ficam não-provadas");
  check(!equivalent(pow(X(), 100000LL), pow(X(), 99999LL)),
        "x^100000 vs x^99999: decided/abortado por orçamento sem explosionar memória");
}

// compare_values: racionais ordenam exato; complexo ⇒ NotComparable TIPADO (ordem mentirosa
// recusada) com diagnóstico próprio.
void test_ordem_de_valores() {
  check(compare_values(number(1), number(2)) == OrderResult::Less, "racionais ordenam com precisão exata");
  check(compare_values(number(2), number(1)) == OrderResult::Greater, "ordem reversa coerente");
  check(compare_values(number(3), number(3)) == OrderResult::Equal, "empate declarado");
  check(compare_values(complex_number(number(1), number(2)), number(1)) == OrderResult::NotComparable,
        "complexo devolve NotComparable em vez de ordem mentirosa");
  check(std::string(order_result_name(OrderResult::NotComparable)) == "not-comparable",
        "motivo tem diagnóstico próprio ('not-comparable')");
}

// Ordem estrutural: antissimetria nos símbolos; Hold/RootOf/Fn/Extended discriminam payload
// tipado (posições distintas por modo/índice/kind/kind estendido).
void test_ordem_estrutural() {
  check(structural_less(X(), Y()) != structural_less(Y(), X()), "ordem antissimétrica nos símbolos");
  check(structural_order(X(), X()) == 0, "um nó compara consigo mesmo em zero");
  check(structural_order(hold(HoldKind::All, {X()}), hold(HoldKind::Rest, {X()})) != 0,
        "Hold discrimina o modo tipado — modos distintos têm posições distintas");
  check(structural_order(root_of(pow(X(), 5) + X(), 1), root_of(pow(X(), 5) + X(), 2)) != 0,
        "RootOf discrimina o índice numérico");
  check(structural_order(sin(X()), cos(X())) != 0, "Fn discrimina o FnKind do catálogo");
  check(structural_order(positive_infinity(), indeterminate()) != 0,
        "Extended discrimina ExtendedKind");
}

// Ordem TOTAL por varredura: um representante por NodeIdentity (18 nós); par completo checado contra
// reflexividade, antissimetria estrita e transitividade amostrada nas pontas.
void test_ordem_total_node_types() {
  // REVIEW(unhandled)[likely]: 18 representatives are not "one per NodeIdentity" (there are ~74);
  // Sum, Product, Integral, Series, Matrix, Relation, LogicalOp and Boolean are absent.
  const std::vector<Expression> representatives{
      number(1), X(), constant("pi"), add({X()}), mul({X()}), pow(X(), 2), sin(X()),
      lambda({Identifier{std::string_view("t")}}, X()), apply_function(X(), std::vector<Expression>{}),
      hold(HoldKind::All, {X()}), list(std::vector<Expression>{}), derivative_term(X(), {1}),
      positive_infinity(), piecewise(std::vector<Expression>{X(), N(1)}), inactive(X()),
      root_of(X(), 1), complex_number(number(1), number(2)), approximate(Numeric{1.0})};
  const auto order = [&](std::size_t i, std::size_t j) {
    return structural_order(representatives[i], representatives[j]);
  };
  for (std::size_t i = 0; i < representatives.size(); ++i)
    check(order(i, i) == 0, "reflexividade: todo nó empata consigo mesmo");
  for (std::size_t i = 0; i < representatives.size(); ++i)
    for (std::size_t j = i + 1; j < representatives.size(); ++j)
      check(order(i, j) == -order(j, i) && order(i, j) != 0,
            "antissimetria estrita entre representantes distintos de NodeTypes distintos");
  // REVIEW(contract)[likely]: only non-zero is asserted; no sign or transitivity (a<b, b<c => a<c)
  // is checked, so the "transitividade" label is unsupported. Expected signed comparisons.
  check(order(3, 5) == -order(5, 3) && order(0, 17) != 0 && order(17, 3) != 0,
        "transitividade amostrada nas pontas (Add<Pow, Rational<Numeric>)");
}

// Invariantes por espécie: núcleo satisfaz; ausência satisfai trivialmente; apertadas por
// espécie via tabela declarativa (Lambda corpo, Apply termo aplicado, Hold modo tipado, Add/Mul
// arity≥1 no contrato-de-espécie, List sequência vazia ok, RootOf índice literal, Piecewise ≥1 par).
void test_invariantes_especie() {
  struct Case { Expression node; bool holds; const char* why; };
  const std::vector<Case> casos{
      {lambda({}, X()), true, "Lambda exige corpo; lista de parâmetros pode ser vazia"},
      {apply_function(X(), std::vector<Expression>{}), true, "Apply carrega termo aplicado; args opcionais"},
      {hold(HoldKind::Rest, {X()}), true, "Hold com modo tipado válido"},
      {rebuild(identity_of(EvaluationNodeType::Hold), {number(9)}), false, "Hold rejeita modo fora do enumerador HoldKind"},
      {rebuild(identity_of(EvaluationNodeType::Hold), {X()}), false, "Hold sem literal de modo é inválido"},
      {add({X()}), true, "arity 1 é legítimo para Add"},
      {mul({X()}), true, "arity 1 é legítimo para Mul"},
      {list(std::vector<Expression>{}), true, "List aceita sequência vazia"},
      {rebuild(identity_of(AlgebraicNodeType::RootOf), {X(), X()}), false, "índice de RootOf exige literal numérico exato"},
      {root_of(pow(X(), 5), 2), true, "RootOf(p,k) bem formado"},
      {rebuild(identity_of(StructuralNodeType::Piecewise), {X()}), false, "Piecewise exige ao menos um par (condição, valor)"},
      {inactive(X()), true, "Inactive embrulha exatamente uma expressão"},
      {rebuild(identity_of(EvaluationNodeType::Inactive), {X(), Y()}), false, "Inactive com dois operandos viola arity 1"},
      {positive_infinity(), true, "Extended sem operandos"},
      {approximate(Numeric{1.5}), true, "Numeric sem operandos"},
      {derivative_term(X(), {1}), true, "Derivative: função + lista de ordens"},
      {rebuild(identity_of(CalculusNodeType::Derivative), {X(), number(1)}), false, "Derivative exige lista de ordens"},
      {complex_number(number(1), number(2)), true, "Complex é par real+imaginario"},
      {rebuild(identity_of(NumericNodeType::Complex), {number(1)}), false, "Complex exige arity 2"}};
  for (const Case& c : casos)
    check(node_invariants_hold(c.node) == c.holds,
          std::string("invariante/espécie ") + (c.holds ? "ok: " : "viola: ") + c.why);
}

// Invariantes de núcleo: nós construídos pelo núcleo satisfazem; ausência satisfai trivialmente;
// Add/Mul vazios violam o contrato-de-ESPÉCIE na detecção (a convenção algébrica vive em
// dec52_convencao_aridade_vazia abaixo — as duas verdades convivem por DEC-52/GAP-AM).
void test_invariantes_nucleo() {
  check(node_invariants_hold(add({X(), Y()})) && node_invariants_hold(pow(X(), 2)),
        "nós construídos pelo núcleo satisfazem invariantes");
  check(node_invariants_hold(Expression()), "ausência satisfai trivialmente");
  check(!node_invariants_hold(rebuild(identity_of(AlgebraicNodeType::Add), {})) &&
            !node_invariants_hold(rebuild(identity_of(AlgebraicNodeType::Mul), {})),
        "Add/Mul exigem arity>=1 no contrato-de-ESPÉCIE (detecção intacta); a camada canônica "
        "publiciza add({})≡0 / mul({})≡1 como identidades de anel — DEC-52/GAP-AM");
}

// Cabeçalhos: Head estrutural/simbólico/funcional carregam tipo/identidade/termo; kind nomeável.
void test_cabecalhos() {
  const Head structural = head(add({X(), Y()}));
  check(structural.kind() == HeadKind::Structural &&
            structural.structural_type() == identity_of(AlgebraicNodeType::Add), "cabeçalho estrutural carrega o tipo");
  const Head symbolic = head(X());
  check(symbolic.kind() == HeadKind::Symbolic && symbolic.symbolic_name().text() == "x",
        "cabeçalho simbólico carrega a identidade");
  const Identifier f{Identifier{"f"}};
  const Head functional = head(custom_function(f, {X()}));
  check(functional.kind() == HeadKind::Functional && !functional.functional_term().is_null(),
        "cabeçalho funcional carrega o termo");
  // head_kind_name devolve string_view: comparar pelo KIND estável, nunca com nullptr.
  check(head_kind_name(HeadKind::Structural) == "structural", "kind nomeável para diagnóstico");
  check(head_kind_name(HeadKind::Symbolic) == "symbolic", "nome symbolic");
  check(head_kind_name(HeadKind::Functional) == "functional", "nome functional");
  // operator==: kind diferente nunca é igual; mesmo kind compara o payload.
  check(head(add({X(), Y()})) == head(add({X(), Y()})), "Head::== estrutural igual");
  check(head(add({X(), Y()})) != head(mul({X(), Y()})), "Head::== distingue Add de Mul");
  check(head(X()) == head(symbol("x")) && head(X()) != head(symbol("y")),
        "Head::== simbólico por identidade");
  check(head(custom_function(f, {X()})) == head(custom_function(f, {X()})),
        "Head::== funcional por termo");
  check(head(X()) != head(custom_function(f, {X()})), "Head::== kinds distintos não são iguais");
  // Apply: a cabeça é o termo aplicado (primeiro filho).
  const Expression applied = apply_to_args(X(), add({number(1), number(2)}));
  const Head applied_head = head(applied);
  check(applied_head.kind() == HeadKind::Functional &&
            expr_equal(applied_head.functional_term(), X()),
        "head(Apply) é o termo aplicado");
}

// Índices: base 1 (posição zero é ambígua e recusada); from_end exige n>=1; espécies de índice
// nunca se confundem (Position vs FromEnd vs Span).
void test_indices_e_traps() {
  // REVIEW(defect)[confirmed]: EXPECT_REJECT does not evaluate position(0) (it aborts when called);
  // expected an actually-executed rejection probe, not a check(true) marker.
  EXPECT_REJECT(position(0), "índice base 1: posição zero é ambígua e recusada na fábrica");
  EXPECT_REJECT(from_end(-2), "from_end exige n >= 1");
  check(index_equal(position(1), position(1)) && !index_equal(position(1), from_end(1)),
        "espécies de índice nunca se confundem (position ≠ from_end)");
  check(!index_equal(span(5, 2), position(5)), "span permissivo continua distinguível de Position");
  check(std::string(index_kind_name(IndexKind::Span)) != "", "kind de índice diagnosticável");
  // Tabela de nomes: todo valor do enum tem literal.
  check(std::string(index_kind_name(IndexKind::Position)) == "position", "nome Position");
  check(std::string(index_kind_name(IndexKind::FromEnd)) == "from-end", "nome FromEnd");
  check(std::string(index_kind_name(IndexKind::All)) == "all", "nome All");
  check(std::string(index_kind_name(IndexKind::Span)) == "span", "nome Span");
  // Identifier: ordem desempata por origem (User < Generated); hash consistente com ==.
  const Identifier user_id{"x", Identifier::Origin::User};
  const Identifier gen_id{"x", Identifier::Origin::Generated};
  check(user_id < gen_id && !(gen_id < user_id),
        "Identifier<: texto igual desempata por origem (User < Generated)");
  check(std::hash<Identifier>{}(user_id) == std::hash<Identifier>{}(user_id),
        "hash<Identifier> determinístico (mesmo identificador, mesmo hash)");
  check(std::hash<Identifier>{}(user_id) != std::hash<Identifier>{}(Identifier{"y", Identifier::Origin::User}),
        "hash<Identifier> distingue textos distintos");
}

// Motivos de falha: None NÃO é falha; NotSupported/ResourceLimit são falhas explícitas;
// InvalidArgument tem nome próprio (canal de procedência antes de valor — A5).
void test_motivos_de_falha() {
  check(!is_failure(FailureKind::None), "conclusão dentro dos limites NÃO é falha");
  check(is_failure(FailureKind::NotSupported) && is_failure(FailureKind::ResourceLimit),
        "ausência de implementação e teto de recurso são falhas explícitas");
  check(std::string(failure_kind_name(FailureKind::InvalidArgument)) != "",
        "argumento inválido tem nome próprio");
}

// F2/F11: head(nulo) é TRAP na fábrica (ausência não se disfarça de Rational); dispatch planejado
// alcança a tabela; GAP F2 fixado (head de fn custom permanece Functional); lookup sensível à
// procedência — regras User não casam com ids Generated (Origin entra na identidade).
void test_gr_f2_cabeca_ausencia_e_lookup() {
  EXPECT_REJECT(head(Expression()),
                "gr-F2: head(nulo) é trap na fábrica — ausência não se disfarça de Rational");
  check(head(N(7)).kind() == HeadKind::Structural &&
            head(N(7)).structural_type() == identity_of(NumericNodeType::Rational),
        "head(7) é Structural Rational legítimo");
  const Identifier myfun{"myfun"};
  const RewriteTable table = RewriteTable().with_rule(myfun, rule_immediate(1u, any(), N(0)));
  check(table.rules_for(head(symbol("myfun")).symbolic_name()).size() == 1,
        "gr-F2: head simbólico alcança regras da tabela (dispatch planejado)");
  check(head(custom_function(myfun, {X()})).kind() == HeadKind::Functional,
        "GAP F2 fixado: head de fn custom permanece Functional até decisão de despacho");
  const Identifier generated = IdentifierGenerator(Identifier{"x"}).generate();
  const RewriteTable user_x =
      RewriteTable().with_rule(Identifier{"x"}, rule_immediate(2u, any(), N(1)));
  check(user_x.rules_for(generated).empty(),
        "F11 fixado: regras User não casam com id Generated (Origin entra na identidade)");
  check(user_x.rules_for(Identifier{"x"}).size() == 1,
        "regra sob o mesmo token+origin é encontrada");
}

// --- Grupo dec52_convencao_aridade_vazia -------------------------------------------------------
// Por quê: DEC-52/GAP-AM — forma-c: DOCUMENTAR, não endurecer. Esperado [exact] por álgebra de
// anel: soma vazia é identidade aditiva (0), produto vazio é identidade multiplicativa (1). O
// detector estrutural CONTINUA reportando violação — as duas verdades convivem; recusa é contrato
// para AUSÊNCIA-de-suporte, nunca para identidade-algébrica-provada.
void test_dec52_convencao_aridade_vazia() {
  check(equivalent(make_add({}), number(0)),
        "DEC-52/GAP-AM: soma vazia ≡ 0 na canon/equivalência (identidade de anel; detector intacto)");
  check(equivalent(make_mul({}), number(1)),
        "DEC-52/GAP-AM: produto vazio ≡ 1 na canon/equivalência (identidade de anel)");
  check_dump(expand(make_mul({make_add({}), X()})), "0",
             "DEC-52/GAP-AM: contexto propaga a convenção — (soma vazia)·x expande para 0");
}

// --- Grupo dec52_rootof_indices ----------------------------------------------------------------
// Por quê: DEC-52/SHC-075 — gate NO invariante, regime único: fábricas permanecem permissivas
// (blast-radius vetado); o DETECTOR passa a nomear índice negativo como violação. Discriminantes:
// k=0 na fronteira permanece válido; bem-formado não estreitou.
void test_dec52_rootof_indices() {
  check(!node_invariants_hold(root_of(pow(X(), 5), -2)),
        "DEC-52/SHC-075: root_of(p,-2) viola o invariante (detecção apenas; fábrica intocada)");
  check(node_invariants_hold(root_of(pow(X(), 5), 0)),
        "DEC-52/SHC-075: k=0 segue válido (fronteira do gate k>=0)");
  check(node_invariants_hold(root_of(pow(X(), 5), 3)),
        "DEC-52/SHC-075: k positivo maior segue válido (gate não estreitou o legítimo)");
}

// [S-09] BudgetLease: fatia move-only, debitada na raiz, sem double-spend por
// construção (cópia proibida por `= delete`; falha de spend não debita nada;
// fatia não gasta volta na destruição). Cobre lease aninhado, canon_polynomial /
// canon_poly_mul / canon_poly_div sob fatia e o guard de canon_poly_div.
void test_budget_lease() {
  static_assert(!std::is_copy_constructible_v<BudgetLease> &&
                !std::is_copy_assignable_v<BudgetLease>,
                "BudgetLease é move-only: cópia duplicaria a fatia (double-spend)");
  static_assert(std::is_move_constructible_v<BudgetLease> &&
                std::is_move_assignable_v<BudgetLease>, "BudgetLease se move");
  static_assert(!std::is_copy_constructible_v<CanonBudget>, "orçamento-raiz não se copia");

  {  // Fatia carva o teto sem debitar; spend debita fatia E raiz; falha não debita.
    CanonBudget budget{10};
    auto lease = budget.lease(4);
    check(lease.cap() == 4 && lease.remaining() == 4 && budget.used() == 0,
          "S-09 lease: criar a fatia não debita a raiz");
    check(lease.spend(3) && budget.used() == 3 && lease.used() == 3 && lease.remaining() == 1,
          "S-09 lease: spend debita fatia e raiz juntos");
    check(!lease.spend(2) && budget.used() == 3 && lease.used() == 3,
          "S-09 lease: spend acima da fatia falha sem debitar nada");
    check(lease.spend(1) && lease.remaining() == 0 && !lease.spend(1),
          "S-09 lease: fatia esgotada recusa");
  }
  {  // Reserva: segunda fatia só vê o não reservado; não gasto volta ao morrer.
    CanonBudget budget{10};
    auto first = budget.lease(8);
    auto second = budget.lease(8);
    check(second.cap() == 2, "S-09 lease: segunda fatia limitada ao não reservado (2)");
    check(second.spend(2) && budget.used() == 2, "S-09 lease: segunda fatia gasta a raiz");
  }
  {
    CanonBudget budget{10};
    { auto lease = budget.lease(5); check(lease.spend(1), "S-09 lease: gasto parcial"); }
    check(budget.used() == 1 && budget.lease(9).cap() == 9,
          "S-09 lease: fatia não gasta retorna na destruição");
  }
  {  // Move transfere a posse; a origem fica inerte.
    CanonBudget budget{10};
    auto from = budget.lease(5);
    BudgetLease to = std::move(from);
    check(!from.active() && !from.spend(1) && to.spend(2) && budget.used() == 2,
          "S-09 lease: move transfere; origem inerte");
  }
  {  // Lease aninhado: filho debita pai e raiz; pai reserva a fatia do filho.
    CanonBudget budget{100};
    auto parent = budget.lease(50);
    auto child = parent.lease(30);
    check(parent.remaining() == 20, "S-09 lease: pai reserva a fatia do filho");
    check(child.spend(10) && parent.used() == 10 && budget.used() == 10 &&
          parent.remaining() == 20 && child.remaining() == 20,
          "S-09 lease: gasto do filho consome a reserva, não o pool do pai");
    check(parent.spend(20) && child.spend(20) && budget.used() == 50 && parent.used() == 50,
          "S-09 lease: pai + filho somam o teto da fatia, nunca mais");
  }
  {  // canon_budget_spend (raiz) só toca o pool não reservado.
    CanonBudget budget{10};
    { auto lease = budget.lease(8); (void)lease; check(!canon_budget_spend(budget, 3), "S-09 raiz: pool livre tem só 2"); }
    check(canon_budget_spend(budget, 2) && budget.used() == 2, "S-09 raiz: pool livre gasta 2");
  }
  {  // canon_polynomial sob fatia: gasto atribuível; fatia minúscula = ausência.
    CanonBudget budget{4096};
    auto lease = budget.lease(256);
    const auto poly = canon_polynomial(add({X(), Y()}), Assumptions{}, lease);
    check(poly.has_value() && lease.used() > 0 && budget.used() == lease.used(),
          "S-09 canon_polynomial: gasto na fatia é o gasto da raiz");
    CanonBudget tiny_budget{10};
    auto tiny = tiny_budget.lease(1);
    check(!canon_polynomial(add({X(), Y()}), Assumptions{}, tiny),
          "S-09 canon_polynomial: fatia de 1 não prova x+y (ausência, não palpite)");
  }
  {  // DEC-13 sob fatia: 0^0 e x^0 sem Nonzero seguem ausência; com Nonzero, 1.
    CanonBudget budget{4096};
    auto lease = budget.lease(64);
    check(!canon_polynomial(pow(N(0), 0), Assumptions{}, lease),
          "DEC-13: 0^0 sob fatia é ausência, nunca 1");
    check(!canon_polynomial(pow(X(), 0), Assumptions{}, lease),
          "DEC-13: x^0 sem Nonzero sob fatia é ausência");
    const auto one = canon_polynomial(pow(X(), 0), assumptions({nonzero(X())}), lease);
    check(one.has_value() && !one->empty(), "DEC-13: x^0 com Nonzero sob fatia vale 1");
    const auto zero = canon_polynomial(pow(N(0), rational(1, 2)), Assumptions{}, lease);
    check(zero.has_value() && zero->empty(), "S-09: 0^(1/2) sob fatia vale 0 (expoente > 0)");
  }
  {  // canon_poly_mul / canon_poly_div sob fatia; fatia 0 recusa na entrada.
    CanonBudget budget{4096};
    const auto px = canon_polynomial(X(), Assumptions{}, budget);
    const auto py = canon_polynomial(Y(), Assumptions{}, budget);
    const auto px2 = canon_polynomial(pow(X(), 2), Assumptions{}, budget);
    check(px && py && px2, "S-09 precondição: polinômios de x, y e x²");
    CanonBudget mul_budget{4096};
    auto mul_lease = mul_budget.lease(16);
    const auto prod = canon_poly_mul(*px, *py, mul_lease);
    check(prod.has_value() && mul_lease.used() > 0, "S-09 canon_poly_mul: gasto na fatia");
    CanonBudget zero_budget{10};
    auto zero_lease = zero_budget.lease(0);
    check(!canon_poly_mul(*px, *py, zero_lease), "S-09 canon_poly_mul: fatia 0 recusa");
    CanonBudget div_budget{4096};
    auto div_lease = div_budget.lease(64);
    const auto div = canon_poly_div(*px2, *px, div_lease);
    check(div.has_value() && div->first.size() == 1 && div->second.empty(),
          "S-09 canon_poly_div: x²/x = x sob fatia (guard pela fatia, não limit+1)");
    check(!canon_poly_div(*px2, *px, zero_lease), "S-09 canon_poly_div: fatia 0 recusa na entrada");
  }
}

void test_categorias_node_e_relacao() {
  check(node_category(identity_of(NumericNodeType::Rational)) == NodeCategory::Atom &&
        node_category(identity_of(AtomicNodeType::Symbol)) == NodeCategory::Atom &&
        node_category(identity_of(AlgebraicNodeType::Add)) == NodeCategory::Algebraic &&
        node_category(identity_of(FunctionalNodeType::Fn)) == NodeCategory::Function &&
        node_category(identity_of(StructuralNodeType::List)) == NodeCategory::Structure &&
        node_category(identity_of(EvaluationNodeType::Hold)) == NodeCategory::Wrapper,
        "node_category classifica as cinco categorias");
  check(std::string(node_category_name(NodeCategory::Algebraic)) == "algebraic",
        "node_category_name nomeia categorias");
  check(relation_kind_of(cond_geq(X(), Y())) == RelationKind::GreaterEq &&
        logic_op_of(cond_and({X(), Y()})) == RelationKind::And &&
        !relation_kind_of(sin(X())).has_value(),
        "RelationKind projeta de nós Relation/LogicalOp");
}

}  // namespace

static int symmath_suite_core_integrity() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-integrity\n";
  scenario("igualdade_estavel", test_igualdade_estavel);
  scenario("equivalencia_canonica", test_equivalencia_canonica);
  scenario("equivalencia_polinomial", test_equivalencia_polinomial);
  scenario("nao_equivalencias", test_nao_equivalencias);
  scenario("equivalencia_dominio", test_equivalencia_dominio);
  scenario("torre_soundness_pins", test_torre_soundness_pins);
  scenario("matriz_formulas", test_matriz_formulas);
  scenario("equivalencia_budget", test_equivalencia_budget);
  scenario("ordem_de_valores", test_ordem_de_valores);
  scenario("ordem_estrutural", test_ordem_estrutural);
  scenario("ordem_total_node_types", test_ordem_total_node_types);
  scenario("invariantes", test_invariantes_especie);
  scenario("invariantes_nucleo", test_invariantes_nucleo);
  scenario("cabecalhos", test_cabecalhos);
  scenario("indices_e_traps", test_indices_e_traps);
  scenario("motivos_de_falha", test_motivos_de_falha);
  scenario("gr_f2_cabeca_ausencia_e_lookup", test_gr_f2_cabeca_ausencia_e_lookup);
  scenario("categorias_node_e_relacao", test_categorias_node_e_relacao);
  scenario("dec52_convencao_aridade_vazia", test_dec52_convencao_aridade_vazia);
  scenario("dec52_rootof_indices", test_dec52_rootof_indices);
  scenario("budget_lease", test_budget_lease);
  return report("core-integrity valida");
}

SYM_MATH_REGISTER("core_integrity", "core", symmath_suite_core_integrity)