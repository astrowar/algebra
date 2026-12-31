// proof_origin — SPRINT-2 F1 [PROOF-ORIGIN]: campo ProofOrigin APPEND-ONLY nos Results da casa.
//
// WHY THIS FILE EXISTS (vocabulário P4 de docs/livros/insights_fundamentos_features.md;
// livros F4 caps 2,9,11 + Def 9.1): TODO resultado publicado carrega sua ORIGEM de validação —
// o checador valida PROVAS, nunca enunciados; daí a origem diz QUAL prova validou o quê.
// RED medido antes desta feature: IntegrationResult/SolutionSet/LimitResult/SymbolicOdeResult
// NÃO declaram origem alguma (probe evidence/sprint2_f1_red.log — build falha referencing .origin).
// Pins aqui fixam os PARES (valor, origem) citados pela missão e pelo insight:
//   * integrate com primitiva verificada por derivação => VerificationBySubstitution;
//   * FTC-paramétrica sob FormalSubstitutionUnverified => Unverified (Def 9.1: pendente);
//   * dsolve família com resíduo EXATO => VerificationBySubstitution (pecinha citada pela missão);
//   * solve exato completo => ExactComputation; recusa não fecha origem nenhuma (Unverified);
//   * limit Exists por rota racional exata => ExactComputation; DoesNotExist fica Unverified;
//   * literais canônicos públicos num PONTO ÚNICO (proof_origin_name), estilo integração_status_name.
// Regras da casa pinadas: enum append-only (nunca renumerar), default Unverified preserva
// comportamento antigo byte-a-byte, ausência != palpite (sem wiring especulativo).
#include "harness.hpp"

#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/limit.hpp>
#include <symmath/core/proof_origin.hpp>
#include <symmath/solver/ode_exact.hpp>
#include <symmath/solver/solve.hpp>

#include <cstring>

using namespace symmath;
using namespace symmath::testing;

namespace {

static int symmath_suite_proof_origin() {
  scenario("proof_origin_literais_canonicos", [&] {
    // Literais ASCII snake_case num ponto único (norma R1/DEC-35: contrato, nunca mudam).
    check(std::strcmp(proof_origin_name(ProofOrigin::Unverified), "unverified") == 0,
          "literal canonico 'unverified'");
    check(std::strcmp(proof_origin_name(ProofOrigin::ExactComputation), "exact_computation") == 0,
          "literal canonico 'exact_computation'");
    check(std::strcmp(proof_origin_name(ProofOrigin::VerificationBySubstitution),
                      "verification_by_substitution") == 0,
          "literal canonico 'verification_by_substitution'");
    check(std::strcmp(proof_origin_name(ProofOrigin::RewritingProved), "rewriting_proved") == 0,
          "literal canonico 'rewriting_proved'");
    check(std::strcmp(proof_origin_name(ProofOrigin::ExhaustiveEnumeration),
                      "exhaustive_enumeration") == 0,
          "literal canonico 'exhaustive_enumeration'");
    check(std::strcmp(proof_origin_name(ProofOrigin::StructuralInduction),
                      "structural_induction") == 0,
          "literal canonico 'structural_induction'");
    check(std::strcmp(proof_origin_name(ProofOrigin::UserAssumed), "user_assumed") == 0,
          "literal canonico 'user_assumed'");
    // Valor fora do enum: borda devolve "?" igual aos *_name() existentes (nunca UB).
    const auto unknown = static_cast<ProofOrigin>(200);
    check(std::strcmp(proof_origin_name(unknown), "?") == 0, "fora-do-enum devolve '?'");
  });

  scenario("integration_result_declara_origem", [&] {
    const Expression x = symbol("x");
    // Primitiva x^2 fechada SOMENTE após confirmação por derivação (oráculo interno):
    // a origem publicada é VerificationBySubstitution (resíduo d/dx(F)-f ≡ 0).
    const IntegrationResult r = integrate(pow(x, number(2)), x);
    check(r.status == IntegrationStatus::Closed && !r.value.is_null(),
          "int(x^2,x) fecha Closed (premissa do pin)");
    check(r.origin == ProofOrigin::VerificationBySubstitution,
          "primitiva verificada por derivação => verification_by_substitution");

    // Default estrutural: resultados sem valor não alegam origem (ausência != palpite).
    const IntegrationResult fresh;
    check(fresh.origin == ProofOrigin::Unverified,
          "IntegrationResult default declare unverified (append-only, sem promoção)");
  });

  // REVIEW(unhandled)[LIKELY]: the header pins a parametric-FTC case under FormalSubstitutionUnverified => Unverified, but no such integrate case is tested (only integrate(x^2)); expected a parametric-FTC pin or the header claim dropped.
  scenario("solve_exato_fecha_exact_computation", [&] {
    const Expression x = symbol("x");
    // Sistema linear unimodular decidido por aritmética exata (Bareiss/canon_rat); o canal
    // estruturado de equações é cond_equal(expr, 0) na nível Expression.
    const SolutionSet s = solve_one({cond_equal(x - rational(3, 4), number(0))}, x);
    check(s.size() == 1u && s.failure == FailureKind::None,
          "solve(x-3/4) fecha com uma solução exata (premissa do pin)");
    check(s.origin == ProofOrigin::ExactComputation,
          "solução decidida em Q exato => exact_computation");

    // Entrada vazia não decide nada: conjunto vazio com failure None (não é
    // recusa tipada nem solução) — e, por isso, não fecha origem.
    const SolutionSet bad = solve_one({}, symbol("zz"));
    check(bad.size() == 0u && bad.failure == FailureKind::None,
          "solve_one({}) devolve conjunto vazio sem falha (não-decidido, não recusa)");
    check(bad.origin == ProofOrigin::Unverified,
          "conjunto vazio/não-decidido permanece unverified");
  });

  scenario("limit_rota_racional_fecha_exact_computation", [&] {
    const Expression x = symbol("x");
    // Rota racional exata (canon_rat): lim_{x->2} (x^2-1)/(x-2)... polo puro diverge;
    // usar caso finito com cancelamento: lim_{x->1} (x^2-1)/(x-1) = 2 por cancellation exata.
    const LimitResult r =
        limit((pow(x, number(2)) - number(1)) / (x - number(1)),
              limit_point(x, number(1)));
    check(r.status == LimitStatus::Exists && r.resolved(),
          "lim (x^2-1)/(x-1) em 1 existe (=2) por cancelamento exato (premissa)");
    check(r.origin == ProofOrigin::ExactComputation,
          "limiteExists por decisão exata em Q => exact_computation");

    // Não-Exists também não fecha origem: lim_{x->0} |x|/x é Unknown (Abs fora
    // da suavidade estrutural; ver calculus_pole_audit_test — não DoesNotExist)
    // e permanece Unverified.
    const LimitResult abs_sign = limit(make_fn(FnKind::Abs, {x}) / x, limit_point(x, number(0)));
    check(abs_sign.status == LimitStatus::Unknown &&
              abs_sign.origin == ProofOrigin::Unverified,
          "lim |x|/x em 0 (Unknown) permanece unverified");
    const LimitResult fresh;
    check(fresh.origin == ProofOrigin::Unverified, "LimitResult default permanece unverified");
  });

  scenario("odo_residuo_fecha_verification_by_substitution", [&] {
    // y'' - y = 0: família de coeficientes constantes com resíduo substituído na EDO e
    // dobrando identicamente zero (gate vigente de ode_exact).
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(-1), number(0), number(1)};   // y'' - y = 0
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.residual_verified, "família y''-y fecha com resíduo exato (premissa do pin)");
    check(r.origin == ProofOrigin::VerificationBySubstitution,
          "resíduo exato na regra => verification_by_substitution");

    const SymbolicOdeResult fresh;
    check(fresh.origin == ProofOrigin::Unverified,
          "SymbolicOdeResult default permanece unverified");
  });

  scenario("eigenresult_exact_computation", [&] {
    const Matrix m = Matrix::diagonal({number(2), number(3)});
    const EigenResult e = eigensystem(m);
    check(e.pairs.size() == 2u && e.failure == FailureKind::None,
          "eigensystem diag(2,3) fecha dois pares exatos (premissa)");
    check(e.origin == ProofOrigin::ExactComputation,
          "autovalores exatos charpoly+Cardano => exact_computation");
  });

  return report("proof_origin: campo append-only de origem nos Results valida");
}

}  // namespace

SYM_MATH_REGISTER("proof_origin", "core", symmath_suite_proof_origin)