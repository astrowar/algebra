// Camada de projeção numérica — FRENTE B (gap F10 fechado). Ver include/symmath/solver/numeric.hpp.
//
// Os três pontos de entrada deixaram de ser stub e ligam-se ao machinery REAL do núcleo numérico:
//   * bounded_roots[_outcome]  -> n_roots (varredura de sinais + bisseção racional com cota RIGOROSA,
//                                deflation de raízes múltiplas incluída). Desde NUM-04/D-complex-2
//                                n_roots também fecha pares conjugados de QUADRÁTICAS (disc<0, raiz
//                                em Q) por fórmula exata; a projeção cá continua sendo REAIS-ONLY:
//                                testemunhas com im≠0 ficam fora (BoundedValue não tem slot
//                                imaginário e include/ é fora do escopo desta missão — o conjunto
//                                completo vive em symmath::n_roots/RootsResult);
//   * bracketed_root           -> expansão de bracket verificável por volta da estimativa + bisseção;
//   * definite_integral        -> Simpson adaptativo de src/numeric/integrate.cpp (cota Estimated).
// O canal de falha vive nos campos ADITIVOS de BoundedValue (failure/status/bound): "não suportado"
// é distinguível de "vazio" sem convenção silenciosa. A aritmética racional usa exclusivamente
// internal/poly_canon (canon_rat_*), a única verdade de Q do projeto.
#include "symmath/solver/numeric.hpp"

#include <cstddef>
#include <optional>
#include <vector>

#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "numeric/num_detail.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/numeric/integrate.hpp"
#include "symmath/numeric/roots.hpp"

namespace symmath {

namespace numeric {

namespace {

using num_detail::equation_as_function;
using num_detail::free_symbol_ids;


/**
 * @details Converte uma aproximação rastreada num intervalo simétrico em torno de seu valor, com raio igual ao erro.
 * @param approximation aproximação a converter
 * @return valor limitado com cotas [value − error, value + error]; defaults tipados de ausência quando a aproximação não é confiável.
 */
BoundedValue interval_of(const Approximation& approximation) {
  BoundedValue bounded;
  if (!approximation.trustworthy()) return bounded;   // ausência explícita (defaults tipados)
  bounded.midpoint = canon_rat_expr(approximation.value);
  bounded.lower = canon_rat_expr(detail::rat_sub(approximation.value, approximation.error));
  bounded.upper = canon_rat_expr(canon_rat_add(approximation.value, approximation.error));
  bounded.converged = true;
  bounded.bound = approximation.bound;
  return bounded;
}

/**
 * @details Determina a variável coordenada de uma equação: a incógnita pareada quando há uma, senão o único símbolo livre da própria equação.
 * @param equation equação a inspecionar
 * @param unknowns incógnitas pareadas
 * @param index posição da equação
 * @return variável coordenada, ou nullopt quando há zero ou mais de uma variável livre (ambiguidade nunca resolvida por palpite).
 */
std::optional<Expression> coordinate_variable(const Expression& equation,
                                             const std::vector<Expression>& unknowns,
                                             std::size_t index) {
  if (index < unknowns.size()) return unknowns[index];
  const auto ids = free_symbol_ids(equation);
  if (ids.size() != 1) return std::nullopt;
  return symbol(ids[0]);
}

// Expande [est-width, est+width] dobrando width até achar bracket UTILIZÁVEL: sinal trocado
// (Bolzano) ou borda com zero exato (raiz verificável). Sem amostragem ou sem bracket em 64
// doubling rounds => motivo tipado, nunca retorno mudo.
enum class SeedStatus { Found, NotSampleable, NoBracket };

struct SeedResult {
  SeedStatus status = SeedStatus::NoBracket;
  Rational lo;
  Rational hi;
};

/**
 * @details Procura um bracket verificável em torno de uma estimativa racional, expandindo a largura até encontrar troca de sinal ou atingir o limite de tentativas.
 * @param func função a amostrar
 * @param var variável da função
 * @param estimate estimativa racional central
 * @return bracket encontrado com extremidades de sinal oposto; status de não amostrável quando a avaliação falha, ou ausência de bracket quando nenhum é demonstrável perto da estimativa.
 */
SeedResult seed_bracket(const Expression& func, const Expression& var, const Rational& estimate) {
  SeedResult result;
  Rational width(1);
  for (int round = 0; round < 64; ++round) {
    const Rational lo = detail::rat_sub(estimate, width);
    const Rational hi = canon_rat_add(estimate, width);
    const auto flo = num_detail::eval_exact(func, var, lo);
    const auto fhi = num_detail::eval_exact(func, var, hi);
    if (!flo || !fhi) { result.status = SeedStatus::NotSampleable; return result; }
    if (flo->is_zero() || fhi->is_zero() || flo->sign() != fhi->sign()) {
      result.status = SeedStatus::Found;
      result.lo = lo;
      result.hi = hi;
      return result;
    }
    width = canon_rat_mul(width, Rational(2));
  }
  return result;   // NoBracket: nenhum bracket demonstrável perto da estimativa
}

/**
 * @details Converte uma testemunha de busca de raiz num valor limitado, propagando seu status e falha.
 * @param witness resultado da busca de raiz
 * @return valor limitado com intervalo derivado do ponto encontrado, ou ausência tipada com status/failure da testemunha quando não há ponto.
 */
BoundedValue witnessed_value(const FindRootResult& witness) {
  if (witness.point.empty()) {
    BoundedValue absent;
    absent.status = witness.status;
    absent.failure = witness.failure;
    return absent;
  }
  BoundedValue bounded = interval_of(witness.point[0].re);
  bounded.status = witness.status;
  bounded.failure = witness.failure;
  return bounded;
}

}  // namespace

std::vector<BoundedValue> bounded_roots(const std::vector<Expression>& equations,
                                        const std::vector<Expression>& unknowns) {
  return bounded_roots_outcome(equations, unknowns).roots;
}

BoundedRootsOutcome bounded_roots_outcome(const std::vector<Expression>& equations,
                                          const std::vector<Expression>& unknowns) {
  BoundedRootsOutcome outcome;
  if (equations.empty()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.status = NumericStatus::GoalNotReached;
    return outcome;
  }
  FailureKind aggregate = FailureKind::None;
  for (std::size_t i = 0; i < equations.size(); ++i) {
    const auto var = coordinate_variable(equations[i], unknowns, i);
    if (!var) { aggregate = FailureKind::NotSupported; continue; }
    const auto func = num_detail::equation_as_function(equations[i]);
    if (!func) { aggregate = FailureKind::NotSupported; continue; }   // forma não amostrável
    const RootsResult swept = n_roots(*func, *var);
    if (is_failure(swept.failure) && aggregate == FailureKind::None) aggregate = swept.failure;
    for (const auto& root : swept.roots) {
      // D-complex-2: BoundedValue carrega só intervalo REAL; testemunha com parte imaginária
      // viva NÃO é projetada aqui (ausência tipada — nunca se descarta o im em silêncio).
      const bool purely_real = root.im.value.is_zero() && root.im.error.is_zero() &&
                               root.im.bound == BoundKind::Rigorous;
      if (!purely_real) continue;
// REVIEW(defect)[likely]: interval_of returns default (untrustworthy) BoundedValue, but status/failure are overwritten unconditionally; expected preserve converged=false / failure.
      BoundedValue bounded = interval_of(root.re);
      bounded.status = NumericStatus::Converged;
      bounded.failure = FailureKind::None;
      outcome.roots.push_back(bounded);
    }
  }
  outcome.status = aggregate == FailureKind::None ? NumericStatus::Converged
                                                  : NumericStatus::GoalNotReached;
  outcome.failure = aggregate;
  return outcome;
}

BoundedValue bracketed_root(const Expression& equation, const Expression& unknown,
                            const Expression& initial_estimate) {
  const auto func = equation_as_function(equation);
  const auto estimate = initial_estimate.try_rational();
  if (!func || !estimate) {
    BoundedValue absent;
    absent.status = NumericStatus::GoalNotReached;
    absent.failure = FailureKind::InvalidArgument;
    return absent;
  }
  const SeedResult seeded = seed_bracket(*func, unknown, *estimate);
  if (seeded.status == SeedStatus::NotSampleable) {
    BoundedValue absent;
    absent.status = NumericStatus::GoalNotReached;
    absent.failure = FailureKind::NotSupported;
    return absent;
  }
  if (seeded.status == SeedStatus::NoBracket) {
    BoundedValue absent;
    absent.status = NumericStatus::GoalNotReached;
    absent.failure = FailureKind::InvalidArgument;
    return absent;
  }
  const FindRootResult witness =
      find_root_bracketed(*func, unknown, seeded.lo, seeded.hi);
  return witnessed_value(witness);
}

BoundedValue definite_integral(const Expression& expression, const Expression& variable,
                               const Expression& from, const Expression& to) {
  // Bordas Rational ou Approximate (digitize_bound de n_integrate aceita ambas).
  const auto bound_double = [](const Expression& b) -> std::optional<double> {
    if (const auto r = b.try_rational())
      return num_detail::rational_to_double(*r);
    if (b.type() == identity_of(NumericNodeType::Approximate)) return b.numeric_payload();
    return std::nullopt;
  };
  const auto lo = bound_double(from);
  const auto hi = bound_double(to);
  BoundedValue absent;
  if (!lo || !hi) return absent;                        // bordas fora de Q/double: ausência tipada
  if (!(*lo < *hi)) {                                  // ordem invertida: entrada inválida tipada
    absent.status = NumericStatus::GoalNotReached;
    absent.failure = FailureKind::InvalidArgument;
    return absent;
  }
  const NIntegrationResult integral =
      n_integrate(expression, {IteratedRange{variable, from, to}});
  BoundedValue bounded = interval_of(integral.value);
  bounded.status = integral.status;
  bounded.failure = integral.failure;
  return bounded;
}

// Conversor canônico da DEC-07=B: a ÚNICA fórmula codificada de [lower,upper] → Approximation.
// BoundKind é PRESERVADO — nenhuma promoção: nem Estimated→Rigorous, nem Unknown→Rigorous.
Approximation approximation_of(const BoundedValue& bounded) {
  if (!bounded.converged) return Approximation{};        // sem convergência jamais herda prova
  const auto mid = bounded.midpoint.try_rational();
  const auto lower = bounded.lower.try_rational();
  const auto upper = bounded.upper.try_rational();
  if (!mid || !lower || !upper) return Approximation{};  // pontas fora de Q: ausência honesta
// REVIEW(contract)[confirmed]: bounded.bound == Unknown is not checked, so Approximation{mid, half-width, Unknown} is returned; expected absence as documented.
  return Approximation{*mid, detail::rat_half(detail::rat_sub(*upper, *lower)), bounded.bound};
}


}  // namespace numeric

}  // namespace symmath