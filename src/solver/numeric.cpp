// Camada de projeção numérica — FRENTE B (gap F10 fechado). Ver include/symmath/solver/numeric.hpp.
//
// Os três pontos de entrada deixaram de ser stub e ligam-se ao machinery REAL do núcleo numérico:
//   * bounded_roots[_outcome]  -> nroots (varredura de sinais + bisseção racional com cota RIGOROSA,
//                                deflation de raízes múltiplas incluída). Desde NUM-04/D-complex-2
//                                nroots também fecha pares conjugados de QUADRÁTICAS (disc<0, raiz
//                                em Q) por fórmula exata; a projeção cá continua sendo REAIS-ONLY:
//                                testemunhas com im≠0 ficam fora (BoundedValue não tem slot
//                                imaginário e include/ é fora do escopo desta missão — o conjunto
//                                completo vive em symmath::nroots/RootsResult);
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
#include "numeric/num_detail.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/numeric/integrate.hpp"
#include "symmath/numeric/roots.hpp"

namespace symmath {

namespace numeric {

namespace {

using num_detail::equation_as_function;
using num_detail::free_symbol_ids;

Rational rat_sub(const Rational& a, const Rational& b) {
  return canon_rat_add(a, canon_rat_neg(b));
}

Rational rat_add(const Rational& a, const Rational& b) { return canon_rat_add(a, b); }
Rational halved(const Rational& value) {
  return canon_rat_div(value, Rational(2)).value_or(value);
}

// [lower, upper] simétrico em torno de value com raio = error; só para valor RASTREADO.
BoundedValue interval_of(const Approximation& approximation) {
  BoundedValue bounded;
  if (!approximation.trustworthy()) return bounded;   // ausência explícita (defaults tipados)
  bounded.midpoint = canon_rat_expr(approximation.value);
  bounded.lower = canon_rat_expr(rat_sub(approximation.value, approximation.error));
  bounded.upper = canon_rat_expr(rat_add(approximation.value, approximation.error));
  bounded.converged = true;
  bounded.bound = approximation.bound;
  return bounded;
}

// Variável coordenada da equação: unknowns[i] quando presente; senão o símbolo livre ÚNICO da
// própria equação. Ambígua (zero ou duas variáveis) => nullopt: ausência, nunca palpite.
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

SeedResult seed_bracket(const Expression& func, const Expression& var, const Rational& estimate) {
  SeedResult result;
  Rational width(1);
  for (int round = 0; round < 64; ++round) {
    const Rational lo = rat_sub(estimate, width);
    const Rational hi = rat_add(estimate, width);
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
    const RootsResult swept = nroots(*func, *var);
    if (is_failure(swept.failure) && aggregate == FailureKind::None) aggregate = swept.failure;
    for (const auto& root : swept.roots) {
      // D-complex-2: BoundedValue carrega só intervalo REAL; testemunha com parte imaginária
      // viva NÃO é projetada aqui (ausência tipada — nunca se descarta o im em silêncio).
      const bool purely_real = root.im.value.is_zero() && root.im.error.is_zero() &&
                               root.im.bound == BoundKind::Rigorous;
      if (!purely_real) continue;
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
  if (!func || !estimate)
    reject("bracketed_root: exige equação amostrável e estimativa racional");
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
  const auto lo = from.try_rational();
  const auto hi = to.try_rational();
  BoundedValue absent;
  if (!lo || !hi) return absent;                        // bordas fora de Q: ausência tipada
  if (!(*lo < *hi)) {                                  // ordem invertida: entrada inválida tipada
    absent.status = NumericStatus::GoalNotReached;
    absent.failure = FailureKind::InvalidArgument;
    return absent;
  }
  const NIntegrationResult integral =
      nintegrate(expression, {IteratedRange{variable, from, to}});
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
  return Approximation{*mid, halved(rat_sub(*upper, *lower)), bounded.bound};
}

Approximation to_approximation(const BoundedValue& bounded) { return approximation_of(bounded); }

}  // namespace numeric

}  // namespace symmath