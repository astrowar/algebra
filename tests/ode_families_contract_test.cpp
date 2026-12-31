// Contrato das familias SIMBOLICAS de EDO (OAF-001..005) — include/symmath/solver/ode_families.hpp.
//
// Duas metades, na mesma suite:
//   (a) RECUSA NOMEADA por face nova — cada ausencia tem de vir com o FailureKind declarado no
//       doc-comment (InvalidArgument = entrada fora do dominio; NotSupported = forma fora da classe;
//       ResourceLimit = "nao provei dentro do orcamento"). Ausencia != palpite, e a CANAL certo.
//   (b) PIN DE NAO-REGRESSAO das familias JA resolvidas que estas faces REUSAM por dentro
//       (Separable / FirstOrderLinear / DirectIntegrate / ConstantCoefficients): se uma reducao nova
//       quebrar o nucleo vizinho, este pin grita antes do usuario ver valor errado.
//
// Rotulagem DIR-2: cada verificacao diz se é [CONTRACT] (promessa ao usuario, do header) ou
// [CHARACTERIZATION] (retrato do estado medido hoje — podavel por correcao de sonoridade).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"

#include <symmath/solver/ode_families.hpp>
#include <symmath/solver/ode_exact.hpp>
#include <symmath/core/format.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace symmath::testing {
namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }

// ---------------------------------------------------------------- OAF-001 exata M dx + N dy = 0
void suite_ode_families_exact_differential() {
  run([] {
    // [CONTRACT] Forma EXATA publica a relacao implicita F = C#1 com residuo provado nos dois lados.
    const Expression mx = make_add({make_mul({number(2), X()}), Y()});        // 2x + y
    const Expression nx = make_add({X(), make_mul({number(-2), Y()})});       // x − 2y
    OdeExactSpec spec{mx, nx, Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_exact_differential(spec);
    check(result.failure == FailureKind::None,
          "[CONTRACT] (2x+y)dx+(x−2y)dy=0 publica sem recusa nomeada");
    check(result.residual_verified, "[CONTRACT] potencial re-provado: ∂F/∂x≡M e ∂F/∂y≡N");
    check(result.implicit_form, "[CONTRACT] solucao implicita declarada como tal (F=C, nao atribuição)");
    check(!result.family.is_null() && relation_kind_of(result.family) == RelationKind::Equal,
          "[CONTRACT] a familia e uma relacao cond_equal(...) na arvore");
    check(result.constants.size() == 1 && !result.constants[0].text().empty(),
          "[CONTRACT] exatamente UMA constante arbitraria fresca, identificada");
    check(result.status == SolveStatus::Generic,
          "[CONTRACT] cobertura de familia nunca alegada (SOLV-002: default conservador Generic)");
    // Forma esperada do potencial: x² + x·y − y² (medido; a arvore sai canonicalizada pelo full_simplify).
    // Forma esperada do potencial: x² + x·y − y². A prova de resíduo (acima) é o contrato; este dump
    // é CHARACTERIZATION — retrata a apresentação canônica medida hoje, não a matemática.
    if (!result.family.is_null())
      check_dump(result.family.args()[0], "add(mul(-1,pow(y,2)),pow(x,2),mul(x,y))",
                 "[CHARACTERIZATION] potencial canônico de (2x+y)dx+(x−2y)dy=0 é x^2+xy-y^2");
  });

  run([] {
    // [CONTRACT] Segunda instancia: y·dx + x·dy = 0 (exata, potencial x·y).
    OdeExactSpec spec{Y(), X(), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_exact_differential(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] y dx + x dy = 0 resolve com prova (potencial x*y)");
  });

  run([] {
    // [CONTRACT] NAO-exata ⇒ NotSupported: fator integrante esta fora do escopo declarado, e isso e
    // saida nomeada — nunca um potencial chutado.
    OdeExactSpec spec{Y(), make_mul({make_pow(X(), number(2))}), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_exact_differential(spec);
    check(result.failure == FailureKind::NotSupported,
          "[CONTRACT] y dx + x^2 dy = 0 (∂M/∂y≠∂N/∂x) recusa NotSupported");
    check(result.family.is_null(), "[CONTRACT] recusa nao carrega familia (ausencia != valor)");
  });

  run([] {
    // [CONTRACT] Campos obrigatorios ausentes ⇒ InvalidArgument (entrada fora do dominio).
    OdeExactSpec missing_m{Expression(), X(), Expression(), Expression()};
    check(ode_solve_exact_differential(missing_m).failure == FailureKind::InvalidArgument,
          "[CONTRACT] M ausente recusa InvalidArgument");
    OdeExactSpec missing_n{Y(), Expression(), Expression(), Expression()};
    check(ode_solve_exact_differential(missing_n).failure == FailureKind::InvalidArgument,
          "[CONTRACT] N ausente recusa InvalidArgument");
    // dx e dy sobre a MESMA variavel nao e equacao diferencial: recusa propria.
    OdeExactSpec same_variable{Y(), X(), X(), X()};
    check(ode_solve_exact_differential(same_variable).failure == FailureKind::InvalidArgument,
          "[CONTRACT] duas variaveis identicas recusa InvalidArgument");
    // [OAD-107] M ≡ N ≡ 0: 0·dx+0·dy=0 nao tem familia F=C informativa (qualquer superficie
    // satisfaz) — recusa nomeada, nunca (0 = C#1) com failure=None.
    OdeExactSpec zero_field{number(0), number(0), Expression(), Expression()};
    const SymbolicOdeResult zero_result = ode_solve_exact_differential(zero_field);
    check(zero_result.failure == FailureKind::InvalidArgument && zero_result.family.is_null(),
          "[OAD-107] M=N=0 recusa InvalidArgument sem familia (nao publica (0 = C#1))");
  });
}

// ------------------------------------------------------- OAF-002 homogenea y' = F(y/x) via v=y/x
void suite_ode_families_homogeneous() {
  run([] {
    // [CONTRACT] F(v) = 1+v (isto e, y' = 1 + y/x): publica a relacao em (x,y) com prova LOCAL.
    OdeHomogeneousSpec spec{make_add({number(1), symbol("v")}), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_homogeneous(spec);
    check(result.failure == FailureKind::None, "[CONTRACT] y'=1+y/x publica sem recusa nomeada");
    check(result.residual_verified,
          "[CONTRACT] derivada total dR/dx + F(y/x)·dR/dy fecha a zero (prova local)");
    check(result.implicit_form, "[CONTRACT] relacao implicita em (x,y), sem fingir explicitabilidade");
    check(result.conditions.has_nonzero(X()),
          "[CONTRACT] dominio x≠0 viaja com o resultado (a separacao divide por x)");
    check_dump(result.family, "==(mul(y,pow(x,-1)),add(log(abs(x)),C#1))",
               "[CHARACTERIZATION] relação canônica medida: y/x = log(|x|) + C#1 (log|·|)");
  });

  run([] {
    // [CONTRACT] F contaminada com x/y nao e "y' = F(y/x)" declarado ⇒ InvalidArgument, nao chute.
    OdeHomogeneousSpec contaminated{make_add({X(), symbol("v")}), Expression(), Expression()};
    check(ode_solve_homogeneous(contaminated).failure == FailureKind::InvalidArgument,
          "[CONTRACT] F(v) mencionando a variavel independente recusa InvalidArgument");
    OdeHomogeneousSpec null_spec{Expression(), Expression(), Expression()};
    check(ode_solve_homogeneous(null_spec).failure == FailureKind::InvalidArgument,
          "[CONTRACT] F(v) ausente recusa InvalidArgument");
  });

  run([] {
    // [CHARACTERIZATION] F(v)=(v^2+1)/(v^2+v): a integral racional ∫(v²+v)/(1−v³)dv fecha por
    // frações parciais desde que expand distribui potências inteiras sobre produtos/somas com
    // fator radical (fix de expand); a família é publicada COM prova local residual_verified.
    // (Antes do fix, a ausência era a fronteira medida do integrador — pin atualizado com o
    // fato verificado, não para forçar verde.)
    const Expression v = symbol("v");
    OdeHomogeneousSpec spec{(make_pow(v, number(2)) + number(1)) /
                                (make_add({make_pow(v, number(2)), v})), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_homogeneous(spec);
    check(!is_failure(result.failure) && result.residual_verified && !result.family.is_null(),
          "[CHARACTERIZATION] F(v)=(v^2+1)/(v^2+v) publica familia verificada (integral racional fecha)");
  });

  run([] {
    // [OAD-102][CONTRACT] Singular lines lost to the division by (F(v)−v): for F(v)=v³ the lost
    // lines are y = r·x with r ∈ {−1, 0, 1} — DEPENDENT times INDEPENDENT variable. Each is
    // published only after direct-substitution verification (residue zero), so all three appear;
    // the old tautology class "y = r·y" must NEVER come back (no entry may mention the
    // dependent variable y at all).
    const Expression v = symbol("v");
    OdeHomogeneousSpec spec{make_pow(v, number(3))};
    const SymbolicOdeResult result = ode_solve_homogeneous(spec);
    check(result.residual_verified && !is_failure(result.failure),
          "[OAD-102] F(v)=v^3 publica a familia geral verificada");
    check(result.singular.size() == 3,
          "[OAD-102] retas verdadeiras perdidas y=-x, y=0, y=x publicadas (witness a mao: "
          "residuos 0,0,0 medidos tambem via WolframScript)");
    std::vector<std::string> forms;
    for (const Expression& singular : result.singular) forms.push_back(format(singular));
    std::sort(forms.begin(), forms.end());
    bool all_lines_in_x = true;
    bool exact_forms = forms.size() == 3 && forms[0] == "mul(-1,x)" &&
                       forms[1] == "mul(0,x)" && forms[2] == "mul(1,x)";
    for (const Expression& singular : result.singular)
      if (format(singular).find('y') != std::string::npos) all_lines_in_x = false;
    check(all_lines_in_x,
          "[OAD-102] nenhuma singular menciona a dependente y — a tautologia 'y = r*y' nunca volta");
    check(exact_forms,
          "[CHARACTERIZATION] formas exatas medidas: mul(-1,x), mul(0,x), mul(1,x) = y=-x, 0, x");
  });

  run([] {
    // [OAD-102][CHARACTERIZATION] Root-2 frontier, WITNESS CORRECTED: for F(v)=(v−2)(v²+1) the
    // equation F(v)−v = v³−2v²−2 has NO rational root (2 gives 8−8−2 = −2 ≠ 0), and y=2x does
    // not solve the ODE (direct substitution: (2x)' − F(2x/x) = 2 − 0 = 2 ≠ 0 — WL-checked).
    // Honest behavior under the new policy: nothing published, general family refuses because the
    // oracle cannot close the primitive — absence over publication, never a decorative list.
    const Expression v = symbol("v");
    const Expression f = make_mul({(v - number(2)), (make_pow(v, number(2)) + number(1))});
    OdeHomogeneousSpec spec{f};
    const SymbolicOdeResult result = ode_solve_homogeneous(spec);
    check(result.singular.empty(),
          "[OAD-102] raizes sem racional em F(v)-v nao publicam singular decorativa (gap declarado)");
    check(is_failure(result.failure),
          "[OAD-102] ausencia tipada quando o oraculo nao fecha a primitiva — omite honestamente");
  });
}

// ------------------------------------------------------------------- OAF-003 Bernoulli y'+Py=Qy^n
void suite_ode_families_bernoulli() {
  run([] {
    // [CONTRACT] Regime delegado n=1: y' + P·y = Q·y É a linear y' + (P−Q)·y = 0 — prova herdada.
    OdeBernoulliSpec spec{number(1), number(1), number(1), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_bernoulli(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] n=1 cai na forma linear e publica com residuo provado");
    check(!result.family.is_null(), "[CONTRACT] familia explicita publicada (nao eh ausencia disfarçada)");
  });

  run([] {
    // [CONTRACT] Regime delegado n=0: y' + P·y = Q já é FirstOrderLinear (fator integrante do núcleo).
    OdeBernoulliSpec spec{number(2), X(), number(0), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_bernoulli(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] n=0 delega ao núcleo linear e herda a prova");
  });

  run([] {
    // [FIXED-OAF-003b] Regime geral n=2: a redução z=y^{-1} fecha COM prova e o resíduo
    // da forma explícita canonicaliza a zero (simplify recursivo + folds de exp/Pow).
    OdeBernoulliSpec spec{number(1), X(), number(2), Expression(), Expression()};
    const SymbolicOdeResult result = ode_solve_bernoulli(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[FIXED] y'+y=x·y^2 publica família com resíduo provado");
    check(!result.family.is_null(), "[FIXED] família explícita publicada");
  });

  run([] {
    // [CONTRACT] Expoente fora de Q e campos ausentes têm canais DISTINTOS.
    OdeBernoulliSpec irrational{number(1), number(1), constant("pi"), Expression(), Expression()};
    check(ode_solve_bernoulli(irrational).failure == FailureKind::NotSupported,
          "[CONTRACT] expoente nao-racional recusa NotSupported (fora da classe publicada)");
    OdeBernoulliSpec missing{Expression(), number(1), number(2), Expression(), Expression()};
    check(ode_solve_bernoulli(missing).failure == FailureKind::InvalidArgument,
          "[CONTRACT] P ausente recusa InvalidArgument");
    OdeBernoulliSpec missing_q{number(1), Expression(), number(2), Expression(), Expression()};
    check(ode_solve_bernoulli(missing_q).failure == FailureKind::InvalidArgument,
          "[CONTRACT] Q ausente recusa InvalidArgument");
  });
}

// --------------------------------------------- OAF-004 soluções por series de potencias locais
void suite_ode_families_power_series() {
  const Expression a = symbol("A");
  const Expression b = symbol("B");

  run([&a, &b] {
    // [CONTRACT] y'' + y = 0 com y(0)=A, y'(0)=B: a recorrência é a própria EDO em x₀ e o corpo
    // publicado reproduz seus próprios dados de Taylor (verificação independente).
    OdePowerSeriesSpec spec{{number(1), number(0), number(1)}, Expression(), Expression(), 6,
                            std::vector<Expression>{a, b}};
    const SymbolicSeriesSolution solution = ode_solve_power_series(spec);
    check(solution.failure == FailureKind::None, "[CONTRACT] y''+y=0 publica corpo de série");
    check(solution.recurrence_verified,
          "[CONTRACT] cada derivada k≥ordem foi re-conferida diferenciando o corpo em x₀");
    check(solution.order == 2 && solution.terms == 6 && solution.truncated_at == 6,
          "[CONTRACT] ordem/termos/truncamento reportados de forma coerente");
    check(solution.derivative_values.size() == 6 && expr_equal(solution.derivative_values[0], a) &&
              expr_equal(solution.derivative_values[1], b),
          "[CONTRACT] dados iniciais preservados íntegros na lista de valores derivados");
    // y''(0)=−A, y'''(0)=−B, y⁗(0)=A: cada nível usa a EDO DERIVADA uma vez (recorrência deslocada).
    const auto normalized = [](const Expression& value) { return full_simplify(value); };
    check(expr_equal(normalized(solution.derivative_values[2]), normalized(make_mul({number(-1), a}))),
          "[CONTRACT] D₂ = −y(0) vem da recorrência (y''+y=0)");
    check(expr_equal(normalized(solution.derivative_values[3]), normalized(make_mul({number(-1), b}))),
          "[CONTRACT] D₃ = −y'(0) vem da recorrência");
    check(expr_equal(normalized(solution.derivative_values[4]), normalized(a)),
          "[CONTRACT] D₄ = y(0) fecha o ciclo");
    if (!solution.series.is_null())
      // x^0 dobra para 1 na fusão de potências (expoente 0 some); ordem descendente
      // (polinômio canônico). Mesma matemática do dump anterior (A·x^0 ≡ A).
      check_dump(solution.series,
                 "add(mul(1/120,B,pow(x,5)),mul(1/24,A,pow(x,4)),mul(-1/6,B,pow(x,3)),"
                 "mul(-1/2,A,pow(x,2)),mul(B,x),A)",
                 "[CHARACTERIZATION] corpo de Taylor de A·cos(x)+B·sin(x) até grau 5");
    check(!solution.series.is_null(), "[CONTRACT] corpo truncado presente na saida");
  });

  run([] {
    // [CONTRACT] Coeficientes racionais puros: y'' + 2y' + y = 0 com y(0)=1, y'(0)=0 dá D₂=−1, D₃=2,
    // D₄=−3 (recorrência exata em Q, sem aproximacao; c₄=−1/8 e D₄ = 4!·c₄ = −3).
    OdePowerSeriesSpec spec{{number(1), number(2), number(1)}, Expression(), Expression(), 5,
                            std::vector<Expression>{number(1), number(0)}};
    const SymbolicSeriesSolution solution = ode_solve_power_series(spec);
    check(solution.failure == FailureKind::None && solution.recurrence_verified,
          "[CONTRACT] serie de coeficientes inteiros fecha com verificacao independente");
    // Solução fechada real: y = (1+x)·e^{−x} ⇒ c₂=−1/2, c₃=1/3, c₄=−1/8 ⇒ D_k = k!·c_k.
    check(expr_equal(solution.derivative_values[2], number(-1)), "[CONTRACT] D₂ = −1 exato em Q");
    check(expr_equal(solution.derivative_values[3], number(2)), "[CONTRACT] D₃ = 2 exato em Q");
    check(expr_equal(solution.derivative_values[4], number(-3)),
          "[CONTRACT] D₄ = −3 exato em Q (cruzado com (1+x)e^{-x}: 4!·(−1/8))");
  });

  run([&a, &b] {
    // [CONTRACT] Portoes de entrada: teto declarado e tamanho de dados — recusa nomeada, nunca trava.
    OdePowerSeriesSpec too_many{{number(1), number(0), number(1)}, Expression(), Expression(),
                                kOdePowerSeriesMaxTerms + 1, std::vector<Expression>{a, b}};
    check(ode_solve_power_series(too_many).failure == FailureKind::InvalidArgument,
          "[CONTRACT] terms acima do teto declarado recusa InvalidArgument");
    OdePowerSeriesSpec zero_terms{{number(1), number(0), number(1)}, Expression(), Expression(), 0,
                                  std::vector<Expression>{a, b}};
    check(ode_solve_power_series(zero_terms).failure == FailureKind::InvalidArgument,
          "[CONTRACT] terms=0 recusa InvalidArgument");
    OdePowerSeriesSpec wrong_data{{number(1), number(0), number(1)}, Expression(), Expression(), 6,
                                  std::vector<Expression>{a}};
    check(ode_solve_power_series(wrong_data).failure == FailureKind::InvalidArgument,
          "[CONTRACT] initial_data menor que a ordem recusa InvalidArgument (dados nao inventados)");
    OdePowerSeriesSpec too_small{{number(1)}, Expression(), Expression(), 4, std::vector<Expression>{}};
    check(ode_solve_power_series(too_small).failure == FailureKind::InvalidArgument,
          "[CONTRACT] menos de dois coeficientes (ordem < 1) recusa InvalidArgument");
  });

  run([] {
    // [OAD-106] terms == ordem: nenhuma derivada >= ordem foi gerada pela recorrencia, logo o
    // laco de re-conferencia e vazio. recurrence_verified=false DELIBERADO (nada conferido),
    // com failure=None e serie presente — nao um `true` vacuo, nao uma recusa.
    OdePowerSeriesSpec vacuous{{number(1), number(1)}, Expression(), Expression(), 1,
                               std::vector<Expression>{number(2)}};   // y'+y=0, y(0)=2, terms=1
    const SymbolicSeriesSolution solution = ode_solve_power_series(vacuous);
    check(solution.failure == FailureKind::None && !solution.series.is_null(),
          "[OAD-106] y'+y=0 com terms==ordem publica serie sem recusa");
    check(!solution.recurrence_verified,
          "[OAD-106] terms<=ordem: recurrence_verified=false por vacuidade declarada (nenhuma "
          "derivada >= ordem a re-conferir), nao por falha");
  });

  run([] {
    // [CONTRACT] Fora da classe declarada: coeficiente nao-racional e lider nulo ⇒ NotSupported.
    OdePowerSeriesSpec irrational{{constant("pi"), number(0), number(1)}, Expression(), Expression(), 4,
                                  std::vector<Expression>{symbol("A"), symbol("B")}};
    check(ode_solve_power_series(irrational).failure == FailureKind::NotSupported,
          "[CONTRACT] coeficiente nao-racional recusa NotSupported");
    OdePowerSeriesSpec null_leading{{number(1), number(0), number(0)}, Expression(), Expression(), 4,
                                    std::vector<Expression>{symbol("A"), symbol("B")}};
    check(ode_solve_power_series(null_leading).failure == FailureKind::NotSupported,
          "[CONTRACT] lider nulo (ordem declarada falsa) recusa NotSupported");
    OdePowerSeriesSpec symbolic_point{{number(1), number(0), number(1)}, Expression(), symbol("c"), 4,
                                      std::vector<Expression>{symbol("A"), symbol("B")}};
    check(ode_solve_power_series(symbolic_point).failure == FailureKind::NotSupported,
          "[CONTRACT] ponto de expansao nao-racional recusa NotSupported (classe declarada e Q)");
  });
}

// ---------------------------------------------------- OAF-005 IVP via Laplace (fatia primeira ordem)
bool laplace_solution_matches(const Expression& actual, const Expression& expected) {
  if (actual.is_null()) return false;
  const auto diff = full_simplify(actual - expected);
  if (const auto d = diff.try_rational()) return d->is_zero();
  return equivalent(expand(actual), expand(expected)) ||
         equivalent(expand(full_simplify(actual)), expand(full_simplify(expected)));
}
OdeSpec laplace_first_order(Expression a, Expression f) {
  OdeSpec spec;
  spec.kind = OdeClass::FirstOrderLinear;
  spec.order = 1;
  spec.px = std::move(a);
  spec.qx = std::move(f);
  return spec;
}
void suite_ode_families_laplace_first_order() {
  run([] {
    // Pin C-F18: y' + y = 1, y(0)=0 -> 1 - exp(-x).
    const SymbolicIvResult r = ode_solve_ivp_laplace(laplace_first_order(number(1), number(1)),
                                                     {{0, number(0), number(0)}});
    const Expression expected = make_add({number(1),
                                          make_mul({number(-1), exp(make_mul({number(-1), X()}))})});
    check(r.failure == FailureKind::None && r.determined && !r.inconsistent &&
              laplace_solution_matches(r.solution, expected),
          "[C-F18] y'+y=1, y(0)=0 -> 1-exp(-x) via Laplace");
  });
  run([] {
    // Pin C-F18: y' + 2y = x, y(0)=1 -> x/2 - 1/4 + (5/4)exp(-2x).
    const SymbolicIvResult r = ode_solve_ivp_laplace(laplace_first_order(number(2), X()),
                                                     {{0, number(0), number(1)}});
    const Expression expected = make_add({make_mul({rational(1, 2), X()}), rational(-1, 4),
                                          make_mul({rational(5, 4), exp(make_mul({number(-2), X()}))})});
    check(r.failure == FailureKind::None && r.determined &&
              laplace_solution_matches(r.solution, expected),
          "[C-F18] y'+2y=x, y(0)=1 -> x/2-1/4+(5/4)exp(-2x) via Laplace");
  });
  run([] {
    // Quadrática irredutível: y' + y = sin(x), y(0)=0 -> (sin x - cos x + exp(-x))/2.
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_first_order(number(1), make_fn(FnKind::Sin, {X()})), {{0, number(0), number(0)}});
    const Expression expected = make_mul({rational(1, 2),
                                          make_add({make_fn(FnKind::Sin, {X()}),
                                                    make_mul({number(-1), make_fn(FnKind::Cos, {X()})}),
                                                    exp(make_mul({number(-1), X()}))})});
    check(r.failure == FailureKind::None && r.determined &&
              laplace_solution_matches(r.solution, expected),
          "[C-F18] y'+y=sin(x), y(0)=0 -> (sin-cos+exp(-x))/2 (fracao parcial quadratica)");
  });
  run([] {
    // Raízes lineares distintas e ressonância: exp(2x) e exp(-x).
    const SymbolicIvResult distinct = ode_solve_ivp_laplace(
        laplace_first_order(number(1), exp(make_mul({number(2), X()}))), {{0, number(0), number(0)}});
    const Expression expected_distinct = make_mul({rational(1, 3),
                                                   make_add({exp(make_mul({number(2), X()})),
                                                             make_mul({number(-1), exp(make_mul({number(-1), X()}))})})});
    check(distinct.failure == FailureKind::None &&
              laplace_solution_matches(distinct.solution, expected_distinct),
          "[C-F18] y'+y=exp(2x), y(0)=0 -> (exp(2x)-exp(-x))/3");
    const SymbolicIvResult resonance = ode_solve_ivp_laplace(
        laplace_first_order(number(1), exp(make_mul({number(-1), X()}))), {{0, number(0), number(0)}});
    const Expression expected_res = make_mul({X(), exp(make_mul({number(-1), X()}))});
    check(resonance.failure == FailureKind::None &&
              laplace_solution_matches(resonance.solution, expected_res),
          "[C-F18] ressonancia y'+y=exp(-x), y(0)=0 -> x*exp(-x) (fator (s+1)^2)");
  });
  // Segunda ordem via Laplace é coberta pela suite dedicada
  // suite_ode_families_laplace_second_order (abaixo) — o antigo pin de
  // recusa NotSupported para ordem 2 foi substituído por pins de sucesso.
  run([] {
    // [CONTRACT] Validação de forma roda ANTES da capacidade: canais distinguíveis.
    OdeSpec order_zero;
    order_zero.kind = OdeClass::ConstantCoefficients;
    order_zero.order = 0;
    order_zero.coeffs = {number(1)};
    const std::vector<OdeInitialValue> one{{0, number(0), number(0)}};
    const OdeSpec valid = laplace_first_order(number(1), X());
    check(ode_solve_ivp_laplace(order_zero, {}).failure == FailureKind::InvalidArgument,
          "[CONTRACT] ordem < 1 recusa InvalidArgument");
    // Spec VALIDA (FirstOrderLinear y'+y=x) sem nenhuma condição: a recusa tem de vir da
    // ausência de condições, não da ordem < 1 de order_zero acima.
    check(ode_solve_ivp_laplace(valid, {}).failure == FailureKind::InvalidArgument,
          "[CONTRACT] IVP sem condicao recusa InvalidArgument (nao eh IVP)");
    OdeInitialValue broken{0, Expression(), number(0)};
    check(ode_solve_ivp_laplace(valid, {broken}).failure == FailureKind::InvalidArgument,
          "[CONTRACT] condicao com ponto ausente recusa InvalidArgument");
    check(ode_solve_ivp_laplace(valid, one).failure == FailureKind::None,
          "[CONTRACT] y'+y=x, y(0)=0 agora resolve via Laplace (nao recusa de capacidade)");
    check(ode_solve_ivp_laplace(laplace_first_order(X(), number(1)), one).failure ==
              FailureKind::NotSupported,
          "[CONTRACT] coeficiente variavel px=x recusa NotSupported");
    check(ode_solve_ivp_laplace(valid, {{0, number(1), number(0)}}).failure ==
              FailureKind::NotSupported,
          "[CONTRACT] condicao em x=1 (Laplace exige y(0)) recusa NotSupported");
    check(ode_solve_ivp_laplace(valid, {{0, number(0), symbol("c")}}).failure ==
              FailureKind::NotSupported,
          "[CONTRACT] y0 simbolico recusa NotSupported");
    check(ode_solve_ivp_laplace(laplace_first_order(number(1), make_fn(FnKind::Log, {X()})), one).failure ==
              FailureKind::NotSupported,
          "[CONTRACT] f=log(x) fora da tabela de Laplace recusa NotSupported");
  });
}

// ---------------------------------------------------- OAF-005 IVP via Laplace (ordem 2)
OdeSpec laplace_second_order(std::vector<Expression> coeffs, Expression f) {
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = std::move(coeffs);   // {a0, a1, a2} multiplicando y, y', y''
  spec.qx = std::move(f);             // nulo = forçante zero
  return spec;
}
void suite_ode_families_laplace_second_order() {
  run([] {
    // Pin: y''+y=0, y(0)=1, y'(0)=0 -> cos(x). (L{y''} = s^2 Y - s·1 - 0.)
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_second_order({number(1), number(0), number(1)}, Expression()),
        {{0, number(0), number(1)}, {1, number(0), number(0)}});
    check(r.failure == FailureKind::None && r.determined && !r.inconsistent &&
              laplace_solution_matches(r.solution, make_fn(FnKind::Cos, {X()})),
          "[C-F18/2] y''+y=0, y(0)=1, y'(0)=0 -> cos(x) via Laplace");
  });
  run([] {
    // Pin (forçante explícita zero + y'(0)≠0): y''+y=0, y(0)=0, y'(0)=1 -> sin(x).
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_second_order({number(1), number(0), number(1)}, number(0)),
        {{0, number(0), number(0)}, {1, number(0), number(1)}});
    check(r.failure == FailureKind::None && r.determined &&
              laplace_solution_matches(r.solution, make_fn(FnKind::Sin, {X()})),
          "[C-F18/2] y''+y=0, y(0)=0, y'(0)=1 -> sin(x) via Laplace");
  });
  run([] {
    // Pin: y''+2y'+y=sin(x), y(0)=0, y'(0)=0 -> ((1+x)·exp(-x) - cos(x))/2.
    // Frações parciais com (s+1)^2 e quadrática irredutível s^2+1.
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_second_order({number(1), number(2), number(1)},
                             make_fn(FnKind::Sin, {X()})),
        {{0, number(0), number(0)}, {1, number(0), number(0)}});
    const Expression expected = make_mul({rational(1, 2),
                                          make_add({make_mul({make_add({number(1), X()}),
                                                              exp(make_mul({number(-1), X()}))}),
                                                    make_mul({number(-1),
                                                              make_fn(FnKind::Cos, {X()})})})});
    check(r.failure == FailureKind::None && r.determined &&
              laplace_solution_matches(r.solution, expected),
          "[C-F18/2] y''+2y'+y=sin(x), y(0)=0, y'(0)=0 -> ((1+x)exp(-x)-cos(x))/2 via Laplace");
  });
  run([] {
    // Pin: y''=x, y(0)=0, y'(0)=0 -> x^3/6. (Y(s) = 1/s^4.)
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_second_order({number(0), number(0), number(1)}, X()),
        {{0, number(0), number(0)}, {1, number(0), number(0)}});
    const Expression expected = make_mul({rational(1, 6), make_pow(X(), number(3))});
    check(r.failure == FailureKind::None && r.determined &&
              laplace_solution_matches(r.solution, expected),
          "[C-F18/2] y''=x, y(0)=0, y'(0)=0 -> x^3/6 via Laplace");
  });
  run([] {
    // [CONTRACT] Forçante fora da tabela de Laplace: recusa nomeada
    // FailureKind::NotSupported (tabela: laplace_out_of_table), sem palpite.
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_second_order({number(1), number(0), number(1)},
                             make_fn(FnKind::Log, {X()})),
        {{0, number(0), number(0)}, {1, number(0), number(0)}});
    check(r.failure == FailureKind::NotSupported && !r.determined &&
              !r.inconsistent && r.solution.is_null(),
          "[CONTRACT] y''+y=log(x) recusa NotSupported (forçante fora da tabela de Laplace)");
  });
  run([] {
    // [CONTRACT] Coeficiente não-constante: recusa nomeada FailureKind::NotSupported.
    const SymbolicIvResult r = ode_solve_ivp_laplace(
        laplace_second_order({X(), number(0), number(1)}, Expression()),
        {{0, number(0), number(0)}, {1, number(0), number(0)}});
    check(r.failure == FailureKind::NotSupported && !r.determined &&
              !r.inconsistent && r.solution.is_null(),
          "[CONTRACT] y''+x·y=0 recusa NotSupported (coeficiente não-constante coeffs[0]=x)");
  });
  run([] {
    // [CONTRACT] Formas de ordem 2 fora da fatia: faltando y'(0), condição fora
    // de x=0 e ordem >= 3 recusam NotSupported; entrada malformada é distinta.
    const SymbolicIvResult missing_y1 = ode_solve_ivp_laplace(
        laplace_second_order({number(1), number(0), number(1)}, Expression()),
        {{0, number(0), number(0)}});
    check(missing_y1.failure == FailureKind::NotSupported && missing_y1.solution.is_null(),
          "[CONTRACT] ordem 2 sem y'(0) recusa NotSupported (Laplace exige y(0) e y'(0))");
    const SymbolicIvResult off_zero = ode_solve_ivp_laplace(
        laplace_second_order({number(1), number(0), number(1)}, Expression()),
        {{0, number(1), number(0)}, {1, number(0), number(0)}});
    check(off_zero.failure == FailureKind::NotSupported && off_zero.solution.is_null(),
          "[CONTRACT] condição em x=1 recusa NotSupported (Laplace exige x=0)");
    OdeSpec third;
    third.kind = OdeClass::ConstantCoefficients;
    third.order = 3;
    third.coeffs = {number(1), number(0), number(0), number(1)};
    const SymbolicIvResult order_three = ode_solve_ivp_laplace(
        third, {{0, number(0), number(0)}, {1, number(0), number(0)}, {2, number(0), number(0)}});
    check(order_three.failure == FailureKind::NotSupported && order_three.solution.is_null(),
          "[CONTRACT] ordem 3 via Laplace recusa NotSupported (fatia: ordens 1 e 2)");
  });
}

// ------------------------------- PIN DE NAO-REGRESSAO: familias ja resolvidas que as novas usam
void suite_ode_families_non_regression() {
  run([] {
    // [CONTRACT] DirectIntegrate (EDO-006.1): y'' = x continua publicando com prova de residuo.
    OdeSpec spec;
    spec.kind = OdeClass::DirectIntegrate;
    spec.order = 2;
    spec.fx = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.residual_verified && result.failure == FailureKind::None,
          "[CONTRACT-SOLV-006.1] y''=x continua resolvido (familia tocada pela triagem)");
  });

  run([] {
    // [CONTRACT] Separable (EDO-006.2): y' = x·y — a classe que OAF-002 reduz para dentro.
    OdeSpec spec;
    spec.kind = OdeClass::Separable;
    spec.fx = X();
    spec.gy = Y();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.residual_verified && result.implicit_form,
          "[CONTRACT-SOLV-006.2] y'=x*y continua publicando relacao implicita provada");
  });

  run([] {
    // [CONTRACT] FirstOrderLinear (EDO-006.3): y' + y = x — a classe que OAF-003 reduz para dentro.
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = number(1);
    spec.qx = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.residual_verified && result.failure == FailureKind::None,
          "[CONTRACT-SOLV-006.3] y'+y=x continua resolvido por fator integrante");
  });

  run([] {
    // [CONTRACT] ConstantCoefficients (EDO-006.4): y'' + y = 0 segue pela equacao caracteristica.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(1), number(0), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.residual_verified && result.constants.size() == 2,
          "[CONTRACT-SOLV-006.4] y''+y=0 continua com base de duas constantes verificada");
    check(!result.family.is_null(), "[CONTRACT-SOLV-006.4] familia homogênea presente");
  });

  /* [CONTRACT-SOLV-006.4/RADICAL] Par conjugado com raiz IRROACIONAL fecha pela construção direta
   * (arbitragem do dono: √Δ irracional não é condição de falha). Este pin exige o FECHAMENTO — não
   * basta o veredicto: antes da correção EDO-2A/DEN, 1/(2a) saía como (den·2)/num e beta ficava
   * escalado por 4; a tentativa direta nunca provava e a recusa caía no caminho genérico, então um
   * pin de veredicto sozinho NUNCA viu o defeito. Aqui a família é a identidade esperada, exata. */
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {rational(2, 5), number(0), number(1)};   // y'' + (2/5)y = 0
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT-SOLV-006.4/RADICAL] y''+(2/5)y=0 fecha com prova de resíduo");
    if (result.constants.size() != 2u || result.family.is_null()) {
      check(false, "[CONTRACT-SOLV-006.4/RADICAL] família ausente ou constantes incompletas");
      return;
    }
    const Expression beta = pow(rational(2, 5), rational(1, 2));   // √(2/5)
    const Expression expected = make_add({
        make_mul({symbol(result.constants[0]), make_fn(FnKind::Cos, {make_mul({beta, X()})})}),
        make_mul({symbol(result.constants[1]), make_fn(FnKind::Sin, {make_mul({beta, X()})})})});
    check(expr_equal(full_simplify(result.family), full_simplify(expected)),
          "[CONTRACT-SOLV-006.4/RADICAL] família é C1·cos(√(2/5)x)+C2·sin(√(2/5)x)");
  });

  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(2), number(0), number(1)};   // y'' + 2y = 0 → β=√2
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT-SOLV-006.4/RADICAL] y''+2y=0 fecha com prova de resíduo");
    if (result.constants.size() != 2u || result.family.is_null()) {
      check(false, "[CONTRACT-SOLV-006.4/RADICAL] família ausente ou constantes incompletas");
      return;
    }
    const Expression sqrt2 = pow(number(2), rational(1, 2));
    const Expression expected = make_add({
        make_mul({symbol(result.constants[0]), make_fn(FnKind::Cos, {make_mul({sqrt2, X()})})}),
        make_mul({symbol(result.constants[1]), make_fn(FnKind::Sin, {make_mul({sqrt2, X()})})})});
    check(expr_equal(full_simplify(result.family), full_simplify(expected)),
          "[CONTRACT-SOLV-006.4/RADICAL] família é C1·cos(√2 x)+C2·sin(√2 x)");
  });

  run([] {
    // Envelope REAL (b≠0): y''+y'+y=0 → α=−1/2, β=√3/2; família e^{−x/2}(C1cos+ C2sen).
    // É ESTE caso que pega o defeito EDO-2A/DEN em inv_2a: com (den·2)/num, α saía −2 em vez de
    // −1/2 e o envelope não fechava o resíduo (medido com o bug revertido: este bloco falha).
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(1), number(1), number(1)};   // y'' + y' + y = 0
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT-SOLV-006.4/RADICAL] y''+y'+y=0 fecha com prova de resíduo");
    if (result.constants.size() != 2u || result.family.is_null()) {
      check(false, "[CONTRACT-SOLV-006.4/RADICAL] família ausente ou constantes incompletas");
      return;
    }
    const Expression alpha = make_mul({rational(-1, 2), X()});
    const Expression envelope = exp(alpha);
    /* β sai canonicamente como √(−Δ/(2a)²) = √(3/4) — MATOMATICAMENTE √3/2, mas a comparação é
     * ESTRUTURAL (expr_equal), então o pin casa a forma canônica da casa, não uma forma equivalente. */
    const Expression beta = pow(rational(3, 4), rational(1, 2));
    const Expression expected = make_add({
        make_mul({make_mul({envelope, symbol(result.constants[0])}),
                  make_fn(FnKind::Cos, {make_mul({beta, X()})})}),
        make_mul({make_mul({envelope, symbol(result.constants[1])}),
                  make_fn(FnKind::Sin, {make_mul({beta, X()})})})});
    check(expr_equal(full_simplify(result.family), full_simplify(expected)),
          "[CONTRACT-SOLV-006.4/RADICAL] família é e^(−x/2)(C1·cos(√(3/4)x)+C2·sin(√(3/4)x))");
  });

  run([] {
    // Δ>0 irracional: exponenciais com raízes (−b±√Δ)/(2a) simbólicas — sem zero vazado no expoente.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(-2), number(0), number(1)};   // y'' − 2y = 0 → r=±√2
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT-SOLV-006.4/RADICAL] y''−2y=0 fecha com prova de resíduo");
    const std::string dumped = format(result.family);
    // REVIEW(contract)[LIKELY]: y''-2y=0 -> only failure/residual and absence of "add(0" in the dump; expected family asserted (C1 e^{sqrt2 x}+C2 e^{-sqrt2 x}) like the sqrt(2/5) and sqrt(3/4) cases.
    check(dumped.find("add(0") == std::string::npos,
          "[CONTRACT-SOLV-006.4/RADICAL] expoente sem parcela nula add(0,...)");
  });

  run([] {
    // [CONTRACT] Os nomes de diagnostico sao literal estavel (superficie publica de log/grep).
    check(std::string(ode_family_name(OdeFamily::ExactDifferential)) == "exact-differential",
          "[CONTRACT] ode_family_name(exact-differential) estavel");
    check(std::string(ode_family_name(OdeFamily::HomogeneousFirstOrder)) == "homogeneous-first-order",
          "[CONTRACT] ode_family_name(homogeneous-first-order) estavel");
    check(std::string(ode_family_name(OdeFamily::Bernoulli)) == "bernoulli",
          "[CONTRACT] ode_family_name(bernoulli) estavel");
    check(std::string(ode_family_name(OdeFamily::PowerSeriesLocal)) == "power-series-local",
          "[CONTRACT] ode_family_name(power-series-local) estavel");
    check(std::string(ode_family_name(OdeFamily::LaplaceInitialValue)) == "laplace-initial-value",
          "[CONTRACT] ode_family_name(laplace-initial-value) estavel");
    check(std::string(ode_family_name(OdeFamily::Unspecified)) == "unspecified",
          "[CONTRACT] Unspecified tem literal proprio: nesta superficie NAO ha deteccao automatica");
  });
}

// [D28] Cúbicas com par conjugado complexo: y''' - y = 0 (raízes 1, -1/2 ± i√3/2) e
// y''' + 2y'' + 2y' + y = 0 (raízes -1, -1/2 ± i√3/2) fecham via par construído de Cardano.
void suite_ode_families_cubic_complex_pair() {
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 3;
    spec.coeffs = {number(-1), number(0), number(0), number(1)};  // -y + y'''
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[D28] y'''-y=0 fecha com residuo provado (par conjugado complexo)");
    if (result.constants.size() != 3u || result.family.is_null()) {
      check(false, "[D28] familia ausente ou constantes incompletas");
      return;
    }
    // Família: C_a·e^x + e^(−x/2)·(C_b·cos(βx) + C_c·sin(βx)), β = √3/2. A ordem das
    // constantes segue o solve() da cúbica (não é pinada) e β pode sair como √(3/4) ou
    // √3/2 — o pin tenta as permutações das constantes e as duas grafias de β.
    const Expression envelope = exp(make_mul({rational(-1, 2), X()}));
    const Expression betas[] = {pow(rational(3, 4), rational(1, 2)),
                                make_mul({pow(number(3), rational(1, 2)), rational(1, 2)}),
                                make_mul({rational(1, 2), pow(number(3), rational(1, 2))})};
    std::array<std::size_t, 3> permutation{0, 1, 2};
    bool family_matches = false;
    do {
      for (const Expression& beta : betas) {
        const Expression expected = make_add({
            make_mul({symbol(result.constants[permutation[0]]), exp(X())}),
            make_mul({make_mul({envelope, symbol(result.constants[permutation[1]])}),
                      make_fn(FnKind::Cos, {make_mul({beta, X()})})}),
            make_mul({make_mul({envelope, symbol(result.constants[permutation[2]])}),
                      make_fn(FnKind::Sin, {make_mul({beta, X()})})})});
        if (expr_equal(full_simplify(result.family), full_simplify(expected))) {
          family_matches = true;
          break;
        }
      }
    } while (!family_matches && std::next_permutation(permutation.begin(), permutation.end()));
    check(family_matches,
          "[D28] família é C·e^x + e^(−x/2)(C·cos(√3 x/2) + C·sin(√3 x/2)) (raízes 1, −1/2 ± i√3/2)");
  });
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 3;
    spec.coeffs = {number(1), number(2), number(2), number(1)};  // y + 2y' + 2y'' + y'''
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[D28] y'''+2y''+2y'+y=0 fecha com residuo provado");
    check(result.constants.size() == 3, "[D28] tres constantes independentes na familia");
  });
}

// E-02 (exemplar ode_exact, só esta face): FixConstantsResult carrega `refusal`
// tipado; `reason` é a projeção literal dele via fix_constants_refusal_name().
void suite_fix_constants_typed_refusal() {
  run([] {
    check(FixConstantsResult{}.refusal == FixConstantsRefusal::None &&
              FixConstantsResult{}.reason == FailureDetail::None,
          "E-02 default: sem recusa ⇒ refusal None e reason nullptr");
    check(fix_constants_refusal_name(FixConstantsRefusal::None) == nullptr &&
              std::string(fix_constants_refusal_name(FixConstantsRefusal::NonlinearConstant)) ==
                  "nonlinear_constant",
          "E-02 fix_constants_refusal_name: None ⇒ nullptr, NonlinearConstant ⇒ literal");
    // Família C1^2: dependência não-linear ⇒ recusa tipada (antes: só string).
    const FixConstantsResult nonlinear = fix_constants(
        make_pow(symbol("C1"), number(2)), X(), {{0, number(0), number(0)}});
    check(nonlinear.failure == FailureKind::NotSupported &&
              nonlinear.refusal == FixConstantsRefusal::NonlinearConstant &&
              nonlinear.reason == FailureDetail::NonlinearConstant,
          "E-02 C1^2 ⇒ refusal NonlinearConstant com reason projetado");
    // DEC-13: 0^0 na família ⇒ ZeroPowZero, nunca dobrado.
    const FixConstantsResult zero_pow_zero = fix_constants(
        make_add({symbol("C1"), make_pow(number(0), number(0))}), X(),
        {{0, number(0), number(0)}});
    check(zero_pow_zero.failure == FailureKind::NotSupported &&
              zero_pow_zero.refusal == FixConstantsRefusal::ZeroPowZero &&
              zero_pow_zero.reason == FailureDetail::ZeroPowZero,
          "E-02 0^0 ⇒ refusal ZeroPowZero (DEC-13) com reason projetado");
  });
}

}  // namespace
}  // namespace symmath::testing

// Fora do namespace: o macro SYM_MATH_REGISTER cola o nome da funcao num identificador proprio, o
// que exige nome simples (mesma forma de tests/core_expression_test.cpp).
int symmath_suite_ode_families() {
  using namespace symmath::testing;
  scenario("ode_families/exact_differential", suite_ode_families_exact_differential);
  scenario("ode_families/homogeneous", suite_ode_families_homogeneous);
  scenario("ode_families/bernoulli", suite_ode_families_bernoulli);
  scenario("ode_families/power_series", suite_ode_families_power_series);
  scenario("ode_families/laplace_first_order", suite_ode_families_laplace_first_order);
  scenario("ode_families/laplace_second_order", suite_ode_families_laplace_second_order);
  scenario("ode_families/non_regression", suite_ode_families_non_regression);
  scenario("ode_families/cubic_complex_pair", suite_ode_families_cubic_complex_pair);
  scenario("fix_constants/typed_refusal", suite_fix_constants_typed_refusal);
  return report("OK suites ode_families");
}

SYM_MATH_REGISTER("ode_families", "ode_families", symmath_suite_ode_families)