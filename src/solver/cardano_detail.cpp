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

Rational rs(const Rational& a, const Rational& b) {
  return canon_rat_add(a, canon_rat_neg(b));
}

Rational rm(const Rational& a, const Rational& b) { return canon_rat_mul(a, b); }

// Produto por fracao fixa nao-nula (1/2, 3/8, ...): evita optionals onde o divisor é constante.
Rational fk(const Rational& a, long long numer, long long denom = 1) {
  return canon_rat_mul(a, Rational(numer, denom));
}

Rational sq(const Rational& a) { return rm(a, a); }
Rational cube(const Rational& a) { return rm(a, sq(a)); }

// Soma escalar sem ruido: amount zero devolve abase intacta (sem no Add espurio).
Expression add_scalar(const Expression& base, const Rational& amount) {
  if (amount.is_zero()) return base;
  return base + canon_rat_expr(amount);
}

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

// Raiz de cubo como Expressao: numeral quando exato, pow(_, 1/3) caso contrario.
Expression cube_root_expr(const Expression& value) {
  const auto exact = value.try_rational();
  if (exact) {
    const auto root = exact_cbrt(*exact);
    if (root) return canon_rat_expr(*root);
  }
  return make_pow(value, canon_rat_expr(Rational(1, 3)));
}

// Multiplicacao por escalar sem numeral espurio: coeficiente 1 devolve o proprio termo.
Expression scale_by(const Expression& coeff, const Expression& factor) {
  if (coeff == number(1)) return factor;
  return make_mul({coeff, factor});
}

// CLASSIFICA um termo aditivo em (parcela racional) ou (coef·√m com m racional ≥ 0).
// Retorna false em forma fora do padrão (o chamador então recusa — ausencia honesta).
bool classify_radical_term(const Expression& term, Rational& rational_part, Rational& radical_coeff,
                           Rational& radicand) {
  const auto value = detail::try_rational_entry(term);
  if (value) {
    rational_part = canon_rat_add(rational_part, *value);
    return true;
  }
  std::vector<Expression> factors;
  canon_flatten(term, NodeType::Mul, factors);
  Rational coeff{1};
  Expression inner;
  for (const Expression& factor : factors) {
    const auto coefficient = detail::try_rational_entry(factor);
    if (coefficient) coeff = canon_rat_mul(coeff, *coefficient);
    else if (inner.is_null()) inner = factor;
    else return false;
  }
  if (inner.type() != NodeType::Pow || ast_arg_count(inner) != 2) return false;
  const auto exponent = ast_arg_at(inner, 1).try_rational();
  const auto base = ast_arg_at(inner, 0).try_rational();
  if (!exponent || !base || *exponent != Rational(1, 2)) return false;
  if (!radicand.is_zero() && radicand != *base) return false;
  radicand = *base;
  radical_coeff = canon_rat_add(radical_coeff, coeff);
  return true;
}

// SIGNO EXATO de a + K·√m sobre Q (a, K, m racionais; m >= 0): o unico teste de sinais que o
// dominio Real precisa para filtrar raizes de bicadraticas sem fabricar nada. Formas fora do
// padrao devolvem nullopt — o chamador deve entao RECUSAR (ausencia honesta).
std::optional<int> decide_radical_sign(const Expression& expr) {
  Rational sum;
  Rational total_k;
  Rational radicand;
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  for (const Expression& term : terms.empty() ? std::vector<Expression>{expr} : terms)
    if (!classify_radical_term(term, sum, total_k, radicand)) return std::nullopt;
  if (!total_k.is_zero()) {
    const auto collapsed = detail::exact_sqrt(radicand);   // √m racional volta à forma pura
    if (collapsed) {
      sum = canon_rat_add(sum, canon_rat_mul(total_k, *collapsed));
      total_k = Rational{};
    } else if (radicand.is_negative()) {
      return std::nullopt;
    }
  }
  if (total_k.is_zero()) return sum.is_negative() ? -1 : (sum.is_zero() ? 0 : 1);
  // a + K√m com m nao-quadrado: sinal decide comparando a² contra K²m ( Integer exato).
  const Rational a_squared = sq(sum);
  const Rational kk_m = canon_rat_mul(sq(total_k), radicand);
  if (kk_m > a_squared) return total_k.is_negative() ? -1 : 1;
  if (kk_m < a_squared) return sum.is_negative() ? -1 : (sum.is_zero() ? 0 : 1);
  return 0;   // a² = K²m: soma é zero exato
}

Integer scaled_constant_local(const DensePoly& coeffs) {
  std::vector<Integer> denominators;
  for (const Rational& coeff : coeffs) denominators.push_back(coeff.denominator());
  const Integer scale = detail::integer_lcm(denominators);
  return coeffs[0].numerator() * (scale / coeffs[0].denominator());
}

// SHC-146: espelho do acima para o LÍDER — o teorema-das-raízes-rationais completo exige
// q|aₙ além de p|a₀; raizes p/q com q∤1 escapavam da sondagem antiga (medido: certify publicava
// Irreducible FALSO em (2x−1)(x²+1), S1-latente do ciclo-25). Zeros-de-cauda são pulados
// (defensivo); polinômio-inteiro-sem-lider-não-nulo dá 0 ⇒ divisor_candidates devolve lista-vazia
// e a sonda continua sem candidatos — mesma disciplina de ausência do caminho antigo.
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
                                  std::size_t trial_limit,
                                  std::optional<Rational> allow_repeat) {
  RationalProbe probe;
  const Rational zero;
  const auto already_tried = [&](const Rational& candidate) {
    return tried.count(candidate) && (!allow_repeat || candidate != *allow_repeat);
  };
  if (!poly.empty() && poly[0].is_zero() && !already_tried(zero)) {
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
        if (!already_tried(signed_candidate) &&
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
  form.p = rs(*big_c, fk(sq(*big_b), 1, 3));
  form.q = canon_rat_add(rs(*big_d, fk(rm(*big_b, *big_c), 1, 3)), fk(cube(*big_b), 2, 27));
  form.delta = canon_rat_neg(canon_rat_add(fk(cube(form.p), 4), fk(sq(form.q), 27)));
  return form;
}

CubicCase classify_cubic(const DepressedCubic& form) {
  if (form.delta.is_negative()) return CubicCase::OneRealRadical;
  if (form.delta.is_zero()) return CubicCase::MultipleRational;
  return CubicCase::ThreeRealTrig;
}

namespace {

// angulo_k = (1/3)arccos(arg) − 2πk/3 em arvore exata; k = 0 suprime o termo com pi.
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

// Termo cbrt de um lado da formula de Cardano; lado Zero contribui nada (ex.: x³−2 => ∛2+∛0).
void push_cube_side(std::vector<Expression>& terms, const Expression& side) {
  const auto value = side.try_rational();
  if (value && value->is_zero()) return;
  terms.push_back(cube_root_expr(side));
}

std::vector<Expression> cardano_terms(const DepressedCubic& form) {
  const Rational half_q_neg = canon_rat_neg(fk(form.q, 1, 2));
  const Rational disc = canon_rat_add(cube(fk(form.p, 1, 3)), sq(half_q_neg));
  std::vector<Expression> terms;
  const auto square = detail::exact_sqrt(disc);
  if (square) {
    push_cube_side(terms, canon_rat_expr(canon_rat_add(half_q_neg, *square)));
    push_cube_side(terms, canon_rat_expr(rs(half_q_neg, *square)));
    return terms;
  }
  const auto radical = signed_sqrt(Rational{1}, disc);   // disc > 0 neste ramo (delta < 0)
  if (!radical) return {};
  push_cube_side(terms, canon_rat_expr(half_q_neg) + *radical);
  push_cube_side(terms, canon_rat_expr(half_q_neg) - *radical);
  return terms;
}

}  // namespace

std::optional<Expression> cubic_one_real_root(const DepressedCubic& form) {
  std::vector<Expression> terms = cardano_terms(form);
  if (terms.empty()) return std::nullopt;
  const Expression single = terms.size() == 1 ? terms.front() : make_add(std::move(terms));
  return add_scalar(single, canon_rat_neg(form.shift));
}

std::vector<Expression> cubic_multiple_roots(const DepressedCubic& form) {
  if (form.p.is_zero() && form.q.is_zero())   // t³ == 0: raiz tripla em x = −shift
    return {canon_rat_expr(canon_rat_neg(form.shift))};
  const auto simple_t = canon_rat_div(fk(form.q, 3), form.p);
  const auto double_t = canon_rat_div(canon_rat_neg(fk(form.q, 3)), fk(form.p, 2));
  if (!simple_t || !double_t) return {};
  std::vector<Rational> values;
  for (const Rational& t : {*simple_t, *double_t}) values.push_back(rs(t, form.shift));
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

// Par ±i√|radicando| no formato preservado com frente-D: coeficiente 1 vira `i` direto,
// siqua mul(k, i) — mesmo padrao do quadratic_roots em solve_detail.cpp.
void append_imaginary_pair(std::vector<Expression>& out, const Rational& magnitude_radicand) {
  const auto magnitude = signed_sqrt(Rational{1}, magnitude_radicand);
  if (!magnitude) return;
  // Slot im = COEFICIENTE REAL canônico (contrato complex.hpp; gr-X01 cross-domain — i dentro do
  // par produzia '0+ii' e |z| falso; mesmo fix do quadratic_roots em solve_detail.cpp).
  const Expression neg_magnitude = magnitude->type() == NodeType::Rational
                                       ? canon_rat_expr(canon_rat_neg(magnitude->rational_value()))
                                       : -(*magnitude);
  out.push_back(complex_number(number(0), *magnitude));
  out.push_back(complex_number(number(0), neg_magnitude));
}

// Uma raiz y da resolvente em x²: devolve os dois x correspondentes. Racional negativo vira
// par imaginario puro (filtrado em real_only); nao-racional segue como sqrt(x²)=±√y formal.
void append_y_roots(std::vector<Expression>& out, const Expression& y, bool real_only,
                    bool* sign_unknown) {
  const auto rational_y = detail::try_rational_entry(y);
  if (!rational_y) {
    const auto sign = decide_radical_sign(y);
    if (!sign) { *sign_unknown = true; return; }
    if (real_only && *sign < 0) return;
    out.push_back(sqrt(y));
    out.push_back(-sqrt(y));
    return;
  }
  const Rational value = *rational_y;
  if (value.is_zero()) {
    out.push_back(number(0));
    return;
  }
  if (value.is_negative()) {
    if (!real_only) append_imaginary_pair(out, canon_rat_neg(value));
    return;
  }
  const auto root = detail::exact_sqrt(value);
  if (root) {
    out.push_back(canon_rat_expr(*root));
    out.push_back(canon_rat_expr(canon_rat_neg(*root)));
    return;
  }
  const auto radical = signed_sqrt(Rational{1}, value);
  if (!radical) return;
  out.push_back(*radical);
  out.push_back(-*radical);
}

}  // namespace

std::optional<std::vector<Expression>> even_quartic_roots(const DensePoly& coeffs,
                                                          bool real_only) {
  if (!is_even_quartic(coeffs)) return std::nullopt;
  const auto y_roots = quadratic_roots(coeffs[4], coeffs[2], coeffs[0]);
  for (const Expression& y : y_roots)
    if (is_complex_number(y))
      return std::nullopt;   // y complexo: fechamento exige radicais complexos — gap honesto
  std::vector<Expression> out;
  bool sign_unknown = false;
  for (const Expression& y : y_roots) append_y_roots(out, y, real_only, &sign_unknown);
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

// Deprime e moniza simultaneamente: x⁴+A3x³+A2x²+A1x+A0 (monic) -> t⁴+Pt²+Qt+R via x = t+A3/4·(−1).
DepressedQuartic depress_quartic(const std::vector<Rational>& monic) {
  const Rational& a3 = monic[3];
  const Rational& a2 = monic[2];
  const Rational& a1 = monic[1];
  DepressedQuartic form;
  form.shift = fk(a3, 1, 4);
  form.p = rs(a2, fk(sq(a3), 3, 8));
  form.q = canon_rat_add(rs(a1, fk(rm(a2, a3), 1, 2)), fk(cube(a3), 1, 8));
  form.r = canon_rat_add(canon_rat_add(rs(monic[0], fk(rm(a1, a3), 1, 4)),
                                       fk(rm(a2, sq(a3)), 1, 16)),
                         canon_rat_neg(fk(sq(sq(a3)), 3, 256)));
  return form;
}

bool valid_factorization(const DepressedQuartic& form, const Rational& u, const Rational& v) {
  return canon_rat_mul(u, v) == form.r;   // uv = R fecha a ultima relacao de Ferrari
}

std::vector<Expression> shift_roots(const std::vector<Expression>& roots, const Rational& shift) {
  std::vector<Expression> shifted;
  for (const Expression& root : roots)
    shifted.push_back(add_scalar(root, canon_rat_neg(shift)));
  shifted.erase(std::unique(shifted.begin(), shifted.end()), shifted.end());
  return shifted;
}

// Com z0 quadrada: s=√z0 racional; (t²+st+u)(t²−st+v) com u+v=P+z0, s(v−u)=Q, uv=R.
std::optional<std::vector<Expression>> ferrari_from_resolvent_root(const DepressedQuartic& form,
                                                                  const Rational& s) {
  const auto half_q_over_s = canon_rat_div(form.q, s);
  if (!half_q_over_s) return std::nullopt;
  const Rational usum = canon_rat_add(form.p, sq(s));
  const Rational u = rs(fk(usum, 1, 2), fk(*half_q_over_s, 1, 2));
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
  const DensePoly resolvent = {canon_rat_neg(sq(form.q)), rs(sq(form.p), fk(form.r, 4)),
                               fk(form.p, 2), Rational{1}};
  // Um único probe devolve a PRIMEIRA candidata em ordem de divisores, não a primeira
  // ÚTIL (positiva e quadrada): resolvente (z-2)²(z-4) batia em z0=2 (não-quadrado) e
  // abandonava z0=4, que fecha a fatoração. Varre as racionais com tried-set, aceitando
  // a primeira positiva e quadrada; sem nenhuma, ausência honesta (gap declarado).
  solver_detail::RationalTriedSet tried;
  while (true) {
    const RationalProbe probe = probe_rational_root(resolvent, tried, trial_limit);
    if (!probe.root) return std::nullopt;
    tried.insert({*probe.root, *probe.root});
    const Rational z0 = *probe.root;
    if (z0.is_negative() || z0.is_zero()) continue;
    const auto s = detail::exact_sqrt(z0);
    if (!s) continue;   // z0 nao-quadrado pede a extensao Q(√z0): tenta a próxima raiz
    return ferrari_from_resolvent_root(form, *s);
  }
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

ScaledQuartic scale_quartic_to_integers(const DensePoly& coeffs) {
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

// Teste do par de constantes (c, e=D0/c) na fatoração F=(s²+bs+c)(s²+ds+e):
// d=A−b; b(e−c)=C−A·c; c+e+b·d=B. Todos os candidatos são INTEIROS (Gauss). Captura o
// testemunho quando todas as relações fecham em aritmética racional EXATA.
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
  const auto root = exact_sqrt(disc);
  if (!root.has_value() || !root->is_integer()) return std::nullopt;
  // disc ≡ A² (mod 4) ⇒ √disc ≡ A (mod 2) ⇒ b inteiro; a guarda de expansão revalida mesmo isso.
  const auto b_half = canon_rat_div(rs(quad, *root), Rational{2});
  if (!b_half) return std::nullopt;
  return IntegerFactorPair{*b_half, c, canon_rat_add(quad, canon_rat_neg(*b_half)), *e};
}

// Resultado da busca exaustiva: witness capturado OU prova de esgotamento sem testemunha.
// exhausted=false significa TETO alcancado (ausência por recurso, nunca lista truncada).
struct FactorSearch {
  std::optional<IntegerFactorPair> witness;
  bool exhausted = false;
};

// Busca exaustiva sobre pares (c, D0/c) de divisores inteiros de |D0|.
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

// Guarda de expansão: o produto (s²+bs+c)(s²+ds+e) deve reproduzir F coeficiente-a-coeficiente.
// Testemunho jamais publicado sem verificação — falso-positivo da busca fica inalcançável.
bool factor_product_matches(const std::vector<Rational>& big, const IntegerFactorPair& f) {
  const Rational bd = rm(f.b, f.d);
  const Rational cross = canon_rat_add(rm(f.b, f.e), rm(f.c, f.d));   // b·e + c·d
  const DensePoly product = {rm(f.c, f.e), cross,
                             canon_rat_add(canon_rat_add(f.c, f.e), bd),
                             canon_rat_add(f.b, f.d), Rational{1}};
  for (std::size_t index = 0; index < big.size(); ++index)
    if (product[index] != big[index]) return false;
  return true;
}

// Dedup estrutural determinístico (ordem de primeira aparição preservada).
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