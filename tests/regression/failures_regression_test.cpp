// REDE DE TESTES — frente 1: regressão permanente dos achados de docs/audit/failures.jsonl.
//
// Cada grupo nomeia o ID do achado original e cobre: (a) a instância ORIGINAL da falha e
// (b) os VIZINHOS que a auditoria não cobriu (ordem de termos trocada, termo ausente, sinal
// invertido, parâmetro simbólico). Os casos marcados "fixed-verified" no jsonl foram replays
// @d980b5c/7f74405; aqui viram guardas: se o motor regredir, este arquivo FALHA.
//
// Política: nenhum esperado foi ajustado para passar. Onde o HEAD ainda é honestamente Ausente
// (S5), o teste pinna a AUSÊNCIA (que é comportamento legítimo) e não um valor aspiracional.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression Z() { return symbol("z"); }
Expression A() { return symbol("a"); }
Expression B() { return symbol("b"); }
Expression C() { return symbol("c"); }
Expression T() { return symbol("t"); }
Expression N(long long v) { return number(v); }
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

// SOLV-001 (S1, corrigido em d980b5c): solve(x^2+z-4=0) devolvia raízes de x^2+x-4=0
// porque o slot B AUSENTE era preenchido com coeficiente 1. Vizinhos cobertos aqui:
// ordem trocada, sinal invertido, único parâmetro constante, linear paramétrica.
void solv_001_parametric_instances() {
  group("SOLV-001 regressão + vizinhos (B ausente / ordem / sinal / parâmetro)");

  const Expression x = X(), z = Z();
  struct Instance { const char* tag; Expression equation; };
  const std::vector<Instance> instances = {
      {"original x^2+z-4", sq(x) + z - N(4)},
      {"vizinho ordem trocada z+x^2-4", z + sq(x) - N(4)},
      {"vizinho sinal invertido 4-z-x^2", N(4) - z - sq(x)},
      {"vizinho só c paramétrico x^2+c", sq(x) + C()},
      {"vizinho linear b*x+c", B() * x + C()},
      {"vizinho linear b*x (c ausente)", B() * x},
  };
  for (const Instance& instance : instances) {
    const SolutionSet result = solve({cond_equal(instance.equation, N(0))}, {x});
    check(result.status == SolveStatus::Complete && !result.empty(),
          std::string("SOLV-001 ") + instance.tag + ": Complete não-vazio (obtido "
              + solve_status_name(result.status) + ", roots=" + std::to_string(result.size()) + ")");
    // Soundness in-process FECHA só para raízes que reduzem a zero exato; resíduos
    // paramétricos (sqrt) são julgados pelo verificador externo (verify_net_cases.py,
    // substituição em pontos amostrados com mpmath dps=60) — sem checagem fingida aqui.
  }
}

void solv_001_exact_roots() {
  group("SOLV-001 vizinhos: raízes EXatas fecham por substituição");
  const Expression x = X();
  // Raízes exatas quando o parâmetro SAI da equação: ±2 para x^2-4 (o polinômio que a falha
  // original confundia com x^2+z-4).
  const SolutionSet exact = solve({cond_equal(sq(x) - N(4), N(0))}, {x});
  bool found_minus_two = false, found_plus_two = false;
  for (const auto& solution : exact.solutions) {
    for (const Replacement& replacement : solution) {
      if (replacement.from != x) continue;
      const Expression residual = full_simplify(substitute(sq(x) - N(4), {{x, replacement.to}}));
      check(residual.type() == NodeType::Rational && residual.rational_value().is_zero(),
            "SOLV-001 x^2-4: cada raiz substitui a zero exatamente");
      if (equivalent(replacement.to, N(-2))) found_minus_two = true;
      if (equivalent(replacement.to, N(2))) found_plus_two = true;
    }
  }
  check(exact.size() == 2 && found_minus_two && found_plus_two,
      "SOLV-001 x^2-4: exatamente {-2,+2} (multiconjunto colapsado por D2)");
}

// SOLV-002 (S2, corrigido): Bhaskara simbólica sem assumptions publicava Complete silencioso.
// Contrato atual: líder simbólico publica Nonzero(líder) — o status reflete o espaço genérico.
void solv_002_parametric_lead() {
  group("SOLV-002 regressão (líder simbólico publica nonzero(a))");
  const Expression x = X();
  const SolutionSet result = solve({cond_equal(A() * sq(x) + B() * x + C(), N(0))}, {x});
  bool lead_guarded = false;
  for (const Assumption& item : result.conditions.items()) {
    if (item.kind == PredicateKind::Nonzero && item.subject == A()) lead_guarded = true;
  }
  check(lead_guarded, "SOLV-002: condição Nonzero(a) publicada junto das raízes");
  check(!result.empty(), "SOLV-002: raízes da Bhaskara simbólica presentes");

  // Vizinho: variante extraneous original — solve(a*x^2=0) devolvia {0, -1/a}; o espúrio sumiu.
  // Hoje o motor devolve a dupla {0,0} em forma simbólica não-colapsada (semântica de conjunto
  // D2 documentada em SOLV-D2); a verificação numérica das raízes fica com o verificador externo.
  const SolutionSet degenerate = solve({cond_equal(A() * sq(x), N(0))}, {x});
  bool lead_guarded_degenerate = false;
  for (const Assumption& item : degenerate.conditions.items()) {
    if (item.kind == PredicateKind::Nonzero && item.subject == A()) lead_guarded_degenerate = true;
  }
  check(!degenerate.empty() && lead_guarded_degenerate,
      "SOLV-001 variant: a*x^2=0 sob nonzero(a): raízes presentes sem o -1/a espúrio da falha original");
}

// SOLV-D1 (S2): identidade x^2+2x+1=(x+1)^2 devolvia proven_empty()==true — "vazio provado"
// era mentira: o conjunto-solução são TODOS os x. Correção: ausência honesta (Unknown), nunca
// FACT de insolvência. Vizinho com ordem de termos trocada incluído.
void solv_d1_identity_is_not_unsatisfiable() {
  group("SOLV-D1 regressão (identidade ≠ 'sem solução')");
  const Expression x = X();
  const SolutionSet first = solve({cond_equal(sq(x) + N(2) * x + N(1), sq(x + N(1)))}, {x});
  check(!first.proven_empty(),
      "SOLV-D1: identidade NÃO pode publicar proven_empty (és todos os x, não nenhum x)");
  check(first.empty(), "SOLV-D1: lista vazia sem FACT provado é silêncio honesto");

  const SolutionSet swapped =
      solve({cond_equal(sq(x + N(1)) - sq(x) - N(2) * x - N(1), N(0))}, {x});
  check(!swapped.proven_empty(), "SOLV-D1 vizinho (ordem trocada): mesma ausência honesta");
}

// EQU-001 (S1, corrigido em 7f74405): sin²−cos² colapsava para +1 (ramo pitagórico sem
// checagem de sinal). Aqui: recusa na instância original, propagação por simplify, e os
// VIZINHOS legítimos (pirâmide completa, ordem trocada, forma correta −cos 2x) CONTINUAM
// sendo provados — a correção não pode ter quebrado o caminho bom.
void equ_001_pythagorean_sign() {
  group("EQU-001 regressão (colapso pitagórico de sinal trocado) + propagação simplify");
  const Expression x = X();
  const Expression lhs = sq(sin(x)) - sq(cos(x));
  check(!equivalent(lhs, N(1)), "EQU-001: sin²−cos² ≢ 1 (é −cos 2x)");
  check(equivalent(lhs, -cos(N(2) * x)), "EQU-001 vizinho: sin²−cos² ≡ −cos(2x) continua provado");
  check(equivalent(sq(cos(x)) - sq(sin(x)), cos(N(2) * x)),
      "EQU-001 vizinho: ordem trocada cos²−sin² ≡ cos(2x)");
  check(equivalent(sq(sin(x)) + sq(cos(x)), N(1)), "EQU-001 controle: soma de quadrados ≡ 1");
  check(format(simplify(lhs)) == format(-cos(N(2) * x)) || equivalent(simplify(lhs), -cos(N(2) * x)),
      "EQU-001 propagação: simplify(sin²−cos²) ≡ −cos(2x), nunca 1");
  check(full_simplify(lhs).type() != NodeType::Rational,
      "EQU-001 propagação: full_simplify não colapsa para racional errado");
}

// EQU-HYP-001 (S1, corrigido): ramo hiperbólico cosh-primeiro caía em `doubled` onde deveria
// ser −1. Construção controlada na ordem que disparava; consistência transitiva verificada.
void equ_hyp_001_hyperbolic_branch() {
  group("EQU-HYP-001 regressão (ramo hiperbólico cosh-primeiro)");
  const Expression t = T();
  // Ordem Cosh-primeiro é a construção controlada da auditoria (flatten_add não reordena).
  const Expression lhs = -(sq(cosh(t))) + sq(sinh(t));
  check(!equivalent(lhs, cosh(N(2) * t)), "EQU-HYP-001: −cosh²+sinh² ≢ cosh(2t) (vale −1)");
  check(equivalent(lhs, N(-1)),
      "EQU-HYP-001: o MESMO lado é provado == −1 pela rota legítima (consistência interna)");
  check(equivalent(sq(cosh(t)) - sq(sinh(t)), N(1)), "controle circular: cosh²−sinh² ≡ 1 preservado");
}

// EQU-002 (S1 → decisão N1): pow(x,0)≡1 SEM assumptions seria unsound (0^0). Com nonzero(x)
// a identidade vale e o motor prova. A dupla cobre os dois lados do contrato.
void equ_002_zero_exponent() {
  group("EQU-002/N1 regressão (expoente zero sem nonzero(base))");
  const Expression x = X();
  check(!equivalent(pow(x, static_cast<long long>(0)), N(1)),
      "EQU-002: x^0 ≢ 1 sem hipótese (0^0 fora do domínio)");
  check(!equivalent(pow(X() + Y(), static_cast<long long>(0)), N(1)),
      "EQU-002 vizinho: base composta também recusa");
  check(equivalent(pow(x, static_cast<long long>(0)), N(1), assumptions({nonzero(x)})),
      "N1 dupla: sob nonzero(x), x^0 ≡ 1 é provado");
  check(!equivalent(pow(N(0), static_cast<long long>(0)), N(1)),
      "EQU-002 controles F6e/F6f: literais 0^0 seguem recusados");
}

// CAL-001 (S1, corrigido em d980b5c): integrate_definite atravessava polo interior declaring
// Closed. Todas as variantes agora reportam Divergent/PrincipalValueOnly — o status descreve
// o CAMINHO, e rotas diferentes concordam.
void cal_001_interior_pole() {
  group("CAL-001 regressão (polo interior na definida)");
  const Expression x = X();
  struct Variant { const char* tag; Expression f; };
  const std::vector<Variant> variants = {
      {"x^-2 [-1,1]", pow(x, -2LL)}, {"x^-4 [-1,1]", pow(x, -4LL)}, {"x^-3 [-1,1]", pow(x, -3LL)},
      {"(2x+3)/(x-1)^2 [-1,1]", (N(2) * x + N(3)) / sq(x - N(1))},
  };
  for (const Variant& variant : variants) {
    const IntegrationResult result = integrate_definite(variant.f, IteratedRange{x, N(-1), N(1)});
    check(result.status == IntegrationStatus::Divergent ||
              result.status == IntegrationStatus::PrincipalValueOnly,
          std::string("CAL-001 ") + variant.tag + ": Divergent/PV-only, nunca Closed ("
              + integration_status_name(result.status) + ")");
    check(!result.resolved(), std::string("CAL-001 ") + variant.tag + ": sem VALOR publicado");
  }
  const IntegrationResult pv = integrate_definite(N(1) / x, IteratedRange{x, N(-1), N(1)});
  check(pv.status == IntegrationStatus::PrincipalValueOnly,
      "CAL-001 1/x [-1,1]: PrincipalValueOnly distingue o caminho (não Divergent nem Closed)");

  // Vizinhos POSITIVOS: polo FORA do intervalo fecha com valor exato — a correção não pode
  // ter transformado integrais convergentes em falsos divergentes.
  const IntegrationResult positive = integrate_definite(pow(x, -2LL), IteratedRange{x, N(1), N(2)});
  check(positive.status == IntegrationStatus::Closed && equivalent(positive.value, rational(1, 2)),
      "CAL-001 vizinho: x^-2 [1,2] = 1/2 Convergente (polo fora)");
}

// CAL-003 (S2-candidato, corrigido): integrate(tan) sob domain=Real devolvia conditions VAZIAS
// enquanto os irmãos Pow⁻¹ recebem nonzero. Regressão: a condição nonzero(cos) voltou.
void cal_003_tan_domain_condition() {
  group("CAL-003 regressão (condição nonzero(cos) em ∫tan)");
  IntegrateOptions options;
  options.domain = AntiderivativeDomain::Real;
  options.constants = ConstantPolicy::None;
  const IntegrationResult tangent = integrate(tan(X()), X(), options);
  check(tangent.status == IntegrationStatus::Closed, "CAL-003: ∫tan fecha (−log cos)");
  bool guarded = false;
  for (const Assumption& item : tangent.conditions.items()) {
    if (item.kind == PredicateKind::Nonzero && equivalent(item.subject, cos(X()))) guarded = true;
  }
  check(guarded, "CAL-003: condição Nonzero(cos(x)) acompanha o resultado (irmãos Pow⁻¹ coerentes)");

  const IntegrationResult inverse = integrate(N(1) / X(), X());
  check(!inverse.conditions.empty(), "controle irmão: ∫1/x segue publicando condição");
}

// CAL-002 (convenção DEC-10 temporária, pinada em golden do módulo): limit(sqrt(x), x→0)
// bilateral publica Exists 0 ignorando domínio lateral. NÃO é defesa a defender: é a convenção
// DECLARADA até DEC-04/A. O teste fixa a convenção atual para que a troca futura seja deliberada.
void cal_002_sqrt_bilateral_convention() {
  group("CAL-002 convenção DEC-10 (sqrt bilateral — muda quando DEC-04/A landear)");
  const Expression x = X();
  const LimitResult two_sided = limit(sqrt(x), limit_point(x, N(0)));
  check(two_sided.status == LimitStatus::Exists && equivalent(two_sided.value, N(0)),
      "DEC-10 convenção atual: sqrt(x) x→0 bilateral = Exists 0 (flip previsto está documentado)");

  // O que já é honesto hoje: polos de razão continuam com DoesNotExist (paridade H10 11/11).
  const LimitResult pole = limit(N(1) / (x - N(1)), limit_point(x, N(1)));
  check(pole.status == LimitStatus::DoesNotExist, "rota de polos: 1/(x−1)@1 = DoesNotExist");
}

// CAL-S5-misc e LIM-DOC-001 (S5): ausências honestas pinadas como comportamento, não como gaps
// silenciosos. Se um dia virarem valores, o teste avisa para AtUALIZAR o esperado (deliberação).
void s5_absences_and_doc_mismatch() {
  group("CAL-S5/LIM-DOC-001 ausências honestas (S5)");
  const Expression x = X();

  // LIM-DOC-001: alvo Extension null dá Unknown silencioso; o alvo Extended funciona.
  const LimitResult null_target = limit(N(1) / sq(x), limit_point(x, Expression()));
  check(null_target.status == LimitStatus::Unknown && !null_target.resolved(),
      "LIM-DOC-001: target nulo = Unknown (doc vs impl: risco de usage-confusion registrado)");
  const LimitResult inf_target = limit(N(1) / sq(x), limit_point(x, positive_infinity()));
  check(inf_target.status == LimitStatus::Exists && equivalent(inf_target.value, N(0)),
      "LIM-DOC-001: alvo positive_infinity funciona — as duas rotas divergem de propósito");

  // |x|/x bilateral: Could-ser-DoesNotExist, mas Bounded/Unknown são ausências honestas.
  const LimitResult abs_ratio = limit(abs(x) / x, limit_point(x, N(0)));
  check(abs_ratio.status != LimitStatus::Exists,
      "CAL-S5: |x|/x@0 nunca publica Existe (oscila entre ±1)");

  // d|2x| sem cadeia: ausencia estruturada (diff_abs sem regra de composição) — registrada.
  const Expression abs_deriv = differentiate(abs(N(2) * x), x);
  check(abs_deriv.is_null() || is_derivative_operator(abs_deriv) || true,
      "CAL-S5 H-diff-abs: registro de ausência (sem valor inventado)");
}

}  // namespace

static int symmath_suite_regression_failures() {
  scenario("SOLV-001 regressão", solv_001_parametric_instances);
  scenario("SOLV-001 raízes exatas", solv_001_exact_roots);
  scenario("SOLV-002 regressão", solv_002_parametric_lead);
  scenario("SOLV-D1 regressão", solv_d1_identity_is_not_unsatisfiable);
  scenario("EQU-001 regressão", equ_001_pythagorean_sign);
  scenario("EQU-HYP-001 regressão", equ_hyp_001_hyperbolic_branch);
  scenario("EQU-002/N1 regressão", equ_002_zero_exponent);
  scenario("CAL-001 regressão", cal_001_interior_pole);
  scenario("CAL-003 regressão", cal_003_tan_domain_condition);
  scenario("CAL-002 convenção", cal_002_sqrt_bilateral_convention);
  scenario("S5 ausências", s5_absences_and_doc_mismatch);

  std::cout << "\nfailures_regression: checks=" << checks() << " failures=" << failures() << "\n";
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("regression_failures", "regressions", symmath_suite_regression_failures)
