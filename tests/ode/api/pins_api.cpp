// Pins da ENUMERAÇÃO AMPLIADA + separações ortogonais + REGRA DE OURO (spec do dono, bloco C1).
// RED-FIRST: este arquivo NÃO compilava antes da implementação (símbolos inexistentes) — falha de
// link/compilação medida como evidência vermelha antes do commit verde.
// Organização §19 da OAS-001: tests/ode/api/. Grupo ctest: ode_adversarial (binário
// symmath_math_ode_adversarial).
#include "../../harness.hpp"   // harness da casa (dois níveis abaixo de tests/: tests/ode/api/)
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/ode_families.hpp"

#include <cstring>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

void suite_ode_api_enums_body() {
  scenario("ode_api_enum_ordinals_stable", [] {
    // APPEND-ONLY: ordinais dos seis valores HISTÓRICOS não podem mudar (pins de compatibilidade).
    check(static_cast<int>(OdeFamily::Unspecified) == 0, "[API] Unspecified segue ordinal 0");
    check(static_cast<int>(OdeFamily::ExactDifferential) == 1, "[API] ExactDifferential segue ordinal 1");
    check(static_cast<int>(OdeFamily::HomogeneousFirstOrder) == 2,
          "[API] HomogeneousFirstOrder segue ordinal 2");
    check(static_cast<int>(OdeFamily::Bernoulli) == 3, "[API] Bernoulli segue ordinal 3");
    check(static_cast<int>(OdeFamily::PowerSeriesLocal) == 4, "[API] PowerSeriesLocal segue ordinal 4");
    check(static_cast<int>(OdeFamily::LaplaceInitialValue) == 5,
          "[API] LaplaceInitialValue segue ordinal 5");
  });

  scenario("ode_api_family_name_literals", [] {
    // Literais ASCII estáveis (guard strings): históricos intocados, novos presentes e distintos.
    check(std::strcmp(ode_family_name(OdeFamily::Separable), "separable") == 0,
          "[API] literal novo 'separable'");
    check(std::strcmp(ode_family_name(OdeFamily::LinearFirstOrder), "linear-first-order") == 0,
          "[API] literal novo 'linear-first-order'");
    check(std::strcmp(ode_family_name(OdeFamily::Riccati), "riccati") == 0, "[API] 'riccati'");
    check(std::strcmp(ode_family_name(OdeFamily::Clairaut), "clairaut") == 0, "[API] 'clairaut'");
    check(std::strcmp(ode_family_name(OdeFamily::Lagrange), "lagrange") == 0, "[API] 'lagrange'");
    check(std::strcmp(ode_family_name(OdeFamily::Logistic), "logistic") == 0, "[API] 'logistic'");
    check(std::strcmp(ode_family_name(OdeFamily::LinearHigherOrder), "linear-higher-order") == 0,
          "[API] 'linear-higher-order'");
    check(std::strcmp(ode_family_name(OdeFamily::ConstantCoefficients), "constant-coefficients") == 0,
          "[API] 'constant-coefficients'");
    check(std::strcmp(ode_family_name(OdeFamily::VariableCoefficients), "variable-coefficients") == 0,
          "[API] 'variable-coefficients'");
    check(std::strcmp(ode_family_name(OdeFamily::CauchyEuler), "cauchy-euler") == 0,
          "[API] 'cauchy-euler'");
    // Distintividade: nenhum literal novo colide com os históricos nem entre si.
    const char* novos[] = {"separable", "linear-first-order", "riccati", "clairaut", "lagrange",
                           "logistic", "linear-higher-order", "constant-coefficients",
                           "variable-coefficients", "cauchy-euler"};
    bool distintos = true;
    for (int i = 0; i < 10 && distintos; ++i)
      for (int j = i + 1; j < 10; ++j)
        if (std::strcmp(novos[i], novos[j]) == 0) distintos = false;
    check(distintos, "[API] literais novos pairwise-distintos");
  });

  scenario("ode_api_method_problem_names", [] {
    check(std::strcmp(ode_solution_method_name(OdeSolutionMethod::VariationOfParameters),
                      "variation-of-parameters") == 0, "[API] method 'variation-of-parameters'");
    check(std::strcmp(ode_solution_method_name(OdeSolutionMethod::IntegratingFactor),
                      "integrating-factor") == 0, "[API] method 'integrating-factor'");
    check(std::strcmp(ode_solution_method_name(OdeSolutionMethod::LaplaceTransform),
                      "laplace-transform") == 0,
          "[API] semantica Laplace migrada p/ OdeSolutionMethod (spec item 3)");
    check(std::strcmp(ode_problem_type_name(OdeProblemType::InitialValueProblem),
                      "initial-value-problem") == 0, "[API] problem 'initial-value-problem'");
    check(std::strcmp(ode_problem_type_name(OdeProblemType::BoundaryValueProblem),
                      "boundary-value-problem") == 0, "[API] problem 'boundary-value-problem'");
    check(std::strcmp(ode_support_status_name(OdeSupportStatus::Recognized), "recognized") == 0,
          "[API] status 'recognized'");
    check(std::strcmp(ode_support_status_name(OdeSupportStatus::Solved), "solved") == 0,
          "[API] status 'solved'");
  });

  scenario("ode_api_support_status_declared", [] {
    // Regra de ouro: tabela DECLARADA reflete capacidade real, nunca reconhecimento.
    check(ode_family_support_status(OdeFamily::Riccati) == OdeSupportStatus::Recognized,
          "[OURO] Riccati é Recognized na tabela declarada (rota exige yp verificada)");
    check(ode_family_support_status(OdeFamily::Lagrange) == OdeSupportStatus::Unsupported,
          "[OURO] Lagrange sem face ⇒ Unsupported");
    check(ode_family_support_status(OdeFamily::LaplaceInitialValue) == OdeSupportStatus::Solvable,
          "[OURO] LaplaceInitialValue PUBLICOU a fatia de primeira ordem ⇒ Solvable (evolução documentada do pin: C-F18)");
    check(ode_family_support_status(OdeFamily::Separable) == OdeSupportStatus::Solvable,
          "[OURO] Separable tem rota publicada ⇒ Solvable");
    check(ode_family_support_status(OdeFamily::Logistic) == OdeSupportStatus::Solvable,
          "[OURO] Logistic PUBLICOU a face ODO-LOGISTIC ⇒ Solvable (evolução documentada do pin: "
          "era Recognized no commit C1, quando ainda não havia rótulo-canônico próprio)");
    check(ode_family_support_status(OdeFamily::VariableCoefficients) == OdeSupportStatus::Recognized,
          "[OURO] VariableCoefficients genérica: fatias publicadas (SpecialODE/Euler), forma "
          "genérica recusada — Recognized é o resultado legítimo ([ADIADO] registrado)");
    check(ode_family_support_status(OdeFamily::LinearFirstOrder) == OdeSupportStatus::Solvable &&
              ode_family_support_status(OdeFamily::ConstantCoefficients) == OdeSupportStatus::Solvable &&
              ode_family_support_status(OdeFamily::CauchyEuler) == OdeSupportStatus::Solvable,
          "[OURO] rotas provadas da spec (prioridade P1-P5) permanecem Solvable");
  });

  scenario("ode_api_support_status_runtime", [] {
    // Medições INDIVIDUAIS: Riccati sem particular ⇒ Recognized + canal NotSupported.
    OdeSpec riccati_sem_yp;
    riccati_sem_yp.kind = OdeClass::Riccati;
    riccati_sem_yp.coeffs = {number(-1), number(1), number(1)};   // y' = -1 + y + y² (sem yp)
    SymbolicOdeResult r = ode_solve_exact(riccati_sem_yp);
    check(r.failure == FailureKind::NotSupported, "[OURO] Riccati sem yp recusa NotSupported");
    check(ode_support_status(riccati_sem_yp, r) == OdeSupportStatus::Recognized,
          "[OURO] Riccati sem yp reporta Recognized (forma reconhecida ≠ resolvida)");

    // Verde medido: Riccati COM yp ⇒ Solved (residuo provado zero pela rota publicada).
    OdeSpec riccati_com_yp;
    riccati_com_yp.kind = OdeClass::Riccati;
    Expression x = symbol("x");
    riccati_com_yp.coeffs = {number(-1), number(0), number(2) / pow(x, 2)};   // RIC03
    riccati_com_yp.particular = x;
    SymbolicOdeResult ok = ode_solve_exact(riccati_com_yp);
    check(ok.failure == FailureKind::None && ok.residual_verified,
          "[OURO] RIC03 publica com residuo verificado (premissa da medição)");
    check(ode_support_status(riccati_com_yp, ok) == OdeSupportStatus::Solved,
          "[OURO] chamada com prova ⇒ Solved");

    // Malformada ⇒ Unsupported mesmo com classe pedida (nem a forma foi aceita).
    OdeSpec malformado;
    malformado.kind = OdeClass::Riccati;   // sem coeffs: InvalidArgument esperado
    SymbolicOdeResult m = ode_solve_exact(malformado);
    check(ode_support_status(malformado, m) == OdeSupportStatus::Unsupported,
          "[OURO] entrada malformada ⇒ Unsupported");
  });

  scenario("ode_api_class_family_equivalences", [] {
    check(ode_family_of_class(OdeClass::FirstOrderLinear) == OdeFamily::LinearFirstOrder,
          "[API] FirstOrderLinear ⇔ LinearFirstOrder");
    check(ode_family_of_class(OdeClass::Separable) == OdeFamily::Separable, "[API] Separable⇔Separable");
    check(ode_family_of_class(OdeClass::Autonomous) == OdeFamily::Separable,
          "[API] Autonomous roteia por Separable");
    check(ode_family_of_class(OdeClass::DirectIntegrate) == OdeFamily::Unspecified,
          "[API] DirectIntegrate sem família direta ⇒ Unspecified (ausência declarada)");
  });
}

}  // namespace

int symmath_suite_ode_api_enums() {
  using namespace symmath::testing;
  suite_ode_api_enums_body();
  return report("OK suite ode_api_enums");
}

SYM_MATH_REGISTER("ode_api_enums", "ode_adversarial", symmath_suite_ode_api_enums)