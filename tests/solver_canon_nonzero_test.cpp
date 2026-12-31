// solver_canon_nonzero -- [CANON-NONZERO-SOLVER] o canal de condicoes do solver e das familias de
// EDO publica a forma CANÔNICA dos zeros: nonzero(b), nunca nonzero(b^e) com e racional nao-zero.
//
// POR QUE ESTE ARQUIVO EXISTE (regra ja codificada no calculus em 632e9c6):
//   src/calculus/integ_detail.cpp publish_restricted_pole aplica peel_power_base antes de publicar:
//   os zeros/singularidades de b^e com e RACIONAL NAO-NULO sao as de b, logo nonzero(x^2) vira
//   nonzero(x) sem perder singularidade. A mesma regra vale para TODO emissor que INFERE obrigacao
//   de dominio — ate aqui apenas o calculus cumpria. Medido ANTES deste fix (REPL host, HEAD
//   c445a2e + port fixes):
//     solve(sqrt(a)*x + 1 == 0, x)         -> nonzero(a^(1/2))     [peelable]
//     solve(sqrt(a)*x^2 + x == 0, x)       -> nonzero(a^(1/2))     [peelable]
//     solve(sin(sqrt(k)*x) == 0, x)        -> nonzero(k^(1/2))     [peelable]
//     dsolve(D(y,x,2)+sqrt(k)*y==0,y)      -> nonzero(k^(1/2))     [peelable]
//   Pins RED-FIRST: escritos contra o comportamento MEDIDO acima; so ficam verdes depois da
//   normalizacao compartilhada (src/internal/nonzero_canon.hpp, chamada nos sitios de publicacao).
// CONTROLES NEGATIVOS (nao-regressao): sujeito que NAO e potencia (Fn, Add, Symbol) continua
// VERBATIM — a normalizacao nao reescreve o que nao é peelavel, e o caso ja-canônico k^2
// (nonzero(k)) permanece intacto.
#include "harness.hpp"

#include "internal/nonzero_canon.hpp"   // regra compartilhada — pinada direto, sem espelho manual

#include <symmath/core/assumptions.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/format.hpp>
#include <symmath/solver/ode_exact.hpp>
#include <symmath/solver/solve.hpp>

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression K() { return symbol("k"); }
Expression A() { return symbol("a"); }

// INVARIANT GLOBAL do canal: nenhum item Nonzero publicado pode ter sujeito peelável — se
// peel_nonzero_subject muda o sujeito, a publicacao esta na forma errada (defeito medido acima).
bool publishes_peelable_form(const Assumptions& conditions, std::string* offender) {
  for (const Assumption& item : conditions.items()) {
    if (item.kind != PredicateKind::Nonzero) continue;
    const Expression peeled = symmath::detail::peel_nonzero_subject(item.subject);
    if (!(peeled == item.subject)) {
      if (offender != nullptr) *offender = format(item.subject);
      return true;
    }
  }
  return false;
}

// --- Pin direto da regra compartilhada (sem passar por motor) -------------------------------
void scenario_peel_unitario() {
  // Premissa estrutural: sqrt(b) É uma potencia de expoente racional 1/2 — sem isso o pin abaixo
  // seria sobre outra coisa (medido: identity_of(AlgebraicNodeType::Pow) com dois argumentos).
  check(sqrt(K()).type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(sqrt(K())) == 2u,
        "[canon-nonzero] premissa: sqrt(k) e represented como Pow(base, 1/2)");
  check(symmath::detail::peel_nonzero_subject(sqrt(K())) == K(),
        "[canon-nonzero] peel: sqrt(k) -> k (mesma regra do calculus, commit 632e9c6)");
  check(symmath::detail::peel_nonzero_subject(make_pow(K(), number(2))) == K(),
        "[canon-nonzero] peel: k^2 -> k (forma citada no proprio enunciado do defecto)");
  // Aninhamento real do REPL: 1/sqrt(k) chega como pow(pow(k,1/2),-1) — duas camadas, mesmo teto.
  const Expression nested = make_pow(sqrt(K()), number(-1));
  check(symmath::detail::peel_nonzero_subject(nested) == K(),
        "[canon-nonzero] peel: pow(pow(k,1/2),-1) -> k (duas camadas descidas)");
  // Expoente ZERO não é evidence de zero da base: b^0 == 1 e a forma permanece VERBATIM.
  check(symmath::detail::peel_nonzero_subject(make_pow(K(), number(0))) == make_pow(K(), number(0)),
        "[canon-nonzero] peel respeita expoente zero: pow(k,0) intacto (DEC-09=A)");
  /* FORMA DO PARSER DO REPL (causa raiz medida): 'sqrt(a)' vira pow(a, mul(1,pow(2,-1))) — o
   * expoente é aritmética exata NÃO dobrada, logo try_rational() é NULL e a tentativa ingênua
   * deixava a forma peelável passar. Sem a dobra canônica o fix NÃO teria pegado no REPL. */
  const Expression parser_sqrt = make_pow(A(), number(1) / number(2));
  check(!ast_arg_at(parser_sqrt, 1).try_rational().has_value(),
        "[canon-nonzero] premissa medida: expoente do parser nao vem como no Rational");
  check(symmath::detail::peel_nonzero_subject(parser_sqrt) == A(),
        "[canon-nonzero] peel dobra o expoente: pow(a, 1/2 do parser) -> a");
  // Nada-a-pelar: Symbol, Add e função nativa voltam IDENTICOS (normalizacao nao é reescrita).
  check(symmath::detail::peel_nonzero_subject(K()) == K(), "[canon-nonzero] simbolo intacto");
  // Add com zero: o termo nulo some e a base da potencia e' pelada (ambas as ordens).
  check(symmath::detail::peel_nonzero_subject(make_add({number(0), make_pow(K(), number(2))})) == K(),
        "[canon-nonzero] peel: 0 + k^2 -> k (Add com zero descido)");
  check(symmath::detail::peel_nonzero_subject(make_add({make_pow(K(), number(2)), number(0)})) == K(),
        "[canon-nonzero] peel: k^2 + 0 -> k (Add com zero descido)");
  // Teto de profundidade: quatro camadas de pow(.,1/2) descem ate k; a quinta para em pow(k,1/2).
  Expression four_deep = K();
  for (int depth = 0; depth < 4; ++depth) four_deep = sqrt(four_deep);
  check(symmath::detail::peel_nonzero_subject(four_deep) == K(),
        "[canon-nonzero] peel: pow(k,1/2) 4-profundo -> k (teto exato)");
  const Expression five_deep = sqrt(four_deep);
  check(symmath::detail::peel_nonzero_subject(five_deep) == sqrt(K()),
        "[canon-nonzero] peel: pow(k,1/2) 5-profundo para em pow(k,1/2) (teto de 4 camadas)");
  const Expression sum = make_add({make_pow(X(), number(2)), number(-1)});
  check(symmath::detail::peel_nonzero_subject(sum) == sum,
        "[canon-nonzero] Add intacto: x^2-1 nao é forma peelável (pin do corpus 43/c45)");
  const Expression sine = make_fn(FnKind::Sin, {K()});
  check(symmath::detail::peel_nonzero_subject(sine) == sine,
        "[canon-nonzero] fn intacta: nonzero(sin(k)) permanece verbatim");
  // Fábrica canônica: sujeito pelado + predicado Nonzero.
  const Assumption assumption = symmath::detail::nonzero_canonical(make_pow(K(), number(2)));
  check(assumption.kind == PredicateKind::Nonzero && assumption.subject == K(),
        "[canon-nonzero] nonzero_canonical(k^2) produz Nonzero(k) — ponto unico de publicacao");
}

// --- Emissor solve(): lider radical em reta e em quadrática paramétrica --------------------
void scenario_solve_lider_radical() {
  const SolutionSet linear = solve({cond_equal(make_add({make_mul({sqrt(A()), X()}), number(1)}),
                                             number(0))},
                                  {X()});
  check(linear.status == SolveStatus::Complete && !linear.solutions.empty(),
        "[canon-nonzero-solver] sqrt(a)*x+1=0 fecha COMPLETO (premissa do pin: sem recusa)");
  check(linear.conditions.has_nonzero(A()),
        "[canon-nonzero-solver] lider sqrt(a) publica nonzero(a) — forma canonica dos zeros");
  check(!linear.conditions.has_nonzero(sqrt(A())),
        "[canon-nonzero-solver] nenhuma publicacao na forma peelável nonzero(sqrt(a))");
  std::string offender;
  check(!publishes_peelable_form(linear.conditions, &offender),
        "[canon-nonzero-solver] invariant: nenhum sujeito peelável no canal");

  /* MESMA equação pela forma que o PARSER do REPL constrói ('sqrt(a)*x+1==0' -> expoente
   * aritmético não dobrado): era exatamente a saída medida no host antes do fix
   * ('nonzero(a^(1 * 2^(-1)))'). Pin fim-a-fim da causa raiz. */
  const SolutionSet linear_parser =
      solve({cond_equal(make_add({make_mul({make_pow(A(), number(1) / number(2)), X()}), number(1)}),
                        number(0))},
            {X()});
  check(linear_parser.status == SolveStatus::Complete && !linear_parser.solutions.empty() &&
            linear_parser.conditions.has_nonzero(A()) &&
            !linear_parser.conditions.has_nonzero(make_pow(A(), number(1) / number(2))) &&
            !linear_parser.conditions.has_nonzero(sqrt(A())),
        "[canon-nonzero-solver] forma do parser (expoente nao dobrado) fecha COMPLETA e publica "
        "somente nonzero(a) — nem a forma do parser nem a dobrada nonzero(sqrt(a))");

  const SolutionSet quadratic =
      solve({cond_equal(make_add({make_mul({sqrt(A()), make_pow(X(), number(2))}), X()}), number(0))},
            {X()});
  check(quadratic.status == SolveStatus::Complete,
        "[canon-nonzero-solver] sqrt(a)*x^2+x=0 fecha COMPLETO (premissa do pin)");
  check(quadratic.conditions.has_nonzero(A()),
        "[canon-nonzero-solver] lider radical da quadrática publica nonzero(a)");
  check(!quadratic.conditions.has_nonzero(sqrt(A())),
        "[canon-nonzero-solver] quadrática sem forma peelável nonzero(sqrt(a))");
}

// --- Emissor trig: rede de zeros com slope radical ----------------------------------------
void scenario_zeros_trig_slope_radical() {
  const SolutionSet trig =
      solve({cond_equal(make_fn(FnKind::Sin, {make_mul({sqrt(K()), X()})}), number(0))}, {X()});
  check(trig.status == SolveStatus::Complete && !trig.solutions.empty(),
        "[canon-nonzero-solver] sin(sqrt(k)*x)=0 publica rede COMPLETA (premissa do pin)");
  check(trig.conditions.has_integer(symbol("n")),
        "[canon-nonzero-solver] parametro da rede continua declarado (integer(n) intacto)");
  check(trig.conditions.has_nonzero(K()),
        "[canon-nonzero-solver] slope sqrt(k) publica nonzero(k) — obrigatoriedade viaja canônica");
  check(!trig.conditions.has_nonzero(sqrt(K())),
        "[canon-nonzero-solver] nenhuma publicação peelável nonzero(sqrt(k)) no canal trig");

  // CONTROLE NEGATIVO: slope que NÃO é potencia (sin(k)) permanece verbatim — a regra nao
  // reescreve o que nao é b^e. Espelha o pin de corpus nonzero(sin(k)).
  const SolutionSet fn_slope =
      solve({cond_equal(make_fn(FnKind::Sin, {make_mul({make_fn(FnKind::Sin, {K()}), X()})}),
                        number(0))},
            {X()});
  check(fn_slope.status == SolveStatus::Complete && !fn_slope.solutions.empty() &&
            fn_slope.conditions.has_nonzero(make_fn(FnKind::Sin, {K()})) &&
            !fn_slope.conditions.has_nonzero(K()),
        "[canon-nonzero-solver] controle: sin(sin(k)*x)=0 fecha COMPLETA e segue verbatim "
        "nonzero(sin(k)) — sem nonzero(k) espurio");
}

// --- Emissor EDO: coeficiente monizado radical + regressão do caso já canônico ------------
void scenario_ode_parametro_radical() {
  OdeSpec radical;
  radical.kind = OdeClass::ParametricCoefficients;
  radical.order = 2;
  radical.coeffs = {sqrt(K()), number(0), number(1)};   // y'' + sqrt(k)·y = 0
  const SymbolicOdeResult r_radical = ode_solve_exact(radical);
  check(r_radical.failure == FailureKind::None && !r_radical.family.is_null(),
        "[canon-nonzero-ode] y''+sqrt(k)y=0 publica familia paramétrica (premissa do pin)");
  check(r_radical.conditions.has_nonzero(K()),
        "[canon-nonzero-ode] coeficiente sqrt(k) publica nonzero(k) — forma canonica");
  check(!r_radical.conditions.has_nonzero(sqrt(K())),
        "[canon-nonzero-ode] nenhuma publicacao peelável nonzero(sqrt(k)) na familia EDO");
  std::string offender;
  const bool ode_clean = !publishes_peelable_form(r_radical.conditions, &offender);
  check(ode_clean, "[canon-nonzero-ode] invariant: canal sem sujeito peelável: " + offender);

  // REGRESSÃO do caso já canônico: y''+k²y=0 continua(publicando) nonzero(k) — pin existente em
  // tests/quantico_1d_test.cpp; a normalização NÃO pode mover este caso.
  OdeSpec squared;
  squared.kind = OdeClass::ParametricCoefficients;
  squared.order = 2;
  squared.coeffs = {make_pow(K(), number(2)), number(0), number(1)};
  const SymbolicOdeResult r_squared = ode_solve_exact(squared);
  check(r_squared.residual_verified && r_squared.constants.size() == 2u,
        "[canon-nonzero-ode] regressão: k^2 continua provado por residuo com 2 constantes");
  check(r_squared.conditions.has_nonzero(K()),
        "[canon-nonzero-ode] regressão: k^2 permanece nonzero(k) (caso ja-canônico intacto)");
}

}  // namespace

static int symmath_suite_solver_canon_nonzero() {
  std::cout << "SymMath — CANAL nonzero CANÔNICO no solver/familias (regra CANON-NONZERO)\n";
  scenario("peel_unitario", scenario_peel_unitario);
  scenario("solve_lider_radical", scenario_solve_lider_radical);
  scenario("zeros_trig_slope_radical", scenario_zeros_trig_slope_radical);
  scenario("ode_parametro_radical", scenario_ode_parametro_radical);
  return report("solver-canon-nonzero valida a forma publicada dos zeros");
}

SYM_MATH_REGISTER("solver_canon_nonzero", "solver", symmath_suite_solver_canon_nonzero)
