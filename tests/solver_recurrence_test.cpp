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
//   * Ex 6.10 par complexo omega: a_n = a_{n-1} - a_{n-2} TEM PERIODO 6 -- e fecha em
//     forma polar cos(n*pi/3) + (1/sqrt(3))*sin(n*pi/3) (par complexo de ordem 2;
//     periodo continua medido por repeticao de pares na geracao exata);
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

static bool contains_fn(const Expression& expr, FnKind kind) {
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == kind) return true;
  for (const Expression& child : expr.args())
    if (contains_fn(child, kind)) return true;
  return false;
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

  scenario("fibonacci_forcante_polinomial_linear_sem_ressonancia", [&] {
    // x_{n+2} = x_{n+1} + x_n + n na forma alvo a_n = a_{n-1} + a_{n-2} + n
    // (forçante avaliado no índice alvo), a0=0, a1=1. 1 NÃO é raiz de r^2-r-1
    // (m=0): particular n^0·(b0+b1·n) = -3 - n; homogêneo deslocado por -3-n.
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(1LL)},
                              forcing, {number(0), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "Fibonacci + n resolvido (premissa)");
    check(r.rule_verified && r.terms_checked >= 14u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "Fibonacci + n: forma verificada por substituicao nos termos gerados (n=0..13)");
    // A forma fechada é avaliada independentemente contra o oráculo n=0..10
    // (26 em n=5), não apenas via a flag rule_verified da própria biblioteca.
    bool closed_form_ok = true;
    for (std::size_t n = 0; n <= 10u; ++n) {
      const std::vector<Rational> oracle{Rational(0LL), Rational(1LL), Rational(3LL),
                                         Rational(7LL), Rational(14LL), Rational(26LL),
                                         Rational(46LL), Rational(79LL), Rational(133LL),
                                         Rational(221LL), Rational(364LL)};
      closed_form_ok = closed_form_ok &&
                       closed_form_matches(r.closed_form, static_cast<long long>(n), oracle[n]);
    }
    check(closed_form_ok,
          "Fibonacci + n: closed_form avalia 0,1,3,7,14,26,46,79,133,221,364 em n=0..10");
    // Oraculo independente: geracao exata pela propria recorrencia, n=0..10
    // (e alem, ate o budget de verificacao). Direct substitution: cada termo
    // satisfaz a_n = a_{n-1} + a_{n-2} + n — checado abaixo contra a lista.
    const std::vector<Rational> expected{Rational(0LL), Rational(1LL), Rational(3LL),
                                         Rational(7LL), Rational(14LL), Rational(26LL),
                                         Rational(46LL), Rational(79LL), Rational(133LL),
                                         Rational(221LL), Rational(364LL)};
    bool generation_ok = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; generation_ok && n <= 10u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "Fibonacci + n: geracao exata n=0..10: 0,1,3,7,14,26,46,79,133,221,364");
  });

  scenario("raiz_um_dupla_forcante_polinomial_ressonante", [&] {
    // x_{n+2} = 2·x_{n+1} - x_n + n na forma alvo a_n = 2·a_{n-1} - a_{n-2} + n,
    // a0=0, a1=0. charpoly (r-1)^2: raiz 1 com multiplicidade m=2 (ressonancia),
    // ansatz n^2·(b0 + b1·n) = (1/2)n^2 + (1/6)n^3; homogêneo deslocado: -2/3·n.
    // Forma fechada: n^3/6 + n^2/2 - 2n/3.
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL), Rational(-1LL)},
                              forcing, {number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "raiz 1 dupla + n resolvido (premissa)");
    check(r.rule_verified && r.terms_checked >= 14u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "raiz 1 dupla + n: forma verificada por substituicao (n=0..13)");
    const Expression book =
        make_add({make_mul({rational(1, 6), make_pow(symbol("n"), number(3))}),
                  make_mul({rational(1, 2), make_pow(symbol("n"), number(2))}),
                  make_mul({rational(-2, 3), symbol("n")})});
    check(proved_equal(r.closed_form, book),
          "raiz 1 dupla + n: forma fechada == n^3/6 + n^2/2 - 2n/3 PROVADA");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(2LL),
                                         Rational(7LL), Rational(16LL), Rational(30LL),
                                         Rational(50LL), Rational(77LL), Rational(112LL),
                                         Rational(156LL), Rational(210LL)};
    bool generation_ok = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; generation_ok && n <= 10u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "raiz 1 dupla + n: geracao exata n=0..10: 0,0,2,7,16,30,50,77,112,156,210");
    bool all_match = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; all_match && n <= 10u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match,
          "raiz 1 dupla + n: forma publicada confere n=0..10 por avaliacao exata");
  });

  scenario("ordem_1_forcante_polinomial_raiz_um_simples", [&] {
    // a_n = a_{n-1} + n, a0=0. charpoly r-1: raiz 1 simples (m=1), ansatz
    // n·(b0 + b1·n) = n/2 + n^2/2; homogêneo deslocado nulo => (n^2+n)/2.
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL)}, forcing, {number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 13u,
          "ordem 1 + n resolvido e verificado");
    const Expression book = make_mul({rational(1, 2),
                                      make_add({make_pow(symbol("n"), number(2)), symbol("n")})});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "ordem 1 + n: forma fechada == (n^2+n)/2 PROVADA");
    bool all_match = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; all_match && n <= 10u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match, "ordem 1 + n: forma publicada confere n=0..10 por avaliacao exata");
    check(r.generated_terms.size() > 10u && r.generated_terms[10] == Rational(55LL),
          "ordem 1 + n: a_10 = 55 na geracao exata");
  });

  scenario("par_complexo_forcante_polinomial_linear", [&] {
    // a_n = a_{n-1} - a_{n-2} + n, a0=0, a1=1: par complexo (1±i√3)/2, m=0
    // (1 não é raiz), particular -3 - n, homogêneo polar deslocado.
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(-1LL)},
                              forcing, {number(0), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "par complexo + n resolvido (premissa)");
// REVIEW(contract)[LIKELY]: par-complexo+n checks only cos/sin presence plus generated terms; the closed form's coefficients/particular are not independently evaluated; expected closed_form values or a numeric evaluation pinned.
    check(r.rule_verified && r.terms_checked >= 14u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "par complexo + n: forma polar + particular verificada (n=0..13)");
    check(contains_fn(r.closed_form, FnKind::Cos) && contains_fn(r.closed_form, FnKind::Sin),
          "par complexo + n: forma fechada tem cos e sin");
    const std::vector<Rational> expected{Rational(0LL), Rational(1LL), Rational(3LL),
                                         Rational(5LL), Rational(6LL), Rational(6LL),
                                         Rational(6LL), Rational(7LL), Rational(9LL),
                                         Rational(11LL), Rational(12LL)};
    bool generation_ok = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; generation_ok && n <= 10u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "par complexo + n: geracao exata n=0..10: 0,1,3,5,6,6,6,7,9,11,12");
  });

  scenario("forcamento_polinomial_recusas_nomeadas", [&] {
    // 2^n via o CANAL POLINOMIAL (P=1, base 2): já NÃO é recusa — é o
    // geométrico-polinomial de grau 0 (P(n)=1, s=2), resolvido pelo canal
    // novo em ordem 1 e 2 (pin dedicado em fibonacci_forcante_geometrico_2n).
    const ForcingTerm exp_via_poly{Rational{}, Rational(2LL),
                                   std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec bad_poly{std::vector<Rational>{Rational(1LL), Rational(1LL)},
                                  exp_via_poly, {number(0), number(1)}};
    const RecurrenceSolutionResult rp = solve_linear_recurrence(bad_poly);
    check(rp.verdict == RecurrenceVerdict::Solved && !rp.closed_form.is_null() &&
              rp.rule_verified && rp.terms_checked >= 14u,
          "2^n via canal polinomial (P=1, base 2): geométrico-polinomial resolvido");
    check(std::strcmp(recurrence_verdict_name(RecurrenceVerdict::ForcingUnsupported),
                      "forcing_unsupported") == 0,
          "literal 'forcing_unsupported'");
    // Forcing legado 2^n na ordem 2 irracional (Fibonacci): o caminho
    // quadrático irracional só aceita o canal polinomial — não cai no
    // caminho genérico de forcing polinomial.
    const ForcingTerm geometric{Rational(1LL), Rational(2LL), std::vector<Rational>{}};
    const RecurrenceSpec fib_geom{std::vector<Rational>{Rational(1LL), Rational(1LL)},
                                  geometric, {number(0), number(1)}};
    const RecurrenceSolutionResult rg = solve_linear_recurrence(fib_geom);
    check(rg.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete &&
              rg.closed_form.is_null() && !rg.rule_verified,
          "Fibonacci + 2^n (legado): CharacteristicRootsIncomplete, sem forma inventada");
    // Ordem 3 com polinômio puro (base 1) já NÃO é ForcingUnsupported:
    // (r-1)(r^2-2) e (r-1)(r^2+1) fecham nos caminhos de ordem 3 com
    // particular (pins ordem_3_*_forcante_polinomial abaixo). Este cúbico
    // r^3-r^2-r-1 é irredutível sobre Q (sem raiz racional): ausência
    // nomeada CharacteristicRootsIncomplete, sem forma inventada.
    const ForcingTerm poly_n{Rational{}, Rational(1LL),
                             std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec order3{std::vector<Rational>{Rational(1LL), Rational(1LL), Rational(1LL)},
                                poly_n, {number(0), number(1), number(2)}};
    const RecurrenceSolutionResult r3 = solve_linear_recurrence(order3);
    check(r3.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete &&
              r3.closed_form.is_null() && !r3.rule_verified,
          "ordem 3 + n, cubica irredutivel: CharacteristicRootsIncomplete, sem forma inventada");
  });

  scenario("fibonacci_forcante_geometrico_2n_nao_ressonante", [&] {
    // a_n = a_{n-1} + a_{n-2} + 2^n, a0=0, a1=1: geométrico-polinomial
    // P(n)=1, s=2, d=0, no caminho irracional-quadrático (D=5). s=2 não é
    // raiz de r^2-r-1 (χ(2)=1, m=0): particular 4·2^n, homogêneo deslocado
    // por -4 e -7. (Antes: recusa via canal polinomial; legado c·s^n segue
    // recusado neste caminho — ver forcamento_polinomial_recusas_nomeadas.)
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(1LL)},
                              forcing, {number(0), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "Fibonacci + 2^n resolvido (premissa)");
    // Verificação direta por substituição n=0..13 é a do motor (rule_verified,
    // budget ordem+12), com fallback exato em Q(√5) para a forma A·r1^n+B·r2^n
    // + 4·2^n — simplify puro não dobra pow(5,-1/2) (mesmo limite do pin
    // fibonacci irracional); n=0..10 abaixo é também a geração exata
    // hardcoded como oráculo independente.
    check(r.rule_verified && r.terms_checked >= 14u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "Fibonacci + 2^n: forma verificada por substituicao (n=0..13)");
    const std::vector<Rational> expected{Rational(0LL), Rational(1LL), Rational(5LL),
                                         Rational(14LL), Rational(35LL), Rational(81LL),
                                         Rational(180LL), Rational(389LL), Rational(825LL),
                                         Rational(1726LL), Rational(3575LL)};
    bool generation_ok = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; generation_ok && n <= 10u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "Fibonacci + 2^n: geracao exata n=0..10: 0,1,5,14,35,81,180,389,825,1726,3575");
  });

  scenario("fibonacci_forcante_geometrico_polynomial_n_vezes_2n", [&] {
    // a_n = a_{n-1} + a_{n-2} + n·2^n, a0=0, a1=1: P(n)=n (d=1), s=2, m=0
    // (2 não é raiz). Particular Q(n) = -16 + 4n: (4n-16)·2^n.
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(1LL)},
                              forcing, {number(0), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 14u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "Fibonacci + n·2^n: resolvido e verificado por substituicao (n=0..13)");
    const std::vector<Rational> expected{Rational(0LL), Rational(1LL), Rational(9LL),
                                         Rational(34LL), Rational(107LL), Rational(301LL),
                                         Rational(792LL), Rational(1989LL), Rational(4829LL),
                                         Rational(11426LL), Rational(26495LL)};
    bool generation_ok = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; generation_ok && n <= 10u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "Fibonacci + n·2^n: geracao exata n=0..10: 0,1,9,34,107,301,792,1989,4829,11426,26495");
  });

  scenario("ordem_1_forcante_geometrico_ressonante_2n", [&] {
    // a_n = 2·a_{n-1} + 2^n, a0=0: charpoly r-2, s=2 é raiz de
    // multiplicidade m=1 (ressonância) => ansatz n·2^n·Q(n), Q constante:
    // particular n·2^n, homogêneo deslocado nulo. Forma fechada n·2^n.
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL)}, forcing, {number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 13u,
          "ordem 1 + 2^n (ressonante): resolvido e verificado");
    const Expression book = make_mul({symbol("n"), make_pow(number(2), symbol("n"))});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "ordem 1 + 2^n: forma fechada == n·2^n PROVADA");
    bool all_match = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; all_match && n <= 10u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match, "ordem 1 + 2^n: forma publicada confere n=0..10 por avaliacao exata");
    check(r.generated_terms.size() > 10u && r.generated_terms[10] == Rational(10240LL),
          "ordem 1 + 2^n: a_10 = 10·2^10 = 10240 na geracao exata");
  });

  scenario("ordem_1_forcante_geometrico_polynomial_grau_1_ressonante", [&] {
    // a_n = 2·a_{n-1} + n·2^n, a0=0: P(n)=n (d=1), s=2 com m=1 => ansatz
    // n·2^n·(b0 + b1·n); casamento dá Q(n) = (1+n)/2, homogêneo nulo.
    // Forma fechada: (1/2)·n·(n+1)·2^n.
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL)}, forcing, {number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 13u,
          "ordem 1 + n·2^n (ressonante, d=1): resolvido e verificado");
    const Expression book = make_mul({rational(1, 2), symbol("n"),
                                      make_add({symbol("n"), number(1)}),
                                      make_pow(number(2), symbol("n"))});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "ordem 1 + n·2^n: forma fechada == (1/2)·n·(n+1)·2^n PROVADA");
    bool all_match = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; all_match && n <= 10u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match, "ordem 1 + n·2^n: forma publicada confere n=0..10 por avaliacao exata");
  });

  scenario("ordem_2_forcante_geometrico_raiz_dupla_3n", [&] {
    // a_n = 6·a_{n-1} - 9·a_{n-2} + 3^n, a0=0, a1=0: charpoly (r-3)^2,
    // s=3 é raiz de multiplicidade m=2 => ansatz n^2·3^n·Q(n), Q constante
    // 1/2; homogêneo deslocado dá -1/2·n·3^n. Forma: (1/2)·n·(n-1)·3^n.
    const ForcingTerm forcing{Rational{}, Rational(3LL),
                              std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(6LL), Rational(-9LL)},
                              forcing, {number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 14u,
          "ordem 2 + 3^n (raiz dupla s=3, m=2): resolvido e verificado");
    const Expression book = make_mul({rational(1, 2), symbol("n"),
                                      make_add({symbol("n"), number(-1)}),
                                      make_pow(number(3), symbol("n"))});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "ordem 2 + 3^n: forma fechada == (1/2)·n·(n-1)·3^n PROVADA");
    bool all_match = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; all_match && n <= 10u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match, "ordem 2 + 3^n: forma publicada confere n=0..10 por avaliacao exata");
    check(r.generated_terms.size() > 10u && r.generated_terms[10] == Rational(2657205LL),
          "ordem 2 + 3^n: a_10 = 2657205 na geracao exata");
  });

  scenario("par_complexo_forcante_geometrico_2n", [&] {
    // a_n = a_{n-1} - a_{n-2} + 2^n, a0=0, a1=1: par complexo (D=-3).
    // s=2 racional não é raiz (m=0): particular (4/3)·2^n, homogêneo polar
    // deslocado. Verificação exata em Q(√-3) (fallback de campo do motor).
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(-1LL)},
                              forcing, {number(0), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "par complexo + 2^n resolvido (premissa)");
    check(r.rule_verified && r.terms_checked >= 14u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "par complexo + 2^n: forma polar + particular verificada (n=0..13)");
    check(contains_fn(r.closed_form, FnKind::Cos) && contains_fn(r.closed_form, FnKind::Sin),
          "par complexo + 2^n: forma fechada tem cos e sin");
    const std::vector<Rational> expected{Rational(0LL), Rational(1LL), Rational(5LL),
                                         Rational(12LL), Rational(23LL), Rational(43LL),
                                         Rational(84LL), Rational(169LL), Rational(341LL),
                                         Rational(684LL), Rational(1367LL)};
    bool generation_ok = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; generation_ok && n <= 10u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "par complexo + 2^n: geracao exata n=0..10: 0,1,5,12,23,43,84,169,341,684,1367");
  });

  scenario("ordem_1_forcante_geometrico_base_fracionaria_meio", [&] {
    // a_n = a_{n-1} + (1/2)^n, a0=0: s=1/2 fracionário (não raiz de r-1,
    // m=0): particular -(1/2)^n, homogêneo 1 => 1 - (1/2)^n.
    const ForcingTerm forcing{Rational{}, Rational(1LL, 2LL),
                              std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL)}, forcing, {number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 13u,
          "ordem 1 + (1/2)^n: resolvido e verificado");
    const Expression book = make_add({number(1),
                                      make_mul({number(-1), make_pow(rational(1, 2), symbol("n"))})});
    check(!r.closed_form.is_null() && proved_equal(r.closed_form, book),
          "ordem 1 + (1/2)^n: forma fechada == 1 - (1/2)^n PROVADA");
    bool all_match = r.generated_terms.size() > 10u;
    for (std::size_t n = 0; all_match && n <= 10u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match, "ordem 1 + (1/2)^n: forma publicada confere n=0..10 por avaliacao exata");
  });

  scenario("forcamento_geometrico_polynomial_recusas_nomeadas", [&] {
    // Ordem 3 com geométrico-polinomial P(n)·s^n (P(n)=n, s=2) já NÃO é
    // recusa no portão (ordens 1 a 3 aceitas): nesta cúbica r^3-r^2-r-1,
    // irredutível sobre Q, a ausência é nomeada CharacteristicRootsIncomplete,
    // sem forma inventada — mesmo como o polinômio puro (pin acima).
    const ForcingTerm geom_n{Rational{}, Rational(2LL),
                             std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec order3{std::vector<Rational>{Rational(1LL), Rational(1LL),
                                                      Rational(1LL)},
                                geom_n, {number(0), number(1), number(2)}};
    const RecurrenceSolutionResult r3 = solve_linear_recurrence(order3);
    check(r3.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete &&
              r3.closed_form.is_null() && !r3.rule_verified,
          "ordem 3 + n·2^n, cubica irredutivel: CharacteristicRootsIncomplete, sem forma inventada");
    // Coefficient junto com polinômio (legado + canal) também recusa nomeado.
    const ForcingTerm mixed{Rational(1LL), Rational(2LL),
                            std::vector<Rational>{Rational(1LL)}};
    const RecurrenceSpec mixed_spec{std::vector<Rational>{Rational(2LL)}, mixed, {number(0)}};
    const RecurrenceSolutionResult rm = solve_linear_recurrence(mixed_spec);
    check(rm.verdict == RecurrenceVerdict::ForcingUnsupported && rm.closed_form.is_null(),
          "coefficient 1 junto com P(n) (base 2): ForcingUnsupported nomeado");
    // s não-racional: inexpressível por tipo — ForcingTerm::base é Rational,
    // então sqrt(2) não dobra em Rational e nenhum ForcingTerm pode carregar
    // s = sqrt(2) para ser aproximado silenciosamente (o adaptador recusa
    // upstream com recurrence_forcing_not_exact pelo mesmo try_rational).
    check(!sqrt(number(2)).try_rational().has_value() &&
              !simplify(sqrt(number(2))).try_rational().has_value(),
          "s = sqrt(2) nao dobra em Rational: base irracional inexpressivel, sem aproximacao");
  });

  scenario("ex_6_10_periodicidade_de_raiz_complexa", [&] {
    // a_n = a_{n-1} - a_{n-2}: chi = r^2 - r + 1 (par complexo (1 ± i√3)/2, |r|=1,
    // θ=π/3); sequência 1,1,0,-1,-1,0,... TEM PERÍODO 6 — medido por repetição de pares
    // exatos. Forma polar: cos(n·π/3) + (1/√3)·sin(n·π/3).
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(-1LL)},
                              std::nullopt, {number(1), number(1)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.period.has_value() && *r.period == 6LL,
          "Ex 6.10: periodo 6 DETECTADO por enumeracao exata de pares");
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 12u && r.origin == ProofOrigin::VerificationBySubstitution,
          "Ex 6.10: par complexo de ordem 2 fecha em forma polar verificada");
    check(!r.closed_form.is_null() && contains_fn(r.closed_form, FnKind::Cos) &&
              contains_fn(r.closed_form, FnKind::Sin),
          "Ex 6.10: forma fechada tem cos e sin (forma polar, sem raiz complexa)");
    // simplify dobra cos(n·π/3) mas não sin(π/3) isolado — como no Fibonacci,
    // o oráculo independente é a geração exata pela recorrência + rule_verified
    // (fallback em Q(√D) na verificação interna).
    check(r.generated_terms.size() > 5u && r.generated_terms[0] == Rational(1LL) &&
              r.generated_terms[1] == Rational(1LL) && r.generated_terms[2] == Rational(0LL) &&
              r.generated_terms[3] == Rational(-1LL) && r.generated_terms[4] == Rational(-1LL) &&
              r.generated_terms[5] == Rational(0LL),
          "Ex 6.10: geracao exata 1,1,0,-1,-1,0 (oraculo independente)");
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
    // Discriminante negativo de ordem 2 fecha em forma polar (ver Ex 6.10).
    const RecurrenceSpec complex{std::vector<Rational>{Rational(1LL), Rational(-1LL)},
                                 std::nullopt, {number(1), number(1)}};
    const RecurrenceSolutionResult rc = solve_linear_recurrence(complex);
    check(rc.verdict == RecurrenceVerdict::Solved && rc.rule_verified &&
              !rc.closed_form.is_null(),
          "D<0 (par complexo, ordem 2) resolve em forma polar verificada");
  });

  scenario("par_complexo_hexagonal_menos_menos", [&] {
    // a_n = -a_{n-1} - a_{n-2}: chi = r^2 + r + 1 (par (-1 ± i√3)/2, |r|=1, θ=2π/3).
    // a0=1, a1=0 => cos(2πn/3) + (1/√3)·sin(2πn/3); geracao 1,0,-1,1,0,-1 (periodo 3).
    const RecurrenceSpec spec{std::vector<Rational>{Rational(-1LL), Rational(-1LL)},
                              std::nullopt, {number(1), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 12u && r.period.has_value() && *r.period == 3LL,
          "hexagonal (-1,-1): forma polar verificada e periodo 3");
    check(r.generated_terms.size() > 5u && r.generated_terms[0] == Rational(1LL) &&
              r.generated_terms[1] == Rational(0LL) && r.generated_terms[2] == Rational(-1LL) &&
              r.generated_terms[3] == Rational(1LL) && r.generated_terms[4] == Rational(0LL) &&
              r.generated_terms[5] == Rational(-1LL),
          "hexagonal: geracao exata 1,0,-1,1,0,-1 (oraculo independente)");
    check(!r.closed_form.is_null() && contains_fn(r.closed_form, FnKind::Cos) &&
              contains_fn(r.closed_form, FnKind::Sin),
          "hexagonal: forma fechada cos/sin de 2πn/3");
  });

  scenario("par_complexo_modulo_irracional_rn_cos_rn_sin", [&] {
    // a_n = 2a_{n-1} - 5a_{n-2}: chi = r^2 - 2r + 5 (raizes 1 ± 2i, ρ=√5,
    // cosθ = 1/√5). a0=1, a1=3 => A=1, B=1: (√5)^n·cos(nθ) + (√5)^n·sin(nθ).
    // Geracao: 1,3,1,-13,... Verificacao exata em Q(√D) (D=-16) via fallback de campo
    // (θ nao e notavel: simplify nao dobra cos(n·acos(1/√5))).
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL), Rational(-5LL)},
                              std::nullopt, {number(1), number(3)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && r.rule_verified &&
              r.terms_checked >= 12u && r.origin == ProofOrigin::VerificationBySubstitution,
          "modulo irracional: (√5)^n cos(nθ)+(√5)^n sin(nθ) verificado exato");
    check(r.generated_terms.size() > 3u && r.generated_terms[2] == Rational(1LL) &&
              r.generated_terms[3] == Rational(-13LL),
          "modulo irracional: geracao exata a2=1, a3=-13 (oraculo independente)");
    check(!r.closed_form.is_null() && contains_fn(r.closed_form, FnKind::Cos) &&
              contains_fn(r.closed_form, FnKind::Sin),
          "modulo irracional: forma fechada tem cos e sin com fator (√5)^n");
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

  scenario("ordem_3_par_complexo_x2mais1_xmenos2", [&] {
    // charpoly (x²+1)(x-2) = x³-2x²+x-2: par ±i (D=-4, ρ=1, θ=π/2) + raiz racional s=2.
    // a_n = 2a_{n-1} - a_{n-2} + 2a_{n-3}, a0=1,a1=0,a2=0 =>
    // (4/5)cos(nπ/2) - (2/5)sin(nπ/2) + (1/5)·2^n. Verificacao exata n=0..14
    // (budget ordem+12), logo n=0..8 explicitamente na geracao abaixo.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL), Rational(-1LL), Rational(2LL)},
                              std::nullopt, {number(1), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 (x²+1)(x-2): resolvido em forma polar + 2^n");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "ordem 3 (x²+1)(x-2): forma verificada por substituicao (n=0..8 e alem)");
    check(!r.closed_form.is_null() && contains_fn(r.closed_form, FnKind::Cos) &&
              contains_fn(r.closed_form, FnKind::Sin),
          "ordem 3 (x²+1)(x-2): forma fechada tem cos e sin de nπ/2");
    check(r.generated_terms.size() > 8u && r.generated_terms[0] == Rational(1LL) &&
              r.generated_terms[1] == Rational(0LL) && r.generated_terms[2] == Rational(0LL) &&
              r.generated_terms[3] == Rational(2LL) && r.generated_terms[4] == Rational(4LL) &&
              r.generated_terms[5] == Rational(6LL) && r.generated_terms[6] == Rational(12LL) &&
              r.generated_terms[7] == Rational(26LL) && r.generated_terms[8] == Rational(52LL),
          "ordem 3 (x²+1)(x-2): geracao exata n=0..8: 1,0,0,2,4,6,12,26,52");
    bool all_match = r.generated_terms.size() > 8u;
    for (std::size_t n = 0; all_match && n <= 8u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match, "ordem 3 (x²+1)(x-2): forma publicada confere n=0..8 por avaliacao exata");
  });

  scenario("ordem_3_par_complexo_x2mais2xmais2_xmais1", [&] {
    // charpoly (x²+2x+2)(x+1) = x³+3x²+4x+2: par -1±i (D=-4, ρ=√2, θ=3π/4) + s=-1.
    // a_n = -3a_{n-1} - 4a_{n-2} - 2a_{n-3}, a0=1,a1=0,a2=0 =>
    // -(√2)^n·cos(3nπ/4) + (√2)^n·sin(3nπ/4) + 2·(-1)^n. Verificacao exata
    // em Q(√D) (D=-4) via fallback de campo, n=0..14 (logo n=0..8).
    const RecurrenceSpec spec{std::vector<Rational>{Rational(-3LL), Rational(-4LL), Rational(-2LL)},
                              std::nullopt, {number(1), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 (x²+2x+2)(x+1): resolvido em forma polar + (-1)^n");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "ordem 3 (x²+2x+2)(x+1): forma verificada por substituicao (n=0..8 e alem)");
    check(!r.closed_form.is_null() && contains_fn(r.closed_form, FnKind::Cos) &&
              contains_fn(r.closed_form, FnKind::Sin),
          "ordem 3 (x²+2x+2)(x+1): forma fechada tem cos e sin com fator (√2)^n");
    check(r.generated_terms.size() > 8u && r.generated_terms[0] == Rational(1LL) &&
              r.generated_terms[1] == Rational(0LL) && r.generated_terms[2] == Rational(0LL) &&
              r.generated_terms[3] == Rational(-2LL) && r.generated_terms[4] == Rational(6LL) &&
              r.generated_terms[5] == Rational(-10LL) && r.generated_terms[6] == Rational(10LL) &&
              r.generated_terms[7] == Rational(-2LL) && r.generated_terms[8] == Rational(-14LL),
          "ordem 3 (x²+2x+2)(x+1): geracao exata n=0..8: 1,0,0,-2,6,-10,10,-2,-14");
  });

  scenario("ordem_3_par_complexo_discriminante_menos3_resolvido", [&] {
    // Antes recusa: charpoly (r-1)(r²-r+1) = r³-2r²+2r-1 (D=-3, ρ=1, θ=π/3, s=1).
    // a_n = 2a_{n-1} - 2a_{n-2} + a_{n-3}, a0=1,a1=0,a2=0 =>
    // -(2/√3)·sin(nπ/3) + 1 (termo cos nulo). Geracao com periodo 6.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL), Rational(-2LL), Rational(1LL)},
                              std::nullopt, {number(1), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "D=-3 no residual quadratico de ordem 3: resolvido (nao recusa)");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution &&
              r.period.has_value() && *r.period == 6LL,
          "ordem 3 D=-3: forma polar verificada e periodo 6");
    check(!r.closed_form.is_null() && contains_fn(r.closed_form, FnKind::Sin),
          "ordem 3 D=-3: forma fechada tem sin(nπ/3)");
    check(r.generated_terms.size() > 8u && r.generated_terms[0] == Rational(1LL) &&
              r.generated_terms[1] == Rational(0LL) && r.generated_terms[2] == Rational(0LL) &&
              r.generated_terms[3] == Rational(1LL) && r.generated_terms[4] == Rational(2LL) &&
              r.generated_terms[5] == Rational(2LL) && r.generated_terms[6] == Rational(1LL) &&
              r.generated_terms[7] == Rational(0LL) && r.generated_terms[8] == Rational(0LL),
          "ordem 3 D=-3: geracao exata n=0..8: 1,0,0,1,2,2,1,0,0");
    // simplify nao dobra sin(pi/3) isolado (mesma limitacao do pin Ex 6.10):
    // a verificacao exata n=0..8 e alem e a do motor (fallback em Q(sqrt(-3)))
    // mais a geracao acima como oraculo independente.
  });

  scenario("ordem_3_residual_irracional_forcante_polinomial_constante", [&] {
    // charpoly (r-1)(r^2-2) = r^3-r^2-2r+2: raiz racional 1 (m=1) + residual
    // r^2-2 irredutível (D=8). a_n = a_{n-1} + 2a_{n-2} - 2a_{n-3} + 1,
    // a0=a1=a2=0. Particular n^1·(-1) = -n (L[n] = -1); homogêneo em Q(sqrt(2))
    // deslocado por -n. Verificação exata n=0..14 (budget ordem+12, logo
    // n=0..12 explicitamente na geração hardcoded abaixo).
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(1LL)}};  // P(n)=1
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(2LL),
                                                     Rational(-2LL)},
                              forcing, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 (r-1)(r^2-2) + 1 resolvido no residual irracional");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "(r-1)(r^2-2) + 1: forma verificada por substituicao (n=0..14)");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(0LL),
                                         Rational(1LL), Rational(2LL), Rational(5LL),
                                         Rational(8LL), Rational(15LL), Rational(22LL),
                                         Rational(37LL), Rational(52LL), Rational(83LL),
                                         Rational(114LL)};
    bool generation_ok = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_ok && n <= 12u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "(r-1)(r^2-2) + 1: geracao exata n=0..12: 0,0,0,1,2,5,8,15,22,37,52,83,114");
    // Mesmo charpoly, P(n)=n (d=1, m=1: ansatz n·(b0+b1·n) = -9n/2 - n^2/2).
    const ForcingTerm forcing_n{Rational{}, Rational(1LL),
                                std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec spec_n{std::vector<Rational>{Rational(1LL), Rational(2LL),
                                                       Rational(-2LL)},
                                forcing_n, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult rn = solve_linear_recurrence(spec_n);
    check(rn.verdict == RecurrenceVerdict::Solved && !rn.closed_form.is_null() &&
              rn.rule_verified && rn.terms_checked >= 15u &&
              rn.origin == ProofOrigin::VerificationBySubstitution,
          "(r-1)(r^2-2) + n (ressonante m=1): resolvido e verificado (n=0..14)");
    const std::vector<Rational> expected_n{Rational(0LL), Rational(0LL), Rational(0LL),
                                           Rational(3LL), Rational(7LL), Rational(18LL),
                                           Rational(32LL), Rational(61LL), Rational(97LL),
                                           Rational(164LL), Rational(246LL), Rational(391LL),
                                           Rational(567LL)};
    bool generation_n_ok = rn.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_n_ok && n <= 12u; ++n)
      generation_n_ok = rn.generated_terms[n] == expected_n[n];
    check(generation_n_ok,
          "(r-1)(r^2-2) + n: geracao exata n=0..12: 0,0,0,3,7,18,32,61,97,164,246,391,567");
  });

  scenario("ordem_3_par_complexo_forcante_polinomial_constante", [&] {
    // charpoly (r-1)(r^2+1) = r^3-r^2+r-1: raiz racional s=1 (m=1) + par ±i
    // (D=-4, rho=1, theta=pi/2). a_n = a_{n-1} - a_{n-2} + a_{n-3} + 1,
    // a0=a1=a2=0. Particular n·(1/2) = n/2; homogêneo polar deslocado.
    // Verificação exata n=0..14 (budget ordem+12), logo n=0..12 abaixo.
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(1LL)}};  // P(n)=1
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(-1LL),
                                                     Rational(1LL)},
                              forcing, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 (r-1)(r^2+1) + 1 resolvido no par complexo");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "(r-1)(r^2+1) + 1: forma verificada por substituicao (n=0..14)");
    // Coeficiente de sin nulo neste caso (v=0: homogêneo 1/2·cos(nπ/2) - 1/2);
    // o caso P(n)=n abaixo tem cos e sin ambos não nulos.
    check(contains_fn(r.closed_form, FnKind::Cos),
          "(r-1)(r^2+1) + 1: forma fechada tem cos de n*pi/2");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(0LL),
                                         Rational(1LL), Rational(2LL), Rational(2LL),
                                         Rational(2LL), Rational(3LL), Rational(4LL),
                                         Rational(4LL), Rational(4LL), Rational(5LL),
                                         Rational(6LL)};
    bool generation_ok = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_ok && n <= 12u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "(r-1)(r^2+1) + 1: geracao exata n=0..12: 0,0,0,1,2,2,2,3,4,4,4,5,6");
    bool all_match = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; all_match && n <= 12u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match,
          "(r-1)(r^2+1) + 1: forma publicada confere n=0..12 por avaliacao exata");
    // Mesmo charpoly, P(n)=n (d=1, m=1: ansatz n·(3/4 + n/4) = 3n/4 + n^2/4).
    const ForcingTerm forcing_n{Rational{}, Rational(1LL),
                                std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec spec_n{std::vector<Rational>{Rational(1LL), Rational(-1LL),
                                                       Rational(1LL)},
                                forcing_n, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult rn = solve_linear_recurrence(spec_n);
    check(rn.verdict == RecurrenceVerdict::Solved && !rn.closed_form.is_null() &&
              rn.rule_verified && rn.terms_checked >= 15u &&
              rn.origin == ProofOrigin::VerificationBySubstitution &&
              contains_fn(rn.closed_form, FnKind::Cos) &&
              contains_fn(rn.closed_form, FnKind::Sin),
          "(r-1)(r^2+1) + n (ressonante m=1): resolvido, polar, verificado (n=0..14)");
    const std::vector<Rational> expected_n{Rational(0LL), Rational(0LL), Rational(0LL),
                                           Rational(3LL), Rational(7LL), Rational(9LL),
                                           Rational(11LL), Rational(16LL), Rational(22LL),
                                           Rational(26LL), Rational(30LL), Rational(37LL),
                                           Rational(45LL)};
    bool generation_n_ok = rn.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_n_ok && n <= 12u; ++n)
      generation_n_ok = rn.generated_terms[n] == expected_n[n];
    check(generation_n_ok,
          "(r-1)(r^2+1) + n: geracao exata n=0..12: 0,0,0,3,7,9,11,16,22,26,30,37,45");
    bool all_match_n = rn.generated_terms.size() > 12u;
    for (std::size_t n = 0; all_match_n && n <= 12u; ++n)
      all_match_n = closed_form_matches(rn.closed_form, static_cast<long long>(n),
                                        rn.generated_terms[n]);
    check(all_match_n,
          "(r-1)(r^2+1) + n: forma publicada confere n=0..12 por avaliacao exata");
  });

  scenario("ordem_3_residual_irracional_forcante_geometrico_2n", [&] {
    // charpoly (r-1)(r^2-2) = r^3-r^2-2r+2: raiz racional 1 + residual
    // r^2-2 irredutível (D=8). a_n = a_{n-1} + 2a_{n-2} - 2a_{n-3} + 2^n,
    // a0=a1=a2=0. s=2 não é raiz (χ(2)=2, m=0): particular 4·2^n
    // (L[2^n]/2^n = 1/4); Gauss-Jordan em Q(√2) sobre as condições
    // DESLOCADAS pelo particular e o particular somado à forma homogênea.
    // Verificação por substituição n=0..14 (budget ordem+12, logo cobre
    // n=0..12), com fallback exato em Q(√2) — simplify puro não dobra
    // (±√2)^n.
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(1LL)}};  // P(n)=1
    const RecurrenceSpec spec{std::vector<Rational>{Rational(1LL), Rational(2LL),
                                                     Rational(-2LL)},
                              forcing, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 (r-1)(r^2-2) + 2^n resolvido no residual irracional");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "(r-1)(r^2-2) + 2^n: forma verificada por substituicao (n=0..14, logo n=0..12)");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(0LL),
                                         Rational(8LL), Rational(24LL), Rational(72LL),
                                         Rational(168LL), Rational(392LL), Rational(840LL),
                                         Rational(1800LL), Rational(3720LL), Rational(7688LL),
                                         Rational(15624LL)};
    bool generation_ok = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_ok && n <= 12u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "(r-1)(r^2-2) + 2^n: geracao exata n=0..12: 0,0,0,8,24,72,168,392,840,1800,3720,7688,15624");
    // Mesmo charpoly, P(n)=n (d=1, m=0): particular (-12+4n)·2^n.
    const ForcingTerm forcing_n{Rational{}, Rational(2LL),
                                std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec spec_n{std::vector<Rational>{Rational(1LL), Rational(2LL),
                                                       Rational(-2LL)},
                                forcing_n, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult rn = solve_linear_recurrence(spec_n);
    check(rn.verdict == RecurrenceVerdict::Solved && !rn.closed_form.is_null() &&
              rn.rule_verified && rn.terms_checked >= 15u &&
              rn.origin == ProofOrigin::VerificationBySubstitution,
          "(r-1)(r^2-2) + n·2^n (d=1): resolvido e verificado por substituicao (n=0..14, logo n=0..12)");
    const std::vector<Rational> expected_n{Rational(0LL), Rational(0LL), Rational(0LL),
                                           Rational(24LL), Rational(88LL), Rational(296LL),
                                           Rational(808LL), Rational(2120LL), Rational(5192LL),
                                           Rational(12424LL), Rational(28808LL), Rational(65800LL),
                                           Rational(147720LL)};
    bool generation_n_ok = rn.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_n_ok && n <= 12u; ++n)
      generation_n_ok = rn.generated_terms[n] == expected_n[n];
    check(generation_n_ok,
          "(r-1)(r^2-2) + n·2^n: geracao exata n=0..12: 0,0,0,24,88,296,808,2120,5192,12424,28808,65800,147720");
  });

  scenario("ordem_3_par_complexo_forcante_geometrico_ressonante_2n", [&] {
    // charpoly (r-2)(r^2+1) = r^3-2r^2+r-2: raiz racional s=2 com
    // multiplicidade m=1 (ressonância) + par ±i (D=-4, ρ=1, θ=π/2).
    // a_n = 2a_{n-1} - a_{n-2} + 2a_{n-3} + 2^n, a0=a1=a2=0. Ansatz
    // n·2^n·Q(n): particular (4/5)·n·2^n (L[n·2^n]/2^n = 5/4); condições
    // DESLOCADAS pelo particular, homogêneo polar + particular somado.
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(1LL)}};  // P(n)=1
    const RecurrenceSpec spec{std::vector<Rational>{Rational(2LL), Rational(-1LL),
                                                     Rational(2LL)},
                              forcing, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 (r-2)(r^2+1) + 2^n (ressonante m=1) resolvido no par complexo");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "(r-2)(r^2+1) + 2^n: forma verificada por substituicao (n=0..14, logo n=0..12)");
    check(contains_fn(r.closed_form, FnKind::Cos) && contains_fn(r.closed_form, FnKind::Sin),
          "(r-2)(r^2+1) + 2^n: forma fechada tem cos e sin de n*pi/2");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(0LL),
                                         Rational(8LL), Rational(32LL), Rational(88LL),
                                         Rational(224LL), Rational(552LL), Rational(1312LL),
                                         Rational(3032LL), Rational(6880LL), Rational(15400LL),
                                         Rational(34080LL)};
    bool generation_ok = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_ok && n <= 12u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "(r-2)(r^2+1) + 2^n: geracao exata n=0..12: 0,0,0,8,32,88,224,552,1312,3032,6880,15400,34080");
    bool all_match = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; all_match && n <= 12u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match,
          "(r-2)(r^2+1) + 2^n: forma publicada confere n=0..12 por avaliacao exata");
    // Mesmo charpoly, P(n)=n (d=1, m=1): particular
    // (18/25·n + 2/5·n^2)·2^n.
    const ForcingTerm forcing_n{Rational{}, Rational(2LL),
                                std::vector<Rational>{Rational(0LL), Rational(1LL)}};
    const RecurrenceSpec spec_n{std::vector<Rational>{Rational(2LL), Rational(-1LL),
                                                       Rational(2LL)},
                                forcing_n, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult rn = solve_linear_recurrence(spec_n);
    check(rn.verdict == RecurrenceVerdict::Solved && !rn.closed_form.is_null() &&
              rn.rule_verified && rn.terms_checked >= 15u &&
              rn.origin == ProofOrigin::VerificationBySubstitution &&
              contains_fn(rn.closed_form, FnKind::Cos) &&
              contains_fn(rn.closed_form, FnKind::Sin),
          "(r-2)(r^2+1) + n·2^n (ressonante m=1, d=1): resolvido, polar, verificado (n=0..14)");
    const std::vector<Rational> expected_n{Rational(0LL), Rational(0LL), Rational(0LL),
                                           Rational(24LL), Rational(112LL), Rational(360LL),
                                           Rational(1040LL), Rational(2840LL), Rational(7408LL),
                                           Rational(18664LL), Rational(45840LL), Rational(110360LL),
                                           Rational(261360LL)};
    bool generation_n_ok = rn.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_n_ok && n <= 12u; ++n)
      generation_n_ok = rn.generated_terms[n] == expected_n[n];
    check(generation_n_ok,
          "(r-2)(r^2+1) + n·2^n: geracao exata n=0..12: 0,0,0,24,112,360,1040,2840,7408,18664,45840,110360,261360");
    bool all_match_n = rn.generated_terms.size() > 12u;
    for (std::size_t n = 0; all_match_n && n <= 12u; ++n)
      all_match_n = closed_form_matches(rn.closed_form, static_cast<long long>(n),
                                        rn.generated_terms[n]);
    check(all_match_n,
          "(r-2)(r^2+1) + n·2^n: forma publicada confere n=0..12 por avaliacao exata");
  });

  scenario("ordem_3_raizes_racionais_forcante_geometrico_ressonante_2n", [&] {
    // charpoly (r-1)(r-2)(r-3) = r^3-6r^2+11r-6: todas as raizes racionais
    // (caminho generico de ESTAGIO 1a). a_n = 6a_{n-1} - 11a_{n-2}
    // + 6a_{n-3} + 2^n, a0=a1=a2=0. s=2 é raiz simples (m=1): ansatz
    // n·2^n·Q(n), particular -4·n·2^n (L[n·2^n]/2^n = -1/4); homogêneo
    // deslocado -4 + 4·3^n. Forma: -4 + 4·3^n - 4·n·2^n.
    const ForcingTerm forcing{Rational{}, Rational(2LL),
                              std::vector<Rational>{Rational(1LL)}};  // P(n)=1
    const RecurrenceSpec spec{std::vector<Rational>{Rational(6LL), Rational(-11LL),
                                                     Rational(6LL)},
                              forcing, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "ordem 3 raizes racionais + 2^n (ressonante m=1) resolvido no caminho generico");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "ordem 3 raizes racionais + 2^n: forma verificada por substituicao (n=0..14, logo n=0..12)");
    const Expression book = make_add({
        number(-4),
        make_mul({number(4), make_pow(number(3), symbol("n"))}),
        make_mul({number(-4), symbol("n"), make_pow(number(2), symbol("n"))})});
    check(proved_equal(r.closed_form, book),
          "ordem 3 raizes racionais + 2^n: forma fechada == -4 + 4*3^n - 4*n*2^n PROVADA");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(0LL),
                                         Rational(8LL), Rational(64LL), Rational(328LL),
                                         Rational(1376LL), Rational(5160LL), Rational(18048LL),
                                         Rational(60296LL), Rational(195232LL), Rational(618472LL),
                                         Rational(1929152LL)};
    bool generation_ok = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_ok && n <= 12u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "ordem 3 raizes racionais + 2^n: geracao exata n=0..12: 0,0,0,8,64,328,1376,5160,18048,60296,195232,618472,1929152");
    bool all_match = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; all_match && n <= 12u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match,
          "ordem 3 raizes racionais + 2^n: forma publicada confere n=0..12 por avaliacao exata");
  });

  scenario("ordem_3_ressonante_raiz_um_dupla_forcante_polinomial", [&] {
    // charpoly (r-1)^2(r-2) = r^3-4r^2+5r-2: raiz 1 de multiplicidade m=2
    // (ressonancia) + raiz 2 simples (charpoly toda racional, caminho
    // generico). a_n = 4a_{n-1} - 5a_{n-2} + 2a_{n-3} + n, a0=a1=a2=0.
    // Particular n^2·(-3/2 - n/6) = -3n^2/2 - n^3/6; homogêneo deslocado:
    // -4 - (7/3)n + 4·2^n. Forma: -4 - 7n/3 + 4·2^n - 3n^2/2 - n^3/6.
    const ForcingTerm forcing{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n
    const RecurrenceSpec spec{std::vector<Rational>{Rational(4LL), Rational(-5LL),
                                                     Rational(2LL)},
                              forcing, {number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::Solved && !r.closed_form.is_null(),
          "(r-1)^2(r-2) + n resolvido (premissa)");
    check(r.rule_verified && r.terms_checked >= 15u &&
              r.origin == ProofOrigin::VerificationBySubstitution,
          "(r-1)^2(r-2) + n: forma verificada por substituicao (n=0..14)");
    const Expression book = make_add({
        number(-4),
        make_mul({rational(-7, 3), symbol("n")}),
        make_mul({number(4), make_pow(number(2), symbol("n"))}),
        make_mul({rational(-3, 2), make_pow(symbol("n"), number(2))}),
        make_mul({rational(-1, 6), make_pow(symbol("n"), number(3))})});
    check(proved_equal(r.closed_form, book),
          "(r-1)^2(r-2) + n: forma fechada == -4 - 7n/3 + 4*2^n - 3n^2/2 - n^3/6 PROVADA");
    const std::vector<Rational> expected{Rational(0LL), Rational(0LL), Rational(0LL),
                                         Rational(3LL), Rational(16LL), Rational(54LL),
                                         Rational(148LL), Rational(361LL), Rational(820LL),
                                         Rational(1780LL), Rational(3752LL), Rational(7759LL),
                                         Rational(15848LL)};
    bool generation_ok = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; generation_ok && n <= 12u; ++n)
      generation_ok = r.generated_terms[n] == expected[n];
    check(generation_ok,
          "(r-1)^2(r-2) + n: geracao exata n=0..12: 0,0,0,3,16,54,148,361,820,1780,3752,7759,15848");
    bool all_match = r.generated_terms.size() > 12u;
    for (std::size_t n = 0; all_match && n <= 12u; ++n)
      all_match = closed_form_matches(r.closed_form, static_cast<long long>(n),
                                      r.generated_terms[n]);
    check(all_match,
          "(r-1)^2(r-2) + n: forma publicada confere n=0..12 por avaliacao exata");
  });

  scenario("ordem_4_forcante_polinomial_recusa_nomeada", [&] {
    // Polinômio puro e geométrico-polinomial de ordem >= 4 seguem fora da
    // fatia (ordem 3 é o teto deste canal): recusa nomeada
    // ForcingUnsupported, sem forma fechada, mesmo com P constante ou
    // P(n)=n (base 1 ou base != 1).
    const ForcingTerm const_p{Rational{}, Rational(1LL),
                              std::vector<Rational>{Rational(1LL)}};  // P(n)=1
    const RecurrenceSpec order4_const{std::vector<Rational>{Rational(1LL), Rational(1LL),
                                                             Rational(1LL), Rational(1LL)},
                                      const_p, {number(0), number(1), number(2), number(3)}};
    const RecurrenceSolutionResult rc = solve_linear_recurrence(order4_const);
    check(rc.verdict == RecurrenceVerdict::ForcingUnsupported && rc.closed_form.is_null() &&
              !rc.rule_verified && rc.origin == ProofOrigin::Unverified,
          "ordem 4 + 1 (polinomio puro): ForcingUnsupported nomeado, sem forma fechada");
    const ForcingTerm linear_p{Rational{}, Rational(1LL),
                               std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n
    const RecurrenceSpec order4_linear{std::vector<Rational>{Rational(1LL), Rational(1LL),
                                                              Rational(1LL), Rational(1LL)},
                                       linear_p, {number(0), number(1), number(2), number(3)}};
    const RecurrenceSolutionResult rl = solve_linear_recurrence(order4_linear);
    check(rl.verdict == RecurrenceVerdict::ForcingUnsupported && rl.closed_form.is_null() &&
              !rl.rule_verified,
          "ordem 4 + n (polinomio puro): ForcingUnsupported nomeado, sem forma fechada");
    check(std::strcmp(recurrence_verdict_name(rl.verdict), "forcing_unsupported") == 0,
          "ordem 4 + n: literal 'forcing_unsupported'");
    // Geométrico-polinomial de ordem 4: mesmo portão, base != 1.
    const ForcingTerm geom_const{Rational{}, Rational(2LL),
                                 std::vector<Rational>{Rational(1LL)}};  // P(n)=1, s=2
    const RecurrenceSpec order4_geom_const{std::vector<Rational>{Rational(1LL), Rational(1LL),
                                                                  Rational(1LL), Rational(1LL)},
                                           geom_const, {number(0), number(1), number(2), number(3)}};
    const RecurrenceSolutionResult rgc = solve_linear_recurrence(order4_geom_const);
    check(rgc.verdict == RecurrenceVerdict::ForcingUnsupported && rgc.closed_form.is_null() &&
              !rgc.rule_verified && rgc.origin == ProofOrigin::Unverified,
          "ordem 4 + 2^n (geometrico-polinomial): ForcingUnsupported nomeado, sem forma fechada");
    const ForcingTerm geom_linear{Rational{}, Rational(2LL),
                                  std::vector<Rational>{Rational(0LL), Rational(1LL)}};  // P(n)=n, s=2
    const RecurrenceSpec order4_geom_linear{std::vector<Rational>{Rational(1LL), Rational(1LL),
                                                                   Rational(1LL), Rational(1LL)},
                                            geom_linear, {number(0), number(1), number(2), number(3)}};
    const RecurrenceSolutionResult rgl = solve_linear_recurrence(order4_geom_linear);
    check(rgl.verdict == RecurrenceVerdict::ForcingUnsupported && rgl.closed_form.is_null() &&
              !rgl.rule_verified,
          "ordem 4 + n·2^n (geometrico-polinomial): ForcingUnsupported nomeado, sem forma fechada");
    check(std::strcmp(recurrence_verdict_name(rgl.verdict), "forcing_unsupported") == 0,
          "ordem 4 + n·2^n: literal 'forcing_unsupported'");
  });

  scenario("ordem_4_par_complexo_recusa_nomeada", [&] {
    // Fora desta fatia: charpoly (r-1)(r-2)(r²-r+1) = r⁴-4r³+6r²-5r+2
    // (raizes racionais 1,2 + par complexo D=-3). Recusa nomeada, sem forma
    // fechada inventada; a geracao exata continua publicada.
    const RecurrenceSpec spec{std::vector<Rational>{Rational(4LL), Rational(-6LL), Rational(5LL),
                                                     Rational(-2LL)},
                              std::nullopt, {number(1), number(0), number(0), number(0)}};
    const RecurrenceSolutionResult r = solve_linear_recurrence(spec);
    check(r.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete &&
              r.closed_form.is_null() && !r.rule_verified,
          "ordem 4 com par complexo: CharacteristicRootsIncomplete nomeada, sem forma fechada");
    check(r.origin == ProofOrigin::Unverified,
          "ordem 4 com par complexo: recusa nao fecha origem de prova");
    check(r.generated_terms.size() > 8u && r.generated_terms[0] == Rational(1LL) &&
              r.generated_terms[1] == Rational(0LL) && r.generated_terms[2] == Rational(0LL) &&
              r.generated_terms[3] == Rational(0LL) && r.generated_terms[4] == Rational(-2LL) &&
              r.generated_terms[5] == Rational(-8LL) && r.generated_terms[6] == Rational(-20LL) &&
              r.generated_terms[7] == Rational(-42LL) && r.generated_terms[8] == Rational(-84LL),
          "ordem 4 com par complexo: geracao exata n=0..8: 1,0,0,0,-2,-8,-20,-42,-84");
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
    check(negative.verdict == DiophantineVerdict::Solved && negative.gcd_value == Integer{2} &&
              negative.particular_x == Integer{-14} && negative.particular_y == Integer{-7} &&
              negative.step_x == Integer{5} && negative.step_y == Integer{3} &&
              satisfies_at(negative, Integer{-6}, Integer{10}, Integer{14}, 2),
          "-6x+10y=14: gcd=2, particular (-14,-7), passos (5,3), verificada em t=2");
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