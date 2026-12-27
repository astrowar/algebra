// solver_recurrence -- SPRINT-2 F3 [RECURRENCE]: solve_linear_recurrence (D1 cap 6).
//
// WHY THIS FILE EXISTS (pins reais citados; docs/livros/insights_fundamentos_features.md P1;
// D1 cap 6 Thm 6.8 + Sec 6.3-6.4 + gabarito ch018):
//   * Ex 6.9 a_n = a_{n-1} + 6 a_{n-2}, a0=1, a1=8 => a_n = 2*3^n - (-2)^n
//     (checagem do proprio livro: a2 = 14 em ambas as vias);
//   * Ex 6.12 raiz dupla: a_n = 6 a_{n-1} - 9 a_{n-2}, a0=2, a1=3 => (2-n)*3^n;
//   * Ex 6.13 raiz 1 tripla => numeros triangulares (n+1)(n+2)/2;
//   * Prop 6.1 Hanoi T_n = 2 T_{n-1} + 1, T_0=0 => 2^n - 1 (box Lean rec_hanoi_moves);
//   * Ex 6.20 forcante geometrico: a_n = 3 a_{n-1} + 2^n, a0=0 => 2*3^n - 2^(n+1);
//   * Ex 6.10 par complexo omega: a_n = a_{n-1} - a_{n-2} TEM PERIODO 6 -- medido por
//     repeticao de pares na geracao exata (ExhaustiveEnumeration); forma fechada real do par
//     fica fora desta fatia (ausencia nomeada honesta, jamais chute);
//   * VERIFICACAO por substituicao/residuo: termos gerados EXATAMENTE pela propria recorrencia
//     comparados a forma fechada publicada -- mesmo padrão do gate de resíduo do dsolve
//     constcoef (sem segunda verdade aritmetica: canon_rat_*/Integer/Rational existentes).
#include "harness.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/core/format.hpp>
#include <symmath/core/proof_origin.hpp>
#include <symmath/solver/recurrence.hpp>

#include <cstring>

using namespace symmath;
using namespace symmath::testing;

namespace {

static bool closed_form_matches(const Expression& form, long long n, const Rational& expected) {
  // Avaliacao EXATA da forma publicada em n = inteiro: substituir, dobrar e comparar em Q.
  const Expression at_n = simplify(substitute(form, {{symbol("n"), number(n)}}));
  const std::optional<Rational> got = at_n.try_rational();
  return got.has_value() && *got == expected;
}

static bool proved_equal(const Expression& left, const Expression& right) {
  // Idoma da casa (precedente parity/continuity): prova por DIFERENCA dobrando em zero —
  // equivalent(l, r) direto sofre com ordem de atomos em somas; diff+simplify e decisivo.
  return equivalent(simplify(make_add({left, make_mul({number(-1), right})})), number(0));
}

static int symmath_suite_solver_recurrence() {
  scenario("ex_6_9_raizes_distintas_com_checagem_do_livro", [&] {
    // a_n = a_{n-1} + 6 a_{n-2}, a0=1, a1=8 => 2*3^n - (-2)^n
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(6LL)},
                              std::nullopt, {number(1), number(8)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "Ex 6.9 resolvido (premissa)");
    check(r.origin == ProofOrigin::VerificationBySubstitution,
          "verificacao por substituicao nos termos gerados => verification_by_substitution");
    check(r.rule_verified && r.terms_checked >= 3u,
          "residuo fecha nos primeiros termos (visivel: terms_checked)");
    const Expression book = make_add({make_mul({number(2), make_pow(number(3), symbol("n"))}),
                                     make_mul({number(-1), make_pow(number(-2), symbol("n"))})});
    check(proved_equal(r.closed_form, book),
          "Ex 6.9: forma fechada == 2*3^n - (-2)^n PROVADA (diff dobra em zero)");
    // Checagem do próprio livro: a2 = 14 em ambas as vias (geração e forma fechada).
    check(closed_form_matches(r.closed_form, 2, Rational(14LL)),
          "Ex 6.9 gabarito do livro: a2 = 14 na forma fechada");
    check(r.generated_terms.size() >= 3u && r.generated_terms[2] == Rational(14LL),
          "a2 = 14 tambem na geracao exata pela recorrencia");
  });

  scenario("ex_6_12_raiz_dupla", [&] {
    // a_n = 6 a_{n-1} - 9 a_{n-2}, a0=2, a1=3 => (2-n)*3^n (raiz 3 multiplicidade 2)
    const RecurrenceSpec spec{std::vector<Rational>{Rational(6LL), Rational(-9LL)},
                              std::nullopt, {number(2), number(3)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved, "raiz dupla resolvida (premissa)");
    const Expression book = make_mul({make_add({number(2), make_mul({number(-1), symbol("n")})}),
                                      make_pow(number(3), symbol("n"))});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "Ex 6.12: forma fechada == (2-n)*3^n PROVADA");
    check(closed_form_matches(r.closed_form, 5, Rational(-729LL)),
          "(2-5)*3^5 = -729 na forma fechada (coerente com a geracao)");
  });

  scenario("ex_6_13_raiz_tripla_triangulares", [&] {
    // a_n = 3 a_{n-1} - 3 a_{n-2} + a_{n-3} (chi = (r-1)^3), a0=1,a1=3,a2=6 => (n+1)(n+2)/2
    const RecurrenceSpec spec{std::vector<Rational>{Rational(3LL), Rational(-3LL), Rational(1LL)},
                              std::nullopt, {number(1), number(3), number(6)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved, "raiz tripla resolvida (premissa)");
    const Expression triangular =
        make_mul({rational(1, 2), make_add({symbol("n"), number(1)}),
                  make_add({symbol("n"), number(2)})});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, triangular),
          "Ex 6.13: forma fechada == (n+1)(n+2)/2 PROVADA");
    check(closed_form_matches(r.closed_form, 10, Rational(66LL)),
          "T_10 = 66 (triangulares) na forma fechada");
  });

  scenario("prop_6_1_hanoi_forcamento_constante", [&] {
    // Hanoi: T_n = 2 T_{n-1} + 1, T_0 = 0 => 2^n - 1 (Prop 6.1, box Lean rec_hanoi_moves).
    const ForcingTerm forcing{Rational(1LL), Rational(1LL)};   // c*s^n com s=1: constante
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL)}, forcing, {number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved, "Hanoi resolvido (premissa)");
    const Expression hanoi = make_add({make_pow(number(2), symbol("n")), number(-1)});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, hanoi),
          "Prop 6.1: T_n == 2^n - 1 PROVADO");
    check(closed_form_matches(r.closed_form, 10, Rational(1023LL)),
          "T_10 = 1023 moves na forma fechada");
  });

  scenario("ex_6_20_forcamento_geometrico", [&] {
    // a_n = 3 a_{n-1} + 2^n, a0=0 => 2*3^n - 2^(n+1); s=2 nao é raiz de r-3 (Particular puro C*s^n).
    const ForcingTerm forcing{Rational(1LL), Rational(2LL)};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(3LL)}, forcing, {number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved, "Ex 6.20 resolvido (premissa)");
    const Expression book =
        make_add({make_mul({number(2), make_pow(number(3), symbol("n"))}),
                  make_mul({number(-2), make_pow(number(2), symbol("n"))})});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "Ex 6.20: forma fechada == 2*3^n - 2*2^n PROVADA");
    check(closed_form_matches(r.closed_form, 3, Rational(38LL)),
          "a3 = 38 na forma fechada (3*10 + 8; coerente com a geracao)");
  });

  scenario("ex_6_10_periodicidade_de_raiz_complexa", [&] {
    // a_n = a_{n-1} - a_{n-2}: chi = r^2 - r + 1 (par complexo no círculo unitário);
    // sequência 1,1,0,-1,-1,0,... TEM PERÍODO 6 — medido por repetição de pares exatos.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(-1LL)},
                              std::nullopt, {number(1), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.period.has_value() && *r.period == 6LL,
          "Ex 6.10: periodo 6 DETECTADO por enumeracao exata de pares");
    check(r.origin == ProofOrigin::ExhaustiveEnumeration,
          "periodicidade medida por busca finita completa => exhaustive_enumeration");
    check(r.closed_form.is_null(),
          "forma fechada real do par complexo fica FORA desta fatia (ausencia nomeada)");
  });

  scenario("quadratica_irracional_fibonacci", [&] {
    // a_n = a_{n-1} + a_{n-2}, a0=0,a1=1: charpoly r^2-r-1, D=5 (não-quadrado).
    // r1=(1+√5)/2, r2=(1−√5)/2; A=1/√5, B=−1/√5 => a_n=(r1^n−r2^n)/√5.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(1LL)},
                              std::nullopt, {number(0), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "Fibonacci resolvido por discriminante irracional (antes: roots_incomplete)");
    check(r.rule_verified && r.terms_checked >= 10u,
          "forma fechada verificada por substituicao nos termos gerados (Q(√D)) => " +
          std::string("verification_by_substitution"));
    check(r.origin == ProofOrigin::VerificationBySubstitution,
          "origem de prova = verificacao por substituicao");
    // (closed_form_matches usa simplify puro, que não dobra pow(5,-1/2) com
    //  −1/5·√5 — a verificação interna do motor usa o fallback Q(√D); aqui os
    //  valores gerados EXATAMENTE pela recorrência são o oráculo independente.)
    check(r.generated_terms.size() > 12u && r.generated_terms[10] == Rational(55LL) &&
              r.generated_terms[12] == Rational(144LL),
          "Fibonacci: a_10 = 55 e a_12 = 144 na geracao exata (oraculo independente)");
    // Discriminante negativo segue recusado (par complexo fora desta fatia).
    const RecurrenceSpec complex{std::vector<Rational>{Rational(1LL), Rational(-1LL)},
                                 std::nullopt, {number(1), number(1)}};
    const RecurrenceSolutionResult rc = solve_linear_recurrence(complex);
    check(rc.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete &&
              rc.closed_form.is_null(),
          "D<0 (par complexo) permanece recusado nomeadamente");
  });

  scenario("ordem_3_raiz_racional_mais_quadratica_irracional", [&] {
    // charpoly (r-2)(r²-3r-1) = r³-5r²+5r+2: raiz racional 2 + par em Q(√13).
    // a_n = 5a_{n-1} - 5a_{n-2} - 2a_{n-3}, a0=1, a1=2, a2=3.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(5LL), Rational(-5LL), Rational(-2LL)},
                              std::nullopt, {number(1), number(2), number(3)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 com residual quadratico resolvido em Q(sqrt(13))");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "forma fechada verificada exata em Q(sqrt(13)) nos termos gerados");
    check(r.generated_terms.size() > 5u && r.generated_terms[3] == Rational(3LL) &&
              r.generated_terms[4] == Rational(-4LL) && r.generated_terms[5] == Rational(-41LL),
          "geracao exata pela recorrencia: a3=3, a4=-4, a5=-41 (oraculo independente)");
  });

  scenario("ordem_4_duas_racionais_mais_quadratica", [&] {
    // charpoly (r-1)(r-2)(r²-r-1) = r⁴-4r³+4r²+r-2 (raizes 1, 2 e par Fibonacci).
    const RecurrenceSpec spec{std::vector<Rational>{Rational(4LL), Rational(-4LL), Rational(-1LL),
                                                     Rational(2LL)},
                              std::nullopt, {number(1), number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 16u,
          "ordem 4 com duas raizes racionais + residual resolvido");
    check(r.generated_terms.size() > 6u && r.generated_terms[4] == Rational(2LL) &&
              r.generated_terms[5] == Rational(8LL) && r.generated_terms[6] == Rational(24LL),
          "geracao exata: a4=2, a5=8, a6=24");
  });

  scenario("residual_quadratico_discriminante_negativo_recusa", [&] {
    // charpoly (r-1)(r²-r+1) = r³-2r²+2r-1: D = -3 (par complexo) => recusa nomeada.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL), Rational(-2LL), Rational(1LL)},
                              std::nullopt, {number(1), number(1), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete &&
              r.closed_form.is_null(),
          "D<0 no residual quadratico permanece CharacteristicRootsIncomplete");
  });

  scenario("diofantina_linear_parametrica", [&] {
    const auto satisfies_at = [](const DiophantineSolution& sol, const Integer& a,
                                 const Integer& b, const Integer& c, long long t) {
      const Integer x = sol.particular_x + sol.step_x * Integer{t};
      const Integer y = sol.particular_y + sol.step_y * Integer{t};
      return a * x + b * y == c;
    };
    const DiophantineSolution dio = solve_diophantine_linear(Integer{6}, Integer{10}, Integer{14});
    check(dio.verdict == DiophantineVerdict::Solved && dio.gcd_value == Integer{2} &&
              dio.origin == ProofOrigin::ExactComputation,
          "6x+10y=14: gcd=2, origem ExactComputation");
    check(dio.step_x == Integer{5} && dio.step_y == Integer{-3},
          "passo (b/d, -a/d) = (5, -3)");
    check(satisfies_at(dio, Integer{6}, Integer{10}, Integer{14}, -1) &&
              satisfies_at(dio, Integer{6}, Integer{10}, Integer{14}, 0) &&
              satisfies_at(dio, Integer{6}, Integer{10}, Integer{14}, 3),
          "forma parametrica satisfaz a equacao para t=-1, 0, 3");
    const DiophantineSolution negative = solve_diophantine_linear(Integer{-6}, Integer{10}, Integer{14});
    check(negative.verdict == DiophantineVerdict::Solved &&
              satisfies_at(negative, Integer{-6}, Integer{10}, Integer{14}, 2),
          "-6x+10y=14 (sinal no Euclides) resolvida e verificada");
    const DiophantineSolution none = solve_diophantine_linear(Integer{6}, Integer{10}, Integer{7});
    check(none.verdict == DiophantineVerdict::NoSolution &&
              std::strcmp(diophantine_verdict_name(none.verdict), "no_solution") == 0,
          "6x+10y=7: d=2 nao divide 7 => no_solution nomeado");
    const DiophantineSolution one_sided = solve_diophantine_linear(Integer{0}, Integer{4}, Integer{8});
    check(one_sided.verdict == DiophantineVerdict::Solved && one_sided.particular_y == Integer{2} &&
              one_sided.step_x == Integer{1} && one_sided.step_y == Integer{0},
          "0x+4y=8: y=2, x=t (passo (1,0))");
    check(solve_diophantine_linear(Integer{0}, Integer{0}, Integer{0}).verdict ==
              DiophantineVerdict::Degenerate,
          "0x+0y=0: degenerada (toda par inteira)");
    check(solve_diophantine_linear(Integer{0}, Integer{0}, Integer{5}).verdict ==
              DiophantineVerdict::NoSolution,
          "0x+0y=5: sem solucao");
    const DiophantineSolution coprime = solve_diophantine_linear(Integer{3}, Integer{5}, Integer{-1});
    check(coprime.verdict == DiophantineVerdict::Solved && coprime.particular_x == Integer{-2} &&
              coprime.particular_y == Integer{1},
          "3x+5y=-1: particular (-2, 1) via Euclides estendido");
  });

  scenario("recusas_nomeadas_append_only", [&] {
    // ordem declarada != número de condições iniciais: recusa tipada (não silêncio).
    const RecurrenceSpec bad{std::vector<Rational>{Rational(1LL), Rational(6LL)},
                             std::nullopt, {number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(bad);
    check(r.verdict == RecurrenceVerdict::InitialCountMismatch,
          "condicoes != ordem => initial_count_mismatch (canal tipado)");
    check(r.origin == ProofOrigin::Unverified, "recusa nao fecha origem de prova");
    // literais canônicos de ponto único
    check(std::strcmp(recurrence_verdict_name(RecurrenceVerdict::Solved), "solved") == 0,
          "literal 'solved'");
    check(std::strcmp(recurrence_verdict_name(RecurrenceVerdict::InitialCountMismatch),
                      "initial_count_mismatch") == 0,
          "literal 'initial_count_mismatch'");
  });

  return report("recurrence: solve_linear_recurrence fecha os pins do D1 cap 6");
}

}  // namespace

SYM_MATH_REGISTER("solver_recurrence", "solver", symmath_suite_solver_recurrence)