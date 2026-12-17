// numeric_result — [NUMERICAL-RESULT/F2] pins do contrato UNIFICADO de resultado numérico
// (especificação do dono §11; adaptação em docs/numeric_architecture_adaptation.md).
//
// Cada pin cobre uma cláusula da spec ou uma arbitragem registrada: absence tipada no lugar de
// zero-mágico, residual nunca fabricado pela ponte, converged() exigindo as três condições juntas,
// reuso dos enums da casa (sem segunda verdade de status) e transporte puro das pontes.
#include "harness.hpp"

#include <symmath/core/expression.hpp>
#include <symmath/numeric/result.hpp>
#include <symmath/numeric/roots.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

void scenario_contrato_e_ausencia() {
  // Default: TUDO ausente — nenhum campo publica valor mágico (§DEC-07=B estendido ao contrato).
  const NumericalResult vazio;
  check(!vazio.value.has_value() && !vazio.residual.has_value(),
        "[F2] default não publica valor nem resíduo (ausência tipada)");
  check(!vazio.trusted_value().has_value(),
        "[F2] trusted_value() do default é nullopt — zero-mágico proibido");
  check(!vazio.converged(),
        "[F2] converged() exige valor + status Converged + sem falha — as três juntas");

  // Um witness CONFIÁVEL converte em resultado convergente quando o status acompanha.
  Approximation raiz;
  raiz.value = Rational(3, 2);
  raiz.error = Rational();               // erro zero
  raiz.bound = BoundKind::Rigorous;      // bisseção racional: PROVADO
  NumericalResult bom;
  bom.value = raiz;
  bom.status = NumericStatus::Converged;
  check(bom.converged() && bom.trusted_value().has_value() && *bom.trusted_value() == Rational(3, 2),
        "[F2] witness Rigorous+Converged publica valor confiável 3/2");

  // Estima SEM prova continua transportável, mas jamais 'converged' sozinho pelo rótulo: o método
  // adaptativo carrega ConvergenceNotVerified como DADO (princípio 4 da spec).
  NumericalResult estimado;
  estimado.value = Approximation{Rational(7, 5), Rational(1, 1000), BoundKind::Estimated};
  estimado.status = NumericStatus::Converged;
  estimado.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  check(estimado.converged() && estimado.warnings.size() == 1,
        "[F2] estimativa viaja com aviso como DADO, nunca mensagem impressa");

  // Failure tipado derruba a leitura de sucesso mesmo com valor presente.
  NumericalResult com_falha = estimado;
  com_falha.failure = FailureKind::ResourceLimit;
  check(!com_falha.converged(),
        "[F2] FailureKind presente barra converged() mesmo com valor e status ok");
}

void scenario_ponte_find_root() {
  // x^2-2=0 com bracket [1,2]: rota RIGOROSA do módulo (sinal trocado + bordas racionais).
  const FindRootResult witness = find_root_bracketed(make_add({pow(X(), number(2)), number(-2)}),
                                                     X(), Rational(1, 2), Rational(2, 1));
  const auto resultados = results_from_find_root(witness);
  check(witness.status == NumericStatus::Converged, "[F2] premissa: bisseção converge no bracket");
  check(!resultados.empty() && resultados.front().trusted_value().has_value(),
        "[F2] ponte transporta o valor RIGOROSO do witness sem recalcular");
  // √2 ≈ 1.4142…: primeira aproximação racional mustra o custo do denominador (D7 visível).
  const Rational valor = *resultados.front().trusted_value();
  check(valor > Rational(14, 10) && valor < Rational(15, 10),
        "[F2] valor da ponte sits em ~1.41 (√2) dentro do erro declarado");
  check(!resultados.front().residual.has_value(),
        "[F2] ponte NUNCA fabrica residual (§11.1: opcional genuíno)");
  for (const NumericalResult& r : resultados)
    check(r.method == NumericalMethod::Unspecified,
          "[F2] ponte não inventa método — Unspecified é a honestidade registrada");
}

void scenario_ponte_roots_ausencia() {
  RootsResult vazio;
  const auto resultados = results_from_roots(vazio);
  check(resultados.empty(),
        "[F2] roots sem testemunho devolvem lista VAZIA — ausência, nunca zero mágico");
}

}  // namespace

static int symmath_suite_numeric_result() {
  std::cout << "SymMath — NUMERICAL-RESULT (contrato unificado §11)\n";
  scenario("contrato_e_ausencia", scenario_contrato_e_ausencia);
  scenario("ponte_find_root", scenario_ponte_find_root);
  scenario("ponte_roots_ausencia", scenario_ponte_roots_ausencia);
  return report("numeric-result valida o contrato unificado");
}

SYM_MATH_REGISTER("numeric_result", "calculus", symmath_suite_numeric_result)