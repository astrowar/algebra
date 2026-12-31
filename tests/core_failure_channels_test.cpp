// core_failure_channels — família "core". Pins das irmãs `*_report` nascidas em [B4]
// (expand/expand_all, polynomial_gcd e trig_factor) sobre o canal único da norma A1.
//
// POR QUE AQUI E POR QUE ESSAS TRÊS FAMÍLIAS:
//   * O tema "canais de recusa nomeada" não tem dono entre os alvos ctest ATIVOS (`symmath_math_algebra`
//     segue podado por [REWRITE-CORE], ver CMakeLists.txt), enquanto a NORMA do canal mora em
//     core/failure.hpp + core/failure_matrix.hpp. Família "core" é o dono correto até os alvos math_*
//     das famílias vizinhas voltarem (mesmo critério declarado em core_failure_matrix_test.cpp).
//   * Cobertura: cada face nova é pinada em DOIS eixos — (i) RECUSA NOMEADA (M3/A5: afirmação do canal
//     completo `failed()` + `FailureKind` + literal, nunca só o valor) e (ii) PARIDADE com a face pura
//     correspondente, que é aditivo puro: nenhuma assinatura existente mudou e o valor publicado é
//     idêntico (forma canônica via check_dump, D4/M4).
//   * Expectativas matemáticas derivadas À MÃO (M1): gcd((x+1)²−1... ) etc. — ver comentário em cada
//     grupo; nenhum valor foi lido de volta da saída sob teste.
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"
#include "algebra/expand_detail.hpp"
#include "symmath/algebra/polynomial.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/engine/status.hpp"

#include "symmath/core/failure_matrix.hpp"
#include "symmath/engine/patterns.hpp"  // [DEC-FUT-03] face seletora por PADRAO ESTRUTURAL

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression S() { return make_fn(FnKind::Sin, {X()}); }

// Motivo observado (FailureDetail) precisa estar na tabula normativa ([B1]): um motivo fora da norma é drift.
void check_normed(const char* face, FailureDetail reason, FailureKind expected) {
  check(reason != FailureDetail::None, std::string(face) + ": recusa carrega motivo nomeado");
  const FailureMatrixEntry* entry = failure_matrix_lookup(reason);
  check(entry != nullptr, std::string(face) + ": motivo normatizado em core/failure_matrix.hpp");
  if (entry == nullptr) return;
  check(entry->kind == expected, std::string(face) + ": FailureKind coincide com a norma");
}

// --- expansao: unica recusa real da familia e paridade integral no demais --------------------
void test_expand_report_paridade_e_recusa() {
  // M1: (x+1)(x-1) = x^2 - 1 por identidade notável; a forma canônica esperada é `add(pow(x,2),-1)` (grau decrescente).
  const Expression product = mul({add({X(), N(1)}), add({X(), N(-1)})});
  const FrontierReport report = expand_report(product);
  check(!report.failed() && report.reason == FailureDetail::None,
        "[B4] expansao de produto polinomial é sucesso legitimo (classe-L nao se aplica: houve trabalho)");
  check(report.expression == expand(product), "[B4] paridade: .expression == expand(expr) exatamente");
  check_dump(report.expression, "add(pow(x,2),-1)", "[B4] forma expandida conferida à mão (M1/D4)");
  check(expand_report(product).expression == expand_report(product, Assumptions{}).expression,
        "[B4] as duas sobrecargas devolvem a mesma forma sem hipóteses");

  const FrontierReport all = expand_all_report(mul({pow(add({X(), N(1)}), N(2)), Y()}));
  check(!all.failed() && all.expression == expand_all(mul({pow(add({X(), N(1)}), N(2)), Y()})),
        "[B4] expand_all_report espelha expand_all (paridade por construção)");
  // (x+1)^2·y = x^2·y + 2xy + y — distribuição conferida à mão.
  check_dump(all.expression, "add(mul(pow(x,2),y),mul(2,x,y),y)",
             "[B4] forma recursiva esperada (M1)");

  const FrontierReport refused = expand_report(Expression());
  check(refused.failed() && refused.failure == FailureKind::InvalidArgument,
        "[B4] entrada nula é RECUSA estruturada, não ausência silenciosa (M3)");
  check(refused.expression.is_null(), "[B4] sob recusa .expression ecoa a entrada recebida (nula)");
  check_normed("expand_report(nulo)", refused.reason, FailureKind::InvalidArgument);

  const FrontierReport refused_all = expand_all_report(Expression());
  check(refused_all.failed() && refused_all.failure == FailureKind::InvalidArgument,
        "[B4] expand_all_report tem o mesmo gate de entrada nula");
  check_normed("expand_all_report(nulo)", refused_all.reason, FailureKind::InvalidArgument);
}

// --- mdc polinomial: ausencia muda hoje passa a nomear o sitio -------------------------------
void test_polynomial_gcd_report_recusas() {
  // Sem átomo comum determinístico: a face pura devolve AUSÊNCIA MUDA; o report nomeia.
  const FrontierReport no_shared = polynomial_gcd_report(X(), Y());
  check(polynomial_gcd(X(), Y()).is_null(), "[B4] face antiga segue mudamente ausente (aditivo puro)");
  check(no_shared.failed() && no_shared.failure == FailureKind::InvalidArgument,
        "[B4] gcd(x,y): recusa InvalidArgument (domínio esperado não alcança os dois lados)");
  check(no_shared.expression == X(), "[B4] sob recusa .expression ecoa `a` (entrada recebida)");
  check_normed("polynomial_gcd_report(x,y)", no_shared.reason, FailureKind::InvalidArgument);

  // Lado fora do domínio polinomial (entrada nula não canonicaliza).
  const FrontierReport domain = polynomial_gcd_report(Expression(), X());
  check(domain.failed() && domain.failure == FailureKind::InvalidArgument,
        "[B4] gcd(nulo,x): recusa de domínio, não palpite");
  check_normed("polynomial_gcd_report(nulo,x)", domain.reason, FailureKind::InvalidArgument);

  // Dominio parametrico Q(y)[x] com gcd constante: a casa DECIDIU nao publicar unidade -> NotSupported.
  const FrontierReport unit = polynomial_gcd_report(X(), add({X(), Y()}));
  check(polynomial_gcd(X(), add({X(), Y()})).is_null(),
        "[B4] face antiga mantem ausencia no caso de gcd constante (paramétrico)");
  check(unit.failed() && unit.failure == FailureKind::NotSupported,
        "[B4] gcd(x, x+y) em Q(y)[x]: ausencia de PUBLICACAO de unidade e NOT SUPPORTED, nao invalidade");
  check_normed("polynomial_gcd_report(x,x+y)", unit.reason, FailureKind::NotSupported);

  // Sucesso: gcd(x^2-1, x-1) = x-1 por Euclides à mão ((x^2-1) = (x-1)(x+1), resto 0 em x-1).
  const FrontierReport success = polynomial_gcd_report((pow(X(), N(2)) - N(1)), (X() - N(1)));
  check(!success.failed() && success.reason == FailureDetail::None, "[B4] gcd nao-trivial é sucesso (sem motivo)");
  check(success.expression == polynomial_gcd((pow(X(), N(2)) - N(1)), (X() - N(1))),
        "[B4] paridade: .expression == polynomial_gcd(a,b) exatamente");
  check_dump(success.expression, "add(x,-1)", "[B4] gcd(x^2-1,x-1) = x-1 (M1)");
}

// --- trig: recusa nomeada onde ha; identidade classe-L permanece sucesso --------------------
void test_trig_factor_report_recusas() {
  // Sem superfície trigonométrica: fora do domínio DECLARADO da operação (não é "nada a fazer").
  const FrontierReport outside = trig_factor_report(N(3));
  check(outside.failed() && outside.failure == FailureKind::InvalidArgument,
        "[B4] trig_factor(3): recusa InvalidArgument (família trig ausente)");
  check(outside.expression == N(3), "[B4] sob recusa .expression ecoa a entrada recebida");
  check(trig_factor(N(3)) == N(3), "[B4] face antiga mantém identidade fiel (D3) — comportamento intacto");
  check_normed("trig_factor_report(3)", outside.reason, FailureKind::InvalidArgument);

  // Classe-L legítima: sen(x) já está em forma fatorada; nada a montar => SUCESSO com identidade.
  const FrontierReport identity = trig_factor_report(S());
  check(!identity.failed() && identity.reason == FailureDetail::None,
        "[B4] trig_factor(sin(x)): identidade legítima NÃO é erro (norma A1: classe-L fica em None)");
  check(identity.expression == S() && identity.expression == trig_factor(S()),
        "[B4] paridade: mesma forma que a face pura");

  // Sucesso com fatoração real: sin²x + sin x = sin x · (1 + sin x) (fator comum à mão).
  const Expression source = add({mul({S(), S()}), S()});
  const FrontierReport factored = trig_factor_report(source);
  check(!factored.failed(), "[B4] combinação fatorável é sucesso");
  check(factored.expression == trig_factor(source), "[B4] paridade: .expression == trig_factor(expr)");
  check_dump(factored.expression, "mul(sin(x),add(sin(x),1))", "[B4] fatoração conferida à mão (M1)");
}

// --- [DEC-FUT-03] selecao por PADRAO ESTRUTURAL: recusa nomeada + classe-L -----------------
// Decisao registrada no header de engine/composition.hpp: `Pattern` e tipo-VALOR sem estado nulo
// (o default eh `_`, que casa qualquer no), logo NAO existe motivo "pattern nulo" na norma —
// a unica recusa desta familia continua sendo a ENTRADA NULA, reusando o literal canonico
// ja normatizado "select_null_expression" (DEC-35: sem alias redundante; ver docs/MIGRATION.md).
void test_pattern_select_recusa_e_classe_l() {
  std::vector<Expression> matches;
  FrontierReport report;

  // Recusa: entrada nula no canal try_* (M3/A5: canal completo, nunca so o valor).
  const bool ok = try_select_subexpressions(Expression(), of_type(identity_of(FunctionalNodeType::Fn)), matches, report);
  check(!ok, "[DEC-FUT-03] try(expr nulo, padrao) marca recusa");
  check(report.failed() && report.failure == FailureKind::InvalidArgument,
        "[DEC-FUT-03] recusa e InvalidArgument estruturada (nao ausencia silenciosa)");
  check(report.reason != FailureDetail::None && report.reason == FailureDetail::SelectNullExpression,
        "[DEC-FUT-03] face de padrao REUSOTA o motivo canonico 'select_null_expression' (sem literal novo)");
  // REVIEW(unhandled)[likely]: matches is fresh here; whether a refusal clears a caller-supplied
  // non-empty matches vector is unchecked. Expected a pre-filled-matches refusal probe.
  check(matches.empty(), "[DEC-FUT-03] sob recusa, matches fica limpo");
  check_normed("try_select_subexpressions(nulo,padrao)", report.reason, FailureKind::InvalidArgument);

  // Face pura: entrada nula devolve vetor vazio (mesmo contrato mudo da irma de predicado —
  // collect_matching retorna cedo em no nulo; nenhuma face pura desta familia lana/trapa).
  check(select_subexpressions(Expression(), of_type(identity_of(FunctionalNodeType::Fn))).empty(),
        "[DEC-FUT-03] face pura com entrada nula devolve vazio (paridade com a irma de predicado)");

  // Classe-L legitima: arvore sem nenhum no Fn — procurei e nada achei != erro (norma A1).
  const Expression polynomial = add({pow(X(), N(2)), X()});
  const std::vector<Expression> empty = select_subexpressions(polynomial, of_type(identity_of(FunctionalNodeType::Fn)));
  check(empty.empty(), "[DEC-FUT-03] x^2+x sem nos Fn: correspondencias ZERO e vetor vazio");
  FrontierReport legitimo;
  const bool succeeded = try_select_subexpressions(polynomial, of_type(identity_of(FunctionalNodeType::Fn)), matches, legitimo);
  check(succeeded && !legitimo.failed(),
        "[DEC-FUT-03] vazio legitimo e SUCESSO tipado (report.failure None, reason nullptr)");
  check(legitimo.failure == FailureKind::None && legitimo.reason == FailureDetail::None,
        "[DEC-FUT-03] classe-L nao inventa motivo (norma A1/MIGRATION.md)");
}

// --- [DEC-FUT-03] ordem pre-order canonica + paridade com o matcher --------------------------
void test_pattern_select_preorder_e_paridade() {
  // Arvore M1 a mao: add(mul(x,y), pow(x,2)) — pos-ordem dos filhos eh a ORDEM DOS ARGS.
  const Expression tree = add({mul({X(), Y()}), pow(X(), N(2))});
  const Pattern either = alternative({of_type(identity_of(AlgebraicNodeType::Pow)), of_type(identity_of(AlgebraicNodeType::Mul))});
  const std::vector<Expression> got = select_subexpressions(tree, either);
  check(got.size() == 2, "[DEC-FUT-03] exatamente os dois nos Mul/Pow sao selecionados");
  check(got.size() == 2 && got[0] == mul({X(), Y()}),
        "[DEC-FUT-03] ordem canonica PRE-ORDER: filho esquerdo (mul) antes do direito (pow)");
  check(got.size() == 2 && got[1] == pow(X(), N(2)), "[DEC-FUT-03] segundo elemento e o no Pow");

  // Raiz INCLUIDA quando casa (diferenca deliberada vs level spec padrao do WL): `_` case tudo.
  const std::vector<Expression> everything = select_subexpressions(X(), any());
  check(everything.size() == 1 && everything[0] == X(),
        "[DEC-FUT-03] padrao `_` sobre folha devolve a raiz mesma (traversal inclui o no corrente)");

  // Paridade engine<->seletor: todo devolvido casa via match(); nodes fora casam false.
  const Pattern fn_of_any = satisfying(
      NamedPredicate{Identifier{"eh_no_fn"},
                     [](const Expression& candidate) { return candidate.type() == identity_of(FunctionalNodeType::Fn); }});
  const Expression powered_sin = pow(S(), N(2));  // sin(x)^2
  const std::vector<Expression> hits = select_subexpressions(powered_sin, fn_of_any);
  check(hits.size() == 1, "[DEC-FUT-03] em sin(x)^2 ha UM no Fn (o argumento), nao mais");
  check(hits.size() == 1 && hits[0] == S(), "[DEC-FUT-03] o no selecionado e sin(x)");
  check(match(S(), fn_of_any) && !match(powered_sin, fn_of_any),
        "[DEC-FUT-03] paridade: sel[] coincide exatamente com {no : match(no, padrao)}");
}

// --- [DEC-FUT-03] pegadinha WL registrada: Sin[x]^2 tem cabeca Power -------------------------
// Medido em docs/consulta_wolfram_decisoes.md DEC-FUT-03: `Cases[e, Sin[_]]` devolve {} porque
// `Sin[z]^2` tem cabeca Power. Em SymMath o espelho EXATO: sin(x)^2 eh `make_pow(sin(x), 2)` —
// o no RAIZ tem type()==Pow, logo um padrao estrutural de funcao nao o captura NA RAIZ; a
// subexpressao sin(x) Filha (nivel 1) continua alcancada pelo traversal pre-order. Pins abaixo
// fixam o comportamento REAL medido desta representacao interna (nao a expectativa WL textual).
void test_pattern_select_pegadinha_power_head() {
  const Expression powered_sin = pow(S(), N(2));  // sin(x)^2 == pow(sin(x), 2)
  check(powered_sin.type() == identity_of(AlgebraicNodeType::Pow),
        "[DEC-FUT-03][medido] Sin[x]^2 em SymMath eh no Pow — a cabeca Eh Power (essencia da pegadinha WL)");
  check(powered_sin.fn_kind() == FnKind::None,
        "[DEC-FUT-03][medido] a raiz pow(x,2) NAO e no Fn: fn_kind() == None");
  check(!match(powered_sin, of_type(identity_of(FunctionalNodeType::Fn))),
        "[DEC-FUT-03] NEGACAO coerente: padrao _Fn nega a raiz (WL: Cases[Sin[z]^2, Sin[_]] nao pega a raiz)");

  // Afirmacao: o mesmo padrao ACHA o no interno sin(x) (Filha da cabeca Power).
  const std::vector<Expression> found = select_subexpressions(powered_sin, of_type(identity_of(FunctionalNodeType::Fn)));
  check(found.size() == 1 && found[0] == S(),
        "[DEC-FUT-03] AFIRMACAO: traversal alcanca sin(x) dentro do Pow — resultado {sin(x)}");
  check_dump(found.empty() ? Expression() : found[0], "sin(x)",
             "[DEC-FUT-03] forma canônica do no selecionado conferida à mão (M1/D4)");

  // Padrao ESPECIFICAMENTE sen (predicado identificado sobre fn_kind): mesmo resultado aqui,
  // provando que a especificidade vem do PREDICADO do padrao, nao da seletora.
  const Pattern specifically_sin = conditional(
      of_type(identity_of(FunctionalNodeType::Fn)),
      NamedPredicate{Identifier{"eh_sen"},
                     [](const Expression& candidate) {
                       return candidate.try_fn_kind() == FnKind::Sin;
                     }});
  const std::vector<Expression> sinusoids = select_subexpressions(powered_sin, specifically_sin);
  check(sinusoids.size() == 1 && sinusoids[0] == S(),
        "[DEC-FUT-03] padrao Sen-especifico (via Conditional+predicate_id) seleciona o mesmo no");
  // Coerencia inversa pinada à mão: cos(x)^2 tem fn_kind()==Cos => NEGA do mesmo padrao.
  const Expression powered_cos = pow(make_fn(FnKind::Cos, {X()}), N(2));
  check(!match(powered_cos, specifically_sin) &&
            select_subexpressions(powered_cos, specifically_sin).empty(),
        "[DEC-FUT-03] cos(x)^2 seria NEGADO por este padrao (fn_kind != Sin): coerencia documentada");
}

}  // namespace

static int symmath_suite_core_failure_channels() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-failure-channels\n";
  scenario("expand_report_paridade_e_recusa", test_expand_report_paridade_e_recusa);
  scenario("polynomial_gcd_report_recusas", test_polynomial_gcd_report_recusas);
  scenario("trig_factor_report_recusas", test_trig_factor_report_recusas);
  scenario("pattern_select_recusa_e_classe_l", test_pattern_select_recusa_e_classe_l);
  scenario("pattern_select_preorder_e_paridade", test_pattern_select_preorder_e_paridade);
  scenario("pattern_select_pegadinha_power_head", test_pattern_select_pegadinha_power_head);
  return report("core-failure-channels valida");
}

SYM_MATH_REGISTER("core_failure_channels", "core", symmath_suite_core_failure_channels)