// Pins de FALSOS POSITIVOS (§17 da spec OAS-001 do dono): formas que DEVEM SER RECUSADAS com canal
// nomeado — nunca classificadas/publicadas errado. Recusa-correta É resultado esperado (§20).
// Organização §19: tests/ode/classification/negative/. Grupo ctest: ode_adversarial.
#include "../../../harness.hpp"   // harness da casa (tests/ode/classification/negative/)
#include "symmath/solver/ode_exact.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

void suite_ode_oas_negative() {
  // ---- OAS-39/40: EDOs NÃO-lineares de 2ª ordem não têm face publicada ----------------------
  // y''+x·y²=0 e y''+sin(y)=0 não são encodeáveis nas formas estruturadas da casa — a superfície
  // tipada as recusa na entrada; o pin prova que NENHUMA forma parecida publica família.
  scenario("oas/negativo_naolinear_sem_face", [] {
    OdeSpec spec;                       // kind Unspecified sem campos direcionáveis
    spec.kind = OdeClass::Unspecified;
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::NotSupported && result.family.is_null(),
          "[OAS-39/40] Unspecified sem forma reconhecida ⇒ recusa nomeada, nada publicado");
    check(ode_support_status(spec, result) == OdeSupportStatus::Unsupported,
          "[OURO] nem a forma foi aceita ⇒ Unsupported");
  });

  // ---- OAS-21: Canal DISTINGUÍVEL — malformado (InvalidArgument) vs fora-da-classe -----------
  scenario("oas/negativo_canais_distinguiveis", [] {
    OdeSpec malformado;                 // Riccati exige exatamente 3 coeficientes
    malformado.kind = OdeClass::Riccati;
    malformado.coeffs = {number(1), number(1)};
    check(ode_solve_exact(malformado).failure == FailureKind::InvalidArgument,
          "[CONTRACT] entrada malformada ⇒ InvalidArgument");

    OdeSpec sem_face;                   // Lagrange: classe DECLARADA sem face publicada
    sem_face.kind = OdeClass::Lagrange;
    const SymbolicOdeResult r = ode_solve_exact(sem_face);
    check(r.failure == FailureKind::NotSupported,
          "[CONTRACT] classe sem face ⇒ NotSupported nomeado (canal distinto do malformado)");
    check(ode_support_status(sem_face, r) == OdeSupportStatus::Recognized,
          "[OURO] classe reconhecida como forma, capacidade ausente ⇒ Recognized");
  });

  // ---- ConstantCoefficients com líder não-racional: fora da classe contratual ---------------
  scenario("oas/negativo_coeficiente_nao_racional", [] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(1), symbol("k"), number(1)};   // k simbólico livre: não é Q
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(is_failure(result.failure) && result.family.is_null(),
          "[CONTRACT] coeficiente fora de Q não publica família da rota ConstantCoefficients");
    // Nota: parametricamente este caso tem ROTAS próprias (ParametricCoefficients/SpecialODE) —
    // a recusa aqui é da rota pedida, não da equação (multi-classificação legal, §16).
  });
}

}  // namespace

int symmath_suite_ode_oas_negative() {
  using namespace symmath::testing;
  suite_ode_oas_negative();
  return report("OK suite ode_oas_negative");
}

SYM_MATH_REGISTER("ode_oas_negative", "ode_adversarial", symmath_suite_ode_oas_negative)