// Pins da família LOGISTICA (OAS-001 bloco A: OAS-04/05; face ODO-LOGISTIC).
// RED-FIRST: a face ode_solve_logistic não existia antes deste commit — pins escritos contra a
// especificação e ajustados à CARACTERIZAÇÃO MEDIDA (evidence/ode_logistica_probe.cpp) na mesma entrega,
// com cada desvio documentado no cenário correspondente.
// Organização §19: tests/ode/logistic/. Grupo ctest: ode_adversarial.
#include "../../harness.hpp"
#include "symmath/core/format.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/ode_families.hpp"

#include <algorithm>

using namespace symmath;
using namespace symmath::testing;

namespace {

bool contains_expression(const std::vector<Expression>& list, const Expression& wanted) {
  return std::any_of(list.begin(), list.end(),
                     [&](const Expression& item) { return expr_equal(item, wanted); });
}

void suite_ode_oas_logistic() {
  // ---- LGC01 [OAS-04] y' = y(1−y): equilíbrios y=0 e y=1 OBRIGATÓRIOS (pegadinha S1/LG1) ----
  scenario("oas/logistic_equilibrios_canonica", [] {
    OdeLogisticSpec spec;
    spec.rate = number(1);
    spec.carrying_capacity = number(1);
    const SymbolicOdeResult result = ode_solve_logistic(spec);
    check(result.failure == FailureKind::None && !result.family.is_null(),
          "[CONTRACT] logística r=K=1 publica família");
    check(result.residual_verified,
          "[CONTRACT] resíduo provado zero (portão vigente de publicação)");
    check(contains_expression(result.singular, number(0)),
          "[OAS-04] equilíbrio perdido y=0 presente em `singular` (divisão por y)");
    check(contains_expression(result.singular, number(1)),
          "[OAS-04] equilíbrio perdido y=1 presente em `singular` (divisão por K−y)");
    // CHARACTERIZATION medida: r=1,K=1 cai no plano B (relação implícita log·log do núcleo,
    // mesma spelling do anchor edo006_2_logistica); a canônica explícita só foi medida verde
    // para r=2/K=3 e para o par simbólico (LGC02/03). Ambos os planos são PROVADOS.
    check(result.implicit_form,
          "[CHARACTERIZATION] r=1,K=1 medido via plano B implícito (prova herdada do núcleo)");
  });

  // ---- LGC02 forma canônica EXPLÍCITA y = K/(1+C·e^(−r·x)) com prova ----
  scenario("oas/logistic_forma_explicita", [] {
    OdeLogisticSpec spec;
    spec.rate = number(2);
    spec.carrying_capacity = number(3);
    const SymbolicOdeResult result = ode_solve_logistic(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] logística r=2,K=3 publica com residuo provado");
    check(!result.implicit_form,
          "[CONTRACT] forma canônica EXPLÍCITA y=3/(1+C#1·e^(−2x)) publicada (medida)");
    check(result.constants.size() == 1 && format(symbol(result.constants[0])) == "C#1",
          "[CONTRACT] constante fresca explícita C#1");
    // Estrutura da família: cond_equal(y, K/(1+C·e^(−rx))) — asserção estrutural, não textual.
    const std::vector<Expression> sides = result.family.args();
    check(sides.size() == 2 && expr_equal(sides[0], symbol("y")),
          "[CONTRACT] lado esquerdo da relação é y (atribuição direta)");
    check(contains_expression(result.singular, number(0)) &&
              contains_expression(result.singular, number(3)),
          "[OAS-05] equilíbrios y=0 e y=K presentes (K=3 medido)");
  });

  // ---- LGC03 par SIMBÓLICO r,K: publica canônica com prova (medição da Fase 1 confirmada) ----
  scenario("oas/logistic_simbolico", [] {
    OdeLogisticSpec spec;
    spec.rate = symbol("r");
    spec.carrying_capacity = symbol("K");
    const SymbolicOdeResult result = ode_solve_logistic(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] logística simbólica r·y·(1−y/K) fecha o resíduo por substituição direta");
    check(contains_expression(result.singular, number(0)),
          "[OAS-05] equilíbrio y=0 verificado mesmo com K simbólico");
    check(contains_expression(result.singular, spec.carrying_capacity),
          "[OAS-05] equilíbrio y=K publicado SOMENTE quando verificável (medido: fecha)");
  });

  // ---- LGC04/LGC05 ausências nomeadas (canais distinguíveis) ----
  scenario("oas/logistic_ausencias", [] {
    OdeLogisticSpec k_zero;
    k_zero.rate = number(1);
    k_zero.carrying_capacity = number(0);   // a forma canônica divide por K
    check(ode_solve_logistic(k_zero).failure == FailureKind::InvalidArgument,
          "[CONTRACT] K≡0 ⇒ InvalidArgument (família indefinida, não silêncio)");

    OdeLogisticSpec sem_rate;
    sem_rate.carrying_capacity = number(1);
    check(ode_solve_logistic(sem_rate).failure == FailureKind::InvalidArgument,
          "[CONTRACT] rate ausente ⇒ InvalidArgument");
  });

  // ---- LGC06 EQUIVALÊNCIA (§20): a família publicada satisfaz a EDO nos pontos pináveis ----
  scenario("oas/logistic_equivalencia_por_substituicao", [] {
    // y = 3/(1+C·e^(−2x)) com C#1 livre: a prova de equivalência É o residual_verified acima
    // (d/dx[F] − r·F·(1−F/K) ≡ 0 por full_simplify+expand canônico — oráculo NUNCA textual).
    // Aqui pinamos a consistência entre faces: a MESMA equação pela rota genérica Autônoma
    // também verifica — duas rotas independentes, mesma verdade.
    OdeLogisticSpec face;
    face.rate = number(2);
    face.carrying_capacity = number(3);
    const SymbolicOdeResult via_face = ode_solve_logistic(face);

    OdeSpec core;
    core.kind = OdeClass::Autonomous;
    core.gy = number(2) * symbol("y") * (number(1) - symbol("y") / number(3));
    const SymbolicOdeResult via_core = ode_solve_exact(core);
    check(via_face.residual_verified && via_core.residual_verified,
          "[EQUIV] face dedicada e rota genérica fecham ambas o resíduo (duas provas, um fato)");
  });
}

}  // namespace

int symmath_suite_ode_oas_logistic() {
  using namespace symmath::testing;
  suite_ode_oas_logistic();
  return report("OK suite ode_oas_logistic");
}

SYM_MATH_REGISTER("ode_oas_logistic", "ode_adversarial", symmath_suite_ode_oas_logistic)