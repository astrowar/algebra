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

#include "symmath/core/failure_matrix.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression S() { return make_fn(FnKind::Sin, {X()}); }

// Literal observado precisa estar na tabula normativa ([B1]): um motivo fora da norma é drift.
void check_normed(const char* face, const char* reason, FailureKind expected) {
  check(reason != nullptr, std::string(face) + ": recusa carrega motivo nomeado");
  const FailureMatrixEntry* entry = failure_matrix_lookup(reason);
  check(entry != nullptr, std::string(face) + ": motivo normatizado em core/failure_matrix.hpp");
  if (entry == nullptr) return;
  check(entry->kind == expected, std::string(face) + ": FailureKind coincide com a norma");
}

// --- expansao: unica recusa real da familia e paridade integral no demais --------------------
void test_expand_report_paridade_e_recusa() {
  // M1: (x+1)(x-1) = x^2 - 1 por identidade notável; a forma canônica esperada é `add(-1,pow(x,2))`.
  const Expression product = mul({add({X(), N(1)}), add({X(), N(-1)})});
  const FrontierReport report = expand_report(product);
  check(!report.failed() && report.reason == nullptr,
        "[B4] expansao de produto polinomial é sucesso legitimo (classe-L nao se aplica: houve trabalho)");
  check(report.expression == expand(product), "[B4] paridade: .expression == expand(expr) exatamente");
  check_dump(report.expression, "add(-1,pow(x,2))", "[B4] forma expandida conferida à mão (M1/D4)");
  check(expand_report(product).expression == expand_report(product, Assumptions{}).expression,
        "[B4] as duas sobrecargas devolvem a mesma forma sem hipóteses");

  const FrontierReport all = expand_all_report(mul({pow(add({X(), N(1)}), N(2)), Y()}));
  check(!all.failed() && all.expression == expand_all(mul({pow(add({X(), N(1)}), N(2)), Y()})),
        "[B4] expand_all_report espelha expand_all (paridade por construção)");
  // (x+1)^2·y = x^2·y + 2xy + y — distribuição conferida à mão.
  check_dump(all.expression, "add(mul(2,x,y),mul(pow(x,2),y),y)",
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
  check(!success.failed() && success.reason == nullptr, "[B4] gcd nao-trivial é sucesso (sem motivo)");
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
  check(!identity.failed() && identity.reason == nullptr,
        "[B4] trig_factor(sin(x)): identidade legítima NÃO é erro (norma A1: classe-L fica em None)");
  check(identity.expression == S() && identity.expression == trig_factor(S()),
        "[B4] paridade: mesma forma que a face pura");

  // Sucesso com fatoração real: sin²x + sin x = sin x · (1 + sin x) (fator comum à mão).
  const Expression source = add({mul({S(), S()}), S()});
  const FrontierReport factored = trig_factor_report(source);
  check(!factored.failed(), "[B4] combinação fatorável é sucesso");
  check(factored.expression == trig_factor(source), "[B4] paridade: .expression == trig_factor(expr)");
  check_dump(factored.expression, "mul(sin(x),add(1,sin(x)))", "[B4] fatoração conferida à mão (M1)");
}

}  // namespace

static int symmath_suite_core_failure_channels() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-failure-channels\n";
  scenario("expand_report_paridade_e_recusa", test_expand_report_paridade_e_recusa);
  scenario("polynomial_gcd_report_recusas", test_polynomial_gcd_report_recusas);
  scenario("trig_factor_report_recusas", test_trig_factor_report_recusas);
  return report("core-failure-channels valida");
}

SYM_MATH_REGISTER("core_failure_channels", "core", symmath_suite_core_failure_channels)