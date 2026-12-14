// Suíte EDO-006 — resolutor SIMBÓLICO de EDOs (src/solver/ode_exact.cpp).
// Metodologia: cada caso é GERADO POR CONSTRUÇÃO (escolhe-se y(x) e deriva-se a EDO), então o
// esperado é exato por derivación; asserções centrais usam o contrato do produto (resíduo zero
// provado, ausência tipada) + checks matemáticos independentes via substitute/differentiate.
// Tolerâncias canônicas do harness: racionais exatos; decimal/trig 1e-10.
#include "harness.hpp"

#include <cmath>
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
  // Fase .2 landeada: y'=x·y agora RESOLVE (implícita log(y)=x²/2+C) — ver na suíte .2.
  check(!symmath::ode_solve_exact(separable_not_ready).family.is_null(),
        "Separable implementado na fase .2 (elogio regressivo da fronteira .1)");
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

// Pegadinha da matriz: separar por y(1−y) DIVIDE por g e perde y=0 e y=1 — o produto
// recupera as duas por prova (solve Complete + substituição conferindo g(r)=0).
void edo006_2_logistica() {
  group("edo006_2_logistica");
  OdeSpec spec;
  spec.kind = OdeClass::Separable;
  spec.fx = number(1);
  spec.gy = symbol("y") * (number(1) - symbol("y"));
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && res.implicit_form && !res.family.is_null(),
        "y'=y(1-y): familia IMPLÍCITA declarada como tal, verificada");
  check(res.status == SolveStatus::Generic, "separável nunca alega completude (ramos perdidos)");
  bool has_zero = false;
  bool has_one = false;
  for (const Expression& constant_solution : res.singular) {
    auto value = constant_solution.try_rational();
    has_zero |= value.has_value() && *value == Rational{0};
    has_one |= value.has_value() && *value == Rational{1};
  }
  check(has_zero && has_one, "PEGADINHA: constantes perdidas y=0 e y=1 recuperadas por prova");
  bool divides_condition = false;
  for (const auto& item : res.conditions.items())
    divides_condition |= item.kind == PredicateKind::Nonzero;
  check(divides_condition, "condicao de divisao (g != 0) VIAJA com o resultado");
}

// Pegadinha da matriz: y' = raiz(y) tem solução singular y=0 e NÃO é única. O produto publica a
// relação implícita PROVADA (2√y = x+C#1 sob domínio declarado) sem alegar unicidade nem
// completude; a constante perdida y=0 continua fora porque o zero-set de sqrt não é provável
// pelo solve (ausência honesta na lista de singulares — gap declarado, não fabricado).
void edo006_2_raiz_nao_unica() {
  group("edo006_2_raiz_nao_unica");
  OdeSpec spec;
  spec.kind = OdeClass::Separable;
  spec.fx = number(1);
  spec.gy = sqrt(symbol("y"));
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && res.implicit_form && !res.family.is_null(),
        "y'=sqrt(y): relacao implicita 2√y=x+C#1 PROVADA (dG/dy=1/g exato)");
  check(res.status == SolveStatus::Generic && res.singular.empty(),
        "sem alegação de completude/unicidade; zero-set de sqrt não inventado");
  check(res.conditions.size() >= 1, "domínio/ramo declarado viaja com o resultado");
}

// Pegadinha da matriz: y' = −x/y exige IMPLÍCITA x²+y²=C; explícitas teriam ramo/domínio.
void edo006_2_implicita_circulo() {
  group("edo006_2_implicita_circulo");
  OdeSpec spec;
  spec.kind = OdeClass::Separable;
  spec.fx = mul({number(-1), X()});
  // y' = -x/y é separável com g(y) = 1/y (fator MULTIPLICATIVO de y'): G=∫y dy=y²/2.
  spec.gy = number(1) / symbol("y");
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && res.implicit_form, "y'=-x/y: relação implícita verificada");
  // Por construção: G(y) = y²/2 ⇒ dG/dy = y exato (energia conservada sem fingir ramo ±√).
  check(expr_equal(full_simplify(differentiate(res.family.args()[0], symbol("y"))), symbol("y")),
        "LHS da relação é y²/2: dG/dy = y exato");
  bool division_condition = false;
  for (const auto& item : res.conditions.items())
    division_condition |= item.kind == PredicateKind::Nonzero;
  check(division_condition, "divisão por g declara nonzero(g) no canal de condições");
}

// Ausência honesta: separável cuja primitiva em x não é elementar recusa sem palpite.
void edo006_2_ausencia() {
  group("edo006_2_ausencia");
  OdeSpec spec;
  spec.kind = OdeClass::Separable;
  spec.fx = exp(pow(X(), 2));
  spec.gy = symbol("y");
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.family.is_null() && symmath::is_failure(res.failure),
        "primitiva não-elementar ⇒ ausencia tipada, sem candidato plausível");
}

// Linear de 1ª ordem por fator integrante: y'+2y=2x+1 foi CONSTRUÍDA a partir de
// y=C·e^{-2x}+x (d/dx:C e^{-2x}+x + 2(C e^{-2x}+x) = 2x+1). A família publicada deve ser
// verificada e semanticamente coincidir com a construída (espotação numérica independente).
void edo006_3_linear_factor_integrante() {
  group("edo006_3_linear_factor_integrante");
  OdeSpec spec;
  spec.kind = OdeClass::FirstOrderLinear;
  spec.px = number(2);
  spec.qx = (2*X()) + 1;
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && !res.family.is_null(), "y'+2y=2x+1 resolve c/ prova de resíduo");
  check(res.status == SolveStatus::Generic && res.constants.size() == 1,
        "uma constante arbitrria; status conservador");
  // Espotação SEMÂNTICA independente (numeric-evidence): com C#1=0 a solução particular deve
  // coincidir com y=x nos pontos 2 e 5 — o esperado foi DERIVADO À MÃO, não lido do motor.
  const std::vector<Replacement> zero_c{{symbol(res.constants[0]), number(0)}};
  bool matches_construction = true;
  for (const long long point : {2LL, 5LL}) {
    const Expression sampled =
        evaluate_numeric(substitute(substitute(res.family, zero_c), X(), number(point)));
    matches_construction &=
        std::abs(sampled.numeric_payload() - static_cast<double>(point)) < tol_decimal;
  }
  check(matches_construction, "C#1=0 ⇒ família coincide com y=x em x=2,5 (numeric-evidence)");
}

// Pegadinha da matriz: y' = y/x (⇔ y' − (1/x)y = 0). O resultado é C·x — a constante multiplica
// FORA do exponencial (não e^C·x) e C=0 é permitido (solução trivial incluída na família).
void edo006_3_pegadinha_y_over_x() {
  group("edo006_3_pegadinha_y_over_x");
  OdeSpec spec;
  spec.kind = OdeClass::FirstOrderLinear;
  spec.px = mul({number(-1), number(1) / X()});
  spec.qx = number(0);
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && !res.family.is_null(), "y'=y/x resolve c/ prova (p=-1/x)");
  // Semântica: C·e^{log x} == C·x — medido numericamente em x=3, C=1 e C=0 (numeric-evidence).
  const std::vector<Replacement> one_c{{symbol(res.constants[0]), number(1)}};
  const Expression at_three =
      evaluate_numeric(substitute(substitute(res.family, one_c), X(), number(3)));
  check(std::abs(at_three.numeric_payload() - 3.0) < tol_decimal,
        "PEGADINHA: família é C·x (não e^C·x): C=1, x=3 ⇒ 3 exato via e^{log 3}");
  const std::vector<Replacement> no_c{{symbol(res.constants[0]), number(0)}};
  const Expression zero_at_three =
      evaluate_numeric(substitute(substitute(res.family, no_c), X(), number(3)));
  check(std::abs(zero_at_three.numeric_payload()) < tol_decimal,
        "PEGADINHA: C=0 permitido (solução trivial y≡0 pertence à família)");
}

// Fronteira: p ou q ausentes ⇒ InvalidArgument; primitiva não-elementar ⇒ ausência tipada.
void edo006_3_fronteiras() {
  group("edo006_3_fronteiras");
  OdeSpec missing_q;
  missing_q.kind = OdeClass::FirstOrderLinear;
  missing_q.px = X();
  check(symmath::ode_solve_exact(missing_q).failure == FailureKind::InvalidArgument,
        "q ausente vira InvalidArgument nomeado");
  OdeSpec non_elementary;
  non_elementary.kind = OdeClass::FirstOrderLinear;
  non_elementary.px = number(1);
  non_elementary.qx = exp(pow(X(), 2));
  const SymbolicOdeResult res = symmath::ode_solve_exact(non_elementary);
  check(res.family.is_null() && symmath::is_failure(res.failure),
        "∫e^{x²}e^{x} fora do elemento ⇒ ausencia tipada, sem palpite");
}

}  // namespace

static int symmath_suite_solver_ode_exact() {
  edo006_1_dete();
  edo006_1_dominio_e_elementar();
  edo006_1_fronteiras();
  edo006_1_sem_primitiva();
  edo006_2_logistica();
  edo006_2_raiz_nao_unica();
  edo006_2_implicita_circulo();
  edo006_2_ausencia();
  edo006_3_linear_factor_integrante();
  edo006_3_pegadinha_y_over_x();
  edo006_3_fronteiras();
  return report("edo006 simbolico");
}

SYM_MATH_REGISTER("solver_ode_exact", "solver", symmath_suite_solver_ode_exact)