// Módulo core-expression: construção da AST, operadores, nós especiais e pureza construtiva.
// Valida o CONTRATO do módulo (forma e imutabilidade), não matemática futura.
#include "../harness.hpp"

#include "internal/stack_budget.hpp"   // CANAL ÚNICO do teto (D4): leitura direta, sem espelho manual

#include <cmath>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_builders_operadores() {
  check_dump(add({X(), N(1)}), "add(x,1)", "add constructor direto");
  check(make_add({X(), Y()}) == add({X(), Y()}), "make_add == add");
  check(make_mul({X(), Y()}) == mul({X(), Y()}), "make_mul == mul");
  check_dump(pow(X(), 3), "pow(x,3)", "pow com expoente inteiro");
  check(((X() + 1) * (X() - 1)).type() == NodeType::Mul, "operador * produz Mul diretamente");
  check((N(1) / X()).type() == NodeType::Mul, "divisao e produto por potencia negativa");
}

void test_nos_estruturais() {
  const Expression expression = add({X(), Y()});
  check(expression.type() == NodeType::Add, "type() reporta o nó direto");
  check(expression.args().size() == 2, "args() devolve operandos diretos");
  check(count_nodes(pow(add({X(), N(1)}), 3)) == 5, "count_nodes conta a árvore completa");
  check(expression_head(add({X(), N(1)})) == NodeType::Add, "expression_head expõe o cabeçalho tipado");
  check(rebuild(NodeType::Add, expression.args()) == expression, "rebuild reconstrói o mesmo nó");
}

void test_nos_especiais() {
  check(is_list(list({X(), Y()})) && list({X(), Y()}).args().size() == 2, "list é nó próprio");
  const Expression held = hold(HoldKind::All, {X()});
  check(held.type() == NodeType::Hold && is_held(held), "hold preserva forma e é reconhecível");
  check(hold_kind_of(held) == HoldKind::All, "hold_kind_of recupera a variante");
  check(inactive(pow(X(), 2)).type() == NodeType::Inactive, "inactive é nó próprio");
  check(is_inactive(inactive(X())), "is_inactive distingue do hold");
}

void test_estendidos_e_logicos() {
  check(is_extended(positive_infinity()), "infinito estendido é nó próprio");
  check(extended_kind_of(indeterminate()) == ExtendedKind::Indeterminate, "indeterminado distinguível");
  check(std::string(extended_kind_name(ExtendedKind::PosInfinity)) != "", "kind tem diagnóstico");
  const Expression logic = cond_and({cond_equal(X(), N(0)), cond_greater(X(), N(0))});
  check(!logic.is_null() && is_conditional(logic), "cond_and monta valor lógico tipado");
  check(is_conditional(cond_not(cond_less(X(), Y()))), "negrelacional continua condicional");
  EXPECT_REJECT(piecewise({cond_greater(X(), N(0))}), "pares incompletos são recusados na construção");
  const Expression cases = piecewise({cond_greater(X(), N(0)), N(1)}, N(-1));
  check(is_piecewise(cases), "pares completos produzem nó Piecewise reconhecível");
  check(!is_held(cases) && !is_inactive(cases), "piecewise não se confunde com hold/inactive");
}

void test_funcoes_indefinidas_e_lambda() {
  const Identifier f{Identifier{"f"}};
  const Expression custom = custom_function(f, {X(), Y()});
  check(is_custom_function(custom), "custom_function é nó Fn com identidade");
  check(custom_function_name(custom) == f, "identidade recuperável por função dedicada");
  const Expression applied = apply_to_args(custom, list({X(), Y()}));
  check(applied.type() == NodeType::Apply, "apply_to_args usa os ARGUMENTOS do alvo");
  const Expression lam = lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)}));
  check(lam.type() == NodeType::Lambda, "lambda construída com parâmetros tipados");
}

void test_pureza_construtiva() {
  const Expression source = pow(add({X(), N(1)}), 3);
  const std::string before = format(source);
  for (int repeat = 0; repeat < 3; ++repeat) {
    expand(simplify(factor(source)));          // consumers não podem mutar o argumento
  }
  check(format(source) == before, "três consumer rounds deixaram a origem intacta");
  check(symbol("x") == symbol("x"), "construção é determinística (sem estado global)");
}

// ============ Cenários dourados da missão de inter-módulos (achados F*) ============

// F1 (CRÍTICO): operator==/expr_equal deve ler os payloads discriminantes que
// structural_order já usa; +∞ nunca pode conflagrar com Indeterminate.
void test_gr_f1_estendidos_e_payloads() {
  check(positive_infinity() != indeterminate(), "gr-F1: +inf != Indeterminate");
  check(negative_infinity() != positive_infinity(), "gr-F1: -inf != +inf");
  check(complex_infinity() != positive_infinity(), "gr-F1: complex-inf != +inf");
  check(positive_infinity() == positive_infinity(), "gr-F1: +inf é igual a si mesmo");
  const Expression half = approximate(Numeric{0.5});
  const Expression quarter = approximate(Numeric{0.25});
  check(half != quarter, "gr-F1: approx(0.5) != approx(0.25)");
  check(half == approximate(Numeric{0.5}), "gr-F1: payload idêntico permanece igual (roundtrip)");
  check(add({half}) != add({quarter}), "gr-F1: payload discrimina dentro de nó composto");
  const double nan_value = std::nan("");
  check(approximate(Numeric{nan_value}) == approximate(Numeric{nan_value}),
        "gr-F1: NaN com bits idênticos é igual (reflexiva, contrato de equivalence.hpp)");
  check(approximate(Numeric{nan_value}) != approximate(Numeric{0.0}), "gr-F1: NaN != zero");
}

void test_gr_f1_fn_identity() {
  const Identifier f{"f"}, g{"g"};
  check(custom_function(f, {X()}) != custom_function(g, {X()}), "gr-F1: f[x] != g[x]");
  check(custom_function(f, {X()}) == custom_function(f, {X()}), "gr-F1: f[x] == f[x] (roundtrip)");
  check(custom_function(f, {X()}) != custom_function(f, {Y()}), "gr-F1: argumentos seguem comparados");
  // A igualdade agora ACOMPANHA structural_order nos casos adversariais do finding.
  const Expression half = approximate(Numeric{0.5});
  const Expression quarter = approximate(Numeric{0.25});
  check(structural_order(positive_infinity(), indeterminate()) != 0,
        "structural_order sempre distinguiu extendeds");
  check((structural_order(half, quarter) == 0) == (half == quarter),
        "gr-F1: order==0 ⇔ == sobre payloads Numeric");
  check((structural_order(custom_function(f, {X()}), custom_function(g, {X()})) == 0) ==
            (custom_function(f, {X()}) == custom_function(g, {X()})),
        "gr-F1: order==0 ⇔ == sobre fn_identity");
}

void test_gr_f1_contrato_try_fn_kind() {
  const Identifier f{"f"};
  // Contrato try_fn_kind (nota secundária do F1): função custom É Fn com kind None explícito;
  // quem trata None como "catalogo desconhecido" confunde com nó malformado — aqui fica fixo.
  check(custom_function(f, {X()}).try_fn_kind().has_value() &&
            custom_function(f, {X()}).fn_kind() == FnKind::None,
        "contrato F1b: custom fn é Fn com FnKind::None explícito");
  check(!X().try_fn_kind().has_value(), "try_fn_kind ausente em não-Fn (distingue malformed)");
  check(sin(X()).try_fn_kind().has_value() && sin(X()).fn_kind() == FnKind::Sin,
        "fn nativa reporta seu kind de catálogo");
}

// ============ CORE-DEPTH-ABORT — teto defensivo de profundidade da AST ============
// O teto é LIDO DO CANAL ÚNICO symmath::internal::stack_budget_max_depth() (src/internal/
// stack_budget.hpp; dono: frente otimização-tamanho; calibração docs/size_ledger.md §8@7c424ce).
// NÃO existe mais espelho manual de número: host exercita 512 auditado (folga 3,4x-6x do lote
// CORE-DEPTH-ABORT), embarcado exercita o valor derivado de bytes-HWM (~16 níveis em task
// FreeRTOS). Árvore com nó a profundidade >= teto não aceita mais filhos; tentativa vira
// REJEIÇÃO NOMEADA (reject_overflow), jamais abort por stack overflow nem parcial silencioso.
long long depth_ceiling() { return internal::stack_budget_max_depth(); }

// Cadeia aninhada À ESQUERDA pura: e_{k+1} = Add(e_k, x); partindo de depth 1, apos n
// somas a profundidade final é n+1 (montagem iterativa — construcao nunca foi o risco).
Expression deep_chain(long long additions) {
  Expression chain = X();
  for (long long step = 0; step < additions; ++step) chain = chain + X();
  return chain;
}

void test_depth_abort_dentro_do_limite() {
  // Canal (ii) independente: dentro do limite a forma canônica segue saindo e confere com
  // MONTAGEM À MÃO (6·x via make_mul), não obtida da função sob teste.
  const Expression chain = deep_chain(5);   // profundidade final 6 — folga ampla
  check(chain.type() == NodeType::Add && !chain.is_null(), "construção profunda DENTRO do limite succeede");
  check(expr_equal(expand(chain), make_mul({number(6), X()})),
        "CORE-DEPTH-ABORT: expand(cadeia esquerda 6x) = 6·x EXATO contra montagem à mão");
  check_dump(chain, "add(add(add(add(add(x,x),x),x),x),x)",
             "CORE-DEPTH-ABORT: forma textual pinada à mão (traversals seguem saudáveis abaixo do teto)");
  {
    const Expression near_ceiling = deep_chain(depth_ceiling() - 1);   // profundidade exata no teto
    check(static_cast<long long>(count_nodes(near_ceiling)) == 2 * depth_ceiling() - 1,
          "CORE-DEPTH-ABORT: árvore NO TETO constrói inteira (teto lido do canal)");
  }   // escopo explícito: DESTRUIÇÃO profunda (~Node recursivo em cadeia no teto) completa — risco #2.
  check(true, "CORE-DEPTH-ABORT adversarial: destruição de árvore no teto sobrevive sem abortar o processo");
}

void test_depth_abort_acima_do_limite() {
  Expression chain = deep_chain(depth_ceiling() - 1);   // profundidade exatamente no teto: permitida
  check(!chain.is_null() && chain.type() == NodeType::Add, "depth == teto constrói (fronteira INCLUSIVA)");
  // Canal (i)+ausência nomeada: o nível além do teto é recusado por NOME (overflow), não abort.
  EXPECT_REJECT(chain = chain + X(),
                "CORE-DEPTH-ABORT: depth > teto => rejeição nomeada de limite (nunca stack-overflow/silêncio)");
  check(chain.type() == NodeType::Add && static_cast<long long>(count_nodes(chain)) == 2 * depth_ceiling() - 1,
        "a rejeição NÃO publica resultado parcial: prefixo anterior permanece íntegro e válido");
}

void test_depth_abort_largura_e_shallow() {
  // REGRESSÃO do caminho LARGO (regime dos goldens COR-02): largura sem profundidade não regrediu.
  std::vector<Expression> terms;
  long long expected_sum = 0;
  for (int k = 1; k <= 200; ++k) { terms.push_back(number(k)); expected_sum += k; }
  const Expression wide = make_add(terms);            // 200 termos, profundidade 1
  check(wide.type() == NodeType::Add && wide.args().size() == 200,
        "CORE-DEPTH-ABORT: árvore LARGA (profundidade 1) intocada pelo teto");
  check(expr_equal(expand(wide), number(expected_sum)),
        "REGRESSÃO: expand(soma plana 1..200) = 20100 EXATO (soma independente por Gauss)");
  // Shallow byte-idênticas: pins de forma existentes continuam válidos.
  check_dump(X() + X(), "add(x,x)", "REGRESSÃO: shallow continua byte-idêntica ao pin existente");
}

}  // namespace

static int symmath_suite_core_expression() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-expression\n";
  scenario("builders_e_operadores", test_builders_operadores);
  scenario("nos_estruturais", test_nos_estruturais);
  scenario("nos_especiais", test_nos_especiais);
  scenario("estendidos_e_logicos", test_estendidos_e_logicos);
  scenario("funcoes_indefinidas_e_lambda", test_funcoes_indefinidas_e_lambda);
  scenario("pureza_construtiva", test_pureza_construtiva);
  scenario("gr_f1_estendidos_e_payloads", test_gr_f1_estendidos_e_payloads);
  scenario("gr_f1_fn_identity", test_gr_f1_fn_identity);
  scenario("gr_f1_contrato_try_fn_kind", test_gr_f1_contrato_try_fn_kind);
  scenario("core_depth_abort_dentro_do_limite", test_depth_abort_dentro_do_limite);
  scenario("core_depth_abort_acima_do_limite", test_depth_abort_acima_do_limite);
  scenario("core_depth_abort_largura_e_shallow", test_depth_abort_largura_e_shallow);
  return report("core-expression valida");
}

SYM_MATH_REGISTER("core_expression", "core", symmath_suite_core_expression)
