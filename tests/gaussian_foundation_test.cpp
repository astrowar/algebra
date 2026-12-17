// gaussian_foundation_test — família "gaussian".
// PINS RED-first do Lote 0 do plano §5.0 (docs/analise_complex_como_valor.md; lotes 0–2
// autorizados na sessão):
//   Lote 0: find_root com start NÃO-racional RECUSA NOMEADA (hoje a im era descartada em silêncio —
//           probe tmp/cplx_route_probe.cpp R4 mediu point=0/failure=none como se start fosse 0).
// O grupo da fachada GAUSSIANA (Lote 1, core/gaussian_value.hpp) entra no próximo commit deste
// grupo de missão — este arquivo precisa compilar contra a lib SEM o mundo gaussiano ainda.
#include "harness.hpp"

#include "symmath/core/failure_matrix.hpp"
#include "symmath/numeric/roots.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

int symmath_suite_gaussian_foundation() {
  group("lote0_find_root_start_complex_recusa_nomeada");
  {
    // O contrato antigo era silencioso: try_rational().value_or(Rational()) descartava a parte
    // imaginária. Agora: recusa tipada + literal da matriz normativa ANTES de qualquer iteração.
    const Expression quadratic =
        make_add(std::vector<Expression>{make_pow(X(), number(2)), number(1)});
    StartPoint complex_start{X(), complex_number(number(1), number(1))};
    const FindRootResult result = find_root({quadratic}, {complex_start});
    check(result.failure == FailureKind::InvalidArgument,
          "find_root start complexo: failure == InvalidArgument (era: comportamento silencioso)");
    check(result.reason != nullptr, "find_root start complexo: canal reason preenchido");
    // Comparação segura: string_view(nullptr) é UB — no estado RED o motivo pode ser nulo.
    const std::string reason_text = result.reason ? result.reason : "";
    check(reason_text == "find_root_start_not_rational",
          "motivo é o literal canônico da failure_matrix (append-only)");
    check(result.point.empty(), "recusa publica ZERO testemunhas (ausencia != palpite)");
    check(result.status == NumericStatus::GoalNotReached || result.status == NumericStatus::NotConverged,
          "status não alega convergência");
    // Controle: start RACIONAL permanece no caminho antigo (regressão do contrato pinado).
    StartPoint real_start{X(), number(2)};
    const FindRootResult real_ok = find_root({quadratic}, {real_start});
    check(real_ok.reason == nullptr, "start racional: SEM motivo de recusa de entrada");
  }

  group("lote1_failure_matrix_literal_antes_de_src");
  {
    const FailureMatrixEntry* hit = failure_matrix_lookup("find_root_start_not_rational");
    check(hit != nullptr, "literal vive na MATRIZ normativa (regra [B1]: passa por la primeiro)");
    if (hit) {
      check(hit->family == FailureFamily::Numeric && hit->kind == FailureKind::InvalidArgument,
            "matriz declara Numeric/InvalidArgument para o motivo");
    }
  }

  return report("gaussian_foundation");
}

}  // namespace

SYM_MATH_REGISTER("gaussian_foundation", "gaussian", symmath_suite_gaussian_foundation)