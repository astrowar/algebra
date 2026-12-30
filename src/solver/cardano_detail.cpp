// cardano_detail.cpp — implementacao de Cardano/Ferrari. Ver cardano_detail.hpp.
//
// Convencao de radicais deste modulo: raiz de cubo exata de racional sai como numeral; caso
// contrario via pow(expr, 1/3) (a fabrica sqrt do core ja usa pow(...,1/2) como representacao).
// Raizes complexas fora do ramo real NAO sao fabricadas: o par conjugado do caso um-real fica
// como gap declarado (D28/frente-D) em vez de inventar extensao de cubos sobre i.
#include "internal/ast_args.hpp"
#include "solver/cardano_detail.hpp"

#include <algorithm>

#include "internal/sqrt_detail.hpp"   // [D6-move] shared exact-sqrt primitive (migrated call sites)
#include <utility>

#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"   // integer_lcm + try_rational_entry (mesma biblioteca)
#include "internal/small_sort.hpp"

namespace symmath {
namespace solver_detail {

namespace {

/**
 * @details Multiplica um racional por uma fração fixa não nula dada pelo numerador e denominador inteiros.
 * @param a valor a escalar
 * @param numer numerador da fração fixa
 * @param denom denominador da fração fixa
 * @return a multiplicado pela fração fixa.
 */
Rational fk(const Rational& a, long long numer, long long denom = 1) {
  return canon_rat_mul(a, Rational(numer, denom));
}

/**
 * @details Eleva um racional ao quadrado.
 * @param a valor a elevar ao quadrado
 * @return a².
 */
Rational sq(const Rational& a) { return canon_rat_mul(a, a); }
/**
 * @details Eleva um racional ao cubo.
 * @param a valor a elevar ao cubo
 * @return a³.
 */
Rational cube(const Rational& a) { return canon_rat_mul(a, sq(a)); }

/**
 * @details Soma um escalar racional a uma expressão sem criar um nó de adição supérfluo quando o escalar é zero.
 * @param base expressão base
 * @param amount escalar racional a somar
 * @return base acrescida de amount, ou base intacta quando amount é zero.
 */
Expression add_scalar(const Expression& base, const Rational& amount) {
  if (amount.is_zero()) return base;
  return base + canon_rat_expr(amount);
}

/**
 * @details Calcula o maior inteiro cuja cubo não excede o valor dado, por iteração de Newton com correção por ajuste.
 * @param value inteiro a extrair a raiz cúbica inteira
 * @return piso da raiz cúbica.
 */
Integer icbrt_floor(const Integer& value) {
  if (value.is_zero()) return Integer{0};
  Integer guess = Integer{2}.pow(static_cast<unsigned>((value.bit_length() + 2) / 3));
  while (true) {
    const Integer next = (Integer{2} * guess + value / (guess * guess)) / Integer{3};
    if (!(next < guess)) break;
    guess = next;
  }
  while (guess * guess * guess > value) guess = guess - Integer{1};
  while ((guess + Integer{1}) * (guess + Integer{1}) * (guess + Integer{1}) <= value)
    guess = guess + Integer{1};
  return guess;
}

/**
 * @details Calcula a raiz cúbica exata de um racional quando numerador e denominador são cubos perfeitos.
 * @param value racional a extrair a raiz cúbica
 * @return raiz cúbica exata, ou nullopt quando não existe raiz cúbica racional.
 */
std::optional<Rational> exact_cbrt(const Rational& value) {
  const bool negative = value.is_negative();
  const Rational magnitude = negative ? canon_rat_neg(value) : value;
  const Integer root_num = icbrt_floor(magnitude.numerator());
  const Integer root_den = icbrt_floor(magnitude.denominator());
  if (root_num * root_num * root_num != magnitude.numerator() ||
      root_den * root_den * root_den != magnitude.denominator())
    return std::nullopt;
  const Rational root(root_num, root_den);
  return negative ? canon_rat_neg(root) : root;
}

/**
 * @details Constrói a raiz cúbica de uma expressão como numeral exato quando o valor é um cubo racional perfeito, e como potência de expoente 1/3 caso contrário.
 * @param value expressão a extrair a raiz cúbica
 * @return expressão da raiz cúbica.
 */
Expression cube_root_expr(const Expression& value) {
  const auto exact = value.try_rational();
  if (exact) {
    const auto root = exact_cbrt(*exact);
    if (root) return canon_rat_expr(*root);
  }
  return make_pow(value, canon_rat_expr(Rational(1, 3)));
}

/**
 * @details Multiplica um termo por um coeficiente escalar sem criar numeral supérflio quando o coeficiente é 1.
 * @param coeff coeficiente escalar
 * @param factor termo a multiplicar
 * @return produto, ou o próprio termo quando o coeficiente é 1.
 */
Expression scale_by(const Expression& coeff, const Expression& factor) {
  if (coeff == number(1)) return factor;
  return make_mul({coeff, factor});
}

// Acumulado de classify_radical_term: parcela racional, coeficiente do radical e
// radicando comum, devolvidos por valor em vez de acumulados por referência.
struct RadicalTermAccumulation {
  Rational rational_part;
  Rational radical_coeff;
  Rational radicand;
};

/**
 * @details Classifica um termo aditivo como parcela racional pura ou como coeficiente vezes √m com m racional não negativo, devolvendo o acumulado atualizado.
 * @param term termo aditivo a classificar
 * @param accumulated acumulado das parcelas classificadas até aqui
 * @return acumulado atualizado quando o termo se encaixa em um dos padrões; nullopt para forma fora do padrão.
 */
std::optional<RadicalTermAccumulation> classify_radical_term(
    const Expression& term, const RadicalTermAccumulation& accumulated) {
  const auto value = detail::try_rational_entry(term);
  if (value) {
    RadicalTermAccumulation result = accumulated;
    result.rational_part = canon_rat_add(accumulated.rational_part, *value);
    return result;
  }
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff{1};
  Expression inner;
  for (const Expression& factor : factors) {
    const auto coefficient = detail::try_rational_entry(factor);
    if (coefficient) coeff = canon_rat_mul(coeff, *coefficient);
    else if (inner.is_null()) inner = factor;
    else return std::nullopt;
  }
  if (inner.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(inner) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(inner, 1).try_rational();
  const auto base = ast_arg_at(inner, 0).try_rational();
  if (!exponent || !base || *exponent != Rational(1, 2)) return std::nullopt;
  if (!accumulated.radicand.is_zero() && accumulated.radicand != *base) return std::nullopt;
  RadicalTermAccumulation result = accumulated;
  result.radicand = *base;
  result.radical_coeff = canon_rat_add(accumulated.radical_coeff, coeff);
  return result;
}

/**
 * @details Decide exatamente o sinal de uma soma a + K·√m com a, K e m racionais e m não negativo, comparando a² com K²m sem aproximações.
 * @param expr expressão da forma a + K·√m
 * @return sinal −1, 0 ou 1; nullopt para forma fora do padrão ou radicando negativo.
 */
std::optional<int> decide_radical_add_sign(const Expression& expr) {
  RadicalTermAccumulation accumulated;
  std::vector<Expression> terms;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
  for (const Expression& term : terms.empty() ? std::vector<Expression>{expr} : terms) {
    const auto next = classify_radical_term(term, accumulated);
    if (!next) return std::nullopt;
    accumulated = *next;
  }
  if (!accumulated.radical_coeff.is_zero()) {
    const auto collapsed = detail::exact_sqrt(accumulated.radicand);   // √m racional volta à forma pura
    if (collapsed) {
      accumulated.rational_part =
          canon_rat_add(accumulated.rational_part, canon_rat_mul(accumulated.radical_coeff, *collapsed));
      accumulated.radical_coeff = Rational{};
    } else if (accumulated.radicand.is_negative()) {
      return std::nullopt;
    }
  }
  if (accumulated.radical_coeff.is_zero())
    return accumulated.rational_part.is_negative() ? -1 : (accumulated.rational_part.is_zero() ? 0 : 1);
  // a + K√m com m nao-quadrado: sinal decide comparando a² contra K²m ( Integer exato).
  const Rational a_squared = sq(accumulated.rational_part);
  const Rational kk_m = canon_rat_mul(sq(accumulated.radical_coeff), accumulated.radicand);
  if (kk_m > a_squared) return accumulated.radical_coeff.is_negative() ? -1 : 1;
  if (kk_m < a_squared)
    return accumulated.rational_part.is_negative() ? -1 : (accumulated.rational_part.is_zero() ? 0 : 1);
  return 0;   // a² = K²m: soma é zero exato
}

/**
 * @details Escala o termo constante de um polinômio racional para um inteiro, usando o mmc dos denominadores como escala comum.
 * @param coeffs coeficientes do polinômio em grau crescente
 * @return termo constante escalado para inteiro.
 */
// REVIEW(defect)[likely]: empty poly -> coeffs[0] out-of-bounds access; expected non-empty precondition check before indexing.
Integer scaled_constant_local(const DensePoly& coeffs) {
  std::vector<Integer> denominators;
  for (const Rational& coeff : coeffs) denominators.push_back(coeff.denominator());
  const Integer scale = detail::integer_lcm(denominators);
  return coeffs[0].numerator() * (scale / coeffs[0].denominator());
}

/**
 * @details Escala o coeficiente líder de um polinômio racional para um inteiro, usando o mmc dos denominadores como escala comum e pulando zeros de cauda.
 * @param coeffs coeficientes do polinômio em grau crescente
 * @return líder escalado para inteiro; zero quando não há líder não nulo.
 */
Integer scaled_leading_local(const DensePoly& coeffs) {
  std::size_t leader = coeffs.size();
  while (leader > 0 && coeffs[leader - 1].is_zero()) --leader;
  if (leader == 0) return Integer{0};
  std::vector<Integer> denominators;
  for (const Rational& coeff : coeffs) denominators.push_back(coeff.denominator());
  const Integer scale = detail::integer_lcm(denominators);
  const Rational& lead = coeffs[leader - 1];
  return lead.numerator() * (scale / lead.denominator());
}

}  // namespace

RationalProbe probe_rational_root(const DensePoly& poly, const RationalTriedSet& tried,
                                  std::size_t trial_limit) {
  RationalProbe probe;
  const Rational zero;
  if (!poly.empty() && poly[0].is_zero() && !tried.count(zero)) {
    probe.root = zero;
    return probe;
  }
  // TEOREMA-COMPLETO (SHC-146): candidatas ±p/q com p|a₀-escalado E q|aₙ-escalado (limpar
  // denominadores uma única vez via o MESMO scale do constante-local ⇒ coerência-aritmética).
  // Ordens determinísticas (divisor_candidates ordena crescente); teto honesto preservado:
  // QUALQUER lado capped ⇒ Capped, jamais lista silenciosamente curta.
  const auto numerators = divisor_candidates(scaled_constant_local(poly), trial_limit);
  const auto denominators = divisor_candidates(scaled_leading_local(poly), trial_limit);
  if (!numerators || !denominators) {
    probe.capped = true;   // teto honesto: ausencia de prova, nunca lista silenciosamente curta
    return probe;
  }
  // SHC-146-ff (ACHADO F-1 qa-s146): dedup por fração REDUZIDA antes das avaliações — o produto
  // |p|·|q| repetia muito quando gcd(p,q)>1 (ex.: 720720x³+x²+x−720720 pagou ~115k avaliações
  // Rational exatas numa AUSÊNCIA-sem-raiz; default solve 22.7s-debug vs 29ms pré-SHC-146).
  // canon_rat_div já reduz ⇒ conjunto de candidatos IDÊNTICO módulo duplicatas; primeira-ocorrência
  // mantém-se (ordem determinística preservada); Capped/nulo/tried-set intocados.
  RationalTriedSet emitted;
  for (const Rational& numerator : *numerators)
    for (const Rational& denominator : *denominators) {
      const auto divided = canon_rat_div(numerator, denominator);
      if (!divided) {           // impossível (q≠0): fail-closed honesto, jamais palpite
        probe.capped = true;
        return probe;
      }
      if (!emitted.insert({*divided, *divided}).second) continue;   // fração-reduzida-já-emitida: sem reavaliação
      for (const Rational& signed_candidate : {*divided, canon_rat_neg(*divided)})
        if (!tried.count(signed_candidate) &&
            poly_value(poly, signed_candidate).is_zero()) {
          probe.root = signed_candidate;
          return probe;
        }
    }
  return probe;
}

std::optional<DepressedCubic> depress_cubic(const DensePoly& coeffs) {
  if (coeffs.size() != 4 || coeffs[3].is_zero()) return std::nullopt;
  const auto monic = [&](std::size_t index) { return canon_rat_div(coeffs[index], coeffs[3]); };
  // ORDEM CRESCENTE: coeffs[1] é o coeficiente de x (C); o de x² (B) é coeffs[2].
  const auto big_b = monic(2);
  const auto big_c = monic(1);
  const auto big_d = monic(0);
  if (!big_b || !big_c || !big_d) return std::nullopt;
  DepressedCubic form;
  form.shift = fk(*big_b, 1, 3);
  form.p = canon_rat_sub(*big_c, fk(sq(*big_b), 1, 3));
  form.q = canon_rat_add(canon_rat_sub(*big_d, fk(canon_rat_mul(*big_b, *big_c), 1, 3)), fk(cube(*big_b), 2, 27));
  form.delta = canon_rat_neg(canon_rat_add(fk(cube(form.p), 4), fk(sq(form.q), 27)));
  return form;
}

CubicCase classify_cubic(const DepressedCubic& form) {
  if (form.delta.is_negative()) return CubicCase::OneRealRadical;
  if (form.delta.is_zero()) return CubicCase::MultipleRational;
  return CubicCase::ThreeRealTrig;
}

namespace {

/**
 * @details Monta o ângulo trigonométrico exato (1/3)·arccos(arg) − 2πk/3 de uma cúbica de três raízes reais, suprimindo o termo em π quando k é zero.
 * @param arg argumento do arccos
 * @param index índice k da raiz, 0, 1 ou 2
 * @return expressão exata do ângulo.
 */
Expression trig_angle(const Expression& arg, int index) {
  const Expression theta_third = make_mul({canon_rat_expr(Rational(1, 3)), arccos(arg)});
  if (index == 0) return theta_third;
  const Expression pi_shift =
      make_mul({canon_rat_expr(Rational(-2 * index)), constant("pi"),
                canon_rat_expr(Rational(1, 3))});
  return theta_third - pi_shift;
}

}  // namespace

std::vector<Expression> cubic_three_real_roots(const DepressedCubic& form) {
  // delta > 0 garante p < 0: ambos os radicais abaixo sao nao-negativos por construcao.
  const auto amplitude = signed_sqrt(Rational{2}, canon_rat_neg(fk(form.p, 1, 3)));
  const auto arg_coeff = canon_rat_div(fk(form.q, 3), fk(form.p, 2));
  if (!amplitude || !arg_coeff) return {};
  const auto arg = signed_sqrt(*arg_coeff, *canon_rat_div(canon_rat_neg(Rational{3}), form.p));
  if (!arg) return {};
  std::vector<Expression> roots;
  for (int index = 0; index < 3; ++index) {
    const Expression cosine = cos(trig_angle(*arg, index));
    roots.push_back(add_scalar(scale_by(*amplitude, cosine), canon_rat_neg(form.shift)));
  }
  return roots;
}

namespace {

/**
 * @details Constrói o termo de raiz cúbica de um lado da fórmula de Cardano, omitindo o lado zero.
 * @param side lado da fórmula de Cardano
 * @return termo de raiz cúbica; nullopt quando o lado é zero.
 */
std::optional<Expression> cube_side(const Expression& side) {
  const auto value = side.try_rational();
  if (value && value->is_zero()) return std::nullopt;
  return cube_root_expr(side);
}

/**
 * @details Monta os dois termos de raiz cúbica da fórmula de Cardano para uma cúbica depressada com discriminante negativo, tratando discriminante quadrado e não quadrado.
 * @param form cúbica depressada do ramo de uma raiz real
 * @return dois termos de raiz cúbica cuja soma dá a raiz real; vazio quando o radical não fecha.
 */
std::vector<Expression> cardano_terms(const DepressedCubic& form) {
  const Rational half_q_neg = canon_rat_neg(fk(form.q, 1, 2));
  const Rational disc = canon_rat_add(cube(fk(form.p, 1, 3)), sq(half_q_neg));
  std::vector<Expression> terms;
  const auto square = detail::exact_sqrt(disc);
  if (square) {
    if (const auto first = cube_side(canon_rat_expr(canon_rat_add(half_q_neg, *square))))
      terms.push_back(*first);
    if (const auto second = cube_side(canon_rat_expr(canon_rat_sub(half_q_neg, *square))))
      terms.push_back(*second);
    return terms;
  }
  const auto radical = signed_sqrt(Rational{1}, disc);   // disc > 0 neste ramo (delta < 0)
  if (!radical) return {};
  if (const auto first = cube_side(canon_rat_expr(half_q_neg) + *radical)) terms.push_back(*first);
  if (const auto second = cube_side(canon_rat_expr(half_q_neg) - *radical)) terms.push_back(*second);
  return terms;
}

}  // namespace

std::optional<Expression> cubic_one_real_root(const DepressedCubic& form) {
  std::vector<Expression> terms = cardano_terms(form);
  if (terms.empty()) return std::nullopt;
  const Expression single = terms.size() == 1 ? terms.front() : make_add(std::move(terms));
  return add_scalar(single, canon_rat_neg(form.shift));
}

/**
 * @details Calcula as TRÊS raízes de uma cúbica depressada com discriminante negativo (uma real,
 * duas complexas conjugadas), reusando os MESMOS dois termos de raiz cúbica de Cardano u e v da
 * raiz real: as raízes restantes são ω·u + ω²·v e ω²·u + ω·v com ω = e^{2πi/3} = -1/2 + i·√3/2
 * — construção puramente algébrica, sem radical novo (fecha o gap D28 para cúbicas sob Complex).
 * @param form cúbica depressada do caso de uma raiz real
 * @return raiz real seguida do par conjugado; nullopt quando um lado de Cardano é zero
 *         (q = 0 degenera o par) ou a construção não fecha.
 */
std::optional<std::vector<Expression>> cubic_roots_one_real(const DepressedCubic& form) {
  const std::vector<Expression> terms = cardano_terms(form);
  if (terms.size() != 2) return std::nullopt;   // lado zero: par degenera, ausência honesta
  const Expression u = terms[0];
  const Expression v = terms[1];
  const Expression half = canon_rat_expr(Rational{1, 2});
  const Expression re_depressed = make_mul({canon_rat_expr(Rational{-1, 2}), make_add({u, v})});
  const Expression im_depressed =
      make_mul({half, sqrt(number(3)), make_add({u, -v})});   // (√3/2)(u - v)
  const Expression re = add_scalar(re_depressed, canon_rat_neg(form.shift));
  const Expression real_root = add_scalar(make_add({u, v}), canon_rat_neg(form.shift));
  return std::vector<Expression>{real_root, complex_number(re, im_depressed),
                                 complex_number(re, -im_depressed)};
}

std::vector<Expression> cubic_multiple_roots(const DepressedCubic& form) {
  if (form.p.is_zero() && form.q.is_zero())   // t³ == 0: raiz tripla em x = −shift
    return {canon_rat_expr(canon_rat_neg(form.shift))};
  const auto simple_t = canon_rat_div(fk(form.q, 3), form.p);
  const auto double_t = canon_rat_div(canon_rat_neg(fk(form.q, 3)), fk(form.p, 2));
  if (!simple_t || !double_t) return {};
  std::vector<Rational> values;
  for (const Rational& t : {*simple_t, *double_t}) values.push_back(canon_rat_sub(t, form.shift));
  internal::small_sort(values.begin(), values.end());
  values.erase(std::unique(values.begin(), values.end()), values.end());
  std::vector<Expression> roots;
  for (const Rational& value : values) roots.push_back(canon_rat_expr(value));
  return roots;
}

bool is_even_quartic(const DensePoly& coeffs) {
  return coeffs.size() == 5 && !coeffs[4].is_zero() && coeffs[1].is_zero() && coeffs[3].is_zero();
}

namespace {

// Resultado de expandir uma raiz y de x²: as raízes x correspondentes e, quando o
// sinal do radical ficou indecidido, a flag que o chamador usa para recusar sob Real.
struct YRootsExpansion {
  std::vector<Expression> roots;
  bool sign_unknown = false;
};

/**
 * @details Constrói o par de raízes imaginárias puras ±i√|radicando| no formato canônico de números complexos.
 * @param magnitude_radicand radicando positivo da magnitude imaginária
 * @return o par de raízes; vazio quando o radical não fecha.
 */
std::vector<Expression> imaginary_pair(const Rational& magnitude_radicand) {
  const auto magnitude = signed_sqrt(Rational{1}, magnitude_radicand);
  if (!magnitude) return {};
  // Slot im = COEFICIENTE REAL canônico (contrato complex.hpp; gr-X01 cross-domain — i dentro do
  // par produzia '0+ii' e |z| falso; mesmo fix do quadratic_roots em solve_detail.cpp).
  const Expression neg_magnitude = magnitude->type() == identity_of(NumericNodeType::Rational)
                                       ? canon_rat_expr(canon_rat_neg(magnitude->rational_value()))
                                       : -(*magnitude);
  return {complex_number(number(0), *magnitude), complex_number(number(0), neg_magnitude)};
}

/**
 * @details Expande as raízes x correspondentes a uma raiz y de x², tratando y racional, negativo, zero e não racional, e sinalizando quando o sinal do radical fica indecidido.
 * @param y raiz de x²
 * @param real_only se deve filtrar raízes negativas de y
 * @return raízes x correspondentes e flag de sinal indecidido.
 */
YRootsExpansion expand_y_roots(const Expression& y, bool real_only) {
  const auto rational_y = detail::try_rational_entry(y);
  if (!rational_y) {
    const auto sign = decide_radical_add_sign(y);
    if (!sign) return {{}, true};
    if (real_only && *sign < 0) return {};
    return {{sqrt(y), -sqrt(y)}, false};
  }
  const Rational value = *rational_y;
  if (value.is_zero()) return {{number(0)}, false};
  if (value.is_negative()) {
    if (real_only) return {};
    return {imaginary_pair(canon_rat_neg(value)), false};
  }
  const auto root = detail::exact_sqrt(value);
  if (root)
    return {{canon_rat_expr(*root), canon_rat_expr(canon_rat_neg(*root))}, false};
  const auto radical = signed_sqrt(Rational{1}, value);
  if (!radical) return {};
  return {{*radical, -*radical}, false};
}

}  // namespace

// sqrt(a + b·i) com a,b racionais (b != 0): fórmula exata
//   sqrt(a+bi) = ±( sqrt((|y|+a)/2) + i·sign(b)·sqrt((|y|-a)/2) ),
// onde |y| = sqrt(a²+b²). Fecha y complexo de quadratic_roots em
// radicais (antes: even_quartic_roots devolvia nullopt e r^4+1 caía
// em rootof). Devolve nullopt quando re/im não são racionais (gap honesto).
std::optional<std::vector<Expression>> complex_y_roots(const Expression& y, bool real_only) {
  if (real_only) return std::nullopt;
  const auto re = complex_real_part(y);
  const auto im = complex_imaginary_part(y);
  if (!re || !im) return std::nullopt;
  const auto a = re->try_rational();
  const auto b = im->try_rational();
  if (!a || !b || b->is_zero()) return std::nullopt;
  const Rational mod_sq = canon_rat_add(canon_rat_mul(*a, *a), canon_rat_mul(*b, *b));
  const Expression mod = detail::exact_sqrt(mod_sq)
                             ? canon_rat_expr(*detail::exact_sqrt(mod_sq))
                             : make_pow(canon_rat_expr(mod_sq), canon_rat_expr(Rational{1, 2}));
  auto half_sqrt = [&](const Rational& shift) {
    Expression inside = make_mul({make_add({mod, canon_rat_expr(shift)}),
                                  canon_rat_expr(Rational{1, 2})});
    return make_pow(inside, canon_rat_expr(Rational{1, 2}));
  };
  const Expression p_mag = half_sqrt(*a);
  const Expression q_mag = half_sqrt(canon_rat_neg(*a));
  const Expression q_signed = b->is_negative() ? -q_mag : q_mag;
  return std::vector<Expression>{complex_number(p_mag, q_signed),
                                 complex_number(-p_mag, -q_signed)};
}

std::optional<std::vector<Expression>> even_quartic_roots(const DensePoly& coeffs,
                                                          bool real_only) {
  if (!is_even_quartic(coeffs)) return std::nullopt;
  const auto y_roots = quadratic_roots(coeffs[4], coeffs[2], coeffs[0]);
  std::vector<Expression> out;
  bool sign_unknown = false;
  for (const Expression& y : y_roots) {
    if (is_complex_number(y)) {
      const auto roots = complex_y_roots(y, real_only);
      if (!roots) return std::nullopt;
      out.insert(out.end(), roots->begin(), roots->end());
      continue;
    }
    const YRootsExpansion expansion = expand_y_roots(y, real_only);
    out.insert(out.end(), expansion.roots.begin(), expansion.roots.end());
    sign_unknown = expansion.sign_unknown || sign_unknown;
  }
  // Sob Real, y de sinal INDECIDIDO pode esconder raizes reais: recusa em vez de Complete dudoso.
  if (sign_unknown && real_only) return std::nullopt;
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

namespace {

struct DepressedQuartic {
  Rational shift;   // x = t − A3/4
  Rational p;
  Rational q;
  Rational r;
};

/**
 * @details Depressa e moniza simultaneamente uma quártica, transformando x⁴ + A₃x³ + A₂x² + A₁x + A₀ em t⁴ + Pt² + Qt + R.
 * @param monic coeficientes mônicos em grau crescente
 * @return forma depressada com deslocamento e coeficientes P, Q e R.
 */
DepressedQuartic depress_quartic(const std::vector<Rational>& monic) {
  const Rational& a3 = monic[3];
  const Rational& a2 = monic[2];
  const Rational& a1 = monic[1];
  DepressedQuartic form;
  form.shift = fk(a3, 1, 4);
  form.p = canon_rat_sub(a2, fk(sq(a3), 3, 8));
  form.q = canon_rat_add(canon_rat_sub(a1, fk(canon_rat_mul(a2, a3), 1, 2)), fk(cube(a3), 1, 8));
  form.r = canon_rat_add(canon_rat_add(canon_rat_sub(monic[0], fk(canon_rat_mul(a1, a3), 1, 4)),
                                       fk(canon_rat_mul(a2, sq(a3)), 1, 16)),
                         canon_rat_neg(fk(sq(sq(a3)), 3, 256)));
  return form;
}

/**
 * @details Valida a última relação de Ferrari para uma fatoração em duas quadráticas, exigindo que o produto u·v seja exatamente R.
 * @param form quártica depressada
 * @param u constante do primeiro fator
 * @param v constante do segundo fator
 * @return true somente quando u·v = R.
 */
bool valid_factorization(const DepressedQuartic& form, const Rational& u, const Rational& v) {
  return canon_rat_mul(u, v) == form.r;   // uv = R fecha a ultima relacao de Ferrari
}

/**
 * @details Desloca raízes de uma quártica depressada de volta para a variável original, removendo duplicatas consecutivas.
 * @param roots raízes na variável depressada
 * @param shift deslocamento da depressão
 * @return raízes deslocadas sem duplicatas.
 */
std::vector<Expression> shift_roots(const std::vector<Expression>& roots, const Rational& shift) {
  std::vector<Expression> shifted;
  for (const Expression& root : roots)
    shifted.push_back(add_scalar(root, canon_rat_neg(shift)));
  shifted.erase(std::unique(shifted.begin(), shifted.end()), shifted.end());
  return shifted;
}

/**
 * @details Calcula as quatro raízes de uma quártica depressada a partir de uma raiz quadrada racional s da resolvente, fatorando em duas quadráticas racionais.
 * @param form quártica depressada
 * @param s raiz quadrada racional da resolvente
 * @return quatro raízes deslocadas; nullopt quando a fatoração não satisfaz uv = R.
 */
std::optional<std::vector<Expression>> ferrari_from_resolvent_root(const DepressedQuartic& form,
                                                                  const Rational& s) {
  const auto half_q_over_s = canon_rat_div(form.q, s);
  if (!half_q_over_s) return std::nullopt;
  const Rational usum = canon_rat_add(form.p, sq(s));
  const Rational u = canon_rat_sub(fk(usum, 1, 2), fk(*half_q_over_s, 1, 2));
  const Rational v = canon_rat_add(fk(usum, 1, 2), fk(*half_q_over_s, 1, 2));
  if (!valid_factorization(form, u, v)) return std::nullopt;
  std::vector<Expression> roots = quadratic_roots(Rational{1}, s, u);
  const auto other = quadratic_roots(Rational{1}, canon_rat_neg(s), v);
  roots.insert(roots.end(), other.begin(), other.end());
  roots.erase(std::unique(roots.begin(), roots.end()), roots.end());
  return shift_roots(roots, form.shift);
}

}  // namespace

std::optional<std::vector<Expression>> ferrari_rational_factorization(
    const DensePoly& coeffs, std::size_t trial_limit) {
  if (coeffs.size() != 5 || coeffs[4].is_zero()) return std::nullopt;
  std::vector<Rational> monic;
  for (const Rational& coeff : coeffs) {
    const auto value = canon_rat_div(coeff, coeffs.back());
    if (!value) return std::nullopt;
    monic.push_back(*value);
  }
  const DepressedQuartic form = depress_quartic(monic);
  if (form.q.is_zero()) return std::nullopt;   // bicadraticas seguem pelo ramo proprio
  // Resolvente classical: z³ + 2Pz² + (P²−4R)z − Q² = 0 (grau crescente).
  const DensePoly resolvent = {canon_rat_neg(sq(form.q)), canon_rat_sub(sq(form.p), fk(form.r, 4)),
                               fk(form.p, 2), Rational{1}};
  const RationalProbe probe = probe_rational_root(resolvent, {}, trial_limit);
  if (!probe.root) return std::nullopt;
  const Rational z0 = *probe.root;
  if (z0.is_negative() || z0.is_zero()) return std::nullopt;
  const auto s = detail::exact_sqrt(z0);
  if (!s) return std::nullopt;   // z0 nao-quadrado pede a extensao Q(√z0): gap declarado
  return ferrari_from_resolvent_root(form, *s);
}

// [SLD-03] Certificado de estrutura: sonda Ruffini exaustiva + argumento de grau (2-3) ou
// busca EXAUSTIVA de fatoração quadrática inteira (quártico, via Gauss). Nenhuma segunda
// verdade aritmética: tudo por probe_rational_root/deflate_by_root/divisor_candidates/exact_sqrt.
namespace {

// Escala um quártico racional para MÔNICO INTEIRO: F(s) = L⁴·p(s/L), L = lcm(dos denominadores).
// Por Gauss, as fatorações de p sobre Q correspondem às de F sobre Z com fatores mônicos inteiros.
// O ESCALA L viaja junto: as raizes de p se recuperam dos fatores inteiros escalados por L².
struct ScaledQuartic {
  std::vector<Rational> poly;   // F(s) mônico inteiro, grau crescente
  Integer scale;                // L
};

/**
 * @details Escala uma quártica racional para coeficientes inteiros monômios, usando o mmc dos denominadores como escala comum.
 * @param coeffs coeficientes da quártica
 * @return polinômio escalado para inteiros com sua escala.
 */
ScaledQuartic scale_quartic_to_integers(const DensePoly& coeffs) {
// REVIEW(defect)[likely]: normalize_monic can return nullopt (empty/zero poly), then *monic dereferences it; expected nullopt check.
  const auto monic = normalize_monic(coeffs);   // escalares nao alteram redutibilidade
  std::vector<Integer> denominators;
  for (const Rational& coeff : *monic) denominators.push_back(coeff.denominator());
  const Integer scale = detail::integer_lcm(denominators);
  std::vector<Rational> scaled(5);
  for (std::size_t index = 0; index < 5; ++index)
    scaled[index] = canon_rat_mul((*monic)[index],
                                  Rational(scale.pow(static_cast<unsigned>(4 - index))));
  return ScaledQuartic{scaled, scale};
}

// Testemunha da fatoração F=(s²+bs+c)(s²+ds+e) em Z[s] (Gauss): os quatro coeficientes
// INTEIROS que fecham as relações b+d=A; c+e+b·d=B; b·e+c·d=C; c·e=D0.
struct IntegerFactorPair {
  Rational b;
  Rational c;
  Rational d;   // A − b
  Rational e;   // D0 / c
};

/**
 * @details Testa um par de constantes (c, e = D₀/c) de uma fatoração inteira de uma quártica em duas quadráticas, resolvendo as relações de coeficientes em aritmética racional exata.
 * @param big coeficientes escalados da quártica
 * @param c constante do primeiro fator
 * @return par de fatores inteiros quando todas as relações fecham; nullopt caso contrário.
 */
std::optional<IntegerFactorPair> find_factor_pair(const std::vector<Rational>& big,
                                                 const Rational& c) {
  const Rational quad = big[3];
  const Rational lin = big[1];
  const auto e = canon_rat_div(big[0], c);
  if (!e || !e->is_integer()) return std::nullopt;
  const auto numerator = canon_rat_div(canon_rat_add(lin, canon_rat_neg(canon_rat_mul(quad, c))),
                                       canon_rat_add(*e, canon_rat_neg(c)));
  if (*e != c) {
    if (!numerator || !numerator->is_integer()) return std::nullopt;
    const Rational b = *numerator;
    const Rational d = canon_rat_add(quad, canon_rat_neg(b));
    const Rational sum = canon_rat_add(canon_rat_add(c, *e), canon_rat_mul(b, d));
    if (sum != big[2]) return std::nullopt;   // c + e + b·d = B fecha a ultima relacao
    return IntegerFactorPair{b, c, d, *e};
  }
  // e == c: exige C − A·c = 0 e b² − A·b + (B − 2c) = 0 com raiz INTEIRA.
  if (!canon_rat_add(lin, canon_rat_neg(canon_rat_mul(quad, c))).is_zero()) return std::nullopt;
  const Rational disc = canon_rat_add(
      canon_rat_mul(quad, quad),
      canon_rat_neg(canon_rat_mul(Rational{4},
          canon_rat_add(big[2], canon_rat_neg(canon_rat_mul(Rational{2}, c))))));
  const auto root = solver_detail::exact_sqrt(disc);
  if (!root.has_value() || !root->is_integer()) return std::nullopt;
  // disc ≡ A² (mod 4) ⇒ √disc ≡ A (mod 2) ⇒ b inteiro; a guarda de expansão revalida mesmo isso.
  const auto b_half = canon_rat_div(canon_rat_sub(quad, *root), Rational{2});
  if (!b_half) return std::nullopt;
  return IntegerFactorPair{*b_half, c, canon_rat_add(quad, canon_rat_neg(*b_half)), *e};
}

// Resultado da busca exaustiva: witness capturado OU prova de esgotamento sem testemunha.
// exhausted=false significa TETO alcancado (ausência por recurso, nunca lista truncada).
struct FactorSearch {
  std::optional<IntegerFactorPair> witness;
  bool exhausted = false;
};

/**
 * @details Busca exaustivamente uma fatoração de uma quártica em duas quadráticas inteiras, testando pares de divisores de |D₀| com teto de tentativas.
 * @param big coeficientes escalados da quártica
 * @param trial_limit teto de tentativas de sondagem
 * @return testemunha de fatoração quando encontrada, sinalizando se a busca foi exaustiva.
 */
FactorSearch search_quadratic_factor(const std::vector<Rational>& big,
                                    std::size_t trial_limit) {
  const auto candidates = divisor_candidates(big[0].numerator().abs(), trial_limit);
  if (!candidates) return FactorSearch{};
  FactorSearch result;
  result.exhausted = true;
  for (const Rational& magnitude : *candidates)
    for (const Rational& signed_value : {magnitude, canon_rat_neg(magnitude)})
      if (const auto pair = find_factor_pair(big, signed_value)) {
        result.witness = pair;
        return result;
      }
  return result;
}

}  // namespace

PolyStructure certify_polynomial_structure(const DensePoly& coeffs, std::size_t trial_limit) {
  DensePoly poly = coeffs;
  while (!poly.empty() && poly.back().is_zero()) poly.pop_back();
  if (poly.size() < 3 || poly.back().is_zero()) return PolyStructure::UnprovenAtThisDegree;
  bool found_rational_root = false;
  RationalTriedSet tried;
  while (poly.size() >= 3) {   // graus >= 2 ainda podem esconder fator linear
    const RationalProbe probe = probe_rational_root(poly, tried, trial_limit);
    if (!probe.root) {
      if (probe.capped) return PolyStructure::Capped;
      break;
    }
    const auto deflated = deflate_by_root(poly, *probe.root);
    if (!deflated) return PolyStructure::Capped;   // falha inesperada: ausencia, nunca palpite
    found_rational_root = true;
    tried.insert({*probe.root, *probe.root});
    poly = std::move(*deflated);
  }
  if (found_rational_root) return PolyStructure::HasRationalRoot;
  const long long degree = static_cast<long long>(poly.size()) - 1;
  if (degree <= 1) return PolyStructure::UnprovenAtThisDegree;   // constante/grau<2: sem claim
  if (degree <= 3) return PolyStructure::Irreducible;   // REDUTIVEL <=> tem raiz racional (grau)
  if (degree == 4) {
    const FactorSearch search =
        search_quadratic_factor(scale_quartic_to_integers(poly).poly, trial_limit);
    if (!search.exhausted) return PolyStructure::Capped;
    return search.witness ? PolyStructure::HasQuadraticFactor : PolyStructure::Irreducible;
  }
  return PolyStructure::UnprovenAtThisDegree;   // grau >= 5: sem provador barato sound (gap)
}

namespace {

/**
 * @details Verifica uma fatoração de quártica expandindo o produto (s² + bs + c)(s² + ds + e) e comparando coeficiente a coeficiente com a quártica original.
 * @param big coeficientes da quártica
 * @param f par de fatores a verificar
 * @return true somente quando a expansão reproduz todos os coeficientes.
 */
bool factor_product_matches(const std::vector<Rational>& big, const IntegerFactorPair& f) {
  const Rational bd = canon_rat_mul(f.b, f.d);
  const Rational cross = canon_rat_add(canon_rat_mul(f.b, f.e), canon_rat_mul(f.c, f.d));   // b·e + c·d
  const DensePoly product = {canon_rat_mul(f.c, f.e), cross,
                             canon_rat_add(canon_rat_add(f.c, f.e), bd),
                             canon_rat_add(f.b, f.d), Rational{1}};
  for (std::size_t index = 0; index < big.size(); ++index)
    if (product[index] != big[index]) return false;
  return true;
}

/**
 * @details Remove duplicatas estruturais de uma lista de raízes preservando a ordem de primeira aparição.
 * @param roots raízes a deduplicar
 * @return raízes únicas em ordem determinística.
 */
std::vector<Expression> unique_roots(std::vector<Expression> roots) {
  std::vector<Expression> out;
  for (Expression& root : roots)
    if (std::find(out.begin(), out.end(), root) == out.end()) out.push_back(root);
  return out;
}

// [GAP-AO/SHC-080] Captura do testemunho VERIFICADO: escala + busca exaustiva + guarda de
// expansão coeficiente-a-coefficiente. Extrator puro do corpo original de
// rational_quartic_factor_roots (DEC-63 ii: refactor-behavior-preservante — os dois consumidores
// passam pelo MESMO caminho, nada é recomputado nem reordenado aqui).
struct VerifiedQuarticWitness {
  ScaledQuartic scaled;
  IntegerFactorPair factors;
};

/**
 * @details Produz um testemunho de fatoração de quártica somente quando a busca encontra um par de fatores cuja expansão é verificada coeficiente a coeficiente.
 * @param coeffs coeficientes da quártica
 * @param trial_limit teto de tentativas de sondagem
 * @return testemunha verificada; nullopt para grau errado, irreducível ou teto atingido.
 */
std::optional<VerifiedQuarticWitness> verified_quartic_witness(
    const DensePoly& coeffs, std::size_t trial_limit) {
  if (coeffs.size() != 5 || coeffs[4].is_zero()) return std::nullopt;
  const ScaledQuartic scaled = scale_quartic_to_integers(coeffs);
  const FactorSearch search = search_quadratic_factor(scaled.poly, trial_limit);
  if (!search.witness || !factor_product_matches(scaled.poly, *search.witness))
    return std::nullopt;   // irredutível ou teto: ausência honesta, nunca palpite
  return VerifiedQuarticWitness{scaled, *search.witness};
}

}  // namespace

std::optional<std::vector<Expression>> rational_quartic_factor_roots(
    const DensePoly& coeffs, std::size_t trial_limit) {
  const auto witness = verified_quartic_witness(coeffs, trial_limit);
  if (!witness) return std::nullopt;
  // Gauss: F(s)=L⁴·p(s/L) ⇒ raizes de p são as de L²x²+(bL)x+c e L²x²+(dL)x+e (Bhaskara exata).
  const IntegerFactorPair& f = witness->factors;
  const Rational lead(witness->scaled.scale);
  const Rational quad_lead = canon_rat_mul(lead, lead);
  std::vector<Expression> roots = quadratic_roots(quad_lead, canon_rat_mul(f.b, lead), f.c);
  const std::vector<Expression> second =
      quadratic_roots(quad_lead, canon_rat_mul(f.d, lead), f.e);
  if (roots.empty() || second.empty()) return std::nullopt;   // Bhaskara falhou: não publicar parcial
  roots.insert(roots.end(), second.begin(), second.end());
  return unique_roots(std::move(roots));
}

std::optional<RationalQuarticFactorization> rational_quartic_q_factors(
    const DensePoly& coeffs, std::size_t trial_limit) {
  const auto witness = verified_quartic_witness(coeffs, trial_limit);
  if (!witness) return std::nullopt;
  // Gauss: p(x) = F(Lx)/L⁴ = (x²+(b/L)x+c/L²)·(x²+(d/L)x+e/L²) — fatoração mônica sobre Q.
  const IntegerFactorPair& f = witness->factors;
  const Rational lead(witness->scaled.scale);
  const Rational sq_lead = canon_rat_mul(lead, lead);
  auto monic_from = [&](const Rational& lin, const Rational& cst) {
    const auto gamma = canon_rat_div(cst, sq_lead);
    const auto beta = canon_rat_div(lin, lead);
    DensePoly poly(3);
    poly[0] = gamma.value_or(Rational{});
    poly[1] = beta.value_or(Rational{});
    poly[2] = Rational{1};
    return poly;
  };
  RationalQuarticFactorization out;
  out.first = monic_from(f.b, f.c);
  out.second = monic_from(f.d, f.e);
  return out;
}

Expression dense_to_expression(const DensePoly& coeffs, const Expression& var) {
  std::vector<Expression> terms;
  for (std::size_t index = 0; index < coeffs.size(); ++index) {
    if (coeffs[index].is_zero()) continue;
    if (index == 0) {
      terms.push_back(canon_rat_expr(coeffs[0]));
      continue;
    }
    const Expression power = index == 1 ? var : pow(var, static_cast<long long>(index));
    terms.push_back(make_mul({canon_rat_expr(coeffs[index]), power}));
  }
  if (terms.size() == 1) return terms.front();
  return make_add(std::move(terms));
}

}  // namespace solver_detail
}  // namespace symmath