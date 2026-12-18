// sprint0_reliability — [SPRINT-0] pins RED-first do roadmap aprovado (docs/design/repl_roadmap.md)
// sobre os dois defectos confirmados (§6.4 de docs/design/repl_gap_audit.md) + o canal tipado de
// recusas cruas do núcleo solve (§6.2/§3 b7). Disciplina da casa: cada pin mediu RED ANTES do fix
// (registros em tmp/sprint0_progress.md e tmp/sprint0_probe_base_out.txt).
//
// Cobertura:
//   DEF-1  n_integrate com borda transcendental (pi): digitalização via transcendental_digits,
//          cota alargada por |f(borda)|·desvio (witness R5), aviso BoundaryDigitized COMO DADO;
//          caminho de bordas racionais permanece byte-a-byte idêntico ao vigente.
//   DEF-2  integrate_iterated com dependência invertida publica ConditionalUnchecked COM causa
//          tipada append-only IterRangeInverted ('iter_range_inverted'); publicação/honradez
//          anteriores preservadas (valor/forma/status inalterados).
//   RECUSAS-cruas  SolveRefusal append-only: 'nonlinear_system_out_of_slice' e
//          'relation_not_an_equation' (literal canônico em solve_refusal_name — ponto único).
#include "harness.hpp"

#include <symmath/calculus/integrate.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/numeric/integrate.hpp>
#include <symmath/numeric/value.hpp>
#include <symmath/solver/solve.hpp>

#include <cstring>
#include <sstream>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression x_sym() { return symbol("x"); }
Expression y_sym() { return symbol("y"); }

std::string rat_str(const Rational& value) {
  std::ostringstream out;
  out << value;
  return out.str();
}

bool warning_present(const std::vector<NumericWarning>& warnings, NumericWarning target) {
  for (const NumericWarning& w : warnings)
    if (w == target) return true;
  return false;
}

// ---------------------------------------------------------------------------
// DEF-1: n_integrate com borda pi
// ---------------------------------------------------------------------------
void scenario_def1_borda_transcendental() {
  const Expression x = x_sym();
  const auto sin_x = make_fn(FnKind::Sin, {x});

  // CONTROLE pré-fix medido: borda racional já funciona desde sempre (pin antes/depois exige
  // valor IDÊNTICO ao baseline medido em tmp/sprint0_probe_base_out.txt).
  const NIntegrationResult racional =
      n_integrate(sin_x, std::vector<IteratedRange>{IteratedRange{x, number(0), number(3)}});
  check(racional.status == NumericStatus::Converged && racional.value.trustworthy(),
        "[DEF-1] controle: n_integrate(sin,x,0,3) segue converged (comportamento anterior vivo)");
  check(rat_str(racional.value.value) == "397998499320089/200000000000000",
        "[DEF-1] golden byte-a-byte do caminho racional: 397998499320089/200000000000000");
  check(!warning_present(racional.warnings, NumericWarning::BoundaryDigitized),
        "[DEF-1] caminho racional NÃO publica BoundaryDigitized (defaults preserva bytes/avisos)");

  // O DEFECTO (RED medido: status not-converged/failure NotSupported nas duas camadas):
  const NIntegrationResult pi_sin =
      n_integrate(sin_x, std::vector<IteratedRange>{IteratedRange{x, number(0), constant("pi")}});
  check(pi_sin.status == NumericStatus::Converged && pi_sin.value.trustworthy(),
        "[DEF-1] n_integrate(sin,x,0,pi) CONVERGE após ligar as bordas ao canal transcendental");
  check(pi_sin.failure == FailureKind::None,
        "[DEF-1] sem falha tipada residual na borda pi");
  // Verdade ∫₀^π sen = 2; a cota Estimada deve conter o erro REAL (witness R5) — comparação por
  // produto cruzado EXATO de Inteiros (a aritmética racional pública não expõe operadores).
  const Integer& vn = pi_sin.value.value.numerator();
  const Integer& vd = pi_sin.value.value.denominator();
  Integer diff = Integer(2) * vd - vn;
  if (diff.is_negative()) diff = -diff;
  const Integer& en = pi_sin.value.error.numerator();
  const Integer& ed = pi_sin.value.error.denominator();
  check(diff * ed <= en * vd,
        "[DEF-1] witness honesto: |2−valor| contido no raio declarado");
  check(warning_present(pi_sin.warnings, NumericWarning::BoundaryDigitized),
        "[DEF-1] digitalização de borda viaja como DADO (BoundaryDigitized)");
  check(std::strcmp(numeric_warning_name(NumericWarning::BoundaryDigitized),
                    "boundary-digitized") == 0,
        "[DEF-1] literal canônico do aviso estável: boundary-digitized (append-only)");

  // Segunda caso independente: ∫₀^π x dx = π²/2 ≈ 4.934802200541164817...
  const NIntegrationResult pi_x =
      n_integrate(x, std::vector<IteratedRange>{IteratedRange{x, number(0), constant("pi")}});
  check(pi_x.status == NumericStatus::Converged && pi_x.value.trustworthy(),
        "[DEF-1] n_integrate(x,x,0,pi) converde após o fix (era trust=0/not-converged no RED)");
  check(!rat_str(pi_x.value.value).empty(), "[DEF-1] valor presente para ∫₀^π x dx");
  const double aproxima = static_cast<double>(pi_x.value.value.numerator().to_long_long()) /
                          static_cast<double>(pi_x.value.value.denominator().to_long_long());
  const double verdade = 3.14159265358979323846 * 3.14159265358979323846 / 2.0;
  check(aproxima > verdade - 1e-9 && aproxima < verdade + 1e-9,
        "[DEF-1] ∫₀^π x dx dentro de 1e-9 de π²/2");

  // DETERMINISMO (critério obrigatório 10 do roadmap): duas execuções, mesmas bytes.
  const NIntegrationResult rerun =
      n_integrate(sin_x, std::vector<IteratedRange>{IteratedRange{x, number(0), constant("pi")}});
  check(rat_str(rerun.value.value) == rat_str(pi_sin.value.value) &&
            rat_str(rerun.value.error) == rat_str(pi_sin.value.error),
        "[DEF-1] determinismo: execução repetida publica bytes idênticos");

  // Caixa-preta herda a mesma borda digitalizada (mesma trajetória documentada).
  const NIntegrationResult bb = n_integrate_black_box(
      [](const std::vector<Numeric>& entrada) {
        return Numeric{entrada.front().value()};   // identidade: ∫₀^π x dx
      },
      std::vector<IteratedRange>{IteratedRange{x, number(0), constant("pi")}});
  check(bb.status == NumericStatus::Converged &&
            warning_present(bb.warnings, NumericWarning::BoundaryDigitized),
        "[DEF-1] n_integrate_black_box digitaliza borda pi no mesmo caminho");
}

// ---------------------------------------------------------------------------
// DEF-2: integrate_iterated com dependência invertida ganha causa tipada
// ---------------------------------------------------------------------------
void scenario_def2_dependencia_invertida() {
  const Expression x = x_sym();
  const Expression y = y_sym();
  const auto xy = mul({x, y});

  // ORDEM INVÁLIDA (front = mais externa referencia variável interna já consumida).
  // Publicação anterior PRESERVADA (RED→GREEN só adiciona a causa): valor/forma/CU intactos.
  const IntegrationResult invertida = integrate_iterated(
      xy, std::vector<IteratedRange>{IteratedRange{y, number(0), x},
                                     IteratedRange{x, number(0), number(1)}});
  check(invertida.resolved() && invertida.unverified(),
        "[DEF-2] ConditionalUnchecked continua publicado honestamente (golden anterior vivo)");
  check(format(invertida.value) == "mul(1/4,pow(x,2))",
        "[DEF-2] forma publicada byte-a-byte idêntica à vigente: mul(1/4,pow(x,2))");
  check(invertida.refusal == IntegrationRefusal::IterRangeInverted,
        "[DEF-2] causa TIPADA IterRangeInverted distingue ordem impossível de pendência genérica");
  check(std::strcmp(integration_refusal_name(IntegrationRefusal::IterRangeInverted),
                    "iter_range_inverted") == 0,
        "[DEF-2] literal canônico estável: iter_range_inverted ≤ SYM_UI_MAX_QUAL (19 bytes)");

  // CONTROLE: ordem VÁLIDA fecha exata 1/8 e NÃO ganha causa nova (byte-a-byte).
  const IntegrationResult valida = integrate_iterated(
      xy, std::vector<IteratedRange>{IteratedRange{x, number(0), number(1)},
                                     IteratedRange{y, number(0), x}});
  check(valida.resolved() && format(valida.value) == "1/8",
        "[DEF-2] controle: ordem válida fecha 1/8 (golden vigente preservado)");
  check(valida.refusal == IntegrationRefusal::None,
        "[DEF-2] ordem válida NÃO publica IterRangeInverted (default None intacto)");

  // Append-only (DEC-35): o novo ordinal vive NO FIM — renumerar seria mudança de contrato.
  check(static_cast<int>(IntegrationRefusal::IterRangeInverted) >
            static_cast<int>(IntegrationRefusal::QuadraticRuleAbsent),
        "[DEF-2] append-only: IterRangeInverted posicionado após todos os ordinais existentes");
}

// ---------------------------------------------------------------------------
// Recusas cruas -> canal tipado SolveRefusal (ponto centralizado solve_refusal_name)
// ---------------------------------------------------------------------------
void scenario_recusas_cruas_solve() {
  const Expression x = x_sym();
  const Expression y = y_sym();

  // Sistema NÃO-LINEAR multi-desconhecido (audit §3 b7: recusa CRUA sem literal).
  /* [MUTAÇÃO REGISTRADA feat-sistemas-nl/8a7ffd6→onda mecanismos]: o input histórico era
   * x*y==1 ∧ x+y==3 — que a fatia feat-sistemas-nl passa a FECHAR legitimamente por substituição
   * linear (shape do golden B da tabela do dono; GT wolframscript medido). Justificativa escrita
   * exigida pelo roadmap ("goldens byte-a-byte salvo justificativa escrita"): o par migra para um
   * sistema REALMENTE fora do slice dos mecanismos (líder simbólico xy=1 + expoente ímpar ≥2), e
   * TODOS os checks deste pin permanecem byte-a-byte — a recusa Residual nomeada é justamente o
   * contrato que a fatia preserva. RED da mutação medido antes do fix em tmp/sist_progress.md. */
  const SolutionSet nl = solve({cond_equal(mul({x, y}), number(1)),
                                cond_equal(add({pow(x, number(3)), pow(y, number(2))}), number(0))},
                               {x, y}, Assumptions(), SolveOptions());
  check(nl.solutions.empty() && nl.failure != FailureKind::None,
        "[RECUSA] sistema não-linear segue ausência estruturada (comportamento anterior vivo)");
  check(nl.refusal == SolveRefusal::NonlinearSystemOutsideSlice,
        "[RECUSA] causa NonlinearSystemOutsideSlice nomeia o sítio (antes: recusa crua)");
  check(std::strcmp(solve_refusal_name(SolveRefusal::NonlinearSystemOutsideSlice),
                    "nonlinear_system_out_of_slice") == 0,
        "[RECUSA] literal canônico estável: nonlinear_system_out_of_slice");

  // RELAÇÃO >0 sem equação no canal genérico (audit §6.2: 'operacao nao suportada' sem literal).
  const auto relacao = cond_greater(add({pow(x, number(2)), mul({number(-1), number(4)})}),
                                    number(0));
  const SolutionSet via_solve = solve({relacao}, {x}, Assumptions(), SolveOptions());
  check(via_solve.refusal == SolveRefusal::RelationNotAnEquation &&
            via_solve.failure == FailureKind::NotSupported,
        "[RECUSA] relação pura ganha causa RelationNotAnEquation (solve espelha WM nsmet)");
  const SolutionSet via_solve_one = solve_one({relacao}, x, Assumptions(), SolveOptions());
  check(via_solve_one.refusal == SolveRefusal::RelationNotAnEquation,
        "[RECUSA] solve_one compartilha o MESMO motivo tipado (contrato único)");
  check(std::strcmp(solve_refusal_name(SolveRefusal::RelationNotAnEquation),
                    "relation_not_an_equation") == 0,
        "[RECUSA] literal canônico estável: relation_not_an_equation");

  // CONTROLE: sistemas LINEARES fecham como antes (bytes/estado vigentes intactos).
  const SolutionSet linear = solve({cond_equal(add({x, y}), number(3)),
                                    cond_equal(add({x, mul({number(-1), y})}), number(1))},
                                   {x, y}, Assumptions(), SolveOptions());
  check(linear.size() == 1 && linear.refusal == SolveRefusal::None,
        "[RECUSA] sistema linear fecha com refusal None (default-preservado)");
  bool achou_x2 = false, achou_y1 = false;
  for (const Replacement& r : linear.solutions.front()) {
    if (expr_equal(r.from, x) && rat_str(*r.to.try_rational()) == "2") achou_x2 = true;
    if (expr_equal(r.from, y) && rat_str(*r.to.try_rational()) == "1") achou_y1 = true;
  }
  check(achou_x2 && achou_y1, "[RECUSA] controle: solução x=2,y=1 preservada");

  // Literal default estavel + literais dentro do teto do canal de presentation.
  check(std::strcmp(solve_refusal_name(SolveRefusal::None), "none") == 0,
        "[RECUSA] SolveRefusal::None => \"none\" (molde de integration_refusal_name)");
  check(std::strlen(solve_refusal_name(SolveRefusal::NonlinearSystemOutsideSlice)) <= 32 &&
            std::strlen(solve_refusal_name(SolveRefusal::RelationNotAnEquation)) <= 32,
        "[RECUSA] literais ≤ SYM_UI_MAX_QUAL (disciplina de truncamento do canal qualificado)");
}

}  // namespace

static int symmath_suite_sprint0_reliability() {
  std::cout << "SymMath — SPRINT-0 (defeitos confirmados + recusas cruas nomeadas)\n";
  scenario("def1_borda_transcendental", scenario_def1_borda_transcendental);
  scenario("def2_dependencia_invertida", scenario_def2_dependencia_invertida);
  scenario("recusas_cruas_solve", scenario_recusas_cruas_solve);
  return report("sprint-0 fecha os defectos RED-first do audit repl_gap_audit");
}

SYM_MATH_REGISTER("sprint0_reliability", "calculus", symmath_suite_sprint0_reliability)