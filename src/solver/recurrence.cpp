// recurrence.cpp — solve_linear_recurrence: recorrências lineares coef-constantes (D1 cap 6)
// [SPRINT-2 F3]; pins: tests/solver_recurrence_test.cpp.
//
// MESMA ÁLGEBRA do dsolve constcoef (ode_exact): charpoly montado dos coeficientes, raízes
// RACIONAIS exatas pela varredura compartilhada (internal/dense_rat_poly — dono único com F2),
// constantes fixadas pelas condições iniciais via linear_solve (linalg existente — sem segunda
// verdade aritmética) e VERIFICAÇÃO POR SUBSTITUIÇÃO: termos gerados EXATAMENTE pela própria
// recorrência comparados à forma fechada publicada nos primeiros terms_checked casos.
//
// PARTICULAR (Prop 6.17) em DOIS estágios exatos — o forçante c·sⁿ NÃO é constante livre:
//   1) coeficientes B_i de P(n)=ΣB_i n^i (grau μ = multiplicidade de s na charpoly, ou 0)
//      por substituição do ansatz u_n = sⁿP(n) na regra e multiplicação por s^k:
//        Σ_i B_i·[s^k·n₀^i − Σ_j c_j·s^{k−j}·(n₀−j)^i] = c·s^k  para n₀ = 0..μ;
//      sistema QUADRADO decidido por linear_solve em Q exato (μ=0 colapsa para B = c·s^k/χ(s));
//   2) constantes homogêneas A_j pelas condições iniciais DESLOCADAS pelo particular:
//        Σ_j A_j·φ_j(n) = a_n − sⁿP(n),  n = 0..k−1 — pitfall Ex 6.18 do livro respeitado
//        (as condições se aplicam à solução COMPLETA u_n + particular).
#include "symmath/solver/recurrence.hpp"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include "internal/dense_rat_poly.hpp"       // scan densos EXATOS (dono único F2/F3)
#include "internal/poly_canon.hpp"           // canon_rat_* — aritmética canônica ÚNICA
#include "solver/solve_detail.hpp"           // exact_sqrt: D quadrado racional => caminho racional
#include "symmath/algebra/expand.hpp"        // expand: fallback da verificação por substituição
#include "symmath/algebra/structural.hpp"    // substitute: avaliação da forma publicada
#include "symmath/algebra/simplify.hpp"      // simplify: dobra numérica das substituições
#include "symmath/linalg/matrix.hpp"         // Matrix/Vector: sistemas das condições
#include "symmath/linalg/solve.hpp"          // linear_solve EXATO (Gauss/Bareiss em Q)

namespace symmath {

namespace {

// Janela de verificação por substituição: quantos termos consecutivos a forma fechada deve
// reproduzir EXATAMENTE antes de alegar rule_verified (custo O(janela·k) em Q).
constexpr std::size_t kVerifyTerms = 12;

// Limite de busca de PERÍODO pura: repetição da janela inicial (a₀..a_{k−1}) dentro deste
// número de passos alega período (dinâmica determinística para frente prova a_{n+p}=a_n);
// não encontrado no limite NÃO alega não-periodicidade — honestidade por ausência.
constexpr std::size_t kMaxPeriodSearch = 64;

/**
 * @details Monta um resultado de recorrência recusado, com veredito e falha nomeados e origem de prova não verificada.
 * @param verdict veredito de recusa
 * @param failure falha tipada associada
 * @return resultado de recusa sem forma fechada.
 */
RecurrenceSolutionResult refused(RecurrenceVerdict verdict, FailureKind failure) {
  RecurrenceSolutionResult result;
  result.verdict = verdict;
  result.failure = failure;
  result.origin = ProofOrigin::Unverified;   // recusa não fecha origem de prova
  return result;
}

/**
 * @details Eleva uma base racional a um expoente inteiro não negativo por multiplicação canônica iterada.
 * @param base base racional
 * @param exponent expoente maior ou igual a zero
 * @return base^exponent em aritmética racional exata.
 */
Rational rational_pow(const Rational& base, long long exponent) {
  Rational result(1LL);
  for (long long i = 0; i < exponent; ++i) result = canon_rat_mul(result, base);
  return result;
}

// --- FORÇANTE POLINOMIAL P(n) e GEOMÉTRICO-POLINOMIAL P(n)·sⁿ ---
// Canal distinto do legado c·sⁿ: `polynomial_coefficients` não vazio (ascendente
// em Q), coefficient == 0. base == 1 é o polinômio puro P(n); base != 1 (racional
// não nula, por tipo de ForcingTerm::base) é o geométrico-polinomial P(n)·sⁿ.
// Ordens 1 a 3 (puro e geométrico) são aceitas (verificação em
// solve_linear_recurrence); o
// particular é por COEFICIENTES INDETERMINADOS com casamento de coeficientes
// polinomiais (não por avaliação deslocada):
//   ansatz u_n = n^m·sⁿ·Q(n), Q(n) = Σ_{i=0}^d b_i·n^i,
//   m = multiplicidade da raiz s em χ(r) = r^k − c₁r^{k−1} − … − c_k
//       (0 quando s não é raiz; ressonância quando s é raiz), d = grau de P.
// Para s == 1 o fator sⁿ é 1 e cai-se no polinômio puro. L[n^p·sⁿ]/sⁿ =
// n^p − Σ_j c_j·s^{-(j+1)}·(n−(j+1))^p é polinômio de grau ≤ p−m para p ≥ m
// (os m coeficientes superiores cancelam exatamente pela multiplicidade),
// logo L[u]/sⁿ tem grau ≤ d e igualar coeficientes de n^0..n^d dá sistema
// QUADRADO (d+1)×(d+1) em Q, decidido por linear_solve — s ∈ Q mantém toda
// a aritmética em Q. As constantes homogêneas depois usam as condições
// iniciais DESLOCADAS por u_n (Ex 6.18).
bool forcing_has_polynomial_channel(const RecurrenceSpec& spec) {
  return spec.forcing.has_value() && !spec.forcing->polynomial_coefficients.empty();
}
bool polynomial_forcing_is_zero(const ForcingTerm& forcing) {
  for (const Rational& coeff : forcing.polynomial_coefficients)
    if (!coeff.is_zero()) return false;
  return true;
}
bool polynomial_forcing_active(const RecurrenceSpec& spec) {
  return forcing_has_polynomial_channel(spec) && !polynomial_forcing_is_zero(*spec.forcing);
}
// Subcanais do canal polinomial (coefficient == 0 imposto em ambos):
// base == 1 => polinômio puro; base != 1 => geométrico-polinomial P(n)·sⁿ.
bool pure_polynomial_forcing_active(const RecurrenceSpec& spec) {
  return polynomial_forcing_active(spec) && spec.forcing->coefficient.is_zero() &&
         spec.forcing->base.is_one();
}
bool geometric_polynomial_forcing_active(const RecurrenceSpec& spec) {
  return polynomial_forcing_active(spec) && spec.forcing->coefficient.is_zero() &&
         !spec.forcing->base.is_one();
}
std::vector<Rational> trimmed_polynomial(std::vector<Rational> coeffs) {
  while (!coeffs.empty() && coeffs.back().is_zero()) coeffs.pop_back();
  return coeffs;
}
Rational polynomial_value_at(const std::vector<Rational>& coeffs, std::size_t n) {
  Rational value(0LL);
  for (std::size_t i = 0; i < coeffs.size(); ++i)
    if (!coeffs[i].is_zero())
      value = canon_rat_add(
          value, canon_rat_mul(coeffs[i], rational_pow(Rational(static_cast<long long>(n)),
                                                       static_cast<long long>(i))));
  return value;
}
unsigned multiplicity_of_root(const std::vector<Rational>& coefficients, const Rational& s) {
  // χ(r) = r^k − c₁r^{k−1} − … − c_k; multiplicidade de s = nº de derivadas
  // consecutivas χ, χ′, … que se anulam em r = s (avaliação exata em Q —
  // equivalente à divisão repetida por (r − s); s ∈ Q => tudo fica em Q).
  // s == 0 também funciona (0^0 = 1 em rational_pow), embora o canal
  // geométrico-polinomial recuse base 0 antes de chegar aqui.
  std::vector<Rational> descending{ Rational(1LL) };
  for (const Rational& c : coefficients) descending.push_back(canon_rat_neg(c));
  unsigned multiplicity = 0;
  std::vector<Rational> current = descending;
  while (!current.empty()) {
    Rational value(0LL);
    for (std::size_t i = 0; i < current.size(); ++i) {
      const long long exponent = static_cast<long long>(current.size() - 1 - i);
      value = canon_rat_add(value, canon_rat_mul(current[i], rational_pow(s, exponent)));
    }
    if (!value.is_zero()) break;
    ++multiplicity;
    std::vector<Rational> derivative;
    for (std::size_t i = 0; i + 1 < current.size(); ++i) {
      const long long exponent = static_cast<long long>(current.size() - 1 - i);
      derivative.push_back(canon_rat_mul(current[i], Rational(exponent)));
    }
    current = std::move(derivative);
  }
  return multiplicity;
}
unsigned multiplicity_of_one(const std::vector<Rational>& coefficients) {
  return multiplicity_of_root(coefficients, Rational(1LL));
}
struct ParticularPolynomialTerm {
  Rational coefficient;   // b_i (zero nunca publicado)
  unsigned power;         // expoente de n no ansatz: i + m
  Rational base{Rational(1LL)};   // s do fator sⁿ (1 = polinômio puro)
};
std::optional<std::vector<ParticularPolynomialTerm>> solve_polynomial_particular(
    const std::vector<Rational>& coefficients, const std::vector<Rational>& forcing) {
  const std::vector<Rational> target = trimmed_polynomial(forcing);
  if (target.empty()) return std::vector<ParticularPolynomialTerm>{};
  const std::size_t degree = target.size() - 1;   // d
  const unsigned shift = multiplicity_of_one(coefficients);   // m (ressonância)
  std::vector<std::vector<Expression>> rows;
  Vector right_hand_side;
  for (std::size_t t = 0; t <= degree; ++t) {
    Vector entries;
    for (std::size_t i = 0; i <= degree; ++i) {
      const unsigned p = shift + static_cast<unsigned>(i);
      // L[n^p] = n^p − Σ_j c_j·(n−(j+1))^p, expandido por multiplicação repetida
      // por (n − shift_j) em Q (sem fórmula binomial — única aritmética canon_rat_*).
      std::vector<Rational> applied(p + 1, Rational(0LL));
      applied[p] = Rational(1LL);
      for (std::size_t j = 0; j < coefficients.size(); ++j) {
        const long long shift_j = static_cast<long long>(j) + 1;
        std::vector<Rational> shifted{Rational(1LL)};   // 1
        for (unsigned step = 0; step < p; ++step) {
          std::vector<Rational> next(shifted.size() + 1, Rational(0LL));
          for (std::size_t idx = 0; idx < shifted.size(); ++idx) {
            next[idx] = canon_rat_add(next[idx],
                                      canon_rat_mul(shifted[idx], Rational(-shift_j)));
            next[idx + 1] = canon_rat_add(next[idx + 1], shifted[idx]);
          }
          shifted = std::move(next);
        }
        for (std::size_t idx = 0; idx < shifted.size(); ++idx)
          applied[idx] = canon_rat_sub(applied[idx],
                                       canon_rat_mul(coefficients[j], shifted[idx]));
      }
      entries.push_back(canon_rat_expr(t <= p ? applied[t] : Rational(0LL)));
    }
    rows.push_back(entries);
    right_hand_side.push_back(canon_rat_expr(target[t]));
  }
  const LinearSolution solved = linear_solve(value_of(Matrix::from_rows(rows)), right_hand_side);
  if (!solved.unique()) return std::nullopt;
  std::vector<ParticularPolynomialTerm> terms;
  for (std::size_t i = 0; i <= degree; ++i) {
    const std::optional<Rational> value = simplify(solved.particular[i]).try_rational();
    if (!value) return std::nullopt;
    if (!value->is_zero())
      terms.push_back(ParticularPolynomialTerm{*value, shift + static_cast<unsigned>(i)});
  }
  return terms;
}
// Geométrico-polinomial P(n)·sⁿ (s ∈ Q \ {0, 1}): mesmo casamento de
// coeficientes do polinômio puro, mas o ansatz carrega o fator sⁿ e o
// deslocamento é a multiplicidade de s (não de 1). A linha t casa o
// coeficiente de n^t em L[n^{m+i}·sⁿ]/sⁿ com o de n^t em P(n):
//   L[n^p·sⁿ]/sⁿ = n^p − Σ_j c_j·s^{-(j+1)}·(n−(j+1))^p,
// expandido por multiplicação repetida por (n − shift_j) em Q e fator
// s^{-(j+1)} = 1/s^{j+1} via canon_rat_div (s racional => sem sair de Q).
// m > 0 é exatamente a ressonância: os m coeficientes superiores de cada
// linha cancelam, deixando o sistema quadrado (d+1)×(d+1) em Q.
std::optional<std::vector<ParticularPolynomialTerm>> solve_geometric_polynomial_particular(
    const std::vector<Rational>& coefficients, const std::vector<Rational>& forcing,
    const Rational& s) {
  if (s.is_zero()) return std::nullopt;
  const std::vector<Rational> target = trimmed_polynomial(forcing);
  if (target.empty()) return std::vector<ParticularPolynomialTerm>{};
  const std::size_t degree = target.size() - 1;   // d
  const unsigned shift = multiplicity_of_root(coefficients, s);   // m (ressonância em s)
  std::vector<std::vector<Expression>> rows;
  Vector right_hand_side;
  for (std::size_t t = 0; t <= degree; ++t) {
    Vector entries;
    for (std::size_t i = 0; i <= degree; ++i) {
      const unsigned p = shift + static_cast<unsigned>(i);
      std::vector<Rational> applied(p + 1, Rational(0LL));
      applied[p] = Rational(1LL);
      for (std::size_t j = 0; j < coefficients.size(); ++j) {
        const long long shift_j = static_cast<long long>(j) + 1;
        std::vector<Rational> shifted{Rational(1LL)};   // 1
        for (unsigned step = 0; step < p; ++step) {
          std::vector<Rational> next(shifted.size() + 1, Rational(0LL));
          for (std::size_t idx = 0; idx < shifted.size(); ++idx) {
            next[idx] = canon_rat_add(next[idx],
                                      canon_rat_mul(shifted[idx], Rational(-shift_j)));
            next[idx + 1] = canon_rat_add(next[idx + 1], shifted[idx]);
          }
          shifted = std::move(next);
        }
        const auto inv_s_pow = canon_rat_div(Rational(1LL), rational_pow(s, shift_j));
        if (!inv_s_pow) return std::nullopt;
        const Rational factor = canon_rat_mul(coefficients[j], *inv_s_pow);
        for (std::size_t idx = 0; idx < shifted.size(); ++idx)
          applied[idx] = canon_rat_sub(applied[idx], canon_rat_mul(factor, shifted[idx]));
      }
      entries.push_back(canon_rat_expr(t <= p ? applied[t] : Rational(0LL)));
    }
    rows.push_back(entries);
    right_hand_side.push_back(canon_rat_expr(target[t]));
  }
  const LinearSolution solved = linear_solve(value_of(Matrix::from_rows(rows)), right_hand_side);
  if (!solved.unique()) return std::nullopt;
  std::vector<ParticularPolynomialTerm> terms;
  for (std::size_t i = 0; i <= degree; ++i) {
    const std::optional<Rational> value = simplify(solved.particular[i]).try_rational();
    if (!value) return std::nullopt;
    if (!value->is_zero())
      terms.push_back(ParticularPolynomialTerm{*value, shift + static_cast<unsigned>(i), s});
  }
  return terms;
}
Rational polynomial_particular_at(const std::vector<ParticularPolynomialTerm>& terms,
                                  std::size_t n) {
  Rational value(0LL);
  for (const auto& term : terms) {
    Rational term_value = canon_rat_mul(
        term.coefficient,
        rational_pow(Rational(static_cast<long long>(n)), static_cast<long long>(term.power)));
    if (!term.base.is_one())
      term_value = canon_rat_mul(term_value, rational_pow(term.base, static_cast<long long>(n)));
    value = canon_rat_add(value, term_value);
  }
  return value;
}
std::vector<Expression> polynomial_particular_summands(
    const std::vector<ParticularPolynomialTerm>& terms, const Expression& n_symbol) {
  std::vector<Expression> summands;
  summands.reserve(terms.size());
  for (const auto& term : terms) {
    std::vector<Expression> factors{canon_rat_expr(term.coefficient)};
    if (term.power > 0)
      factors.push_back(make_pow(n_symbol, number(static_cast<long long>(term.power))));
    if (!term.base.is_one())
      factors.push_back(make_pow(canon_rat_expr(term.base), n_symbol));
    summands.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
  }
  return summands;
}

/**
 * @details Gera exatamente os primeiros termos de uma recorrência linear pela própria regra, incluindo o forcante c·sⁿ, e pode estender a busca para detectar período por repetição da janela inicial.
 * @param spec especificação da recorrência
 * @param initials termos iniciais
 * @param count quantidade de termos a gerar
 * @param search_period se deve estender a busca para detectar período
 * @return termos gerados e, quando pedido, o período detectado na primeira repetição da janela inicial.
 */
std::pair<std::vector<Rational>, std::optional<long long>> generate_terms(
    const RecurrenceSpec& spec, const std::vector<Rational>& initials, std::size_t count,
    bool search_period) {
  const std::size_t order = spec.coefficients.size();
  std::vector<Rational> terms = initials;
  const std::size_t limit =
      search_period ? std::max(count, kMaxPeriodSearch + order) : count;

  std::vector<Rational> powers{Rational(1LL)};   // s⁰, s¹, … por multiplicação canônica
  auto power_of_s = [&](std::size_t n) {
    while (powers.size() <= n) {
      const Rational last = powers.back();
      powers.push_back(spec.forcing ? canon_rat_mul(last, spec.forcing->base) : last);
    }
  };

  const auto window_matches_start = [&](std::size_t start) {
    for (std::size_t j = 0; j < order; ++j)
      if (!(terms[start + j] == terms[j])) return false;
    return true;
  };
  std::optional<long long> period;

  while (terms.size() < limit) {
    const std::size_t n = terms.size();
    Rational value(0LL);
    for (std::size_t j = 0; j < order; ++j)
      value = canon_rat_add(value, canon_rat_mul(spec.coefficients[j], terms[n - 1 - j]));
    if (spec.forcing && forcing_has_polynomial_channel(spec)) {
      power_of_s(n);   // P(n)·sⁿ avaliado no índice alvo n (puro: s=1; geométrico-polinomial: s != 1)
      value = canon_rat_add(
          value, canon_rat_mul(polynomial_value_at(spec.forcing->polynomial_coefficients, n),
                               powers[n]));
    } else if (spec.forcing && !spec.forcing->coefficient.is_zero()) {
      power_of_s(n);
      value = canon_rat_add(value, canon_rat_mul(spec.forcing->coefficient, powers[n]));
    }
    terms.push_back(value);

    if (search_period && !period.has_value() && terms.size() > order) {
      for (std::size_t p = 1; p <= kMaxPeriodSearch && p + order <= terms.size(); ++p)
        if (window_matches_start(p)) { period = static_cast<long long>(p); break; }
    }
  }
  if (terms.size() > count) terms.resize(count);
  return std::make_pair(std::move(terms), period);
}

// --- [QUADR-IRRACIONAL] charpoly quadrática com discriminante D > 0 NÃO-quadrado em Q ---
// Raízes r = (c1 ± √D)/2 (charpoly r² − c1·r − c2). Aritmética EXATA em Q(√D) via
// pares (u, v) = u + v·√D: multiplicação (u1u2 + v1v2·D) + (u1v2 + v1u2)·√D e divisão
// pelo conjugado (norma u² − v²·D ∈ Q ≠ 0 p/ D não-quadrado). Sistema 2×2 por Cramer
// sobre o campo (conjugado: a0,a1 racionais => B é o conjugado de A). Publica
// A·r1^n + B·r2^n e VERIFICA por substituição nos termos gerados — com fallback
// expand+simplify, pois simplify sozinho não expande r^n para n >= 6 (medido).
struct QuadElem {
  Rational u;   // parte racional
  Rational v;   // coeficiente de √D
};
QuadElem quad_add(QuadElem a, QuadElem b) { return {canon_rat_add(a.u, b.u), canon_rat_add(a.v, b.v)}; }
QuadElem quad_sub(QuadElem a, QuadElem b) { return {canon_rat_sub(a.u, b.u), canon_rat_sub(a.v, b.v)}; }
QuadElem quad_mul(QuadElem a, QuadElem b, const Rational& d) {
  return {canon_rat_add(canon_rat_mul(a.u, b.u), canon_rat_mul(canon_rat_mul(a.v, b.v), d)),
          canon_rat_add(canon_rat_mul(a.u, b.v), canon_rat_mul(a.v, b.u))};
}
std::optional<QuadElem> quad_div(QuadElem a, QuadElem b, const Rational& d) {
  const Rational norm = canon_rat_sub(canon_rat_mul(b.u, b.u), canon_rat_mul(canon_rat_mul(b.v, b.v), d));
  if (norm.is_zero()) return std::nullopt;
  const QuadElem conj{b.u, canon_rat_neg(b.v)};
  const QuadElem num = quad_mul(a, conj, d);
  const auto u = canon_rat_div(num.u, norm);
  const auto v = canon_rat_div(num.v, norm);
  if (!u || !v) return std::nullopt;
  return QuadElem{*u, *v};
}
Expression quad_to_expression(const QuadElem& elem, const Rational& d) {
  if (elem.v.is_zero()) return canon_rat_expr(elem.u);
  const Expression radical = sqrt(canon_rat_expr(d));
  const Expression sqrt_term = elem.v.is_one() ? radical : make_mul({canon_rat_expr(elem.v), radical});
  if (elem.u.is_zero()) return simplify(sqrt_term);
  return simplify(make_add({canon_rat_expr(elem.u), sqrt_term}));
}
std::optional<RecurrenceSolutionResult> solve_quadratic_irrational(
    const RecurrenceSpec& spec, const std::vector<Rational>& initials,
    const std::vector<Rational>& terms, std::size_t verify_len,
    const std::optional<long long>& period) {
  if (spec.coefficients.size() != 2 || initials.size() != 2) return std::nullopt;
  // Forcante: canal polinomial puro (base 1) e geométrico-polinomial P(n)·sⁿ
  // (base != 1, já validados em solve_linear_recurrence) entram aqui — s
  // racional não é raiz de charpoly irredutível, logo m = 0 por teste de
  // derivadas; legado c·sⁿ segue recusa (nullopt -> CharacteristicRootsIncomplete).
  std::vector<ParticularPolynomialTerm> particular;
  if (pure_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (geometric_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_geometric_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients, spec.forcing->base);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (forcing_has_polynomial_channel(spec) ||
             (spec.forcing && !spec.forcing->coefficient.is_zero())) {
    return std::nullopt;
  }
  const Rational c1 = spec.coefficients[0];
  const Rational c2 = spec.coefficients[1];
  const Rational d = canon_rat_add(canon_rat_mul(c1, c1), canon_rat_mul(Rational(4LL), c2));
  if (d.is_zero() || d.is_negative() || solver_detail::exact_sqrt(d)) return std::nullopt;
  const auto half_c1 = canon_rat_div(c1, Rational(2LL));
  if (!half_c1) return std::nullopt;
  const QuadElem r1{*half_c1, Rational(1LL, 2LL)};
  const QuadElem r2{*half_c1, Rational(-1LL, 2LL)};
  const QuadElem det = quad_sub(r2, r1);   // r2 − r1 = −√D
  // Condições DESLOCADAS pelo particular (Ex 6.18): homogêneo satisfaz a_n − u_n.
  const Rational eff0 = canon_rat_sub(initials[0], polynomial_particular_at(particular, 0));
  const Rational eff1 = canon_rat_sub(initials[1], polynomial_particular_at(particular, 1));
  const auto a_coef = quad_div(quad_sub(quad_mul({eff0, Rational{}}, r2, d), {eff1, Rational{}}), det, d);
  const auto b_coef = quad_div(quad_sub({eff1, Rational{}}, quad_mul({eff0, Rational{}}, r1, d)), det, d);
  if (!a_coef || !b_coef) return std::nullopt;
  const Expression n_symbol = symbol("n");
  std::vector<Expression> summands;
  const auto add_root_term = [&](const QuadElem& coef, const QuadElem& root) {
    if (coef.u.is_zero() && coef.v.is_zero()) return;
    summands.push_back(make_mul({quad_to_expression(coef, d),
                                 make_pow(quad_to_expression(root, d), n_symbol)}));
  };
  add_root_term(*a_coef, r1);
  add_root_term(*b_coef, r2);
  const std::vector<Expression> particular_summands =
      polynomial_particular_summands(particular, n_symbol);
  summands.insert(summands.end(), particular_summands.begin(), particular_summands.end());
  RecurrenceSolutionResult result;
  result.generated_terms = terms;
  result.period = period;
  result.closed_form = summands.empty() ? number(0)
                       : summands.size() == 1 ? simplify(summands[0])
                                              : simplify(make_add(summands));
  // Verificação por substituição nos termos gerados. simplify/expand sozinho
  // NÃO dobra pow(D,-1/2) com -1/5·√D (assimetria medida do simplificador:
  // coeficientes negativos de √D ficam fora da forma canônica pow(D,-1/2)),
  // logo o fallback é a avaliação EXATA da própria forma A·r1^n+B·r2^n em
  // Q(√D) — mesma verificação, sem passar pela ortografia de simplify.
  const auto field_value_at = [&](std::size_t n) -> std::optional<Rational> {
    QuadElem p1{Rational(1LL), Rational{}};
    QuadElem p2{Rational(1LL), Rational{}};
    for (std::size_t i = 0; i < n; ++i) { p1 = quad_mul(p1, r1, d); p2 = quad_mul(p2, r2, d); }
    const QuadElem total = quad_add(quad_mul(*a_coef, p1, d), quad_mul(*b_coef, p2, d));
    if (!total.v.is_zero()) return std::nullopt;   // valor não-racional: não fecha
    return canon_rat_add(total.u, polynomial_particular_at(particular, n));
  };
  const std::size_t budget = std::min(terms.size(), verify_len);
  std::size_t checked = 0;
  bool all_matched = budget > 0;
  for (std::size_t n = 0; n < budget; ++n) {
    const Expression at_n = simplify(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}}));
    auto got = at_n.try_rational();
    if (!got || !(*got == terms[n])) {
      const Expression expanded = simplify(expand(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}})));
      got = expanded.try_rational();
    }
    if (!got || !(*got == terms[n])) got = field_value_at(n);
    if (!got || !(*got == terms[n])) { all_matched = false; break; }
    ++checked;
  }
  result.rule_verified = all_matched && checked == budget;
  result.terms_checked = checked;
  // REVIEW(contract)[likely]: verdict is Solved even when rule_verified is false; expected Solved only when verification closed, else a distinct unverified verdict.
  result.verdict = RecurrenceVerdict::Solved;
  result.origin = result.rule_verified ? ProofOrigin::VerificationBySubstitution
                                       : (period ? ProofOrigin::ExhaustiveEnumeration : ProofOrigin::Unverified);
  return result;
}

// --- [PAR-COMPLEXO] charpoly quadrática com discriminante D < 0 ---
// Raízes conjugadas r± = α ± i·β, α = c1/2, β = √(-D)/2, módulo ρ = √(-c2)
// (ρ² = α²+β² = -c2 > 0 pois D<0) e ângulo θ = acos(α/ρ) ∈ (0, π).
// A solução real publicada é a forma polar
//   A·ρ^n·cos(n·θ) + B·ρ^n·sin(n·θ)
// com A = a0 e B = (a1 - α·a0)/β. Derivação exata sobre o campo Q(√D)
// (D<0: √D = i·√(-D)): resolve-se C·r1^n + conj(C)·r2^n no mesmo sistema
// 2×2 de [QUADR-IRRACIONAL] (conjugado no campo = conjugado complexo) e
// converte-se C = u + v·√D para A = 2u, B = -2v·√(-D) — sem nenhum
// ângulo aproximado: θ vive como ArcCos(α/ρ) exato. Verificação exata
// nos termos gerados: primeiro simplify/expand da forma publicada
// (fecha quando θ é ângulo notável, ex. π/3 e 2π/3), depois o fallback
// em Q(√D) sobre a forma complexa equivalente — mesma disciplina do
// caminho irracional. Ordem >= 3 com par complexo segue recusa: a
// Ordem 3 com uma raiz racional simples: solve_order3_complex_residual (antes do
// residual quadrático); ordem >= 4 com par complexo segue recusa nomeada.
std::optional<RecurrenceSolutionResult> solve_complex_pair(
    const RecurrenceSpec& spec, const std::vector<Rational>& initials,
    const std::vector<Rational>& terms, std::size_t verify_len,
    const std::optional<long long>& period) {
  if (spec.coefficients.size() != 2 || initials.size() != 2) return std::nullopt;
  // Forcante: canal polinomial puro (base 1) e geométrico-polinomial P(n)·sⁿ
  // (base != 1, já validados em solve_linear_recurrence) entram aqui; legado
  // c·sⁿ segue recusa. Raízes não-reais => s racional não é raiz (m = 0 por
  // teste de derivadas em s, não apenas em 1).
  std::vector<ParticularPolynomialTerm> particular;
  if (pure_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (geometric_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_geometric_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients, spec.forcing->base);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (forcing_has_polynomial_channel(spec) ||
             (spec.forcing && !spec.forcing->coefficient.is_zero())) {
    return std::nullopt;
  }
  const Rational c1 = spec.coefficients[0];
  const Rational c2 = spec.coefficients[1];
  const Rational d = canon_rat_add(canon_rat_mul(c1, c1), canon_rat_mul(Rational(4LL), c2));
  if (d.is_zero() || !d.is_negative()) return std::nullopt;   // D >= 0: outro caminho
  const auto alpha = canon_rat_div(c1, Rational(2LL));
  if (!alpha) return std::nullopt;
  const Rational minus_d = canon_rat_neg(d);
  const Rational rho_sq = canon_rat_neg(c2);                  // ρ² = -c2 > 0
  if (rho_sq.is_zero() || rho_sq.is_negative()) return std::nullopt;
  const auto sqrt_rat_expr = [](const Rational& q) -> Expression {
    if (const auto sq = solver_detail::exact_sqrt(q)) return canon_rat_expr(*sq);
    return sqrt(canon_rat_expr(q));
  };
  const Expression rho_expr = sqrt_rat_expr(rho_sq);
  const QuadElem r1{*alpha, Rational(1LL, 2LL)};
  const QuadElem r2{*alpha, Rational(-1LL, 2LL)};
  const QuadElem det = quad_sub(r2, r1);   // r2 - r1 = -√D
  // Condições DESLOCADAS pelo particular (Ex 6.18): homogêneo satisfaz a_n − u_n.
  const Rational eff0 = canon_rat_sub(initials[0], polynomial_particular_at(particular, 0));
  const Rational eff1 = canon_rat_sub(initials[1], polynomial_particular_at(particular, 1));
  const auto a_coef = quad_div(quad_sub(quad_mul({eff0, Rational{}}, r2, d), {eff1, Rational{}}), det, d);
  const auto b_coef = quad_div(quad_sub({eff1, Rational{}}, quad_mul({eff0, Rational{}}, r1, d)), det, d);
  if (!a_coef || !b_coef) return std::nullopt;
  // Defesa: b_coef deve ser o conjugado de a_coef no campo (v -> -v).
  if (!(b_coef->u == a_coef->u && b_coef->v == canon_rat_neg(a_coef->v))) return std::nullopt;
  const Rational a_rat = canon_rat_mul(Rational(2LL), a_coef->u);
  const Rational b_coeff = canon_rat_mul(Rational(-2LL), a_coef->v);   // B = b_coeff * √(-D)
  // θ = acos(α/ρ): racional quando ρ é racional, senão α·ρ^{-1}.
  Expression theta;
  if (const auto rho_rat = solver_detail::exact_sqrt(rho_sq)) {
    const auto arg = canon_rat_div(*alpha, *rho_rat);
    if (!arg) return std::nullopt;
    theta = simplify(make_fn(FnKind::ArcCos, {canon_rat_expr(*arg)}));
  } else if (alpha->is_zero()) {
    theta = make_fn(FnKind::ArcCos, {number(0)});
  } else {
    const Expression arg = simplify(make_mul({canon_rat_expr(*alpha), make_pow(rho_expr, number(-1))}));
    if (arg.is_null()) return std::nullopt;
    theta = simplify(make_fn(FnKind::ArcCos, {arg}));
  }
  if (theta.is_null()) return std::nullopt;
  const Expression n_symbol = symbol("n");
  const Expression angle = make_mul({n_symbol, theta});
  const auto rho_rat_value = solver_detail::exact_sqrt(rho_sq);
  const bool rho_is_one = rho_rat_value && rho_rat_value->is_one();
  std::vector<Expression> summands;
  const auto add_polar_term = [&](const Rational& coeff, const Expression& coeff_expr,
                                  FnKind kind) {
    if (coeff.is_zero()) return;
    std::vector<Expression> factors{coeff_expr};
    if (!rho_is_one) factors.push_back(make_pow(rho_expr, n_symbol));
    factors.push_back(make_fn(kind, {angle}));
    summands.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
  };
  add_polar_term(a_rat, canon_rat_expr(a_rat), FnKind::Cos);
  if (!b_coeff.is_zero()) {
    Expression b_expr = b_coeff.is_one() ? sqrt_rat_expr(minus_d)
                                         : make_mul({canon_rat_expr(b_coeff), sqrt_rat_expr(minus_d)});
    const Expression simplified_b = simplify(b_expr);
    if (!simplified_b.is_null()) b_expr = simplified_b;
    std::vector<Expression> factors{b_expr};
    if (!rho_is_one) factors.push_back(make_pow(rho_expr, n_symbol));
    factors.push_back(make_fn(FnKind::Sin, {angle}));
    summands.push_back(make_mul(factors));
  }
  const std::vector<Expression> particular_summands =
      polynomial_particular_summands(particular, n_symbol);
  summands.insert(summands.end(), particular_summands.begin(), particular_summands.end());
  RecurrenceSolutionResult result;
  result.generated_terms = terms;
  result.period = period;
  Expression raw_closed = summands.empty() ? number(0)
                        : summands.size() == 1 ? summands[0] : make_add(summands);
  const Expression simplified_closed = simplify(raw_closed);
  result.closed_form = simplified_closed.is_null() ? raw_closed : simplified_closed;
  const auto field_value_at = [&](std::size_t n) -> std::optional<Rational> {
    QuadElem p1{Rational(1LL), Rational{}};
    QuadElem p2{Rational(1LL), Rational{}};
    for (std::size_t i = 0; i < n; ++i) { p1 = quad_mul(p1, r1, d); p2 = quad_mul(p2, r2, d); }
    const QuadElem total = quad_add(quad_mul(*a_coef, p1, d), quad_mul(*b_coef, p2, d));
    if (!total.v.is_zero()) return std::nullopt;
    return canon_rat_add(total.u, polynomial_particular_at(particular, n));
  };
  const std::size_t budget = std::min(terms.size(), verify_len);
  std::size_t checked = 0;
  bool all_matched = budget > 0;
  for (std::size_t n = 0; n < budget; ++n) {
    const Expression at_n = simplify(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}}));
    auto got = at_n.try_rational();
    if (!got || !(*got == terms[n])) {
      const Expression expanded = simplify(expand(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}})));
      got = expanded.try_rational();
    }
    if (!got || !(*got == terms[n])) got = field_value_at(n);
    if (!got || !(*got == terms[n])) { all_matched = false; break; }
    ++checked;
  }
  result.rule_verified = all_matched && checked == budget;
  result.terms_checked = checked;
  // REVIEW(contract)[likely]: verdict is Solved even when rule_verified is false; expected Solved only when verification closed, else a distinct unverified verdict.
  result.verdict = RecurrenceVerdict::Solved;
  result.origin = result.rule_verified ? ProofOrigin::VerificationBySubstitution
                                       : (period ? ProofOrigin::ExhaustiveEnumeration : ProofOrigin::Unverified);
  return result;
}

// --- [QUADR-RESIDUAL] charpoly com residual quadrático irredutível sobre Q ---
// Ordem >= 3: raízes racionais (com multiplicidades) + UMA quadrática mônica
// residual r² + c1·r + c0 com D = c1² − 4c0 > 0 não-quadrado. As bases
// n^i·r^n (raízes racionais) e r±^n (r± = (−c1 ± √D)/2) formam um sistema de
// ordem equações resolvido por Gauss-Jordan sobre o campo Q(√D) (mesma
// aritmética QuadElem da quadrática de ordem 2). Coeficientes de raízes
// racionais SAIEM racionais (checagem explícita: se não saírem, recusa).
// Verificação exata em Q(√D) nos termos gerados. Forcante legado e D <= 0
// recusam; polinômio puro (base 1) e geométrico-polinomial (base != 1,
// coefficient == 0 — ordem 3 pelo despacho; ordem >= 4 já recusou em
// solve_linear_recurrence) entram como particular n^m·sⁿ·Q(n) de
// solve_polynomial_particular (m = multiplicidade de 1) ou de
// solve_geometric_polynomial_particular (m = multiplicidade de s), com as
// condições iniciais DESLOCADAS por u_n e o particular somado à forma
// homogênea em Q(√D) (Ex 6.18, mesmo padrão das ordens 1 e 2).
// (D < 0 na ordem 3 é tratado por solve_order3_complex_residual, antes deste caminho).
bool quad_is_zero(const QuadElem& e) { return e.u.is_zero() && e.v.is_zero(); }

struct ResidualBasisTerm {
  bool is_quad = false;
  Rational rational_root;   // quando !is_quad
  unsigned power = 0;       // expoente de n (raízes racionais com multiplicidade)
  QuadElem quad_root;       // quando is_quad
};

std::optional<RecurrenceSolutionResult> solve_quadratic_residual(
    const RecurrenceSpec& spec, const std::vector<Rational>& initials,
    const std::vector<Rational>& terms, std::size_t verify_len,
    const std::optional<long long>& period, const densepoly::RootScanResult& scan) {
  // Particular (ordem 3): ansatz n^m·sⁿ·Q(n) sobre a charpoly completa —
  // polinômio puro via solve_polynomial_particular (s = 1) ou
  // geométrico-polinomial via solve_geometric_polynomial_particular (m =
  // multiplicidade de s). Canal polinomial com coefficient != 0 e legado
  // recusam aqui (o portão já limitou o canal polinomial à ordem <= 3).
  std::vector<ParticularPolynomialTerm> particular;
  if (pure_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (geometric_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_geometric_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients, spec.forcing->base);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (forcing_has_polynomial_channel(spec) ||
             (spec.forcing && !spec.forcing->coefficient.is_zero())) {
    return std::nullopt;
  }
  if (!scan.complete || !scan.residual || scan.residual->size() != 3) return std::nullopt;
  const densepoly::Dense& residual = *scan.residual;
  if (!residual[2].is_one()) return std::nullopt;  // mônica (charpoly mônica)
  const Rational d = canon_rat_sub(canon_rat_mul(residual[1], residual[1]),
                                   canon_rat_mul(Rational(4LL), residual[0]));
  if (d.is_zero() || d.is_negative() || solver_detail::exact_sqrt(d)) return std::nullopt;
  const auto half_c1 = canon_rat_div(canon_rat_neg(residual[1]), Rational(2LL));
  if (!half_c1) return std::nullopt;
  const QuadElem r1{*half_c1, Rational(1LL, 2LL)};
  const QuadElem r2{*half_c1, Rational(-1LL, 2LL)};
  std::vector<ResidualBasisTerm> basis;
  for (const auto& [root, mult] : scan.roots) {
    if (root.is_zero() && mult > 1) return std::nullopt;  // n^i·0^n (i>0) é zero idêntico
    for (unsigned i = 0; i < mult; ++i) {
      if (root.is_zero() && i > 0) continue;
      basis.push_back(ResidualBasisTerm{false, root, i, QuadElem{}});
    }
  }
  basis.push_back(ResidualBasisTerm{true, Rational{}, 0, r1});
  basis.push_back(ResidualBasisTerm{true, Rational{}, 0, r2});
  if (basis.size() != spec.coefficients.size()) return std::nullopt;
  const auto basis_value_at = [&](const ResidualBasisTerm& term, std::size_t n) {
    if (!term.is_quad) {
      Rational value = rational_pow(term.rational_root, static_cast<long long>(n));
      if (term.power > 0)
        value = canon_rat_mul(value, rational_pow(Rational(static_cast<long long>(n)),
                                                  static_cast<long long>(term.power)));
      return QuadElem{value, Rational{}};
    }
    QuadElem p{Rational(1LL), Rational{}};
    for (std::size_t i = 0; i < n; ++i) p = quad_mul(p, term.quad_root, d);
    return p;
  };
  // Gauss-Jordan sobre Q(√D), sistema aumentado ordem × (ordem + 1).
  const std::size_t order = basis.size();
  std::vector<std::vector<QuadElem>> aug(order, std::vector<QuadElem>(order + 1));
  for (std::size_t row = 0; row < order; ++row) {
    for (std::size_t col = 0; col < order; ++col) aug[row][col] = basis_value_at(basis[col], row);
    // Condições DESLOCADAS pelo particular (Ex 6.18): homogêneo satisfaz a_n − u_n.
    aug[row][order] = QuadElem{canon_rat_sub(initials[row], polynomial_particular_at(particular, row)),
                               Rational{}};
  }
  for (std::size_t col = 0; col < order; ++col) {
    std::size_t pivot = col;
    while (pivot < order && quad_is_zero(aug[pivot][col])) ++pivot;
    if (pivot == order) return std::nullopt;  // singular: sem forma (recusa)
    if (pivot != col) std::swap(aug[pivot], aug[col]);
    const auto inv_pivot = quad_div({Rational(1LL), Rational{}}, aug[col][col], d);
    if (!inv_pivot) return std::nullopt;
    for (std::size_t c = col; c <= order; ++c) aug[col][c] = quad_mul(aug[col][c], *inv_pivot, d);
    for (std::size_t row = 0; row < order; ++row) {
      if (row == col || quad_is_zero(aug[row][col])) continue;
      const QuadElem factor = aug[row][col];
      for (std::size_t c = col; c <= order; ++c)
        aug[row][c] = quad_sub(aug[row][c], quad_mul(factor, aug[col][c], d));
    }
  }
  std::vector<QuadElem> coefficients(order);
  for (std::size_t i = 0; i < order; ++i) coefficients[i] = aug[i][order];
  const Expression n_symbol = symbol("n");
  std::vector<Expression> summands;
  for (std::size_t j = 0; j < order; ++j) {
    if (quad_is_zero(coefficients[j])) continue;
    if (basis[j].is_quad) {
      summands.push_back(make_mul({quad_to_expression(coefficients[j], d),
                                   make_pow(quad_to_expression(basis[j].quad_root, d), n_symbol)}));
    } else {
      if (!coefficients[j].v.is_zero()) return std::nullopt;  // coeficiente de raiz racional não-racional
      std::vector<Expression> factors{canon_rat_expr(coefficients[j].u)};
      if (basis[j].power > 0)
        factors.push_back(make_pow(n_symbol, number(static_cast<long long>(basis[j].power))));
      if (!basis[j].rational_root.is_one())
        factors.push_back(make_pow(canon_rat_expr(basis[j].rational_root), n_symbol));
      summands.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
    }
  }
  const std::vector<Expression> particular_summands =
      polynomial_particular_summands(particular, n_symbol);
  summands.insert(summands.end(), particular_summands.begin(), particular_summands.end());
  RecurrenceSolutionResult result;
  result.generated_terms = terms;
  result.period = period;
  result.closed_form = summands.empty() ? number(0)
                       : summands.size() == 1 ? simplify(summands[0])
                                              : simplify(make_add(summands));
  const auto field_value_at = [&](std::size_t n) -> std::optional<Rational> {
    QuadElem total{Rational{}, Rational{}};
    for (std::size_t j = 0; j < order; ++j)
      total = quad_add(total, quad_mul(coefficients[j], basis_value_at(basis[j], n), d));
    if (!total.v.is_zero()) return std::nullopt;
    return canon_rat_add(total.u, polynomial_particular_at(particular, n));
  };
  const std::size_t budget = std::min(terms.size(), verify_len);
  std::size_t checked = 0;
  bool all_matched = budget > 0;
  for (std::size_t n = 0; n < budget; ++n) {
    const Expression at_n = simplify(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}}));
    auto got = at_n.try_rational();
    if (!got || !(*got == terms[n])) {
      const Expression expanded = simplify(expand(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}})));
      got = expanded.try_rational();
    }
    if (!got || !(*got == terms[n])) got = field_value_at(n);
    if (!got || !(*got == terms[n])) { all_matched = false; break; }
    ++checked;
  }
  result.rule_verified = all_matched && checked == budget;
  result.terms_checked = checked;
  // REVIEW(contract)[likely]: verdict is Solved even when rule_verified is false; expected Solved only when verification closed, else a distinct unverified verdict.
  result.verdict = RecurrenceVerdict::Solved;
  result.origin = result.rule_verified ? ProofOrigin::VerificationBySubstitution
                                       : (period ? ProofOrigin::ExhaustiveEnumeration : ProofOrigin::Unverified);
  return result;
}

// --- [PAR-COMPLEXO-ORDEM-3] charpoly cúbica com par complexo + raiz racional ---
// χ(r) = (r − s)(r² + c1·r + c0) com s ∈ Q\{0} simples (única raiz racional da
// varredura) e D = c1² − 4·c0 < 0: par conjugado r± = α ± i·β, α = −c1/2,
// β = √(−D)/2, módulo ρ = √c0 (c0 = r1·r2 = ρ² > 0 pois D < 0) e θ = acos(α/ρ).
// Sistema 3×3 por Gauss-Jordan sobre o campo Q(√D) (mesma aritmética QuadElem e
// mesma conversão polar da ordem 2: coeficiente C = u + v·√D de r1 vira
// A = 2u e B = −2v·√(−D); o coeficiente de s é conferido racional e vira
// C·s^n). Publica A·ρ^n·cos(n·θ) + B·ρ^n·sin(n·θ) + C·s^n e VERIFICA por
// substituição nos termos gerados (budget order + kVerifyTerms = 15, logo
// n = 0..8 e além), com fallback exato em Q(√D) sobre a forma complexa
// equivalente — mesma disciplina de solve_complex_pair. Polinômio puro
// (base 1) e geométrico-polinomial (base != 1, coefficient == 0 em ambos)
// entram como particular n^m·sⁿ·Q(n) de solve_polynomial_particular
// (m = multiplicidade de 1) ou de solve_geometric_polynomial_particular
// (m = multiplicidade de s), com as condições iniciais DESLOCADAS por u_n
// e o particular somado à forma polar (Ex 6.18); forcante legado, s = 0,
// raiz racional com multiplicidade ou D >= 0 recusam (ordem >= 4 não entra
// aqui: o despacho exige ordem == 3).
std::optional<RecurrenceSolutionResult> solve_order3_complex_residual(
    const RecurrenceSpec& spec, const std::vector<Rational>& initials,
    const std::vector<Rational>& terms, std::size_t verify_len,
    const std::optional<long long>& period, const densepoly::RootScanResult& scan) {
  if (spec.coefficients.size() != 3 || initials.size() != 3) return std::nullopt;
  if (spec.forcing && !spec.forcing->coefficient.is_zero()) return std::nullopt;
  // Particular: ansatz n^m·sⁿ·Q(n) sobre a charpoly completa (m =
  // multiplicidade de 1 no polinômio puro, de s no geométrico-polinomial;
  // aqui a raiz racional é simples, mas a função usa a charpoly inteira,
  // sem pressupor m = 0/1). Canal polinomial com coefficient != 0 já
  // recusou acima; outro canal polinomial recusa aqui.
  std::vector<ParticularPolynomialTerm> particular;
  if (pure_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (geometric_polynomial_forcing_active(spec)) {
    const auto solved_particular = solve_geometric_polynomial_particular(
        spec.coefficients, spec.forcing->polynomial_coefficients, spec.forcing->base);
    if (!solved_particular) return std::nullopt;
    particular = std::move(*solved_particular);
  } else if (forcing_has_polynomial_channel(spec)) {
    return std::nullopt;
  }
  if (!scan.complete || !scan.residual || scan.residual->size() != 3) return std::nullopt;
  if (scan.roots.size() != 1 || scan.roots[0].second != 1) return std::nullopt;
  const Rational s = scan.roots[0].first;
  if (s.is_zero()) return std::nullopt;   // 0^n não se publica como C·s^n
  const densepoly::Dense& residual = *scan.residual;
  if (!residual[2].is_one()) return std::nullopt;  // mônica (charpoly mônica)
  const Rational d = canon_rat_sub(canon_rat_mul(residual[1], residual[1]),
                                   canon_rat_mul(Rational(4LL), residual[0]));
  if (d.is_zero() || !d.is_negative()) return std::nullopt;   // D >= 0: outro caminho
  const Rational rho_sq = residual[0];   // ρ² = c0 = r1·r2 > 0 (imposto por D < 0)
  if (rho_sq.is_zero() || rho_sq.is_negative()) return std::nullopt;
  const auto alpha = canon_rat_div(canon_rat_neg(residual[1]), Rational(2LL));
  if (!alpha) return std::nullopt;
  const QuadElem r1{*alpha, Rational(1LL, 2LL)};
  const QuadElem r2{*alpha, Rational(-1LL, 2LL)};
  // Bases: r1^n, r2^n (índices 0, 1) e s^n (índice 2).
  const auto basis_value_at = [&](std::size_t idx, std::size_t n) -> QuadElem {
    if (idx == 2) return QuadElem{rational_pow(s, static_cast<long long>(n)), Rational{}};
    QuadElem p{Rational(1LL), Rational{}};
    const QuadElem& root = idx == 0 ? r1 : r2;
    for (std::size_t i = 0; i < n; ++i) p = quad_mul(p, root, d);
    return p;
  };
  constexpr std::size_t order3 = 3;
  std::vector<std::vector<QuadElem>> aug(order3, std::vector<QuadElem>(order3 + 1));
  for (std::size_t row = 0; row < order3; ++row) {
    for (std::size_t col = 0; col < order3; ++col) aug[row][col] = basis_value_at(col, row);
    // Condições DESLOCADAS pelo particular (Ex 6.18): homogêneo satisfaz a_n − u_n.
    aug[row][order3] = QuadElem{canon_rat_sub(initials[row], polynomial_particular_at(particular, row)),
                                Rational{}};
  }
  for (std::size_t col = 0; col < order3; ++col) {
    std::size_t pivot = col;
    while (pivot < order3 && quad_is_zero(aug[pivot][col])) ++pivot;
    if (pivot == order3) return std::nullopt;  // singular: sem forma (recusa)
    if (pivot != col) std::swap(aug[pivot], aug[col]);
    const auto inv_pivot = quad_div({Rational(1LL), Rational{}}, aug[col][col], d);
    if (!inv_pivot) return std::nullopt;
    for (std::size_t c = col; c <= order3; ++c) aug[col][c] = quad_mul(aug[col][c], *inv_pivot, d);
    for (std::size_t row = 0; row < order3; ++row) {
      if (row == col || quad_is_zero(aug[row][col])) continue;
      const QuadElem factor = aug[row][col];
      for (std::size_t c = col; c <= order3; ++c)
        aug[row][c] = quad_sub(aug[row][c], quad_mul(factor, aug[col][c], d));
    }
  }
  std::vector<QuadElem> coefficients(order3);
  for (std::size_t i = 0; i < order3; ++i) coefficients[i] = aug[i][order3];
  // Defesa: coeficiente de r2 deve ser o conjugado de r1 (v -> -v) e o de s, racional.
  if (!(coefficients[1].u == coefficients[0].u &&
        coefficients[1].v == canon_rat_neg(coefficients[0].v)))
    return std::nullopt;
  if (!coefficients[2].v.is_zero()) return std::nullopt;
  const Rational minus_d = canon_rat_neg(d);
  const auto sqrt_rat_expr = [](const Rational& q) -> Expression {
    if (const auto sq = solver_detail::exact_sqrt(q)) return canon_rat_expr(*sq);
    return sqrt(canon_rat_expr(q));
  };
  const Expression rho_expr = sqrt_rat_expr(rho_sq);
  const Rational a_rat = canon_rat_mul(Rational(2LL), coefficients[0].u);       // A = 2u
  const Rational b_coeff = canon_rat_mul(Rational(-2LL), coefficients[0].v);   // B = b_coeff·√(−D)
  Expression theta;   // θ = acos(α/ρ): racional quando ρ é racional, senão α·ρ^{-1}
  if (const auto rho_rat = solver_detail::exact_sqrt(rho_sq)) {
    const auto arg = canon_rat_div(*alpha, *rho_rat);
    if (!arg) return std::nullopt;
    theta = simplify(make_fn(FnKind::ArcCos, {canon_rat_expr(*arg)}));
  } else if (alpha->is_zero()) {
    theta = make_fn(FnKind::ArcCos, {number(0)});
  } else {
    const Expression arg = simplify(make_mul({canon_rat_expr(*alpha), make_pow(rho_expr, number(-1))}));
    if (arg.is_null()) return std::nullopt;
    theta = simplify(make_fn(FnKind::ArcCos, {arg}));
  }
  if (theta.is_null()) return std::nullopt;
  const Expression n_symbol = symbol("n");
  const Expression angle = make_mul({n_symbol, theta});
  const auto rho_rat_value = solver_detail::exact_sqrt(rho_sq);
  const bool rho_is_one = rho_rat_value && rho_rat_value->is_one();
  std::vector<Expression> summands;
  if (!a_rat.is_zero()) {
    std::vector<Expression> factors{canon_rat_expr(a_rat)};
    if (!rho_is_one) factors.push_back(make_pow(rho_expr, n_symbol));
    factors.push_back(make_fn(FnKind::Cos, {angle}));
    summands.push_back(make_mul(factors));
  }
  if (!b_coeff.is_zero()) {
    Expression b_expr = b_coeff.is_one() ? sqrt_rat_expr(minus_d)
                                         : make_mul({canon_rat_expr(b_coeff), sqrt_rat_expr(minus_d)});
    const Expression simplified_b = simplify(b_expr);
    if (!simplified_b.is_null()) b_expr = simplified_b;
    std::vector<Expression> factors{b_expr};
    if (!rho_is_one) factors.push_back(make_pow(rho_expr, n_symbol));
    factors.push_back(make_fn(FnKind::Sin, {angle}));
    summands.push_back(make_mul(factors));
  }
  if (!coefficients[2].u.is_zero()) {
    std::vector<Expression> factors{canon_rat_expr(coefficients[2].u)};
    if (!s.is_one()) factors.push_back(make_pow(canon_rat_expr(s), n_symbol));
    summands.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
  }
  const std::vector<Expression> particular_summands =
      polynomial_particular_summands(particular, n_symbol);
  summands.insert(summands.end(), particular_summands.begin(), particular_summands.end());
  RecurrenceSolutionResult result;
  result.generated_terms = terms;
  result.period = period;
  Expression raw_closed = summands.empty() ? number(0)
                        : summands.size() == 1 ? summands[0] : make_add(summands);
  const Expression simplified_closed = simplify(raw_closed);
  result.closed_form = simplified_closed.is_null() ? raw_closed : simplified_closed;
  const auto field_value_at = [&](std::size_t n) -> std::optional<Rational> {
    const QuadElem total = quad_add(quad_add(quad_mul(coefficients[0], basis_value_at(0, n), d),
                                             quad_mul(coefficients[1], basis_value_at(1, n), d)),
                                    quad_mul(coefficients[2], basis_value_at(2, n), d));
    if (!total.v.is_zero()) return std::nullopt;   // valor não-racional: não fecha
    return canon_rat_add(total.u, polynomial_particular_at(particular, n));
  };
  const std::size_t budget = std::min(terms.size(), verify_len);
  std::size_t checked = 0;
  bool all_matched = budget > 0;
  for (std::size_t n = 0; n < budget; ++n) {
    const Expression at_n = simplify(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}}));
    auto got = at_n.try_rational();
    if (!got || !(*got == terms[n])) {
      const Expression expanded = simplify(expand(substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}})));
      got = expanded.try_rational();
    }
    if (!got || !(*got == terms[n])) got = field_value_at(n);
    if (!got || !(*got == terms[n])) { all_matched = false; break; }
    ++checked;
  }
  result.rule_verified = all_matched && checked == budget;
  result.terms_checked = checked;
  // REVIEW(contract)[likely]: verdict is Solved even when rule_verified is false; expected Solved only when verification closed, else a distinct unverified verdict.
  result.verdict = RecurrenceVerdict::Solved;
  result.origin = result.rule_verified ? ProofOrigin::VerificationBySubstitution
                                       : (period ? ProofOrigin::ExhaustiveEnumeration : ProofOrigin::Unverified);
  return result;
}

}  // namespace

RecurrenceSolutionResult solve_linear_recurrence(const RecurrenceSpec& spec) {
  const std::size_t order = spec.coefficients.size();
  if (order == 0) return refused(RecurrenceVerdict::OrderUnsupported, FailureKind::InvalidArgument);
  if (spec.initial_values.size() != order)
    return refused(RecurrenceVerdict::InitialCountMismatch, FailureKind::InvalidArgument);

  std::vector<Rational> initials;
  initials.reserve(order);
  for (const Expression& initial : spec.initial_values) {
    const std::optional<Rational> value = initial.try_rational();
    if (!value) return refused(RecurrenceVerdict::NonRationalInitialValue, FailureKind::InvalidArgument);
    initials.push_back(*value);
  }
  if (spec.forcing && spec.forcing->base.is_zero())
    return refused(RecurrenceVerdict::OrderUnsupported, FailureKind::InvalidArgument);   // 0ⁿ fora da família
  // Canal polinomial P(n)·sⁿ: nesta fatia coefficient == 0; ordens 1 a 3
  // (puro e geométrico-polinomial, via solve_polynomial_particular /
  // solve_geometric_polynomial_particular nos caminhos de residual
  // quadrático / par complexo de ordem 3 e no caminho genérico de raízes
  // racionais). base != 1 (racional não nula — base 0 já recusou acima) é o
  // geométrico-polinomial. Coefficient junto com polinômio e qualquer canal
  // polinomial de ordem >= 4 recusam nomeado — nunca caem no caminho
  // genérico homogêneo.
  // s não-racional é inexpressível: ForcingTerm::base é Rational por tipo,
  // então nenhuma base irracional chega a este ponto para ser aproximada.
  if (polynomial_forcing_active(spec) &&
      (!spec.forcing->coefficient.is_zero() || order > 3))
    return refused(RecurrenceVerdict::ForcingUnsupported, FailureKind::NotSupported);

  // --- polinômio CARACTERÍSTICO χ(r) = r^k − c₁r^{k−1} − … − c_k (denso ascendente) -----
  densepoly::Dense characteristic;
  characteristic.reserve(order + 1);
  for (std::size_t m = 0; m < order; ++m)
    characteristic.push_back(canon_rat_neg(spec.coefficients[order - 1 - m]));
  characteristic.push_back(Rational(1LL));

  const densepoly::RootScanResult scan = densepoly::scan_rational_roots(characteristic);
  const bool split_complete =
      scan.complete && scan.residual.has_value() && scan.residual->size() <= 1;

  // --- geração exata + detecção de período (roda SEMPRE: pin ω precisa mesmo sem forma) --
  const std::size_t verify_len = order + kVerifyTerms;
  const auto [terms, period] = generate_terms(spec, initials, verify_len, true);

  RecurrenceSolutionResult result;
  result.generated_terms = terms;
  result.period = period;

  // Legado c·sⁿ ativo (canal polinomial não conta aqui: os dois caminhos de
  // ordem 2 o tratam explicitamente; ordem 3 com canal polinomial é tratada
  // pelos caminhos abaixo).
  const bool legacy_forcing_active =
      spec.forcing.has_value() && !forcing_has_polynomial_channel(spec) &&
      !spec.forcing->coefficient.is_zero();
  if (!split_complete && order == 2 && !legacy_forcing_active &&
      scan.complete && scan.roots.empty() && scan.residual && scan.residual->size() == 3) {
    // [QUADR-IRRACIONAL] discriminante > 0 não-quadrado: A·r1^n + B·r2^n em Q(√D).
    if (const auto irrational = solve_quadratic_irrational(spec, initials, terms, verify_len, period))
      return *irrational;
  }
  if (!split_complete && order == 2 && !legacy_forcing_active &&
      scan.complete && scan.roots.empty() && scan.residual && scan.residual->size() == 3) {
    // [PAR-COMPLEXO] discriminante < 0: forma polar A·ρ^n·cos(nθ) + B·ρ^n·sin(nθ).
    if (const auto complex_pair = solve_complex_pair(spec, initials, terms, verify_len, period))
      return *complex_pair;
  }
  if (!split_complete && order == 3 &&
      (!forcing_has_polynomial_channel(spec) || pure_polynomial_forcing_active(spec) ||
       geometric_polynomial_forcing_active(spec)) &&
      (!spec.forcing || spec.forcing->coefficient.is_zero()) &&
      scan.complete && scan.residual && scan.residual->size() == 3) {
    // [PAR-COMPLEXO-ORDEM-3] (r−s)(r²+c1·r+c0), D<0: A·ρ^n·cos(nθ) + B·ρ^n·sin(nθ) + C·s^n
    // (+ particular n^m·sⁿ·Q(n) do canal polinomial, base 1 ou != 1).
    // Ordem >= 4 com par complexo não entra aqui: cai na recusa nomeada abaixo.
    if (const auto complex3 = solve_order3_complex_residual(spec, initials, terms, verify_len, period, scan))
      return *complex3;
  }
  if (!split_complete && order >= 3 &&
      (!forcing_has_polynomial_channel(spec) || pure_polynomial_forcing_active(spec) ||
       geometric_polynomial_forcing_active(spec)) &&
      (!spec.forcing || spec.forcing->coefficient.is_zero()) &&
      scan.complete && scan.residual && scan.residual->size() == 3) {
    // [QUADR-RESIDUAL] raízes racionais + uma quadrática irredutível em Q(√D) (D>0).
    // Ordem 3 com canal polinomial (+ particular n^m·sⁿ·Q(n), base 1 ou
    // != 1); ordem >= 4 com polinômio já recusou no portão acima.
    if (const auto residual = solve_quadratic_residual(spec, initials, terms, verify_len, period, scan))
      return *residual;
  }
  if (!split_complete) {
    // Par complexo/irracional ou factor residual além da varredura: NENHUMA forma fechada é
    // inventada (ausência nomeada). Periodicidade medida continua publicável.
    result.verdict = RecurrenceVerdict::CharacteristicRootsIncomplete;
    result.failure = FailureKind::None;
    result.origin = period ? ProofOrigin::ExhaustiveEnumeration : ProofOrigin::Unverified;
    return result;
  }

  const long long degree = static_cast<long long>(order);   // k para potências s^k

  // --- ESTÁGIO 1a: particular polinomial / geométrico-polinomial
  //     (ordens 1 a 3, base 1 ou != 1) por coeficientes indeterminados
  //     com ansatz n^m·sⁿ·Q(n) (m = multiplicidade da raiz s; base 1 =>
  //     solve_polynomial_particular, base != 1 =>
  //     solve_geometric_polynomial_particular) --
  std::vector<ParticularPolynomialTerm> polynomial_particular;
  if (polynomial_forcing_active(spec)) {
    const auto solved_polynomial = spec.forcing->base.is_one()
        ? solve_polynomial_particular(spec.coefficients, spec.forcing->polynomial_coefficients)
        : solve_geometric_polynomial_particular(spec.coefficients,
                                                spec.forcing->polynomial_coefficients,
                                                spec.forcing->base);
    if (!solved_polynomial)
      return refused(RecurrenceVerdict::LinearSystemUndetermined, FailureKind::NotSupported);
    polynomial_particular = std::move(*solved_polynomial);
  }
  // --- ESTÁGIO 1b: particulares B_i de P(n) = Σ B_i·n^i (ansatz u_n = sⁿP(n), Prop 6.17) --
  std::vector<Rational> particular_coefficients;                 // B_0..B_μ (vazio sem forcing)
  unsigned particular_power = 0;                                 // μ
  if (!polynomial_forcing_active(spec) && spec.forcing && !spec.forcing->coefficient.is_zero()) {
    const Rational s = spec.forcing->base;
    const Rational c = spec.forcing->coefficient;
    unsigned multiplicity_of_s = 0;
    for (const auto& [root, mult] : scan.roots)
      if (root == s) multiplicity_of_s = mult;
    particular_power = multiplicity_of_s;                        // μ=0 fora das raízes

    const std::size_t unknowns = static_cast<std::size_t>(particular_power) + 1;
    std::vector<std::vector<Expression>> rows;
    Vector right_hand_side;
    const Rational rhs_constant = canon_rat_mul(c, rational_pow(s, degree));   // c·s^k
    for (long long n0 = 0; n0 < static_cast<long long>(unknowns); ++n0) {
      Vector entries;
      for (std::size_t i = 0; i < unknowns; ++i) {
        // coeficiente de B_i: s^k·n₀^i − Σ_j c_j·s^{k−j}·(n₀−j)^i
        Rational coeff = canon_rat_mul(rational_pow(s, degree),
                                       rational_pow(Rational(n0), static_cast<long long>(i)));
        for (std::size_t j = 0; j < order; ++j) {
          const long long shift = static_cast<long long>(j) + 1;               // a_{n−shift}
          coeff = canon_rat_sub(coeff,
              canon_rat_mul(spec.coefficients[j],
                  canon_rat_mul(rational_pow(s, degree - shift),
                                rational_pow(Rational(n0 - shift), static_cast<long long>(i)))));
        }
        entries.push_back(canon_rat_expr(coeff));
      }
      rows.push_back(entries);
      right_hand_side.push_back(canon_rat_expr(rhs_constant));
    }
    const LinearSolution solved_particular =
        linear_solve(value_of(Matrix::from_rows(rows)), right_hand_side);
    if (!solved_particular.unique())
      return refused(RecurrenceVerdict::LinearSystemUndetermined,
                     solved_particular.failure == FailureKind::None
                         ? FailureKind::NotSupported : solved_particular.failure);
    for (const Expression& coefficient : solved_particular.particular) {
      const std::optional<Rational> value = simplify(coefficient).try_rational();
      if (!value)
        return refused(RecurrenceVerdict::LinearSystemUndetermined, FailureKind::NotSupported);
      particular_coefficients.push_back(*value);
    }
  }

  // Valor EXATO do particular em n: sⁿ·P(n) (desloca as condições iniciais — pitfall 6.18).
  const auto particular_at = [&](std::size_t n) {
    if (polynomial_forcing_active(spec))
      return polynomial_particular_at(polynomial_particular, n);
    Rational value(0LL);
    for (std::size_t i = 0; i < particular_coefficients.size(); ++i) {
      if (particular_coefficients[i].is_zero()) continue;
      value = canon_rat_add(value,
          canon_rat_mul(particular_coefficients[i],
                        canon_rat_mul(rational_pow(spec.forcing->base, static_cast<long long>(n)),
                                      rational_pow(Rational(static_cast<long long>(n)),
                                                   static_cast<long long>(i)))));
    }
    return value;
  };

  // --- ESTÁGIO 2: bases homogêneas n^i·r^n e constantes A_j pelas condições deslocadas ----
  struct HomogeneousTerm { Rational root; unsigned power; };
  std::vector<HomogeneousTerm> homogeneous;
  for (const auto& [root, multiplicity] : scan.roots)
    for (unsigned i = 0; i < multiplicity; ++i) homogeneous.push_back(HomogeneousTerm{root, i});

  std::vector<std::vector<Expression>> rows;
  rows.reserve(initials.size());
  for (std::size_t row = 0; row < initials.size(); ++row) {
    Vector entries;
    entries.reserve(homogeneous.size());
    for (const HomogeneousTerm& term : homogeneous) {
      // φ(row) = row^power · root^row — aritmética canônica exata (0^positive=0 incluído).
      Rational value = rational_pow(term.root, static_cast<long long>(row));
      if (term.power > 0)
        value = canon_rat_mul(value, rational_pow(Rational(static_cast<long long>(row)),
                                                  static_cast<long long>(term.power)));
      entries.push_back(canon_rat_expr(value));
    }
    rows.push_back(entries);
  }
  Vector right_hand_side;
  right_hand_side.reserve(initials.size());
  for (std::size_t n = 0; n < initials.size(); ++n)
    right_hand_side.push_back(canon_rat_expr(canon_rat_sub(initials[n], particular_at(n))));

  const LinearSolution solved = linear_solve(value_of(Matrix::from_rows(rows)), right_hand_side);
  if (!solved.unique())
    return refused(RecurrenceVerdict::LinearSystemUndetermined,
                   solved.failure == FailureKind::None ? FailureKind::NotSupported : solved.failure);

  std::vector<Rational> constants;
  constants.reserve(solved.particular.size());
  for (const Expression& coefficient : solved.particular) {
    const std::optional<Rational> value = simplify(coefficient).try_rational();
    if (!value)
      return refused(RecurrenceVerdict::LinearSystemUndetermined, FailureKind::NotSupported);
    constants.push_back(*value);
  }

  // --- publicação da forma fechada em símbolo livre "n" ----------------------------------
  const Expression n_symbol = symbol("n");
  std::vector<Expression> summands;
  const auto add_term = [&](const Rational& coeff, const Rational& root, unsigned power) {
    if (coeff.is_zero()) return;   // termo de coeficiente nulo não entra na publicação
    std::vector<Expression> factors;
    factors.push_back(canon_rat_expr(coeff));
    if (power > 0)
      factors.push_back(make_pow(n_symbol, number(static_cast<long long>(power))));
    // r=1 folda para parte polynomial pura (pow(1,n) simbólico seria átomo opaco indecente).
    if (!root.is_one()) factors.push_back(make_pow(canon_rat_expr(root), n_symbol));
    summands.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
  };
  for (std::size_t j = 0; j < homogeneous.size(); ++j)
    add_term(constants[j], homogeneous[j].root, homogeneous[j].power);
  if (polynomial_forcing_active(spec)) {
    for (const auto& term : polynomial_particular)
      add_term(term.coefficient, term.base, term.power);   // base 1: polinômio puro
  } else {
    for (std::size_t i = 0; i < particular_coefficients.size(); ++i)
      add_term(particular_coefficients[i], spec.forcing->base, static_cast<unsigned>(i));
  }

  if (summands.empty()) result.closed_form = number(0);
  else if (summands.size() == 1) result.closed_form = simplify(summands[0]);
  else result.closed_form = simplify(make_add(summands));

  // --- VERIFICAÇÃO POR SUBSTITUIÇÃO: termos gerados vs forma publicada -------------------
  const std::size_t verification_budget = std::min(terms.size(), verify_len);
  std::size_t checked = 0;
  bool all_matched = verification_budget > 0;
  for (std::size_t n = 0; n < verification_budget; ++n) {
    const Expression at_n = simplify(
        substitute(result.closed_form, {{n_symbol, number(static_cast<long long>(n))}}));
    const std::optional<Rational> evaluated = at_n.try_rational();
    if (!evaluated || !(*evaluated == terms[n])) { all_matched = false; break; }
    ++checked;
  }
  result.rule_verified = all_matched && checked == verification_budget;
  result.terms_checked = checked;
  // REVIEW(contract)[likely]: verdict is Solved even when rule_verified is false; expected Solved only when verification closed, else a distinct unverified verdict.
  result.verdict = RecurrenceVerdict::Solved;
  result.origin = result.rule_verified ? ProofOrigin::VerificationBySubstitution
                                       : (period ? ProofOrigin::ExhaustiveEnumeration
                                                 : ProofOrigin::Unverified);
  return result;
}

DiophantineSolution solve_diophantine_linear(const Integer& a, const Integer& b, const Integer& c) {
  // [C-F17] a·x + b·y = c em ℤ por Euclides estendido em Integer (sem teto de
  // magnitude): u·a + v·b = d = gcd(a,b) >= 0. Solução geral: x = x0 + (b/d)·t,
  // y = y0 − (a/d)·t, t ∈ ℤ. d ∤ c => sem solução; a=b=0,c=0 => degenerada.
  DiophantineSolution result;
  result.gcd_value = gcd(a, b);
  const Integer d = result.gcd_value;
  if (a.is_zero() && b.is_zero()) {
    result.verdict = c.is_zero() ? DiophantineVerdict::Degenerate : DiophantineVerdict::NoSolution;
    result.failure = FailureKind::None;
    result.origin = ProofOrigin::Unverified;
    return result;
  }
  // Euclides estendido iterativo: s·r0 + t·r1 = r com r0=a, r1=b inicialmente.
  Integer r0 = a, r1 = b;
  Integer s0{1}, t0{0};
  Integer s1{0}, t1{1};
  while (!r1.is_zero()) {
    const auto dm = r0.divmod(r1);
    const Integer q = dm.quotient;
    const Integer r_next = dm.remainder;
    const Integer s_next = s0 - q * s1;
    const Integer t_next = t0 - q * t1;
    r0 = r1; r1 = r_next;
    s0 = s1; t0 = t1;
    s1 = s_next; t1 = t_next;
  }
  // Agora s0·a + t0·b = r0 (o resto final, que pode ser -d: divmod truncado
  // preserva o sinal do dividendo). Normaliza o sinal para r0 = +d antes de escalar.
  if (r0.is_negative()) { s0 = -s0; t0 = -t0; r0 = -r0; }
  if (r0 != d) {  // invariante do Euclides estendido: defesa, nunca palpite
    result.verdict = DiophantineVerdict::NoSolution;
    result.failure = FailureKind::NotSupported;
    result.origin = ProofOrigin::Unverified;
    return result;
  }
  // Divisibilidade: c/d exato?
  if (d.is_zero() || c % d != Integer{}) {
    result.verdict = DiophantineVerdict::NoSolution;
    result.failure = FailureKind::None;
    result.origin = ProofOrigin::Unverified;
    return result;
  }
  const Integer scale = c / d;
  result.particular_x = s0 * scale;
  result.particular_y = t0 * scale;
  result.step_x = b / d;
  result.step_y = -a / d;
  // Auto-conferência exata: particular deve satisfazer a equação.
  if (!(a * result.particular_x + b * result.particular_y == c)) {
    result.verdict = DiophantineVerdict::NoSolution;
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression t_symbol = symbol("t");
  const auto affine = [](const Integer& constant, const Integer& step) {
    if (step.is_zero()) return canon_rat_expr(Rational(constant));
    if (constant.is_zero()) return make_mul({canon_rat_expr(Rational(step)), symbol("t")});
    return make_add({canon_rat_expr(Rational(constant)),
                     make_mul({canon_rat_expr(Rational(step)), symbol("t")})});
  };
  result.x_expression = affine(result.particular_x, result.step_x);
  result.y_expression = affine(result.particular_y, result.step_y);
  result.verdict = DiophantineVerdict::Solved;
  result.failure = FailureKind::None;
  result.origin = ProofOrigin::ExactComputation;
  return result;
}

}  // namespace symmath