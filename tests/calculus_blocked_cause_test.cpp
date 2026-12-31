// calculus_blocked_cause — [ONDA-1/LIB itens 1+3] pins RED-first do motivo tipado de
// componentes bloqueados + recusa nomeada da ordem do DiffVar. RED medido ANTES do fix em
// evidence/onda1_red_measure.txt (probe evidence/onda1_probe_red.cpp): grad(abs)/grad(floor)/jac/hess/div
// publicavam kind=not-supported com reason NULLPTRA (a borda cai em <not-supported> genérico —
// characterization pin do irmão ui em ui/docs/grammar.md); ordens 1/2, -2 e simbólica em DiffVar
// sumiam em ausência silenciosa ou LANÇAVAM domain_error; o literal diff_order_not_positive_int
// NÃO existia na norma pública.
//
// Decisões pinadas aqui:
//   * canal ComponentBlockCause é TIPADO SEM LITERAL NOVO (molde hessian_certainty_name):
//     failure/reason das ausências gerais permanecem INTACTOS — trava [OAD-103] (Calculus×
//     NotSupported = zero literais) varrida na suíte, linha a linha da matriz;
//   * DiffVar.order fora do domínio (negativa/fracionária/simbólica/nula) vira recusa NOMEADA
//     'diff_order_not_positive_int' (Calculus×InvalidArgument) nas portas multivariadas — zero
//     permanece identidade legítima ∂⁰f=f e as portas escalares mantêm o reject() original;
//   * determinismo (C1) e caminho feliz byte-a-byte (goldens vigentes intactos).
#include "harness.hpp"

#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/vector_ops.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/failure.hpp>
#include <symmath/core/failure_matrix.hpp>

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }

bool lit_eq(FailureDetail reason, FailureDetail expected) {
  return reason == expected;
}

static int symmath_suite_calculus_blocked_cause() {

  scenario("oad103_zero_literal_calculus_not_supported", [] {
  // A TRAVA [OAD-103] PERMANECE INTACTA por construção desta onda: nenhuma linha da norma com
  // par Calculus×NotSupported carrega literal — o motivo tipado viaja por enum de diagnóstico,
  // jamais por esta tabela (varredura completa, não amostral).
  std::size_t violated = 0;
  for_each_failure_matrix_entry([&violated](const FailureMatrixEntry& entry) {
    if (entry.family == FailureFamily::Calculus && entry.kind == FailureKind::NotSupported &&
        entry.reason != FailureDetail::None)
      ++violated;
  });
  check(violated == 0, "[OAD-103] Calculus×NotSupported permanece CANAL TIPADO com zero literais");
  });

  scenario("causa_abs_sem_hipotesese", [] {
  const Expression x = X(), y = Y();
  const std::vector<DiffVar> xy{diff_var(x), diff_var(y)};
  GradientResult r = gradient(make_fn(FnKind::Abs, {make_mul({x, y})}), xy);
  check(r.blocked_at.value_or(99) == 0, "grad(|x·y|) sem hipótese bloqueia no índice 0 (contrato vigente)");
  check(r.failure == FailureKind::NotSupported,
        "ausência geral das regras continua NotSupported — kind do par normatizado INTACTO");
  check(r.reason == FailureDetail::None,
        "reason segue nullptr: OAD-103 — o motivo NÃO nasceu literal novo na norma");
  check(r.block_cause == ComponentBlockCause::SignHypothesisUndeclared,
        "motivo tipado append-only: |u| sem nonzero/positive declarado ⇒ SignHypothesisUndeclared");
  check(std::string(component_block_cause_name(r.block_cause)) == "sign_hypothesis_undeclared",
        "component_block_cause_name publica o nome ASCII estável (borda diagnóstica)");
  // jacobian/hessian/hermanas portas propagam o MESMO motivo tipado (canal único)
  JacobianResult j = jacobian(make_fn(FnKind::Abs, {x}), xy);
  check(j.blocked_row.value_or(99) == 0 &&
            j.block_cause == ComponentBlockCause::SignHypothesisUndeclared,
        "jacobian propaga SignHypothesisUndeclared pelo canal tipado");
  VectorFieldOutcome d = divergence(list({make_fn(FnKind::Abs, {x}), y}), xy);
  check(d.failure == FailureKind::NotSupported && d.reason == FailureDetail::None &&
            d.block_cause == ComponentBlockCause::SignHypothesisUndeclared,
        "divergence propaga o mesmo motivo tipado sem literal novo");
  });

  scenario("causa_fora_das_regras", [] {
  const Expression x = X(), y = Y();
  const std::vector<DiffVar> xy{diff_var(x), diff_var(y)};
  // floor: família sem forma derivada no catálogo ([CAT-B] DerivShape::None)
  GradientResult g = gradient(make_fn(FnKind::Floor, {x}), xy);
  check(g.block_cause == ComponentBlockCause::OutsideDerivationRules &&
            g.failure == FailureKind::NotSupported && g.reason == FailureDetail::None,
        "grad(floor) ⇒ OutsideDerivationRules no canal tipado (kind-only intacto)");
  JacobianResult j = jacobian(list({make_fn(FnKind::Floor, {x}), y}), xy);
  check(j.blocked_row.value_or(99) == 0 &&
            j.block_cause == ComponentBlockCause::OutsideDerivationRules,
        "jacobian marca a linha bloqueada com OutsideDerivationRules");
  HessianResult h = hessian(make_add({make_fn(FnKind::Floor, {x}), make_pow(y, number(2))}), xy);
  check(h.failure == FailureKind::NotSupported &&
            h.block_cause == ComponentBlockCause::OutsideDerivationRules,
        "hessian propaga OutsideDerivationRules (bloco antes da prova Schwarz)");
  check(std::string(component_block_cause_name(ComponentBlockCause::Unknown)) == "unknown" &&
            std::string(component_block_cause_name(ComponentBlockCause::OutsideDerivationRules)) ==
                "outside_derivation_rules",
        "nomes de diagnóstico são ASCII estável (molde hessian_certainty_name)");
  check(std::string(component_block_cause_name(static_cast<ComponentBlockCause>(999))) ==
            "unclassified_component_block_cause",
        "component_block_cause_name fora de faixa e distinto de Unknown");
  });

  scenario("ordem_nao_positiva_inteira_recusada", [] {
  const Expression x = X(), y = Y();
  // cada forma malformada de ordem vira a MESMA recusa nomeada (ponto único da norma)
  const std::vector<DiffVar> bad_orders{DiffVar{x, number(-2)},          // negativa (antes LANÇAVA)
                                        DiffVar{x, rational(1, 2)},      // fracionária
                                        DiffVar{x, symbol("n")},         // simbólica
                                        DiffVar{x, Expression()} };      // nula (malformada)
  for (const DiffVar& bad : bad_orders) {
    GradientResult g = gradient(make_pow(x, number(2)), {bad});
    check(!g.complete() && g.failure == FailureKind::InvalidArgument &&
              lit_eq(g.reason, FailureDetail::DiffOrderNotPositiveInt),
          "DiffVar de ordem inválida ⇒ recusa NOMEADA diff_order_not_positive_int (grad)");
    const FailureMatrixEntry* entry = failure_matrix_lookup(g.reason);
    check(entry != nullptr && entry->family == FailureFamily::Calculus &&
              entry->kind == FailureKind::InvalidArgument,
          "literal observado está na norma com o MESMO kind (paridade runtime↔norma)");
    JacobianResult j = jacobian(make_pow(x, number(2)), {bad});
    check(j.failure == FailureKind::InvalidArgument &&
              lit_eq(j.reason, FailureDetail::DiffOrderNotPositiveInt),
          "mesma recusa pela porta jacobian (corpo compartilhado único)");
    HessianResult h = hessian(make_pow(x, number(2)), {bad});
    check(h.failure == FailureKind::InvalidArgument &&
              lit_eq(h.reason, FailureDetail::DiffOrderNotPositiveInt),
          "mesma recusa pela porta hessian");
  }
  // ORDEM ZERO PERMANECE IDENTIDADE LEGÍTIMA (∂⁰f = f — contrato do differentiate escalar)
  GradientResult zero = gradient(make_pow(x, number(2)), {DiffVar{x, number(0)}});
  // REVIEW(contract)[LIKELY]: order-zero gradient -> only complete()+size checked, never components[0]==x^2; expected identity value check (probe shows x^2, so test is weak, not wrong).
  check(zero.complete() && zero.components.size() == 1,
        "ordem zero continua identidade legítima completa (não foi criminalizada pelo literal)");
  });

  scenario("controles_intactos_byte_a_byte", [] {
  const Expression x = X(), y = Y();
  const std::vector<DiffVar> xy{diff_var(x), diff_var(y)};
  // caminho feliz: goldens vigentes do formato canônico INTACTOS (medição pre-wave)
  GradientResult g = gradient(make_mul({make_pow(x, number(2)), y}), xy);
  // REVIEW(contract)[LIKELY]: happy-path gradient -> only components[0] pinned byte-for-byte, components[1] (expected x^2) unchecked; expected check both components.
  check(g.complete(), "caminho feliz segue completo");
  char buffer[64];
  format_into(g.components[0], buffer, sizeof(buffer));
  check(std::string(buffer) == "mul(mul(2,x),y)",
        "golden do gradiente preservado byte-a-byte ('mul(mul(2,x),y)')");
  // controle DIFF-OP: átomo Derivative indeterminável mantém seu canal dedicado
  Expression dy = rebuild(identity_of(CalculusNodeType::Derivative), {y, list({number(1)})});
  GradientResult d = gradient(make_mul({dy, x}), xy);
  check(d.failure == FailureKind::InvalidArgument &&
            lit_eq(d.reason, FailureDetail::DerivativeChainUndetermined) &&
            d.block_cause == ComponentBlockCause::Unknown,
        "canal derivative_chain_undetermined INTACTO; causa estrutural fica Unknown (sem sobreposição)");
  // determinismo C1: mesma chamada ⇒ mesma saída
  GradientResult again = gradient(make_mul({make_pow(x, number(2)), y}), xy);
  char other[64];
  format_into(again.components[0], other, sizeof(other));
  check(std::string(buffer) == std::string(other),
        "determinismo: duas chamadas idênticas ⇒ mesmo formato byte-a-byte");
  });

  return report("motivo tipado de componentes bloqueados + ordem inválida nomeada (itens 1+3)");
}

}  // namespace

SYM_MATH_REGISTER("calculus_blocked_cause", "calculus", symmath_suite_calculus_blocked_cause)