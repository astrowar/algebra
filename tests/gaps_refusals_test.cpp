// gaps_refusals — pins dos gaps HONESTOS B1–B3/B5 (docs/gaps.md) como
// contrato de recusa nomeada. Ausência honesta NÃO é bug: o pin fixa que
// o motor recusa com motivo distinguível (nunca publica palpite), e que
// os casos vizinhos resolvidos continuam resolvidos. Estado medido
// contra o motor rebuildado (2026-12-25); se um gap for implementado,
// ESTE teste é o que deve ser atualizado — deliberadamente, não por
// regeneração silenciosa.
#include "harness.hpp"

#include <string>

#include <symmath/calculus/integrate.hpp>
#include <symmath/core/format.hpp>
#include <symmath/linalg/linear_programming.hpp>
#include <symmath/numeric/optimize.hpp>
#include <symmath/numeric/sum.hpp>
#include <symmath/solver/solve.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression fn1(FnKind kind, const Expression& arg) {
  return make_fn(kind, std::vector<Expression>{arg});
}

void test_b1_constraints_refused() {
  group("gap_b1_restricoes");
  // [C-G01] n_minimize com restrição x>=2: o filtro de viabilidade encontra a
  // partida viável (varredura) e o ótimo cai na fronteira x=2 (valor 4).
  const OptimizationResult constrained =
      n_minimize(make_pow(symbol("x"), number(2)), {symbol("x")},
                 {cond_geq(symbol("x"), number(2))});
  check(constrained.status == NumericStatus::Converged && constrained.failure == FailureKind::None &&
            constrained.reason == FailureDetail::None && constrained.value.value == Rational(4) &&
            constrained.point.size() == 1 && constrained.point.front().re.value == Rational(2),
        "[C-G01] n_minimize x² s.t. x>=2: fronteira x=2, valor 4");
  // Sem restrições o mesmo problema converge (o gap é a restrição, não o método).
  const OptimizationResult free_min = n_minimize(make_pow(symbol("x"), number(2)), {symbol("x")}, {});
  check(free_min.status == NumericStatus::Converged && free_min.failure == FailureKind::None &&
            free_min.reason == FailureDetail::None,
        "n_minimize irrestrito x²: converge (contraste com o gap)");
  // LP: sentidos de dimensão errada => InvalidArgument; irrestrito (min -x
  // s.t. x>=1) publica Unbounded com prova de status, não falha.
  LinearProgram mismatch;
  mismatch.cost = {number(1)};
  mismatch.constraints = value_of(Matrix::from_rows({{number(1)}}));
  mismatch.rhs = {number(2)};
  mismatch.senses = {ConstraintSense::AtLeast, ConstraintSense::AtMost};
  const LpResult bad = linear_programming(mismatch);
  check(bad.failed() && bad.failure == FailureKind::InvalidArgument &&
            bad.status == LpStatus::Unknown,
        "LP sentidos 2 para 1 restrição: InvalidArgument");
  LinearProgram unbounded;
  unbounded.cost = {number(-1)};
  unbounded.constraints = value_of(Matrix::from_rows({{number(1)}}));
  unbounded.rhs = {number(1)};
  unbounded.senses = {ConstraintSense::AtLeast};
  const LpResult unbounded_result = linear_programming(unbounded);
  check(!unbounded_result.failed() && unbounded_result.status == LpStatus::Unbounded,
        "LP min -x s.t. x>=1: Unbounded (status, não falha)");
  LinearProgram bounded;
  bounded.cost = {number(1)};
  bounded.constraints = value_of(Matrix::from_rows({{number(1)}}));
  bounded.rhs = {number(1)};
  bounded.senses = {ConstraintSense::AtLeast};
  const LpResult optimal = linear_programming(bounded);
  check(optimal.status == LpStatus::Optimal && optimal.failure == FailureKind::None &&
            equivalent(optimal.objective, number(1)),
        "LP min x s.t. x>=1: ótimo 1 (fronteira)");
}

void test_b2_non_elementary_refused() {
  group("gap_b2_integrais_nao_elementares");
  // [C-G02] ∫sin(exp(x)) dx = Si(exp(x)): linha trig(exp(afim)) entregue —
  // já não é recusa (prova por derivação pinada em integration_campaign).
  const IntegrationResult sin_exp = integrate(fn1(FnKind::Sin, exp(symbol("x"))), symbol("x"));
  check(sin_exp.resolved() && sin_exp.status == IntegrationStatus::Closed &&
            format(sin_exp.value).find("si(exp(x))") != std::string::npos,
        "∫sin(exp(x)) dx: Closed Si(exp(x)) (C-G02, não mais recusa)");
  const IntegrationResult erf_sq = integrate(fn1(FnKind::Erf, make_pow(symbol("x"), number(2))),
                                             symbol("x"));
  check(!erf_sq.resolved() && erf_sq.value.is_null() &&
            erf_sq.status == IntegrationStatus::Unevaluated,
        "∫erf(x²) dx: Unevaluated (forma citada falha na derivação; gamma incompleta fora do catálogo)");
}

// [C-G02 residual] Decisão de não-elementaridade em classe estreita:
// veredito nomeado ProvenNonElementary, mas integrate() segue Unevaluated.
void test_b2_non_elementary_decision() {
  group("gap_b2_decisao_nao_elementar");
  check(std::string(elementarity_verdict_name(ElementarityVerdict::Undecided)) == "undecided" &&
            std::string(elementarity_verdict_name(static_cast<ElementarityVerdict>(999))) ==
                "unclassified_elementarity_verdict",
        "elementarity_verdict_name fora de faixa e distinto de Undecided");
  const Expression x = symbol("x");
  auto expect_proven = [&](const Expression& integrand, FailureDetail reason, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.proven_non_elementary() && decision.reason != FailureDetail::None &&
              decision.reason == reason &&
              std::string(elementarity_verdict_name(decision.verdict)) == "proven-non-elementary",
          label);
    check(!integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          std::string(label) + " — integrate() segue Unevaluated");
  };
  // exp(x^2) é ProvenNonElementary no sentido elementar (sem forma em
  // Liouville), mas o motor já tem a forma especial Erfi: o veredito é
  // sobre elementaridade, não sobre ausência de primitiva especial.
  {
    const IntegralElementarityDecision decision =
        decide_integral_elementarity(fn1(FnKind::Exp, make_pow(x, number(2))), x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryExpPolynomial,
          "C-G02: int(exp(x^2),x) ProvenNonElementary (exp polinomial grau >= 2, apesar de Erfi)");
  }
  expect_proven(fn1(FnKind::Exp, make_pow(x, number(3))), FailureDetail::NonElementaryExpPolynomial,
                "C-G02: int(exp(x^3),x) ProvenNonElementary");
  expect_proven(fn1(FnKind::Sin, make_pow(x, number(2))), FailureDetail::NonElementaryTrigPolynomial,
                "C-G02: int(sin(x^2),x) ProvenNonElementary (Fresnel)");
  expect_proven(fn1(FnKind::Cos, make_pow(x, number(2))), FailureDetail::NonElementaryTrigPolynomial,
                "C-G02: int(cos(x^2),x) ProvenNonElementary");
  expect_proven(fn1(FnKind::Sin, fn1(FnKind::Exp, make_pow(x, number(2)))), FailureDetail::NonElementaryTrigExpPolynomial,
                "C-G02: int(sin(exp(x^2)),x) ProvenNonElementary");
  expect_proven(fn1(FnKind::Erf, make_pow(x, number(2))), FailureDetail::NonElementaryErfPolynomial,
                "C-G02: int(erf(x^2),x) ProvenNonElementary (redução por partes a exp(-x^4))");
  // Solução do sistema de Liouville => forma elementar, não provado.
  check(decide_integral_elementarity(make_mul({x, fn1(FnKind::Exp, make_pow(x, number(2)))}), x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(fn1(FnKind::Exp, x), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({x, fn1(FnKind::Sin, make_pow(x, number(2)))}), x)
                    .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(fn1(FnKind::Sin, x), x).verdict ==
                ElementarityVerdict::HasElementaryForm,
        "C-G02: x*exp(x^2), exp(x), x*sin(x^2), sin(x) => HasElementaryForm (sistema de Liouville)");
  // [C-G02 residual] Coeficiente racional A/D (limpeza de denominadores,
  // S=U/D): 1/x*exp(x^2) e x*exp(x^2)/x^2 (=1/x*exp(x^2)) sao
  // ProvenNonElementary; (2x^2-1)/x^2*exp(x^2) (primitiva exp(x^2)/x) e
  // (x-1)/x^2*exp(x) (primitiva exp(x)/x) tem forma elementar.
  expect_proven(make_mul({make_pow(x, number(-1)), fn1(FnKind::Exp, make_pow(x, number(2)))}), FailureDetail::NonElementaryExpPolynomial,
                "C-G02: int(exp(x^2)/x,x) ProvenNonElementary (coeficiente racional 1/x)");
  expect_proven(make_mul({x, fn1(FnKind::Exp, make_pow(x, number(2))), make_pow(x, number(-2))}), FailureDetail::NonElementaryExpPolynomial,
                "C-G02: int(x*exp(x^2)/x^2,x) ProvenNonElementary (x/x^2 = 1/x)");
  expect_proven(make_mul({make_pow(x, number(-1)), fn1(FnKind::Sin, make_pow(x, number(2)))}), FailureDetail::NonElementaryTrigPolynomial,
                "C-G02: int(sin(x^2)/x,x) ProvenNonElementary (coeficiente racional 1/x)");
  expect_proven(make_mul({make_pow(x, number(-1)), fn1(FnKind::Exp, make_pow(x, number(2))),
                          fn1(FnKind::Sin, x)}), FailureDetail::NonElementaryExpTrigPolynomial,
                "C-G02: int(exp(x^2)*sin(x)/x,x) ProvenNonElementary (produto racional)");
  check(decide_integral_elementarity(
                make_mul({make_add({make_mul({number(2), make_pow(x, number(2))}), number(-1)}),
                          make_pow(x, number(-2)), fn1(FnKind::Exp, make_pow(x, number(2)))}), x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_mul({make_add({x, number(-1)}), make_pow(x, number(-2)), fn1(FnKind::Exp, x)}), x)
                .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02: (2x^2-1)/x^2*exp(x^2) e (x-1)/x^2*exp(x) => HasElementaryForm (S=1/x)");
  // [C-G02 residual] Produto de dois fatores transcendentais
  // R*exp(P)*sin/cos(Q): sistema pareado S'+P'S-Q'T / Q'S+T'+P'T.
  expect_proven(make_mul({fn1(FnKind::Exp, make_pow(x, number(2))), fn1(FnKind::Sin, x)}), FailureDetail::NonElementaryExpTrigPolynomial,
                "C-G02: int(exp(x^2)*sin(x),x) ProvenNonElementary (produto, deg P=2)");
  expect_proven(make_mul({fn1(FnKind::Exp, x), fn1(FnKind::Sin, make_pow(x, number(2)))}), FailureDetail::NonElementaryExpTrigPolynomial,
                "C-G02: int(exp(x)*sin(x^2),x) ProvenNonElementary (produto, deg Q=2)");
  expect_proven(make_mul({fn1(FnKind::Exp, make_pow(x, number(2))), fn1(FnKind::Cos, x)}), FailureDetail::NonElementaryExpTrigPolynomial,
                "C-G02: int(exp(x^2)*cos(x),x) ProvenNonElementary (produto cos)");
  check(decide_integral_elementarity(make_mul({fn1(FnKind::Exp, x), fn1(FnKind::Sin, x)}), x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({fn1(FnKind::Exp, x), fn1(FnKind::Cos, x)}), x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_mul({x, fn1(FnKind::Exp, x), fn1(FnKind::Sin, x)}), x)
                .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02: exp(x)*sin(x), exp(x)*cos(x), x*exp(x)*sin(x) => HasElementaryForm (sistema pareado)");
  // [C-G02 residual] erf(P) com coeficiente RACIONAL A/D: a redução por
  // partes usa a antiderivada racional Q=U/D de R. R=1/x^2 tem Q=-1/x
  // racional => coeficiente reduzido Q*P' = -2 para P=x^2 => exp(-x^4)
  // sem forma elementar => ProvenNonElementary. R=1/x tem Q=log (não
  // racional) => NotInClass (redução por partes sai da classe racional),
  // assim como erf(x)/x (deg P=1 e Q log).
  expect_proven(make_mul({make_pow(x, number(-2)), fn1(FnKind::Erf, make_pow(x, number(2)))}), FailureDetail::NonElementaryErfPolynomial,
                "C-G02: int(erf(x^2)/x^2,x) ProvenNonElementary (erf racional, Q=-1/x)");
  expect_proven(make_mul({make_pow(x, number(-2)), fn1(FnKind::Erf, make_pow(x, number(3)))}), FailureDetail::NonElementaryErfPolynomial,
                "C-G02: int(erf(x^3)/x^2,x) ProvenNonElementary (erf racional, deg P=3)");
  check(decide_integral_elementarity(
                make_mul({make_pow(x, number(-1)), fn1(FnKind::Erf, make_pow(x, number(2)))}), x)
                .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(
                make_mul({make_pow(x, number(-1)), fn1(FnKind::Erf, x)}), x)
                .verdict == ElementarityVerdict::NotInClass,
        "C-G02: erf(x^2)/x e erf(x)/x => NotInClass (Q=log, nao racional)");
  // Coeficiente racional de exp: (x^2-2)/x^3*exp(x) tem primitiva
  // (x+1)/x^2*exp(x) (S=U/D com U=x+1, D=x^2); (2x^2-1)/x^2*exp(x^2+1)
  // tem primitiva exp(x^2+1)/x. E (2x)/x^2*exp(x^2) = (2/x)*exp(x^2) NAO
  // tem primitiva exp(x^2)/x (essa derivada e (2-1/x^2)*exp(x^2)): e
  // ProvenNonElementary, nao HasElementaryForm.
  check(decide_integral_elementarity(
                make_mul({make_add({make_pow(x, number(2)), number(-2)}), make_pow(x, number(-3)),
                          fn1(FnKind::Exp, x)}),
                x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_mul({make_add({make_mul({number(2), make_pow(x, number(2))}), number(-1)}),
                          make_pow(x, number(-2)),
                          fn1(FnKind::Exp, make_add({make_pow(x, number(2)), number(1)}))}),
                x)
                .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02: (x^2-2)/x^3*exp(x) e (2x^2-1)/x^2*exp(x^2+1) => HasElementaryForm (S=U/D)");
  expect_proven(make_mul({make_mul({number(2), x}), make_pow(x, number(-2)),
                          fn1(FnKind::Exp, make_pow(x, number(2)))}), FailureDetail::NonElementaryExpPolynomial,
                "C-G02: int(2x/x^2*exp(x^2),x) ProvenNonElementary (2/x, nao primitiva exp(x^2)/x)");
  expect_proven(make_mul({make_pow(x, number(-1)), fn1(FnKind::Exp, make_pow(x, number(3)))}), FailureDetail::NonElementaryExpPolynomial,
                "C-G02: int(exp(x^3)/x,x) ProvenNonElementary (coeficiente racional 1/x)");
  // Fora da classe estreita: nunca ProvenNonElementary por palpite.
  check(decide_integral_elementarity(fn1(FnKind::Sin, fn1(FnKind::Exp, x)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(fn1(FnKind::Erf, x), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(x, number(2)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(
                make_mul({make_pow(x, number(-1)), fn1(FnKind::Erf, make_pow(x, number(2)))}), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(fn1(FnKind::Erf, fn1(FnKind::Sin, x)), x).verdict ==
                ElementarityVerdict::NotInClass,
        "C-G02: sin(exp(x)) (Si), erf(x), polinômio, erf racional e erf(sin(x)) => NotInClass");
}

// [C-G02 residual 29] exp(P racional) e produtos de >2 fatores.
void test_b2_non_elementary_rational_p_and_multi() {
  group("gap_b2_decisao_racional_p_e_multi");
  const Expression x = symbol("x");
  auto expect_proven = [&](const Expression& integrand, FailureDetail reason, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason != FailureDetail::None && decision.reason == reason,
          label);
  };
  const Expression exp_inv_x = fn1(FnKind::Exp, make_pow(x, number(-1)));
  expect_proven(exp_inv_x, FailureDetail::NonElementaryExpRational,
                "C-G02: int(exp(1/x),x) ProvenNonElementary (P racional)");
  expect_proven(make_mul({x, exp_inv_x}), FailureDetail::NonElementaryExpRational,
                "C-G02: int(x*exp(1/x),x) ProvenNonElementary (P racional)");
  const Expression exp_frac = fn1(
      FnKind::Exp,
      make_mul({make_pow(x, number(2)), make_pow(make_add({make_pow(x, number(2)), number(1)}),
                                                 number(-1))}));
  expect_proven(exp_frac, FailureDetail::NonElementaryExpRational,
                "C-G02: int(exp(x^2/(x^2+1)),x) ProvenNonElementary (P racional propria)");
  expect_proven(fn1(FnKind::Exp, make_mul({number(-1), make_pow(x, number(-1))})), FailureDetail::NonElementaryExpRational,
                "C-G02: int(exp(-1/x),x) ProvenNonElementary (P racional)");
  expect_proven(make_mul({make_pow(x, number(-1)), exp_inv_x}), FailureDetail::NonElementaryExpRational,
                "C-G02: int(exp(1/x)/x,x) ProvenNonElementary (R e P racionais)");
  // S = x: d/dx[x*exp(-1/x)] = (1 + 1/x)*exp(-1/x) => forma elementar.
  check(decide_integral_elementarity(
                make_mul({make_add({x, number(1)}), make_pow(x, number(-1)),
                          fn1(FnKind::Exp, make_mul({number(-1), make_pow(x, number(-1))}))}),
                x)
                .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02: (x+1)/x*exp(-1/x) => HasElementaryForm (P racional, S=x)");
  // >2 fatores: exp(x)*sin(x)*cos(x) = (1/2) exp(x)*sin(2x) (soma de produtos).
  check(decide_integral_elementarity(
                make_mul({fn1(FnKind::Exp, x), fn1(FnKind::Sin, x), fn1(FnKind::Cos, x)}), x)
                .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02: exp(x)*sin(x)*cos(x) => HasElementaryForm (soma de produtos -> sin(2x))");
  check(decide_integral_elementarity(make_mul({fn1(FnKind::Sin, x), fn1(FnKind::Cos, x)}), x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_mul({fn1(FnKind::Exp, x), fn1(FnKind::Sin, x), fn1(FnKind::Sin, x)}), x)
                    .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02: sin(x)*cos(x) e exp(x)*sin(x)^2 => HasElementaryForm (pares)");
  expect_proven(make_mul({fn1(FnKind::Exp, make_pow(x, number(2))), fn1(FnKind::Sin, x),
                          fn1(FnKind::Cos, x)}), FailureDetail::NonElementaryExpTrigPolynomial,
                "C-G02: int(exp(x^2)*sin(x)*cos(x),x) ProvenNonElementary (deg P=2)");
  expect_proven(make_mul({fn1(FnKind::Sin, make_pow(x, number(2))), fn1(FnKind::Cos, x)}), FailureDetail::NonElementaryTrigPolynomial,
                "C-G02: int(sin(x^2)*cos(x),x) ProvenNonElementary (sin(x^2+/-x))"
                );
}

// [C-G02 residual 30] Logaritmos R*log(x)^k e raizes de quadratica/sqrt(quad).
void test_b2_log_and_sqrt_quad_decision() {
  group("gap_b2_log_e_raiz_quadratica");
  const Expression x = symbol("x");
  const auto logx = fn1(FnKind::Log, x);
  check(decide_integral_elementarity(logx, x).verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_pow(logx, number(2)), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({x, logx}), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({x, make_pow(logx, number(2))}), x).verdict ==
                ElementarityVerdict::HasElementaryForm,
        "C-G02 log: int(log(x)), int(log(x)^2), int(x*log(x)), int(x*log(x)^2) => HasElementaryForm");
  check(decide_integral_elementarity(
                make_mul({make_add({make_pow(x, number(2)), number(-1)}), make_pow(logx, number(3))}),
                x)
                .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({logx, logx}), x).verdict ==
                ElementarityVerdict::HasElementaryForm,
        "C-G02 log: (x^2-1)*log(x)^3 e log(x)*log(x) => HasElementaryForm");
  // Fora da fatia log: k<0 (integral logaritmica) e log*exp. log(x+1)
  // ja saiu daqui: k=1 com g polinomial => HasElementaryForm (novo
  // teste test_b2_log_general_tower_elliptic_cubic).
  check(decide_integral_elementarity(make_pow(logx, number(-1)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_mul({logx, fn1(FnKind::Exp, x)}), x).verdict ==
                ElementarityVerdict::NotInClass,
        "C-G02 log: 1/log(x), log(x)*exp(x) => NotInClass (fora da fatia)");
  const auto quad = make_add({make_pow(x, number(2)), number(1)});  // x^2+1
  const Expression inv_sqrt_quad = make_pow(quad, rational(-1, 2));
  check(decide_integral_elementarity(inv_sqrt_quad, x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({x, inv_sqrt_quad}), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_pow(quad, rational(1, 2)), x).verdict ==
                ElementarityVerdict::HasElementaryForm,
        "C-G02 sqrt: int(1/sqrt(x^2+1)), int(x/sqrt(x^2+1)), int(sqrt(x^2+1)) => HasElementaryForm");
  const Expression quad_shifted = make_add({make_pow(x, number(2)), make_mul({number(-2), x}), number(1)});
  const Expression inv_sqrt_linear = make_pow(make_add({make_mul({number(2), x}), number(1)}), rational(-1, 2));
  check(decide_integral_elementarity(make_pow(quad_shifted, rational(-1, 2)), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(inv_sqrt_linear, x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_pow(make_pow(quad, rational(1, 2)), number(-1)), x)
                    .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02 sqrt: 1/sqrt((x-1)^2), 1/sqrt(2x+1), 1/(x^2+1)^(1/2) => HasElementaryForm");
  // 1/sqrt(x^3+1) (cubica livre de quadrados, coeficiente constante)
  // ja e ProvenNonElementary pela reducao eliptica de 1a especie
  // (novo teste test_b2_log_general_tower_elliptic_cubic); potencia
  // != +/-1/2 continua fora da fatia.
  check(decide_integral_elementarity(
                make_pow(make_add({make_pow(x, number(3)), number(1)}), rational(-1, 2)), x)
                .verdict == ElementarityVerdict::ProvenNonElementary &&
            decide_integral_elementarity(make_pow(quad, rational(-3, 2)), x).verdict ==
                ElementarityVerdict::NotInClass,
        "C-G02 sqrt: 1/sqrt(x^3+1) ProvenNonElementary (elíptica), 1/(x^2+1)^(3/2) => NotInClass");
}

// [C-G02 nova fatia] log(g) polinomial, torres exp(exp(...)) e
// cubica eliptica 1/sqrt(Q) livre de quadrados. Ver
// docs/C_G02_NON_ELEMENTARY_INTEGRALS.md §10.
void test_b2_log_general_tower_elliptic_cubic() {
  group("gap_b2_log_g_torre_eliptica");
  const Expression x = symbol("x");
  const auto log_of = [&](const Expression& g) { return fn1(FnKind::Log, g); };
  const Expression x_plus_1 = make_add({x, number(1)});
  const Expression x_sq = make_pow(x, number(2));
  const Expression x_sq_plus_1 = make_add({x_sq, number(1)});
  // (a) log de argumento polinomial: k=1 por partes + racional; k>=2
  // pela construcao P_j*log(g)^j (constante escolhida p/ P_{j+1}*g'
  // divisivel por g).
  check(decide_integral_elementarity(log_of(x_sq), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(log_of(x_plus_1), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({x, log_of(x_plus_1)}), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(log_of(x_sq_plus_1), x).verdict ==
                ElementarityVerdict::HasElementaryForm,
        "C-G02 log(g): log(x^2), log(1+x), x*log(1+x), log(x^2+1) => HasElementaryForm");
  check(decide_integral_elementarity(make_pow(log_of(x_plus_1), number(2)), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_mul({x, make_pow(log_of(x_plus_1), number(2))}), x)
                    .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(make_pow(log_of(x_sq), number(2)), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_pow(log_of(make_add({make_mul({number(2), x}), number(1)})), number(3)), x)
                    .verdict == ElementarityVerdict::HasElementaryForm &&
            decide_integral_elementarity(
                make_mul({make_add({x_sq, number(-1)}), make_pow(log_of(x_plus_1), number(3))}), x)
                    .verdict == ElementarityVerdict::HasElementaryForm,
        "C-G02 log(g)^k: log(1+x)^2, x*log(1+x)^2, log(x^2)^2, log(2x+1)^3, (x^2-1)*log(1+x)^3 => HasElementaryForm");
  // Falha da ansatz polinomial nao prova nada: log(x^2+1)^2 fica
  // NotInClass (nao ProvenNonElementary) e coeficiente racional/log
  // de dois argumentos tambem.
  check(decide_integral_elementarity(make_pow(log_of(x_sq_plus_1), number(2)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_mul({make_pow(x, number(-1)), log_of(x)}), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_mul({log_of(x), log_of(x_plus_1)}), x).verdict ==
                ElementarityVerdict::NotInClass,
        "C-G02 log(g): log(x^2+1)^2, log(x)/x, log(x)*log(1+x) => NotInClass");
  // (b) Torres de exponenciais: coeficiente constante apenas.
  auto expect_tower = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryExpExpTower &&
              !integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          label);
  };
  expect_tower(fn1(FnKind::Exp, fn1(FnKind::Exp, x)),
               "C-G02 torre: int(exp(exp(x)),x) ProvenNonElementary");
  expect_tower(fn1(FnKind::Exp, fn1(FnKind::Exp, x_sq)),
               "C-G02 torre: int(exp(exp(x^2)),x) ProvenNonElementary");
  expect_tower(fn1(FnKind::Exp, fn1(FnKind::Exp, make_mul({number(2), x}))),
               "C-G02 torre: int(exp(exp(2x)),x) ProvenNonElementary");
  expect_tower(fn1(FnKind::Exp, make_pow(fn1(FnKind::Exp, x), number(2))),
               "C-G02 torre: int(exp(exp(x)^2),x) ProvenNonElementary");
  expect_tower(fn1(FnKind::Exp, make_add({make_mul({number(2), fn1(FnKind::Exp, x)}), number(1)})),
               "C-G02 torre: int(exp(2*exp(x)+1),x) ProvenNonElementary");
  expect_tower(fn1(FnKind::Exp, fn1(FnKind::Exp, fn1(FnKind::Exp, x))),
               "C-G02 torre: int(exp(exp(exp(x))),x) ProvenNonElementary");
  check(decide_integral_elementarity(make_mul({x, fn1(FnKind::Exp, fn1(FnKind::Exp, x))}), x)
                .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(fn1(FnKind::Exp, fn1(FnKind::Exp, number(1))), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(fn1(FnKind::Exp, fn1(FnKind::Exp, make_pow(x, number(-1)))), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(fn1(FnKind::Exp, x), x).verdict ==
                ElementarityVerdict::HasElementaryForm,
        "C-G02 torre: x*exp(exp(x)), exp(exp(1)), exp(exp(1/x)) => NotInClass; exp(x) => HasElementaryForm");
  // (c) Cubica eliptica estreita: 1/sqrt(Q) livre de quadrados,
  // coeficiente constante. R nao constante, fator repetido e
  // expoente 1/2 ficam fora.
  auto expect_elliptic = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryEllipticCubic,
          label);
  };
  expect_elliptic(make_pow(make_add({make_pow(x, number(3)), number(1)}), rational(-1, 2)),
                  "C-G02 eliptica: int(1/sqrt(x^3+1),x) ProvenNonElementary");
  expect_elliptic(make_mul({number(2), make_pow(make_add({make_pow(x, number(3)), number(1)}), rational(-1, 2))}),
                  "C-G02 eliptica: int(2/sqrt(x^3+1),x) ProvenNonElementary");
  expect_elliptic(make_pow(make_add({make_pow(x, number(3)), x}), rational(-1, 2)),
                  "C-G02 eliptica: int(1/sqrt(x^3+x),x) ProvenNonElementary");
  // x/sqrt(x^3+1) saiu daqui: Hermite em extensão (grau 3, resto
  // x, segunda espécie) decide ProvenNonElementary — ver
  // test_b2_hermite_sqrt_deg34_and_fractional_power. Fator repetido,
  // expoente 1/2 continuam NotInClass.
  check(decide_integral_elementarity(make_pow(make_pow(x, number(3)), rational(-1, 2)), x)
                .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(make_add({make_pow(x, number(3)), number(1)}), rational(1, 2)), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(
                make_pow(make_mul({make_pow(make_add({x, number(-1)}), number(2)), x_plus_1}), rational(-1, 2)), x)
                    .verdict == ElementarityVerdict::NotInClass,
        "C-G02 eliptica: 1/sqrt(x^3), sqrt(x^3+1), 1/sqrt((x-1)^2(x+1)) => NotInClass");
}

// [C-G02 hiperelíptica/Hermite] 1/sqrt(Q) livre de quadrados de grau
// 4 ou 5 (gênero >= 1) => ProvenNonElementary; integrais racionais
// decididas por redução de Hermite => HasElementaryForm. Ver
// docs/C_G02_NON_ELEMENTARY_INTEGRALS.md §11.
void test_b2_hyperelliptic_and_hermite_rational() {
  group("gap_b2_hipereliptica_e_hermite");
  const Expression x = symbol("x");
  auto expect_hyperelliptic = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryHyperelliptic &&
              !integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          label);
  };
  expect_hyperelliptic(make_pow(make_add({make_pow(x, number(4)), number(1)}), rational(-1, 2)),
                       "C-G02 hipereliptica: int(1/sqrt(x^4+1),x) ProvenNonElementary (gênero 1)");
  expect_hyperelliptic(make_pow(make_add({make_pow(x, number(5)), number(1)}), rational(-1, 2)),
                       "C-G02 hipereliptica: int(1/sqrt(x^5+1),x) ProvenNonElementary (gênero 2)");
  expect_hyperelliptic(make_mul({number(2),
                                 make_pow(make_add({make_pow(x, number(4)), number(1)}), rational(-1, 2))}),
                       "C-G02 hipereliptica: int(2/sqrt(x^4+1),x) ProvenNonElementary");
  expect_hyperelliptic(make_pow(make_add({make_pow(x, number(4)), make_mul({number(-1), x})}), rational(-1, 2)),
                       "C-G02 hipereliptica: int(1/sqrt(x^4-x),x) ProvenNonElementary");
  // x/sqrt(x^4+1) saiu daqui: resto puro x com Q par =>
  // HasElementaryForm por u = x^2 (1/2 asinh(x^2)) — ver
  // test_b2_hermite_sqrt_deg34_and_fractional_power. Fator repetido
  // (gênero cai) e expoente 1/2 ficam NotInClass.
  check(decide_integral_elementarity(make_pow(make_pow(x, number(4)), rational(-1, 2)), x)
                .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(make_add({make_pow(x, number(4)), number(1)}), rational(1, 2)), x)
                    .verdict == ElementarityVerdict::NotInClass,
        "C-G02 hipereliptica: 1/sqrt(x^4), sqrt(x^4+1) => NotInClass");
  // (b) Hermite: integrais racionais sempre elementares; a redução
  // fecha (sistema A0*G = S*(U'G - U*G') + A1*G^2) => HasElementaryForm.
  auto expect_elementary = [&](const Expression& integrand, const char* label) {
    check(decide_integral_elementarity(integrand, x).verdict ==
                ElementarityVerdict::HasElementaryForm,
          label);
  };
  expect_elementary(make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1)),
                    "C-G02 Hermite: int(1/(x^2+1),x) HasElementaryForm (arctan)");
  expect_elementary(make_pow(make_add({make_pow(x, number(3)), number(-1)}), number(-1)),
                    "C-G02 Hermite: int(1/(x^3-1),x) HasElementaryForm");
  expect_elementary(make_pow(x, number(-1)),
                    "C-G02 Hermite: int(1/x,x) HasElementaryForm");
  expect_elementary(make_pow(make_add({make_pow(x, number(2)), number(-1)}), number(-1)),
                    "C-G02 Hermite: int(1/(x^2-1),x) HasElementaryForm");
  expect_elementary(make_mul({x, make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
                    "C-G02 Hermite: int(x/(x^2+1),x) HasElementaryForm");
  expect_elementary(make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-2)),
                    "C-G02 Hermite: int(1/(x^2+1)^2,x) HasElementaryForm (fator repetido)");
  expect_elementary(make_pow(x, number(-2)),
                    "C-G02 Hermite: int(1/x^2,x) HasElementaryForm");
  expect_elementary(make_mul({make_add({x, number(1)}),
                              make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
                    "C-G02 Hermite: int((x+1)/(x^2+1),x) HasElementaryForm");
  expect_elementary(make_mul({make_pow(x, number(3)),
                              make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
                    "C-G02 Hermite: int(x^3/(x^2+1),x) HasElementaryForm (parte polinomial x)");
  expect_elementary(make_pow(x, number(-3)),
                    "C-G02 Hermite: int(1/x^3,x) HasElementaryForm");
  expect_elementary(make_mul({make_add({x, number(1)}),
                              make_pow(make_add({make_pow(x, number(2)), number(-1)}), number(-1))}),
                    "C-G02 Hermite: int((x+1)/(x^2-1),x) HasElementaryForm");
  expect_elementary(
      make_pow(make_mul({make_pow(make_add({x, number(-1)}), number(2)), make_add({x, number(1)})}),
               number(-1)),
      "C-G02 Hermite: int(1/((x-1)^2(x+1)),x) HasElementaryForm (G=x-1, S=(x-1)(x+1))");
  expect_elementary(
      make_add({make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1)),
                make_pow(make_add({make_pow(x, number(2)), number(-1)}), number(-1))}),
      "C-G02 Hermite: int(1/(x^2+1)+1/(x^2-1),x) HasElementaryForm");
}

// [C-G02 residual] (a) hiperelíptica grau >= 6 (gênero
// floor((deg-1)/2) >= 2), (b) torre logarítmica log(log(x)) e (c)
// Hermite em extensão quadrática sobre Q(x, sqrt(x^2+1)) — os dois
// casos quadráticos já decidem HasElementaryForm pela linha
// ne_try_sqrt_quadratic (substituição de Euler), que é hit antes do
// Hermite racional / hiperelíptica; aqui se pinna essa via de
// decisão, não um novo solver de Hermite em extensão. Ver
// docs/C_G02_NON_ELEMENTARY_INTEGRALS.md §12.
void test_b2_high_degree_hyperelliptic_log_tower_quadratic() {
  group("gap_b2_grau6_hipereliptica_log_torre_quadratica");
  const Expression x = symbol("x");
  auto expect_high_degree = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryHyperellipticHighDegree &&
              !integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          label);
  };
  // (a) deg 6 => gênero 2; deg 7 => gênero 3; deg 8 => gênero 3.
  expect_high_degree(make_pow(make_add({make_pow(x, number(6)), number(1)}), rational(-1, 2)),
                     "C-G02 grau 6: int(1/sqrt(x^6+1),x) ProvenNonElementary (gênero 2)");
  expect_high_degree(make_pow(make_add({make_pow(x, number(7)), number(1)}), rational(-1, 2)),
                     "C-G02 grau 7: int(1/sqrt(x^7+1),x) ProvenNonElementary (gênero 3)");
  expect_high_degree(make_pow(make_add({make_pow(x, number(8)), number(1)}), rational(-1, 2)),
                     "C-G02 grau 8: int(1/sqrt(x^8+1),x) ProvenNonElementary (gênero 3)");
  expect_high_degree(make_mul({number(2),
                                make_pow(make_add({make_pow(x, number(6)), number(1)}), rational(-1, 2))}),
                     "C-G02 grau 6: int(2/sqrt(x^6+1),x) ProvenNonElementary (coeficiente constante)");
  // Exclusões: coeficiente não constante, fator repetido (gênero
  // cai) e expoente 1/2 ficam NotInClass.
  check(decide_integral_elementarity(
                make_mul({x, make_pow(make_add({make_pow(x, number(6)), number(1)}), rational(-1, 2))}), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(make_pow(x, number(6)), rational(-1, 2)), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(make_add({make_pow(x, number(6)), number(1)}), rational(1, 2)), x)
                    .verdict == ElementarityVerdict::NotInClass,
        "C-G02 grau 6: x/sqrt(x^6+1), 1/sqrt(x^6), sqrt(x^6+1) => NotInClass");
  // (b) log(log(x)): por partes a li(x); só coeficiente constante.
  const Expression log_log_x = fn1(FnKind::Log, fn1(FnKind::Log, x));
  auto expect_log_tower = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryLogLogTower &&
              !integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          label);
  };
  expect_log_tower(log_log_x, "C-G02 torre log: int(log(log(x)),x) ProvenNonElementary");
  expect_log_tower(make_mul({number(2), log_log_x}),
                   "C-G02 torre log: int(2*log(log(x)),x) ProvenNonElementary (constante)");
  check(decide_integral_elementarity(make_mul({x, log_log_x}), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(
                fn1(FnKind::Log, fn1(FnKind::Log, fn1(FnKind::Log, x))), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(
                fn1(FnKind::Log, fn1(FnKind::Log, make_add({x, number(1)}))), x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(log_log_x, number(2)), x).verdict ==
                ElementarityVerdict::NotInClass,
        "C-G02 torre log: x*log(log(x)), log(log(log(x))), log(log(x+1)), log(log(x))^2 => NotInClass");
  // (c) Quadrática: 1/sqrt(x^2+1) e x/sqrt(x^2+1) decidem
  // HasElementaryForm via ne_try_sqrt_quadratic (Euler) — e
  // integrate() também resolve as duas (primitiva publicada).
  const Expression inv_sqrt_quad = make_pow(make_add({make_pow(x, number(2)), number(1)}), rational(-1, 2));
  check(decide_integral_elementarity(inv_sqrt_quad, x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            integrate(inv_sqrt_quad, x).resolved(),
        "C-G02 quadratica: int(1/sqrt(x^2+1),x) HasElementaryForm via Euler (e integrate() resolve)");
  check(decide_integral_elementarity(make_mul({x, inv_sqrt_quad}), x).verdict ==
                ElementarityVerdict::HasElementaryForm &&
            integrate(make_mul({x, inv_sqrt_quad}), x).resolved(),
        "C-G02 quadratica: int(x/sqrt(x^2+1),x) HasElementaryForm via Euler (e integrate() resolve)");
}

// [C-G02 Hermite em extensão / potências fracionárias] R/sqrt(Q),
// Q livre de quadrados de grau 3 ou 4 (redução de grau por (U*y)')
// e Q^(-1/3) / Q^(-1/4) com deg >= 3 e coeficiente constante.
// Ver docs/C_G02_NON_ELEMENTARY_INTEGRALS.md §13.
void test_b2_hermite_sqrt_deg34_and_fractional_power() {
  group("gap_b2_hermite_extensao_e_potencia_frac");
  const Expression x = symbol("x");
  const Expression cubic = make_add({make_pow(x, number(3)), number(1)});   // x^3+1
  const Expression quartic = make_add({make_pow(x, number(4)), number(1)});  // x^4+1
  auto expect_hermite_proven = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryHermiteSqrt &&
              !integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          label);
  };
  auto expect_elementary = [&](const Expression& integrand, const char* label) {
    check(decide_integral_elementarity(integrand, x).verdict ==
              ElementarityVerdict::HasElementaryForm,
          label);
  };
  // (a) Grau 3: resto a+b*x não nulo => ProvenNonElementary; resto
  // nulo (x^2 reduz com U=2/3) => HasElementaryForm.
  expect_hermite_proven(make_mul({x, make_pow(cubic, rational(-1, 2))}),
                        "C-G02 Hermite: int(x/sqrt(x^3+1),x) ProvenNonElementary (resto x)");
  expect_hermite_proven(make_mul({make_add({make_pow(x, number(2)), number(1)}),
                                  make_pow(cubic, rational(-1, 2))}),
                        "C-G02 Hermite: int((x^2+1)/sqrt(x^3+1),x) ProvenNonElementary (resto 1)");
  expect_elementary(make_mul({make_pow(x, number(2)), make_pow(cubic, rational(-1, 2))}),
                    "C-G02 Hermite: int(x^2/sqrt(x^3+1),x) HasElementaryForm (resto nulo, U=2/3)");
  check(decide_integral_elementarity(make_pow(make_pow(cubic, rational(1, 2)), number(-1)), x)
                .verdict == ElementarityVerdict::ProvenNonElementary &&
            decide_integral_elementarity(make_pow(make_pow(cubic, rational(1, 2)), number(-1)), x).reason ==
                FailureDetail::NonElementaryEllipticCubic,
        "C-G02 Hermite: int(1/sqrt(x^3+1),x) via Pow(Pow(Q,1/2),-1) ProvenNonElementary (elíptica)");
  // (a) Grau 4: resto com a ou c não nulo => ProvenNonElementary;
  // resto nulo => HasElementaryForm; resto puro x com Q par =>
  // HasElementaryForm por u = x^2 (1/2 asinh(x^2)), correção ao pin
  // ingênuo de não-elementaridade (ver §13 do documento).
  expect_hermite_proven(make_mul({make_pow(x, number(2)), make_pow(quartic, rational(-1, 2))}),
                        "C-G02 Hermite: int(x^2/sqrt(x^4+1),x) ProvenNonElementary (resto x^2)");
  expect_hermite_proven(make_mul({make_add({x, number(1)}), make_pow(quartic, rational(-1, 2))}),
                        "C-G02 Hermite: int((1+x)/sqrt(x^4+1),x) ProvenNonElementary (resto 1+x)");
  expect_elementary(make_mul({make_pow(x, number(3)), make_pow(quartic, rational(-1, 2))}),
                    "C-G02 Hermite: int(x^3/sqrt(x^4+1),x) HasElementaryForm (resto nulo)");
  expect_elementary(make_mul({x, make_pow(quartic, rational(-1, 2))}),
                    "C-G02 Hermite: int(x/sqrt(x^4+1),x) HasElementaryForm (u=x^2, 1/2 asinh(x^2))");
  expect_elementary(make_mul({make_add({make_pow(x, number(3)), x}), make_pow(quartic, rational(-1, 2))}),
                    "C-G02 Hermite: int((x^3+x)/sqrt(x^4+1),x) HasElementaryForm (reduz a x)");
  // (a) Residual: Q não par com resto puro x (terceira espécie),
  // expoente +1/2 e deg >= 5 com R não constante => NotInClass.
  const Expression quartic_odd = make_add({make_pow(x, number(4)), make_pow(x, number(3)), number(1)});
  check(decide_integral_elementarity(make_mul({x, make_pow(quartic_odd, rational(-1, 2))}), x)
                .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(cubic, rational(1, 2)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_mul({x, make_pow(make_add({make_pow(x, number(6)), number(1)}),
                                                                rational(-1, 2))}),
                                          x)
                    .verdict == ElementarityVerdict::NotInClass,
        "C-G02 Hermite residual: x/sqrt(x^4+x^3+1), sqrt(x^3+1), x/sqrt(x^6+1) => NotInClass");
  // Pin quadrática pré-existente (Euler), contraste de grau.
  expect_elementary(make_pow(make_add({make_pow(x, number(2)), number(1)}), rational(-1, 2)),
                    "C-G02 Hermite: int(1/sqrt(x^2+1),x) HasElementaryForm (Euler, pré-existente)");
  // (b) Potências fracionárias Q^(-1/q), q = 3 ou 4, deg >= 3,
  // coeficiente constante: gênero >= 1 => ProvenNonElementary.
  auto expect_fractional = [&](const Expression& integrand, const char* label) {
    const IntegralElementarityDecision decision = decide_integral_elementarity(integrand, x);
    const IntegrationResult integrated = integrate(integrand, x);
    check(decision.verdict == ElementarityVerdict::ProvenNonElementary &&
              decision.reason == FailureDetail::NonElementaryFractionalPower &&
              !integrated.resolved() && integrated.value.is_null() &&
              integrated.status == IntegrationStatus::Unevaluated,
          label);
  };
  expect_fractional(make_pow(cubic, rational(-1, 3)),
                    "C-G02 frac: int(1/cbrt(x^3+1),x) ProvenNonElementary (q=3, deg 3)");
  expect_fractional(make_mul({number(2), make_pow(cubic, rational(-1, 3))}),
                    "C-G02 frac: int(2/cbrt(x^3+1),x) ProvenNonElementary (constante)");
  expect_fractional(make_pow(quartic, rational(-1, 3)),
                    "C-G02 frac: int(1/(x^4+1)^(1/3),x) ProvenNonElementary (q=3, deg 4, holomorfo)");
  expect_fractional(make_pow(cubic, rational(-1, 4)),
                    "C-G02 frac: int(1/(x^3+1)^(1/4),x) ProvenNonElementary (q=4, deg 3, polo ordem 2)");
  expect_fractional(make_pow(quartic, rational(-1, 4)),
                    "C-G02 frac: int(1/(x^4+1)^(1/4),x) ProvenNonElementary (q=4, deg 4, resíduos ±i)");
  expect_fractional(make_pow(make_add({make_pow(x, number(5)), number(1)}), rational(-1, 3)),
                    "C-G02 frac: int(1/(x^5+1)^(1/3),x) ProvenNonElementary (q=3, deg 5)");
  expect_fractional(make_pow(make_add({make_pow(x, number(3)), x}), rational(-1, 3)),
                    "C-G02 frac: int(1/cbrt(x^3+x),x) ProvenNonElementary (livre de quadrados)");
  expect_fractional(make_pow(make_pow(cubic, rational(1, 3)), number(-1)),
                    "C-G02 frac: int(1/cbrt(x^3+1),x) via Pow(Pow(Q,1/3),-1) ProvenNonElementary");
  // (b) Residual: R não constante, p != -1, q >= 5, deg < 3, fator
  // repetido ou expoente +1/q => NotInClass.
  check(decide_integral_elementarity(make_mul({x, make_pow(cubic, rational(-1, 3))}), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(cubic, rational(-2, 3)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(cubic, rational(-1, 5)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(make_add({make_pow(x, number(2)), number(1)}),
                                                  rational(-1, 3)),
                                          x)
                    .verdict == ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(make_pow(x, number(3)), rational(-1, 3)), x).verdict ==
                ElementarityVerdict::NotInClass &&
            decide_integral_elementarity(make_pow(cubic, rational(1, 3)), x).verdict ==
                ElementarityVerdict::NotInClass,
        "C-G02 frac residual: x/cbrt(x^3+1), (x^3+1)^(-2/3), (x^3+1)^(-1/5), 1/cbrt(x^2+1), 1/cbrt(x^3), cbrt(x^3+1) => NotInClass");
}

void test_b3_transcendental_frontier() {
  group("gap_b3_transcendental");
  const Expression x = symbol("x");
  // [C-G03] exp(sin x) == exp(sin 1): reduziria a sin(x) = sin(1) + 2πik,
  // cuja inversa circular não tem forma fechada em k => recusa NOMEADA
  // (SolveRefusal::ExpTrigNoClosedForm / "exp_trig_no_closed_form"), sem
  // soluções publicadas. Sob Complex o desfecho era NotSupported com
  // refusal == None (recusa sem nome); sob Real o fallback de raízes
  // verificadas publicava só x=1 (status Unknown) e reduce_equations o
  // promovia a Complete x==1 — incompleto e unsound (faltam π−1+2πk e
  // 1+2πk). A porta exp/trig agora recusa com nome nos dois domínios.
  const SolutionSet exp_sin = solve(
      {cond_equal(exp(fn1(FnKind::Sin, x)), exp(fn1(FnKind::Sin, number(1))))}, {x});
  check(exp_sin.empty() && exp_sin.failure == FailureKind::NotSupported &&
            exp_sin.refusal == SolveRefusal::ExpTrigNoClosedForm &&
            std::string(solve_refusal_name(exp_sin.refusal)) == "exp_trig_no_closed_form" &&
            !exp_sin.proven_empty(),
        "[C-G03] exp(sin(x))==exp(sin(1)): recusa nomeada ExpTrigNoClosedForm, sem soluções");
  SolveOptions real_exp_sin;
  real_exp_sin.domain = SolveDomain::Real;
  const SolutionSet exp_sin_real = solve(
      {cond_equal(exp(fn1(FnKind::Sin, x)), exp(fn1(FnKind::Sin, number(1))))}, {x}, {},
      real_exp_sin);
  check(exp_sin_real.empty() && exp_sin_real.failure == FailureKind::NotSupported &&
            exp_sin_real.refusal == SolveRefusal::ExpTrigNoClosedForm &&
            solve_one({cond_equal(exp(fn1(FnKind::Sin, x)),
                                 exp(fn1(FnKind::Sin, number(1))))},
                      x, {}, real_exp_sin)
                .refusal == SolveRefusal::ExpTrigNoClosedForm,
        "[C-G03] exp(sin(x))==exp(sin(1)) sob Real: recusa nomeada, sem o x=1 parcial");
  const ReductionResult exp_sin_reduce =
      reduce_equations({cond_equal(exp(fn1(FnKind::Sin, x)), exp(fn1(FnKind::Sin, number(1))))},
                       {x}, {}, real_exp_sin);
  check(exp_sin_reduce.failure == FailureKind::NotSupported && !exp_sin_reduce.resolved(),
        "[C-G03] reduce(exp(sin(x))==exp(sin(1))) sob Real: falha espelhada, sem Complete x==1");
  // log(x+1) == c simbólico sob Complexo (domínio padrão): recusa tipada.
  const SolutionSet log_symbolic =
      solve({cond_equal(fn1(FnKind::Log, make_add({x, number(1)})), symbol("c"))}, {x});
  check(log_symbolic.empty() && log_symbolic.failure == FailureKind::NotSupported,
        "log(x+1)==c simbólico (Complex): recusa NotSupported");
  // [C-G03] log(x+1) == c sob Real: x = exp(c) − 1 sob real(c) ∧ positive(x+1)
  // publicados no conjunto (log principal real).
  SolveOptions real_log;
  real_log.domain = SolveDomain::Real;
  const SolutionSet log_real = solve(
      {cond_equal(fn1(FnKind::Log, make_add({x, number(1)})), symbol("c"))}, {x}, {}, real_log);
  check(log_real.size() == 1 && log_real.failure == FailureKind::None &&
            log_real.conditions.size() == 2 &&
            equivalent(simplify(log_real.solutions.front()[0].to), exp(symbol("c")) - number(1)),
        "C-G03: log(x+1)==c sob Real => exp(c)-1 com 2 condições publicadas");
  // sin(x²)==0 sob Complexo (domínio padrão): parcial honesto — só x=0, Unknown.
  const SolutionSet sin_sq = solve({cond_equal(fn1(FnKind::Sin, make_pow(x, number(2))), number(0))},
                                   {x});
  check(sin_sq.status == SolveStatus::Unknown && sin_sq.size() == 1 &&
            sin_sq.failure == FailureKind::None,
        "sin(x²)==0 (Complex): parcial Unknown com só x=0");
  // [C-G03] sin(x²)==0 sob Real: família ±√(kπ), k inteiro >= 0, Complete.
  SolveOptions real_trig;
  real_trig.domain = SolveDomain::Real;
  const SolutionSet sin_sq_real = solve(
      {cond_equal(fn1(FnKind::Sin, make_pow(x, number(2))), number(0))}, {x}, {}, real_trig);
  check(sin_sq_real.status == SolveStatus::Complete && sin_sq_real.size() == 2 &&
            sin_sq_real.failure == FailureKind::None && sin_sq_real.conditions.size() == 2,
        "C-G03: sin(x²)==0 sob Real => família ±√(kπ), Complete, 2 geradores");
  if (sin_sq_real.solutions.size() == 2u && sin_sq_real.solutions[0].size() == 1u &&
      sin_sq_real.solutions[1].size() == 1u) {
    const Expression root = make_pow(make_mul({constant("pi"), symbol("k")}), rational(1, 2));
    check(expr_equal(simplify(sin_sq_real.solutions[0][0].to), simplify(root)) &&
              expr_equal(simplify(sin_sq_real.solutions[1][0].to),
                         simplify(make_mul({number(-1), root}))),
          "C-G03: sin(x²)==0 sob Real => x = +√(πk) e x = −√(πk)");
  }
  // [C-G03] exp(x)==2x+1 sob Real: W₀ e W₋₁ com guarda [-1/e, 0) no conjunto.
  const SolutionSet lam_real = solve(
      {cond_equal(exp(x), make_add({mul({number(2), x}), number(1)}))}, {x}, {}, real_trig);
  check(lam_real.size() == 2 && lam_real.conditions.size() == 2,
        "C-G03: exp(x)==2x+1 sob Real => W₀+W₋₁ guardado (2 condições)");
  if (lam_real.solutions.size() == 2u && lam_real.solutions[0].size() == 1u &&
      lam_real.solutions[1].size() == 1u) {
    // exp(x)=2x+1: w_arg = -(1/2)·e^{-1/2}; x = -W(w_arg) - 1/2, por ramo.
    const Expression w_arg = make_mul({rational(-1, 2), exp(rational(-1, 2))});
    const Expression w0 = make_add(
        {make_mul({number(-1), make_fn(FnKind::LambertW, {w_arg})}), rational(-1, 2)});
    const Expression wm1 = make_add(
        {make_mul({number(-1), make_fn(FnKind::LambertWm1, {w_arg})}), rational(-1, 2)});
    check((expr_equal(simplify(lam_real.solutions[0][0].to), simplify(w0)) &&
               expr_equal(simplify(lam_real.solutions[1][0].to), simplify(wm1))) ||
              (expr_equal(simplify(lam_real.solutions[0][0].to), simplify(wm1)) &&
               expr_equal(simplify(lam_real.solutions[1][0].to), simplify(w0))),
          "C-G03: exp(x)==2x+1 sob Real => -W₀(-e^{-1/2}/2)-1/2 e -W₋₁(-e^{-1/2}/2)-1/2");
  }
  // exp(x³)==exp(1): JÁ RESOLVIDO — família paramétrica por ramos
  // (3 cubos de e^{1+2πik}); pin contra regressão ao gap histórico.
  const SolutionSet exp_cubic =
      solve({cond_equal(exp(make_pow(x, number(3))), exp(number(1)))}, {x});
  // REVIEW(contract)[LIKELY]: exp(x^3)=exp(1) is only checked for Complete/size 3; expected at least one root value/residual pinned, otherwise three wrong roots pass.
  check(exp_cubic.status == SolveStatus::Complete && exp_cubic.size() == 3,
        "exp(x³)==exp(1): Complete com 3 soluções por ramos (gap fechado)");
}

void test_b5_euler_maclaurin_refused() {
  group("gap_b5_euler_maclaurin");
  NSumOptions opt;
  opt.method = SumMethod::EulerMaclaurin;
  const NSumResult em = n_sum(make_pow(rational(1, 2), symbol("k")), symbol("k"), number(0),
                              positive_infinity(), number(1), opt);
  check(em.converged() && em.method_used == SumMethod::EulerMaclaurin &&
            std::string(sum_method_name(SumMethod::EulerMaclaurin)) == "euler-maclaurin" &&
            std::fabs(NumericValue(em.value.value).to_double().value_or(-1.0) - 2.0) <= 1e-9,
        "[C-G04] n_sum EulerMaclaurin explícito: Σ(1/2)^k = 2");
  // Auto sobre a mesma série geométrica publica via outro método — o gap
  // é o método explícito, não a soma.
  const NSumResult auto_sum =
      n_sum(make_pow(rational(1, 2), symbol("k")), symbol("k"), number(0), positive_infinity());
  check(auto_sum.converged() && auto_sum.method_used != SumMethod::EulerMaclaurin,
        "n_sum geométrica em Auto: publica por método efetivo diverso");
}

}  // namespace

// [T-01] trivial_no_constraints (sem restrições, legacy_shape) e fronteiras degeneradas de LP.
void test_b1_trivial_no_constraints_e_degenerado() {
  group("gap_b1_trivial_e_degenerado");
  // Sem restrições e custos não negativos: ótimo trivial 0 (trivial_no_constraints).
  LinearProgram all_pos;
  all_pos.cost = {number(1), number(2)};
  const LpResult pos = linear_programming(all_pos);
  check(!pos.failed() && pos.status == LpStatus::Optimal && equivalent(pos.objective, number(0)),
        "LP sem restrições, custos >= 0: Optimal 0 (trivial_no_constraints)");
  // Custo negativo sem restrições: ilimitado (direção de descida no cone não negativo).
  LinearProgram neg;
  neg.cost = {number(-1)};
  const LpResult unbounded = linear_programming(neg);
  check(!unbounded.failed() && unbounded.status == LpStatus::Unbounded,
        "LP sem restrições, custo -1: Unbounded (trivial_no_constraints)");
  // Degenerado: restrições redundantes duplicadas — ótimo continua 1.
  LinearProgram redundant;
  redundant.cost = {number(1)};
  redundant.constraints = value_of(Matrix::from_rows({{number(1)}, {number(1)}}));
  redundant.rhs = {number(1), number(1)};
  redundant.senses = {ConstraintSense::AtLeast, ConstraintSense::AtLeast};
  const LpResult dup = linear_programming(redundant);
  check(dup.status == LpStatus::Optimal && equivalent(dup.objective, number(1)),
        "LP degenerado (restrição duplicada x>=1): Optimal 1");
  // Degenerado: vértice onde x>=1 e x<=1 se encontram — ótimo 1.
  LinearProgram pinch;
  pinch.cost = {number(1)};
  pinch.constraints = value_of(Matrix::from_rows({{number(1)}, {number(1)}}));
  pinch.rhs = {number(1), number(1)};
  pinch.senses = {ConstraintSense::AtLeast, ConstraintSense::AtMost};
  const LpResult pinch_result = linear_programming(pinch);
  check(pinch_result.status == LpStatus::Optimal && equivalent(pinch_result.objective, number(1)),
        "LP degenerado (x>=1 e x<=1): Optimal 1 (vértice pinçado)");
}

int symmath_suite_gaps_refusals() {
  test_b1_constraints_refused();
  test_b1_trivial_no_constraints_e_degenerado();
  test_b2_non_elementary_refused();
  test_b2_non_elementary_decision();
  test_b2_non_elementary_rational_p_and_multi();
  test_b2_log_and_sqrt_quad_decision();
  test_b2_log_general_tower_elliptic_cubic();
  test_b2_hyperelliptic_and_hermite_rational();
  test_b2_high_degree_hyperelliptic_log_tower_quadratic();
  test_b2_hermite_sqrt_deg34_and_fractional_power();
  test_b3_transcendental_frontier();
  test_b5_euler_maclaurin_refused();
  return report("gaps_refusals OK");
}

SYM_MATH_REGISTER("gaps_refusals", "gaps_refusals", symmath_suite_gaps_refusals)
