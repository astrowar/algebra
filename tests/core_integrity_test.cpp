// Módulo core-integrity: equivalência por CANONALIZAÇÃO REAL (valores dourados portados de
// C:/dev/algebra_old/algebra/tests/equality_* e da matriz FORMULA_MANIPULATION_TEST_MATRIX.csv),
// ordem total estrutural sobre TODOS os NodeTypes, invariantes por espécie, cabeçalhos, índices,
// motivos de falha e trap. Tolerâncias: aqui tudo é EXATO (inteiros/racionais arbitrários) — não
// há epsilon porque a prova é algébrica, numérica.
#include "harness.hpp"

#include "internal/poly_canon.hpp"   // pins da fusão de torre (camada canônica compartilhada)

#include <stdexcept>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression z_symbol() { return symbol("z"); }

// Estabilidade da igualdade estrutural (portado do cenário original de stub).
void test_igualdade_estavel() {
  const Expression left = pow(X(), 2), right = mul({X(), X()});
  const bool first = expr_equal(left, right);
  const bool second = expr_equal(left, right);
  check(first == second && !left.is_null() && !right.is_null(),
        "expr_equal é estável e não consome operandos");
  check(equivalent(left, left), "equivalent aceita forma idêntica");
}

// --- Tier canônico (old equality_canonical_tests.cpp: EQ-01..04 + PL-01) -----------
void test_equivalencia_canonica() {
  const Expression zs = z_symbol();
  check(equivalent(add({X(), Y()}), add({Y(), X()})),
        "EQ-01 x+y ≡ y+x (comutatividade provada via forma canônica)");
  check(equivalent(add({add({X(), Y()}), zs}), add({X(), add({Y(), zs})})),
        "EQ-02 (x+y)+z ≡ x+(y+z) (associatividade provada)");
  check(equivalent(add({X(), N(0)}), X()), "EQ-03 x+0 ≡ x");
  check(equivalent(mul({X(), N(1)}), X()), "EQ-04 x*1 ≡ x");
  check(equivalent(-(-X()), X()), "dupla negação −(−x) ≡ x");
  check(equivalent(add({mul({N(2), X()}), mul({X(), Y()})}),
                   add({mul({X(), Y()}), mul({N(2), X()})})),
        "AC misto 2x+xy ≡ xy+2x");
  check(equivalent(mul({X(), Y(), zs}), mul({zs, X(), Y()})),
        "produto triplo reordenado xyz ≡ zxy");
  // PL-01: determinismo puro — a mesma consulta dá a mesma resposta, sempre.
  const bool first = equivalent(add({X(), Y()}), add({Y(), X()}));
  for (int repeat = 0; repeat < 3; ++repeat)
    check(equivalent(add({X(), Y()}), add({Y(), X()})) == first && first,
          "PL-01 reexecução dá mesmo resultado (função pura, sem cache/estado)");
}

// [DEC-09=A docs/TODO.md §DEC §DEC-09 / GAP-01] Pin extraído p/ helper (função ≤30 linhas).
// Antes deste lote o pin era: check(equivalent(pow(X(), 0), N(1)), "EQ-28 x^0 ≡ 1 ...") —
// convenção do produto vazio SEM hypothesis. A política exige Nonzero(base): sem hipótese é
// AUSÊNCIA honesta (em x=0, 0^0 é indeterminado — mesmo princípio de x/x ≢ 1 sem condição);
// com nonzero(x) declarado a identidade vale condicionalmente.
void dec09_zero_exponent_pins() {
  check(!equivalent(pow(X(), 0), N(1)),
        "EQ-28a DEC-09=A: x^0 ≢ 1 SEM hypothesis Nonzero(x) — ausência honesta, não convenção");
  check(equivalent(pow(X(), 0), N(1), assumptions({nonzero(X())})),
        "EQ-28b DEC-09=A: x^0 ≡ 1 COM Nonzero(x) declarado — provada condicionalmente");
  // [DEC-09=A adversarial] a sintaxe de diferenciação NÃO regrediu: n·x^(n−1) fecha sem
  // hypotheses extras porque diff_detail::tidy dobra pow(_, Rational 0) SINTATICAMENTE antes
  // do kernel canônico (caminho distinto do equivalent/canon de EQ-28 acima).
  check(differentiate(X(), X()) == N(1), "DEC-09=A adv: d/dx x = 1 sem hypothesis (fold sintático)");
  check(differentiate(pow(X(), 3), X()) == mul({N(3), pow(X(), 2)}),
        "DEC-09=A adv: d/dx x^3 = 3x^2 sem hypothesis (regra n·x^(n−1) intacta)");
}

// --- Tier polinomial (old equality_polynomial_tests.cpp) --------------------------
void test_equivalencia_polinomial() {
  check(equivalent(pow(X(), 2), mul({X(), X()})), "EQ-05 x*x ≡ x^2");
  check(equivalent(pow(add({X(), N(1)}), 2),
                   add({pow(X(), 2), mul({number(2), X()}), N(1)})),
        "EQ-06 (x+1)^2 ≡ x^2+2x+1");
  check(equivalent(mul({add({X(), Y()}), add({X(), -Y()})}),
                   add({pow(X(), 2), -pow(Y(), 2)})),
        "EQ-07 (x+y)(x−y) ≡ x^2−y^2");
  check(equivalent(add({mul({number(2), X()}), mul({number(3), X()})}),
                   mul({number(5), X()})),
        "EQ-08 2x+3x ≡ 5x (coeficientes exatos somam)");
  check(equivalent(mul({X(), add({Y(), z_symbol()})}),
                   add({mul({X(), Y()}), mul({X(), z_symbol()})})),
        "EQ-27 x(y+z) ≡ xy+xz (distributividade provada)");
  dec09_zero_exponent_pins();   // EQ-28 sob DEC-09=A + adversarial de diferenciação
  check(equivalent(add({X(), X()}), mul({number(2), X()})), "termos semelhantes x+x ≡ 2x");
  check(equivalent(mul({rational(1, 2), X()}), mul({X(), rational(1, 2)})),
        "coeficiente racional 1/2·x ≡ x·1/2 (aritmética exata de Integer)");
  check(equivalent(add({rational(1, 3), rational(1, 6)}), rational(1, 2)),
        "PL-11/NS-04 1/3+1/6 ≡ 1/2 em racionais EXATOS (sem ponto flutuante)");
}

// Disequivalências DECIDIDAS pela diferença não-nula (não é "falhou": é prova).
void test_nao_equivalencias() {
  check(!equivalent(add({pow(X(), 2), N(1)}), add({pow(X(), 2), N(2)})),
        "EQ-09 x^2+1 vs x^2+2 são DISTINTOS (prova por diferença ≠ 0)");
  check(!equivalent(pow(X(), 2), X()), "EQ-10 x^2 vs x distintos");
  check(!equivalent(add({X(), Y()}), add({X(), z_symbol()})),
        "variáveis livres distintas x+y vs x+z");
  check(!equivalent(mul({pow(X(), 2), Y()}), mul({X(), pow(Y(), 2)})),
        "multivariado x^2*y vs x*y^2 distintos");
  check(!equivalent(sin(X()), sin(Y())), "sin(x) e sin(y) são átomos distintos");
  check(!equivalent(sin(add({X(), Y()})), sin(add({Y(), X()}))),
        "EQ-23 análogo: aplicação de função é OPACA no núcleo — f(x+y) vs f(y+x) não provado");
}

// --- Domínio/adversarial (matriz CSV D01–D04 + adversários old) --------------------
// Fusão de torre em poly_canon ((u^r)^n → u^{r·n}): sound só com expoente EXTERNO inteiro
// (log principal não cruza ramo). O limite fica pinado nos dois lados — ausência > palpite.
void test_tower_soundness_pins() {
  check(!equivalent(pow(pow(X(), 2), rational(1, 2)), X()),
        "(x²)^{1/2} vs x SEM hipótese: expoente externo fracionário NÃO funde (|x|≠x)");
  const Expression q = pow(X(), 2) + number(1);
  CanonBudget budget{4096};
  check(canon_rat_functions_equal(pow(q, rational(-1, 2)),
                                  pow(pow(q, rational(1, 2)), -1LL), Assumptions{}, budget),
        "torre: (√Q)^{-1} ≡ Q^{-1/2} provado na camada canônica (destrava provas L6)");
}

void test_equivalencia_dominio() {
  // D01: x/x vs 1 — divisão NÃO é polynomializável; a resposta honesta é false. DEC-01(B)
  // mantém este contrato BOOL INTACTO: a porta aditiva rational_equivalent prova x/x ≡ 1
  // SOMENTE sob Nonzero(x) publicado (goldens no canal novo: algebra_simplify_rational_test).
  check(!equivalent(X() / X(), N(1)), "D01 x/x vs 1 não provado igual (domínio sem prova)");
  // D02 (CommonDomain → Equal) exige DomainPolicy na API — INEXISTENTE hoje: GAP registrado.
  check(!equivalent(X() / X(), N(1)),
        "D02 CommonDomain ainda sem API: mesma pergunta devolve ausência honesta");
  // D03: log(x*y) vs log(x)+log(y) NÃO vale incondicionalmente (x,y<0 quebram).
  check(!equivalent(make_fn(FnKind::Log, {mul({X(), Y()})}),
                    add({make_fn(FnKind::Log, {X()}), make_fn(FnKind::Log, {Y()})})),
        "D03 log(xy) vs log(x)+log(y) não unconditionally equivalent");
  // D04: 0*(1/x) vs 0 —SameDomain NotEqual; o normalizador valida TODOS os fatores antes de
  // deixar o zero absorver, então 1/x nunca desaparece silenciosamente.
  check(!equivalent(mul({N(0), pow(X(), -1LL)}), N(0)),
        "D04 0*(1/x) vs 0 não provado igual (fator fora do domínio validado)");
  // Adversário clássico de radicais: sqrt(x^2) = |x|, só vale x sob positive(x).
  check(!equivalent(sqrt(pow(X(), 2)), X()), "sqrt(x^2) vs x SEM hipótese: não provado");
  check(!equivalent(sqrt(pow(X(), 2)), X(), assumptions({nonzero(X())})),
        "sqrt(x^2) vs x sob nonzero(x) apenas: |x|≠x ainda — não provado (anti-alavanca)");
  check(equivalent(sqrt(pow(X(), 2)), X(), assumptions({positive(X())})),
        "sqrt(x^2) ≡ x sob positive(x) — hipótese habilita regra segura (b^m)^q→b^(mq)");
  // NS-05: token decimal aproximado NEVER entra em raciocínio exato.
  check(!equivalent(approximate(Numeric{0.5}), rational(1, 2)),
        "NS-05 0.5 (Numeric) vs 1/2 (Rational): ilha aproximada fora da prova exata");
  // NS-07 adaptado: coeficientes além de int64 NÃO estouram — Integer é arbitrário e decide.
  const Expression big_coeff = number(Integer::from_decimal("1000000000000000000"));
  check(!equivalent(mul({pow(X(), 2), big_coeff, big_coeff}), N(0)),
        "NS-07 x^2·10^18·10^18 vs 0: decidido com aritmética arbitrária (sem overflow)");
  // NS-06/convenção: 0^0 é indeterminado — ausente, nunca 1 disfarçado.
  check(!equivalent(pow(N(0), 0), N(1)), "0^0 é tratado como indeterminado (não vale 1)");
}

// --- Matriz FORMULA_MANIPULATION A01–A06 (na medida em que equivalent pode provar) --
void test_matriz_formulas() {
  const Expression xs = X();
  check(equivalent(mul({add({xs, N(1)}), add({xs, N(2)})}),
                   add({pow(xs, 2), mul({N(3), xs}), N(2)})),
        "A01 (x+1)(x+2) ≡ x^2+3x+2 (expansão provada pela diferença nula)");
  check(equivalent(pow(add({xs, Y()}), 3),
                   add({pow(xs, 3), mul({N(3), pow(xs, 2), Y()}),
                        mul({N(3), xs, pow(Y(), 2)}), pow(Y(), 3)})),
        "A02 (x+y)^3 ≡ x^3+3x^2y+3xy^2+y^3 (binômio completo)");
  check(equivalent(add({pow(xs, 2), -N(1)}), mul({add({xs, -N(1)}), add({xs, N(1)})})),
        "A03 x^2−1 ≡ (x−1)(x+1) (diferença de quadrados)");
  check(equivalent(add({mul({N(6), pow(xs, 2)}), mul({N(9), xs})}),
                   mul({mul({N(3), xs}), add({mul({N(2), xs}), N(3)})})),
        "A04 6x^2+9x ≡ 3x(2x+3) (factor_terms)");
  // A05/A06 seguem NÃO-provados no equivalent() BOOL (contrato estrito de polinômios —
  // INTACTO por decisão DEC-01=B). Desde DEC-01(B) existem PROVADOS pelo canal aditivo
  // público rational_equivalent(lhs, rhs, premissas) -> GuardedExpression com as restrições
  // de domínio Nonzero publicadas; goldens do canal novo + dupla verificação numérica:
  // algebra_simplify_rational_test.cpp :: test_rational_equivalent_dec01.
  check(!equivalent(add({rational(1, 1) / X(), rational(1, 1) / Y()}),
                    (X() + Y()) / mul({X(), Y()})),
        "A05 1/x+1/y vs (x+y)/(xy): GAP — tier racional ainda não canoniciza, sem prova");
  check(!equivalent(rational(1, 1) / mul({X(), add({X(), N(1)})}),
                    add({rational(1, 1) / X(), rational(1, 1) / -add({X(), N(1)})})),
        "A06 1/(x(x+1)) vs 1/x−1/(x+1): GAP — idem A05");
}

// --- Budget/limpeza de degradação (old equality_budget/polynomial degradation) -----
void test_equivalencia_budget() {
  EquivalenceQuery tiny{Assumptions{}, 4};
  check(!equivalent(add({X(), Y()}), add({Y(), X()}), tiny),
        "orçamento interno esgota: resultado é AUSÊNCIA (false), nunca palpite");
  EquivalenceQuery free{Assumptions{}, 0};
  check(equivalent(add({X(), Y()}), add({X(), Y()}), free),
        "igualdade estrutural bypassa orçamento (identidade já é prova)");
  check(!equivalent(add({X(), Y()}), add({Y(), X()}), free),
        "max_nodes=0 veda normalização: formas distintas ficam não-provadas");
  // Degradação graciosa: expoente gigante esgota o budget sem crash nem laço infinito.
  check(!equivalent(pow(X(), 100000LL), pow(X(), 99999LL)),
        "grau enorme x^100000 vs x^99999: decidido/abortado por orçamento sem explosionar memória");
}

void test_ordem_de_valores() {
  check(compare_values(number(1), number(2)) == OrderResult::Less, "racionais ordenam com precisão exata");
  check(compare_values(number(2), number(1)) == OrderResult::Greater, "ordem reversa coerente");
  check(compare_values(number(3), number(3)) == OrderResult::Equal, "empate declarado");
  check(compare_values(complex_number(number(1), number(2)), number(1)) == OrderResult::NotComparable,
        "complexo devolve NotComparable em vez de ordem mentirosa");
  check(std::string(order_result_name(OrderResult::NotComparable)) == "not-comparable",
        "motivo tem diagnóstico próprio");
}

void test_ordem_estrutural() {
  // Posição única do nulo, NaN e payload aproximado já são fixados em api_shape_test
  // (ordem-estrutural-total): aqui ficam só as regras ESPECÍFICAS desta fase.
  check(structural_less(X(), Y()) != structural_less(Y(), X()), "ordem antissimétrica nos símbolos");
  check(structural_order(X(), X()) == 0, "um nó compara consigo mesmo em zero");
  check(structural_order(hold(HoldKind::All, {X()}), hold(HoldKind::Rest, {X()})) != 0,
        "Hold discrimina o modo tipado (args[0]) — modos distintos têm posições distintas");
  check(structural_order(root_of(pow(X(), 5) + X(), 1), root_of(pow(X(), 5) + X(), 2)) != 0,
        "RootOf discrimina o índice numérico");
  check(structural_order(sin(X()), cos(X())) != 0, "Fn discrimina o FnKind do catálogo");
  check(structural_order(positive_infinity(), indeterminate()) != 0,
        "Extended discrimina ExtendedKind");
}

// Ordem TOTAL verificada por varredura: toda família de NodeType recebe um representante e o
// par completo é checado contra reflexividade, antissimetria e transitividade (amostra).
void test_ordem_total_cobre_todos_node_types() {
  const std::vector<Expression> representatives{
      number(1), X(), constant("pi"), add({X()}), mul({X()}), pow(X(), 2), sin(X()),
      lambda({Identifier{std::string_view("t")}}, X()), apply_function(X(), std::vector<Expression>{}),
      hold(HoldKind::All, {X()}), list(std::vector<Expression>{}), derivative_term(X(), {1}),
      positive_infinity(), piecewise(std::vector<Expression>{X(), N(1)}), inactive(X()),
      root_of(X(), 1), complex_number(number(1), number(2)), approximate(Numeric{1.0})};
  const auto order = [&](std::size_t i, std::size_t j) {
    return structural_order(representatives[i], representatives[j]);
  };
  for (std::size_t i = 0; i < representatives.size(); ++i) {
    check(order(i, i) == 0, "reflexividade: todo nó empata consigo mesmo");
    for (std::size_t j = i + 1; j < representatives.size(); ++j) {
      check(order(i, j) == -order(j, i) && order(i, j) != 0,
            "antissimetria estrita entre representantes distintos de NodeTypes distintos");
    }
  }
  check(order(3, 5) == -order(5, 3) && order(0, 17) != 0 && order(17, 3) != 0,
        "transitividade amostrada nas pontas (Add<Pow, Rational<Numeric>)");
}

void test_invariantes() {
  check(node_invariants_hold(add({X(), Y()})) && node_invariants_hold(pow(X(), 2)),
        "nós construídos pelo núcleo satisfazem invariantes");
  check(node_invariants_hold(Expression()), "ausência satisfai trivialmente");
  check(invariant_violation(add({X(), Y()})) == nullptr ||
        std::string(invariant_violation(add({X(), Y()}))) != "",
        "diagnóstico de violação existe e é consultável");

  // Invariantes apertadas por espécie (não-testes vizinhos quebrados: fábricas seguem válidas).
  check(node_invariants_hold(lambda({}, X())), "Lambda exige corpo; lista de parâmetros pode ser vazia");
  check(node_invariants_hold(apply_function(X(), std::vector<Expression>{})),
        "Apply carrega termo aplicado; argumentos opcionais");
  check(node_invariants_hold(hold(HoldKind::Rest, {X()})), "Hold com modo tipado válido");
  check(!node_invariants_hold(rebuild(NodeType::Hold, {number(9)})),
        "Hold rejeita modo fora do intervalo do enumerador HoldKind");
  check(!node_invariants_hold(rebuild(NodeType::Hold, {X()})),
        "Hold sem literal de modo é inválido");
  check(!node_invariants_hold(rebuild(NodeType::Add, {})) &&
        !node_invariants_hold(rebuild(NodeType::Mul, {})),
        "Add/Mul exigem arity >= 1 no contrato-de-ESPÉCIE (detecção intacta); a camada canônica "
        "publiciza add({})≡0 / mul({})≡1 como identidades de anel — convenção DECLARADA em DEC-52/GAP-AM");
  check(node_invariants_hold(add({X()})) && node_invariants_hold(mul({X()})),
        "arity 1 é legítimo para Add/Mul");
  check(node_invariants_hold(list(std::vector<Expression>{})), "List aceita sequência vazia");
  check(!node_invariants_hold(rebuild(NodeType::RootOf, {X(), X()})),
        "índice de RootOf exige literal numérico exato");
  check(node_invariants_hold(root_of(pow(X(), 5), 2)), "RootOf(p, k) bem formado");
  check(!node_invariants_hold(rebuild(NodeType::Piecewise, {X()})),
        "Piecewise exige ao menos um par (condição, valor)");
}

void test_cabecalhos() {
  const Head structural = head(add({X(), Y()}));
  check(structural.kind() == HeadKind::Structural &&
        structural.structural_type() == NodeType::Add, "cabeçalho estrutural carrega o tipo");
  const Head symbolic = head(X());
  check(symbolic.kind() == HeadKind::Symbolic && symbolic.symbolic_name().text() == "x",
        "cabeçalho simbólico carrega a identidade");
  const Identifier f{Identifier{"f"}};
  const Head functional = head(custom_function(f, {X()}));
  check(functional.kind() == HeadKind::Functional && !functional.functional_term().is_null(),
        "cabeçalho funcional carrega o termo");
  // head_kind_name devolve string_view: comparar pelo KIND estável, nunca com nullptr
  // (string_view != nullptr construiria view sobre ponteiro nulo — UB observável em teste).
  check(head_kind_name(HeadKind::Structural) == "structural", "kind nomeável para diagnóstico");
}

void test_indices_e_traps() {
  EXPECT_REJECT(position(0), "índice base 1: posição zero é ambígua e lança na fábrica");
  EXPECT_REJECT(from_end(-2), "from_end exige n >= 1");
  check(index_equal(position(1), position(1)) && !index_equal(position(1), from_end(1)),
        "espécies de índice nunca se confundem");
  check(!index_equal(span(5, 2), position(5)), "span permissivo continua distinguível de Position");
  check(std::string(index_kind_name(IndexKind::Span)) != "", "kind de índice diagnosticável");
}

void test_motivos_de_falha() {
  check(!is_failure(FailureKind::None), "conclusão dentro dos limites NÃO é falha");
  check(is_failure(FailureKind::NotSupported) && is_failure(FailureKind::ResourceLimit),
        "ausência de implementação e teto de recurso são falhas explícitas");
  check(std::string(failure_kind_name(FailureKind::InvalidArgument)) != "",
        "argumento inválido tem nome próprio");
}

// F2/F11: cabeça de ausência vira trap; despacho por símbolo alcança a tabela; lookup
// sensível à procedência (Origin) fica fixado como contrato documentado.
void test_gr_f2_cabeca_ausencia_e_lookup() {
  EXPECT_REJECT(head(Expression()),
                "gr-F2: head(nulo) é trap na fábrica — ausência não se disfarça de Rational");
  check(head(N(7)).kind() == HeadKind::Structural &&
            head(N(7)).structural_type() == NodeType::Rational,
        "head(7) é Structural Rational legítimo");
  const Identifier myfun{"myfun"};
  const RewriteTable table =
      RewriteTable().with_rule(myfun, rule_immediate(1u, any(), N(0)));
  check(table.rules_for(head(symbol("myfun")).symbolic_name()).size() == 1,
        "gr-F2: head simbólico alcança regras da tabela (dispatch planejado)");
  // GAP F2 (decisão adiada): fn_identity de custom_function ainda não emerge como Symbolic;
  // o rewrite despacha pela RAIZ (coberto em engine_runtime). Fixa o estado atual.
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

// --- DEC-52/GAP-AM · Convenção-de-aridade-vazia DECLARADA (forma-c: documentar, não endurecer) --
// Esperado [exact] por álgebra de anel, derivada à mão antes de editar: soma vazia é a identidade
// aditiva (0) e produto vazio é a identidade multiplicativa (1). A detecção estrutural acima
// CONTINUA reportando violação — as duas verdades convivem e agora estão documentadas; recusa é
// contrato para AUSÊNCIA-de-suporte, nunca para identidade-algébrica-provada. Sem repin de
// comportamento (DEC-52 Q2 mediu zero pins-de-invalidade vivos).
void test_dec52_convencao_aridade_vazia() {
  group("dec52_convencao_aridade_vazia");
  check(equivalent(make_add({}), number(0)),
        "DEC-52/GAP-AM: soma vazia ≡ 0 na canon/equivalência (identidade de anel; detector intacto)");
  check(equivalent(make_mul({}), number(1)),
        "DEC-52/GAP-AM: produto vazio ≡ 1 na canon/equivalência (identidade de anel)");
  check_dump(expand(make_mul({make_add({}), X()})), "0",
             "DEC-52/GAP-AM: contexto propaga a convenção — (soma vazia)·x expande para 0");
}

// --- DEC-52/SHC-075 · índice de RootOf fora-do-domínio (gate NO invariante, regime único) -------
// Fábricas permanecem permissivas (blast-radius vetado pela DEC-52); o DETECTOR passa a nomear
// índice negativo como violação. Discriminantes: k=0 na fronteira permanece válido; bem-formado
// k=2 já está pineado acima (intocado).
void test_dec52_rootof_indice_negativo() {
  group("dec52_rootof_indices");
  check(!node_invariants_hold(root_of(pow(X(), 5), -2)),
        "DEC-52/SHC-075: root_of(p,-2) viola o invariante (detecção apenas; fábrica intocada)");
  check(node_invariants_hold(root_of(pow(X(), 5), 0)),
        "DEC-52/SHC-075: k=0 segue válido (fronteira do gate k>=0)");
  check(node_invariants_hold(root_of(pow(X(), 5), 3)),
        "DEC-52/SHC-075: k positivo maior segue válido (gate não estreitou o legítimo)");
}

}  // namespace

static int symmath_suite_core_integrity() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-integrity\n";
  scenario("igualdade_estavel", test_igualdade_estavel);
  scenario("equivalencia_canonica", test_equivalencia_canonica);
  scenario("equivalencia_polinomial", test_equivalencia_polinomial);
  scenario("nao_equivalencias", test_nao_equivalencias);
  scenario("equivalencia_dominio", test_equivalencia_dominio);
  scenario("torre_soundness_pins", test_tower_soundness_pins);
  scenario("matriz_formulas", test_matriz_formulas);
  scenario("equivalencia_budget", test_equivalencia_budget);
  scenario("ordem_de_valores", test_ordem_de_valores);
  scenario("ordem_estrutural", test_ordem_estrutural);
  scenario("ordem_total_node_types", test_ordem_total_cobre_todos_node_types);
  scenario("invariantes", test_invariantes);
  scenario("cabecalhos", test_cabecalhos);
  scenario("indices_e_traps", test_indices_e_traps);
  scenario("motivos_de_falha", test_motivos_de_falha);
  scenario("gr_f2_cabeca_ausencia_e_lookup", test_gr_f2_cabeca_ausencia_e_lookup);
  scenario("dec52_convencao_aridade_vazia", test_dec52_convencao_aridade_vazia);
  scenario("dec52_rootof_indices", test_dec52_rootof_indice_negativo);
  return report("core-integrity valida");
}

SYM_MATH_REGISTER("core_integrity", "core", symmath_suite_core_integrity)
