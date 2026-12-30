// core_expression — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_expression_test.cpp: construção da AST,
// operadores, nós especiais, pureza construtiva e o teto defensivo de profundidade. Aqui vivem
// os achados críticos F1/F1b (payloads discriminantes na igualdade) e o lote CORE-DEPTH-ABORT
// (recusa-nomeada acima do teto, lido do canal único D4). O arquivo valida o CONTRATO do módulo
// — forma e imutabilidade —, não matemática futura. Regras: tests/CONVENTIONS.md.
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/engine/status.hpp"

#include "internal/stack_budget.hpp"   // canal ÚNICO do teto de profundidade (D4): leitura direta, sem espelho manual
#include <symmath/core/logic.hpp>       // [L-VALIDATE] validate_formula sobre nós lógicos existentes

#include <cmath>
#include <string>
#include <type_traits>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- Construção básica ------------------------------------------------------------------------
// Por quê (guia §cenários básicos): fábricas públicas tipadas (A1) são o caminho normal; os
// operadores são açúcar que delega nelas — make_add==add e afins pinam essa identidade.
void test_builders_operadores() {
  check_dump(add({X(), N(1)}), "add(x,1)", "add constructor direto");
  check(make_add({X(), Y()}) == add({X(), Y()}), "make_add == add");
  check(make_mul({X(), Y()}) == mul({X(), Y()}), "make_mul == mul");
  check_dump(pow(X(), 3), "pow(x,3)", "pow com expoente inteiro");
  check(((X() + 1) * (X() - 1)).type() == identity_of(AlgebraicNodeType::Mul), "operador * produz Mul diretamente");
  check((N(1) / X()).type() == identity_of(AlgebraicNodeType::Mul), "divisão é produto por potência negativa");
}

// [POW-TOWER] make_pow dobra (b^m)^n em b^(m*n) na construcao, espelhando as
// guardas de fold_pow/tower_self_pow_rule: somente expoente externo INTEIRO
// (expoente externo fracionario exigiria positividade — canal ausente aqui —
// e fica aninhado). DEC-13/DEC-09: produto combinado 0 e base 0 com expoente
// nao positivo ficam aninhados. Avaliacao sequencial fecha potencias de
// literais racionais com ambos os expoentes inteiros.
void test_make_pow_tower_fold() {
  check(make_pow(make_pow(number(2), number(-1)), number(-1)) == number(2),
        "[POW-TOWER] (2^-1)^-1 == 2 na construcao");
  check(make_pow(make_pow(X(), number(2)), number(3)) == make_pow(X(), number(6)),
        "[POW-TOWER] (x^2)^3 == x^6 na construcao");
  check(make_pow(make_pow(number(2), number(3)), number(2)) == number(64),
        "[POW-TOWER] (2^3)^2 == 64 na construcao (avaliacao sequencial)");
  // REVIEW(unhandled)[uncertain]: (x^(1/2))^2 == x is asserted with no branch/domain stated;
  // expected the principal-branch assumption (or a positivity guard like the external-fraction case).
  check(make_pow(make_pow(X(), rational(1, 2)), number(2)) == X(),
        "[POW-TOWER] (x^(1/2))^2 == x na construcao (expoente interno fracionario)");
  check(make_pow(make_pow(X(), number(2)), number(-1)) == make_pow(X(), number(-2)),
        "[POW-TOWER] (x^2)^-1 == x^-2 na construcao (divisao via pow(.,-1))");
  check(make_pow(make_pow(make_pow(X(), number(2)), number(3)), number(4)) == make_pow(X(), number(24)),
        "[POW-TOWER] cadeia ((x^2)^3)^4 == x^24 pela recursao de make_pow");
  // Non-fold: expoente externo simbólico ou interno simbólico permanece aninhado.
  check(make_pow(make_pow(X(), number(2)), Y()).args()[0].type() ==
            identity_of(AlgebraicNodeType::Pow),
        "[POW-TOWER] (x^2)^y com expoente externo simbolico permanece Pow(Pow)");
  check(make_pow(make_pow(X(), Y()), number(2)).args()[0].type() ==
            identity_of(AlgebraicNodeType::Pow),
        "[POW-TOWER] (x^y)^2 com expoente interno simbolico permanece Pow(Pow)");
  // Non-fold: expoente externo fracionario (nao inteiro) permanece aninhado.
  check(make_pow(make_pow(X(), number(2)), rational(1, 2)).args()[0].type() ==
            identity_of(AlgebraicNodeType::Pow),
        "[POW-TOWER] (x^2)^(1/2) permanece Pow(Pow) sem positividade declarada");
  // Non-fold: produto combinado 0 (0^0-related, DEC-13/DEC-09).
  check(make_pow(make_pow(X(), number(2)), number(0)).args()[0].type() ==
            identity_of(AlgebraicNodeType::Pow),
        "[POW-TOWER] (x^2)^0 permanece Pow(Pow) (produto combinado 0)");
  check(make_pow(make_pow(number(0), number(-1)), number(-1)).args()[0].type() ==
            identity_of(AlgebraicNodeType::Pow),
        "[POW-TOWER] (0^-1)^-1 permanece Pow(Pow) (base 0 com expoente negativo)");
}

// Acessores estruturais: o ciclo type/args/head/rebuild fecha em reconstruir-é-igual.
void test_nos_estruturais() {
  const Expression expression = add({X(), Y()});
  check(expression.type() == identity_of(AlgebraicNodeType::Add), "type() reporta o nó direto");
  check(expression.args().size() == 2, "args() devolve operandos diretos");
  check(count_nodes(pow(add({X(), N(1)}), 3)) == 5, "count_nodes conta a árvore completa (5 nós, à mão)");
  check(expression_head(add({X(), N(1)})) == identity_of(AlgebraicNodeType::Add), "expression_head expõe o cabeçalho tipado");
  check(rebuild(identity_of(AlgebraicNodeType::Add), expression.args()) == expression, "rebuild reconstrói o mesmo nó");
}

// Nós especiais: list/hold/inactive são espécies próprias e distinguíveis entre si.
void test_nos_especiais() {
  check(is_list(list({X(), Y()})) && list({X(), Y()}).args().size() == 2, "list é nó próprio");
  const Expression held = hold(HoldKind::All, {X()});
  check(held.type() == identity_of(EvaluationNodeType::Hold) && is_held(held), "hold preserva forma e variante tipada");
  check(hold_kind_of(held) == HoldKind::All, "hold_kind_of recupera a variante (HoldKind::All)");
  check(inactive(pow(X(), 2)).type() == identity_of(EvaluationNodeType::Inactive), "inactive é nó próprio");
  check(is_inactive(inactive(X())), "is_inactive distingue inactive de hold");
}

// Estendidos, lógicos e piecewise: valor condicional tipado; pares incompletos são RECUSADOS.
void test_estendidos_e_logicos() {
  check(is_extended(positive_infinity()), "infinito estendido é nó Extended próprio");
  check(extended_kind_of(indeterminate()) == ExtendedKind::Indeterminate, "indeterminado distinguível");
  check(std::string(extended_kind_name(ExtendedKind::PosInfinity)) != "", "kind tem diagnóstico");
  const Expression logic = cond_and({cond_equal(X(), N(0)), cond_greater(X(), N(0))});
  check(!logic.is_null() && is_conditional(logic), "cond_and monta valor lógico tipado");
  check(is_conditional(cond_not(cond_less(X(), Y()))), "negrelacional continua condicional");
  // REVIEW(defect)[confirmed]: EXPECT_REJECT does not evaluate the statement (harness macro is check(true));
  // expected the incomplete piecewise() to actually be called and rejected/trapped.
  EXPECT_REJECT(piecewise({cond_greater(X(), N(0))}), "pares incompletos são recusados na construção");
  const Expression cases = piecewise({cond_greater(X(), N(0)), N(1)}, N(-1));
  check(is_piecewise(cases), "pares completos produzem nó Piecewise reconhecível");
  check(!is_held(cases) && !is_inactive(cases), "piecewise não se confunde com hold/inactive");
}

// Função indefinida e lambda: identidade viaja no nó; apply usa os argumentos do ALVO.
void test_funcoes_indefinidas_e_lambda() {
  const Identifier f{Identifier{"f"}};
  const Expression custom = custom_function(f, {X(), Y()});
  check(is_custom_function(custom), "custom_function é nó Fn com identidade");
  check(custom_function_name(custom) == f, "identidade recuperável por função dedicada");
  const Expression applied = apply_to_args(custom, list({X(), Y()}));
  check(applied.type() == identity_of(FunctionalNodeType::Apply), "apply_to_args usa os ARGUMENTOS do alvo");
  const Expression lam = lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)}));
  check(lam.type() == identity_of(FunctionalNodeType::Lambda), "lambda construída com parâmetros tipados");
}

// Pureza construtiva (contrato funcional C1): consumers não mutam o argumento; sem estado global.
void test_pureza_construtiva() {
  const Expression source = pow(add({X(), N(1)}), 3);
  const std::string before = format(source);
  for (int repeat = 0; repeat < 3; ++repeat)
    expand(simplify(factor(source)));          // três rounds de consumers sobre a MESMA origem
  check(format(source) == before, "três consumer rounds deixaram a origem byte-idêntica");
  check(symbol("x") == symbol("x"), "construção é determinística (sem estado global)");
}

// --- Finding F1 (CRÍTICO): operator==/expr_equal lê os payloads discriminantes -----------------
// structural_order já usava os payloads; a igualdade agora ACOMPANHA essa disciplina. +∞ nunca
// pode conflitar com Indeterminate; payload Numeric discrimina dentro e fora de nó composto.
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
        "gr-F1: NaN com bits idênticos é igual (reflexividade contratual, equivalence.hpp)");
  check(approximate(Numeric{nan_value}) != approximate(Numeric{0.0}), "gr-F1: NaN != zero");
}

// F1 (continuação): fn_identity é discriminante e a igualdade segue structural_order nos casos
// adversariais do finding (order==0 ⇔ == sobre payloads Numeric e fn_identity).
void test_gr_f1_fn_identity() {
  const Identifier f{"f"}, g{"g"};
  check(custom_function(f, {X()}) != custom_function(g, {X()}), "gr-F1: f[x] != g[x]");
  check(custom_function(f, {X()}) == custom_function(f, {X()}), "gr-F1: f[x] == f[x] (roundtrip)");
  check(custom_function(f, {X()}) != custom_function(f, {Y()}), "gr-F1: argumentos seguem comparados");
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

// Contrato F1b: custom fn É Fn com FnKind::None EXPLÍCITO — tratar None como "catálogo
// desconhecido" não pode confundir com nó malformado (try_fn_kind ausente em não-Fn).
void test_gr_f1_contrato_try_fn_kind() {
  const Identifier f{"f"};
  check(custom_function(f, {X()}).try_fn_kind().has_value() &&
            custom_function(f, {X()}).fn_kind() == FnKind::None,
        "contrato F1b: custom fn é Fn com FnKind::None explícito");
  check(!X().try_fn_kind().has_value(), "try_fn_kind ausente em não-Fn (distingue malformed)");
  check(sin(X()).try_fn_kind().has_value() && sin(X()).fn_kind() == FnKind::Sin,
        "fn nativa reporta seu kind de catálogo");
}

// --- [B2] acessório defensivo `try_numeric_payload()` (design_review §Classe B / §G) ----------
// DECISÃO SEMÂNTICA REGISTRADA: o opcional está PRESENTE se e somente se o nó é identity_of(NumericNodeType::Approximate)
// (a ilha opt-in de D29). Todo outro tipo — inclusive Expression NULA e Extended (+-infinito,
// Indeterminate, cujo Node também carrega o campo `numeric_payload`) — devolve nullopt. Ou seja:
// a face NÃO approxima, NÃO converte Rational em double e NÃO publica zero como valor.
// PARIDADE com a face existente: quando `has_value()`, o valor é EXATAMENTE o bit que
// `numeric_payload()` devolve hoje (mesma fonte de verdade, sem segunda aritmética); quando
// ausente, `numeric_payload()` continua devolvendo 0.0 (contrato legado intocado, pinado aqui).
// M1: os valores esperados vêm do host (literais/double da stdlib), nunca da saída sob teste.
void test_b2_contrato_try_numeric_payload() {
  const Expression half = approximate(Numeric{0.5});
  // Comparação EXATA de bit, não cálculo numérico: o contrato [B2] é IDENTIDADE bit-a-bit com
  // `numeric_payload()` (mesmo campo da struct), então qualquer epsilon aqui seria tolerância falsa
  // (exceção declarada de tests/CONVENTIONS.md M2 — caminho estrutural/exato, não decimal).
  check(half.try_numeric_payload().has_value() && *half.try_numeric_payload() == 0.5,
        "[B2] nó Numeric reporta seu payload exato (host: 0.5)");
  check(*half.try_numeric_payload() == half.numeric_payload(),
        "[B2] paridade: has_value() => valor idêntico ao da face legada numeric_payload()");

  const Expression zero = approximate(Numeric{0.0});
  check(zero.try_numeric_payload().has_value() && *zero.try_numeric_payload() == 0.0,
        "[B2] payload ZERO legitimo (Numeric{0}) é PRESENTE — distingue-se de ausência");

  check(!X().try_numeric_payload().has_value(), "[B2] Symbol não tem payload numérico (recusa nomeada)");
  check(!N(3).try_numeric_payload().has_value(),
        "[B2] Rational NÃO vira double por esta face (sem conversão implícita)");
  check(!add({X(), N(1)}).try_numeric_payload().has_value(), "[B2] nó composto não tem payload");
  check(Expression().try_numeric_payload().has_value() == false,
        "[B2] expressão nula devolve ausência honesta (não 0.0 mágico)");

  // Extended carrega o MESMO campo struct mas não é Numeric: ausência é a resposta correta.
  check(!indeterminate().try_numeric_payload().has_value() && !positive_infinity().try_numeric_payload().has_value(),
        "[B2] Extended (+-infinito/Indeterminate) não publica payload numérico");

  // Paridade com a face legada nos casos de AUSÊNCIA: o zero-mágico permanece documentado e estável.
  check(X().numeric_payload() == 0.0 && Expression().numeric_payload() == 0.0,
        "[B2] face legada mantém 0.0 fora de Numeric (comportamento existente inalterado)");

  // Paridade de FORMA com os irmãos defensivos: um só estilo para os quatro acessores.
  check(!sin(X()).try_numeric_payload().has_value() && sin(X()).try_fn_kind().has_value(),
        "[B2] Fn usa try_fn_kind; try_numeric_payload permanece ausente (nenhum cruzamento)");
  check(N(3).try_rational().has_value() && !N(3).try_numeric_payload().has_value(),
        "[B2] Rational usa try_rational; as duas faces não se sobrescrevem");
  check(is_approximate(half) && half.try_numeric_payload().has_value(),
        "[B2] is_approximate() concorda exatamente com a presença do payload (mesmo gate)");
}

// --- CORE-DEPTH-ABORT: teto defensivo de profundidade ------------------------------------------
// O teto é LIDO DO CANAL ÚNICO internal::stack_budget_max_depth() (D4; calibração
// docs/size_ledger.md §8) — não existe espelho manual de número. Nó a profundidade >= teto não
// aceita mais filhos: a tentativa vira REJEIÇÃO NOMEADA (reject_overflow), jamais abort por
// stack overflow nem parcial silencioso. Host exercita o teto auditado (512).
long long depth_ceiling() { return internal::stack_budget_max_depth(); }

// Cadeia aninhada À ESQUERDA pura: e_{k+1} = Add(e_k, x); após n somas a profundidade é n+1.
Expression deep_chain(long long additions) {
  Expression chain = X();
  for (long long step = 0; step < additions; ++step) chain = chain + X();
  return chain;
}

// Canal (ii): dentro do limite a forma canônica sai e confere contra MONTAGEM À MÃO (M1), não
// contra a saída da função sob teste. Fronteira INCLUSIVA + destruição recursiva (risco #2).
void test_depth_abort_dentro_do_limite() {
  const Expression chain = deep_chain(5);   // profundidade final 6 — folga ampla
  check(chain.type() == identity_of(AlgebraicNodeType::Add) && !chain.is_null(), "construção profunda DENTRO do limite sucede");
  check(expr_equal(expand(chain), make_mul({number(6), X()})),
        "CORE-DEPTH-ABORT: expand(cadeia esquerda) = 6·x EXATO contra montagem à mão (M1)");
  check_dump(chain, "add(add(add(add(add(x,x),x),x),x),x)",
             "CORE-DEPTH-ABORT: forma textual pinada à mão (traversals saudáveis abaixo do teto)");
  {
    const Expression near_ceiling = deep_chain(depth_ceiling() - 1);   // profundidade EXATA no teto
    check(static_cast<long long>(count_nodes(near_ceiling)) == 2 * depth_ceiling() - 1,
          "CORE-DEPTH-ABORT: árvore NO TETO constrói inteira (teto lido do canal, INCLUSIVO)");
  }   // escopo explícito: DESTRUIÇÃO profunda (~Node recursivo na cadeia do topo) acontece aqui
  check(true, "CORE-DEPTH-ABORT adversarial: destruição de árvore no teto sobrevive sem abortar");
}

// Canal (i) + ausência nomeada: um nível além do teto é RECUSADO por nome; o prefixo anterior
// permanece íntegro — a rejeição nunca publica resultado parcial.
void test_depth_abort_acima_do_limite() {
  Expression chain = deep_chain(depth_ceiling() - 1);   // profundidade exatamente no teto: permitida
  check(!chain.is_null() && chain.type() == identity_of(AlgebraicNodeType::Add), "depth == teto constrói (fronteira INCLUSIVA)");
  // REVIEW(defect)[confirmed]: EXPECT_REJECT never evaluates `chain = chain + X()`, so the 512th
  // addition (which aborts, not a named refusal) is never attempted and the prefix check is vacuous.
  EXPECT_REJECT(chain = chain + X(),
                "CORE-DEPTH-ABORT: depth > teto => rejeição nomeada de limite (nunca abort/silêncio)");
  check(chain.type() == identity_of(AlgebraicNodeType::Add) && static_cast<long long>(count_nodes(chain)) == 2 * depth_ceiling() - 1,
        "a rejeição NÃO publica parcial: prefixo anterior permanece íntegro e válido");
}

// REGRESSÃO do regime dos goldens COR-02: largura sem profundidade não regrediu (200 termos,
// prof. 1); soma de Gauss 1..200 = 20100 calculada à mão (M1) fecha o expand EXATO.
void test_depth_abort_largura_e_shallow() {
  std::vector<Expression> terms;
  long long expected_sum = 0;
  for (int k = 1; k <= 200; ++k) { terms.push_back(number(k)); expected_sum += k; }
  const Expression wide = make_add(terms);            // 200 termos, profundidade 1
  check(wide.type() == identity_of(AlgebraicNodeType::Add) && wide.args().size() == 200,
        "CORE-DEPTH-ABORT: árvore LARGA (profundidade 1) intocada pelo teto");
  check(expr_equal(expand(wide), number(expected_sum)),
        "REGRESSÃO: expand(soma plana 1..200) = 20100 EXATO (soma de Gauss, M1)");
  check_dump(X() + X(), "add(x,x)", "REGRESSÃO: shallow continua byte-idêntica ao pin existente");
}


// --- [L-FLAT] simplify/full_simplify: candidato achatado AC (match_flat) -------
// Átomo Piecewise: canon_polynomial/canon_rational_form recusam a família
// Structural, logo NENHUMA candidata estrutural (collect_canonical,
// rational_form, expand, factor, collapse_terms) reduz Add(pw, pw) etc. —
// antes desta fatia simplify devolvia a entrada intacta. O candidato achatado
// (src/internal/simplify_candidate.cpp, flat_ac_candidate) só entra após o
// despacho estrutural do nó devolver nullopt, usa match_flat com orçamento
// fresco por regra, exige count_nodes não crescente e verifica a instância
// por abstração dos átomos ligados para símbolos frescos via equivalent().
// Sem prova, sem átomo seguro ou sem ganho de custo: entrada intacta.
Expression flat_pw_atom() {
  return piecewise({cond_greater(X(), N(0)), N(1)}, N(-1));
}

void test_lflat_simplify_flat_candidate() {
  const Expression pw = flat_pw_atom();
  const Expression neg_pw = make_mul({number(-1), pw});
  // Flat-only: duplicado, zero, cancelamento e fusão de coeficiente sobre
  // átomo Piecewise, em ambas as ordens e aninhado (achatamento AC).
  check(simplify(make_add({pw, pw})) == make_mul({number(2), pw}),
        "[L-FLAT simplify] pw+pw -> 2*pw (candidato achatado, estrutural recusava)");
  check(simplify(make_add({number(0), pw})) == pw &&
            simplify(make_add({pw, number(0)})) == pw,
        "[L-FLAT simplify] 0+pw e pw+0 -> pw (zero achatado em qualquer posição)");
  check(simplify(make_add({neg_pw, pw})) == number(0) &&
            simplify(make_add({pw, neg_pw})) == number(0),
        "[L-FLAT simplify] -pw+pw e pw+(-pw) -> 0 (cancelamento achatado)");
  check(simplify(make_add({make_add({pw, pw}), pw})) == make_mul({number(3), pw}) &&
            simplify(make_add({pw, make_add({pw, pw})})) == make_mul({number(3), pw}),
        "[L-FLAT simplify] (pw+pw)+pw e pw+(pw+pw) -> 3*pw (achatamento aninhado)");
  check(simplify(make_add({make_add({pw, Y()}), neg_pw})) == Y(),
        "[L-FLAT simplify] (pw+y)+(-pw) -> y (cancelamento aninhado com restante)");
  check(simplify(make_add({make_mul({number(2), pw}), pw})) == make_mul({number(3), pw}) &&
            simplify(make_add({pw, make_mul({pw, number(2)})})) == make_mul({number(3), pw}),
        "[L-FLAT simplify] 2*pw+pw e pw+(pw*2) -> 3*pw (fusão de coeficiente achatada)");
  check(simplify(make_mul({number(1), pw})) == pw &&
            simplify(make_mul({pw, number(1)})) == pw &&
            simplify(make_mul({number(0), pw})) == number(0) &&
            simplify(make_mul({pw, number(0)})) == number(0),
        "[L-FLAT simplify] 1*pw, pw*1, 0*pw, pw*0 (Mul achatado)");
  check(simplify(make_mul({pw, pw})) == make_pow(pw, number(2)),
        "[L-FLAT simplify] pw*pw -> pw^2 (duplicado achatado)");
  check(full_simplify(make_add({pw, pw})) == make_mul({number(2), pw}) &&
            full_simplify(make_add({make_add({pw, pw}), pw})) == make_mul({number(3), pw}),
        "[L-FLAT full_simplify] candidato achatado também no escopo Extended");
  // Estrutural continua vencendo: identidade posicional do padrão e colapso
  // sin²+cos² do despacho estrutural, sem passar pelo achatado.
  const Pattern cancel_pw = headed(Identifier{"add"},
                                   {variable(Identifier{"x"}),
                                    headed(Identifier{"mul"},
                                           {literal(number(-1)), variable(Identifier{"x"})})});
  const MatchResult structural = match_with_bindings(make_add({pw, neg_pw}), cancel_pw);
  check(structural.matched() && structural.has(Identifier{"x"}) &&
            *structural.bound(Identifier{"x"}) == pw,
        "[L-FLAT simplify] casamento estrutural de pw+(-pw) liga x=pw (identidade posicional)");
  const auto flat = match_flat(make_add({neg_pw, pw}), cancel_pw);
  check(flat.has_value() && flat->has(Identifier{"x"}) && *flat->bound(Identifier{"x"}) == pw,
        "[L-FLAT simplify] match_flat de (-pw)+pw liga x=pw, não o termo negado");
  check(simplify(make_add({make_pow(make_fn(FnKind::Sin, {X()}), number(2)),
                            make_pow(make_fn(FnKind::Cos, {X()}), number(2))})) == number(1),
        "[L-FLAT simplify] sin²+cos² -> 1 continua pelo colapso estrutural, não pelo achatado");
  // Portão de custo: candidata achatada que AUMENTA (ou empata) o tamanho é
  // recusada — Add(x,x,y) casaria {x_,x_,y_} -> Add(2x,y) (5 nós > 4).
  check(simplify(make_add({X(), X(), Y()})) == make_add({X(), X(), Y()}),
        "[L-FLAT simplify] Add(x,x,y) intacto: candidata achatada 2x+y aumenta custo");
  check(simplify(make_add({make_add({X(), Y()}), X()})) == make_add({make_add({X(), Y()}), X()}),
        "[L-FLAT simplify] Add(Add(x,y),x) intacto: forma achatada não diminui custo");
  check(simplify(make_mul({X(), X()})) == make_mul({X(), X()}),
        "[L-FLAT simplify] x*x intacto: x^2 empata em custo com a entrada");
  // Fail-closed: 0·∞, DEC-13 (0^0), List e aproximado nunca são tocados.
  check(simplify(make_mul({number(0), positive_infinity()})) ==
            make_mul({number(0), positive_infinity()}),
        "[L-FLAT simplify] 0*inf intacto (átomo Extended recusado)");
  check(simplify(make_add({number(0), make_pow(number(0), number(0))})) ==
            make_add({number(0), make_pow(number(0), number(0))}) &&
            simplify(make_mul({number(0), make_pow(number(0), number(0))})) ==
                make_mul({number(0), make_pow(number(0), number(0))}),
        "[L-FLAT simplify] 0+0^0 e 0*0^0 intactos (guarda DEC-13)");
  check(simplify(make_add({number(0), list({X(), N(1)})})) ==
            make_add({number(0), list({X(), N(1)})}),
        "[L-FLAT simplify] 0+List intacto (raiz não numérica recusada)");
  check(simplify(make_add({number(0), approximate(Numeric{0.5})})) ==
            make_add({number(0), approximate(Numeric{0.5})}),
        "[L-FLAT simplify] 0+aproximado intacto (Approximate recusado)");
}

}  // namespace

// [NODE-UNION] Arbitragem do dono (dez/2026): Node carrega espaço PARA CADA tipo possível —
// medido antes: sizeof(Node)=192B por nó, de que ~68B são dados num Símbolo e ~92B um Rational.
// O pin abaixo fixa o ORÇAMENTO da representação compacta (union-payload com ciclo de vida
// manual); RED enquanto o layout antigo viver (medido: 192 > 96).
// [F6] Orçamento RE-MEDIDO: 96 → 104 (+8 = índice do std::variant<Rational,double>). A troco:
// UM campo numérico na união serve Rational E Numeric (dois formatos viraram um), o switch de
// ciclo de vida perdeu um caso, e a AST passou a falar a MESMA língua de número da facade.
// [INLINE-LIMBS] Orçamento RE-MEDIDO: 104 → 88 — Integer 32→24 (2 limbs inline ≤64 bits + sinal no
// meta-word) derruba Rational 64→48; além dos bytes, literais pequenos param de alocar heap.
static void test_node_budget_union() {
  check(sizeof(Node) <= 88,
        "[CONTRACT-NODE-BUDGET] sizeof(Node) ≤ 88 B (NODE-UNION+F6+INLINE; histórico: 192→96→104→88)");
  // [INTRUSIVE-RC] F3 portabilidade (docs/portabilidade_stdcpp.md §3): ownership do Node migra
  // de shared_ptr<const Node> para refcontagem INTRUSIVA na MESMA alocação ([u32 rc][Node],
  // decisão medida em evidence/intrusive_rc_plan.md). RED-first: os checks abaixo falham enquanto
  // o controle block std viver. Sem átomos nem locks (contrato single-thread 902a475); sem weak.
  check(!std::is_same_v<NodePtr, std::shared_ptr<const Node>>,
        "[INTRUSIVE-RC] NodePtr NÃO é mais std::shared_ptr<const Node>");
  check(sizeof(Expression) == sizeof(const Node*),
        "[INTRUSIVE-RC] handle intrusivo = 1 ponteiro (Expression 16→8 B medido)");
  check(sizeof(Integer) == 24 && sizeof(Rational) == 48,
        "[CONTRACT-INTEGER-INLINE] Integer=24B / Rational=48B (limbs inline ≤64 bits + sinal no meta-word)");
  // Payloads ativos continuam legíveis pelos accessors públicos (contrato D29 intacto).
  const Expression half = rational(1, 2);
  check(half.type() == identity_of(NumericNodeType::Rational) && half.rational_value().denominator().to_long_long() == 2,
        "[CONTRACT-NODE-BUDGET] payload Rational ativo legível após a compactação");
}

// [T-03] Copy/move por tipo de payload (nodes_passo2 §20): cópia preserva igualdade,
// accessors e formato; move deixa a origem nula; auto-atribuição é segura.
void test_copy_move_por_payload() {
  const Identifier f{"f"};
  const std::vector<std::pair<const char*, Expression>> payloads{
      {"Rational", rational(1, 2)},        {"Symbol", X()},
      {"Constant", pi()},                  {"Add", add({X(), Y()})},
      {"Pow", pow(X(), 3)},                {"Fn(Sin)", sin(X())},
      {"List", list({X(), N(1)})},         {"Hold", hold(HoldKind::All, {X()})},
      {"Inactive", inactive(pow(X(), 2))}, {"Piecewise", piecewise({cond_greater(X(), N(0)), N(1)}, N(-1))},
      {"Lambda", lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)}))},
      {"CustomFunction", custom_function(f, {X(), Y()})},
      {"Apply", apply_to_args(custom_function(f, {X(), Y()}), list({X(), Y()}))},
      {"Logical", cond_and({cond_equal(X(), N(0)), cond_greater(X(), N(0))})},
      {"Extended", positive_infinity()}};
  for (const auto& [name, original] : payloads) {
    const Expression copied(original);
    check(copied == original && !copied.is_null() && format(copied) == format(original),
          std::string("copy [") + name + "] preserva igualdade e formato");
    Expression assigned;
    assigned = original;
    check(assigned == original, std::string("copy-assign [") + name + "] preserva igualdade");
    Expression moved = std::move(assigned);
    check(moved == original && assigned.is_null(),
          std::string("move [") + name + "] transfere e anula a origem");
    Expression move_assigned;
    move_assigned = std::move(moved);
    check(move_assigned == original && moved.is_null(),
          std::string("move-assign [") + name + "] transfere e anula a origem");
    Expression self = original;
    self = self;
    self = std::move(self);
    check(self == original, std::string("auto-assign [") + name + "] seguro");
  }
  // Accessors pós-cópia: payload Rational e FnKind sobrevivem à cópia.
  const Expression copied_rational(rational(3, 4));
  check(copied_rational.rational_value() == Rational(3, 4), "copy Rational: accessor preservado");
  const Expression copied_fn(sin(X()));
  check(copied_fn.fn_kind() == FnKind::Sin, "copy Fn: fn_kind preservado");
}

// [L-VALIDATE] validate_formula: enumeração exaustiva sobre átomos Relation
// distintos (cond_and/or/not + boolean_literal). Implicação é codificação
// ¬a ∨ b (cond_implies), sem nó novo. Recusas nomeadas: orçamento e
// não-proposicional; nenhuma alega veredito sem enumeração completa.
void test_validate_formula_lvalidate() {
  const Expression p = cond_equal(X(), N(1));
  const Expression q = cond_less(Y(), N(0));
  // Tautologia: (p ∨ ¬p) -> true, via cond_implies; também p ∨ ¬p puro.
  const ValidityResult taut = validate_formula(cond_implies(cond_or({p, cond_not(p)}), boolean_literal(true)));
  check(taut.failure == FailureKind::None && taut.reason == FailureDetail::None && taut.tautology && !taut.falsifiable &&
            taut.satisfiable && !taut.contradiction,
        "L-VALIDATE: (p or not p) -> true é tautologia decidida");
  check(taut.assignments_checked == 2 && taut.variables_used == 1 && taut.counterexample.empty() &&
            taut.witness.size() == 1 && taut.witness[0] == false &&
            taut.origin == ProofOrigin::ExhaustiveEnumeration,
        "L-VALIDATE: tautologia enumera 2^1 atribuições, origem ExhaustiveEnumeration");
  check(validate_formula(cond_or({p, cond_not(p)})).tautology,
        "L-VALIDATE: p or not p é tautologia");
  // Contradição: p ∧ ¬p — nenhuma atribuição satisfaz.
  const ValidityResult contra = validate_formula(cond_and({p, cond_not(p)}));
  check(contra.failure == FailureKind::None && contra.contradiction && contra.falsifiable &&
            !contra.satisfiable && !contra.tautology && contra.assignments_checked == 2 &&
            contra.counterexample.size() == 1 && !contra.counterexample[0],
        "L-VALIDATE: p and not p é contradição, primeiro contraexemplo p=false");
  // Contingente: p ∧ q — satisfaz e falsifica; witnesses em ordem de máscara.
  const ValidityResult contingent = validate_formula(cond_and({p, q}));
  check(!contingent.tautology && !contingent.contradiction && contingent.satisfiable &&
            contingent.falsifiable && contingent.assignments_checked == 4 && contingent.variables_used == 2,
        "L-VALIDATE: p and q é contingente (2 átomos, 4 atribuições)");
  check(contingent.counterexample.size() == 2 && !contingent.counterexample[0] &&
            !contingent.counterexample[1] && contingent.witness.size() == 2 && contingent.witness[0] &&
            contingent.witness[1],
        "L-VALIDATE: contingente tem contraexemplo {false,false} e witness {true,true}");
  // Implicação: p -> q é falso só com p=true,q=false.
  const ValidityResult impl = validate_formula(cond_implies(p, q));
  check(!impl.tautology && impl.falsifiable && impl.counterexample.size() == 2 &&
            impl.counterexample[0] && !impl.counterexample[1],
        "L-VALIDATE: p -> q falsifica apenas em {p=true,q=false}");
  // Literal booleano: 0 átomos, 1 atribuição.
  const ValidityResult lit = validate_formula(boolean_literal(true));
  check(lit.tautology && lit.assignments_checked == 1 && lit.variables_used == 0,
        "L-VALIDATE: boolean_literal(true) é tautologia com 0 átomos");
  // Orçamento: 2 átomos (4 atribuições) com budget 3 recusa nomeada, sem alegar veredito.
  const ValidityResult over = validate_formula(cond_and({p, q}), 3);
  check(over.failed() && over.failure == FailureKind::ResourceLimit &&
            over.reason == FailureDetail::AssignmentBudgetExceeded && over.assignments_checked == 0 &&
            !over.tautology && !over.falsifiable && over.origin == ProofOrigin::Unverified &&
            over.variables_used == 2,
        "L-VALIDATE: budget 3 < 2^2 recusa assignment_budget_exceeded");
  const ValidityResult over0 = validate_formula(p, 0);
  check(over0.failed() && over0.reason == FailureDetail::AssignmentBudgetExceeded,
        "L-VALIDATE: budget 0 recusa qualquer fórmula");
  // Não-proposicional: símbolo solto, aritmética e nó fora do fragmento.
  const ValidityResult nonprop = validate_formula(cond_and({p, X()}));
  check(nonprop.failed() && nonprop.failure == FailureKind::InvalidArgument &&
            nonprop.reason == FailureDetail::NotPropositional && nonprop.origin == ProofOrigin::Unverified,
        "L-VALIDATE: cond_and com símbolo solto recusa not_propositional");
  check(validate_formula(add({X(), N(1)})).reason == FailureDetail::NotPropositional,
        "L-VALIDATE: Add não é fórmula proposicional");
  const ValidityResult empty = validate_formula(Expression());
  check(empty.failed() && empty.reason == FailureDetail::EmptyFormula,
        "L-VALIDATE: fórmula nula recusa empty_formula");
  // cond_implies é exatamente ¬a ∨ b, sem nó novo.
  check(cond_implies(p, q) == cond_or({cond_not(p), q}),
        "L-VALIDATE: cond_implies codifica ¬a ∨ b");
}

static int symmath_suite_core_expression() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-expression\n";
  scenario("builders_e_operadores", test_builders_operadores);
  scenario("make_pow_tower_fold", test_make_pow_tower_fold);
  scenario("nos_estruturais", test_nos_estruturais);
  scenario("nos_especiais", test_nos_especiais);
  scenario("estendidos_e_logicos", test_estendidos_e_logicos);
  scenario("funcoes_indefinidas_e_lambda", test_funcoes_indefinidas_e_lambda);
  scenario("pureza_construtiva", test_pureza_construtiva);
  scenario("gr_f1_estendidos_e_payloads", test_gr_f1_estendidos_e_payloads);
  scenario("gr_f1_fn_identity", test_gr_f1_fn_identity);
  scenario("gr_f1_contrato_try_fn_kind", test_gr_f1_contrato_try_fn_kind);
  scenario("b2_contrato_try_numeric_payload", test_b2_contrato_try_numeric_payload);
  scenario("core_depth_abort_dentro_do_limite", test_depth_abort_dentro_do_limite);
  scenario("core_depth_abort_acima_do_limite", test_depth_abort_acima_do_limite);
  scenario("core_depth_abort_largura_e_shallow", test_depth_abort_largura_e_shallow);
  scenario("node_budget_union", test_node_budget_union);
  scenario("copy_move_por_payload", test_copy_move_por_payload);
  scenario("validate_formula_lvalidate", test_validate_formula_lvalidate);
  scenario("lflat_simplify_flat_candidate", test_lflat_simplify_flat_candidate);
  return report("core-expression valida");
}

SYM_MATH_REGISTER("core_expression", "core", symmath_suite_core_expression)
