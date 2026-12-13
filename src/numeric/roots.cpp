// Raízes por método numérico — implementações da FASE 5b. Ver include/symmath/numeric/roots.hpp.
//
// Caminho com PROVA: bisseção racional sobre bordas de sinal trocado (Bolzano: mudança de sinal +
// continuidade pressuposta e documentada dá cota RIGOROSA = meia-largura do intervalo final). Os
// demais caminhos são Unknown por construção: Newton devolve a testemunha com o último passo a
// título informativo e BoundKind::Unknown — sem cota posterior justificada não há Rigorous alegável
// (D10/D29). Zero EXATO encontrado em qualquer caminho é verificável por substituição direta e sai
// como cota zero Rigorous. nroots fecha o conjunto apenas quando raízes DISTINTAS == grau (logo
// todas simples e todas encontradas), independentemente da resolução da grade de varredura.
#include "symmath/numeric/roots.hpp"

#include <map>
#include <utility>
#include <vector>

#include "internal/poly_canon.hpp"
#include "num_detail.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/assumptions.hpp"

namespace symmath {

namespace {

using num_detail::eval_exact;

Rational rat_abs(const Rational& value) { return value.is_negative() ? canon_rat_neg(value) : value; }

Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_add(a, canon_rat_neg(b)); }

long long effective_digits(const NumericOptions& options) {
  long long digits = options.working_digits;
  if (digits < 1) digits = 1;
  if (digits > 15) digits = 15;   // teto da ilha de representação
  return digits;
}

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

Rational halved(const Rational& value) { return canon_rat_div(value, Rational(2)).value_or(value); }

ComplexApproximation real_witness(const Rational& value, const Rational& error, BoundKind kind) {
  const Approximation re{value, error, kind};
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}

FindRootResult witness_result(const Rational& value, const Rational& error, BoundKind kind,
                              NumericStatus status, FailureKind failure, long long evaluations) {
  FindRootResult result;
  result.point.push_back(real_witness(value, error, kind));
  result.iterations = evaluations;
  result.evaluations = evaluations;
  result.status = status;
  result.failure = failure;
  return result;
}

FindRootResult absent_root(FailureKind failure, NumericStatus status, long long evaluations) {
  FindRootResult result;
  result.status = status;
  result.failure = failure;
  result.evaluations = evaluations;
  return result;
}

// Bisseção clássica com invariante f(lo)*f(hi) < 0 garantido pelo chamador. Zero exato encerra com
// cota zero (raiz EXATA). Orçamento esgotado preserva a cota (ainda é o intervalo corrente).
struct BracketWitness {
  Rational value;
  Rational error;                 // |raiz - value| <= error, PROVADO sob continuidade + sinal trocado
  long long evaluations = 0;
  bool budget_hit = false;
};

BracketWitness bisect(const Expression& func, const Expression& var, Rational lo, Rational hi,
                      Rational flo, const Rational& tol, long long& budget) {
  const Rational two(2);
  BracketWitness witness;
  witness.value = halved(canon_rat_add(lo, hi));
  witness.error = halved(rat_sub(hi, lo));
  while (!(rat_sub(hi, lo) <= tol) && budget > 0) {
    const Rational mid = halved(canon_rat_add(lo, hi));
    const auto fmid = eval_exact(func, var, mid);
    --budget;
    witness.evaluations++;
    if (!fmid) { witness.budget_hit = true; break; }     // não amostrável: para com a cota atual
    if (fmid->is_zero()) return BracketWitness{*fmid, Rational(0), witness.evaluations, false};
    if (flo.is_negative() == fmid->is_negative()) { lo = mid; flo = *fmid; }
    else { hi = mid; }
    witness.value = halved(canon_rat_add(lo, hi));
    witness.error = halved(rat_sub(hi, lo));
  }
  witness.budget_hit = witness.budget_hit || !(rat_sub(hi, lo) <= tol);
  return witness;
}

// Polinômio univariado lido pela camada canônica compartilhada: grau + expoente -> coeficiente.
std::optional<std::pair<long long, std::map<long long, Rational>>>
univariate_view(const Expression& polynomial, const Expression& variable) {
  CanonBudget budget{4096};
  const auto key = canon_atom_key(variable, budget);
  if (!key) return std::nullopt;
  const auto poly = canon_polynomial(polynomial, Assumptions{}, budget);
  if (!poly) return std::nullopt;
  std::map<long long, Rational> coeffs;
  for (const auto& entry : *poly) {
    const MonoKey& mono = entry.first;
    if (mono.empty()) { coeffs[0] = entry.second; continue; }   // termo constante
    if (mono.size() != 1 || mono[0].first != *key) return std::nullopt;   // multivariado: fora
    coeffs[mono[0].second] = entry.second;
  }
  if (coeffs.empty()) return std::nullopt;
  return std::make_pair(coeffs.rbegin()->first, coeffs);
}

// Cota de Cauchy: toda raiz satisfaz |x| <= 1 + max|a_i/a_n|. Delimita a varredura de sinais.
std::optional<Rational> cauchy_bound(long long degree, const std::map<long long, Rational>& coeffs) {
  const auto lead = coeffs.find(degree);
  if (lead == coeffs.end() || lead->second.is_zero()) return std::nullopt;
  Rational spread;
  for (const auto& entry : coeffs) {
    if (entry.first == degree) continue;
    const auto ratio = canon_rat_div(entry.second, lead->second);
    if (ratio && *ratio > spread) spread = *ratio;
  }
  return canon_rat_add(Rational(1), spread);
}

struct ScanState {
  std::vector<ComplexApproximation> roots;
  Rational previous_value;
  Rational previous_x;
  int previous_sign = 0;
  bool have_previous = false;
  long long evaluations = 0;
  bool stopped = false;
};

struct ScanOutcome {
  std::vector<ComplexApproximation> roots;
  long long evaluations = 0;
  bool stopped = false;
};

void record_root(ScanState& state, const Rational& value, const Rational& error) {
  for (const auto& root : state.roots)
    if (root.re.value == value) return;                  // célula vizinha do mesmo zero: deduplica
  state.roots.push_back(real_witness(value, error, BoundKind::Rigorous));
}

// Uma amostra da grade: zero => raiz exata; troca de sinal => bisseção entre as duas amostras.
// A cadeia anterior é SEMPRE atualizada (inclusive nos zeros): zero quebra o par de bisseção,
// evitando flips espúrios contra uma amostra antiga.
void consume_sample(ScanState& state, const Expression& func, const Expression& var,
                    const Rational& x, const Rational& fx, const Rational& tol, long long& budget) {
  const bool flip = state.have_previous && state.previous_sign != 0 && !fx.is_zero() &&
                    fx.sign() != state.previous_sign;
  if (flip && budget > 0) {
    const BracketWitness witness =
        bisect(func, var, state.previous_x, x, state.previous_value, tol, budget);
    state.evaluations += witness.evaluations;
    record_root(state, witness.value, witness.error);
    if (witness.budget_hit) state.stopped = true;
  }
  if (fx.is_zero()) record_root(state, x, Rational(0));
  state.previous_value = fx;
  state.previous_x = x;
  state.previous_sign = fx.sign();
  state.have_previous = true;
}

// Varredura de sinais em grade racional de passo 1/2 dentro da caixa de Cauchy. Zeros racionais
// caem em células exatas; o que a grade NÃO vê (raízes complexas, múltiplas pareadas) simply fica
// de fora — completude só é alegada pelo critério distinto==grau no chamador.
ScanOutcome run_scan(const Expression& func, const Expression& var, const Rational& bound,
                     const Rational& tol, long long& budget) {
  ScanState state;
  const Rational step(1, 4);                            // grade 1/4: pares próximos de raízes visíveis
  if (bound.numerator().bit_length() > 40) {             // caixa enorme: varredura inviável
    state.stopped = true;
    return ScanOutcome{{}, 0, true};
  }
  const long long cells = bound.numerator().to_long_long() * 8 / bound.denominator().to_long_long();
  for (long long cell = -cells; cell <= cells; ++cell) {
    if (budget <= 0) { state.stopped = true; break; }
    const Rational x = canon_rat_mul(step, Rational(cell));
    const auto fx = eval_exact(func, var, x);
    --budget;
    state.evaluations++;
    if (!fx) { state.stopped = true; break; }            // forma não amostrável: para honestamente
    consume_sample(state, func, var, x, *fx, tol, budget);
  }
  return ScanOutcome{state.roots, state.evaluations, state.stopped || budget <= 0};
}

// Newton racional: iteratas exatas em Q; converge quando |passo| <= tol. O bound fica Unknown — o
// último passo é informativo, não é cota demonstrada (D10/D29). Teto de 64 iterações + guarda de
// crescimento de bits (divergência em Q explode o denominador).
enum class NewtonStep { Advance, Converged, ExactZero, Stalled };

struct NewtonState {
  Rational start;
  Rational last_step;
  long long iterations = 0;
  long long evaluations = 0;
};

NewtonStep newton_once(NewtonState& state, const Expression& func, const Expression& derived,
                       const Expression& var, const Rational& tol, long long& budget) {
  const auto fx = eval_exact(func, var, state.start);
  const auto dx = eval_exact(derived, var, state.start);
  state.evaluations += 2;
  budget -= 2;
  if (!fx || !dx || dx->is_zero()) return NewtonStep::Stalled;
  if (fx->is_zero()) return NewtonStep::ExactZero;
  const auto step = canon_rat_div(*fx, *dx);
  if (!step) return NewtonStep::Stalled;
  state.last_step = *step;
  state.start = rat_sub(state.start, *step);
  state.iterations++;
  return rat_abs(*step) <= tol ? NewtonStep::Converged : NewtonStep::Advance;
}

FindRootResult finish_newton(const NewtonState& state, bool converged) {
  const NumericStatus status = converged ? NumericStatus::Converged : NumericStatus::GoalNotReached;
  return witness_result(state.start, rat_abs(state.last_step), BoundKind::Unknown, status,
                        FailureKind::None, state.iterations);
}

}  // namespace

RootsResult nroots(const Expression& polynomial, const Expression& variable,
                   ClosedFormPolicy, const NumericOptions& options) {
  const auto view = univariate_view(polynomial, variable);
  if (!view) return RootsResult{};                       // não polinomial/univariado: ausência
  const auto bound = cauchy_bound(view->first, view->second);
  if (!bound) return RootsResult{};
  long long budget = options.limits.max_evaluations;
  const ScanOutcome scanned = run_scan(polynomial, variable, *bound,
                                       decimal_unit(effective_digits(options)), budget);
  RootsResult result;
  result.roots = scanned.roots;
  result.complete = static_cast<long long>(result.roots.size()) == view->first;
  result.status = scanned.stopped ? NumericStatus::EvaluationLimit : NumericStatus::Converged;
  result.failure = scanned.stopped ? FailureKind::ResourceLimit : FailureKind::None;
  return result;
}

RootsResult nroots_system(const std::vector<Expression>&, const std::vector<Expression>&,
                          const NumericOptions&) {
  // Sistemas sem Jacobian cotado a posteriori nesta fase: ausência declarada, nunca palpite.
  return RootsResult{};
}

namespace {

// Equação EvEqual(l, r) entra como l - r; expressão solta entra como f = 0 pressuposto.
std::optional<Expression> equation_to_function(const Expression& entry) {
  if (entry.type() == NodeType::Fn && entry.fn_kind() == FnKind::EvEqual) {
    const auto sides = entry.args();
    if (sides.size() != 2) return std::nullopt;
    return make_add({sides[0], make_mul({number(-1), sides[1]})});
  }
  return entry.is_null() ? std::nullopt : std::optional<Expression>(entry);
}

}  // namespace

FindRootResult find_root(const std::vector<Expression>& equations_or_functions,
                         const std::vector<StartPoint>& starts, const NumericOptions& options) {
  // GAP declarado: uma função escalar por chamada, ponto inicial racional e trajetória exata;
  // transcendentes fora dos pontos notáveis não são amostráveis — ausência honesta nesse caso.
  if (equations_or_functions.size() != 1 || starts.empty()) return FindRootResult{};
  const auto function = equation_to_function(equations_or_functions.front());
  const auto start = starts.front().start.try_rational();
  if (!function || !start) return FindRootResult{};
  NewtonState state;
  state.start = *start;
  const Expression derived = differentiate(*function, starts.front().variable);
  const Rational tol = decimal_unit(effective_digits(options));
  long long budget = options.limits.max_evaluations;
  bool converged = false;
  while (budget > 0 && state.iterations < 64) {
    const NewtonStep outcome = newton_once(state, *function, derived, starts.front().variable,
                                           tol, budget);
    if (outcome == NewtonStep::ExactZero)
      return witness_result(state.start, Rational(0), BoundKind::Rigorous, NumericStatus::Converged,
                            FailureKind::None, state.iterations);
    if (outcome == NewtonStep::Converged) { converged = true; break; }
    if (outcome == NewtonStep::Stalled)
      return absent_root(FailureKind::NotSupported, NumericStatus::GoalNotReached,
                         state.evaluations);
    if (state.start.numerator().bit_length() > 8192) break;   // divergência: Q explode, para honesto
  }
  return finish_newton(state, converged);
}

FindRootResult find_root_bracketed(const Expression& function, const Expression& variable,
                                   const Rational& lower, const Rational& upper,
                                   const NumericOptions& options) {
  if (!(lower < upper)) reject("find_root_bracketed: exige lower < upper");
  const auto flo = eval_exact(function, variable, lower);
  const auto fup = eval_exact(function, variable, upper);
  if (!flo || !fup) return absent_root(FailureKind::NotSupported, NumericStatus::NotConverged, 2);
  if (flo->is_zero() || fup->is_zero())
    return witness_result(flo->is_zero() ? lower : upper, Rational(0), BoundKind::Rigorous,
                          NumericStatus::Converged, FailureKind::None, 2);
  if (flo->sign() == fup->sign())
    return absent_root(FailureKind::InvalidArgument, NumericStatus::GoalNotReached, 2);
  long long budget = options.limits.max_evaluations;
  const BracketWitness witness =
      bisect(function, variable, lower, upper, *flo, decimal_unit(effective_digits(options)), budget);
  FindRootResult result;
  result.point.push_back(real_witness(witness.value, witness.error, BoundKind::Rigorous));
  result.iterations = witness.evaluations;
  result.evaluations = witness.evaluations;
  result.status = witness.budget_hit ? NumericStatus::EvaluationLimit : NumericStatus::Converged;
  result.failure = witness.budget_hit ? FailureKind::ResourceLimit : FailureKind::None;
  return result;
}

}  // namespace symmath