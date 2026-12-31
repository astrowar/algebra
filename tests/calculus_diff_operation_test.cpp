// calculus_diff_operation -- [DIFF-OP] diferenciação simbólica como OPERAÇÃO de primeira classe
// (diretriz do dono: 'differentiate deveria ser uma OPERAÇÃO'). Pins da fatia lib:
//
//   * ÁTOMOS Derivative estruturais: d/dx(D(f,x,n)) = D(f,x,n+1) com SOMA DE ORDENS atravessando
//     níveis aninhados (medição RED anterior: differentiate(der(y,1),x)=NULL em TODAS as formas —
//     sonda evidence/diff_operation_probe.cpp; gatilho do dono D(x*D(y,x),x));
//   * CASO-GATILHO DO DONO (Leibniz completo): d/dx(x·D(y,x)) = D(y,x) + x·D(y,x,2) — o caminho
//     de cadeia-declarada do adapter passava fatores suaves ATRAVESSANDO sem derivá-los (errado
//     fora do caso constante); na lib a regra do produto deriva cada fator de verdade
//     (d/dx(x)=1 legítimo; diff(k,x)=0 => constante não contribui parcela própria);
//   * HIPÓTESE FunctionOf (append-only no canal PredicateKind/Assumptions): dependência DECLARADA
//     ('y=function(x)' da ponte sessão→lib cai nesta hipótese via function_of/símbolo+variável);
//   * DEFAULTS byte-a-byte PRESERVADOS sem hypothesis: símbolo livre = constante
//     (d/dx(x·y)=y; goldens!), átomos sem declaração = AUSÊNCIA honesta nomeada por
//     differentiate_with_reason ('derivative_chain_undetermined' — failure_matrix append-only).
#include "harness.hpp"

#include <symmath/calculus/differentiate.hpp>
#include <symmath/core/assumptions.hpp>
#include <symmath/core/format.hpp>

#include <cstring>

using namespace symmath;
using namespace symmath::testing;

namespace {

int suite() {
  const Expression x = symbol("x"), y = symbol("y"), k = symbol("k"), t = symbol("t");
  const Assumptions hyp = assumptions({value_of(function_of(y, x))});
  const Expression dy = derivative_term(y, {1});          // D(y,x) forma só-de-ordens
  const Expression ddy = derivative_term(dy, {1});        // D(D(y,x),x) aninhado (2ª ordem)

  group("diff_op_defaults_byte_identicos");
  // Sem hypothesis NADA muda: convenção constante-current pinada byte-a-byte (goldens!).
  check(format(differentiate(y, x)) == "0", "d/dx(y)=0 SEM hyp (símbolo livre = constante)");
  check(format(differentiate(make_mul({x, y}), x)) == "y", "d/dx(x*y)=y SEM hyp (const-current)");
  check(format(differentiate(make_mul({k, x, y}), x)) == "mul(k,y)",
        "d/dx(k*x*y)=k*y SEM hyp");
  check(differentiate(dy, x).is_null(), "átomo só-de-ordens SEM hyp permanece ausente");
  // Face *_checked (aditiva): mesma derivada em Result; fora das regras vira Error, não nulo.
  const auto checked = differentiate_checked(make_pow(x, number(2)), x, RewriteTable{});
  check(ok(checked) && format(value_of(checked)) == "mul(2,x)",
        "differentiate_checked(x², x, {}) == 2*x em Result");
  const auto checked_bad = differentiate_checked(dy, x, RewriteTable{});
  check(!ok(checked_bad) && error_of(checked_bad).kind == FailureKind::NotSupported,
        "differentiate_checked: átomo só-de-ordens SEM hyp é Error NotSupported");
  check(differentiate(make_mul({x, dy}), x).is_null(),
        "produto com átomo SEM hyp permanece ausente (não vira palpite)");

  group("diff_op_atomos_com_function_of");
  check(format(differentiate(dy, x, hyp)) == "derivative(y,list(2))",
        "d/dx(D(y,{1})) = D(y,{2}) (soma de ordens; pin de forma 198/199)");
  check(format(differentiate(ddy, x, hyp)) == "derivative(y,list(3))",
        "d/dx(D(D(y,{1}),{1})) = list(3): soma ATRAVESSA níveis aninhados (RED medido: list(2))");
  check(format(differentiate(make_mul({k, dy}), x, hyp)) == "mul(k,derivative(y,list(2)))",
        "k·D(y,1) -> k·D(y,2): constante NÃO contribui parcela própria (diff(k,x)=0)");
  check(format(differentiate(make_mul({rational(2, 3), dy}), x, hyp)) ==
            "mul(2/3,derivative(y,list(2)))",
        "coeficiente fracionário exato atravessa por derivação zero idem");

  group("diff_op_gatilho_dono_leibniz");
  // Caso-gatilho do dono: d/dx(x·D(y,x)) — Leibniz COMPLETO (fatores suaves DERIVADOS de verdade).
  const Expression trigger = differentiate(make_mul({x, dy}), x, hyp);
  check(!trigger.is_null(), "gatilho do dono fecha sob FunctionOf (não mais <absent>)");
  check(format(trigger) == "add(derivative(y,list(1)),mul(x,derivative(y,list(2))))",
        "Leibniz: d/dx(x*y') = y' + x*y'' (parcela do fator suave x derivada: 1*y')");
  // Par simétrico: os MESMO termos Leibniz em ordem de contribuição do produto (diff_sum preserva
  // a ordem dos fator[i] derivado — canonicidade de reorderamento NÃO existe neste caminho,
  // comportamento pré-existente pinado aqui como characterization honesto).
  check(format(differentiate(make_mul({dy, x}), x, hyp)) ==
            "add(mul(derivative(y,list(2)),x),derivative(y,list(1)))",
        "par simétrico D(y,x)*x fecha os MESMOS termos Leibniz (ordem de contribuição preservada)");
  // Triplo aninhamento via operador de ordem (apply_order sobre a cadeia declarada).
  check(format(value_of(differentiate(y, x, 3LL))) == "0",
        "ordem múltipla SEM hyp: y continua constante em todos os passos (default intacto)");

  group("diff_op_par_misto_explicito");
  // Forma PAR {{v,n}} carrega a variável no próprio nó: soma estrutural DISPENSA hypothesis.
  const Expression mixed = rebuild(identity_of(CalculusNodeType::Derivative),
                                   {y, list({list({x, number(2)}), list({t, number(1)})})});
  check(format(differentiate(mixed, x)) == "derivative(y,list(list(x,3),list(t,1)))",
        "par explícito {{x,2},{t,1}} d/dx -> {{x,3},{t,1}} (estrutura no nó, sem hyp)");
  check(format(differentiate(mixed, t)) == "derivative(y,list(list(x,2),list(t,2)))",
        "mesmo nó d/dt bumpa a entrada t (alvo decidido pela estrutura, não por hipótese)");
  // Par wrt OUTRA variável é genuinamente indeterminável => ausência nomeada (nunca palpite).
  check(differentiate(rebuild(identity_of(CalculusNodeType::Derivative), {y, list({list({t, number(1)})})}),
                      x, hyp)
            .is_null(),
        "átomo wrt t diferenciado em x com hyp(y,x): ausente (dependência não se prova)");

  group("diff_op_symbolo_declarado_declaration_first");
  // Declaração-first na lib: símbolo DECLARADO deriva a si próprio como nó formal (espelho do
  // que o gate ui publicava pelo registry; agora a regra mora NA LIB). SEM hyp: constante.
  check(format(differentiate(y, x, hyp)) == "derivative(y,list(1))",
        "d/dx(y) sob FunctionOf(y,x) = nó formal y' (declaração-first)");
  check(format(differentiate(make_add({y, x}), x, hyp)) == "add(derivative(y,list(1)),1)",
        "LINEARIDADE: d/dx(y+x) = y' + 1 (Add distribui; y declarado não colapsa a 0)");
  check(format(differentiate(make_mul({x, y}), x, hyp)) == "add(y,mul(x,derivative(y,list(1))))",
        "d/dx(x*y) sob hyp = y + x*y' (produto deriva AMBOS os lados conhecidos)");

  group("diff_op_ausencia_nomeada");
  // Canal aditivo differentiate_with_reason: todo gap de Derivative vem com literal normativo.
  FailureDetail reason = FailureDetail::None;
  differentiate_with_reason(dy, x, Assumptions{}, &reason);
  check(reason == FailureDetail::DerivativeChainUndetermined,
        "só-de-ordens SEM FunctionOf -> 'derivative_chain_undetermined' (failure_matrix)");
  differentiate_with_reason(make_mul({x, dy}), x, Assumptions{}, &reason);
  check(reason == FailureDetail::DerivativeChainUndetermined,
        "produto com átomo indeterminável nomeia a causa (não silêncio do Mul)");
  differentiate_with_reason(dy, x, hyp, &reason);
  const Expression closed = differentiate_with_reason(dy, x, hyp, &reason);
  check(!closed.is_null() && format(closed) == "derivative(y,list(2))" && reason == FailureDetail::None,
        "cadeia declarada FECHA sem motivo dedicado (reason==nullptr em sucesso)");
  differentiate_with_reason(rebuild(identity_of(CalculusNodeType::Derivative), {y, number(1)}), x, hyp, &reason);
  check(reason == FailureDetail::DerivativeChainUndetermined,
        "átomo malformado (ordem fora de List) é recusa nomeada, nunca ilegível-calada");
  differentiate_with_reason(make_add({x, y}), x, Assumptions{}, &reason);
  check(reason == FailureDetail::None, "ausência GENÉRICA (fora das regras, sem Derivative) não fabrica literal");

  group("diff_op_hypothesis_append_only");
  // Contrato append-only do enum: valores publicados seguem estáveis bit-a-bit.
  check(std::strcmp(predicate_kind_name(PredicateKind::FunctionOf), "function_of") == 0,
        "literal canonico 'function_of' publicado");
  check(static_cast<int>(PredicateKind::Real) == 0 &&
            static_cast<int>(PredicateKind::Decreasing) == 12 &&
            static_cast<int>(PredicateKind::FunctionOf) == 13,
        "valores 0..12 intocados; FunctionOf appended em 13 (DEC-35 append-only)");
  // function_of é face Result: sujeito/variável nulos recusam com detalhe nomeado
  // (sujeito nulo vs. variável obrigatória) — nunca o check(true) de EXPECT_REJECT.
  const auto null_subject = function_of(Expression(), x);
  check(!ok(null_subject) && error_of(null_subject).kind == FailureKind::InvalidArgument &&
            error_of(null_subject).detail == FailureDetail::FunctionOfSujeitoNulo,
        "function_of com sujeito nulo é Error InvalidArgument + function_of_null_subject");
  const auto null_variable = function_of(y, Expression());
  check(!ok(null_variable) && error_of(null_variable).kind == FailureKind::InvalidArgument &&
            error_of(null_variable).detail ==
                FailureDetail::FunctionOfVariavelObrigatoriaDependenciaSemAlvoEhClaimVazio,
        "function_of sem variável é Error InvalidArgument + function_of_variable_required");
  check(ok(function_of(y, x)), "function_of(y, x) com ambos não-nulos fecha em Result ok");

  group("diff_op_recusas_tipadas");
  // §6/E-02: faces Result carregam FailureDetail (enum) — sem tabela de nomes
  // nem free-text duplicado; a conversao para texto e da UI.
  const Result<Expression> neg = differentiate(pow(x, number(2)), x, -1LL);
  check(!ok(neg) && error_of(neg).kind == FailureKind::InvalidArgument &&
            error_of(neg).detail == FailureDetail::DifferentiateNegativeOrder,
        "ordem negativa => InvalidArgument + negative_order (tipado)");
  const Result<Expression> chain = differentiate(dy, x, 1LL);
  check(!ok(chain) && error_of(chain).kind == FailureKind::NotSupported &&
            error_of(chain).detail == FailureDetail::DifferentiateChainUndetermined,
        "átomo só-de-ordens sem FunctionOf => ChainUndetermined (tipado)");
  const Result<Expression> sign = differentiate(make_fn(FnKind::Abs, {x}), x, 1LL);
  check(!ok(sign) && error_of(sign).kind == FailureKind::NotSupported &&
            error_of(sign).detail == FailureDetail::DifferentiateSignHypothesisUndeclared,
        "|x| sem hipótese de sinal => SignHypothesisUndeclared (tipado)");
  const Result<Expression> frac =
      differentiate(pow(x, number(2)), {diff_var(x, rational(1, 2))});
  check(!ok(frac) && error_of(frac).kind == FailureKind::NotSupported &&
            error_of(frac).detail == FailureDetail::DifferentiateFractionalOrder,
        "DiffVar com ordem fracionária => FractionalOrder (tipado)");
  group("diff_op_ordem_fracionaria_vazia");
  // Ordem fracionaria nao trunca para o numerador: {3/2} => {}.
  const Expression frac_node =
      rebuild(identity_of(CalculusNodeType::Derivative), {y, list({rational(3, 2)})});
  check(derivative_orders(frac_node).empty(),
        "derivative_orders(Derivative[y, {3/2}]) == {} (sem truncar para {3})");
  check(derivative_orders(derivative_term(y, {2})) == std::vector<long long>{2},
        "controle: derivative_orders(Derivative[y, {2}]) == {2}");

  const Result<Expression> ok_result = differentiate(pow(x, number(2)), x, 1LL);
  check(ok(ok_result) && format(value_of(ok_result)) == "mul(2,x)",
        "caminho feliz inalterado: d/dx(x^2) = 2x");

  return failures();
}

}  // namespace

SYM_MATH_REGISTER("calculus_diff_operation", "calculus", suite)