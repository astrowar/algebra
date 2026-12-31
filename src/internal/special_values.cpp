// special_values.cpp — ver special_values.hpp.
#include "internal/special_values.hpp"

#include "internal/ast_args.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"

#include <climits>

#include "symmath/core/constants.hpp"

namespace symmath {
// is_number/flatten_*: versões únicas em ast_args.hpp/poly_canon.hpp.

/**
 * @details Testa se uma expressão é canonicamente igual a um inteiro dado.
 * @return Verdadeiro quando a forma polinomial de `expr` é o constante `value`.
 */
bool canonically_is(const Expression& expr, long long value) {
  CanonBudget budget{256};
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  if (!poly) return false;
  if (poly->empty()) return value == 0;  /* polinômio zero: nenhum termo */
  if (poly->size() != 1) return false;
  const auto& only = *poly->begin();
  return only.first.empty() && only.second == Rational{value};
}

/**
 * @details Calcula o número de Bernoulli B_n exato por Akiyama–Tanigawa.
 * @param n Índice do número (n >= 0).
 * @return B_n exato; B_0=1, B_1=-1/2 e B_{2m+1}=0 para m>=1.
 */
Rational bernoulli_number(long long n) {
  std::vector<Rational> a(static_cast<std::size_t>(n) + 1);
  for (long long m = 0; m <= n; ++m) {
    a[static_cast<std::size_t>(m)] = Rational(1, m + 1);
    for (long long j = m; j >= 1; --j)
      a[static_cast<std::size_t>(j - 1)] = canon_rat_mul(
          Rational(j), canon_rat_sub(a[static_cast<std::size_t>(j - 1)], a[static_cast<std::size_t>(j)]));
  }
  // REVIEW(defect)[confirmed]: bernoulli_number(1) -> +1/2; expected -1/2 (Akiyama-Tanigawa devolve B1=+1/2 neste passo; doc do header promete -1/2; so B_{>=2} e usado por zeta_integer_value).
  return a[0];
}

/**
 * @details Avalia zeta(s) em inteiro s diferente de 1.
 * @param s Argumento inteiro.
 * @return Valor exato de zeta(s) para |s| <= 50, ou std::nullopt no polo s==1 e fora do teto.
 */
std::optional<Expression> zeta_integer_value(const Rational& s) {
  if (!s.is_integer() || !s.numerator().fits_long_long()) return std::nullopt;
  const long long value = s.numerator().to_long_long();
  if (value == 1) return std::nullopt;
  if (value < 0 && value % 2 == 0) return number(0);  // zero trivial, sem Bernoulli
  if (value < -50 || value > 50) return std::nullopt;
  if (value == 0) return canon_rat_expr(Rational(-1, 2));
  if (value < 0) {
    const long long n = -value;
    const Rational numerator = canon_rat_neg(bernoulli_number(n + 1));
    const auto quotient = canon_rat_div(numerator, Rational(n + 1));
    return quotient ? std::optional<Expression>(canon_rat_expr(*quotient)) : std::nullopt;
  }
  if (value % 2 != 0) return std::nullopt;
  const long long m = value / 2;
  Rational factorial(1);
  for (long long k = 2; k <= value; ++k) factorial = canon_rat_mul(factorial, Rational(k));
  Rational two_pow(1);
  for (long long k = 0; k < value; ++k) two_pow = canon_rat_mul(two_pow, Rational(2));  // 2^{2m}
  const auto coeff = canon_rat_div(canon_rat_mul(bernoulli_number(value), two_pow),
                                    canon_rat_mul(Rational(2), factorial));
  if (!coeff) return std::nullopt;
  const Rational signed_coeff = (m % 2 == 1) ? *coeff : canon_rat_neg(*coeff);  // (-1)^{m+1}
  return make_mul({canon_rat_expr(signed_coeff), pow(pi(), number(value))});
}

/**
 * @details Calcula n! exato em Rational.
 * @param n Valor não negativo.
 * @return Fatorial de n.
 */
Rational factorial_rat(long long n) {
  Rational result(1);
  for (long long k = 2; k <= n; ++k) result = canon_rat_mul(result, Rational(k));
  return result;
}

/**
 * @details Avalia a função gama em um racional, para inteiros e meios inteiros dentro de um teto.
 * @return Valor exato de Gamma(arg), ou std::nullopt em polos e demais racionais.
 */
std::optional<Expression> gamma_rational_value(const Rational& arg) {
  if (!arg.numerator().fits_long_long() || !arg.denominator().fits_long_long()) return std::nullopt;
  const long long num = arg.numerator().to_long_long();
  const long long den = arg.denominator().to_long_long();
  if (den == 1) {
    if (num < 1 || num > 20) return std::nullopt;  // polo em num <= 0
    return canon_rat_expr(factorial_rat(num - 1));
  }
  if (den == 2 && num >= 1 && num % 2 == 1 && num <= 41) {  // k+1/2, k = (num-1)/2 <= 20
    const long long k = (num - 1) / 2;
    Rational four_pow(1);
    for (long long i = 0; i < k; ++i) four_pow = canon_rat_mul(four_pow, Rational(4));
    const auto coeff = canon_rat_div(factorial_rat(2 * k),
                                     canon_rat_mul(four_pow, factorial_rat(k)));
    if (!coeff) return std::nullopt;
    return make_mul({canon_rat_expr(*coeff), pow(pi(), rational(1, 2))});
  }
  // [C-F20 gammasimp] General rational argument (denominator >= 3, positive or
  // negative non-integer): shift by integers with gamma(z+1) = z*gamma(z) until
  // the argument lies in (0, 1], accumulating the exact rational factor. The
  // base 1 gives 1, the base 1/2 gives sqrt(pi), and any other base in (0, 1)
  // stays as gamma(base) — so gamma(7/3) = (4/3)*(1/3)*gamma(1/3) = (4/9)*gamma(1/3)
  // and gamma(-1/3) = -3*gamma(2/3). Poles (integer <= 0) never occur here:
  // denominator >= 3 keeps the fractional part nonzero under integer shifts.
  // Budget: at most 20 shifts (same order as the integer/half-integer caps
  // above, which are preserved verbatim and run first).
  {
    Rational base = arg;
    Rational coeff(1);
    int shifts = 0;
    while (base > Rational{1}) {
      coeff = canon_rat_mul(coeff, canon_rat_sub(base, Rational{1}));
      base = canon_rat_sub(base, Rational{1});
      if (++shifts > 20) return std::nullopt;
    }
    while (base <= Rational{0}) {
      const auto step = canon_rat_div(coeff, base);
      if (!step) return std::nullopt;
      coeff = *step;
      base = canon_rat_add(base, Rational{1});
      if (++shifts > 20) return std::nullopt;
    }
    if (shifts == 0) return std::nullopt;  // base already in (0, 1] and not 1/2: stay faithful
    Expression base_value;
    if (base == Rational{1}) base_value = number(1);
    else if (base == Rational(1, 2)) base_value = pow(pi(), rational(1, 2));
    else base_value = make_fn(FnKind::Gamma, {canon_rat_expr(base)});
    if (coeff == Rational{1}) return base_value;
    return make_mul({canon_rat_expr(coeff), base_value});
  }
}

/**
 * @details Avalia a função beta em racionais inteiros positivos ou meios inteiros dentro de um teto.
 * @return Valor exato de Beta(a, b), ou std::nullopt fora das formas cobertas.
 */
std::optional<Expression> beta_rational_value(const Rational& a, const Rational& b) {
  if (!a.numerator().fits_long_long() || !a.denominator().fits_long_long() ||
      !b.numerator().fits_long_long() || !b.denominator().fits_long_long())
    return std::nullopt;
  const auto is_pos_int = [](const Rational& r, long long& out) {
    if (!r.is_integer() || r.numerator().to_long_long() < 1 || r.numerator().to_long_long() > 20)
      return false;
    out = r.numerator().to_long_long();
    return true;
  };
  const auto is_half = [](const Rational& r) {
    return r.denominator().to_long_long() == 2 && r.numerator().to_long_long() % 2 == 1 &&
           r.numerator().to_long_long() >= 1 && r.numerator().to_long_long() <= 41;
  };
  if (a == Rational(1, 2) && b == Rational(1, 2)) return pi();  // Beta(1/2, 1/2) = π
  long long ma = 0, mb = 0;
  if (is_pos_int(a, ma) && is_pos_int(b, mb)) {
    const auto value = canon_rat_div(canon_rat_mul(factorial_rat(ma - 1), factorial_rat(mb - 1)),
                                     factorial_rat(ma + mb - 1));
    return value ? std::optional<Expression>(canon_rat_expr(*value)) : std::nullopt;
  }
  long long n = 0;
  long long k = -1;  // meia-inteiro k+1/2 no outro argumento
  if (is_half(a) && is_pos_int(b, n)) k = (a.numerator().to_long_long() - 1) / 2;
  else if (is_half(b) && is_pos_int(a, n)) k = (b.numerator().to_long_long() - 1) / 2;
  if (k < 0) return std::nullopt;
  // Beta(k+1/2, n) = (2k)!·4^n·(n+k)!·(n-1)! / (4^k·k!·(2n+2k)!) — RACIONAL:
  // os √π de Γ(k+1/2) e Γ(n+k+1/2) se cancelam (medido: Beta(1/2,2)=4/3).
  // Razão das potências de 4: 4^(n+k)/4^k = 4^n (não 4^(n-k) — medido).
  Rational four_pow(1);
  for (long long i = 0; i < n; ++i) four_pow = canon_rat_mul(four_pow, Rational(4));
  const auto coeff = canon_rat_div(
      canon_rat_mul(canon_rat_mul(factorial_rat(2 * k), factorial_rat(n + k)), factorial_rat(n - 1)),
      canon_rat_mul(factorial_rat(2 * n + 2 * k), factorial_rat(k)));
  if (!coeff) return std::nullopt;
  return canon_rat_expr(canon_rat_mul(*coeff, four_pow));
}

/**
 * @details Avalia a função digama em um racional positivo, para inteiros e meios inteiros dentro de um teto.
 * @return Valor exato de ψ(arg), ou std::nullopt em polos e demais racionais.
 */
std::optional<Expression> digamma_rational_value(const Rational& arg) {
  if (!arg.numerator().fits_long_long() || !arg.denominator().fits_long_long() ||
      arg.numerator().to_long_long() < 1)
    return std::nullopt;
  const long long num = arg.numerator().to_long_long();
  const long long den = arg.denominator().to_long_long();
  std::vector<Expression> terms;
  if (den == 1) {
    if (num > 20) return std::nullopt;
    Rational harmonic(0);
    for (long long k = 1; k < num; ++k) harmonic = canon_rat_add(harmonic, Rational(1, k));
    if (!harmonic.is_zero()) terms.push_back(canon_rat_expr(harmonic));
  } else if (den == 2 && num % 2 == 1 && (num - 1) / 2 <= 20) {
    const long long k = (num - 1) / 2;
    Rational odd_sum(0);
    for (long long j = 1; j <= k; ++j) odd_sum = canon_rat_add(odd_sum, Rational(2, 2 * j - 1));
    if (!odd_sum.is_zero()) terms.push_back(canon_rat_expr(odd_sum));
    terms.push_back(make_mul({number(-2), log(number(2))}));
  } else {
    return std::nullopt;
  }
  terms.push_back(make_mul({number(-1), constant("gamma")}));
  return make_add(terms);
}

/**
 * @details Avalia poligama psi_m(z) (m>=1) em z positivo inteiro ou meia-inteiro.
 * @return Valor exato em zeta(m+1) (dobrado em pi quando m+1 par), ou std::nullopt fora do teto.
 * @note Inteiro n: psi_m(n) = (-1)^{m+1} m! [zeta(m+1) - sum_{k<n} k^{-(m+1)}].
 *   Meia-inteiro k+1/2: psi_m(1/2) = (-1)^{m+1} m! (2^{m+1}-1) zeta(m+1), mais a
 *   recorrência psi_m(z+1) = psi_m(z) + (-1)^m m! z^{-(m+1)} em cada passo.
 *   Polos (z <= 0) e tetos (inteiro <= 20, meia-inteiro k <= 20, m <= 10) recusam.
 */
std::optional<Expression> polygamma_rational_value(const Rational& z, long long m) {
  if (m < 1 || m > 10 || !z.numerator().fits_long_long() || !z.denominator().fits_long_long())
    return std::nullopt;
  const long long num = z.numerator().to_long_long();
  const long long den = z.denominator().to_long_long();
  if (num < 1) return std::nullopt;  // polo de Gamma
  Rational fact_m(1);
  for (long long i = 2; i <= m; ++i) fact_m = canon_rat_mul(fact_m, Rational(i));
  Rational two_pow(1);
  for (long long i = 0; i <= m; ++i) two_pow = canon_rat_mul(two_pow, Rational(2));  // 2^{m+1}
  const Rational sign_m1 = (m % 2 == 1) ? Rational(1) : Rational(-1);  // (-1)^{m+1}
  const Expression zeta_m1 = zeta_integer_value(Rational(m + 1))
                                 ? *zeta_integer_value(Rational(m + 1))
                                 : make_fn(FnKind::Zeta, {number(m + 1)});
  if (den == 1) {
    if (num > 20) return std::nullopt;
    Rational sum(0);
    for (long long k = 1; k < num; ++k) {
      Rational pk(1);
      for (long long i = 0; i <= m; ++i) pk = canon_rat_mul(pk, Rational(k));
      const auto term = canon_rat_div(Rational(1), pk);
      if (!term) return std::nullopt;
      sum = canon_rat_add(sum, *term);
    }
    const Expression bracket = sum.is_zero()
                                   ? zeta_m1
                                   : make_add({zeta_m1, canon_rat_expr(canon_rat_neg(sum))});
    return make_mul({canon_rat_expr(canon_rat_mul(sign_m1, fact_m)), bracket});
  }
  if (den == 2 && num % 2 == 1) {
    const long long k = (num - 1) / 2;
    if (k > 20) return std::nullopt;
    const Rational base_coeff = canon_rat_mul(canon_rat_mul(sign_m1, fact_m),
                                              canon_rat_sub(two_pow, Rational(1)));
    const Expression base = make_mul({canon_rat_expr(base_coeff), zeta_m1});
    Rational correction(0);
    const Rational sign_m = (m % 2 == 1) ? Rational(-1) : Rational(1);  // (-1)^m
    for (long long j = 0; j < k; ++j) {
      Rational odd_pow(1);
      for (long long i = 0; i <= m; ++i) odd_pow = canon_rat_mul(odd_pow, Rational(2 * j + 1));
      const auto term = canon_rat_div(canon_rat_mul(canon_rat_mul(sign_m, fact_m), two_pow), odd_pow);
      if (!term) return std::nullopt;
      correction = canon_rat_add(correction, *term);
    }
    if (correction.is_zero()) return base;
    return make_add({base, canon_rat_expr(correction)});
  }
  return std::nullopt;
}

/**
 * @details Avalia valores especiais exatos e incondicionais de um nó de função com argumento numérico.
 * @return Valor especial dobrado, ou std::nullopt quando o nó não está tabelado.
 */
std::optional<Expression> polygamma_value(const Expression& node);  // definido abaixo

/** @details Soma de Expressoes: 0 termos -> 0, 1 termo -> o termo, demais -> make_add. */
Expression zeta_deriv_sum(const std::vector<Expression>& terms) {
  if (terms.empty()) return number(0);
  if (terms.size() == 1) return terms[0];
  return make_add(terms);
}

/**
 * @details Derivada i-ésima de A(s) = (2π)^s/π · sin(πs/2) em s = -2n.
 * @return Expressao exata; A(-2n) = 0 (seno se anula), termos com q par somem.
 */
Expression zeta_deriv_a_deriv(long long i, long long n) {
  const Expression log_2pi = log(make_mul({number(2), pi()}));
  std::vector<Expression> terms;
  for (long long p = 0; p <= i; ++p) {
    const long long q = i - p;
    if (q % 2 == 0) continue;  // sin(qπ/2) = 0 para q par
    Rational coeff(1);
    // C(i,p) * (-1)^n * sin(qπ/2) / 2^{2n+q}
    for (long long sgn = 0; sgn < ((n % 2 != 0) ? 1 : 0); ++sgn) coeff = canon_rat_mul(coeff, Rational(-1));
    if (q % 4 == 3) coeff = canon_rat_mul(coeff, Rational(-1));  // sin(3π/2) = -1
    for (long long e = 0; e < 2 * n + q; ++e) coeff = canon_rat_mul(coeff, Rational(1, 2));
    // C(i,p)
    Rational binom(1);
    for (long long t = 1; t <= p; ++t)
      binom = canon_rat_mul(binom, Rational(i - p + t));
    for (long long t = 1; t <= p; ++t) {
      const auto divided = canon_rat_div(binom, Rational(t));
      if (!divided) return number(0);
      binom = *divided;
    }
    coeff = canon_rat_mul(coeff, binom);
    std::vector<Expression> factors{canon_rat_expr(coeff)};
    if (q - 2 * n - 1 != 0) factors.push_back(make_pow(pi(), number(q - 2 * n - 1)));
    if (p == 1) factors.push_back(log_2pi);
    else if (p > 1) factors.push_back(make_pow(log_2pi, number(p)));
    terms.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
  }
  return zeta_deriv_sum(terms);
}

/**
 * @details Derivada j-ésima de Gamma(1-s) em s = -2n (t = 2n+1) via Bell de poligamas.
 * @return Expressao exata: (-1)^j · (2n)! · Bell_j(psi(t), psi_1(t), ...).
 */
Expression zeta_deriv_gamma_deriv(long long j, long long n) {
  const long long t = 2 * n + 1;
  if (j == 0) return canon_rat_expr(factorial_rat(2 * n));  // Gamma(2n+1) = (2n)!
  std::vector<Expression> bell;
  bell.push_back(number(1));
  for (long long nn = 1; nn <= j; ++nn) {
    std::vector<Expression> terms;
    for (long long ii = 1; ii <= nn; ++ii) {
      Rational binom(1);
      for (long long tt = 1; tt <= ii - 1; ++tt) binom = canon_rat_mul(binom, Rational(nn - ii + tt));
      for (long long tt = 1; tt <= ii - 1; ++tt) {
        const auto divided = canon_rat_div(binom, Rational(tt));
        if (!divided) return number(0);
        binom = *divided;
      }
      const Expression a_node = make_fn(FnKind::PolyGamma, {number(ii - 1), number(t)});
      // Ordem 0 fica como átomo polygamma: dobrá-la introduziria a constante
      // γ (que numv_eval não digitiza), quebrando a avaliabilidade numérica
      // da forma fechada. Ordens >= 1 dobram em zeta (sem γ).
      const auto folded = (ii - 1 >= 1) ? polygamma_value(a_node) : std::nullopt;
      const Expression a_expr = folded ? *folded : a_node;
      std::vector<Expression> factors;
      if (!binom.is_one()) factors.push_back(canon_rat_expr(binom));
      factors.push_back(a_expr);
      if (nn - ii != 0) factors.push_back(bell[static_cast<std::size_t>(nn - ii)]);
      terms.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
    }
    bell.push_back(zeta_deriv_sum(terms));
  }
  Rational coeff = factorial_rat(2 * n);
  if (j % 2 == 1) coeff = canon_rat_neg(coeff);
  return make_mul({canon_rat_expr(coeff), bell[static_cast<std::size_t>(j)]});
}

/**
 * @details ζ^{(k)}(-2n) pela equação funcional (orientada: só s<0 -> 1-s>1).
 * @return Expressao em zeta_deriv/poligamas de 2n+1, ou nullopt fora de k=3..6, 2n<=50.
 */
std::optional<Expression> zeta_deriv_trivial_zero_value(long long k, long long n) {
  if (k < 3 || k > 6 || n < 1 || 2 * n > 50) return std::nullopt;
  const long long t = 2 * n + 1;
  std::vector<Expression> terms;
  for (long long i = 1; i <= k; ++i) {  // i=0: A(-2n)=0, termo some
    const Expression a_deriv = zeta_deriv_a_deriv(i, n);
    for (long long j = 0; j + i <= k; ++j) {
      const long long l = k - i - j;
      Rational binom(1);
      for (long long tt = 1; tt <= i; ++tt) binom = canon_rat_mul(binom, Rational(k - i + tt));
      for (long long tt = 1; tt <= i; ++tt) {
        const auto divided = canon_rat_div(binom, Rational(tt));
        if (!divided) return std::nullopt;
        binom = *divided;
      }
      Rational binom2(1);
      for (long long tt = 1; tt <= j; ++tt) binom2 = canon_rat_mul(binom2, Rational(k - i - j + tt));
      for (long long tt = 1; tt <= j; ++tt) {
        const auto divided = canon_rat_div(binom2, Rational(tt));
        if (!divided) return std::nullopt;
        binom2 = *divided;
      }
      Expression z_deriv;
      if (l == 0) z_deriv = make_fn(FnKind::Zeta, {number(t)});
      else {
        z_deriv = make_fn(FnKind::ZetaDeriv, {number(l), number(t)});
        if (l % 2 == 1) z_deriv = make_mul({number(-1), z_deriv});  // (-1)^l
      }
      std::vector<Expression> factors;
      const Rational total_binom = canon_rat_mul(binom, binom2);
      if (!total_binom.is_one()) factors.push_back(canon_rat_expr(total_binom));
      factors.push_back(a_deriv);
      factors.push_back(zeta_deriv_gamma_deriv(j, n));
      factors.push_back(z_deriv);
      terms.push_back(factors.size() == 1 ? factors[0] : make_mul(factors));
    }
  }
  if (terms.empty()) return std::nullopt;
  return zeta_deriv_sum(terms);
}

/**
 * @details Avalia zeta_deriv em inteiros: k=1 em (0, -2n); k=3..6 nos zeros triviais -2n.
 */
std::optional<Expression> zeta_deriv_value(const Expression& node) {
  if (node.fn_kind() != FnKind::ZetaDeriv) return std::nullopt;
  if (ast_arg_count(node) != 2) return std::nullopt;

    // ζ'(0) = -½·ln(2π); ζ'(-2n) = (-1)^n (2n)!/(2·(2π)^{2n}) · ζ(2n+1)
    // (derivada da equação funcional; só o termo do seno sobrevive).
    const auto order = ast_arg_at(node, 0).try_rational();
    const auto s_lit = ast_arg_at(node, 1).try_rational();
    if (order && s_lit && order->is_integer() && order->numerator().fits_long_long() &&
        order->numerator().to_long_long() == 1 && s_lit->is_integer() &&
        s_lit->numerator().fits_long_long()) {
      const long long sv = s_lit->numerator().to_long_long();
      if (sv == 0) return make_mul({canon_rat_expr(Rational(-1, 2)), log(make_mul({number(2), pi()}))});
      if (sv < 0 && sv % 2 == 0 && sv >= -50) {
        const long long n = -sv / 2;  // s = -2n, n>=1
        Rational factorial(1);
        for (long long k = 2; k <= 2 * n; ++k) factorial = canon_rat_mul(factorial, Rational(k));
        Rational two_pow(1);
        for (long long k = 0; k < 2 * n; ++k) two_pow = canon_rat_mul(two_pow, Rational(2));
        const auto coeff = canon_rat_div(factorial, canon_rat_mul(two_pow, Rational(2)));
        if (coeff) {
          const Rational signed_coeff = (n % 2 == 1) ? canon_rat_neg(*coeff) : *coeff;  // (-1)^n
          return make_mul({canon_rat_expr(signed_coeff), pow(pi(), number(-2 * n)),
                           make_fn(FnKind::Zeta, {number(2 * n + 1)})});
        }
      }
    }
    // [C-F15] k=3..6 nos zeros triviais s=-2n pela equação funcional, orientada
    // só para 1-s=2n+1>1 (zeta_deriv/poligama de argumento positivo). Argumento
    // positivo/s>=0 NUNCA é reescrito via equação funcional (sem ida e volta).
    if (order && s_lit && order->is_integer() && order->numerator().fits_long_long() &&
        s_lit->is_integer() && s_lit->numerator().fits_long_long()) {
      const long long kv = order->numerator().to_long_long();
      const long long sv = s_lit->numerator().to_long_long();
      if (kv >= 3 && kv <= 6 && sv < 0 && sv % 2 == 0 && sv >= -50)
        if (const auto folded = zeta_deriv_trivial_zero_value(kv, -sv / 2)) return folded;
    }
    return std::nullopt;
}
/**
 * @details Avalia PolyGamma(0, z) (digamma) em z racional.
 */
std::optional<Expression> polygamma_value(const Expression& node) {
  if (node.fn_kind() != FnKind::PolyGamma) return std::nullopt;
  if (ast_arg_count(node) != 2) return std::nullopt;

    const auto order = ast_arg_at(node, 0).try_rational();
    const auto z_lit = ast_arg_at(node, 1).try_rational();
    if (order && z_lit && order->is_integer() && order->numerator().fits_long_long()) {
      const long long m = order->numerator().to_long_long();
      if (m == 0)
        if (const auto folded = digamma_rational_value(*z_lit)) return folded;
      if (m >= 1)
        if (const auto folded = polygamma_rational_value(*z_lit, m)) return folded;
    }
    return std::nullopt;
}
/**
 * @details Avalia C(n,k) exato para inteiros 0<=k<=n<=2000.
 */
std::optional<Expression> binomial_value(const Expression& node) {
  if (node.fn_kind() != FnKind::Binomial) return std::nullopt;
  if (ast_arg_count(node) != 2) return std::nullopt;

    // C(n,k) exato para inteiros 0<=k<=n (orçamento n<=2000, espelho do teto do
    // fn_double_2arg): produto multiplicativo com redução por gcd a cada passo,
    // intermediário sempre inteiro. Fora: k<0, k>n ou n>n-teto => átomo preservado.
    const auto n_lit = ast_arg_at(node, 0).try_rational();
    const auto k_lit = ast_arg_at(node, 1).try_rational();
    if (n_lit && k_lit && n_lit->is_integer() && k_lit->is_integer() &&
        n_lit->numerator().fits_long_long() && k_lit->numerator().fits_long_long()) {
      const long long n = n_lit->numerator().to_long_long();
      const long long k0 = k_lit->numerator().to_long_long();
      if (n >= 0 && k0 >= 0 && k0 <= n && n <= 2000) {
        const long long k = std::min(k0, n - k0);
        Rational acc(1);
        for (long long i = 1; i <= k; ++i) {
          const auto step = canon_rat_div(canon_rat_mul(acc, Rational(n - k + i)), Rational(i));
          if (!step) return std::nullopt;
          acc = *step;  // divisão exata a cada passo: C(n-k+i, i) inteiro
        }
        return canon_rat_expr(acc);
      }
    }
    return std::nullopt;
}
/**
 * @details Avalia Beta(a, b) em a, b racionais.
 */
std::optional<Expression> beta_value(const Expression& node) {
  if (node.fn_kind() != FnKind::Beta) return std::nullopt;
  if (ast_arg_count(node) != 2) return std::nullopt;

    const auto a_lit = ast_arg_at(node, 0).try_rational();
    const auto b_lit = ast_arg_at(node, 1).try_rational();
    if (a_lit && b_lit)
      if (const auto folded = beta_rational_value(*a_lit, *b_lit)) return folded;
    return std::nullopt;
}
/**
 * @details Avalia Gamma em argumento racional.
 */
std::optional<Expression> gamma_value(const Expression& node) {
  if (node.fn_kind() != FnKind::Gamma) return std::nullopt;
  if (ast_arg_count(node) != 1) return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);

    if (const auto literal = arg.try_rational())
      if (const auto folded = gamma_rational_value(*literal)) return folded;
    return std::nullopt;
}
/**
 * @details Avalia H(n) inteiro (<=20) e H(k+1/2) exatos.
 */
std::optional<Expression> harmonic_number_value(const Expression& node) {
  if (node.fn_kind() != FnKind::HarmonicNumber) return std::nullopt;
  if (ast_arg_count(node) != 1) return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);

    // H(n) inteiro: Σ 1/k exato (orçamento 20). H(k+1/2) = Σ_{j=1}^{k+1} 2/(2j-1) − 2·ln 2.
    if (const auto literal = arg.try_rational()) {
      if (literal->is_integer() && literal->numerator().fits_long_long()) {
        const long long n = literal->numerator().to_long_long();
        if (n >= 0 && n <= 20) {
          Rational sum(0);
          for (long long k = 1; k <= n; ++k) sum = canon_rat_add(sum, Rational(1, k));
          return canon_rat_expr(sum);
        }
        return std::nullopt;
      }
      if (literal->denominator().fits_long_long() && literal->numerator().fits_long_long() &&
          literal->denominator().to_long_long() == 2) {
        const long long num = literal->numerator().to_long_long();
        if (num >= 1 && num % 2 == 1 && (num - 1) / 2 <= 20) {
          const long long k = (num - 1) / 2;
          Rational sum(0);
          for (long long j = 1; j <= k + 1; ++j) sum = canon_rat_add(sum, Rational(2, 2 * j - 1));
          return make_add({canon_rat_expr(sum), make_mul({number(-2), log(number(2))})});
        }
      }
    }
    return std::nullopt;
}
/**
 * @details Avalia Zeta em argumento racional.
 */
std::optional<Expression> zeta_value(const Expression& node) {
  if (node.fn_kind() != FnKind::Zeta) return std::nullopt;
  if (ast_arg_count(node) != 1) return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);

    if (const auto literal = arg.try_rational()) {
      if (const auto folded = zeta_integer_value(*literal)) return folded;
    }
    return std::nullopt;
}

// [C-F14] exp(I·q·π) via Euler: cos(qπ) + I·sin(qπ), publicado SOMENTE quando
// ambas as tabelas de ângulos notáveis fecham (pi_special_value_rule) — os
// radicais sextos vetoados (DEC-65/DEC-63) seguem ausência honesta.
std::optional<Expression> exp_imaginary_pi_mul_value(const Expression& arg) {
  std::vector<Expression> factors =
      arg.type() == identity_of(AlgebraicNodeType::Mul) ? flatten_mul(arg)
                                                        : std::vector<Expression>{arg};
  bool saw_i = false, saw_pi = false;
  Rational q(1);
  for (const Expression& factor : factors) {
    if (const auto lit = factor.try_rational()) {
      q = canon_rat_mul(q, *lit);
    } else if (is_constant_named(factor, "I")) {
      if (saw_i) return std::nullopt;
      saw_i = true;
    } else if (is_constant_named(factor, "pi")) {
      if (saw_pi) return std::nullopt;
      saw_pi = true;
    } else {
      return std::nullopt;
    }
  }
  if (!saw_i || !saw_pi) return std::nullopt;
  const Expression angle = make_mul({canon_rat_expr(q), constant("pi")});
  const auto cos_value = pi_special_value_rule(make_fn(FnKind::Cos, {angle}));
  const auto sin_value = pi_special_value_rule(make_fn(FnKind::Sin, {angle}));
  if (!cos_value || !sin_value) return std::nullopt;
  return make_add({*cos_value, make_mul({constant("I"), *sin_value})});
}

// [C-F14] Log principal em constantes unitárias: log(−1) = Iπ, log(±I) = ±Iπ/2.
std::optional<Expression> log_principal_constant_value(const Expression& arg) {
  const auto i_pi = make_mul({constant("I"), constant("pi")});
  if (arg.type() == identity_of(NumericNodeType::Rational) && arg.rational_value().is_negative() &&
      arg.rational_value().numerator() == Integer{-1} && arg.rational_value().denominator() == Integer{1})
    return i_pi;
  if (is_constant_named(arg, "I"))
    return make_mul({constant("I"), make_mul({rational(1, 2), constant("pi")})});
  // Forma Complex canônica (0 + q*I, q racional): o fold de Mul(I, q) chega aqui
  // como Complex, não como Mul — sem esta perna log(-I/2) ficava intacto.
  // Log(q*I) = log|q| ± I*pi/2 (sinal de q; ramo principal).
  if (is_complex_number(arg) && ast_arg_count(arg) == 2) {
    const auto re = ast_arg_at(arg, 0).try_rational();
    const auto im = ast_arg_at(arg, 1).try_rational();
    if (re && im && re->is_zero() && !im->is_zero()) {
      const Expression angle =
          make_mul({constant("I"), make_mul({rational(im->is_negative() ? -1 : 1, 2), constant("pi")})});
      if (canon_rat_neg(*im) == Rational{1} || *im == Rational{1}) return angle;  // |q|==1: log 1 = 0
      const Expression log_abs =
          make_fn(FnKind::Log, {canon_rat_expr(im->is_negative() ? canon_rat_neg(*im) : *im)});
      return make_add({log_abs, angle});
    }
  }
  if (arg.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(arg) == 2) {
    const Expression a0 = ast_arg_at(arg, 0), a1 = ast_arg_at(arg, 1);
    // -I/k (k inteiro >= 1): Log(-I/k) = -log(k) - I*pi/2 (ramo principal).
    // Só k==1 é só -I*pi/2; antes o termo -log(k) era descartado (log(-I/2) -> -I*pi/2).
    const auto neg_i_over_k = [&](const Expression& other) -> std::optional<Expression> {
      const auto q = other.try_rational();
      if (!q || !q->is_negative() || q->numerator() != Integer{-1}) return std::nullopt;
      const Expression angle = make_mul({constant("I"), make_mul({rational(-1, 2), constant("pi")})});
      if (q->denominator() == Integer{1}) return angle;
      const Expression log_k = make_fn(FnKind::Log, {canon_rat_expr(Rational(q->denominator()))});
      return make_add({make_mul({number(-1), log_k}), angle});
    };
    if (is_constant_named(a0, "I"))
      if (const auto v = neg_i_over_k(a1)) return v;
    if (is_constant_named(a1, "I"))
      if (const auto v = neg_i_over_k(a0)) return v;
  }
  return std::nullopt;
}

std::optional<Expression> special_value_rule(const Expression& node) {
  // [CAT-C] valores notáveis VIA CATÁLOGO (TRA-11 ≡ TRA-43 fundidos em fn_catalog): o dado
  // (Zero/One em 0, log_at_one) tem UM dono; a lógica de matching permanece aqui uma só vez.
  if (const auto v = zeta_deriv_value(node)) return v;
  if (const auto v = polygamma_value(node)) return v;
  if (const auto v = binomial_value(node)) return v;
  if (const auto v = beta_value(node)) return v;
  if (ast_arg_count(node) != 1) return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);
  // zeta/gamma não vivem no catálogo (fn_spec ausente): regras próprias.
  if (const auto v = gamma_value(node)) return v;
  if (const auto v = harmonic_number_value(node)) return v;
  if (const auto v = zeta_value(node)) return v;
  const auto spec = internal::fn_spec(node.fn_kind());
  if (!spec) return std::nullopt;
  if (spec->at_zero != internal::NotableAtZero::Absent &&
      (is_number(arg, 0) || canonically_is(arg, 0)))
    return number(spec->at_zero == internal::NotableAtZero::Zero ? 0 : 1);
  if (node.fn_kind() == FnKind::Exp && is_number(arg, 1)) return euler();  /* exp(1) = e */
  if (node.fn_kind() == FnKind::Exp)
    if (const auto v = exp_imaginary_pi_mul_value(arg)) return v;
  if (node.fn_kind() == FnKind::Log) {
    if (spec->log_at_one && (is_number(arg, 1) || canonically_is(arg, 1))) return number(0);
    if (is_constant_named(arg, "e")) return number(1);
    if (const auto v = log_principal_constant_value(arg)) return v;
  }
  return std::nullopt;
}

/**
 * @details Eleva uma base racional a um expoente inteiro pequeno.
 * @return Potência exata, ou std::nullopt para expoente fora de [-32, 32] ou base zero com expoente negativo.
 */
std::optional<Rational> rational_integer_power(const Rational& base, const Rational& exponent) {
  if (!exponent.is_integer() || !exponent.numerator().fits_long_long()) return std::nullopt;
  const long long e = exponent.numerator().to_long_long();
  if (e < -32 || e > 32 || (base.is_zero() && e < 0)) return std::nullopt;
  Rational result(1);
  const Rational step = e >= 0 ? base : Rational(base.denominator(), base.numerator());
  for (long long k = 0; k < (e >= 0 ? e : -e); ++k) result = canon_rat_mul(result, step);
  return result;
}

/**
 * @details Coleta o coeficiente racional u de um ângulo escrito como u·π.
 * @return Coeficiente u, ou std::nullopt quando o ângulo contém folhas fora do domínio (símbolos, potências não inteiras de pi e demais).
 */
std::optional<Rational> pi_coefficient(const Expression& angle) {
  std::vector<Expression> parts;
  if (angle.type() == identity_of(AlgebraicNodeType::Add)) parts = flatten_add(angle);
  else parts.push_back(angle);
  Rational total(0);
  for (const Expression& part : parts) {
    Rational factor(1);
    bool saw_pi = false;
    for (const Expression& piece : flatten_mul(part)) {
      const auto literal = piece.try_rational();
      if (literal) {
        factor = canon_rat_mul(factor, *literal);
      } else if (is_constant_named(piece, "pi")) {
        saw_pi = true;
      } else if (piece.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(piece) == 2) {
        const auto base = ast_arg_at(piece, 0).try_rational();
        const auto exponent = ast_arg_at(piece, 1).try_rational();
        if (base && exponent && rational_integer_power(*base, *exponent))
          factor = canon_rat_mul(factor, *rational_integer_power(*base, *exponent));
        else if (is_constant_named(ast_arg_at(piece, 0), "pi")) {
          // REVIEW(defect)[confirmed]: pi_special_value_rule(Sin(pi^(10^30))) -> abort (to_long_long sem fits_long_long); expected nullopt, como em periodic_residue.
          if (exponent && exponent->is_integer() && exponent->numerator().to_long_long() == 1)
            saw_pi = true;
          else
            return std::nullopt;
        } else
          return std::nullopt;
      } else {
        return std::nullopt;   // símbolo livre ou outra folha: fora do domínio
      }
    }
    if (!saw_pi || factor.is_zero()) return std::nullopt;   // zero segue na tabela numérica
    total = canon_rat_add(total, factor);
  }
  return total.is_zero() ? std::nullopt : std::optional<Rational>(total);
}

/**
 * @details Calcula o resíduo exato de um racional módulo um período inteiro, em [0, período).
 * @return Resíduo, ou std::nullopt quando numerador ou denominador não cabem em long long.
 */
std::optional<Rational> periodic_residue(const Rational& value, int period) {
  // Guarda ANTES de qualquer to_long_long() (denominador fora de long long trapa em
  // reject_overflow — mesmo bug que analysis::residue_mod tinha).
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    return std::nullopt;
  const long long denominator = value.denominator().to_long_long();
  if (denominator > LLONG_MAX / period) return std::nullopt;
  const long long scale = denominator * period;
  long long rem = value.numerator().to_long_long() % scale;
  if (rem < 0) rem += scale;
  return Rational(rem, denominator);
}

/**
 * @details Avalia sen, cos ou tan em múltiplos racionais de π com valor exato.
 * @return Valor exato, ou std::nullopt fora das marcas tabeladas.
 */
std::optional<Expression> pi_special_value_rule(const Expression& node) {
  if (ast_arg_count(node) != 1) return std::nullopt;
  const auto coefficient = pi_coefficient(ast_arg_at(node, 0));  // ângulo = u·π, u ∈ ℚ
  if (!coefficient) return std::nullopt;
  const FnKind kind = node.fn_kind();
  const auto residue = periodic_residue(*coefficient, kind == FnKind::Tan ? 1 : 2);
  if (!residue) return std::nullopt;                         // fora do domínio Q: ausência
  return internal::pi_special_at(kind, *residue);            // [GAP-AX/SHC-088] marcas/valores: dona única
}

// pi_scaled: versão única em special_values.hpp.

/**
 * @details Avalia funções inversas trigonométricas em pontos notáveis do ramo principal.
 * @return Múltiplo racional de π, ou std::nullopt quando o argumento está fora das linhas tabeladas.
 */
std::optional<Expression> inverse_value_rule(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(node) != 1) return std::nullopt;
  const FnKind kind = node.fn_kind();
  if (kind != FnKind::ArcSin && kind != FnKind::ArcCos && kind != FnKind::ArcTan)
    return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);
  if (const auto raw = internal::inverse_raw_row(kind, arg)) return pi_scaled(raw->first, raw->second);
  bool flip = false;
  Expression magnitude = arg;
  if (kind != FnKind::ArcCos && arg.type() == identity_of(NumericNodeType::Rational)) {
    const Rational value = arg.rational_value();
    if (value.is_negative()) {
      flip = true;
      magnitude = canon_rat_expr(Rational(value.numerator().abs(), value.denominator()));
    }
  }
  const auto row = internal::inverse_mag_row(kind, magnitude);
  if (!row) return std::nullopt;
  return pi_scaled(flip ? -row->first : row->first, row->second);
}

/**
 * @details Devolve o valor de um tipo de função em ±∞, quando tabelado.
 * @return Valor estendido exato, ou std::nullopt fora da tabela (log(-∞), sin(±∞) e demais).
 */
std::optional<Expression> extended_fn_value(FnKind kind, ExtendedKind infinity) {
  
  switch (infinity) {
    case ExtendedKind::PosInfinity:
      if (kind == FnKind::Exp || kind == FnKind::Log || kind == FnKind::Ei ||
          kind == FnKind::Abs || kind == FnKind::Sinh || kind == FnKind::Cosh)
        return positive_infinity();
      if (kind == FnKind::Erf) return number(1);
      if (kind == FnKind::Si) return pi_scaled(1, 2);
      if (kind == FnKind::Ci) return number(0);
      return std::nullopt;
    case ExtendedKind::NegInfinity:
      if (kind == FnKind::Exp || kind == FnKind::Ei) return number(0);
      if (kind == FnKind::Erf) return number(-1);
      if (kind == FnKind::Si) return pi_scaled(-1, 2);
      if (kind == FnKind::Abs || kind == FnKind::Cosh) return positive_infinity();
      if (kind == FnKind::Sinh) return negative_infinity();
      return std::nullopt;   // log(-∞) e sqrt(-∞): fora do domínio real, intactos

    case ExtendedKind::ComplexInfinity:

    case ExtendedKind::Indeterminate:
    
    default: return std::nullopt;
  }
}

/**
 * @details Devolve (±∞) elevado a um expoente racional, quando tabelado.
 * @return Potência estendida exata, ou std::nullopt para expoentes fracionários não negativos em -∞.
 */
std::optional<Expression> extended_pow_value(ExtendedKind base, const Rational& exponent) {
  // Só Pos/NegInfinity têm paridade de sinal decidível; ComplexInfinity e
  // Indeterminate não são bases reais — fora da tabela, ausência honesta.
  if (base != ExtendedKind::PosInfinity && base != ExtendedKind::NegInfinity)
    return exponent.is_zero() ? std::optional<Expression>{number(1)} : std::nullopt;
  if (exponent.is_zero()) return number(1);  // (±∞)^0 = 1 (convenção de fold_pow)
  if (exponent.is_negative()) return number(0);   // (±∞)^k, k<0 -> 0
  if (exponent.is_integer() && exponent.numerator().fits_long_long()) {
    if (base == ExtendedKind::PosInfinity) return positive_infinity();
    return exponent.numerator().to_long_long() % 2 == 0 ? positive_infinity()
                                                        : negative_infinity();
  }
  if (exponent.sign() > 0 && base == ExtendedKind::PosInfinity) return positive_infinity();
  return std::nullopt;   // k>=0 fracionário em -∞: resultado complexo, intacto
}

/**
 * @details Avalia um nó de função cujo argumento é um infinito real estendido.
 * @return Valor estendido exato, ou std::nullopt quando o tipo de função não está tabelado para infinitos.
 */
std::optional<Expression> extended_value_rule(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(node) != 1) return std::nullopt;
  Expression arg = ast_arg_at(node, 0);
  /* -infinity na borda chega como Mul(-1, +infinity): normaliza para o nó Extended. */
  if (arg.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(arg) == 2) {
    const auto first = ast_arg_at(arg, 0).try_rational();
    if (first && first->is_integer() && first->numerator() == Integer{-1} &&
        ast_arg_at(arg, 1).type() == identity_of(NumericNodeType::Extended) &&
        extended_kind_of(ast_arg_at(arg, 1)) == ExtendedKind::PosInfinity)
      arg = negative_infinity();
  }
  if (!is_extended(arg)) return std::nullopt;
  return extended_fn_value(node.fn_kind(), extended_kind_of(arg));
}

/**
 * @details Avalia tan(arctan x) como x, válido em todo R.
 * @return Argumento interno, ou std::nullopt quando o nó não é tan de arctan.
 */
std::optional<Expression> inverse_rule(const Expression& node) {
  if (node.fn_kind() != FnKind::Tan) return std::nullopt;
  if (ast_arg_count(node) != 1 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  const Expression inner = ast_arg_at(node, 0);
  if (inner.fn_kind() != FnKind::ArcTan || ast_arg_count(inner) != 1) return std::nullopt;
  return ast_arg_at(inner, 0);
}



// --- corpos inline extraídos do header (declarações ficam no .hpp) ---

/**
 * @details Constrói o múltiplo (num/den)·π na forma canônica da casa.
 * @return Numeral zero para num==0, pi() puro para num==den, senão produto do coeficiente por pi().
 */
Expression pi_scaled(long long num, long long den) {
  if (num == 0) return number(0);
  if (num == den) return pi();
  const Expression coeff = den == 1 ? number(num) : rational(num, den);
  return make_mul({coeff, pi()});
}

}  // namespace symmath
