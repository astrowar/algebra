// Pins de DOMÍNIO/SINGULARIDADE (OAS-001 bloco B: OAS-07/L1, OAS-09/CE1, OAS-10/CE3, L3).
// Caracterização MEDIDA em evidence/oas_char_probe_out.txt e evidence/oas_char_probe2_out.txt — cada cenário
// registra a matemática e o canal honesto esperado (§20: recusa-correta é resultado esperado).
// Organização §19: tests/ode/domain/. Grupo ctest: ode_adversarial.
#include "../../harness.hpp"
#include "symmath/core/format.hpp"
#include "symmath/solver/ode_exact.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

void suite_ode_oas_domain() {
  // ---- OAS-07 [L1] μ=x²: y'+(2/x)y = x ⇒ y = x²/4 + C/x² — família vale SEM x=0 -------------
  scenario("oas/domain_fator_integrante_zeira", [] {
    OdeSpec spec;                       // ⇔ xy' + 2y = x² (multiplicando por x)
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = number(2) / symbol("x");
    spec.qx = symbol("x");
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] L1 publica com residuo provado: y=(C+x⁴/4)/x²");
    // Domínio: a construção divide por x — condição Nonzero(x) deve viajar com o resultado.
    check(!result.conditions.empty(),
          "[OAS-07] domínio viaja: condições não-vazias acompanham a família (intervalos |x|>0)");
  });

  // ---- OAS-09 [CE1] raiz indicial DUPLA r=1: x²y''−xy'+y=0 ⇒ y=x(C₁+C₂·ln x) ----------------
  scenario("oas/domain_cauchy_euler_raiz_dupla", [] {
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(1), number(-1), number(1)};   // convenção escalar: coeffs[k]·x^k·y^(k)
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE raiz dupla publica: C#1·x + C#2·x·log(x)");
    check(result.constants.size() == 2, "[CONTRACT] duas constantes independentes na raiz dupla");
    // GAP declarado (OAS-09 dimensão Domain): a spelling medida usa log(x) — o ramificação |x|
    // para x<0 NÃO está coberta; ausência declarada > palpite de módulo. Registrado no doc.
  });

  // ---- OAS-10 [CE3] IVP com dados NO ponto onde o líder zera (x=0) ---------------------------
  scenario("oas/domain_ivp_em_ponto_singular", [] {
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(1), number(-1), number(1)};
    // FALSO POSITIVO proibido: publicar família "varrendo" x=0 com dados ali fixados. A rota IVP
    // exige avaliar a família em x=0 — log(0)/divisão ⇒ recusa NOMEADA, jamais valor inventado.
    const SymbolicIvResult iv =
        ode_solve_ivp(spec, {{0, symbol("x"), number(0)}, {1, symbol("x"), number(1)}});
    check(!iv.determined && iv.solution.is_null(),
          "[OAS-10] nada é publicado em ponto singular (ausência ≠ palpite)");
    check(is_failure(iv.failure),
          "[OAS-10] recusacarrega canal nomeado (medição: InvalidArgument — dado fora do domínio "
          "da rota de fixação de constantes)");
  });

  // ---- L3: xy'+2y=x², y(0)=0 — NÃO rejeitar só porque a normalização satura ------------------
  scenario("oas/domain_l3_normalizacao_satura", [] {
    // A EQUAÇÃO sozinha fecha (mesma estrutura de L1 acima): a prova existe.
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = number(2) / symbol("x");
    spec.qx = symbol("x");
    check(ode_solve_exact(spec).failure == FailureKind::None,
          "[L3] a EDO fecha pela rota Linear (premissa: saturação é do IVP, não da equação)");
    // O IVP em x=0 (ponto ONDE p(x)=2/x diverge) é não-clássico: a rota de fixação recusa com
    // canal nomeado — ausente honestly, JAMAIS silêncio nem valor chutado. Aceitação registrada:
    // outcome B da matriz OAS-08 (recusa nomeada legítima; regularização contínua fica follow-up).
    const SymbolicIvResult iv = ode_solve_ivp(spec, {{0, symbol("x"), number(0)}});
    check(!iv.determined && is_failure(iv.failure),
          "[L3/OAS-08] IVP em ponto singular: recusa COM canal (não-silêncio; follow-up registrado "
          "em docs/odo_familias.md — regularização de continuidade adiada)");
  });
}

}  // namespace

int symmath_suite_ode_oas_domain() {
  using namespace symmath::testing;
  suite_ode_oas_domain();
  return report("OK suite ode_oas_domain");
}

SYM_MATH_REGISTER("ode_oas_domain", "ode_adversarial", symmath_suite_ode_oas_domain)