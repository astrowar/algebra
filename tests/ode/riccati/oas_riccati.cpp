// Pins das RICCATI DEGENERADAS (OAS-001 bloco C: OAS-12/R3 + caso-resolvível extra PSY07).
// RED-FIRST: a delegação degenerada não existia antes deste commit — o canal antigo era recusa
// NotSupported "Riccati sem yp" para TODAS as shapes; medições ANTES/DEPOIS em
// evidence/oas_char_probe_out.txt (linhas R3/PSY07/hint-nao-provado).
// Organização §19: tests/ode/riccati/. Grupo ctest: ode_adversarial.
#include "../../harness.hpp"
#include "symmath/core/format.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/ode_families.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

void suite_ode_oas_riccati() {
  // ---- OAS-12 [R3] Riccati DEGENERADA a(x)=q2=0 ⇒ rota Linear PREFERIDA (spec do dono) ----
  scenario("oas/riccati_degenerada_linear", [] {
    OdeSpec spec;                       // y' = 1 + y  (forma Riccati com coef. quadrático nulo)
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(1), number(1), number(0)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && !result.family.is_null(),
          "[CONTRACT] Riccati degenerada q2≡0 publica (rota Linear preferida, R3)");
    check(result.residual_verified,
          "[CONTRACT] resíduo provado zero na EDO ORIGINAL (y'=1+y): y=C·eˣ−1");
    // Regra de ouro na MEDIÇÃO POR CHAMADA: classificação Riccati, resolução REAL — Solved.
    check(ode_support_status(spec, result) == OdeSupportStatus::Solved,
          "[OURO] Riccati reconhecida+resolvida via rota preferida ⇒ status da chamada = Solved");
  });

  // ---- PSY07 Riccati q1≡0 SEM particular: y' = 1 + y² é SEPARÁVEL (caso-resolvível extra) ----
  scenario("oas/riccati_separavel_sem_yp", [] {
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(1), number(0), number(1)};   // y' = 1 + y²
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] y'=1+y² sem yp fecha via rota Separável herdada (arctan)");
    check(result.implicit_form,
          "[CONTRACT] relação implícita arctan(y)=x+C#1 (medida — oráculo NUNCA textual)");
    check(ode_support_status(spec, result) == OdeSupportStatus::Solved,
          "[OURO] chamada publicada com prova ⇒ Solved");
  });

  // ---- OAS-18 (§17 falso positivo): y' = x + y² — forma Riccati SEM yp que NÃO pode publicar ----
  scenario("oas/riccati_falso_positivo_recusado", [] {
    OdeSpec spec;                       // q0=x depende de x: a delegação separável NÃO se aplica
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {symbol("x"), number(0), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::NotSupported && result.family.is_null(),
          "[OAS-18] y'=x+y² é RECUSADO nomeadamente (recusa-correta = resultado esperado §20)");
    check(ode_support_status(spec, result) == OdeSupportStatus::Recognized,
          "[OURO] forma reconhecida, capacidade ausente nesta chamada ⇒ Recognized");
  });

  // ---- hint NÃO-provado mantém o canal legado quando declarado: prova canônica > delegação ----
  scenario("oas/riccati_hint_nao_verificado_legado", [] {
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(1), number(0), number(1)};   // y' = 1 + y²
    spec.particular = number(0);                       // yp=0 NÃO resolve esta equação (resíduo −1)
    const SymbolicOdeResult result = ode_solve_exact(spec);
    // CHARACTERIZATION medida: com hint DECLARADO (mesmo espúrio), a auditoria do hint mantém
    // precedência sobre a delegação separável — ausência ResourceLimit nomeada, nunca chute.
    check(result.failure == FailureKind::ResourceLimit && result.family.is_null(),
          "[CONTRACT]yp não-verificada em shape degenerada continua ResourceLimit (canal legado)");
  });
}

}  // namespace

int symmath_suite_ode_oas_riccati() {
  using namespace symmath::testing;
  suite_ode_oas_riccati();
  return report("OK suite ode_oas_riccati");
}

SYM_MATH_REGISTER("ode_oas_riccati", "ode_adversarial", symmath_suite_ode_oas_riccati)