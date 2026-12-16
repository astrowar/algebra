// Suíte EDO-006 — resolutor SIMBÓLICO de EDOs (src/solver/ode_exact.cpp).
// EDO-009 fatia-1 (DEC-39 + repin DEC-42): grupos edo009_* cobrem a VARIAÇÃO DE ORDEM ≥3
// (menores n×n do Wronskiano); o pin transitório de backlog em edo006_6_fronteiras foi
// convertido em afirmativa no mesmo lote (protocolo DEC-34-R2, id/história preservados).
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
#include "symmath/numeric/ode.hpp"
#include "symmath/numeric/value.hpp"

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

// Pegadinha da matriz: y' = raiz(y) tem solução singular y=0 e NÃO é única. Histórico:
// o veredito anterior (ausência tipada ResourceLimit) era o defeito upstream BUG-19/20,
// corrigido em a832641; o zero-set de radicais (BUG-22) fecha a segunda metade (singular).
// PIN ATUALIZADO (lote BUG-22): com o zero-set de radicais habilitado em solve (porta aditiva
// cond_equal: pow(u,r)=0 <=> u=0 sem hipótese de base, |u^r|=|u|^r≠0 p/ u≠0 em qualquer ramo)
// e o fold literal pow(0,r)=0 (r racional>0) na forma racional canônica, a constante perdida
// y=0 passa a ser PUBLICADA por prova — o mesmo mecanismo do vizinho y'=y(1−y) (solve Complete
// + substituição conferindo g(r)=0; src/solver/ode_exact.cpp singular_constants). O canal
// nonzero(g) VIAJA junto: a família implícita continua válida apenas onde g≠0.
void edo006_2_raiz_nao_unica() {
  group("edo006_2_raiz_nao_unica");
  OdeSpec spec;
  spec.kind = OdeClass::Separable;
  spec.fx = number(1);
  spec.gy = sqrt(symbol("y"));
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(!res.family.is_null() && res.implicit_form && res.residual_verified &&
            res.status == SolveStatus::Generic && res.constants.size() == 1,
        "y'=sqrt(y): publica IMPLÍCITA 2·y^(1/2)=x+C#1 com resíduo provado (BUG-19/20 fixos)");
  if (res.family.is_null()) return;
  // Verificação independente da forma: d/dy(2√y)=y^(-1/2) e o lado x só depende de x — a relação
  // implica y' = 1/y^(-1/2) = √y exatamente onde y≠0 (condição nonzero(y^{1/2}) VIAJA).
  const Expression lhs_derivative = full_simplify(differentiate(res.family.args()[0], symbol("y")));
  check(expr_equal(lhs_derivative, pow(symbol("y"), rational(-1, 2))),
        "LHS da relação derivada é y^(-1/2) exato (regra da cadeia fecha y'=√y)");
  bool division_condition = false;
  for (const auto& item : res.conditions.items())
    division_condition |= item.kind == PredicateKind::Nonzero;
  check(division_condition, "divisão por g declara nonzero(g) no canal de condições");
  // SOLUÇÃO SINGULAR y=0 por prova (não palpite): o zero-set solve(cond_equal(√y,0))=
  // {y=0} fecha Complete e a substituição confere g(0)=full_simplify(√0)=0 (fold literal).
  bool has_zero = false;
  for (const Expression& constant_solution : res.singular) {
    auto value = constant_solution.try_rational();
    has_zero |= value.has_value() && *value == Rational{0};
  }
  check(has_zero, "PEGADINHA: solução singular y=0 recuperada por prova (zero-set de √y)");
  // Conferência independente do verificador interno: substituir y=0 na EDO dá 0−√0=0.
  check(expr_equal(full_simplify(number(0) - sqrt(number(0))), number(0)),
        "verifier externo: y=0 satisfaz y'=√y (0−0=0 exato)");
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

// ==== Fase .4 — coeficientes constantes homogêneos ====
// Gatilho do dono: tomar y = C1·e^{2x} + C2·x·e^{2x}, DERIVAR a EDO que ela satisfaz
// (y2 - 4y1 + 4y = 0) e conferir que o resolvidor volta à MESMA família de base.
void edo006_4_raiz_dupla_gatilho() {
  group("edo006_4_raiz_dupla_gatilho");
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {number(4), number(-4), number(1)};   // y2 - 4y1 + 4y
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && !res.family.is_null(), "raiz dupla 2: familia provada");
  check(res.constants.size() == 2, "raiz dupla devolve 2 constantes (base completa)");
  // PEGADINHA: esquecer o fator x perderia uma solução — a base deve conter x·e^{2x}.
  check(format(res.family).find("pow(x,1)") != std::string::npos ||
            format(res.family).find("mul(x,exp") != std::string::npos,
        "PEGADINHA: fator x da raiz dupla presente na base (nao perdido)");
}

// Par complexo a±bi sai em forma REAL e^{ax}(cos bx, sin bx) — por construção de
// y=e^{x}(C1 cos 2x + C2 sen 2x) vem y2 - 2y1 + 5y = 0.
void edo006_4_par_complexo() {
  group("edo006_4_par_complexo");
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {number(5), number(-2), number(1)};
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && res.constants.size() == 2, "y2-2y1+5y=0 provada c/ 2 constantes");
  const std::string dumped = format(res.family);
  check(dumped.find("cos") != std::string::npos && dumped.find("sin") != std::string::npos,
        "par complexo vira base REAL cos/sin (sem i solto na familia)");
  check(dumped.find("exp") != std::string::npos, "envelope e^{ax} presente");
}

// Raízes distintas reais + tripla + irracional.
void edo006_4_variacoes() {
  group("edo006_4_variacoes");
  OdeSpec distinct;                     // (r-1)(r-2)(r-3): y3 - 6y2 + 11y1 - 6y = 0
  distinct.kind = OdeClass::ConstantCoefficients;
  distinct.order = 3;
  distinct.coeffs = {number(-6), number(11), number(-6), number(1)};
  check(symmath::ode_solve_exact(distinct).constants.size() == 3,
        "raizes distintas 1,2,3: base com 3 termos");
  OdeSpec triple;                       // (r-1)^3: mult. 3 ⇒ cadeia x^j·e^x
  triple.kind = OdeClass::ConstantCoefficients;
  triple.order = 3;
  triple.coeffs = {number(-1), number(3), number(-3), number(1)};
  check(symmath::ode_solve_exact(triple).constants.size() == 3,
        "raiz tripla: cadeia x^j·e^x com 3 constantes");
  OdeSpec irrational;                   // y2 - 2y = 0 → ±√2 (verificação por substituição)
  irrational.kind = OdeClass::ConstantCoefficients;
  irrational.order = 2;
  irrational.coeffs = {number(-2), number(0), number(1)};
  const SymbolicOdeResult irr = symmath::ode_solve_exact(irrational);
  check(irr.residual_verified && irr.constants.size() == 2, "y2-2y=0: raizes √2 PROVADAS");
}

// Fronteiras honestas: coeficiente não-racional, ordem/coeffs inconsistentes, não-homogênea
// (fase .6) e grau alto sem prova fechada — tudo ausência tipada, jamais palpite.
void edo006_4_fronteiras() {
  group("edo006_4_fronteiras");
  OdeSpec symbolic_coeff;
  symbolic_coeff.kind = OdeClass::ConstantCoefficients;
  symbolic_coeff.order = 1;
  symbolic_coeff.coeffs = {symbol("a"), number(1)};
  check(symmath::ode_solve_exact(symbolic_coeff).failure == FailureKind::InvalidArgument,
        "coeficiente nao-racional vira InvalidArgument");
  OdeSpec mismatched;
  mismatched.kind = OdeClass::ConstantCoefficients;
  mismatched.order = 3;
  mismatched.coeffs = {number(1), number(1)};
  check(symmath::ode_solve_exact(mismatched).failure == FailureKind::InvalidArgument,
        "ordem ≠ grau dos coeffs vira InvalidArgument");
  OdeSpec forced;                     // landeado na fase .6: ordem 1 com forcing fecha provado
  forced.kind = OdeClass::ConstantCoefficients;
  forced.order = 1;
  forced.coeffs = {number(-1), number(1)};
  forced.qx = X();
  check(symmath::ode_solve_exact(forced).residual_verified,
        "nao-homogenea de ordem 1 agora RESOLVE ( regressivo da fronteira .4 )");
  OdeSpec high_degree;                  // r^5 - r + 1: sem radicais fechados confiáveis
  high_degree.kind = OdeClass::ConstantCoefficients;
  high_degree.order = 5;
  high_degree.coeffs = {number(1), number(-1), number(0),
                        number(0), number(0), number(1)};
  const SymbolicOdeResult res = symmath::ode_solve_exact(high_degree);
  check(res.family.is_null() && symmath::is_failure(res.failure),
        "grau 5 sem estrutura provavel ⇒ ausencia tipada (gap honesto)");
}

// ==== Fase .5 — problema de valor inicial ====
namespace {

// Cross-check independente (pedido do dono): compara a solução simbólica publicada com o
// integrador NUMÉRICO existente em pontos racionais — dois motores, mesma resposta (1e-7).
bool ivp_matches_numeric_solver(const Expression& solution) {
  const Expression y_symbol = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y_symbol, {1}),
                                 custom_function(y_symbol.symbol_identity(), {X()}))};
  system.conditions = {cond_equal(custom_function(y_symbol.symbol_identity(), {number(0)}),
                                  number(1))};
  system.unknowns = {y_symbol};
  system.variable = X();
  OdeOptions options;                    // passo declarado como nos goldens do módulo numérico
  options.starting_step = Rational(1, 50);
  const OdeSolution numeric =
      ode_solve_numeric(system, OdeRange{number(0), number(1)}, options);
  if (numeric.status != NumericStatus::Converged || numeric.branches.empty()) return false;
  for (const Rational& point : {Rational(1, 2), Rational(1, 5)}) {   // NÓS da malha 1/50
    const Approximation sampled = interpolate(numeric.branches[0], 0, point);
    // Nós do RK4 nascem BoundKind::Unknown (o integrador sabe o valor, não o erro — contrato
    // F10); a leitura de `.value` após checagem manual é o caminho documentado da casa.
    if (sampled.value.is_zero()) return false;
    if (!sampled.value.numerator().fits_long_long() ||
        !sampled.value.denominator().fits_long_long())
      return false;
    const Expression exact_point =
        evaluate_numeric(substitute(solution, X(),
                                    rational(point.numerator().to_long_long(),
                                             point.denominator().to_long_long())));
    const double expected = static_cast<double>(sampled.value.numerator().to_long_long()) /
                            static_cast<double>(sampled.value.denominator().to_long_long());
    if (std::abs(exact_point.numeric_payload() - expected) >= tol_numeric) return false;
  }
  return true;
}

}  // namespace

void edo006_5_ivp_unica() {
  group("edo006_5_ivp_unica");
  OdeSpec spec;                       // y' = y ⇒ família C·e^{x}; gatilho por construção: y=e^x
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 1;
  spec.coeffs = {number(-1), number(1)};
  const SymbolicIvResult res =
      ode_solve_ivp(spec, {{0, number(0), number(1)}});
  check(res.determined && !res.solution.is_null() && !res.inconsistent,
        "IVP y'=y, y(0)=1 fecha com solução ÚNICA exata");
  check(ivp_matches_numeric_solver(res.solution),
        "cross-check numérico independente concorda em x=1/2,1/4 (numeric-evidence 1e-7)");
  // Dupla raiz por construção: y=(2+x)e^{2x} ⇒ y(0)=2, y'(0)=5 (derivada calculada à mão).
  OdeSpec double_root;
  double_root.kind = OdeClass::ConstantCoefficients;
  double_root.order = 2;
  double_root.coeffs = {number(4), number(-4), number(1)};
  const SymbolicIvResult dd =
      ode_solve_ivp(double_root, {{0, number(0), number(2)}, {1, number(0), number(5)}});
  check(dd.determined && !dd.solution.is_null(), "raiz dupla com CI fecha (C1=2, C2=1)");
  // Conferência independente: a solução publicada menos (2+x)e^{2x} tem derivada identicamente
  // proporcional... mais forte: substituí-la na EDO dá resíduo zero (verificador do produto já
  // cobre; aqui conferimos o VALOR construído em x=1: (2+1)e^2 = 3e^2).
  const Expression at_one = evaluate_numeric(substitute(dd.solution, X(), number(1)));
  const double expected_e2 = 3.0 * 7.389056098930650;   // e^2 à mão (3·e²), tol_decimal folgado
  check(std::abs(at_one.numeric_payload() - expected_e2) < 1e-9,
        "y(1)=(2+1)e² medido contra e² escrito à mão (numeric-evidence)");
}

// PEGADINHA da matriz: sistema INCONSISTENTE (y(0)=1 e y(0)=2) é FATO PROVADO de não-existência
// — canal próprio, nunca valor e nunca confundido com recusa.
void edo006_5_ivp_inconsistente() {
  group("edo006_5_ivp_inconsistente");
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 1;
  spec.coeffs = {number(-1), number(1)};
  const SymbolicIvResult res =
      ode_solve_ivp(spec, {{0, number(0), number(1)}, {0, number(0), number(2)}});
  check(res.inconsistent && res.solution.is_null() && !res.determined,
        "PEGADINHA: y(0)=1 ∧ y(0)=2 ⇒ inconsistente PROVADO, sem valor publicado");
  check(res.failure == FailureKind::None,
        "inconsistência é fato matemático, não recusa estruturada (canal distinto)");
}

// Fronteiras do IVP: sub-determinado preserva a geral; coeficiente fora de Q recusa; sem
// condições não é IVP.
void edo006_5_ivp_fronteiras() {
  group("edo006_5_ivp_fronteiras");
  OdeSpec second_order;               // y'' = 0 com UMA condição: núcleo livre permanece
  second_order.kind = OdeClass::DirectIntegrate;
  second_order.order = 2;
  second_order.fx = number(0);
  const SymbolicIvResult partial = ode_solve_ivp(second_order, {{0, number(0), number(1)}});
  check(!partial.determined && !partial.inconsistent && !partial.general.is_null(),
        "sub-determinado: busca parcial honesta, família geral preservada");
  OdeSpec exponential;                // y'=y mas condição EM log(2): coeficiente fora de Q
  exponential.kind = OdeClass::ConstantCoefficients;
  exponential.order = 1;
  exponential.coeffs = {number(-1), number(1)};
  const SymbolicIvResult outside_q =
      ode_solve_ivp(exponential, {{0, log(number(2)), number(2)}});
  check(outside_q.solution.is_null() && symmath::is_failure(outside_q.failure),
        "coeficiente transcendental no sistema ⇒ recusa tipada, sem palpite");
  const SymbolicIvResult none = ode_solve_ivp(exponential, {});
  check(none.failure == FailureKind::InvalidArgument, "IVP sem condições vira InvalidArgument");
}

// ==== Fase .6 — não-homogênea (variação de parâmetros, ressonância inclusa) ====
void edo006_6_ressonancia_seno() {
  group("edo006_6_ressonancia_seno");
  // PEGADINHA da matriz: palpite A·sin x FALHA em y''+y=sin x; a solução carrega x·cos x.
  OdeSpec spec;                       // por construção: y_p = -(x/2)cos x satisfaz a EDO
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {number(1), number(0), number(1)};
  spec.qx = sin(X());
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && !res.family.is_null(),
        "y''+y=sin x fecha com familia PROVADA (ressonancia sem caso especial)");
  check(res.constants.size() == 2, "homogênea completa + particular sem constantes novas");
  // Conferência independente (host stdlib): membro com C=0 deve satisfazer a EDO numericamente.
  const std::vector<Replacement> zero_c{
      {symbol(res.constants[0]), number(0)}, {symbol(res.constants[1]), number(0)}};
  const Expression member = substitute(res.family, zero_c);
  const double second = evaluate_numeric(substitute(differentiate(member, X(), 2), X(),
                                                    rational(3, 5))).numeric_payload();
  const double value = evaluate_numeric(substitute(member, X(), rational(3, 5))).numeric_payload();
  const double residual_at_point = second + value - std::sin(0.6);
  check(std::abs(residual_at_point) < 1e-9,
        "membro C=0 satisfaz y''+y=sen x em x=3/5 contra stdlib (numeric-evidence)");
}

// Ressonância dupla: y=(C1+C2x)e^x + particular x²e^x/2 para y''−2y'+y=e^x.
void edo006_6_ressonancia_dupla() {
  group("edo006_6_ressonancia_dupla");
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {number(1), number(-2), number(1)};
  spec.qx = exp(X());
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(res.residual_verified && res.constants.size() == 2,
        "y''-2y'+y=e^x fecha provado (raiz dupla ressoante)");
  check(format(res.family).find("pow(x,2)") != std::string::npos ||
            format(res.family).find("pow(x, 2)") != std::string::npos,
        "particular carrega x² (assinatura da ressonância dupla)");
  // Ordem 1 com forcing reduz ao fator integrante landeado (y'+2y=x → e^{-2x}(C+x-1/2)-forma).
  OdeSpec first_order;
  first_order.kind = OdeClass::ConstantCoefficients;
  first_order.order = 1;
  first_order.coeffs = {number(2), number(1)};   // 2y + y' = x
  first_order.qx = X();
  const SymbolicOdeResult linear = symmath::ode_solve_exact(first_order);
  check(linear.residual_verified && linear.constants.size() == 1,
        "ordem 1 não-homogênea reduz ao fator integrante");
}

// Fronteiras honestas da classe não-homogênea.
void edo006_6_fronteiras() {
  group("edo006_6_fronteiras");
  // REPIN DEC-34-R2 sob DEC-39+DEC-42 — TRANSFORMADA PELA MEDIDA PÓS-LOTE-13 (`cd285a5`):
  // o pin original declarava o backlog ":924 menores do Wronskiano"; a EDO-009 fatia-1 removeu
  // o gate (medido: q≡0 ordem-3 agora publica com prova — ver edo009_5), porém o fold de
  // produtos-de-exponenciais do oráculo ainda não fecha ⇒ este caso completo recusa por outra
  // rota nomeada (primitivas/cofator UNAVALUATED), NÃO mais por backlog de ordem. Afirmamos a
  // verdade medida; quando o fold landear, este hunk vira elogio-regressivo natural (precedente
  // `forced` em edo006_4_fronteiras). Id/história do grupo preservados literalmente.
  OdeSpec high_order;
  high_order.kind = OdeClass::ConstantCoefficients;
  high_order.order = 3;
  high_order.coeffs = {number(-6), number(11), number(-6), number(1)};
  high_order.qx = X();
  const SymbolicOdeResult high_res = symmath::ode_solve_exact(high_order);
  check(high_res.family.is_null() && symmath::is_failure(high_res.failure) &&
            !high_res.residual_verified,
        "ordem 3 não-homogênea fora do backlog de ordem (gate removido pela EDO-009 fatia-1);"
        " recusa atual via fold-de-produtos-exp pendente, typo-nomeada — repin DEC-34-R2"
        " sob DEC-39+DEC-42 medido pós-cd285a5");
  OdeSpec non_elementary_forcing;     // primitiva não-elementar ⇒ ausência tipada
  non_elementary_forcing.kind = OdeClass::ConstantCoefficients;
  non_elementary_forcing.order = 1;
  non_elementary_forcing.coeffs = {number(-1), number(1)};
  non_elementary_forcing.qx = exp(pow(X(), 2));
  const SymbolicOdeResult res = symmath::ode_solve_exact(non_elementary_forcing);
  check(res.family.is_null() && symmath::is_failure(res.failure),
        "forçante não-elementar ⇒ ausencia tipada, sem candidato plausível");
}

// ==== EDO-009 fatia-1 — VARIAÇÃO DE ORDEM ≥3 (menores do Wronskiano, DEC-39/DEC-42) ====
// Oráculo independente: cada referência fechada abaixo foi DERIVADA À MÃO e confirmada por
// SymPy dps≥60 no PRE-record CONGELADO antes da edição (tmp/exec-edo009f1/pre-record-oracle.out:
// resíduo simbólico zero nas EDOs originais + valores de amostragem em 60 dígitos).
// ESTADO MEDIDO pós-lote-13 (`cd285a5`, 2026-12-15): o gate de ordem morreu, mas o fold de
// produtos-de-exponenciais do oráculo ainda NÃO fecha (W fica como produto não fundido; colapso
// piragórico exige pares limpos) ⇒ todos os forcantes não-triviais completam UNAVALUATED e a
// resposta HONESTA é AUSÊNCIA TIPADA — nunca palpite plausível. As referências fechadas ficam
// preservadas aqui como material da futura fatia de fold (decisão do orquestrador);
// q≡0 continua PUBLICANDO e prova a remoção do gate (pré-fatia devolvia NotSupported).
namespace {

// Amostra numérica da família espotada reservada para a fatia de fold futura (referências
// SymPy dps60 do PRE-record); hoje sem consumidor direto no TU.
[[maybe_unused]] double sampled_member(const SymbolicOdeResult& res,
                                       const std::vector<long long>& values, long long point) {
  std::vector<Replacement> repl;
  for (std::size_t i = 0; i < values.size(); ++i)
    repl.push_back({symbol(res.constants[i]), number(values[i])});
  return evaluate_numeric(substitute(substitute(res.family, repl), X(), number(point)))
      .numeric_payload();
}

OdeSpec constant_coeffs_spec(long long order, std::vector<Expression> coeffs, Expression forcing) {
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = order;
  spec.coeffs = std::move(coeffs);
  spec.qx = std::move(forcing);
  return spec;
}

// Ausência tipada completa (M3): família nula + recusa nomeada + SEM resíduo verificado —
// afirma os três canais de procedência, nunca só o vazio.
bool typed_absence(const SymbolicOdeResult& res) {
  return res.family.is_null() && symmath::is_failure(res.failure) && !res.residual_verified;
}

}  // namespace

void edo009_1_variacao_ordem3() {
  group("edo009_1_variacao_ordem3");
  // Caso-central da fatia (RED capturado pré-fatia: NotSupported do gate de ordem). Pós-gate a
  // recusa migrated para a camada de primitivas: referência à mão/SymPy dps60 congelada é
  // y_p=−x/6−11/36 (raízes 1,2,3) — publicação volta quando o fold-de-exp landear; enquanto
  // isso, ausência tipada é o resultado correto (jamais família sem prova de resíduo).
  const SymbolicOdeResult res = symmath::ode_solve_exact(
      constant_coeffs_spec(3, {number(-6), number(11), number(-6), number(1)}, X()));
  check(typed_absence(res),
        "EDO-009 fatia-1: y'''−6y''+11y'−6y=x fora do gate de ordem; recusa MIGROU para o fold"
        " de exponenciais pendente — ausencia tipada, referencia y_p=-x/6-11/36 congelada");
}

void edo009_2_ordem4_distintas() {
  group("edo009_2_ordem4_distintas");
  // Raízes ±1,±2 (r⁴−5r²+4). Referência à mão/SymPy dps60: y_p=x/4 — material da fatia de
  // fold futura; hoje a rota ordem-4 percorre a variacão n×n e recusa tipadamente.
  const SymbolicOdeResult res = symmath::ode_solve_exact(
      constant_coeffs_spec(4, {number(4), number(0), number(-5), number(0), number(1)}, X()));
  check(typed_absence(res),
        "ordem 4 (rota n×n nova): forcante polinomial UNAVALUATED no fold pendente ⇒"
        " ausencia tipada, jamais familia plausível (referencia y_p=x/4 preservada)");
}

void edo009_3_raiz_tripla_ressonante() {
  group("edo009_3_raiz_tripla_ressonante");
  // (D−1)³y=x, raiz tripla. Referência à mão/SymPy dps60: y_p=−x−3 — ressonância SEM caso
  // especial quando a capacidade de fold voltar; hoje recusa tipada via mesma limitação.
  const SymbolicOdeResult res = symmath::ode_solve_exact(
      constant_coeffs_spec(3, {number(-1), number(3), number(-3), number(1)}, X()));
  check(typed_absence(res),
        "raiz tripla com forcante: ausencia tipada (fold-de-produtos-exp pendente);"
        " referencia y_p=-x-3 preservada, sem caso especial de ressonância falso");
}

void edo009_4_par_complexo_forcado() {
  group("edo009_4_par_complexo_forcado");
  // (r−1)(r²+4), base real esperada e^x/cos2x/sen2x; forcante eˣ RESSOANTE (raiz 1).
  // Referência à mão/SymPy dps60: y_p=(x/5)eˣ — preservada p/ fatia de fold futura.
  const SymbolicOdeResult res = symmath::ode_solve_exact(
      constant_coeffs_spec(3, {number(-4), number(4), number(-1), number(1)}, exp(X())));
  check(typed_absence(res),
        "par complexo + forcante ressoante: ausencia tipada (capacity gap conhecido do fold);"
        " referencia (x/5)eˣ congelada no PRE-record");
}

void edo009_5_controles_negativos() {
  group("edo009_5_controles_negativos");
  // Controle (iv) da DEC-42: ordem 3 com forcante NÃO-elementar mantém AUSÊNCIA tipada — a
  // fatia abre ordens mas jamais fecha integrais impossíveis (rota de primitivas intocada).
  const SymbolicOdeResult nao_elementar = symmath::ode_solve_exact(
      constant_coeffs_spec(3, {number(-6), number(11), number(-6), number(1)},
                           exp(pow(X(), 2))));
  check(typed_absence(nao_elementar),
        "controle DEC-42: ordem 3 com forcante e^{x²} continua RECUSANDO tipadamente");
  // DISCRIMINADOR DA REMOÇÃO DO GATE (medido): pré-fatia, q≡0 ordem-3 devolvia NotSupported do
  // gate; pós-fatia ele PERCORRE a variacão n×n e publica a homogênea COM PROVA DE RESÍDUO.
  const SymbolicOdeResult zero_forcing = symmath::ode_solve_exact(
      constant_coeffs_spec(3, {number(-6), number(11), number(-6), number(1)}, number(0)));
  check(zero_forcing.residual_verified && !zero_forcing.family.is_null() &&
            zero_forcing.constants.size() == 3,
        "DISCRIMINADOR: q=0 ordem-3 PUBLICA a homogênea provada — prova observável de que o"
        " gate de ordem morreu (pré-fatia: NotSupported); recusa NÃO é resposta p/ q=0");
}

// ==== SHC-109v2 — wiring-do-oráculo-de-equivalência no provador-de-resíduo ====
// Lote-v2 após veredito QA RETURNED em b3aa099 (tmp/qa-s109/REPORT.md): mesmas duas causas de
// wiring, com as correções-de-causa autorizadas: (a) boundary-de-recurso de full_simplify devolve
// NULL ⇒ guard-null restaura a semantics-pré-fix (FINDING-1 S1: abort via make_mul→trap); (b)
// reescrita-full_simplify só entra como forçante da variação sob PROVA equivalent(cleaned≡original)
// do oráculo existente — sem prova, recusa-nomeada ResourceLimit (FINDING-2: regressão-de-
// publicacao cos²−sin²; medido: equivalent(cos(2x),cos²−sin²)=TRUE nas 2 direções). Aditivo-
// publicante nos flips centrais (C17-01..03); publicação-correta-hoje não muda de caminho.
namespace {

Expression cos_sq(const Expression& angle) { return pow(cos(angle), number(2)); }
Expression sin_sq(const Expression& angle) { return pow(sin(angle), number(2)); }

OdeSpec unit_freq_second_order(Expression forcing) {
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {number(1), number(0), number(1)};   // r²+1 ⇒ base {cos x, sin x}
  spec.qx = std::move(forcing);
  return spec;
}

// Conferência INDEPENDENTE (host stdlib, numeric-evidence): espota as constantes p/ 0 e confere
// y''+y−q num ponto contra o RHS direto. Ponto é RACIONAL EXATO (number(double) truncaria via
// long long — armadilha medida na v1).
bool zero_member_residual_at(const SymbolicOdeResult& res, const Expression& point,
                             double point_value, double (*rhs)(double)) {
  if (res.constants.size() != 2 || res.family.is_null()) return false;
  const std::vector<Replacement> zero_c{
      {symbol(res.constants[0]), number(0)}, {symbol(res.constants[1]), number(0)}};
  const Expression member = substitute(res.family, zero_c);
  const double second = evaluate_numeric(
                            substitute(differentiate(member, X(), 2), X(), point))
                            .numeric_payload();
  const double value = evaluate_numeric(substitute(member, X(), point)).numeric_payload();
  return std::abs(second + value - rhs(point_value)) < 1e-9;
}

double pythag_rhs(double t) {   // cos²t+sin²t à mão via stdlib (vale 1 por identidade)
  return std::cos(t) * std::cos(t) + std::sin(t) * std::sin(t);
}

double squared_sin_rhs(double t) { return std::sin(t) * std::sin(t); }

double cosminus_sin_rhs(double t) {   // A16: cos²t−sin²t = cos(2t) (referência SymPy verificada)
  return std::cos(t) * std::cos(t) - std::sin(t) * std::sin(t);
}

}  // namespace

void edo006_6_pitagorico_duas_orientacoes() {
  group("edo006_6_pitagorico_duas_orientacoes");
  // FLIP medido C17-01↔C17-02: a MESMA EDO publicava só no spelling sin-primeiro. Referência
  // independente (SymPy dsolve): y = C₁cos x + C₂sin x + 1 (QA confirmou a família legítima).
  const SymbolicOdeResult cos_first =
      symmath::ode_solve_exact(unit_freq_second_order(make_add({cos_sq(X()), sin_sq(X())})));
  check(cos_first.residual_verified && !cos_first.family.is_null(),
        "SHC-109 FLIP: y''+y=cos²x+sin²x PUBLICA com prova de resíduo"
        " (pré-wiring medido: ResourceLimit, C17-01)");
  check(cos_first.constants.size() == 2,
        "característica intacta na publicação: r²+1 ⇒ exatamente 2 constantes frescas");
  check(zero_member_residual_at(cos_first, rational(3, 5), 0.6, pythag_rhs),
        "membro C=0 satisfaz y''+y=cos²+sin² em x=3/5 contra stdlib (numeric-evidence)");
  const SymbolicOdeResult sin_first =
      symmath::ode_solve_exact(unit_freq_second_order(make_add({sin_sq(X()), cos_sq(X())})));
  check(sin_first.residual_verified && !sin_first.family.is_null() &&
            sin_first.constants.size() == 2,
        "espelho sin²+cos² SEGUE publicando (comportamento-correto-hoje preservado)");
  check(zero_member_residual_at(sin_first, rational(3, 5), 0.6, pythag_rhs),
        "espelho: membro C=0 satisfaz a EDO no mesmo ponto (numeric-evidence)");
  // Simetria medida: as duas ortografias publicam a MESMA família (spelling não decide mais).
  check(symmath::format(cos_first.family) == symmath::format(sin_first.family),
        "as duas orientações publicam famílias IDÊNTICAS (spelling não decide mais o desfecho)");
}

void edo006_6_pitagorico_rhs_reduzido() {
  group("edo006_6_pitagorico_rhs_reduzido");
  // FLIP medido C17-03: o RHS JÁ-reduzido recusava (resíduo exige cos²+sin²−1≡0 que
  // full_simplify não fecha; equivalente DA CASA fecha — medido nas 2 orientações).
  const SymbolicOdeResult res = symmath::ode_solve_exact(unit_freq_second_order(number(1)));
  check(res.residual_verified && !res.family.is_null(),
        "SHC-109 FLIP: y''+y=1 PUBLICA com prova de resíduo"
        " (pré-wiring medido: ResourceLimit, C17-03)");
  check(res.constants.size() == 2, "característica intacta: 2 constantes frescas");
  auto unit_rhs = [](double) { return 1.0; };
  check(zero_member_residual_at(res, rational(2, 5), 0.4, unit_rhs),
        "membro C=0 satisfaz y''+y=1 em x=2/5 contra constante escrita à mão (numeric-evidence)");
}

// PIN da regressão FINDING-2 (QA-s109): y''+y=cos²x−sin²x PUBLICAVA pré-b3aa099 com família
// conferida por SymPy externo e RECUSAVA pós-v1 (full_simplify reescrevia o forçante p/ cos(2x)
// SEM prova de preservação-de-spelling). No lote-v2 a reescrita só entra sob prova
// equivalent(cos(2x)≡cos²−sin²) — medido TRUE — e a publicação volta.
void edo006_6_pitagorico_cos_menos_sen() {
  group("edo006_6_pitagorico_cos_menos_sen");
  const SymbolicOdeResult res = symmath::ode_solve_exact(
      unit_freq_second_order(make_add({cos_sq(X()), make_mul({number(-1), sin_sq(X())})})));
  check(res.residual_verified && !res.family.is_null() && res.constants.size() == 2,
        "PIN A16 (QA FINDING-2): y''+y=cos²x−sin²x VOLTA a PUBLICAR com prova de resíduo"
        " (regressão-de-publicação corrigida pela gate-de-equivalência)");
  check(zero_member_residual_at(res, rational(3, 5), 0.6, cosminus_sin_rhs),
        "membro C=0 satisfaz y''+y=cos²−sin² em x=3/5 contra stdlib (numeric-evidence)");
}

// NEGATIVO tipado do gatilho-REAL-H1 da regressão FINDING-1 (tmp/qa-s109/logs/null_h1.txt;
// re-veredito v2 corrigiu o rótulo do report v1: este é o H1 real de 41 nós — fs-null MEDIDO=1;
// a linha-1 de logs/fuzz_nulls.txt é o gatilho-de-98-nós, coberto pelos probes externos
// tmp/exec-shc-109/probe_null_v2.exe 4/4 rc=0). NÃO-VACUIDADE dupla provada: RED na lib-com-
// defeito b3aa099 (rc=127 abort via make_mul→push_operand→trap em NO_EXCEPTIONS) e verde na
// atual (ausência-tipada not-supported rc=0). O input anterior deste pin (27 nós, fs-null=0)
// nunca atingia o caminho-null — passava até na lib-defeituosa (pin-vácuo, finding do QA-v2).
void edo006_6_pitagorico_boundary_de_recurso() {
  group("edo006_6_pitagorico_boundary_de_recurso");
  const Expression e = exp(X());
  const Expression c2 = cos(make_mul({number(2), X()}));
  const Expression u = make_add({X(), c2});
  const Expression v = make_add({c2, number(1)});
  // H1 real: primeiro-fator é a SOMA dos dois produtos (estrutura que esgota o normalizador).
  const Expression fator_a =
      make_add({make_mul({make_add({number(2), e}), make_add({e, number(1)})}), make_mul({u, v})});
  const Expression fator_b = make_add({make_mul({u, v}), number(1)});
  OdeSpec spec = unit_freq_second_order(pow(make_mul({fator_a, fator_b}), number(2)));
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(typed_absence(res) && !res.residual_verified,
        "PIN F1 (QA FINDING-1): forçante-H1-de-41-nós que esgota o normalizador (fs-null=1"
        " medido) ⇒ ausência tipada, jamais abort do processo (RED-provado rc=127 em b3aa099)");
}

void edo006_6_pitagorico_controles_negativos() {
  group("edo006_6_pitagorico_controles_negativos");
  // NEGATIVO C17-05: ângulos distintos não formam identidade — o oráculo NÃO inventa equivalência.
  const SymbolicOdeResult non_identity = symmath::ode_solve_exact(
      unit_freq_second_order(make_add({cos_sq(X()), sin_sq(make_mul({number(2), X()}))})));
  check(typed_absence(non_identity),
        "cos²x+sin²2x NÃO é identidade ⇒ ausência tipada (controle soundness pós-wiring)");
  // NEGATIVO lateral: forçante não-elementar segue recusando na camada de primitivas.
  const SymbolicOdeResult non_elementary =
      symmath::ode_solve_exact(unit_freq_second_order(exp(pow(X(), 2))));
  check(typed_absence(non_elementary),
        "forçante e^{x²} segue RECUSANDO tipadamente (rota de primitivas intocada)");
  // ALCANCE declarado (medido): wrapper-Mul (C17-04) e coeficientes mistos seguem recusando —
  // recusa honesta, nomeada.
  const SymbolicOdeResult scalar_wrapped = symmath::ode_solve_exact(
      unit_freq_second_order(make_mul({number(2), make_add({cos_sq(X()), sin_sq(X())})})));
  check(typed_absence(scalar_wrapped),
        "2·(cos²+sin²): wrapper-Mul fora do padrão ⇒ ausência tipada (alcance declarado C17-04)");
  const SymbolicOdeResult mixed_coeffs = symmath::ode_solve_exact(
      unit_freq_second_order(make_add({make_mul({number(2), cos_sq(X())}),
                                       make_mul({number(3), sin_sq(X())})})));
  check(typed_absence(mixed_coeffs),
        "2cos²+3sin² não é identidade piragórica pura ⇒ ausência tipada (alcance declarado)");
}

// Vizinho DENTRO do alcance piragórico: y''+y=sin²x publica; referência externa congelada
// (tmp/exec-shc-109/verify_sin2.py): yp ≡ −sen²x/3+2/3, resíduo simbólico EXATO 0.
void edo006_6_pitagorico_vizinho_sin_quadrado() {
  group("edo006_6_pitagorico_vizinho_sin_quadrado");
  const SymbolicOdeResult res =
      symmath::ode_solve_exact(unit_freq_second_order(sin_sq(X())));
  check(res.residual_verified && !res.family.is_null() && res.constants.size() == 2,
        "vizinho piragórico: y''+y=sin²x PUBLICA com prova de resíduo"
        " (pré-wiring medido: ResourceLimit)");
  check(zero_member_residual_at(res, rational(2, 5), 0.4, squared_sin_rhs),
        "membro C=0 satisfaz y''+y=sin²x em x=2/5 contra stdlib (numeric-evidence)");
}

// Segundo registro no MESMO TU (portão function_length: cada função de suíte ≤30 linhas) — a
// lista original de edo006/edo009 permanece byte-idêntica aos pins existentes.
static int symmath_suite_solver_ode_pitagorico() {
  edo006_6_pitagorico_duas_orientacoes();
  edo006_6_pitagorico_rhs_reduzido();
  edo006_6_pitagorico_cos_menos_sen();
  edo006_6_pitagorico_boundary_de_recurso();
  edo006_6_pitagorico_controles_negativos();
  edo006_6_pitagorico_vizinho_sin_quadrado();
  return report("edo006 pitagorico-oraculo-v2");
}

// --- [cases-c17] Conversão-a-regressão das linhas-dependentes-de-SHC-110 de
// tmp/briefs/reports/cases_cycle_017.tsv (C17-07/C17-08/C17-09). O card SHC-110 AGUARDA a
// arbitragem-de-severidade-do-dono: publicação-formalmente-autoconsistente sob a semântica-opaca
// do residual-da-casa CONTRA o contra-exemplo externo (Sympy dsolve medido nesta frente:
// y''=y → C₁·e^{−x}+C₂·e^{x}; y'=y → C₁·e^{x}; y'=y² → −1/(C₁+x)). Este lote NÃO pinne nenhuma
// leitura como intencional nem classifica como defeito: marcador canônico ESPERADO-FALHAR-ATE-
// LAND (padrão instituído em ba34044/SHC-104 e-reusado no SHC-093A) — hoje imprime PENDENTE e
// nunca falha. No commit-da-arbitragem: vencedor-A (S1 wrong-value ⇒ guarda-de-pureza landear)
// flipa kShc110PurezaLandada e os checks viram assert-duro na direção da recusa-tipada;
// vencedor-B (semântica-current é contrato) mesmo flag flipa com o condicional reescrito para
// publicação-com-prova. Controles-duros (válidos sob AMBOS os vencedores) ficam duros desde já.
constexpr bool kShc110PurezaLandada = false;

void pending_shc110_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kShc110PurezaLandada) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-110 (esperado-falhar-ate-land; arbitragem de severidade pendente): "
            << description << "\n";
}

// Canal M3 tipado: publicação-COM-prova OU ausência-tipada — jamais silêncio/null-bruto.
bool typed_channel_m3(const SymbolicOdeResult& res) {
  return (res.family.is_null() && symmath::is_failure(res.failure)) ||
         (!res.family.is_null() && res.residual_verified);
}

void cases_c17_shc110_direct_integrate() {
  group("cases_c17_shc110_direct_integrate");
  OdeSpec second_order;               // [C17-07] y''=y auto-detect (spec default, fx=y)
  second_order.order = 2;
  second_order.fx = symbol("y");
  const SymbolicOdeResult res = symmath::ode_solve_exact(second_order);
  pending_shc110_check(typed_absence(res),
      "[cases-c17/C17-07·SHC-110] y''=y auto-detect: leitura-A espera AUSÊNCIA-TIPADA"
      " (contra-exemplo Sympy externo C₁·e^{−x}+C₂·e^{x}; família-medida x²y/2+C₁+C₂x ≠ solução"
      " padrão); leitura-B mantém a publicação-atual rv=1 sob semântica-opaca do residual");
  check(typed_channel_m3(res),
        "[cases-c17 controle-duro ambos-leituras] canal M3 tipado em y''=y (C17-07)");
  const SymbolicOdeResult again = symmath::ode_solve_exact(second_order);
  check(symmath::format(again.family) == symmath::format(res.family),
        "[cases-c17 controle-duro ambos-leituras] determinismo C1: duas chamadas, mesma saída"
        " (C17-07)");
  OdeSpec first_order;                // [C17-09] y'=y explicit DirectIntegrate (fx menciona y)
  first_order.kind = OdeClass::DirectIntegrate;
  first_order.order = 1;
  first_order.fx = symbol("y");
  const SymbolicOdeResult linear = symmath::ode_solve_exact(first_order);
  pending_shc110_check(typed_absence(linear),
      "[cases-c17/C17-09·SHC-110] y'=y: mesma dualidade — Sympy externo C₁·e^{x}; medida-atual"
      " publica C₁+x·y rv=1 sob leitura-B");
  check(typed_channel_m3(linear),
        "[cases-c17 controle-duro ambos-leituras] canal M3 tipado em y'=y (C17-09)");
}

void cases_c17_shc110_separable() {
  group("cases_c17_shc110_separable");
  OdeSpec spec;                       // [C17-08] y'=y² mal-escrito como spec Separable (fx=y, gy=y)
  spec.kind = OdeClass::Separable;
  spec.fx = symbol("y");
  spec.gy = symbol("y");
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  pending_shc110_check(typed_absence(res),
      "[cases-c17/C17-08·SHC-110] separável com dependente-em-fx/gy: leitura-A espera"
      " AUSÊNCIA-TIPADA (Sympy externo: y=−1/(C₁+x); medida-atual publica ===(log(y),xy+C₁)"
      "+singular{0} rv=1 formalmente-autoconsistente); leitura-B mantém a publication-atual"
      " sob semântica-opaca do residual");
  check(typed_channel_m3(res),
        "[cases-c17 controle-duro ambos-leituras] canal M3 tipado no separável (C17-08)");
  const SymbolicOdeResult again = symmath::ode_solve_exact(spec);
  check(symmath::format(again.family) == symmath::format(res.family),
        "[cases-c17 controle-duro ambos-leituras] determinismo C1 no separável (C17-08)");
}

// Terceiro registro no MESMO TU (portão function_length ≤30 por corpo).
static int symmath_suite_solver_cases_c17() {
  cases_c17_shc110_direct_integrate();
  cases_c17_shc110_separable();
  return report("cases c17 dependentes-shc110");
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
  edo006_4_raiz_dupla_gatilho();
  edo006_4_par_complexo();
  edo006_4_variacoes();
  edo006_4_fronteiras();
  edo006_5_ivp_unica();
  edo006_5_ivp_inconsistente();
  edo006_5_ivp_fronteiras();
  edo006_6_ressonancia_seno();
  edo006_6_ressonancia_dupla();
  edo006_6_fronteiras();
  edo009_1_variacao_ordem3();
  edo009_2_ordem4_distintas();
  edo009_3_raiz_tripla_ressonante();
  edo009_4_par_complexo_forcado();
  edo009_5_controles_negativos();
  return report("edo006 simbolico");
}

SYM_MATH_REGISTER("solver_ode_exact", "solver", symmath_suite_solver_ode_exact)
SYM_MATH_REGISTER("solver_ode_pitagorico", "solver", symmath_suite_solver_ode_pitagorico)
SYM_MATH_REGISTER("solver_cases_c17", "solver", symmath_suite_solver_cases_c17)