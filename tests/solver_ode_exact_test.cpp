// Suíte EDO-006 — resolutor SIMBÓLICO de EDOs (src/solver/ode_exact.cpp).
// Metodologia: cada caso é GERADO POR CONSTRUÇÃO (escolhe-se y(x) e deriva-se a EDO), então o
// esperado é exato por derivación; asserções centrais usam o contrato do produto (resíduo zero
// provado, ausência tipada) + checks matemáticos independentes via substitute/differentiate.
// Tolerâncias canônicas do harness: racionais exatos; decimal/trig 1e-10.
#include "harness.hpp"

#include <string>
#include <vector>

#include "symmath/symmath.hpp"
#include "symmath/solver/ode_exact.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

using symmath::Expression;

// Espota constante C#k por valor racional e confere a identidade y' = f pela DERIVAÇÃO exata:
// verificador independente do caminho interno (diff da família espotada vs f).
bool spot_check(const SymbolicOdeResult& res, const Expression& rhs, long long order,
                const std::vector<long long>& values) {
  if (res.constants.size() != values.size()) return false;
  std::vector<symmath::Replacement> repl;
  for (std::size_t i = 0; i < values.size(); ++i)
    repl.push_back({symbol(res.constants[i]), number(values[i])});
  Expression y = symmath::substitute(res.family, repl);
  Expression residual = symmath::full_simplify(
      symmath::differentiate(y, X(), static_cast<long long>(order)) - rhs);
  return symmath::expr_equal(residual, number(0));
}

void edo006_1_dete() {
  group("edo006_1_dete");
  // Por construção: y = x^3/3 + x/2 + 4 ⇒ y''' = x. Esperado exato por derivação.
  OdeSpec spec;
  spec.kind = OdeClass::DirectIntegrate;
  spec.order = 3;
  spec.fx = X();
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(!res.family.is_null() && res.residual_verified, "y'''=x publica familia verificada");
  check(res.status == SolveStatus::Generic, "status conservador Generic (SOLV-002)");
  check(res.constants.size() == 3, "kernel de grau < 3 traz 3 constantes frescas");
  check(spot_check(res, X(), 3, {4, 2, 0}), "espota C=(4,2,0): residuo exato zero em y'''=x");
  check(format(res.family).find("C#") != std::string::npos,
        "constantes impressas com sufixo do gerador da casa (C#k)");
}

void edo006_1_dominio_e_elementar() {
  group("edo006_1_dominio_e_elementar");
  // Pegadinha `y'=1/x`: ln|x|+C tem dominio declarado — a condicao nonzero(x) viaja.
  OdeSpec inv;
  inv.kind = OdeClass::DirectIntegrate;
  inv.fx = number(1) / X();
  const SymbolicOdeResult log_res = symmath::ode_solve_exact(inv);
  check(!log_res.family.is_null() && log_res.residual_verified, "y'=1/x resolve via log(x)+C");
  // O oraculo guarda o sujeito na forma canonica (add(x,0)); comparamos pos-canonizacao.
  bool nonzero_x = false;
  for (const auto& item : log_res.conditions.items())
    nonzero_x |= item.kind == PredicateKind::Nonzero &&
                 expr_equal(full_simplify(item.subject), X());
  check(nonzero_x, "dominio nonzero(x) VIAJA com o resultado");

  // Ordem 1 elemental: y'=6 ⇒ 6x+C#1 (esperado por construcao: d/dx(6x)=6).
  OdeSpec linear_src;
  linear_src.kind = OdeClass::DirectIntegrate;
  linear_src.fx = number(6);
  const SymbolicOdeResult lin = symmath::ode_solve_exact(linear_src);
  check(symmath::expr_equal(lin.family, make_add({mul({number(6), X()}),
                                                  symbol(lin.constants[0])})),
        "y'=6 devolve exatamente 6x + C#1");
  check(spot_check(lin, number(6), 1, {-7}), "espota C=-7: (6x-7)'=6 exato");
}

void edo006_1_fronteiras() {
  group("edo006_1_fronteiras");
  // Fronteira: ordem 0 e rhs ausente sao InvalidArgument estruturado.
  OdeSpec bad_order;
  bad_order.kind = OdeClass::DirectIntegrate;
  bad_order.order = 0;
  bad_order.fx = X();
  check(symmath::ode_solve_exact(bad_order).failure == FailureKind::InvalidArgument,
        "ordem 0 vira InvalidArgument nomeado");
  OdeSpec no_rhs;
  no_rhs.kind = OdeClass::DirectIntegrate;
  check(symmath::ode_solve_exact(no_rhs).failure == FailureKind::InvalidArgument,
        "rhs ausente vira InvalidArgument nomeado");

  // Unspecified detecta a forma inequivoca y'=f(x); classe ainda nao landeada recusa.
  OdeSpec auto_spec;
  auto_spec.fx = number(2) * X();
  const SymbolicOdeResult auto_res = symmath::ode_solve_exact(auto_spec);
  check(!auto_res.family.is_null() && auto_res.residual_verified,
        "Unspecified detecta y'=2x como integracao direta");
  OdeSpec separable_not_ready;
  separable_not_ready.kind = OdeClass::Separable;
  separable_not_ready.fx = X();
  separable_not_ready.gy = symbol("y");
  check(symmath::ode_solve_exact(separable_not_ready).failure == FailureKind::NotSupported,
        "classe Separable ainda nao implementada devolve NotSupported honesto");
  check(std::string(symmath::ode_class_name(OdeClass::DirectIntegrate)) == "direct-integrate",
        "nome de classe diagnostico estavel");
}

void edo006_1_sem_primitiva() {
  group("edo006_1_sem_primitiva");

  // Ausencia honesta: y'' = e^{x^2} nao tem primitiva elementar — oraculo recusa, sem palpite.
  OdeSpec no_elementary_spec;
  no_elementary_spec.kind = OdeClass::DirectIntegrate;
  no_elementary_spec.order = 2;
  no_elementary_spec.fx = exp(pow(X(), 2));
  const SymbolicOdeResult none = symmath::ode_solve_exact(no_elementary_spec);
  check(none.family.is_null() && symmath::is_failure(none.failure),
        "y''=e^{x^2}: ausencia tipada, jamais candidato plausível");
}

}  // namespace

static int symmath_suite_solver_ode_exact() {
  edo006_1_dete();
  edo006_1_dominio_e_elementar();
  edo006_1_fronteiras();
  edo006_1_sem_primitiva();
  return report("edo006 simbolico");
}

SYM_MATH_REGISTER("solver_ode_exact", "solver", symmath_suite_solver_ode_exact)