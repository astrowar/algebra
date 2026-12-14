// Goldens do canal de tracing (build-diagnostico -DSYMMATH_TRACE=ON; ver docs/trace_design.md).
// Verificam PASSOS gravados pelo coletor, nao só resultados finais. Cada modulo de calculo
// acrescenta aqui os seus estagios dourados conforme a missao trace-transversal avança.
#include "harness.hpp"

#include <cmath>

#include "internal/trace.hpp"
#include "numeric/num_detail.hpp"   // rational_to_double: conferência independente do valor
#include "calculus/calc_detail.hpp" // confirms_antiderivative: convenção do repo p/ primitivas

using namespace symmath;
using namespace symmath::testing;

namespace {

bool has_stage(const std::vector<TraceStep>& steps, const std::string& stage) {
  for (const TraceStep& step : steps)
    if (step.stage == stage) return true;
  return false;
}

std::size_t count_stage(const std::vector<TraceStep>& steps, const std::string& stage) {
  std::size_t total = 0;
  for (const TraceStep& step : steps)
    if (step.stage == stage) ++total;
  return total;
}

NumericOptions traced_options() {
  NumericOptions options;
  options.record_trace = true;
  return options;
}

}  // namespace

static void test_infra_dreno() {
  group("trace_infra");
  check(trace_enabled(), "coletador ativo no build de diagnostico");
  trace_clear();
  TRACE_STEP("smoke/ping", Expression(), Expression(), "infraestrutura");
  std::vector<TraceStep> steps = trace_drain();
  check(steps.size() == 1, "TRACE_STEP grava exatamente um passo");
  check(!steps.empty() && steps[0].stage == "smoke/ping", "estagio preservado por valor");
  check(trace_drain().empty(), "drain zera a colecao (por valor, sem estado residual)");
}

// numeric/bisection_step: sequencia de intervalos da bisseção em [1,2] para x²-2 (raiz sqrt(2)).
static void test_numeric_bissecao() {
  group("numeric_bissecao");
  trace_clear();
  const FindRootResult result = find_root_bracketed(pow(X(), 2) - number(2), X(), Rational{1},
                                                    Rational{2}, traced_options());
  const std::vector<TraceStep> steps = trace_drain();
  check(result.status == NumericStatus::Converged, "bisseção converge (resultado, não só trace)");
  check(count_stage(steps, "numeric/bisection_step") >= 4,
        "cada iteração da bisseção gera um passo auditável");
  bool monotone = !steps.empty();
  for (std::size_t i = 1; i < steps.size(); ++i)
    monotone = monotone && format(steps[i].input) != format(steps[i - 1].input);
  check(monotone, "intervalos corrente mudam a cada passo (progresso visível)");
  check(has_stage(steps, "numeric/bisection_step"), "estágio nomeado segue a convenção módulo/regra");
}

// numeric/simpson_accept|subdivide: painéis do Simpson em ∫₀¹x²dx = 1/3.
static void test_numeric_simpson() {
  group("numeric_simpson");
  trace_clear();
  NIntegrateOptions options;
  options.record_trace = true;
  const NIntegrationResult result =
      nintegrate(pow(X(), 2), {IteratedRange{X(), number(0), number(1)}}, options);
  const std::vector<TraceStep> steps = trace_drain();
  check(result.status == NumericStatus::Converged, "Simpson converge para x² em [0,1]");
  check(has_stage(steps, "numeric/simpson_accept") || has_stage(steps, "numeric/simpson_subdivide"),
        "decisão de painel (aceito/subdividido) vira passo");
  const auto sampled = num_detail::rational_to_double(result.value.value);
  check(sampled && std::fabs(*sampled - 1.0 / 3.0) < 1e-9,
        "valor numérico confere com 1/3 (independente do trace)");}

// numeric/exact_evaluation: trajetória exata vs ausência honesta em n_value.
static void test_numeric_n_value() {
  group("numeric_n_value");
  trace_clear();
  const Approximation exact = n_value(rational(7, 2), 16);
  const Approximation absent = n_value(constant("pi"), 16);
  const std::vector<TraceStep> steps = trace_drain();
  check(exact.bound == BoundKind::Rigorous && absent.bound == BoundKind::Unknown,
        "n_value publica só trajetória exata (contrato D10/D29 intacto)");
  check(count_stage(steps, "numeric/exact_evaluation") == 2,
        "uma avaliação = um passo (presente mesmo com record_trace off: toggle governa)");
}

// simplify/candidate + simplify/decision: candidatas geradas e escolha por custo.
static void test_simplify_candidates() {
  group("simplify_candidates");
  trace_clear();
  const Expression poly = add({add({X(), number(1)}), add({number(-1), X()})});
  const Expression result = simplify(poly);
  const std::vector<TraceStep> steps = trace_drain();
  check(result == mul({number(2), X()}),
        "resultado coleta x+1-1+x -> 2x (independente do trace)");
  check(count_stage(steps, "simplify/candidate") >= 1,
        "cada transformacao distinta que produz forma nova vira passo auditavel");
  check(has_stage(steps, "simplify/decision"), "decisao final registrada com custo antes/depois");
}

// simplify/cancel_skipped: S05/D01 — sem hypothesis o cancelamento fica FORA e o passo
// registra o motivo em vez de sumir silenciosamente.
static void test_simplify_cancel_guard() {
  group("simplify_cancel_guard");
  trace_clear();
  const Expression frac = (pow(X(), number(2)) - number(1)) / add({X(), number(1)});
  simplify(frac);
  const std::vector<TraceStep> steps = trace_drain();
  check(has_stage(steps, "simplify/cancel_skipped"),
        "cancelamento bloqueado por dominio vira passo explicito (S05/D01)");
  check(!has_stage(steps, "simplify/cancel"),
        "nenhum candidato de cancelamento sem hypothesis cobre o denominador");
}

// CASO-GATILHO do usuário: ∫ln(x²−9)dx legível PASSO A PASSO — a sequência de estagios deve
// mostrar o caminho completo (cover-up → linha f'/f nos termos de parciais → divisão L9 →
// IBP-alone na semente log → oráculo confirmando), e a primitiva confere por derivação.
static void test_integrate_ln_trigger() {
  group("integrate_ln_trigger");
  trace_clear();
  const Expression poly = pow(X(), number(2)) + number(-9);
  const Expression integrand = make_fn(FnKind::Log, {poly});
  // ConstantPolicy::None: o oráculo confirma ANTES da constante ser incrustada; sem C a
  // conferência por derivação é estruturalmente direta.
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const IntegrationResult result = integrate(integrand, X(), options);
  const std::vector<TraceStep> steps = trace_drain();
  check(result.status == IntegrationStatus::Closed,
        "∫ln(x²−9) fecha em forma Closed (resultado, não só trace)");
  for (const char* stage : {"integrate/L8_cover_up", "integrate/row_log_ratio",
                            "integrate/L8_partial_term", "integrate/L9_division",
                            "integrate/ibp_alone", "integrate/oracle_confirm"})
    check(has_stage(steps, stage), std::string("estágio esperado no trajeto: ") + stage);
  check(!steps.empty() && steps.back().stage == "integrate/oracle_confirm",
        "oráculo confirma POR ÚLTIMO (proposta estrutural nunca publica sem prova)");
  // Conferência por derivação na convenção do repo (mesma dos goldens G&R em
  // calculus_integral_series_test.cpp): differentia + expand + camada canônica compartilhada,
  // pois equivalent() público não prova cancelamento fracionário (D01/D04).
  check(calc_detail::confirms_antiderivative(integrand, result.value, X()),
        "primitiva verificada por derivação: d/dx coincide com ln(x²−9)");
}

// differentiate/<regra>: regra aplicada por nó + cadeia; conferência numérica contra
// trig do host em ponto racional (tolerância 1e-7 — regra da missão para derivadas).
static void test_differentiate_rules() {
  group("differentiate_rules");
  trace_clear();
  const Expression x = X();
  const Expression d = differentiate(mul({x, make_fn(FnKind::Sin, {x})}), x);
  const std::vector<TraceStep> steps = trace_drain();
  check(has_stage(steps, "differentiate/product"), "regra do produto registrada por valor");
  check(has_stage(steps, "differentiate/sin"), "regra direta de sin registrada (nome via fn_kind_name)");
  check(has_stage(steps, "differentiate/chain"), "recursão no filho (cadeia) registrada");
  const auto value = num_detail::sample_double(d, x, Rational{2});
  check(value && std::fabs(*value - (std::sin(2.0) + 2.0 * std::cos(2.0))) < tol_numeric,
        "d/dx[x·sen x] em x=2 coincide com sen 2 + 2·cos 2 (independente do trace)");
  trace_clear();
  differentiate(make_fn(FnKind::Log, {add({pow(x, number(2)), number(1)})}), x);
  const std::vector<TraceStep> nested = trace_drain();
  check(has_stage(nested, "differentiate/log") && has_stage(nested, "differentiate/power"),
        "log e potência registram as regras aninhadas (x²+1 dentro de log)");
}

// solve/<estagio>: deflação Ruffini + fórmula quadrática em (x−1)(x−2)(x−3); RootOf fallback
// enumera root_of sob ClosedFormPolicy::RootObjects; Abel-Ruffini registra a ausência honesta.
static void test_solve_stages() {
  group("solve_stages");
  trace_clear();
  const Expression x = X();
  const Expression cubic =
      pow(x, number(3)) - mul({number(6), pow(x, number(2))}) + mul({number(11), x}) - number(6);
  const SolutionSet solved = solve({cond_equal(cubic, number(0))}, {x});
  const std::vector<TraceStep> steps = trace_drain();
  check(solved.solutions.size() == 3, "cúbico (x−1)(x−2)(x−3) fecha com 3 soluções");
  check(count_stage(steps, "solve/ruffini_deflation") >= 1,
        "cada raiz racional removida por deflação gera um passo auditável");
  check(has_stage(steps, "solve/quadratic_formula"),
        "o resíduo grau≤2 (após deflação) fecha pela fórmula com passo próprio");
  trace_clear();
  SolveOptions radical_options;
  radical_options.closed_form = ClosedFormPolicy::Radicals;
  // x^5+x+1 é irredutível sobre Q (±1 não são raízes): sem deflação possível, o resíduo
  // grau 5 sob Radicals cai em Abel-Ruffini.
  solve({cond_equal(pow(x, number(5)) + x + number(1), number(0))}, {x}, Assumptions{},
        radical_options);
  const std::vector<TraceStep> quintic = trace_drain();
  check(has_stage(quintic, "solve/not_supported"),
        "grau>=5 sem raizes racionais sob Radicals registra Abel-Ruffini como ausencia honesta");
  check(!has_stage(quintic, "solve/ruffini_deflation"),
        "sem raiz racional sondada: nenhum passo de deflação invented");
}

// linalg/pivot|no_pivot|rank_proof|gauss_verdict|bareiss_determinant: eliminação auditável
// (proof-of-rank por valor) com conferência independente das respostas.
static void test_linalg_stages() {
  group("linalg_stages");
  trace_clear();
  const Matrix system = Matrix::from_rows({{number(1), number(1)}, {number(1), number(-1)}});
  const Vector rhs{number(2), number(0)};
  const LinearSolution solution = linear_solve(system, rhs);
  const std::vector<TraceStep> steps = trace_drain();
  check(solution.consistency == Consistency::Consistent && solution.rank == 2,
        "sistema 2x2 fecha consistente com posto 2 (independente do trace)");
  check(solution.particular.size() == 2 && expr_equal(solution.particular[0], number(1)) &&
            expr_equal(solution.particular[1], number(1)),
        "solução particular confere com (1,1)");
  check(has_stage(steps, "linalg/pivot") && has_stage(steps, "linalg/rank_proof"),
        "cada pivo e o posto final viram passos auditáveis");
  check(has_stage(steps, "linalg/gauss_verdict"), "veredito de consistência/posto registrado");
  trace_clear();
  const DetResult det = determinant(Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}}));
  const std::vector<TraceStep> det_steps = trace_drain();
  check(expr_equal(det.value, number(-2)), "det[[1,2],[3,4]] = −2 (independente do trace)");
  check(has_stage(det_steps, "linalg/bareiss_determinant"),
        "determinante Bareiss registra entrada e valor por valor");
}

// limit/<caminho>: decisão de status auditável por valor — cancelamento racional em 0/0,
// paridade de polo (DoesNotExist) e ausência honesta (Unknown) com o motivo registrado.
static void test_limit_status_decisions() {
  group("limit_status");
  trace_clear();
  const Expression quotient = (pow(X(), number(2)) - number(1)) / (X() - number(1));
  const LimitResult cancelled = limit(quotient, limit_point(X(), N(1)));
  const std::vector<TraceStep> steps = trace_drain();
  check(cancelled.status == LimitStatus::Exists &&
            expr_equal(cancelled.value, number(2)),
        "(x²−1)/(x−1) → 2 em x→1 via cancelamento real (independente do trace)");
  check(has_stage(steps, "limit/rational_cancellation"),
        "cancelamento de 0/0 vira passo com a forma original e o valor");
  trace_clear();
  // Polo de multiplicidade IMPAR em x=1: laterais discordam => DoesNotExist (auditoria da regra).
  const LimitResult pole =
      limit(pow(add({X(), number(-1)}), number(-1)), limit_point(X(), N(1)));
  const std::vector<TraceStep> pole_steps = trace_drain();
  check(pole.status == LimitStatus::DoesNotExist,
        "1/(x−1) em x→1 não existe (laterais divergentes)");
  check(has_stage(pole_steps, "limit/pole_parity"),
        "paridade do polo registrada como motivo do DoesNotExist");
  trace_clear();
  const LimitResult unknown = limit(make_fn(FnKind::Gamma, {X()}), limit_point(X(), N(2)));
  const std::vector<TraceStep> unknown_steps = trace_drain();
  check(unknown.status == LimitStatus::Unknown,
        "gamma fora das regras: Unknown honesto (nunca palpite)");
  check(has_stage(unknown_steps, "limit/status_decision"),
        "a ausencia Unknown registra o MOTIVO por valor");
}

// series/terms + series/residual_order: termos gerados por cada caminho (polinômio rápido vs
// derivação pública) e semântica do resíduo O(x)^ordem, auditáveis por valor.
static void test_series_terms() {
  group("series_terms");
  trace_clear();
  const SeriesData poly = taylor(add({pow(X(), number(2)), X()}), X(), 5);
  const std::vector<TraceStep> steps = trace_drain();
  check(!poly.expression.is_null(), "série de polinômio fecha com expressão");
  check(has_stage(steps, "series/terms") && has_stage(steps, "series/residual_order"),
        "caminho rápido de polinômios registra termos + semântica do residual");
  trace_clear();
  // exp não reduz a racionais exatos em pontos arbitrários fora do catálogo? Em 0 todas as
  // derivadas valem 1 (exato): termo a termo via derivação pública — o caminho genérico dispara.
  const SeriesData generic = series(make_fn(FnKind::Exp, {X()}), X(), 3, number(0));
  const std::vector<TraceStep> gsteps = trace_drain();
  check(count_stage(gsteps, "series/terms") == 1,
        "uma consulta = um passo series/terms (caminho vencedor explícito)");
  check(has_stage(gsteps, "series/residual_order"), "residuo O(x)^3 registrado como passo");
  trace_clear();
  // Ausência honesta: sqrt fora da aritmética racional exata em ponto não-notável aborta a série.
  const SeriesData absent =
      series(make_fn(FnKind::Log, {add({X(), number(2)})}), X(), 3, number(7));
  const std::vector<TraceStep> asteps = trace_drain();
  check(absent.expression.is_null(), "log em ponto não-notável: ausência honesta (sem fabricar)");
  check(has_stage(asteps, "series/terms") &&
            !asteps.empty() && asteps.back().output.is_null(),
        "a AUSÊNCIA da série também vira passo (com output nulo)");
}

int main() {
  scenario("infra_dreno", test_infra_dreno);
  scenario("numeric_bissecao", test_numeric_bissecao);
  scenario("numeric_simpson", test_numeric_simpson);
  scenario("numeric_n_value", test_numeric_n_value);
  scenario("simplify_candidates", test_simplify_candidates);
  scenario("simplify_cancel_guard", test_simplify_cancel_guard);
  scenario("integrate_ln_trigger", test_integrate_ln_trigger);
  scenario("differentiate_rules", test_differentiate_rules);
  scenario("solve_stages", test_solve_stages);
  scenario("linalg_stages", test_linalg_stages);
  scenario("limit_status", test_limit_status_decisions);
  scenario("series_terms", test_series_terms);
  return report("trace-steps valida");
}