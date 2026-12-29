// finite_sum — somas finitas exatas com certificado (N3). Ver header para a fatia.
// Machinery: expand/equivalent/substitute sobre poly_canon; nenhuma segunda verdade
// aritmética — coeficientes polinomiais são lidos como Rational exatos.
#include "symmath/calculus/finite_sum.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/core/equivalence.hpp"
#include "algebra/arith_fold.hpp"  // calc_detail::fold_exact (camada de normalização)
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {

namespace {

/// Outcome de recusa fora da família: status RefusedOutOfFamily com o FailureKind dado.
FiniteSumOutcome refused(FailureKind failure) {
  FiniteSumOutcome outcome;
  outcome.status = FiniteSumStatus::RefusedOutOfFamily;
  outcome.failure = failure;
  return outcome;
}

/// Outcome fechado exato: valor publicado com status ClosedExact e sem falha.
FiniteSumOutcome closed(Expression value) {
  FiniteSumOutcome outcome;
  outcome.value = std::move(value);
  outcome.status = FiniteSumStatus::ClosedExact;
  outcome.failure = FailureKind::None;
  return outcome;
}

/// Lê e como inteiro que cabe em long long; em sucesso escreve o valor em out.
bool int_literal(const Expression& e, long long& out) {
  const auto r = e.try_rational();
  return r && r->is_integer() && r->numerator().fits_long_long() &&
         (out = r->numerator().to_long_long(), true);
}

/// True quando e é exatamente o símbolo de índice (comparação estrutural).
bool is_index(const Expression& e, const Expression& index) { return expr_equal(e, index); }

// --- Camada de normalização de limites ------------------------------------------
// `Expression` é a moeda universal da API: aceitar `Expression` não significa aceitar
// qualquer forma. A fatia desta função trabalha com índices inteiros, então todo
// limite passa primeiro por aqui — UMA vez, antes de qualquer dispatch — e só a
// forma NORMALIZADA é consumida pelas fórmulas (mesmo padrão de shift_expr /
// count_expr em sum_product.cpp, que também deslocam limites simbólicos em vez de
// recusá-los):
//   * dobra exata (fold_exact): 1+1 -> 2, sin(0) -> 0, sqrt(4) -> 2;
//   * Complex com Im PROVADO zero vira seu real (complex(3,0) -> 3): real por valor
//     mas Complex por nó, try_rational() sozinho o rejeitaria;
//   * inteiro concreto (cabe em long long) -> Concrete;
//   * demais formas não-funcionais (n, n+1, 2n, n²) -> Symbolic: parâmetro inteiro
//     formal, e as fórmulas de Faulhaber/geometria publicam em função dele;
//   * nulo, estendido (±∞), fração não-inteira, Complex com Im não-prova-zero e
//     raízes Fn (sin(n), sin(1)) -> inválido: recusa InvalidArgument na entrada.
// Sem esta camada, cada função reimplementava `int_literal` sobre a forma crua e
// recusava formas que dobram para inteiro — a mesma duplicação que
// input_guards::int_literal já unificou para sum_product (esta TU mantém o
// int_literal local só para ler expoentes, não para julgar limites).
struct NormalizedBound {
  bool valid = false;
  bool concrete = false;    // inteiro exato em long long (após dobra)
  long long integer = 0;    // só quando concrete
  Expression form;          // forma dobrada: number(integer) ou o simbólico
};

// Polinômio de coeficientes inteiros em símbolos: Symbol, Rational inteiro, Add/Mul
// de polinômios inteiros e Pow de polinômio inteiro com expoente inteiro >= 0.
// (Rational não-inteiro já recusado antes; aqui só interessa a forma simbólica.)
bool is_integer_polynomial(const Expression& e) {
  if (const auto r = e.try_rational()) return r->is_integer();
  if (e.type() == identity_of(AtomicNodeType::Symbol)) return true;
  if (e.type() == identity_of(AlgebraicNodeType::Add) ||
      e.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t i = 0; i < ast_arg_count(e); ++i)
      if (!is_integer_polynomial(ast_arg_at(e, i))) return false;
    return true;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
    if (!is_integer_polynomial(ast_arg_at(e, 0))) return false;
    long long d = 0;
    return int_literal(ast_arg_at(e, 1), d) && d >= 0;
  }
  return false;
}

NormalizedBound normalize_bound(const Expression& bound) {
  if (bound.is_null()) return NormalizedBound{};  // guarda antes de qualquer .type()
  const Expression folded = calc_detail::fold_exact(bound);
  const auto integer_from = [](const Expression& e) -> std::optional<long long> {
    const auto r = e.try_rational();
    if (!r || !r->is_integer() || !r->numerator().fits_long_long()) return std::nullopt;
    return r->numerator().to_long_long();
  };
  if (const auto v = integer_from(folded)) return {true, true, *v, number(*v)};
  if (is_complex_number(folded)) {
    const auto re = complex_real_part(folded);
    const auto im = complex_imaginary_part(folded);
    if (re && im) {
      const Expression im_folded = calc_detail::fold_exact(*im);
      if (const auto im_r = im_folded.try_rational(); im_r && im_r->is_zero()) {
        if (const auto v = integer_from(calc_detail::fold_exact(*re)))
          return {true, true, *v, number(*v)};
      }
    }
    return NormalizedBound{};  // Im não-prova-zero ou Re não-inteiro
  }
  if (folded.try_rational()) return NormalizedBound{};  // racional não-inteiro (inteiro já voltou acima)
  if (is_extended(folded)) return NormalizedBound{};  // ±∞ / indeterminado: fatia finita
  if (folded.type() == identity_of(FunctionalNodeType::Fn)) return NormalizedBound{};
  // Simbólico só como polinômio de coeficientes inteiros em símbolos (n, n+1, 2n,
  // n²): inteiro avaliado em inteiro. sqrt(2), pi, approximate, 2^n e n/2 não são
  // polinômios inteiros e recusam — antes caíam aqui e publicavam fórmula em
  // "parâmetro" não-inteiro.
  if (!is_integer_polynomial(folded)) return NormalizedBound{};
  return {true, false, 0, folded};  // parâmetro inteiro simbólico (n, n+1, 2n, ...)
}

// Registra a hipótese de faixa das fórmulas publicadas: Faulhaber e a geométrica
// valem Σ_{lo}^{hi} apenas para hi ≥ lo−1 (em hi=lo−1 dão 0; abaixo disso dão o
// negativo da soma do intervalo complementar, não a soma pedida). Com ambos os
// limites concretos a faixa já foi decidida; com simbólico, a hipótese fica em
// `conditions` (nonnegative(hi − lo + 1)) em vez de ser uma suposição silenciosa.
FiniteSumOutcome with_range_condition(FiniteSumOutcome outcome, const NormalizedBound& lo,
                                      const NormalizedBound& hi) {
  if (!lo.concrete || !hi.concrete) {
    outcome.conditions = Assumptions{nonnegative(make_add(
        {hi.form, make_mul({number(-1), lo.form}), number(1)}))};
  }
  return outcome;
}

// Coeficientes de grau 0..3 do termo como polinômio em `index` (racionais exatos).
// O termo é expandido antes da leitura: (k+1)², k·k e 2·3 já chegam na forma
// Add/Pow que o walk reconhece (sem expand, eram recusados apesar de grau ≤ 3).
std::optional<std::array<Rational, 4>> polynomial_coeffs(const Expression& term,
                                                         const Expression& index) {
  std::array<Rational, 4> coeff{Rational{}, Rational{}, Rational{}, Rational{}};
  auto add_scaled = [&](const std::array<Rational, 4>& other, const Rational& scale) {
    for (std::size_t d = 0; d < 4; ++d)
      coeff[d] = canon_rat_add(coeff[d], canon_rat_mul(other[d], scale));
  };
  std::function<bool(const Expression&, const Rational&)> walk =
      [&](const Expression& e, const Rational& scale) -> bool {
    if (const auto r = e.try_rational()) {
      add_scaled({*r, Rational{}, Rational{}, Rational{}}, scale);
      return true;
    }
    if (is_index(e, index)) {
      std::array<Rational, 4> unit{Rational{}, Rational{1}, Rational{}, Rational{}};
      add_scaled(unit, scale);
      return true;
    }
    if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2 &&
        is_index(ast_arg_at(e, 0), index)) {
      long long d;
      if (!int_literal(ast_arg_at(e, 1), d) || d < 0 || d > 3) return false;
      std::array<Rational, 4> unit{Rational{}, Rational{}, Rational{}, Rational{}};
      unit[static_cast<std::size_t>(d)] = Rational{1};
      add_scaled(unit, scale);
      return true;
    }
    if (e.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(e); ++i)
        if (!walk(ast_arg_at(e, i), scale)) return false;
      return true;
    }
    if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
      // Só escala racional vezes polinômio (constante × polinômio), sem produto de dois
      // polinômios em k — a forma canônica já funde esses em Add/Pow antes daqui.
      std::vector<Expression> factors;
      canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
      Rational factor_scale{1};
      const Expression* poly_factor = nullptr;
      for (const Expression& f : factors) {
        if (const auto r = f.try_rational()) {
          factor_scale = canon_rat_mul(factor_scale, *r);
        } else if (poly_factor == nullptr) {
          poly_factor = &f;
        } else {
          return false;
        }
      }
      if (poly_factor == nullptr) {
        // Mul só de racionais (ex.: 2·3 sem dobrar): constante, grau 0.
        std::array<Rational, 4> unit{factor_scale, Rational{}, Rational{}, Rational{}};
        add_scaled(unit, scale);
        return true;
      }
      return walk(*poly_factor, canon_rat_mul(scale, factor_scale));
    }
    return false;
  };
  return walk(expand(term), Rational{1}) ? std::optional<std::array<Rational, 4>>{coeff} : std::nullopt;
}

// True quando o termo contém pow(index, 0) em qualquer profundidade: 0^0 é
// indeterminado (DEC-09), então a soma é indefinida se a faixa inclui k=0.
bool contains_pow_index_zero(const Expression& e, const Expression& index) {
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2 &&
      is_index(ast_arg_at(e, 0), index)) {
    long long d = 0;
    if (int_literal(ast_arg_at(e, 1), d) && d == 0) return true;
  }
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    if (contains_pow_index_zero(ast_arg_at(e, i), index)) return true;
  return false;
}

// F_d(m): Σ_{k=1}^{m} k^d, como árvore em `m` (símbolo ou literal).
Expression power_sum_form(long long d, const Expression& m) {
  const Expression next = make_add({m, number(1)});
  switch (d) {
    case 0: return m;
    case 1: return expand(make_mul({make_mul({m, next}), rational(1, 2)}));
    case 2: return expand(make_mul({make_mul({m, next}), make_add({make_mul({number(2), m}), number(1)}), rational(1, 6)}));
    default: break;
  }
  // d == 3: (m(m+1)/2)² — expand do produto fecha a forma; construído via expand do quadrado.
  const Expression base = expand(make_mul({make_mul({m, next}), rational(1, 2)}));
  return expand(make_pow(base, number(2)));
}

/// Valor fechado de Σ c_d·k^d sobre [lower, upper] via somas de potências de Faulhaber.
std::optional<Expression> polynomial_value(const std::array<Rational, 4>& coeff,
                                           const Expression& index, const Expression& lower,
                                           const Expression& upper) {
  (void)index;
  const Expression lower_minus_one = make_add({lower, number(-1)});
  Expression total;
  bool any = false;
  for (long long d = 0; d < 4; ++d) {
    if (coeff[static_cast<std::size_t>(d)].is_zero()) continue;
    Expression diff = make_add({power_sum_form(d, upper), make_mul({number(-1), power_sum_form(d, lower_minus_one)})});
    diff = expand(diff);
    Expression term = expand(make_mul({canon_rat_expr(coeff[static_cast<std::size_t>(d)]), diff}));
    total = any ? expand(make_add({total, term})) : term;
    any = true;
  }
  return any ? std::optional<Expression>{total} : std::nullopt;
}

struct GeometricMatch { Rational a; Rational r; };

// Potência de Rational com expoente inteiro (por divisão e conquista).
// r^0 = 1 mesmo para r=0 — só alcançado quando r==0 é restrito a c==1, d==0.
std::optional<Rational> rat_pow_int(const Rational& base, long long exponent) {
  if (exponent < 0) {
    const auto inv = canon_rat_div(Rational{1}, base);
    if (!inv) return std::nullopt;
    return rat_pow_int(*inv, -exponent);
  }
  Rational result{1};
  Rational b = base;
  long long e = exponent;
  while (e > 0) {
    if (e & 1) result = canon_rat_mul(result, b);
    b = canon_rat_mul(b, b);
    e >>= 1;
  }
  return result;
}

// Lê e como c·index + d com c, d inteiros (expoente afim de geométrica).
std::optional<std::pair<long long, long long>> read_affine_index(const Expression& e,
                                                                 const Expression& index) {
  if (is_index(e, index)) return std::pair<long long, long long>{1, 0};
  long long v = 0;
  if (int_literal(e, v)) return std::pair<long long, long long>{0, v};
  if (e.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(e) == 2) {
    if (int_literal(ast_arg_at(e, 0), v) && is_index(ast_arg_at(e, 1), index))
      return std::pair<long long, long long>{v, 0};
    if (int_literal(ast_arg_at(e, 1), v) && is_index(ast_arg_at(e, 0), index))
      return std::pair<long long, long long>{v, 0};
  }
  if (e.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(e) == 2) {
    const auto a = read_affine_index(ast_arg_at(e, 0), index);
    const auto b = read_affine_index(ast_arg_at(e, 1), index);
    if (a && b) return std::pair<long long, long long>{a->first + b->first, a->second + b->second};
  }
  return std::nullopt;
}

/// Reconhece termo geométrico a·r^index (a, r racionais); nullopt fora da forma.
/// Expoente afim r^(c·k+d) vira (r^d)·(r^c)^k — mesmo caminho com A=a·r^d e
/// R=r^c (2^(k+1) é geométrica com A=2, R=2; 2^(2k) com A=1, R=4). r=0 só
/// aceita c==1, d==0 (0^k puro; 0^(k+d) com d≠0 ou c≠1 é faixa-dependente).
std::optional<GeometricMatch> geometric_match(const Expression& term, const Expression& index) {
  auto read_pow = [&](const Expression& e) -> std::optional<GeometricMatch> {
    if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2)
      return std::nullopt;
    const auto base = ast_arg_at(e, 0).try_rational();
    if (!base) return std::nullopt;
    const auto affine = read_affine_index(ast_arg_at(e, 1), index);
    if (!affine) return std::nullopt;
    if (base->is_zero() && (affine->first != 1 || affine->second != 0)) return std::nullopt;
    const auto a_factor = rat_pow_int(*base, affine->second);
    const auto ratio = rat_pow_int(*base, affine->first);
    if (!a_factor || !ratio) return std::nullopt;
    return GeometricMatch{*a_factor, *ratio};
  };
  if (const auto m = read_pow(term)) return m;
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
    Rational a_product{1};
    const Expression* pow_factor = nullptr;
    for (const Expression& f : factors) {
      if (const auto r = f.try_rational()) {
        a_product = canon_rat_mul(a_product, *r);
      } else if (pow_factor == nullptr) {
        pow_factor = &f;
      } else {
        return std::nullopt;  // mais de um fator não-racional
      }
    }
    if (pow_factor) {
      if (const auto m = read_pow(*pow_factor))
        return GeometricMatch{canon_rat_mul(a_product, m->a), m->r};
    }
  }
  return std::nullopt;
}

bool is_shifted_add_index(const Expression& e, const Expression& index) {
  // k+1 (soma de índice e 1, em qualquer ordem, coeficiente 1): exatamente dois
  // argumentos — k+k+1 ou k+2 seriam aceitos sem a contagem (a fábrica dobra
  // Add, mas a contagem não depende disso).
  if (e.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(e) != 2) return false;
  bool saw_index = false, saw_one = false;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
    if (is_index(ast_arg_at(e, i), index)) saw_index = true;
    else if (const auto r = ast_arg_at(e, i).try_rational()) {
      if (!r->is_one()) return false;
      saw_one = true;
    } else {
      return false;
    }
  }
  return saw_index && saw_one;
}

bool exponent_is_minus_one(const Expression& exponent) {
  long long v = 0;
  return int_literal(exponent, v) && v == -1;
}

/// True quando e é pow(base, -1) com base igual a target (comparação estrutural).
bool is_pow_minus_one_of(const Expression& e, const Expression& target) {
  return e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2 &&
         exponent_is_minus_one(ast_arg_at(e, 1)) && expr_equal(ast_arg_at(e, 0), target);
}

/// True quando o termo é 1/(index·(index+1)) — telescópico de ordem 1.
/// Duas formas de superfície: pow(mul(k, k+1), -1) e mul(pow(k,-1), pow(k+1,-1)).
bool telescope_match(const Expression& term, const Expression& index) {
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2 &&
      exponent_is_minus_one(ast_arg_at(term, 1))) {
    const Expression& base = ast_arg_at(term, 0);
    if (base.type() != identity_of(AlgebraicNodeType::Mul)) return false;
    std::vector<Expression> factors;
    canon_flatten(base, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.size() != 2) return false;
    return (is_index(factors[0], index) && is_shifted_add_index(factors[1], index)) ||
           (is_index(factors[1], index) && is_shifted_add_index(factors[0], index));
  }
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.size() != 2) return false;
    return (is_pow_minus_one_of(factors[0], index) &&
                is_pow_minus_one_of(factors[1], make_add({index, number(1)}))) ||
           (is_pow_minus_one_of(factors[1], index) &&
                is_pow_minus_one_of(factors[0], make_add({index, number(1)})));
  }
  return false;
}

}  // namespace

FiniteSumOutcome finite_sum(const Expression& term, const Expression& index,
                            const Expression& lower, const Expression& upper) {
  if (index.is_null() || index.type() != identity_of(AtomicNodeType::Symbol)) return refused(FailureKind::InvalidArgument);
  // Camada de normalização: só as formas dobradas (Concrete/Symbolic) prosseguem;
  // nulo, estendido, fração e raiz Fn recusam aqui, antes de qualquer .type() sobre
  // forma crua (o guarda antigo de upper chamava upper.type() sobre nulo: trap).
  const NormalizedBound lo_n = normalize_bound(lower);
  const NormalizedBound hi_n = normalize_bound(upper);
  if (!lo_n.valid || !hi_n.valid) return refused(FailureKind::InvalidArgument);
  const Expression lower_n = lo_n.form;
  const Expression upper_n = hi_n.form;
  // Limites não podem depender da variável ligada: Σ_{k=1}^{k} mistura a variável
  // ligada com a livre (e a fórmula passa a falar de k, não de um parâmetro).
  if (!calc_detail::free_of(lower_n, index) || !calc_detail::free_of(upper_n, index))
    return refused(FailureKind::InvalidArgument);
  // Faixa vazia concreta: nenhum termo. Decisão de limite (não de fórmula): a
  // identidade de Faulhaber F(hi) − F(lo−1) daria −(Σ_{hi+1}^{lo−1}), não 0 —
  // mesma convenção de evaluate_sum (soma vazia vale 0).
  if (lo_n.concrete && hi_n.concrete && hi_n.integer < lo_n.integer) return closed(number(0));
  // Telescópio 1/(k(k+1)): valor 1/lo − 1/(hi+1), com certificado g(k) = −1/k.
  // Polos em k=0 e k=−1: exige lower CONCRETO e faixa sem polo — lo≤0 só passa
  // quando hi é concreto < −1 (faixa inteira abaixo dos polos, ex. −3..−2).
  // lower simbólico nunca exclui lo∈{0,−1} → recusa.
  if (telescope_match(term, index)) {
    if (!lo_n.concrete || (lo_n.integer <= 0 && (!hi_n.concrete || hi_n.integer >= -1)))
      return refused(FailureKind::InvalidArgument);
    FiniteSumOutcome outcome = closed(expand(make_add(
        {make_pow(canon_rat_expr(Rational{lo_n.integer}), number(-1)),
         make_mul({number(-1), make_pow(make_add({upper_n, number(1)}), number(-1))})})));
    const Expression g = make_mul({number(-1), make_pow(index, number(-1))});
    const Expression shifted = substitute(g, {Replacement{index, make_add({index, number(1)})}});
    const Expression residual = expand(make_add({make_add({shifted, make_mul({number(-1), g})}),
                                                  make_mul({number(-1), term})}));
    FiniteSumCertificate cert;
    cert.g = g;
    // expand sozinho não funde pow(k²+k,-1) com pow(k,-1): a prova é simplify≡0
    // (mesmo canal de residuo_zero_estrutural da campanha de integração).
    cert.verified = equivalent(simplify(residual), number(0));
    // Sem a prova g(k+1)−g(k)=term, não se publica Closed: certificado não
    // verificado é ausência nomeada, não valor com carimbo falso.
    if (!cert.verified) return refused(FailureKind::NotSupported);
    outcome.certificate = cert;
    return with_range_condition(std::move(outcome), lo_n, hi_n);
  }
  if (const auto geo = geometric_match(term, index)) {
    // r=0 exige lo CONCRETO >= 1: 0^k com k<0 é 1/0^|k| (divisão por zero) e
    // 0^0 é indeterminado (DEC-09) — o primeiro termo não existe; 0^lo simbólico
    // não dobra e lo<0 não é excluível. (Faixa vazia já saiu acima.)
    if (geo->r.is_zero() && (!lo_n.concrete || lo_n.integer < 1))
      return refused(FailureKind::InvalidArgument);
    if (geo->r.is_one()) {
      const Expression count = make_add({make_add({upper_n, number(1)}), make_mul({number(-1), lower_n})});
      return with_range_condition(closed(expand(make_mul({canon_rat_expr(geo->a), count}))),
                                 lo_n, hi_n);
    }
    // Σ a·r^k = (a/(r−1))·(r^(hi+1) − r^lo), com coeficiente racional único.
    const auto coeff = canon_rat_div(geo->a, canon_rat_add(geo->r, Rational{-1}));
    if (!coeff) return refused(FailureKind::NotSupported);
    const Expression numerator = make_add(
        {make_pow(canon_rat_expr(geo->r), make_add({upper_n, number(1)})),
         make_mul({number(-1), make_pow(canon_rat_expr(geo->r), lower_n)})});
    // simplify (não só expand) remove o coeficiente 1 de mul(1, pow(...)).
    return with_range_condition(closed(simplify(make_mul({canon_rat_expr(*coeff), numerator}))),
                                lo_n, hi_n);
  }
  if (const auto coeff = polynomial_coeffs(term, index)) {
    // Coeficientes todos zero: o termo é identicamente 0 (incl. k−k após expand).
    if (std::all_of(coeff->begin(), coeff->end(), [](const Rational& c) { return c.is_zero(); }))
      return closed(number(0));
    // pow(index, 0) na faixa que inclui k=0: 0^0 é indeterminado (DEC-09).
    // lo simbólico nunca exclui k=0; lo concreto <= 0 só passa quando hi é
    // concreto < 0 (faixa inteira abaixo de 0, onde k^0 = 1).
    if (contains_pow_index_zero(term, index) &&
        (!lo_n.concrete || (lo_n.integer <= 0 && (!hi_n.concrete || hi_n.integer >= 0))))
      return refused(FailureKind::InvalidArgument);
    if (const auto value = polynomial_value(*coeff, index, lower_n, upper_n)) {
      if (hi_n.concrete) {
        // Avaliação exata quando o superior é concreto: dobra por expand e publica
        // o racional (ambos concretos) ou a forma já fechada em `lower` simbólico.
        const Expression evaluated = expand(*value);
        if (const auto r = evaluated.try_rational()) return closed(canon_rat_expr(*r));
        return with_range_condition(closed(evaluated), lo_n, hi_n);
      }
      return with_range_condition(closed(*value), lo_n, hi_n);
    }
  }
  return refused(FailureKind::NotSupported);
}

}  // namespace symmath
