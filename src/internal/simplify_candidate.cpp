// simplify_candidate.cpp — ver simplify_candidate.hpp.
#include "internal/simplify_candidate.hpp"

#include <algorithm>
#include <climits>
#include <functional>
#include <string>
#include <utility>

#include "internal/ast_args.hpp"
#include "symmath/core/symbol.hpp"  // Symbol: comparação de nomes sem std::string
#include "internal/complex_rules.hpp"
#include "internal/hold_scope.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/special_values.hpp"
#include "internal/conditional_rules.hpp"
#include "internal/exp_rules.hpp"
#include "internal/node_build.hpp"
#include "internal/power_rules.hpp"
#include "internal/square_collapse.hpp"
#include "internal/gauss_rat.hpp"      // gauss_of: leitura de literais em Q(i) (Add/Mul/Complex/I)
#include "internal/sqrt_detail.hpp"     // detail::exact_sqrt — raiz racional perfeita (dono único)

#include "symmath/algebra/complex.hpp"  // complex_abs: |re+im·I| = sqrt(re²+im²) em Q(i)
#include "symmath/algebra/expand.hpp"
#include "symmath/engine/patterns.hpp"  // [L-FLAT] match_flat: candidato achatado AC (Add/Mul)
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/gaussian_value.hpp"  // fachada Q(i): gaussian_pow_signed / gaussian_mul / gaussian_add

namespace symmath {
namespace {


// flatten_add: versão única em poly_canon.hpp (via exp_rules.hpp).

// --- Dobra de literais gaussianos em Q(i) ---
// Literais (re, im) racionais como Add/Mul de termos racionais e I (ex.: 3+4*I)
// ou Complex(re, im): a aritmetica vive na fachada GaussianValue (gaussian_mul/add/
// pow_signed sobre canon_rat_*); aqui so a leitura (gauss_of, dono unico) e a
// renderizacao canonica, espelhando canonical_c de src/algebra/complex.cpp:
// im==0 colapsa para Rational, (0, +-1) vira +-I, o restante vira Complex(re, im).
// Chamada sobre o no ja reconstruido com filhos dobrados (bottom-up): um
// Pow(gauss, -1) filho ja virou Complex antes do Mul pai, logo a divisao
// (Mul(a, Pow(b,-1))) racionaliza por composicao, sem no Div proprio.
Expression gaussian_literal_expr(const GaussianValue& value) {
  const Rational& re = value.real_part();
  const Rational& im = value.imaginary_part();
  if (im.is_zero()) return canon_rat_expr(re);
  if (re.is_zero() && im == Rational{1}) return imaginary_unit();
  if (re.is_zero() && im == Rational{-1}) return make_mul({number(-1), imaginary_unit()});
  return complex_number(canon_rat_expr(re), canon_rat_expr(im));
}

std::optional<GaussianValue> gaussian_literal_of(const Expression& expr) {
  const auto pair = gauss_of(expr);
  if (!pair) return std::nullopt;
  return gaussian_value(pair->first, pair->second);
}

bool is_gaussian_unit_base(const GaussianValue& value) {
  const Rational& re = value.real_part();
  const Rational& im = value.imaginary_part();
  if (!im.is_zero()) return re.is_zero() && (im == Rational{1} || im == Rational{-1});
  return re == Rational{1} || re == Rational{-1};
}

long long integer_mod_4(const Integer& value) {
  Integer residue = value % Integer{4};
  if (residue.is_negative()) residue = residue + Integer{4};
  return residue.to_long_long();  // 0..3
}

// Pow(literal gaussiano, inteiro) via GaussianValue. Expoente zero -> 1 so com base
// nao-nula (0^0 intacto, DEC-13). Bases unitarias (+-1, +-I) reduzem o expoente mod 4
// sobre o Integer bruto: expoentes acima de 2^53/2^63 nunca viram long long nem iteram.
// Demais bases: |expoente| <= 4096 (teto de complex_expand) e gaussian_pow_signed
// (potencia binaria, depois reciproca por conjugado/norma para expoente negativo:
// (a+bi)^(-1) = (a-bi)/(a^2+b^2)). Base zero com expoente negativo e ausencia
// (gaussian_pow_signed -> nullopt), nunca inf/NaN.
std::optional<Expression> gaussian_pow_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(base) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(base, 1).try_rational();
  if (!exponent || !exponent->is_integer()) return std::nullopt;
  const auto value = gaussian_literal_of(ast_arg_at(base, 0));
  if (!value) return std::nullopt;
  if (exponent->is_zero()) {
    if (value->is_zero()) return std::nullopt;  // DEC-13: 0^0 permanece intacto
    return number(1);
  }
  if (is_gaussian_unit_base(*value)) {
    const auto powered = gaussian_pow_signed(*value, integer_mod_4(exponent->numerator()));
    return powered ? std::optional<Expression>{gaussian_literal_expr(*powered)} : std::nullopt;
  }
  const Integer& count = exponent->numerator();
  if (!count.fits_long_long() || count > Integer{4096} || count < Integer{-4096})
    return std::nullopt;
  const auto powered = gaussian_pow_signed(*value, count.to_long_long());
  if (!powered) return std::nullopt;  // 0^negativo: ausencia (DEC-13), sem inf/NaN
  return gaussian_literal_expr(*powered);
}

// Mul de fatores gaussianos literais (produto em Q(i)). Produto puramente racional
// fica de fora: a dobra racional existente (fold_product/collect_canonical) e a dona;
// aqui exige-se um fator com parte imaginaria nao-nula.
std::optional<Expression> gaussian_mul_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(base) == 0)
    return std::nullopt;
  GaussianValue product = gaussian_value(Rational{1}, Rational{});
  bool any_imaginary = false;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
    const auto factor = gaussian_literal_of(ast_arg_at(base, i));
    if (!factor) return std::nullopt;
    any_imaginary = any_imaginary || !factor->imaginary_part().is_zero();
    product = gaussian_mul(product, *factor);
  }
  if (!any_imaginary) return std::nullopt;
  return gaussian_literal_expr(product);
}

// Add de literais ja canonicos: Rational e Complex de partes racionais. Restrita a
// termos Rational/Complex: Add(3, 4*I) (forma Add/Mul do literal) nao e re-renderizado
// aqui -- gauss_of o le direto em Pow/Mul. Fecha a composicao de Pow(-1) ja dobrados,
// ex.: (1+I)^(-2) - (1-I)^(-2) -> Complex + Complex.
std::optional<Expression> gaussian_add_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(base) < 2)
    return std::nullopt;
  std::optional<GaussianValue> sum;
  bool any_complex = false;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
    const Expression& term = ast_arg_at(base, i);
    if (!term.try_rational() && term.type() != identity_of(NumericNodeType::Complex))
      return std::nullopt;
    const auto value = gaussian_literal_of(term);
    if (!value) return std::nullopt;
    if (term.type() == identity_of(NumericNodeType::Complex)) any_complex = true;
    sum = sum ? std::optional<GaussianValue>{gaussian_add(*sum, *value)} : value;
  }
  if (!any_complex || !sum) return std::nullopt;
  return gaussian_literal_expr(*sum);
}

// --- Racionalizacao por conjugado de gaussiano simbolico (1/(u + I*v)) ---
// Residual apos as dobras de literais em Q(i) acima (gaussian_pow_candidate lida
// com Add/Mul de partes racionais via gauss_of): base Add com exatamente um termo
// imaginario (I, ou Mul com exatamente um fator I; demais fatores sao v) e os
// demais termos livres de I, Conj e Complex (partes puramente reais, simbolicas
// ou literais). Resultado: Mul(Add(u, Mul(-1, I, v)), Pow(Add(Pow(u,2), Pow(v,2)), -1)),
// i.e. (u - I*v)/(u^2 + v^2) na representacao Mul(num, Pow(den, -1)) desta base.
// Guardas: expoente -1 exato; u/v sem extended; recusa quando u e v sao ambos
// zero racional (u^2+v^2 provadamente zero -- DEC-13 adjacente: sem inf/NaN).
// Zero num so lado colapsa o termo correspondente (u=0 -> so -I*v; v=0 -> so u;
// denominador fica so com o quadrado nao-nulo; v=1 -> quadrado 1, sem Pow(1,2)).
// Despachada por ultimo em gaussian_literal_candidate, logo 2+3*I etc. seguem pela
// dobra literal (Complex) e nao chegam aqui.
bool contains_imaginary_marker(const Expression& expr) {
  if (is_constant_named(expr, "I")) return true;
  if (expr.type() == identity_of(NumericNodeType::Complex)) return true;
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Conj)
    return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_imaginary_marker(ast_arg_at(expr, i))) return true;
  return false;
}

bool contains_extended_marker(const Expression& expr) {
  if (is_extended(expr)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_extended_marker(ast_arg_at(expr, i))) return true;
  return false;
}

// Extrai v de um termo imaginario: I (v=1) ou Mul com exatamente um fator I,
// cujos demais fatores formam v (na ordem original) e nao carregam marcador
// imaginario nem extended. Multiplicidade de I != 1 (ex.: I*I) recusa.
bool imaginary_term_v(const Expression& term, Expression& v) {
  if (is_constant_named(term, "I")) {
    v = number(1);
    return true;
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(term) == 0)
    return false;
  std::vector<Expression> rest;
  std::size_t i_count = 0;
  for (std::size_t i = 0; i < ast_arg_count(term); ++i) {
    const Expression factor = ast_arg_at(term, i);
    if (is_constant_named(factor, "I")) {
      ++i_count;
    } else {
      rest.push_back(factor);
    }
  }
  if (i_count != 1) return false;
  for (const Expression& factor : rest)
    if (contains_imaginary_marker(factor) || contains_extended_marker(factor)) return false;
  if (rest.empty()) {
    v = number(1);
  } else if (rest.size() == 1) {
    v = rest.front();
  } else {
    v = make_mul(rest);
  }
  return true;
}

bool is_zero_rational(const Expression& expr) {
  const auto lit = expr.try_rational();
  return lit && lit->is_zero();
}

Expression square_expr(const Expression& expr) {
  const auto lit = expr.try_rational();
  if (lit && lit->is_one()) return number(1);
  return make_pow(expr, number(2));
}

Expression conjugate_imaginary_term(const Expression& v) {
  if (const auto lit = v.try_rational(); lit && lit->is_one())
    return make_mul({number(-1), imaginary_unit()});
  std::vector<Expression> factors{number(-1), imaginary_unit()};
  if (v.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t i = 0; i < ast_arg_count(v); ++i) factors.push_back(ast_arg_at(v, i));
  } else {
    factors.push_back(v);
  }
  return make_mul(factors);
}

std::optional<Expression> gaussian_conjugate_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(base) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(base, 1).try_rational();
  if (!exponent || *exponent != Rational{-1}) return std::nullopt;
  const Expression& denominator = ast_arg_at(base, 0);
  if (denominator.type() != identity_of(AlgebraicNodeType::Add) ||
      ast_arg_count(denominator) < 2)
    return std::nullopt;
  std::vector<Expression> real_terms;
  std::optional<Expression> imaginary_v;
  for (std::size_t i = 0; i < ast_arg_count(denominator); ++i) {
    const Expression term = ast_arg_at(denominator, i);
    // Filho Mul(3, I) ja dobra para Complex(0, 3) antes do Pow: termo puramente
    // imaginario racional (re=0, im!=0) entra como v racional; Complex com re!=0
    // ou im=0 fica fora deste escopo (recusa).
    if (term.type() == identity_of(NumericNodeType::Complex) && ast_arg_count(term) == 2) {
      const auto re = ast_arg_at(term, 0).try_rational();
      const auto im = ast_arg_at(term, 1).try_rational();
      if (re && im && re->is_zero() && !im->is_zero() && !imaginary_v.has_value()) {
        imaginary_v = canon_rat_expr(*im);
        continue;
      }
      return std::nullopt;
    }
    if (!contains_imaginary_marker(term)) {
      if (contains_extended_marker(term)) return std::nullopt;
      real_terms.push_back(term);
      continue;
    }
    Expression v;
    if (!imaginary_term_v(term, v) || imaginary_v.has_value()) return std::nullopt;
    imaginary_v = v;
  }
  if (!imaginary_v || real_terms.empty()) return std::nullopt;
  const Expression u = real_terms.size() == 1 ? real_terms.front() : make_add(real_terms);
  const Expression& v = *imaginary_v;
  if (u.is_null() || v.is_null() || contains_extended_marker(u) ||
      contains_extended_marker(v))
    return std::nullopt;
  if (is_zero_rational(u) && is_zero_rational(v)) return std::nullopt;  // DEC-13: sem inf
  const Expression denominator_squared =
      is_zero_rational(u) ? square_expr(v)
                          : is_zero_rational(v) ? square_expr(u)
                                                : make_add({square_expr(u), square_expr(v)});
  const Expression numerator =
      is_zero_rational(v) ? u
                          : is_zero_rational(u) ? conjugate_imaginary_term(v)
                                                : make_add({u, conjugate_imaginary_term(v)});
  return make_mul({numerator, make_pow(denominator_squared, number(-1))});
}

// --- Raiz principal de literal gaussiano (Pow(z, 1/2)) e potencias de unidade ---
// Criterio de exatidao de (a), limitado e verificado por quadratura: z = a + b*I,
// a,b em Q, z != 0. Com s = |z| = sqrt(a^2+b^2), a raiz principal e u + v*I com
// u = sqrt((s+a)/2) >= 0 e v = sign(b)*sqrt((s-a)/2) (para b = 0 e a < 0, v >= 0
// e a escolha principal). Publica-se so quando s tem forma racional ou um unico
// radical quadratico livre de quadrados: a^2+b^2 = t^2*d com t em Q>=0 e d inteiro
// quadrado-livre, provado por decomposicao de quadrados de M = num*den <= 10^12
// (teto: trial division ate sqrt(M) <= 10^6); fora do teto, ausencia honesta.
// A candidata e verificada por quadratura em Q(sqrt(d)): u^2 e v^2 sao pares (alpha,beta)
// para alpha+beta*sqrt(d); exige-se u^2-v^2 = a, u^2+v^2 = s e u^2*v^2 = b^2/4,
// com u^2,v^2 >= 0. Para s racional, u^2,v^2 sao racionais e u,v deninham via
// rational_sqrt_expr. Para s surdo, u,v ficam como Pow((s+-a)/2, 1/2) aninhados
// sobre o unico sqrt(d) (forma de cardano_detail::append_complex_y_roots).
// b = 0 fica restrito a raiz racional perfeita: o denest de reais nao e escopo
// desta dobra. (c) Potencias de unidade: so base em {1,-1,I,-I} (Log principal
// da tabela C-F14: log(-1)=I*pi, log(+/-I)=+/-I*pi/2) e expoente gaussiano de
// modulo 1 (a^2+b^2=1); fecha-se so se cos/sin de q*pi fecham em
// pi_special_value_rule - a mesma tabela de exp_imaginary_pi_mul_value.
// Angulo fora das marcas (ex.: expoente 3/5+4/5*I, modulo 1 sem argumento
// multiplo racional de pi) fica intacto, sem adivinhacao.
struct SquarefreeDecomp {
  Rational t;
  long long d;
};

std::optional<SquarefreeDecomp> squarefree_decomp_positive(const Rational& value) {
  if (value.sign() <= 0) return std::nullopt;
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    return std::nullopt;
  const long long num = value.numerator().to_long_long();
  const long long den = value.denominator().to_long_long();
  if (num <= 0 || den <= 0 || num > LLONG_MAX / den) return std::nullopt;
  const long long product = num * den;
  if (product > 1000000000000LL) return std::nullopt;
  long long square_part = 1;
  long long kernel = 1;
  long long rest = product;
  for (long long trial = 2; trial * trial <= rest; ++trial) {
    int exponent = 0;
    while (rest % trial == 0) { rest /= trial; ++exponent; }
    if (exponent % 2 != 0) kernel *= trial;
    for (int i = 0; i < exponent / 2; ++i) square_part *= trial;
  }
  if (rest > 1) kernel *= rest;
  return SquarefreeDecomp{Rational(square_part, den), kernel};
}

Expression rational_sqrt_expr(const Rational& value) {
  if (const auto root = detail::exact_sqrt(value)) return canon_rat_expr(*root);
  if (const auto decomp = squarefree_decomp_positive(value)) {
    if (decomp->d > 1) {
      const Expression root = make_pow(canon_rat_expr(Rational(decomp->d)), rational(1, 2));
      return decomp->t.is_one() ? root : make_mul({canon_rat_expr(decomp->t), root});
    }
  }
  return make_pow(canon_rat_expr(value), rational(1, 2));
}

bool rational_eq(const Expression& expr, const Rational& value) {
  const auto lit = expr.try_rational();
  return lit && *lit == value;
}

Expression pi_multiple_expr(const Rational& coeff) {
  if (coeff.is_one()) return constant("pi");
  if (coeff == Rational{-1}) return make_mul({number(-1), constant("pi")});
  return make_mul({canon_rat_expr(coeff), constant("pi")});
}

std::optional<Expression> gaussian_sqrt_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(base) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(base, 1).try_rational();
  if (!exponent || *exponent != Rational{1, 2}) return std::nullopt;
  const auto value = gaussian_literal_of(ast_arg_at(base, 0));
  if (!value) return std::nullopt;
  const Rational& a = value->real_part();
  const Rational& b = value->imaginary_part();
  if (value->is_zero()) return number(0);
  if (b.is_zero()) {
    if (a.sign() >= 0) {
      if (const auto root = detail::exact_sqrt(a)) return canon_rat_expr(*root);
      return std::nullopt;
    }
    if (const auto root = detail::exact_sqrt(canon_rat_neg(a)))
      return gaussian_literal_expr(gaussian_value(Rational{}, *root));
    return std::nullopt;
  }
  const Rational norm_sq = canon_rat_add(canon_rat_mul(a, a), canon_rat_mul(b, b));
  const auto decomp = squarefree_decomp_positive(norm_sq);
  if (!decomp) return std::nullopt;
  const Rational& t = decomp->t;
  const long long d = decomp->d;
  std::pair<Rational, Rational> u2_pair, v2_pair, s_pair;
  if (d == 1) {
    const auto u2 = canon_rat_div(canon_rat_add(t, a), Rational{2});
    const auto v2 = canon_rat_div(canon_rat_sub(t, a), Rational{2});
    if (!u2 || !v2) return std::nullopt;
    u2_pair = {*u2, Rational{}};
    v2_pair = {*v2, Rational{}};
    s_pair = {t, Rational{}};
  } else {
    u2_pair = {canon_rat_mul(a, Rational(1, 2)), canon_rat_mul(t, Rational(1, 2))};
    v2_pair = {canon_rat_neg(u2_pair.first), u2_pair.second};
    s_pair = {Rational{}, t};
  }
  if (canon_rat_sub(u2_pair.first, v2_pair.first) != a ||
      !canon_rat_sub(u2_pair.second, v2_pair.second).is_zero())
    return std::nullopt;
  if (canon_rat_add(u2_pair.first, v2_pair.first) != s_pair.first ||
      canon_rat_add(u2_pair.second, v2_pair.second) != s_pair.second)
    return std::nullopt;
  const Rational prod_alpha = canon_rat_add(
      canon_rat_mul(u2_pair.first, v2_pair.first),
      canon_rat_mul(canon_rat_mul(u2_pair.second, v2_pair.second), Rational(d)));
  const Rational prod_beta = canon_rat_add(canon_rat_mul(u2_pair.first, v2_pair.second),
                                           canon_rat_mul(u2_pair.second, v2_pair.first));
  const Rational half_b = canon_rat_mul(b, Rational(1, 2));
  if (!prod_beta.is_zero() || prod_alpha != canon_rat_mul(half_b, half_b)) return std::nullopt;
  auto pair_nonnegative = [&](const std::pair<Rational, Rational>& pair) {
    if (pair.second.sign() < 0) return false;
    if (pair.first.sign() >= 0) return true;
    return canon_rat_mul(pair.first, pair.first) <=
           canon_rat_mul(canon_rat_mul(pair.second, pair.second), Rational(d));
  };
  if (!pair_nonnegative(u2_pair) || !pair_nonnegative(v2_pair)) return std::nullopt;
  if (d == 1) {
    const Expression u_expr = rational_sqrt_expr(u2_pair.first);
    Expression v_expr = rational_sqrt_expr(v2_pair.first);
    if (b.is_negative()) v_expr = make_mul({number(-1), v_expr});
    const auto u_lit = u_expr.try_rational();
    const auto v_lit = v_expr.try_rational();
    if (u_lit && v_lit) return gaussian_literal_expr(gaussian_value(*u_lit, *v_lit));
    if (rational_eq(v_expr, Rational{})) return u_expr;
    return complex_number(u_expr, v_expr);
  }
  Expression s_expr;
  const Expression root_d = make_pow(canon_rat_expr(Rational(d)), rational(1, 2));
  s_expr = t.is_one() ? root_d : make_mul({canon_rat_expr(t), root_d});
  auto half_of_sum = [&](const Rational& shift) {
    if (shift.is_zero()) return make_mul({s_expr, canon_rat_expr(Rational(1, 2))});
    return make_mul({make_add({s_expr, canon_rat_expr(shift)}),
                     canon_rat_expr(Rational(1, 2))});
  };
  const Expression u_expr = make_pow(half_of_sum(a), rational(1, 2));
  const Expression v_mag_expr = make_pow(half_of_sum(canon_rat_neg(a)), rational(1, 2));
  const Expression v_expr = b.is_negative() ? make_mul({number(-1), v_mag_expr}) : v_mag_expr;
  return complex_number(u_expr, v_expr);
}

std::optional<Expression> gaussian_unit_power_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(base) != 2)
    return std::nullopt;
  const auto base_value = gaussian_literal_of(ast_arg_at(base, 0));
  const auto exp_value = gaussian_literal_of(ast_arg_at(base, 1));
  if (!base_value || !exp_value) return std::nullopt;
  Rational theta;
  bool is_unit = false;
  const Rational& bre = base_value->real_part();
  const Rational& bim = base_value->imaginary_part();
  if (bre == Rational(1) && bim.is_zero()) { theta = Rational{}; is_unit = true; }
  else if (bre == Rational{-1} && bim.is_zero()) { theta = Rational{1}; is_unit = true; }
  else if (bre.is_zero() && bim == Rational(1)) { theta = Rational(1, 2); is_unit = true; }
  else if (bre.is_zero() && bim == Rational{-1}) { theta = Rational(-1, 2); is_unit = true; }
  if (!is_unit) return std::nullopt;
  if (theta.is_zero()) return number(1);
  const Rational& a = exp_value->real_part();
  const Rational& b = exp_value->imaginary_part();
  if (canon_rat_add(canon_rat_mul(a, a), canon_rat_mul(b, b)) != Rational(1)) return std::nullopt;
  const Rational q = canon_rat_mul(a, theta);
  const Rational r = canon_rat_neg(canon_rat_mul(b, theta));
  Expression cos_val, sin_val;
  if (q.is_zero()) {
    cos_val = number(1);
    sin_val = number(0);
  } else {
    const Expression angle = pi_multiple_expr(q);
    const auto cos_hit = pi_special_value_rule(make_fn(FnKind::Cos, {angle}));
    const auto sin_hit = pi_special_value_rule(make_fn(FnKind::Sin, {angle}));
    if (!cos_hit || !sin_hit) return std::nullopt;
    cos_val = *cos_hit;
    sin_val = *sin_hit;
  }
  Expression trig;
  if (rational_eq(sin_val, Rational{}) && rational_eq(cos_val, Rational(1))) {
    trig = number(1);
  } else if (rational_eq(sin_val, Rational{}) && rational_eq(cos_val, Rational{-1})) {
    trig = number(-1);
  } else if (rational_eq(cos_val, Rational{}) && rational_eq(sin_val, Rational(1))) {
    trig = imaginary_unit();
  } else if (rational_eq(cos_val, Rational{}) && rational_eq(sin_val, Rational{-1})) {
    trig = make_mul({number(-1), imaginary_unit()});
  } else {
    std::vector<Expression> terms;
    if (!rational_eq(cos_val, Rational{})) terms.push_back(cos_val);
    if (!rational_eq(sin_val, Rational{})) terms.push_back(make_mul({sin_val, imaginary_unit()}));
    if (terms.empty()) return std::nullopt;
    trig = terms.size() == 1 ? terms.front() : make_add(terms);
  }
  if (r.is_zero()) return trig;
  const Expression exp_expr = make_fn(FnKind::Exp, {pi_multiple_expr(r)});
  if (trig == number(1)) return exp_expr;
  if (trig == number(-1)) return make_mul({number(-1), exp_expr});
  if (trig == imaginary_unit()) return make_mul({imaginary_unit(), exp_expr});
  if (trig == make_mul({number(-1), imaginary_unit()}))
    return make_mul({number(-1), imaginary_unit(), exp_expr});
  return make_mul({exp_expr, trig});
}

// Quadrado de uma forma aninhada de gaussian_sqrt_candidate: Mul de dois
// Complex(u,v) identicos com u,v = Pow((s+-a)/2, 1/2) sobre o unico sqrt(d).
// Reconhece a forma, re-verifica u^2,v^2 em Q(sqrt(d)) (mesmas equacoes de
// gaussian_sqrt_candidate) e devolve a+bi. Sem a forma exata, ausencia.
bool parse_half_sum_sqrt(const Expression& expr, Rational& shift, Rational& s_t,
                         long long& s_d) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2)
    return false;
  const auto exponent = ast_arg_at(expr, 1).try_rational();
  if (!exponent || *exponent != Rational{1, 2}) return false;
  const Expression inner = ast_arg_at(expr, 0);
  if (inner.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(inner) != 2)
    return false;
  const auto half = ast_arg_at(inner, 1).try_rational();
  if (!half || *half != Rational(1, 2)) return false;
  const Expression first = ast_arg_at(inner, 0);
  Expression s_expr;
  Rational shift_value{};
  if (first.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(first) == 2) {
    const Expression left = ast_arg_at(first, 0);
    const Expression right = ast_arg_at(first, 1);
    if (const auto left_rat = left.try_rational()) {
      if (!right.try_rational()) { shift_value = *left_rat; s_expr = right; }
      else return false;
    } else if (const auto right_rat = right.try_rational()) {
      shift_value = *right_rat; s_expr = left;
    } else return false;
  } else {
    s_expr = first;
  }
  if (const auto s_rat = s_expr.try_rational()) {
    if (s_rat->sign() < 0) return false;
    s_t = *s_rat; s_d = 1;
  } else if (s_expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(s_expr) == 2) {
    const auto s_exp = ast_arg_at(s_expr, 1).try_rational();
    const auto radicand = ast_arg_at(s_expr, 0).try_rational();
    if (!s_exp || *s_exp != Rational{1, 2} || !radicand) return false;
    const auto decomp = squarefree_decomp_positive(*radicand);
    if (!decomp) return false;
    s_t = decomp->t; s_d = decomp->d;
  } else if (s_expr.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(s_expr) == 2) {
    const Expression f0 = ast_arg_at(s_expr, 0);
    const Expression f1 = ast_arg_at(s_expr, 1);
    const auto r0 = f0.try_rational();
    const auto r1 = f1.try_rational();
    Expression root_expr;
    if (r0 && f1.type() == identity_of(AlgebraicNodeType::Pow)) { s_t = *r0; root_expr = f1; }
    else if (r1 && f0.type() == identity_of(AlgebraicNodeType::Pow)) { s_t = *r1; root_expr = f0; }
    else return false;
    if (s_t.sign() < 0 || ast_arg_count(root_expr) != 2) return false;
    const auto root_exp = ast_arg_at(root_expr, 1).try_rational();
    const auto root_base = ast_arg_at(root_expr, 0).try_rational();
    if (!root_exp || *root_exp != Rational{1, 2} || !root_base) return false;
    if (root_base->denominator() != Integer{1} || root_base->sign() <= 0) return false;
    if (!root_base->numerator().fits_long_long()) return false;
    s_d = root_base->numerator().to_long_long();
  } else return false;
  shift = shift_value;
  return true;
}

std::optional<Expression> gaussian_sqrt_square_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(base) != 2)
    return std::nullopt;
  const Expression first = ast_arg_at(base, 0);
  const Expression second = ast_arg_at(base, 1);
  if (first != second) return std::nullopt;
  if (first.type() != identity_of(NumericNodeType::Complex) || ast_arg_count(first) != 2)
    return std::nullopt;
  auto parse_signed = [](const Expression& expr, Rational& shift, Rational& s_t,
                         long long& s_d, bool& negative) {
    negative = false;
    if (expr.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(expr) == 2) {
      if (rational_eq(ast_arg_at(expr, 0), Rational{-1}) &&
          ast_arg_at(expr, 1).type() == identity_of(AlgebraicNodeType::Pow)) {
        negative = true;
        return parse_half_sum_sqrt(ast_arg_at(expr, 1), shift, s_t, s_d);
      }
      if (rational_eq(ast_arg_at(expr, 1), Rational{-1}) &&
          ast_arg_at(expr, 0).type() == identity_of(AlgebraicNodeType::Pow)) {
        negative = true;
        return parse_half_sum_sqrt(ast_arg_at(expr, 0), shift, s_t, s_d);
      }
    }
    return parse_half_sum_sqrt(expr, shift, s_t, s_d);
  };
  Rational shift_u, shift_v, t_u, t_v;
  long long d_u = 1, d_v = 1;
  bool neg_u = false, neg_v = false;
  if (!parse_signed(ast_arg_at(first, 0), shift_u, t_u, d_u, neg_u) || neg_u) return std::nullopt;
  if (!parse_signed(ast_arg_at(first, 1), shift_v, t_v, d_v, neg_v)) return std::nullopt;
  if (t_u != t_v || d_u != d_v || shift_v != canon_rat_neg(shift_u)) return std::nullopt;
  const Rational& a = shift_u;
  const Rational& t = t_u;
  const long long d = d_u;
  std::pair<Rational, Rational> u2_pair, v2_pair, s_pair;
  if (d == 1) {
    const auto u2 = canon_rat_div(canon_rat_add(t, a), Rational{2});
    const auto v2 = canon_rat_div(canon_rat_sub(t, a), Rational{2});
    if (!u2 || !v2) return std::nullopt;
    u2_pair = {*u2, Rational{}}; v2_pair = {*v2, Rational{}}; s_pair = {t, Rational{}};
  } else {
    u2_pair = {canon_rat_mul(a, Rational(1, 2)), canon_rat_mul(t, Rational(1, 2))};
    v2_pair = {canon_rat_neg(u2_pair.first), u2_pair.second};
    s_pair = {Rational{}, t};
  }
  if (canon_rat_sub(u2_pair.first, v2_pair.first) != a ||
      !canon_rat_sub(u2_pair.second, v2_pair.second).is_zero()) return std::nullopt;
  if (canon_rat_add(u2_pair.first, v2_pair.first) != s_pair.first ||
      canon_rat_add(u2_pair.second, v2_pair.second) != s_pair.second) return std::nullopt;
  const Rational prod_alpha = canon_rat_add(
      canon_rat_mul(u2_pair.first, v2_pair.first),
      canon_rat_mul(canon_rat_mul(u2_pair.second, v2_pair.second), Rational(d)));
  const Rational prod_beta = canon_rat_add(canon_rat_mul(u2_pair.first, v2_pair.second),
                                           canon_rat_mul(u2_pair.second, v2_pair.first));
  if (!prod_beta.is_zero() || prod_alpha.sign() < 0) return std::nullopt;
  const auto half_abs_b = detail::exact_sqrt(prod_alpha);
  if (!half_abs_b) return std::nullopt;
  const Rational b = neg_v ? canon_rat_neg(canon_rat_mul(Rational{2}, *half_abs_b))
                            : canon_rat_mul(Rational{2}, *half_abs_b);
  return gaussian_literal_expr(gaussian_value(a, b));
}

// --- [L-FLAT] Candidato achatado AC (Add/Mul) só após miss estrutural -------
// candidate_impl é o despacho estrutural: gaussian/complex/exp/power, regras
// de Fn, colapso sin²/cos² e re-expansão de filhos reduzidos. O fallback
// achatado abaixo é chamado SÓ nos pontos em que esse despacho devolveria
// nullopt para o nó atual (Add sem colapso e sem filho alterado; demais nós
// sem filho alterado), logo um acerto estrutural nunca é preemptado e a
// recursão bottom-up (filhos já simplificados) é preservada. match_flat é
// invocado explicitamente (não via match_with_bindings, cuja leitura
// achatada interna esconderia a tentativa): cada chamada recebe o orçamento
// padrão novo de match_impl, como no fallback de replace_all, e o lado
// direito é montado SÓ a partir das ligações — nunca da posição do operando
// — logo uma permutação achatada não troca identidades de ligação.
// As regras são axiomas de anel incondicionais sobre um átomo opaco:
// 0/x/1, cancelamento x+(-x), duplicado e fusão de coeficiente c·x+x.
// São fail-closed: átomos de raiz não numérica (List/Lambda/Apply/Logic/
// cálculo/matriz/RootOf/Hold/Inactive/Extended/aproximado) ou que contenham
// Extended, Approximate, Hold/Inactive ou Pow(0, expoente <= 0) (DEC-13)
// recusam a regra — é o que mantém 0·∞ e -∞+∞ intactos. Antes de publicar,
// a candidata passa no portão de custo (count_nodes não cresce — a adoção
// final em simplify_recursive/apply_choice continua exigindo custo estrito)
// e na verificação por abstração: cada átomo ligado vira um símbolo fresco e
// equivalent() (o oráculo de equivalência das provas estruturais) deve
// provar a instância abstraída. Sem prova, a regra é descartada, nunca
// publicada sem verificação.
bool flat_subtree_has_dangerous(const Expression& expr) {
  if (expr.is_null()) return true;
  if (is_kind(expr.type(), NumericNodeType::Extended) ||
      is_kind(expr.type(), NumericNodeType::Approximate) ||
      is_kind(expr.type(), EvaluationNodeType::Hold) ||
      is_kind(expr.type(), EvaluationNodeType::Inactive))
    return true;
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    if (const auto base = ast_arg_at(expr, 0).try_rational())
      if (base->is_zero())
        if (const auto exponent = ast_arg_at(expr, 1).try_rational())
          if (exponent->sign() <= 0) return true;  // DEC-13: Pow(0, <= 0)
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (flat_subtree_has_dangerous(ast_arg_at(expr, i))) return true;
  return false;
}

bool flat_atom_is_safe(const Expression& atom) {
  if (atom.is_null() || flat_subtree_has_dangerous(atom)) return false;
  const NodeIdentity type = atom.type();
  if (is_kind(type, NumericNodeType::Approximate) ||
      is_kind(type, NumericNodeType::Extended) ||
      is_kind(type, NumericNodeType::SpecialFunction) ||
      is_kind(type, AlgebraicNodeType::RootOf) ||
      is_kind(type, FunctionalNodeType::Lambda) ||
      is_kind(type, FunctionalNodeType::Apply) ||
      is_kind(type, EvaluationNodeType::Hold) ||
      is_kind(type, EvaluationNodeType::Inactive) ||
      is_kind(type, StructuralNodeType::List) ||
      is_kind(type, CalculusNodeType::Derivative) ||
      is_kind(type, CalculusNodeType::Integral) ||
      is_kind(type, CalculusNodeType::Limit) ||
      is_kind(type, CalculusNodeType::Sum) ||
      is_kind(type, CalculusNodeType::Product) ||
      is_kind(type, CalculusNodeType::Series) ||
      is_kind(type, LinearAlgebraNodeType::Matrix) ||
      is_kind(type, LinearAlgebraNodeType::Tensor) ||
      is_kind(type, LogicNodeType::Boolean) ||
      is_kind(type, LogicNodeType::Relation) ||
      is_kind(type, LogicNodeType::LogicalOp))
    return false;
  return true;
}

bool flat_contains_symbol_name(const Expression& expr, const Symbol& sym) {
  if (expr.is_null()) return false;
  if (expr.type() == identity_of(AtomicNodeType::Symbol) &&
      expr.symbol_identity().text() == sym.text())
    return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (flat_contains_symbol_name(ast_arg_at(expr, i), sym)) return true;
  return false;
}

Expression flat_replace_atom(const Expression& expr, const Expression& from,
                             const Expression& to) {
  if (expr_equal(expr, from)) return to;
  if (ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression next = flat_replace_atom(ast_arg_at(expr, i), from, to);
    changed = changed || next != ast_arg_at(expr, i);
    children.push_back(next);
  }
  return changed ? Expression(rebuild_node(expr, children, "flat_abstraction")) : expr;
}

// Prova por abstração: substitui cada átomo ligado (maiores primeiro, para
// que um átomo dentro de outro já tenha sido abstraído) por um símbolo
// fresco ausente de ambos os lados e exige equivalent() na instância
// abstraída — identidade polinomial nos átomos, válida para qualquer valor
// numérico do átomo original (a segurança do átomo é o guarda acima).
bool flat_verified_by_abstraction(const Expression& base, const Expression& candidate,
                                  std::vector<Expression> atoms) {
  std::vector<Expression> distinct;
  for (const Expression& atom : atoms) {
    if (atom.is_null()) return false;
    // Literais racionais (ex.: o coeficiente c da fusão) NÃO são abstraídos:
    // trocar 2 por um símbolo fresco destruiria a aritmética c+1=3 que a
    // verificação precisa provar. Só átomos não literais viram símbolos.
    if (atom.try_rational()) continue;
    bool seen = false;
    for (const Expression& kept : distinct) seen = seen || expr_equal(kept, atom);
    if (!seen) distinct.push_back(atom);
  }
  std::sort(distinct.begin(), distinct.end(),
            [](const Expression& left, const Expression& right) {
              return count_nodes(left) > count_nodes(right);
            });
  Expression abstracted_base = base;
  Expression abstracted_candidate = candidate;
  for (const Expression& atom : distinct) {
    std::string name;
    for (long long attempt = 0;; ++attempt) {
      name = "__flat_atom_" + std::to_string(attempt);
      const Symbol candidate(name);
      if (!flat_contains_symbol_name(abstracted_base, candidate) &&
          !flat_contains_symbol_name(abstracted_candidate, candidate))
        break;
    }
    const Expression fresh = symbol(name);
    abstracted_base = flat_replace_atom(abstracted_base, atom, fresh);
    abstracted_candidate = flat_replace_atom(abstracted_candidate, atom, fresh);
  }
  return equivalent(abstracted_base, abstracted_candidate);
}

std::optional<Expression> flat_ac_candidate(const Expression& base) {
  if (base.is_null() ||
      !(base.type() == identity_of(AlgebraicNodeType::Add) ||
        base.type() == identity_of(AlgebraicNodeType::Mul)))
    return std::nullopt;
  if (ast_arg_count(base) < 2 || ast_arg_count(base) > 3) return std::nullopt;
  /* [CHURN] Pré-filtro sem alocação: só tentar flat quando a subárvore tem um
   * nó fora do conjunto polinomial canônico (símbolo/racional/Add/Mul/Pow/Fn).
   * Para subárvores puramente polinomiais o rational_form_candidate já trata
   * tudo (o passo flat é redundante aí) e cada tentativa alocava orçamento +
   * Bindings + verificação por abstração (medido: churn/ode_lin2 1.6MB > teto
   * 1.01MB após a tabela static). Piecewise é o caso load-bearing. */
  {
    std::vector<Expression> stack{base};
    bool has_opaque = false;
    while (!stack.empty() && !has_opaque) {
      const Expression node = std::move(stack.back());
      stack.pop_back();
      const NodeIdentity t = node.type();
      if (!(t == identity_of(AtomicNodeType::Symbol) ||
            t == identity_of(NumericNodeType::Rational) ||
            t == identity_of(NumericNodeType::Complex) ||
            t == identity_of(AlgebraicNodeType::Add) ||
            t == identity_of(AlgebraicNodeType::Mul) ||
            t == identity_of(AlgebraicNodeType::Pow) ||
            t == identity_of(FunctionalNodeType::Fn)))
        has_opaque = true;
      for (std::size_t i = 0; i < ast_arg_count(node); ++i)
        stack.push_back(ast_arg_at(node, i));
    }
    if (!has_opaque) return std::nullopt;
  }
  using Builder = std::function<std::optional<Expression>(const MatchResult&)>;
  // [CHURN] Tabela construída UMA vez (static thread-safe): reconstruí-la a cada
  // chamada alocava ~14 Patterns + std::functions por nó visitado (medido:
  // churn/ode_lin2_familia 3.9MB > teto 1.01MB). Captures por VALOR: Identifier
  // é buffer fixo sem heap, seguro para viver na tabela estática.
  static const std::vector<std::pair<Pattern, Builder>> rules = [] {
    const Identifier x{"x"}, y{"y"}, c{"c"}, add{"add"}, mul{"mul"};
    const Pattern zero = literal(number(0));
    const Pattern one = literal(number(1));
    const Pattern minus_one = literal(number(-1));
    const Pattern neg_x = headed(mul, {minus_one, variable(x)});
    return std::vector<std::pair<Pattern, Builder>>{
      // Add, aridade 2: cancelamento, fusão de coeficiente, duplicado, zero.
      {headed(add, {variable(x), neg_x}),
       [x](const MatchResult& m) -> std::optional<Expression> {
         return m.bound(x) ? std::optional<Expression>(number(0)) : std::nullopt;
       }},
      {headed(add, {headed(mul, {variable(c), variable(x)}), variable(x)}),
       [c, x](const MatchResult& m) -> std::optional<Expression> {
         const auto coeff = m.bound(c);
         const auto bound_x = m.bound(x);
         if (!coeff || !bound_x) return std::nullopt;
         const auto lit = coeff->try_rational();
         if (!lit || !lit->is_integer() || *lit == Rational{-1} || lit->is_zero() ||
             lit->is_one())
           return std::nullopt;
         return std::optional<Expression>(
             make_mul(std::vector<Expression>{canon_rat_expr(canon_rat_add(*lit, Rational{1})),
                                              *bound_x}));
       }},
      // Mesma fusão com o coeficiente na segunda posição do Mul (Alternative
      // comita na primeira branch em match_node, sem backtrack global, logo
      // regra separada em vez de alternative embutida).
      {headed(add, {headed(mul, {variable(x), variable(c)}), variable(x)}),
       [c, x](const MatchResult& m) -> std::optional<Expression> {
         const auto coeff = m.bound(c);
         const auto bound_x = m.bound(x);
         if (!coeff || !bound_x) return std::nullopt;
         const auto lit = coeff->try_rational();
         if (!lit || !lit->is_integer() || *lit == Rational{-1} || lit->is_zero() ||
             lit->is_one())
           return std::nullopt;
         return std::optional<Expression>(
             make_mul(std::vector<Expression>{canon_rat_expr(canon_rat_add(*lit, Rational{1})),
                                              *bound_x}));
       }},
      {headed(add, {variable(x), variable(x)}),
       [x](const MatchResult& m) -> std::optional<Expression> {
         const auto bound_x = m.bound(x);
         if (!bound_x) return std::nullopt;
         return std::optional<Expression>(
             make_mul(std::vector<Expression>{number(2), *bound_x}));
       }},
      {headed(add, {variable(x), zero}),
       [x](const MatchResult& m) -> std::optional<Expression> { return m.bound(x); }},
      // Add, aridade 3: cancelamento com restante, zero, duplicado.
      {headed(add, {variable(x), neg_x, variable(y)}),
       [y](const MatchResult& m) -> std::optional<Expression> { return m.bound(y); }},
      {headed(add, {variable(x), variable(y), zero}),
       [x, y](const MatchResult& m) -> std::optional<Expression> {
         const auto first = m.bound(x);
         const auto second = m.bound(y);
         if (!first || !second) return std::nullopt;
         return std::optional<Expression>(
             make_add(std::vector<Expression>{*first, *second}));
       }},
      {headed(add, {variable(x), variable(x), variable(y)}),
       [x, y](const MatchResult& m) -> std::optional<Expression> {
         const auto bound_x = m.bound(x);
         const auto bound_y = m.bound(y);
         if (!bound_x || !bound_y) return std::nullopt;
         return std::optional<Expression>(make_add(std::vector<Expression>{
             make_mul(std::vector<Expression>{number(2), *bound_x}), *bound_y}));
       }},
      // Mul, aridade 2: um, zero, duplicado.
      {headed(mul, {variable(x), one}),
       [x](const MatchResult& m) -> std::optional<Expression> { return m.bound(x); }},
      {headed(mul, {variable(x), zero}),
       [x](const MatchResult& m) -> std::optional<Expression> {
         return m.bound(x) ? std::optional<Expression>(number(0)) : std::nullopt;
       }},
      {headed(mul, {variable(x), variable(x)}),
       [x](const MatchResult& m) -> std::optional<Expression> {
         const auto bound_x = m.bound(x);
         if (!bound_x) return std::nullopt;
         return std::optional<Expression>(make_pow(*bound_x, number(2)));
       }},
      // Mul, aridade 3: um, zero, triplicado.
      {headed(mul, {variable(x), variable(y), one}),
       [x, y](const MatchResult& m) -> std::optional<Expression> {
         const auto first = m.bound(x);
         const auto second = m.bound(y);
         if (!first || !second) return std::nullopt;
         return std::optional<Expression>(
             make_mul(std::vector<Expression>{*first, *second}));
       }},
      {headed(mul, {variable(x), variable(y), zero}),
       [x, y](const MatchResult& m) -> std::optional<Expression> {
         return (m.bound(x) && m.bound(y)) ? std::optional<Expression>(number(0))
                                           : std::nullopt;
       }},
      {headed(mul, {variable(x), variable(x), variable(x)}),
       [x](const MatchResult& m) -> std::optional<Expression> {
         const auto bound_x = m.bound(x);
         if (!bound_x) return std::nullopt;
         return std::optional<Expression>(make_pow(*bound_x, number(3)));
       }},
    };
  }();
  for (const auto& [pattern, build] : rules) {
    const auto found = match_flat(base, pattern);  // orçamento fresco por regra
    if (!found || !found->matched()) continue;
    const auto candidate = build(*found);
    if (!candidate || candidate->is_null() || *candidate == base) continue;
    std::vector<Expression> bound_atoms;
    bool safe = true;
    for (const auto& [name, value] : found->bindings()) {
      (void)name;
      if (!flat_atom_is_safe(value)) safe = false;
      bound_atoms.push_back(value);
    }
    if (!safe) continue;
    if (count_nodes(*candidate) > count_nodes(base)) continue;  // sem crescimento
    if (!flat_verified_by_abstraction(base, *candidate, std::move(bound_atoms))) continue;
    return candidate;
  }
  return std::nullopt;
}

/**
 * @details Produz a candidata menor para simplificação por recursão bottom-up e despacho ordenado por família de regra.
 * @param expr Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra se aplica.
 */
std::optional<Expression> candidate_impl(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  if (is_kind(expr.type(), EvaluationNodeType::Inactive)) return std::nullopt;
  // Hold: desce só nas posições avaliadas (First/Rest); All/None ficam intactos
  // (rebuilt abaixo é no-op quando nada muda; as regras de topo não casam Hold).
  const bool is_hold = is_kind(expr.type(), EvaluationNodeType::Hold);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const auto next = (!is_hold || hold_child_evaluated(expr, i)) ? candidate_impl(arg, budget)
                                                                    : std::nullopt;
    if (next && *next != arg) {
      changed = true;
      children.push_back(*next);
    } else {
      children.push_back(arg);
    }
  }
  Expression base = changed ? Expression(rebuild_node(expr, children, "candidate_impl")) : expr;
  // Fold de argumento CONSTANTE canônico: -0*x, 2-2, sin(0)*x... dobram para um Rational
  // via a camada canônica única (Fn viram átomos; polinômio vazio = zero). Sem isso,
  // expand() não desce em Fn e log(-sin(0)*x) ficava log(-0 * x) em vez de log(0).
  if (base.type() == identity_of(FunctionalNodeType::Fn) && internal::covered_kind(base.fn_kind()) && ast_arg_count(base) == 1) {
    // [S-09] Fold SOB UMA FATIA DO ORÇAMENTO DO CHAMADOR (nunca um orçamento
    // fresco de 256 por nó Fn: um Mul de muitos Fn faria 256 de trabalho cada
    // sem o chamador perceber). A fatia é limitada a 256 e ao que resta; o não
    // gasto volta à raiz ao sair do escopo.
    // [PERF] O fold so dispara para argumento CONSTANTE (politica vazia ou
    // entrada de chave vazia, ambas sem simbolos livres): argumento com
    // simbolo livre nunca dobra — pular canon_polynomial (MonoKey/Rational)
    // sem mudar o resultado (os candidatos seguintes seguem normalmente).
    if (!has_free_symbol(ast_arg_at(base, 0))) {
      BudgetLease fold_lease = budget.lease(256);
      const auto arg_poly = canon_polynomial(ast_arg_at(base, 0), Assumptions{}, fold_lease);
      if (arg_poly) {
        std::optional<Rational> constant;
        if (arg_poly->empty())
          constant = Rational{0};
        else if (arg_poly->size() == 1 && arg_poly->begin()->first.empty())
          constant = arg_poly->begin()->second;
        if (constant && !expr_equal(ast_arg_at(base, 0), canon_rat_expr(*constant))) {
          base = Expression(rebuild_node(base, {canon_rat_expr(*constant)}, "candidate_impl"));
          changed = true;
        }
      }
    }
  }
  // Decisões de infinito delegadas aos blocos ÚNICOS extended_product_value /
  // extended_sum_value (mesmos de fold_product/fold_sum): c · (±∞)^k e ±∞ + finito real
  // canonicizam para o literal; 0·∞ e ∞ − ∞ ficam intactos (indeterminado).
  if (base.type() == identity_of(AlgebraicNodeType::Mul) || base.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> children;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) children.push_back(ast_arg_at(base, i));
    if (const auto infinity = base.type() == identity_of(AlgebraicNodeType::Mul) ? extended_product_value(children)
                                                           : extended_sum_value(children))
      return std::optional<Expression>(*infinity);
  }
  // Dobra de literais gaussianos em Q(i): Pow/Mul/Add de literais com partes
  // racionais (ex.: (3+4*I)^(-1) -> (3-4*I)/25, i^n mod 4). Antes de
  // complex_candidate/power_candidate: o guarda 0^0 (DEC-13) do Pow gaussiano
  // precisa preceder o a^0 -> 1 genérico de power_candidate.
  if (auto hit = gaussian_literal_candidate(base)) return hit;
  // Regras de Complex (escalar×Complex, Add com Complex): módulo próprio
  // (complex_rules.cpp) — não são trigonométricas.
  if (auto hit = complex_candidate(base)) return hit;
  // Regras de produto/potência de exp (também em trig_id_node_rule): antes só viviam
  // no caminho de equivalência — simplify(exp(x)*exp(-x)) ficava intacto (medido).
  if (auto hit = exp_product_rule(base, budget)) return hit;
  if (auto hit = exp_power_rule(base, Assumptions{}, budget)) return hit;
  // Regras de potência/i (1^r, i^n cíclico): módulo próprio (power_rules.cpp).
  if (auto hit = power_candidate(base)) return hit;
  // Só regras REDUTORAS aqui: a piragórica/tan-expansivo CRESCEMos o nó e são domínio da
  // prova de equivalência, não da candidata-menor (o colapso abaixo trata os quadrados).
  if (base.type() == identity_of(FunctionalNodeType::Fn)) {
    if (auto hit = special_value_rule(base)) return hit;
    if (auto hit = pi_special_value_rule(base)) return hit;   // TRG-03: caminho do simplify
    if (auto hit = extended_value_rule(base)) return hit;     // exp/log(±infinito)
    if (auto hit = inverse_value_rule(base)) return hit;      // inversas trigonométricas notáveis
    if (auto hit = inverse_rule(base)) return hit;
    // Composição log(exp u)=u / exp(log u)=u sob Assumptions{}: dispara só para u literal
    // racional (has_real/has_positive literais em core/assumptions.cpp); u simbólico exige
    // declaração e fica com o caminho refine. Antes só trig_id_node_rule chamava isto.
    if (auto hit = conditional_rule(base, Assumptions{})) return hit;
    // abs de literal racional: |r| por aritmética (abs(3)->3, abs(-1)->1). absolute_rule
    // só roda sob refine; ±∞ já cai em extended_value_rule. Argumento gaussiano
    // exato (Complex de partes racionais ou Add/Mul de literais em Q(i), ex.
    // 3+4*I) usa o módulo canônico complex_abs: sqrt(re²+im²) com raiz exata
    // quando é quadrado perfeito (3+4I -> 5); fora de Q(i) fica intacto.
    if (base.fn_kind() == FnKind::Abs && ast_arg_count(base) == 1) {
      // REVIEW(contract)[likely]: Abs(-1) -> Mul(-1, -1) (nao dobrado aqui); expected canon_rat_neg do literal, como o comentario acima promete (abs(-1)->1).
      if (const auto lit = ast_arg_at(base, 0).try_rational())
        return lit->sign() < 0 ? make_mul({number(-1), ast_arg_at(base, 0)})
                                : ast_arg_at(base, 0);
      if (const auto magnitude = complex_abs(ast_arg_at(base, 0))) return *magnitude;
    }
    // floor/sign de literal racional: mesma disciplina (só literal; domínio estendido
    // já cai em extended_value_rule). floor truncando: ajuste -1 só p/ negativos.
    if (ast_arg_count(base) == 1) {
      if (const auto lit = ast_arg_at(base, 0).try_rational()) {
        if (base.fn_kind() == FnKind::Sign) return number(lit->sign());
        if (base.fn_kind() == FnKind::Floor) {
          const Integer quotient = lit->numerator() / lit->denominator();  // truncado
          Rational floored{quotient};
          if (floored > *lit) floored = canon_rat_add(floored, Rational{Integer{-1}});
          return canon_rat_expr(floored);
        }
        if (base.fn_kind() == FnKind::Ceiling) {
          // [C-F14] Teto: truncação em direção a 0, +1 quando há fração (lit > trunc).
          const Integer quotient = lit->numerator() / lit->denominator();  // truncado
          Rational ceiled{quotient};
          if (*lit > ceiled) ceiled = canon_rat_add(ceiled, Rational{Integer{1}});
          return canon_rat_expr(ceiled);
        }
      }
    }
  }
  if (base.type() != identity_of(AlgebraicNodeType::Add)) {
    /* Propaga a reconstrucao quando um filho foi reduzido: medido — descartava-se a forma
     * reconstruida de Mul/Pow, logo simplify(exp(-sin(0)*x)) nunca via o fold aninhado
     * (special_value_rule so chegava ao topo se o topo fosse Fn/Add). Re-expande a forma
     * reconstruida para compor folds (1^(-1)*cos(pi) -> 1^(-1)*(-1) -> -1): simplify e
     * single-pass, sem segunda passada o fold do filho nunca encontra o fold aritmetico. */
    if (!changed) {
      // [L-FLAT] Despacho estrutural esgotado sem filho alterado: só aqui a
      // tentativa achatada AC (Add/Mul) entra, com orçamento fresco.
      if (auto hit = flat_ac_candidate(base)) return hit;
      return std::nullopt;
    }
    const Expression reexpanded = expand(base);
    return std::optional<Expression>(reexpanded != base ? reexpanded : base);
  }
  const auto collapsed = collapse_terms(flatten_add(base), budget);
  if (!collapsed || collapsed->size() == ast_arg_count(base)) {
    if (!changed) {
      // [L-FLAT] Colapso estrutural de Add sem acerto e sem filho alterado:
      // só aqui a tentativa achatada AC entra (Add); acerto estrutural ou
      // forma reconstruída de filho alterado seguem o caminho anterior.
      if (auto hit = flat_ac_candidate(base)) return hit;
      return std::nullopt;
    }
    return std::optional<Expression>(base);
  }
  if (collapsed->size() == 1) return (*collapsed)[0];
  return make_add(*collapsed);
}

}  // namespace

std::optional<Expression> gaussian_literal_candidate(const Expression& expression) {
  // Helper anonimo acima; aqui a face publica (namespace symmath) usada pelo
  // post-pass de simplify_recursive (mesma funcao, sem duplicacao).
  if (auto hit = gaussian_pow_candidate(expression)) return hit;
  if (auto hit = gaussian_sqrt_candidate(expression)) return hit;
  if (auto hit = gaussian_sqrt_square_candidate(expression)) return hit;
  if (auto hit = gaussian_unit_power_candidate(expression)) return hit;
  if (auto hit = gaussian_mul_candidate(expression)) return hit;
  if (auto hit = gaussian_add_candidate(expression)) return hit;
  return gaussian_conjugate_candidate(expression);  // residual simbolico 1/(u+I*v), por ultimo
}

/**
 * @details Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica.
 * @param expression Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 */
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget) {
  return candidate_impl(expression, budget);
}

}  // namespace symmath
