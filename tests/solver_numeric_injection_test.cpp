// solver_numeric_injection — [F-implementação] injeção de payloads da ilha Numeric (~D29) nas faces
// de solve(). Medido antes de pinar (relato do dono: "o que acontece se um Numeric for injetado
// onde se esperava Rational?"): o canal EXATO aceita estruturalmente onde a matemática vale para
// QUALQUER domínio de coeficiente, e recusa por nome onde o PROCEDIMENTO DE DECISÃO exige Q.
#include "harness.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/failure.hpp>
#include <symmath/core/format.hpp>
#include <symmath/core/numeric_value.hpp>
#include <symmath/numeric/value.hpp>
#include <symmath/solver/solve.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression number_from_rational(const Rational& value);

Expression X() { return symbol("x"); }
Expression approx(double value) { return approximate(Numeric{value}); }

std::string dump_solution(const SolutionSet& set) {
  if (set.solutions.empty()) return "<sem-solucao>";
  char buf[1024];
  format_into(set.solutions.front()[0].to, buf, sizeof(buf));
  return std::string(buf);
}

void scenario_canais_estruturais_aceitam() {
  // Zeros de sin: sin(a·x)=0 ⇔ a·x=kπ vale PARA TODO a≠0 — completude estrutural independente do
  // domínio do coeficiente; a obrigação de não-degenerescência VIAJA na condição (medido).
  const Expression trig_eq = cond_equal(make_fn(FnKind::Sin, {make_mul({approx(2.0), X()})}), number(0));
  const SolutionSet trig = solve({trig_eq}, {X()});
  check(trig.status == SolveStatus::Complete && !trig.solutions.empty(),
        "[inject] sin(~2·x)=0 publica família COMPLETA — a validade é estrutural, não aritmética");
  check(dump_solution(trig).find("~2") != std::string::npos,
        "[inject] o payload ~ viaja DENTRO da família publicada (rotulo ~ visível no formato)");
  bool zero_obrigacao = format(trig.conditions).find("nonzero(") != std::string::npos;
  check(zero_obrigacao,
        "[inject] nonzero(~slope) acompanha a publicação — obrigação de não-degenerescência declarada");

  // Linear: inversão de corpo vale sobre qualquer coeficiente ≠ 0 (medido: -1/~0.5 completo).
  const Expression linear_eq =
      cond_equal(make_add({make_mul({approx(0.5), X()}), number(1)}), number(0));
  const SolutionSet linear = solve({linear_eq}, {X()});
  check(linear.status == SolveStatus::Complete && dump_solution(linear).find("~0.5") != std::string::npos,
        "[inject] equação linear com ~ publica inversão estrutural (canal exato NÃO corrompe)");

  // Quadrática com ~: a fórmula de Bhaskara é composicional — raízes saem em forma radical com o
  // payload dentro (medido: par ± com ~2 no discriminante).
  const Expression quad_eq =
      cond_equal(make_add({make_mul({approx(2.0), make_pow(X(), number(2))}), number(-2)}), number(0));
  const SolutionSet quad = solve({quad_eq}, {X()});
  check(quad.status == SolveStatus::Complete && quad.failure == FailureKind::None &&
            quad.solutions.size() == 2,
        "[inject] quadrática com ~ publica AS DUAS raízes da fórmula composicional");
  if (quad.solutions.size() == 2) {
    int seen_one = 0, seen_minus_one = 0;
    for (const auto& solution : quad.solutions) {
      // A forma radical com ~ não colapsa a ±1 por simplify nem por n_value
      // (recusa ~ em radical); substitui ~2 por 2 exato e simplifica.
      const Expression exactified = substitute(simplify(solution.front().to),
                                               {{approx(2.0), number(2)}});
      const Expression reduced = simplify(exactified);
      const bool is_one = reduced == number(1);
      const bool is_minus_one = reduced == number(-1);
      seen_one += is_one ? 1 : 0;
      seen_minus_one += is_minus_one ? 1 : 0;
      check(is_one || is_minus_one,
            "[inject] cada raiz de ~2*x^2-2 vira +1 ou -1 ao exatificar ~2: " +
                format(reduced));
    }
    check(seen_one == 1 && seen_minus_one == 1,
          "[inject] ~2*x^2-2: os dois valores 1 e -1 ocorrem, cada um uma vez");
  }
}

void scenario_obrigacao_nonzero_pivos() {
  // [FOLLOW-UP EXECUTADO] O gap de assimetria foi FECHADO: pivôs com payload ~ agora carregam a
  // obrigação Nonzero(líder) nas rotas linear E quadrática (antes o gate olhava apenas Symbol e as
  // condições saíam vazias — medido e pinado como CHARACTERIZATION; ver histórico do commit).
  const Expression linear_eq =
      cond_equal(make_add({make_mul({approx(0.5), X()}), number(1)}), number(0));
  const SolutionSet linear = solve({linear_eq}, {X()});
  check(linear.status == SolveStatus::Complete && linear.failure == FailureKind::None &&
            linear.solutions.size() == 1 && linear.conditions.has_nonzero(approx(0.5)) &&
            format(linear.conditions).find("nonzero(~0.500000)") != std::string::npos,
        "[inject-fix] rota linear emite nonzero(~0.500000) sobre o pivô exato — dupla simétrica "
        "com a família de zeros");
  if (!linear.solutions.empty()) {
    const std::string root_text = format(linear.solutions.front().front().to);
    check(root_text.find("-1") != std::string::npos &&
              root_text.find("~0.500000") != std::string::npos,
          "[inject-fix] raiz linear e -1/~0.5: " + root_text);
  }

  const Expression quad_eq =
      cond_equal(make_add({make_mul({approx(2.0), make_pow(X(), number(2))}), number(-2)}), number(0));
  const SolutionSet quad = solve({quad_eq}, {X()});
  check(format(quad.conditions).find("nonzero(") != std::string::npos,
        "[inject-fix] rota quadrática formal emite nonzero(~líder) — obrigação da inversão declarada");
}

void scenario_reconhecer_de_volta_funciona() {
  // O CICLO completo medido: payload → reconhecer-racional (frações contínuas) → representante
  // exato → canal exato resolve normalmente. Reconhecer NÃO-promove a [exato]: quem consome
  // continua decidindo o rótulo (semântica estimada do recognize_racional).
  const auto recognized = recognize_rational(0.5, 1e-12, 100);
  check(recognized.representative.has_value() && *recognized.representative == Rational(1, 2),
        "[inject] recognize_racional devolve 1/2 normalizado para o payload 0.5");
  if (!recognized.representative) return;
  const Expression restored =
      cond_equal(make_add({make_mul({number_from_rational(*recognized.representative), X()}), number(1)}),
                 number(0));
  const SolutionSet solved = solve({restored}, {X()});
  check(solved.status == SolveStatus::Complete && dump_solution(solved) == "-2",
        "[inject] representante reconhecido entra no canal exato e resolve (-2)");
}

Expression number_from_rational(const Rational& value) {
  return rational(value.numerator().to_long_long(), value.denominator().to_long_long());
}

}  // namespace

static int symmath_suite_solver_numeric_injection() {
  std::cout << "SymMath — SOLVER × NUMERIC-INJECTION (canais estruturais vs portões de decisão)\n";
  scenario("canais_estruturais_aceitam", scenario_canais_estruturais_aceitam);
  scenario("obrigacao_nonzero_pivos", scenario_obrigacao_nonzero_pivos);
  scenario("reconhecer_de_volta_funciona", scenario_reconhecer_de_volta_funciona);
  return report("solver-numeric-injection valida a fronteira medida");
}

SYM_MATH_REGISTER("solver_numeric_injection", "solver", symmath_suite_solver_numeric_injection)