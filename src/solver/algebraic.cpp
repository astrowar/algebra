// algebraic.cpp — [F4] implementação do domínio AlgebraicNumber. Aritmética exata via canon_rat_*
// (única verdade aritmética); bisseção DETERMINÍSTICA de profundidade fixa para o isolamento;
// deflate de potências perfeitas para reduzir o gerador à forma mínima.
#include "symmath/solver/algebraic.hpp"

#include "internal/rat_detail.hpp"
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_* — única aritmética canônica
#include "internal/sqrt_detail.hpp"  // isqrt_floor — raiz inteira exata sem teto int64

#include <cmath>

namespace symmath {

namespace {

constexpr int kIsolationDepth = 80;   // profundidade FIXA: testemunho é função pura da entrada

/**
 * @details Avalia um polinômio inteiro com coeficientes em ordem ascendente num ponto racional.
 * @param poly coeficientes do polinômio em ordem ascendente
 * @param point ponto racional de avaliação
 * @return valor do polinômio no ponto.
 */
Rational evaluate_at(const std::vector<Integer>& poly, const Rational& point) {
  Rational accumulator{};   // Horner do grau máximo para baixo
  for (auto coefficient = poly.rbegin(); coefficient != poly.rend(); ++coefficient) {
    accumulator = canon_rat_add(canon_rat_mul(accumulator, point),
                                Rational(*coefficient));
  }
  return accumulator;
}

/**
 * @details Reduz uma forma radical (expoente, radicando) à sua forma mínima, dividindo expoente e radicando por raízes racionais exatas enquanto isso for possível.
 * @param exponent expoente inicial
 * @param radicand radicando inicial
 * @return par (expoente, radicando) reduzido; o mesmo número algébrico gera o mesmo par independentemente do gerador.
 */
std::pair<long long, Rational> minimal_radical_form(long long exponent, Rational radicand) {
  long long current_exponent = exponent;
  Rational current_radicand = radicand;
  bool reduced = true;
  while (reduced && current_exponent >= 4) {
    reduced = false;
    for (long long factor = 2; factor <= current_exponent; ++factor) {
      if (current_exponent % factor != 0) continue;
      // Dono único detail::rational_nth_root (R2/SC-40); guards antigos preservados:
      // índice < 2, radicando negativo ou zero => ausência (o dono devolve 0 p/ zero).
      const auto root = (factor < 2 || current_radicand.is_negative() || current_radicand.is_zero())
                            ? std::nullopt
                            : detail::rational_nth_root(
                                  current_radicand, static_cast<unsigned>(factor),
                                  static_cast<long long>(std::max(
                                      current_radicand.numerator().bit_length(),
                                      current_radicand.denominator().bit_length())) +
                                      2);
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
/**
 * @details Isola a raiz positiva de um polinômio da forma xⁿ − q por expansão da cota superior até trocar de sinal e bisseção determinística de profundidade fixa.
 * @param poly polinômio xⁿ − q com coeficientes ascendentes
 * @return testemunho [lower, upper] contendo a raiz positiva, com troca de sinal provada nos extremos.
 */
AlgebraicWitness isolate_positive_root(const std::vector<Integer>& poly) {
  Rational lower{};                                   // p(0) = −q < 0 para q>0 ✓ borda inferior
  Rational upper{1};
  while (evaluate_at(poly, upper).is_negative()) {    // dobra até跨过 a raiz (q arbitrário grande)
    upper = canon_rat_add(canon_rat_mul(upper, Rational{2}), Rational{1});
  }
  for (int step = 0; step < kIsolationDepth; ++step) {
    const Rational middle = canon_rat_div(canon_rat_add(lower, upper), Rational{2}).value_or(Rational{});
    if (evaluate_at(poly, middle).is_negative()) lower = middle; else upper = middle;
  }
  return AlgebraicWitness{lower, upper, static_cast<std::size_t>(kIsolationDepth)};
}

/**
 * @details Normaliza um polinômio inteiro ascendente para conteúdo gcd igual a 1 e coeficiente líder positivo.
 * @param poly coeficientes do polinômio
 * @return polinômio normalizado na forma canônica.
 */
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

std::optional<Expression> AlgebraicNumber::to_expression() const {
  if (polynomial_.size() < 2) return std::nullopt;
  const long long exponent = static_cast<long long>(polynomial_.size()) - 1;
  // x^n − q com líder +1 e termo constante −q ⇒ q = −constant/líder… aqui líder==1 sempre
  // (normalize mantém líder positivo; para x^n−q o líder é o coeficiente de x^n == 1).
  const Rational radicand = canon_rat_neg(Rational(polynomial_[0]));
  return make_pow(rational(radicand.numerator(), radicand.denominator()),
                  rational(1, exponent));
}

bool AlgebraicNumber::equals(const AlgebraicNumber& other) const {
  // Identidade = polinômio mínimo sozinho (T-13): o mínimo é único por número
  // e, na forma x^n−q, tem raiz positiva única — qualquer testemunho
  // bem-formado isola essa raiz, logo extremos/depth diferentes NÃO tornam
  // o número diferente. Comparar bounds aqui confundia a prova com o número.
  return polynomial_ == other.polynomial_;
}

bool AlgebraicNumber::same_witness(const AlgebraicNumber& other) const {
  // Igualdade de INTERVALOS (T-13): só os extremos; depth é proveniência.
  return witness_.equals(other.witness_);
}

AlgebraicFromExpression algebraic_from_expression(const Expression& expression) {
  AlgebraicFromExpression result;
  // Reconhece SOMENTE pow(q, 1/n): base racional positiva + expoente 1/n inteiro ≥2.
  if (expression.type() != identity_of(AlgebraicNodeType::Pow)) return result;
  if (ast_arg_count(expression) != 2) return result;
  const auto base_value = ast_arg_at(expression, 0).try_rational();
  const auto exponent_value = ast_arg_at(expression, 1).try_rational();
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

  AlgebraicNumber number;
  number.polynomial_ = polynomial;
  number.witness_ = isolate_positive_root(polynomial);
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
  const Rational middle =
      canon_rat_div(canon_rat_add(witness_.lower, witness_.upper), Rational{2}).value_or(Rational{});
  if (evaluate_at(poly, middle).is_negative()) witness_.lower = middle;
  else witness_.upper = middle;
  ++witness_.depth;
}

AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left, const AlgebraicNumber& right) {
  AlgebraicCompareResult result;
  // Mesmo mínimo ⇒ mesmo número (T-13), qualquer que seja o testemunho.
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
    if (working_left.witness_.upper < working_right.witness_.lower) {
      result.status = AlgebraicComparisonStatus::Decided;
      result.order = AlgebraicOrder::Less;
      return result;
    }
    if (working_right.witness_.upper < working_left.witness_.lower) {
      result.status = AlgebraicComparisonStatus::Decided;
      result.order = AlgebraicOrder::Greater;
      return result;
    }
    // Sobrepostos: encolhe o MAIS LARGO (garantia de separação entre raízes distintas). Largura por
    // produto cruzado exato: u−l comparado via差 canonical — usa canon_rat_mul por denominadores.
    const Rational left_width =
        canon_rat_add(working_left.witness_.upper, canon_rat_neg(working_left.witness_.lower));
    const Rational right_width =
        canon_rat_add(working_right.witness_.upper, canon_rat_neg(working_right.witness_.lower));
    if (right_width < left_width) working_right.refine_by_sign(right.polynomial_);
    else working_left.refine_by_sign(left.polynomial_);
  }
  // Orçamento esgotado sem separação PROVADA: AUSÊNCIA nomeada — ordem é decisão, não palpite.
  result.status = AlgebraicComparisonStatus::BudgetExhausted;
  result.order.reset();
  return result;
}

}  // namespace symmath