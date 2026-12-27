// interval.cpp — [F5] aritmética intervalar fechada em Q. Toda decisão de valor passa pela ordem
// exata de Rational (produto cruzado, sem estimativa); toda ausência é nomeada.
#include "symmath/core/interval.hpp"

#include "internal/poly_canon.hpp"   // canon_rat_* — única verdade aritmética
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt — prova de quadratura perfeita

namespace symmath {

namespace {

/**
 * @details Retorna o menor de dois racionais.
 * @param a Primeiro racional.
 * @param b Segundo racional.
 * @return Menor valor.
 */
Rational min_of(const Rational& a, const Rational& b) { return a < b ? a : b; }
/**
 * @details Retorna o maior de dois racionais.
 * @param a Primeiro racional.
 * @param b Segundo racional.
 * @return Maior valor.
 */
Rational max_of(const Rational& a, const Rational& b) { return b < a ? a : b; }

}  // namespace

const char* interval_refusal_name(IntervalRefusal refusal) {
  switch (refusal) {
    case IntervalRefusal::Accepted: return "aceito";
    case IntervalRefusal::OrdemInvalida: return "ordem_invalida";
    case IntervalRefusal::ZeroNoIntervalo: return "zero_no_intervalo";
    case IntervalRefusal::RaizNaoPerfeita: return "raiz_nao_perfeita";
  }
  return "?";
}

std::optional<RationalInterval> RationalInterval::build(Rational lower, Rational upper) {
  if (upper < lower) return std::nullopt;   // invariante do tipo: par invertido NÃO existe
  RationalInterval interval;
  interval.lower_ = std::move(lower);
  interval.upper_ = std::move(upper);
  return interval;
}

bool interval_order_valid(const Rational& lower, const Rational& upper) { return !(upper < lower); }

RationalInterval RationalInterval::add(const RationalInterval& other) const {
  // Sonoridade PROVADA por composição finita: menor soma de extremos..maior soma de extremos
  // contém TODA soma a+b com a∈A, b∈B (monotonicidade da soma em Q).
  RationalInterval result;
  result.lower_ = canon_rat_add(lower_, other.lower_);
  result.upper_ = canon_rat_add(upper_, other.upper_);
  return result;
}

RationalInterval RationalInterval::neg() const {
  RationalInterval result;
  result.lower_ = canon_rat_neg(upper_);
  result.upper_ = canon_rat_neg(lower_);
  return result;
}

RationalInterval RationalInterval::sub(const RationalInterval& other) const {
  return add(other.neg());   // a − B ≡ A + (−B): uma só verdade para a subtração
}

RationalInterval RationalInterval::mul(const RationalInterval& other) const {
  // Produto é binômino bilinear: o extremo do conjunto está entre os 4 produtos de extremos;
  // mínimo/máximo EXATOS desses 4 contêm o produto verdadeiro (sinal coberto pelos próprios
  // produtos — nenhum caso especial, apenas ordenação exata).
  const Rational candidates[4] = {
      canon_rat_mul(lower_, other.lower_),
      canon_rat_mul(lower_, other.upper_),
      canon_rat_mul(upper_, other.lower_),
      canon_rat_mul(upper_, other.upper_),
  };
  RationalInterval result;
  result.lower_ = min_of(candidates[0], min_of(candidates[1], min_of(candidates[2], candidates[3])));
  result.upper_ = max_of(candidates[0], max_of(candidates[1], max_of(candidates[2], candidates[3])));
  return result;
}

RationalInterval RationalInterval::scale(const Rational& factor) const {
  RationalInterval point;                 // ponto exato: multiplicação por escalar fecha em Q
  point.lower_ = factor;
  point.upper_ = factor;
  return mul(point);
}

// Teto de expoente para pow(): o laço multiplica racionais exatos a cada
// passo, cujos numeradores crescem sem bound — sem teto, exponent grande
// (ex.: 1e8) loopa indefinidamente. Mesma disciplina de recusa por teto
// dos demais caminhos exatos (exact_power ≤64, integer_root ≤4096).
constexpr long long kPowExponentCap = 1024;

std::optional<RationalInterval> RationalInterval::pow(long long exponent) const {
  if (exponent < 0 || exponent > kPowExponentCap) return std::nullopt;   // expoente negativo pode abrir fora de Q (1/x^n): ausente; acima do teto: ausência honesta
  if (exponent == 0) {
    RationalInterval unit;
    unit.lower_ = Rational{1};
    unit.upper_ = Rational{1};
    return unit;
  }
  RationalInterval accumulator;                  // ponto 1 × n vezes
  accumulator.lower_ = Rational{1};
  accumulator.upper_ = Rational{1};
  for (long long step = 0; step < exponent; ++step) accumulator = accumulator.mul(*this);
  return accumulator;
}

std::optional<RationalInterval> RationalInterval::div(const RationalInterval& other) const {
  if (other.contains(Rational{})) return std::nullopt;   // divisor COM zero: inválido por construção
  /* Inverso de intervalo SEM zero: x↦1/x INVERTE a ordem entre os extremos (vale nos dois sinais:
   * [l,u] com 0∉[l,u] contíguo ⇒ [1/u, 1/l] preservando lower≤upper — medido em ambos os ramos). */
  RationalInterval reciprocal;
  reciprocal.lower_ = canon_rat_div(Rational{1}, other.upper_).value_or(Rational{});
  reciprocal.upper_ = canon_rat_div(Rational{1}, other.lower_).value_or(Rational{});
  if (reciprocal.upper_ < reciprocal.lower_)
    std::swap(reciprocal.lower_, reciprocal.upper_);   // guarda defensiva: ordem sempre válida
  return std::optional<RationalInterval>(mul(reciprocal));
}

std::optional<RationalInterval> RationalInterval::sqrt() const {
  const auto root_lower = detail::exact_sqrt(lower_);
  const auto root_upper = detail::exact_sqrt(upper_);
  if (!root_lower || !root_upper) return std::nullopt;   // √ irracional fora de Q: recusa nomeada
  RationalInterval result;
  result.lower_ = *root_lower;
  result.upper_ = *root_upper;
  return result;
}

bool RationalInterval::disjoint(const RationalInterval& other) const {
  // disjuntos ⟺ upper < other.lower OU other.upper < lower — duas recusas de ordem ESTRITA.
  return upper_ < other.lower_ || other.upper_ < lower_;
}

bool RationalInterval::overlaps(const RationalInterval& other) const { return !disjoint(other); }

std::optional<RationalInterval> RationalInterval::intersection(const RationalInterval& other) const {
  const Rational low = max_of(lower_, other.lower_);
  const Rational high = min_of(upper_, other.upper_);
  auto intersection_value = build(low, high);
  if (!intersection_value.has_value()) return std::nullopt;   // interseção VAZIA = ausência tipada
  return intersection_value;
}

bool RationalInterval::contains(const Rational& point) const {
  return !(point < lower_) && !(upper_ < point);     // l ≤ x ≤ u por duas recusas de ordem estrita
}

}  // namespace symmath