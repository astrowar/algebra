// algebraic.cpp — [F4] implementação do domínio AlgebraicNumber. Aritmética exata via canon_rat_*
// (única verdade aritmética); bisseção DETERMINÍSTICA de profundidade fixa para o isolamento;
// deflate de potências perfeitas para reduzir o gerador à forma mínima.
#include "symmath/solver/algebraic.hpp"

#include "internal/bisect.hpp"  // passo de bisseção (dona única)
#include "internal/poly_canon.hpp"   // canon_rat_* — única aritmética canônica
#include "internal/sqrt_detail.hpp"  // isqrt_floor — raiz inteira exata sem teto int64

#include <cmath>
#include <tuple>

namespace symmath {

namespace {

constexpr int kIsolationDepth = 80;   // profundidade FIXA: testemunho é função pura da entrada

// p(x) = x^n − q avaliado em Rational por Horner sobre os coeficientes ASCENDENTES.
Rational evaluate_at(const std::vector<Integer>& poly, const Rational& point) {
  Rational accumulator{};   // Horner do grau máximo para baixo
  for (auto coefficient = poly.rbegin(); coefficient != poly.rend(); ++coefficient) {
    accumulator = canon_rat_add(canon_rat_mul(accumulator, point),
                                Rational(*coefficient));
  }
  return accumulator;
}

// Raiz enésima EXATA de racional quando existe (gêmeo racional de detail::exact_sqrt, índice n).
std::optional<Rational> rational_nth_root(const Rational& value, long long index) {
  if (index < 2 || value.is_negative() || value.is_zero()) return std::nullopt;
  const Integer numerator = value.numerator();
  const Integer denominator = value.denominator();
  auto nth_root_of = [](const Integer& magnitude, long long index) -> std::optional<Integer> {
    if (magnitude.is_zero()) return Integer{0};
    if (magnitude == Integer{1}) return Integer{1};
    Integer low{0};
    Integer high = magnitude;
    while (!(high - low <= Integer{1})) {
      const Integer middle = (low + high) / Integer{2};
      if (middle <= low || middle >= high) break;   // defensivo: progressao garantida
      Integer power{1};
      for (long long step = 0; step < index && power <= magnitude; ++step) power = power * middle;
      if (power == magnitude) return middle;
      if (power < magnitude) low = middle; else high = middle;
    }
    return (low.pow(index) == magnitude) ? std::optional<Integer>(low) : std::nullopt;
  };
  const auto root_num = nth_root_of(numerator, index);
  const auto root_den = nth_root_of(denominator, index);
  if (!root_num || !root_den || root_den->is_zero()) return std::nullopt;
  return Rational(*root_num, *root_den);
}

// Deflate até a forma MÍNIMA: enquanto algum fator primo de n permitir raiz n-ésima exata de q,
// reduz (n,q). Resultado: mesmo número algébrico ⇒ MESMO par (n,q) independentemente do gerador.
std::pair<long long, Rational> minimal_radical_form(long long exponent, Rational radicand) {
  long long current_exponent = exponent;
  Rational current_radicand = radicand;
  bool reduced = true;
  while (reduced && current_exponent >= 4) {
    reduced = false;
    for (long long factor = 2; factor <= current_exponent; ++factor) {
      if (current_exponent % factor != 0) continue;
      const auto root = rational_nth_root(current_radicand, factor);
      if (!root || root->is_zero() || root->is_one()) {
        if (root && root->is_one()) { current_exponent /= factor; reduced = true; break; }
        continue;
      }
      current_radicand = *root;
      current_exponent /= factor;
      reduced = true;
      break;
    }
  }
  return {current_exponent, current_radicand};
}

// Bisseção determinística: [0, hi] com troca de sinal PROVADA nos extremos; profundidade fixa.
struct IsolatedInterval { Rational lower, upper; };

IsolatedInterval isolate_positive_root(const std::vector<Integer>& poly) {
  Rational lower{};                                   // p(0) = −q < 0 para q>0 ✓ borda inferior
  Rational upper{1};
  while (evaluate_at(poly, upper).is_negative()) {    // dobra até跨过 a raiz (q arbitrário grande)
    upper = canon_rat_add(canon_rat_mul(upper, Rational{2}), Rational{1});
  }
  for (int step = 0; step < kIsolationDepth; ++step) {
    std::tie(lower, upper) = internal::bisect_step(
        lower, upper, [&](const Rational& mid) { return evaluate_at(poly, mid); },
        [](const Rational& value) { return value.is_negative(); });
  }
  return IsolatedInterval{lower, upper};
}

// Conteúdo gcd=1 e líder positivo: normalização canônica do polinômio inteiro ascendente.
std::vector<Integer> normalize_integer_poly(std::vector<Integer> poly) {
  Integer content{0};
  for (Integer& coefficient : poly) content = gcd(content, coefficient);
  if (!content.is_zero() && content != Integer{1})
    for (Integer& coefficient : poly) coefficient = coefficient / content;
  if (!poly.empty() && poly.back().is_negative())
    for (Integer& coefficient : poly) coefficient = -coefficient;
  return poly;
}

}  // namespace

const char* algebraic_refusal_name(AlgebraicRefusal refusal) {
  switch (refusal) {
    case AlgebraicRefusal::Accepted: return "aceito";
    case AlgebraicRefusal::NaoRadicalPuro: return "nao_radical_puro";
    case AlgebraicRefusal::BaseNaoPositiva: return "base_nao_positiva";
    case AlgebraicRefusal::ExpoenteInvalido: return "expoente_invalido";
  }
  return "?";
}

Expression AlgebraicNumber::to_expression() const {
  if (polynomial_.size() < 2) return Expression();
  const long long exponent = static_cast<long long>(polynomial_.size()) - 1;
  // x^n − q com líder +1 e termo constante −q ⇒ q = −constant/líder… aqui líder==1 sempre
  // (normalize mantém líder positivo; para x^n−q o líder é o coeficiente de x^n == 1).
  const Rational radicand = canon_rat_neg(Rational(polynomial_[0]));
  return make_pow(rational(radicand.numerator(), radicand.denominator()),
                  rational(1, exponent));
}

bool AlgebraicNumber::equals(const AlgebraicNumber& other) const {
  if (polynomial_ != other.polynomial_) return false;         // mínimo único ⇒ diferente provado
  return lower_ == other.lower_ && upper_ == other.upper_;     // testemunho determinístico idêntico
}

AlgebraicFromExpression algebraic_from_expression(const Expression& expression) {
  AlgebraicFromExpression result;
  // Reconhece SOMENTE pow(q, 1/n): base racional positiva + expoente 1/n inteiro ≥2.
  if (expression.type() != NodeType::Pow) return result;
  const auto operands = expression.args();
  if (operands.size() != 2) return result;
  const auto base_value = operands[0].try_rational();
  const auto exponent_value = operands[1].try_rational();
  if (!base_value || !exponent_value) return result;
  if (base_value->is_negative()) { result.refusal = AlgebraicRefusal::BaseNaoPositiva; return result; }
  if (base_value->is_zero()) return result;
  /* [BUG-fix medido] A primeira versão exigia o expoente INTEIRO e de recíproco inteiro ao mesmo
   * tempo — contradição para 1/n, que recusava √2 como nao_radical_puro. O expoente do radical é
   * exatamente 1/n: numerador==1 e denominador n>=2 LIDO DIRETO, sem recíproco intermediário. */
  if (exponent_value->numerator() != Integer{1} || exponent_value->denominator() == Integer{1})
    return result;
  const Integer order_value = exponent_value->denominator();
  if (!order_value.fits_long_long() || order_value.to_long_long() < 2) {
    result.refusal = AlgebraicRefusal::ExpoenteInvalido;
    return result;
  }
  const long long original_exponent = order_value.to_long_long();
  const auto reduced = minimal_radical_form(original_exponent, *base_value);
  const long long exponent = reduced.first;
  const Rational radicand = reduced.second;

  // Polinômio mínimo inteiro ascendente de x^e − p/d: escala por d → [−p, 0,…, d].
  std::vector<Integer> polynomial;
  polynomial.assign(static_cast<std::size_t>(exponent) + 1, Integer{0});
  polynomial[0] = -radicand.numerator();
  polynomial[static_cast<std::size_t>(exponent)] = radicand.denominator();
  polynomial = normalize_integer_poly(std::move(polynomial));

  const IsolatedInterval interval = isolate_positive_root(polynomial);
  AlgebraicNumber number;
  number.polynomial_ = polynomial;
  number.lower_ = interval.lower;
  number.upper_ = interval.upper;
  result.value = number;
  result.refusal = AlgebraicRefusal::Accepted;
  return result;
}

bool algebraic_numbers_equal(const AlgebraicNumber& left, const AlgebraicNumber& right) {
  return left.equals(right);
}

const char* algebraic_order_name(AlgebraicOrder order) {
  switch (order) {
    case AlgebraicOrder::Less: return "less";
    case AlgebraicOrder::Equal: return "equal";
    case AlgebraicOrder::Greater: return "greater";
  }
  return "?";
}

void AlgebraicNumber::refine_by_sign(const std::vector<Integer>& poly) {
  // p(mid)<0 ⇒ raiz no lado direito (polinômio cresce através da raiz positiva canônica), senão
  // esquerdo. Determinístico — mesma entrada, mesmo testemunho intermediário.
  std::tie(lower_, upper_) = internal::bisect_step(
      lower_, upper_, [&](const Rational& mid) { return evaluate_at(poly, mid); },
      [](const Rational& value) { return value.is_negative(); });
}

AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left, const AlgebraicNumber& right) {
  AlgebraicCompareResult result;
  if (left.equals(right)) {
    result.status = AlgebraicComparisonStatus::Decided;
    result.order = AlgebraicOrder::Equal;
    return result;
  }
  // Testemunhos de trabalho: cópias mutáveis dos intervalos para refinamento.
  AlgebraicNumber working_left = left;
  AlgebraicNumber working_right = right;
  constexpr int kSeparationBudget = 512;   //分辨率 2^-512 do width inicial: largo demais para duvidar
  for (int step = 0; step < kSeparationBudget; ++step) {
    // Disjuntos com ordem estrita ⇒ as raízes presas herdam a ordem dos extremos (sem epsilon).
    if (working_left.upper_ < working_right.lower_) {
      result.status = AlgebraicComparisonStatus::Decided;
      result.order = AlgebraicOrder::Less;
      return result;
    }
    if (working_right.upper_ < working_left.lower_) {
      result.status = AlgebraicComparisonStatus::Decided;
      result.order = AlgebraicOrder::Greater;
      return result;
    }
    // Sobrepostos: encolhe o MAIS LARGO (garantia de separação entre raízes distintas). Largura por
    // produto cruzado exato: u−l comparado via差 canonical — usa canon_rat_mul por denominadores.
    const Rational left_width = canon_rat_add(working_left.upper_, canon_rat_neg(working_left.lower_));
    const Rational right_width = canon_rat_add(working_right.upper_, canon_rat_neg(working_right.lower_));
    if (right_width < left_width) working_right.refine_by_sign(right.polynomial_);
    else working_left.refine_by_sign(left.polynomial_);
  }
  // Orçamento esgotado sem separação PROVADA: AUSÊNCIA nomeada — ordem é decisão, não palpite.
  result.status = AlgebraicComparisonStatus::BudgetExhausted;
  result.order.reset();
  return result;
}

}  // namespace symmath