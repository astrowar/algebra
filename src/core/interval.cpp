// interval.cpp — [F5] aritmética intervalar fechada em Q. Toda decisão de valor passa pela ordem
// exata de Rational (produto cruzado, sem estimativa); toda ausência é nomeada.
#include "symmath/core/interval.hpp"

#include "internal/poly_canon.hpp"   // canon_rat_* — única verdade aritmética
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt — prova de quadratura perfeita
#include "internal/unreachable.hpp"  // SYMMATH_UNREACHABLE — mapeamento exaustivo refusal->FailureKind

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

/** @details IntervalResult de sucesso: value presente, refusal Accepted, failure None. */
IntervalResult accepted_result(RationalInterval value) {
  IntervalResult result;
  result.value = std::move(value);
  result.refusal = IntervalRefusal::Accepted;
  result.failure = FailureKind::None;
  return result;
}
/** @details IntervalResult de recusa: value ausente, refusal nomeado, failure mapeado. */
IntervalResult refused_result(IntervalRefusal refusal) {
  IntervalResult result;
  result.refusal = refusal;
  result.failure = interval_refusal_failure_kind(refusal);
  return result;
}

}  // namespace

const char* interval_refusal_name(IntervalRefusal refusal) {
  switch (refusal) {
    case IntervalRefusal::Accepted: return "aceito";
    case IntervalRefusal::OrdemInvalida: return "ordem_invalida";
    case IntervalRefusal::ZeroNoIntervalo: return "zero_no_intervalo";
    case IntervalRefusal::RaizNaoPerfeita: return "raiz_nao_perfeita";
    case IntervalRefusal::ExpoenteNegativo: return "expoente_negativo";
    case IntervalRefusal::ExpoenteAcimaDoTeto: return "expoente_acima_do_teto";
    case IntervalRefusal::InterseccaoVazia: return "interseccao_vazia";
  }
  return "?";
}

FailureKind interval_refusal_failure_kind(IntervalRefusal refusal) {
  switch (refusal) {
    case IntervalRefusal::Accepted: return FailureKind::None;
    case IntervalRefusal::OrdemInvalida: return FailureKind::InvalidArgument;
    case IntervalRefusal::ZeroNoIntervalo: return FailureKind::InvalidArgument;
    case IntervalRefusal::RaizNaoPerfeita: return FailureKind::NotSupported;
    case IntervalRefusal::ExpoenteNegativo: return FailureKind::InvalidArgument;
    case IntervalRefusal::ExpoenteAcimaDoTeto: return FailureKind::BudgetExhausted;
    // Interseccao vazia e ausencia PROVADA (disjuntos), nao falha: kind None.
    case IntervalRefusal::InterseccaoVazia: return FailureKind::None;
  }
  SYMMATH_UNREACHABLE("interval_refusal_failure_kind");
}

IntervalResult RationalInterval::build_report(Rational lower, Rational upper) {
  if (upper < lower) return refused_result(IntervalRefusal::OrdemInvalida);
  RationalInterval interval;
  interval.lower_ = std::move(lower);
  interval.upper_ = std::move(upper);
  return accepted_result(std::move(interval));
}

std::optional<RationalInterval> RationalInterval::build(Rational lower, Rational upper) {
  return build_report(std::move(lower), std::move(upper)).value;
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

IntervalResult RationalInterval::pow_report(long long exponent) const {
  if (exponent < 0) return refused_result(IntervalRefusal::ExpoenteNegativo);
  if (exponent > kPowExponentCap) return refused_result(IntervalRefusal::ExpoenteAcimaDoTeto);
  if (exponent == 0) {
    RationalInterval unit;
    unit.lower_ = Rational{1};
    unit.upper_ = Rational{1};
    return accepted_result(std::move(unit));
  }
  RationalInterval accumulator;                  // ponto 1 × n vezes
  accumulator.lower_ = Rational{1};
  accumulator.upper_ = Rational{1};
  for (long long step = 0; step < exponent; ++step) accumulator = accumulator.mul(*this);
  return accepted_result(std::move(accumulator));
}

std::optional<RationalInterval> RationalInterval::pow(long long exponent) const {
  return pow_report(exponent).value;
}

IntervalResult RationalInterval::div_report(const RationalInterval& other) const {
  if (other.contains(Rational{})) return refused_result(IntervalRefusal::ZeroNoIntervalo);
  /* Inverso de intervalo SEM zero: x↦1/x INVERTE a ordem entre os extremos (vale nos dois sinais:
   * [l,u] com 0∉[l,u] contíguo ⇒ [1/u, 1/l] preservando lower≤upper — medido em ambos os ramos). */
  const auto inv_upper = canon_rat_div(Rational{1}, other.upper_);
  const auto inv_lower = canon_rat_div(Rational{1}, other.lower_);
  // Propaga a falha de canon_rat_div em vez de value_or(Rational{}): um
  // reciproco ausente e recusa nomeada, nunca um zero fabricado (o unico
  // motivo de nullopt aqui e extremo zero, ja coberto pelo gate acima).
  if (!inv_upper || !inv_lower) return refused_result(IntervalRefusal::ZeroNoIntervalo);
  RationalInterval reciprocal;
  reciprocal.lower_ = min_of(*inv_upper, *inv_lower);
  reciprocal.upper_ = max_of(*inv_upper, *inv_lower);
  return accepted_result(mul(reciprocal));
}

std::optional<RationalInterval> RationalInterval::div(const RationalInterval& other) const {
  return div_report(other).value;
}

IntervalResult RationalInterval::sqrt_report() const {
  const auto root_lower = detail::exact_sqrt(lower_);
  const auto root_upper = detail::exact_sqrt(upper_);
  if (!root_lower || !root_upper) return refused_result(IntervalRefusal::RaizNaoPerfeita);
  RationalInterval result;
  result.lower_ = *root_lower;
  result.upper_ = *root_upper;
  return accepted_result(std::move(result));
}

std::optional<RationalInterval> RationalInterval::sqrt() const { return sqrt_report().value; }

bool RationalInterval::disjoint(const RationalInterval& other) const {
  // disjuntos ⟺ upper < other.lower OU other.upper < lower — duas recusas de ordem ESTRITA.
  return upper_ < other.lower_ || other.upper_ < lower_;
}

bool RationalInterval::overlaps(const RationalInterval& other) const { return !disjoint(other); }

IntervalResult RationalInterval::intersection_report(const RationalInterval& other) const {
  const Rational low = max_of(lower_, other.lower_);
  const Rational high = min_of(upper_, other.upper_);
  if (high < low) return refused_result(IntervalRefusal::InterseccaoVazia);
  RationalInterval result;
  result.lower_ = std::move(low);
  result.upper_ = std::move(high);
  return accepted_result(std::move(result));
}

std::optional<RationalInterval> RationalInterval::intersection(const RationalInterval& other) const {
  return intersection_report(other).value;
}

bool RationalInterval::contains(const Rational& point) const {
  return !(point < lower_) && !(upper_ < point);     // l ≤ x ≤ u por duas recusas de ordem estrita
}

}  // namespace symmath
